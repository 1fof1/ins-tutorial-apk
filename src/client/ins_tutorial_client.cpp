#include "cbase.h"
#include "hud.h"
#include "hudelement.h"
#include "hud_macros.h"
#include "clientmode_shared.h"
#include "c_baseplayer.h"
#include "c_basecombatweapon.h"
#include "vgui/ISurface.h"
#include "vgui/IScheme.h"
#include "vgui/ILocalize.h"
#include "iclientmode.h"
#include "ienginevgui.h"
#include "vgui_int.h"
#include "iinput.h"
#include "ivmodemanager.h"
#include "prediction.h"
#include "gamemovement.h"
#include "ammodef.h"
#include "usermessages.h"
#include "gamerules.h"
#include "gamerules_register.h"
#include "multiplay_gamerules.h"
#include "ins_tutorial_shared.h"

#ifdef INS_TUTORIAL
// The server registers and sends the tutorial rules class name to clients via
// the GameRulesCreation string table. Register the matching class here so the
// client can instantiate its rules object when the map loads.
class CInsTutorialGameRules : public CMultiplayRules
{
public:
	CInsTutorialGameRules() {}
};
REGISTER_GAMERULES_CLASS( CInsTutorialGameRules );
#endif

class C_InsTutorialTarget : public C_BaseEntity
{
public:
	DECLARE_CLASS( C_InsTutorialTarget, C_BaseEntity );
	DECLARE_CLIENTCLASS();

	CNetworkVar( bool, m_bHit );
};

IMPLEMENT_CLIENTCLASS_DT( C_InsTutorialTarget, DT_InsTutorialTarget, CInsTutorialTarget )
	RecvPropBool( RECVINFO( m_bHit ) ),
END_RECV_TABLE()

LINK_ENTITY_TO_CLASS( ins_tutorial_target, C_InsTutorialTarget );

class C_InsTutorialWeapon : public C_BaseCombatWeapon
{
public:
	DECLARE_CLASS( C_InsTutorialWeapon, C_BaseCombatWeapon );
	DECLARE_CLIENTCLASS();
};

IMPLEMENT_CLIENTCLASS_DT( C_InsTutorialWeapon, DT_InsTutorialWeapon, CInsTutorialWeapon )
END_RECV_TABLE()

LINK_ENTITY_TO_CLASS( ins_tutorial_rifle, C_InsTutorialWeapon );

class C_InsTutorialPlayer : public C_BasePlayer
{
public:
	DECLARE_CLASS( C_InsTutorialPlayer, C_BasePlayer );
	DECLARE_CLIENTCLASS();

	CNetworkVar( int, m_nTutorialStep );
	CNetworkVar( int, m_nTutorialHits );
};

IMPLEMENT_CLIENTCLASS_DT( C_InsTutorialPlayer, DT_InsTutorialPlayer, CInsTutorialPlayer )
	RecvPropInt( RECVINFO( m_nTutorialStep ) ),
	RecvPropInt( RECVINFO( m_nTutorialHits ) ),
END_RECV_TABLE()

LINK_ENTITY_TO_CLASS( player, C_InsTutorialPlayer );

class CHudInsTutorial : public CHudElement, public vgui::Panel
{
public:
	DECLARE_CLASS_SIMPLE( CHudInsTutorial, vgui::Panel );
	CHudInsTutorial( const char *pElementName );

	void VidInit() OVERRIDE;
	void Paint() OVERRIDE;

private:
	vgui::HFont m_hFont;
};

DECLARE_HUDELEMENT( CHudInsTutorial );

CHudInsTutorial::CHudInsTutorial( const char *pElementName )
	: CHudElement( pElementName ), BaseClass( NULL, "CHudInsTutorial" )
{
	m_hFont = vgui::INVALID_FONT;
}

void CHudInsTutorial::VidInit()
{
	vgui::IScheme *pScheme = vgui::scheme()->GetIScheme( vgui::scheme()->GetDefaultScheme() );
	if ( pScheme )
		m_hFont = pScheme->GetFont( "HudHintTextLarge", true );
}

