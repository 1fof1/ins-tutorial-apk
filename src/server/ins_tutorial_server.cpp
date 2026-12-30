#include "cbase.h"
#include "player.h"
#include "basemultiplayerplayer.h"
#include "basecombatweapon.h"
#include "baseviewmodel.h"
#include "gamerules.h"
#include "gamerules_register.h"
#include "multiplay_gamerules.h"
#include "entitylist.h"
#include "in_buttons.h"
#include "util.h"
#include "game.h"
#include "gameinterface.h"
#include "player_command.h"
#include "gamemovement.h"
#include "igamemovement.h"
#include "ipredictionsystem.h"
#include "ammodef.h"
#include "weapon_parse.h"
#include "EventLog.h"
#include "voice_gamemgr.h"
#include "ins_tutorial_shared.h"

class CInsTutorialTarget;
class CInsTutorialPlayer;
class CInsTutorialGameRules;

extern CInsTutorialGameRules *g_pInsTutorialRules;

//-----------------------------------------------------------------------------
// Shootable tutorial target
//-----------------------------------------------------------------------------
class CInsTutorialTarget : public CBaseEntity
{
public:
	DECLARE_CLASS( CInsTutorialTarget, CBaseEntity );
	DECLARE_DATADESC();
	DECLARE_SERVERCLASS();

	void Spawn() OVERRIDE;
	int OnTakeDamage( const CTakeDamageInfo &info ) OVERRIDE;
	void HitThink();

	CNetworkVar( bool, m_bHit );
};

IMPLEMENT_SERVERCLASS_ST( CInsTutorialTarget, DT_InsTutorialTarget )
	SendPropBool( SENDINFO( m_bHit ) ),
END_SEND_TABLE()

LINK_ENTITY_TO_CLASS( ins_tutorial_target, CInsTutorialTarget );

BEGIN_DATADESC( CInsTutorialTarget )
	DEFINE_THINKFUNC( HitThink ),
	DEFINE_FIELD( m_bHit, FIELD_BOOLEAN ),
END_DATADESC()

void CInsTutorialTarget::Spawn()
{
	PrecacheModel( INS_TUTORIAL_TARGET_MODEL );
	SetModel( INS_TUTORIAL_TARGET_MODEL );
	SetSolid( SOLID_BBOX );
	SetSize( Vector( -14, -14, 0 ), Vector( 14, 14, 64 ) );
	m_takedamage = DAMAGE_YES;
	m_iHealth = 1;
	m_bHit = false;
}

void CInsTutorialTarget::HitThink()
{
	UTIL_Remove( this );
}

//-----------------------------------------------------------------------------
// Tutorial rifle given to the player
//-----------------------------------------------------------------------------
class CInsTutorialWeapon : public CBaseCombatWeapon
{
public:
	DECLARE_CLASS( CInsTutorialWeapon, CBaseCombatWeapon );
	DECLARE_DATADESC();
	DECLARE_SERVERCLASS();

	void Spawn() OVERRIDE;
	bool Deploy() OVERRIDE;
	void PrimaryAttack() OVERRIDE;
	bool Reload() OVERRIDE;
	int GetMaxClip1() const OVERRIDE { return 30; }

private:
	float m_flReloadReady;
};

IMPLEMENT_SERVERCLASS_ST( CInsTutorialWeapon, DT_InsTutorialWeapon )
END_SEND_TABLE()

LINK_ENTITY_TO_CLASS( ins_tutorial_rifle, CInsTutorialWeapon );

BEGIN_DATADESC( CInsTutorialWeapon )
	DEFINE_FIELD( m_flReloadReady, FIELD_TIME ),
END_DATADESC()

void CInsTutorialWeapon::Spawn()
{
	PrecacheModel( INS_TUTORIAL_VIEWMODEL );
	PrecacheModel( INS_TUTORIAL_WORLDMODEL );
	BaseClass::Spawn();
	m_iClip1 = GetMaxClip1();
	m_iPrimaryAmmoType = -1;
	m_flReloadReady = 0.0f;
}

bool CInsTutorialWeapon::Deploy()
{
	CBasePlayer *pPlayer = ToBasePlayer( GetOwner() );
	if ( pPlayer )
	{
		CBaseViewModel *pViewModel = pPlayer->GetViewModel();
		if ( pViewModel )
			pViewModel->SetModel( INS_TUTORIAL_VIEWMODEL );
	}
	return BaseClass::Deploy();
}

