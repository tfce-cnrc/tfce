#ifndef HAPTIC_UTILS_H
#define HAPTIC_UTILS_H


#ifdef CLIENT_DLL

#include "haptics/ihaptics.h"

// forward decl.
class C_BaseEntity;
class C_BaseCombatCharacter;
class C_BasePlayer;
class bf_read;

// use client side versions.
#ifndef CBasePlayer
#define CBasePlayer C_BasePlayer;
#endif
#ifndef CBaseCombatWeapon
#define CBaseCombatWeapon C_BaseCombatWeapon
#endif

// stubbed version of haptics interface. Used when haptics is not available.
class CHapticsStubbed : public IHaptics
{
public:
public: // Initialization.
	bool Initialize(IVEngineClient* newengine, 
		IViewRender *newview, 
		vgui::IInputInternal* newinput, 
		CGlobalVarsBase* newgpGlobals,
		CreateInterfaceFn newengineFactory, 
		void *IMEWindow,
		IFileSystem* filesystemInit, 
		IEngineVGui* newvgui,
		ActivityList_IndexForName_t actIndexForName,
		ActivityList_NameForIndex_t actNameForIndex) override
		{return false;};

public: // Device methods
	bool HasDevice() override{return false;};
	void ShutdownHaptics() override{};

public: // Game input handling
	void CalculateMove(float &forward_move, float &side_move, float delta) override{};
	void OnPlayerChanged() override{}
	void SetNavigationClass(const char *defaultNavigationName) override{};
	const char *GetNavigationClass() override{ return nullptr; };
	void GameProcess() override{}
	void MenuProcess() override{}

public: // Effect methods
	void ProcessHapticEvent(int numArgs, ...) override{}
	void ProcessHapticWeaponActivity(const char *weapon, int activity) override{}
	void HapticsPunch(float strength, const QAngle &angle) override{}
	void ApplyDamageEffect(float damage, int damagetype, const Vector &angle) override{}
	void UpdateAvatarVelocity(const Vector &vel) override{}
	void RemoveAvatarEffect() override{}
	void SetConstantForce(const Vector &force) override{}
	Vector GetConstantForce() override{return Vector(0,0,0);}
	void SetDrag(float amount) override{}
	void SetShake(float scalar, float currentamount) override{}
	void SetHeld(float amount) override{}
	void SetMoveSurface(HapticSurfaceType_t surface) override{}
	HapticSurfaceType_t GetMoveSurface() override{ return HST_NONE; }
	void SetDangling(float amount) override{};

public: // Notify methods
	void LocalPlayerReset() override{};
	void UpdatePlayerFOV(float fov) override{};
	void WorldPrecache() override {};
};
#else
// forward decl.
class CBasePlayer;
class CBaseCombatWeapon;
class CTakeDamageInfo;

#endif // CLIENT_DLL

void HapticSendWeaponAnim(class CBaseCombatWeapon* weapon, int iActivity);
void HapticSetConstantForce(class CBasePlayer* pPlayer,Vector force);
void HapticSetDrag(class CBasePlayer* pPlayer, float drag);

// note: does nothing on server.
void HapticProcessSound(const char* soundname, int entIndex);

#ifdef CLIENT_DLL
	void ConnectHaptics(CreateInterfaceFn appFactory);
	void DisconnectHaptics();

	void UpdateAvatarEffect(void);
	void HapticsExitedVehicle(C_BaseEntity* vehicle, C_BaseCombatCharacter *pPassenger );
	void HapticsEnteredVehicle(C_BaseEntity* vehicle, C_BaseCombatCharacter *pPassenger );
	
	//bool value true if user is using a haptic device.
	extern ConVar hap_HasDevice;
#else
	void HapticsDamage(CBasePlayer* pPlayer, const CTakeDamageInfo &info);
	void HapticPunch(CBasePlayer* pPlayer, float amount, float x, float y);
	void HapticMeleeContact(CBasePlayer* pPlayer);
#endif

#endif