void CHudInsTutorial::Paint()
{
	if ( m_hFont == vgui::INVALID_FONT )
		VidInit();

	static const char *s_szStepText[INS_TUT_STEP_COUNT] =
	{
		"STEP 1/3   Move with left stick / W A S D",
		"STEP 2/3   Turn to face the training range",
		"STEP 3/3   Shoot all 3 targets",
		"TRAINING COMPLETE   Press R to restart"
	};

	int nStep = INS_TUT_STEP_MOVE;
	int nHits = 0;
	C_InsTutorialPlayer *pPlayer = dynamic_cast<C_InsTutorialPlayer *>( C_BasePlayer::GetLocalPlayer() );
	if ( pPlayer )
	{
		nStep = pPlayer->m_nTutorialStep.Get();
		nHits = pPlayer->m_nTutorialHits.Get();
	}
	if ( nStep < 0 || nStep >= INS_TUT_STEP_COUNT )
		nStep = INS_TUT_STEP_MOVE;

	int nWide = ScreenWidth();
	int nTall = ScreenHeight();
	int nY = ( nTall * 12 ) / 100;

	wchar_t wszText[256];
	g_pVGuiLocalize->ConvertANSIToUnicode( s_szStepText[nStep], wszText, sizeof( wszText ) );

	int nTextWide = 0, nTextTall = 0;
	vgui::surface()->GetTextSize( m_hFont, wszText, nTextWide, nTextTall );
	vgui::surface()->DrawSetTextFont( m_hFont );
	vgui::surface()->DrawSetTextColor( 255, 235, 180, 255 );
	vgui::surface()->DrawSetTextPos( ( nWide - nTextWide ) / 2, nY );
	vgui::surface()->DrawPrintText( wszText, wcslen( wszText ) );

	if ( nStep == INS_TUT_STEP_SHOOT )
	{
		char szProgress[64];
		Q_snprintf( szProgress, sizeof( szProgress ), "TARGETS  %d / %d", nHits, INS_TUTORIAL_TARGET_COUNT );
		wchar_t wszProgress[128];
		g_pVGuiLocalize->ConvertANSIToUnicode( szProgress, wszProgress, sizeof( wszProgress ) );
		int nProgWide = 0, nProgTall = 0;
		vgui::surface()->GetTextSize( m_hFont, wszProgress, nProgWide, nProgTall );
		vgui::surface()->DrawSetTextColor( 220, 220, 220, 255 );
		vgui::surface()->DrawSetTextPos( ( nWide - nProgWide ) / 2, nY + 28 );
		vgui::surface()->DrawPrintText( wszProgress, wcslen( wszProgress ) );
	}

	vgui::surface()->DrawSetTextColor( 255, 255, 255, 220 );
	vgui::surface()->DrawSetTextPos( nWide / 2 - 1, nTall / 2 - 1 );
	vgui::surface()->DrawPrintText( L"+", 1 );
}

class CInsTutorialClientMode : public ClientModeShared
{
public:
	DECLARE_CLASS_NOBASE( CInsTutorialClientMode );
};

static CInsTutorialClientMode g_InsTutorialClientMode;

// Global client systems normally supplied by a game-specific clientmode/input
// module. Providing them here keeps the tutorial independent of HL2 game logic.
IClientMode *g_pClientMode = NULL;
ConVar default_fov( "default_fov", "75", FCVAR_CHEAT );