void CInsTutorialWeapon::PrimaryAttack()
{
	CBasePlayer *pPlayer = ToBasePlayer( GetOwner() );
	if ( !pPlayer )
		return;

	if ( m_iClip1 <= 0 )
	{
		Reload();
		return;
	}

	m_iClip1--;
	m_flNextPrimaryAttack = gpGlobals->curtime + 0.14f;

	Vector vecOrigin = pPlayer->EyePosition();
	Vector vecDir;
	pPlayer->EyeVectors( &vecDir );

	trace_t tr;
	UTIL_TraceLine( vecOrigin, vecOrigin + vecDir * 8192.0f, MASK_SHOT, pPlayer, COLLISION_GROUP_NONE, &tr );

	if ( tr.m_pEnt )
	{
		CInsTutorialTarget *pTarget = dynamic_cast<CInsTutorialTarget *>( tr.m_pEnt );
		if ( pTarget )
		{
			CTakeDamageInfo info( this, pPlayer, 100.0f, DMG_BULLET );
			pTarget->TakeDamage( info );
		}
	}
}

bool CInsTutorialWeapon::Reload()
{
	if ( m_flReloadReady > gpGlobals->curtime )
		return true;

	m_flReloadReady = gpGlobals->curtime + 1.1f;
	m_flNextPrimaryAttack = gpGlobals->curtime + 1.1f;
	m_iClip1 = GetMaxClip1();
	return true;
}

//-----------------------------------------------------------------------------
// Tutorial game rules: drives the movement / look / shoot lesson state machine
//-----------------------------------------------------------------------------
class CInsTutorialGameRules : public CMultiplayRules
{
public:
	DECLARE_CLASS( CInsTutorialGameRules, CMultiplayRules );

	CInsTutorialGameRules();

	void LevelInitPostEntity() OVERRIDE;
	void Think() OVERRIDE;

	void OnPlayerActivity( CInsTutorialPlayer *pPlayer, float flMoved, float flTurned );
	void OnTargetHit( CInsTutorialTarget *pTarget );
	void Restart();

private:
	void SpawnTargets();

	int m_nStep;
	int m_nHits;
	float m_flMovedAccum;
	float m_flTurnedAccum;
	float m_flLastRestart;
	Vector m_vecStart;
	QAngle m_angStart;
};

CInsTutorialGameRules *g_pInsTutorialRules = NULL;

//-----------------------------------------------------------------------------
// Tutorial player
//-----------------------------------------------------------------------------
class CInsTutorialPlayer : public CBaseMultiplayerPlayer
{
public:
	DECLARE_CLASS( CInsTutorialPlayer, CBaseMultiplayerPlayer );
	DECLARE_SERVERCLASS();

	void Spawn() OVERRIDE;
	void PostThink() OVERRIDE;

	CNetworkVar( int, m_nTutorialStep );
	CNetworkVar( int, m_nTutorialHits );

private:
	Vector m_vecLastOrigin;
	QAngle m_angLastEyes;
};

IMPLEMENT_SERVERCLASS_ST( CInsTutorialPlayer, DT_InsTutorialPlayer )
	SendPropInt( SENDINFO( m_nTutorialStep ), 3, SPROP_UNSIGNED ),
	SendPropInt( SENDINFO( m_nTutorialHits ), 4, SPROP_UNSIGNED ),
END_SEND_TABLE()

LINK_ENTITY_TO_CLASS( player, CInsTutorialPlayer );

void CInsTutorialPlayer::Spawn()
{
	BaseClass::Spawn();
	m_vecLastOrigin = GetAbsOrigin();
	m_angLastEyes = EyeAngles();
	m_nTutorialStep = INS_TUT_STEP_MOVE;
	m_nTutorialHits = 0;
	GiveNamedItem( INS_TUTORIAL_WEAPON_CLASS );
}

void CInsTutorialPlayer::PostThink()
{
	BaseClass::PostThink();

	float flMoved = ( GetAbsOrigin() - m_vecLastOrigin ).Length();
	float flTurned = ( EyeAngles() - m_angLastEyes ).Length();
	m_vecLastOrigin = GetAbsOrigin();
	m_angLastEyes = EyeAngles();

	if ( g_pInsTutorialRules )
		g_pInsTutorialRules->OnPlayerActivity( this, flMoved, flTurned );
}

