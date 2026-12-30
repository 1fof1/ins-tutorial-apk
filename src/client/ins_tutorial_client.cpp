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
#include "input.h"
#include "ivmodemanager.h"
#include "prediction.h"
#include "gamemovement.h"
#include "ammodef.h"
#include "usermessages.h"
#include "ins_tutorial_shared.h"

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

static CInput g_InsInput;
IInput *input = ( IInput * )&g_InsInput;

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
