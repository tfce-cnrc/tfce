// Purpose: The operating system's own dialog for choosing a file to open

#include "cbase.h"
#include "tf_native_file_dialog.h"

#if defined( _WIN32 )
#include <atomic>
#include <memory>
#include <string>
#include <thread>
#include "winlite.h"
#include <commdlg.h>
#pragma comment( lib, "comdlg32.lib" )
#elif defined( LINUX )
#include <dbus/dbus.h>
#include <dlfcn.h>
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#if defined( _WIN32 )

//=============================================================================
// Windows: the dialog blocks its caller, so it gets a thread of its own. The
// thread can't be stopped, so what it uses is shared and outlives a Close().
//=============================================================================
struct SWindowsDialog
{
	std::string				m_strTitle;
	std::string				m_strFilter;
	HWND					m_hOwner = nullptr;
	char					m_szPath[ MAX_PATH ] = {};
	bool					m_bSelected = false;
	std::atomic< bool >		m_bDone{ false };
};

struct CTFNativeFileDialog::SState
{
	std::shared_ptr< SWindowsDialog >	m_pDialog;
};

static void RunWindowsDialog( std::shared_ptr< SWindowsDialog > pDialog )
{
	OPENFILENAMEA ofn = {};
	ofn.lStructSize = sizeof( ofn );
	ofn.hwndOwner = pDialog->m_hOwner;
	ofn.lpstrFilter = pDialog->m_strFilter.c_str();
	ofn.lpstrFile = pDialog->m_szPath;
	ofn.nMaxFile = sizeof( pDialog->m_szPath );
	ofn.lpstrTitle = pDialog->m_strTitle.c_str();
	// The game relies on its working directory staying put
	ofn.Flags = OFN_EXPLORER | OFN_FILEMUSTEXIST | OFN_HIDEREADONLY | OFN_NOCHANGEDIR;

	pDialog->m_bSelected = GetOpenFileNameA( &ofn ) != FALSE;
	pDialog->m_bDone = true;
}

bool CTFNativeFileDialog::Open( const char *pszTitle, const char *pszFilterName, const SNativeFileType *pTypes, int nTypes )
{
	Close();

	auto pDialog = std::make_shared< SWindowsDialog >();
	pDialog->m_strTitle = pszTitle;
	pDialog->m_hOwner = GetActiveWindow();

	// Pairs of a name and its patterns, each ending in a null, then one more null
	pDialog->m_strFilter = pszFilterName;
	pDialog->m_strFilter += '\0';
	for ( int i = 0; i < nTypes; i++ )
	{
		pDialog->m_strFilter += i ? ";*." : "*.";
		pDialog->m_strFilter += pTypes[i].m_pszExtension;
	}
	pDialog->m_strFilter += '\0';

	m_pState = new SState;
	m_pState->m_pDialog = pDialog;
	std::thread( RunWindowsDialog, pDialog ).detach();
	return true;
}

CTFNativeFileDialog::EStatus CTFNativeFileDialog::Poll( CUtlString &strPath )
{
	if ( !m_pState )
		return EStatus::Closed;

	if ( !m_pState->m_pDialog->m_bDone )
		return EStatus::Waiting;

	EStatus eStatus = EStatus::Cancelled;
	if ( m_pState->m_pDialog->m_bSelected )
	{
		strPath = m_pState->m_pDialog->m_szPath;
		eStatus = EStatus::Selected;
	}
	Close();
	return eStatus;
}

void CTFNativeFileDialog::Close()
{
	delete m_pState;
	m_pState = nullptr;
}

#elif defined( LINUX )

//=============================================================================
// Linux: the desktop portal shows the user's own desktop's dialog, and is
// reachable from inside the Steam runtime's container
// https://flatpak.github.io/xdg-desktop-portal/docs/doc-org.freedesktop.portal.FileChooser.html
//=============================================================================
#define PORTAL_SERVICE		"org.freedesktop.portal.Desktop"
#define PORTAL_REQUEST		"org.freedesktop.portal.Request"