//-----------------------------------------------------------------------------
// Game rules registration
//-----------------------------------------------------------------------------
CInsTutorialGameRules::CInsTutorialGameRules()
{
	g_pInsTutorialRules = this;
	m_nStep = INS_TUT_STEP_MOVE;
	m_nHits = 0;
	m_flMovedAccum = 0.0f;
	m_flTurnedAccum = 0.0f;
	m_flLastRestart = 0.0f;
	m_vecStart = Vector( INS_TUTORIAL_FALLBACK_ORIGIN );
	m_angStart = QAngle( INS_TUTORIAL_FALLBACK_ANGLES );
}

REGISTER_GAMERULES_CLASS( CInsTutorialGameRules );

void InstallGameRules()
{
	CreateGameRulesObject( "CInsTutorialGameRules" );
}

void CInsTutorialGameRules::LevelInitPostEntity()
{
	BaseClass::LevelInitPostEntity();

	CBaseEntity *pStart = gEntList.FindEntityByClassname( NULL, "info_player_start" );
	if ( pStart )
	{
		m_vecStart = pStart->GetAbsOrigin();
		m_angStart = pStart->GetAbsAngles();
	}
	else
	{
		m_vecStart = Vector( INS_TUTORIAL_FALLBACK_ORIGIN );
		m_angStart = QAngle( INS_TUTORIAL_FALLBACK_ANGLES );
	}

	m_flLastRestart = 0.0f;
	Restart();
}

void CInsTutorialGameRules::Restart()
{
	m_nStep = INS_TUT_STEP_MOVE;
	m_nHits = 0;
	m_flMovedAccum = 0.0f;
	m_flTurnedAccum = 0.0f;

	CBaseEntity *pEnt = gEntList.FindEntityByClassname( NULL, INS_TUTORIAL_TARGET_CLASS );
	while ( pEnt )
	{
		CBaseEntity *pNext = gEntList.FindEntityByClassname( pEnt, INS_TUTORIAL_TARGET_CLASS );
		UTIL_Remove( pEnt );
		pEnt = pNext;
	}
}

void CInsTutorialGameRules::SpawnTargets()
{
	Vector vecForward;
	Vector vecRight;
	AngleVectors( m_angStart, &vecForward, &vecRight, NULL );

	for ( int i = 0; i < INS_TUTORIAL_TARGET_COUNT; ++i )
	{
		float flDist = 220.0f + i * 110.0f;
		float flSide = ( i - 1 ) * 55.0f;
		Vector vecPos = m_vecStart + vecForward * flDist + vecRight * flSide + Vector( 0, 0, 36 );

		CInsTutorialTarget *pTarget = (CInsTutorialTarget *)CreateEntityByName( INS_TUTORIAL_TARGET_CLASS );
		if ( !pTarget )
			continue;

		DispatchSpawn( pTarget );
		pTarget->SetAbsOrigin( vecPos );
		pTarget->Activate();
	}
}

void CInsTutorialGameRules::OnPlayerActivity( CInsTutorialPlayer *pPlayer, float flMoved, float flTurned )
{
	if ( m_nStep == INS_TUT_STEP_MOVE )
	{
		m_flMovedAccum += flMoved;
		if ( m_flMovedAccum >= INS_TUTORIAL_MOVE_DIST )
		{
			m_nStep = INS_TUT_STEP_LOOK;
			m_flMovedAccum = 0.0f;
			m_flTurnedAccum = 0.0f;
		}
	}
	else if ( m_nStep == INS_TUT_STEP_LOOK )
	{
		m_flTurnedAccum += flTurned;
		if ( m_flTurnedAccum >= INS_TUTORIAL_TURN_ANGLE )
		{
			m_nStep = INS_TUT_STEP_SHOOT;
			SpawnTargets();
		}
	}
}

void CInsTutorialGameRules::OnTargetHit( CInsTutorialTarget *pTarget )
{
	if ( m_nStep != INS_TUT_STEP_SHOOT )
		return;

	m_nHits++;
	if ( m_nHits >= INS_TUTORIAL_TARGET_COUNT )
		m_nStep = INS_TUT_STEP_DONE;
}

void CInsTutorialGameRules::Think()
{
	BaseClass::Think();

	CInsTutorialPlayer *pPlayer = dynamic_cast<CInsTutorialPlayer *>( UTIL_GetLocalPlayer() );
	if ( !pPlayer )
		return;

	if ( ( pPlayer->m_nButtons & IN_RELOAD ) && gpGlobals->curtime - m_flLastRestart > 1.0f )
	{
		m_flLastRestart = gpGlobals->curtime;
		Restart();
	}

	pPlayer->m_nTutorialStep = m_nStep;
	pPlayer->m_nTutorialHits = m_nHits;
}