// Minimal IInput implementation: the real CInput lives in the closed-source
// game module, so the tutorial provides a stub that satisfies the linker and
// keeps engine callbacks safe.
class CInsTutorialInput : public ::IInput
{
public:
	virtual void Init_All( void ) {}
	virtual void Shutdown_All( void ) {}
	virtual int GetButtonBits( int ) { return 0; }
	virtual void CreateMove( int sequence_number, float input_sample_frametime, bool active ) {}
	virtual void ExtraMouseSample( float frametime, bool active ) {}
	virtual bool WriteUsercmdDeltaToBuffer( bf_write *buf, int from, int to, bool isnewcommand ) { return false; }
	virtual void EncodeUserCmdToBuffer( bf_write &buf, int slot ) {}
	virtual void DecodeUserCmdFromBuffer( bf_read &buf, int slot ) {}
	virtual CUserCmd *GetUserCmd( int sequence_number ) { return NULL; }
	virtual void MakeWeaponSelection( C_BaseCombatWeapon *weapon ) {}
	virtual float KeyState( kbutton_t *key ) { return 0.0f; }
	virtual int KeyEvent( int eventcode, ButtonCode_t keynum, const char *pszCurrentBinding ) { return 0; }
	virtual kbutton_t *FindKey( const char *name ) { return NULL; }
	virtual void ControllerCommands( void ) {}
	virtual void Joystick_Advanced( void ) {}
	virtual void Joystick_SetSampleTime( float frametime ) {}
	virtual void IN_SetSampleTime( float frametime ) {}
	virtual void AccumulateMouse( void ) {}
	virtual void ActivateMouse( void ) {}
	virtual void DeactivateMouse( void ) {}
	virtual void ClearStates( void ) {}
	virtual float GetLookSpring( void ) { return 0.0f; }
	virtual void GetFullscreenMousePos( int *mx, int *my, int *unclampedx = 0, int *unclampedy = 0 ) {}
	virtual void SetFullscreenMousePos( int mx, int my ) {}
	virtual void ResetMouse( void ) {}
	virtual float GetLastForwardMove( void ) { return 0.0f; }
	virtual float Joystick_GetForward( void ) { return 0.0f; }
	virtual float Joystick_GetSide( void ) { return 0.0f; }
	virtual float Joystick_GetPitch( void ) { return 0.0f; }
	virtual float Joystick_GetYaw( void ) { return 0.0f; }
	virtual void CAM_Think( void ) {}
	virtual int CAM_IsThirdPerson( void ) { return 0; }
	virtual void CAM_ToThirdPerson( void ) {}
	virtual void CAM_ToFirstPerson( void ) {}
	virtual void CAM_StartMouseMove( void ) {}
	virtual void CAM_EndMouseMove( void ) {}
	virtual void CAM_StartDistance( void ) {}
	virtual void CAM_EndDistance( void ) {}
	virtual int CAM_InterceptingMouse( void ) { return 0; }
	virtual void CAM_ToOrthographic() {}
	virtual bool CAM_IsOrthographic() const { return false; }
	virtual void CAM_OrthographicSize( float &w, float &h ) const {}
	virtual void LevelInit( void ) {}
	virtual void ClearInputButton( int bits ) {}
	virtual void CAM_SetCameraThirdData( CameraThirdData_t *pCameraData, const QAngle &vecCameraOffset ) {}
	virtual void CAM_CameraThirdThink( void ) {}
	virtual bool EnableJoystickMode() { return false; }
};

static CInsTutorialInput g_InsInput;
::IInput *input = &g_InsInput;

static CPrediction g_InsPrediction;
CPrediction *prediction = &g_InsPrediction;

static CMoveData g_InsMoveData;
CMoveData *g_pMoveData = &g_InsMoveData;

static CGameMovement g_InsGameMovement;
IGameMovement *g_pGameMovement = &g_InsGameMovement;

static CAmmoDef g_InsAmmoDef;
CAmmoDef *GetAmmoDef()
{
	return &g_InsAmmoDef;
}

void RegisterUserMessages()
{
}

void VGUI_CreateClientDLLRootPanel( void )
{
}

void VGUI_DestroyClientDLLRootPanel( void )
{
}

vgui::VPANEL VGui_GetClientDLLRootPanel( void )
{
	return enginevgui->GetPanel( PANEL_CLIENTDLL );
}

class CInsTutorialModeManager : public IVModeManager
{
public:
	virtual void Init( void ) { g_pClientMode = GetClientModeNormal(); }
	virtual void SwitchMode( bool commander, bool force ) {}
	virtual void OverrideView( CViewSetup *pSetup ) {}
	virtual void CreateMove( float flInputSampleTime, CUserCmd *cmd ) {}
	virtual void LevelInit( const char *newmap ) { if ( g_pClientMode ) g_pClientMode->LevelInit( newmap ); }
	virtual void LevelShutdown( void ) { if ( g_pClientMode ) g_pClientMode->LevelShutdown(); }
};

static CInsTutorialModeManager g_InsModeManager;
IVModeManager *modemanager = &g_InsModeManager;

IClientMode *GetClientModeNormal()
{
	return &g_InsTutorialClientMode;
}