struct CTFNativeFileDialog::SState
{
	DBusConnection	*m_pConnection = nullptr;
	dbus_uint32_t	m_nCallSerial = 0;
	CUtlString		m_strRequest;		// The object that stands for the open dialog
};

//-----------------------------------------------------------------------------
// Purpose: Names the game's window for the portal, so that the dialog opens on
//          top of it. Empty if there is no X11 window to name.
//-----------------------------------------------------------------------------
static CUtlString GetPortalParentWindow()
{
	// The start of SDL2's SDL_SysWMinfo. SDL_syswm.h would bring in Xlib, whose
	// macros and types clash with ours.
	struct SSysWMInfo
	{
		uint8			m_nMajor, m_nMinor, m_nPatch;
		int				m_eSubsystem;
		union
		{
			struct
			{
				void			*m_pDisplay;
				unsigned long	m_nWindow;
			} m_X11;
			void		*m_pPadding[ 64 ];
		};
	};
	constexpr int SYSWM_X11 = 2;

	CUtlString strParent( "" );

	// Only wanted if the game is already using it
	void *pSDL = dlopen( "libSDL2-2.0.so.0", RTLD_LAZY | RTLD_NOLOAD );
	if ( !pSDL )
		return strParent;

	auto pfnGetKeyboardFocus = (void *(*)())dlsym( pSDL, "SDL_GetKeyboardFocus" );
	auto pfnGetWindowWMInfo = (int (*)( void *, SSysWMInfo * ))dlsym( pSDL, "SDL_GetWindowWMInfo" );
	void *pWindow = pfnGetKeyboardFocus ? pfnGetKeyboardFocus() : nullptr;
	if ( pWindow && pfnGetWindowWMInfo )
	{
		SSysWMInfo info = {};
		info.m_nMajor = 2;
		if ( pfnGetWindowWMInfo( pWindow, &info ) && info.m_eSubsystem == SYSWM_X11 )
		{
			strParent.Format( "x11:%lx", info.m_X11.m_nWindow );
		}
	}

	dlclose( pSDL );
	return strParent;
}

static void AppendOption( DBusMessageIter *pOptions, const char *pszKey, int eType, const char *pszType, const void *pValue )
{
	DBusMessageIter entry, variant;
	dbus_message_iter_open_container( pOptions, DBUS_TYPE_DICT_ENTRY, nullptr, &entry );
	dbus_message_iter_append_basic( &entry, DBUS_TYPE_STRING, &pszKey );
	dbus_message_iter_open_container( &entry, DBUS_TYPE_VARIANT, pszType, &variant );
	dbus_message_iter_append_basic( &variant, eType, pValue );
	dbus_message_iter_close_container( &entry, &variant );
	dbus_message_iter_close_container( pOptions, &entry );
}

//-----------------------------------------------------------------------------
// Purpose: One filter, with a MIME type for each kind of file. Patterns would
//          be case-sensitive on some desktops.
//-----------------------------------------------------------------------------
static void AppendFilters( DBusMessageIter *pOptions, const char *pszFilterName, const SNativeFileType *pTypes, int nTypes )
{
	const char *pszKey = "filters";
	const dbus_uint32_t nMimeType = 1;

	DBusMessageIter entry, variant, filters, filter, rules;
	dbus_message_iter_open_container( pOptions, DBUS_TYPE_DICT_ENTRY, nullptr, &entry );
	dbus_message_iter_append_basic( &entry, DBUS_TYPE_STRING, &pszKey );
	dbus_message_iter_open_container( &entry, DBUS_TYPE_VARIANT, "a(sa(us))", &variant );
	dbus_message_iter_open_container( &variant, DBUS_TYPE_ARRAY, "(sa(us))", &filters );
	dbus_message_iter_open_container( &filters, DBUS_TYPE_STRUCT, nullptr, &filter );
	dbus_message_iter_append_basic( &filter, DBUS_TYPE_STRING, &pszFilterName );
	dbus_message_iter_open_container( &filter, DBUS_TYPE_ARRAY, "(us)", &rules );
	for ( int i = 0; i < nTypes; i++ )
	{
		DBusMessageIter rule;
		dbus_message_iter_open_container( &rules, DBUS_TYPE_STRUCT, nullptr, &rule );
		dbus_message_iter_append_basic( &rule, DBUS_TYPE_UINT32, &nMimeType );
		dbus_message_iter_append_basic( &rule, DBUS_TYPE_STRING, &pTypes[i].m_pszMimeType );
		dbus_message_iter_close_container( &rules, &rule );
	}
	dbus_message_iter_close_container( &filter, &rules );
	dbus_message_iter_close_container( &filters, &filter );
	dbus_message_iter_close_container( &variant, &filters );
	dbus_message_iter_close_container( &entry, &variant );
	dbus_message_iter_close_container( pOptions, &entry );
}