int CInsTutorialTarget::OnTakeDamage( const CTakeDamageInfo &info )
{
	if ( m_bHit )
		return 0;

	m_bHit = true;
	m_iHealth = 0;
	SetThink( &CInsTutorialTarget::HitThink );
	SetNextThink( gpGlobals->curtime + 0.6f );

	if ( g_pInsTutorialRules )
		g_pInsTutorialRules->OnTargetHit( this );

	return 1;
}

//-----------------------------------------------------------------------------
// Game module glue normally supplied by each Source mod's *_client.cpp
//-----------------------------------------------------------------------------
static CMoveData g_InsTutorialMoveData;
CMoveData *g_pMoveData = &g_InsTutorialMoveData;

static CGameMovement g_InsTutorialGameMovement;
IGameMovement *g_pGameMovement = &g_InsTutorialGameMovement;

IPredictionSystem *IPredictionSystem::g_pPredictionSystems = NULL;

static CPlayerMove g_InsTutorialPlayerMove;
CPlayerMove *PlayerMove()
{
	return &g_InsTutorialPlayerMove;
}

class CInsTutorialVoiceMgrHelper : public IVoiceGameMgrHelper
{
public:
	virtual bool CanPlayerHearPlayer( CBasePlayer *pListener, CBasePlayer *pTalker, bool &bProximity )
	{
		return true;
	}
};
static CInsTutorialVoiceMgrHelper g_InsTutorialVoiceHelper;
IVoiceGameMgrHelper *g_pVoiceGameMgrHelper = &g_InsTutorialVoiceHelper;

class CInsTutorialEventLog : public CEventLog
{
public:
	virtual ~CInsTutorialEventLog() {}
};
static CInsTutorialEventLog g_InsTutorialEventLog;
IGameSystem *GameLogSystem()
{
	return &g_InsTutorialEventLog;
}

CAmmoDef *GetAmmoDef()
{
	static CAmmoDef def;
	static bool bInitted = false;
	if ( !bInitted )
	{
		bInitted = true;
		def.AddAmmoType( "bullets", DMG_BULLET, TRACER_LINE, 0, 0, 1, 1, 0 );
	}
	return &def;
}

FileWeaponInfo_t *CreateWeaponInfo()
{
	return new FileWeaponInfo_t;
}

void InitBodyQue()
{
}

void RegisterUserMessages()
{
}

void ClientGamePrecache( void )
{
	CBaseEntity::PrecacheModel( INS_TUTORIAL_TARGET_MODEL );
	CBaseEntity::PrecacheModel( INS_TUTORIAL_VIEWMODEL );
	CBaseEntity::PrecacheModel( INS_TUTORIAL_WORLDMODEL );
}

const char *GetGameDescription()
{
	if ( g_pGameRules )
		return g_pGameRules->GetGameDescription();
	return "Insurgency Tutorial";
}

void ClientPutInServer( edict_t *pEdict, const char *playername )
{
	CInsTutorialPlayer *pPlayer = (CInsTutorialPlayer *)CBasePlayer::CreatePlayer( "player", pEdict );
	if ( pPlayer )
		pPlayer->SetPlayerName( playername );
}

void ClientActive( edict_t *pEdict, bool bLoadGame )
{
	CInsTutorialPlayer *pPlayer = dynamic_cast<CInsTutorialPlayer *>( CBaseEntity::Instance( pEdict ) );
	if ( pPlayer )
	{
		pPlayer->InitialSpawn();
		pPlayer->Spawn();
	}
}

void respawn( CBaseEntity *pEdict, bool fCopyCorpse )
{
	if ( !pEdict )
		return;
	if ( fCopyCorpse )
	{
		CBasePlayer *pPlayer = dynamic_cast<CBasePlayer *>( pEdict );
		if ( pPlayer )
			pPlayer->CreateCorpse();
	}
	pEdict->Spawn();
}

void GameStartFrame( void )
{
	if ( g_pGameRules )
		g_pGameRules->Think();
}

void CServerGameClients::GetPlayerLimits( int &minplayers, int &maxplayers, int &defaultMaxPlayers ) const
{
	minplayers = 1;
	maxplayers = MAX_PLAYERS;
	defaultMaxPlayers = 1;
}

void CServerGameDLL::LevelInit_ParseAllEntities( const char *pMapEntities )
{
}
