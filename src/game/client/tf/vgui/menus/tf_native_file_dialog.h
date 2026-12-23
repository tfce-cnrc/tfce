// Purpose: The operating system's own dialog for choosing a file to open

#ifndef TF_NATIVE_FILE_DIALOG_H
#define TF_NATIVE_FILE_DIALOG_H
#ifdef _WIN32
#pragma once
#endif

#include "utlstring.h"

struct SNativeFileType
{
	const char	*m_pszExtension;	// Without the dot
	const char	*m_pszMimeType;
};

//-----------------------------------------------------------------------------
// Purpose: Shows the dialog without blocking the game. The caller polls for the
//          outcome, e.g. from a panel's OnTick.
//-----------------------------------------------------------------------------
class CTFNativeFileDialog
{
public:
	enum class EStatus
	{
		Closed,			// Nothing is open
		Waiting,		// The user is still choosing
		Selected,		// The user chose a file
		Cancelled,
		Unavailable,	// The system has no dialog to show
	};

	CTFNativeFileDialog();
	~CTFNativeFileDialog();
	CTFNativeFileDialog( const CTFNativeFileDialog & ) = delete;
	CTFNativeFileDialog &operator=( const CTFNativeFileDialog & ) = delete;

	// Text is UTF-8. Returns false if the system has no dialog to show.
	bool	Open( const char *pszTitle, const char *pszFilterName, const SNativeFileType *pTypes, int nTypes );

	// Any outcome but Waiting is returned once, and closes the dialog
	EStatus	Poll( CUtlString &strPath );

	// Forgets the dialog, dismissing it where the system allows that
	void	Close();

	bool	IsOpen() const { return m_pState != nullptr; }

private:
	struct SState;
	SState	*m_pState;
};

#endif // TF_NATIVE_FILE_DIALOG_H