//-----------------------------------------------------------------------------
// Purpose: Turns a file:// URI into a path
//-----------------------------------------------------------------------------
static bool PathFromURI( const char *pszURI, CUtlString &strPath )
{
	const char *pszPath = StringAfterPrefix( pszURI, "file://" );
	if ( !pszPath || *pszPath != '/' )
		return false;

	CUtlVector< char > vecPath;
	for ( const char *p = pszPath; *p; ++p )
	{
		if ( p[0] == '%' && isxdigit( (unsigned char)p[1] ) && isxdigit( (unsigned char)p[2] ) )
		{
			const char szHex[] = { p[1], p[2], '\0' };
			vecPath.AddToTail( (char)strtol( szHex, nullptr, 16 ) );
			p += 2;
		}
		else
		{
			vecPath.AddToTail( *p );
		}
	}
	vecPath.AddToTail( '\0' );
	strPath = vecPath.Base();
	return true;
}

//-----------------------------------------------------------------------------
// Purpose: Reads the portal's answer: a code that is zero if the user chose
//          something, and a dictionary with the "uris" they chose
//-----------------------------------------------------------------------------
static bool PathFromResponse( DBusMessage *pMessage, CUtlString &strPath )
{
	DBusMessageIter args;
	if ( !dbus_message_has_signature( pMessage, "ua{sv}" ) || !dbus_message_iter_init( pMessage, &args ) )
		return false;

	dbus_uint32_t nResponse;
	dbus_message_iter_get_basic( &args, &nResponse );
	if ( nResponse != 0 )
		return false;

	dbus_message_iter_next( &args );
	DBusMessageIter results;
	for ( dbus_message_iter_recurse( &args, &results );
		  dbus_message_iter_get_arg_type( &results ) == DBUS_TYPE_DICT_ENTRY;
		  dbus_message_iter_next( &results ) )
	{
		DBusMessageIter entry, variant, uris;
		const char *pszKey;
		dbus_message_iter_recurse( &results, &entry );
		dbus_message_iter_get_basic( &entry, &pszKey );
		if ( V_strcmp( pszKey, "uris" ) )
			continue;

		dbus_message_iter_next( &entry );
		dbus_message_iter_recurse( &entry, &variant );
		if ( dbus_message_iter_get_arg_type( &variant ) != DBUS_TYPE_ARRAY || dbus_message_iter_get_element_type( &variant ) != DBUS_TYPE_STRING )
			return false;

		dbus_message_iter_recurse( &variant, &uris );
		if ( dbus_message_iter_get_arg_type( &uris ) != DBUS_TYPE_STRING )
			return false;

		const char *pszURI;
		dbus_message_iter_get_basic( &uris, &pszURI );
		return PathFromURI( pszURI, strPath );
	}

	return false;
}

bool CTFNativeFileDialog::Open( const char *pszTitle, const char *pszFilterName, const SNativeFileType *pTypes, int nTypes )
{
	Close();

	// Ours alone, so that polling it can't take messages meant for others, and
	// closing it tells the portal to dismiss the dialog
	DBusConnection *pConnection = dbus_bus_get_private( DBUS_BUS_SESSION, nullptr );
	if ( !pConnection )
		return false;

	dbus_connection_set_exit_on_disconnect( pConnection, FALSE );

	m_pState = new SState;
	m_pState->m_pConnection = pConnection;

	// Before the call, so that the answer can't be missed
	dbus_bus_add_match( pConnection, "type='signal',sender='" PORTAL_SERVICE "',interface='" PORTAL_REQUEST "',member='Response'", nullptr );

	DBusMessage *pCall = dbus_message_new_method_call( PORTAL_SERVICE, "/org/freedesktop/portal/desktop", "org.freedesktop.portal.FileChooser", "OpenFile" );

	CUtlString strParent = GetPortalParentWindow();
	const char *pszParent = strParent.Get();
	const dbus_bool_t bModal = TRUE;

	DBusMessageIter args, options;
	dbus_message_iter_init_append( pCall, &args );
	dbus_message_iter_append_basic( &args, DBUS_TYPE_STRING, &pszParent );
	dbus_message_iter_append_basic( &args, DBUS_TYPE_STRING, &pszTitle );
	dbus_message_iter_open_container( &args, DBUS_TYPE_ARRAY, "{sv}", &options );
	AppendOption( &options, "modal", DBUS_TYPE_BOOLEAN, "b", &bModal );
	AppendFilters( &options, pszFilterName, pTypes, nTypes );
	dbus_message_iter_close_container( &args, &options );

	bool bSent = dbus_connection_send( pConnection, pCall, &m_pState->m_nCallSerial );
	dbus_message_unref( pCall );
	if ( !bSent )
	{
		Close();
		return false;
	}

	dbus_connection_flush( pConnection );
	return true;
}

CTFNativeFileDialog::EStatus CTFNativeFileDialog::Poll( CUtlString &strPath )
{
	if ( !m_pState )
		return EStatus::Closed;

	EStatus eStatus = EStatus::Waiting;
	if ( !dbus_connection_read_write( m_pState->m_pConnection, 0 ) )
	{
		eStatus = EStatus::Cancelled;
	}

	while ( DBusMessage *pMessage = dbus_connection_pop_message( m_pState->m_pConnection ) )
	{
		if ( dbus_message_get_reply_serial( pMessage ) == m_pState->m_nCallSerial )
		{
			const char *pszRequest;
			if ( dbus_message_get_type( pMessage ) == DBUS_MESSAGE_TYPE_ERROR )
			{
				Warning( "Can't open the system's file dialog: %s\n", dbus_message_get_error_name( pMessage ) );
				eStatus = EStatus::Unavailable;
			}
			else if ( dbus_message_get_args( pMessage, nullptr, DBUS_TYPE_OBJECT_PATH, &pszRequest, DBUS_TYPE_INVALID ) )
			{
				m_pState->m_strRequest = pszRequest;
			}
		}
		else if ( dbus_message_is_signal( pMessage, PORTAL_REQUEST, "Response" )
			&& ( m_pState->m_strRequest.IsEmpty() || dbus_message_has_path( pMessage, m_pState->m_strRequest.Get() ) ) )
		{
			eStatus = PathFromResponse( pMessage, strPath ) ? EStatus::Selected : EStatus::Cancelled;
		}

		dbus_message_unref( pMessage );
	}

	if ( eStatus != EStatus::Waiting )
	{
		Close();
	}
	return eStatus;
}

void CTFNativeFileDialog::Close()
{
	if ( !m_pState )
		return;

	dbus_connection_close( m_pState->m_pConnection );
	dbus_connection_unref( m_pState->m_pConnection );
	delete m_pState;
	m_pState = nullptr;
}

#else

struct CTFNativeFileDialog::SState {};

bool CTFNativeFileDialog::Open( const char *pszTitle, const char *pszFilterName, const SNativeFileType *pTypes, int nTypes )
{
	return false;
}

CTFNativeFileDialog::EStatus CTFNativeFileDialog::Poll( CUtlString &strPath )
{
	return EStatus::Closed;
}

void CTFNativeFileDialog::Close()
{
}

#endif

CTFNativeFileDialog::CTFNativeFileDialog()
{
	m_pState = nullptr;
}

CTFNativeFileDialog::~CTFNativeFileDialog()
{
	Close();
}
