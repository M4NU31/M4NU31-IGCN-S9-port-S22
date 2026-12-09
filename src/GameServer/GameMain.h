// ------------------------------
// Decompiled by Deathway
// Date : 2007-03-09
// ------------------------------
//------------------------------------------
// GameMain.h
//------------------------------------------

#ifndef GAMEMAIN_H
#define	GAMEMAIN_H

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "wsJoinServerCli.h"
#include "wsGameServer.h"
#include "DirPath.h"
#include "MapClass.h"
#include "classdef.h"
#include "CLoginCount.h"
#include "DragonEvent.h"
#include "AttackEvent.h"
#include "WhisperCash.h"
#include "WzUdp.h"
#include "giocp.h"
#include "MonsterAttr.h"
#include "MonsterSetBase.h"
#include "PartyClass.h"
#include "LogToFile.h"
#include "CastleSiege.h"
#include "CastleDeepEvent.h"
#include "Crywolf.h"

struct PMSG_FRIEND_STATE
{
	PBMSG_HEAD h;	// C1:C4
	char Name[10];	// 3
	BYTE State;	// D
};

enum MU_EVENT_TYPE {
	MU_EVENT_ALL = 0x0,
	MU_EVENT_DEVILSQUARE = 0x1,
	MU_EVENT_BLOODCASTLE = 0x2,
	MU_EVENT_ATTACKEVENTTROOP = 0x3,
	MU_EVENT_GOLDENTROOP = 0x4,
	MU_EVENT_WHITEMAGETROOP = 0x5,
	MU_EVENT_LOVEPANGPANG = 0x6,
	MU_EVENT_FIRECRACKER = 0x7,
	MU_EVENT_MEDALION = 0x8,
	MU_EVENT_XMASSTAR = 0x9,
	MU_EVENT_HEARTOFLOVE = 0xa,
	MU_EVENT_SAY_HAPPYNEWYEAR = 0xb,
	MU_EVENT_SAY_MERRYXMAS = 0xc,
	MU_EVENT_CHAOSCASTLE = 0xd,
	MU_EVENT_CHRISTMAS_RIBBONBOX = 0xe,
	MU_EVENT_VALENTINESDAY_CHOCOLATEBOX = 0xf,
	MU_EVENT_WHITEDAY_CANDYBOX = 0x10,
	MU_EVENT_ILLUSION_TEMPLE = 0x11,
	MU_EVENT_CHERRY_BLOSSOM = 0x12
};

enum MU_EVENT_RELOAD 
{
	EVENT_BC = 0,
	EVENT_DS = 1,
	EVENT_CC = 2,
	EVENT_IT = 3,
	EVENT_CS = 4,
	EVENT_DEEP = 5,
	EVENT_CW = 6,
	EVENT_KANTURU = 7,
	EVENT_RAKLION = 8,
	EVENT_DG = 9,
	EVENT_IF = 10,
	EVENT_RING = 11,
	EVENT_XMAS = 12,
	EVENT_ARCA = 13,
	EVENT_ACHERON  = 14,
	EVENT_CCF = 15,
	EVENT_DSF = 16,
	EVENT_BOSSBATTLE = 17
};

enum MU_ETC_TYPE {
	MU_ETC_ALL = 0x0,
	MU_ETC_CREATECHARACTER = 0x1,
	MU_ETC_GUILD = 0x2,
	MU_ETC_TRADE = 0x3,
	MU_ETC_USECHAOSBOX = 0x4,
	MU_ETC_PERSONALSHOP = 0x5,
	MU_ETC_PKITEMDROP = 0x6,
	MU_ETC_ITEMDROPRATE = 0x7,
	MU_ETC_SPEEDHACK = 0x8,
};

enum GAMESERVER_PLAY_TYPE {
	GS_PLAY_PVP = 0,
	GS_PLAY_NONPVP = 1,
	GS_PLAY_GOLD_PVP = 2,
	GS_PLAY_GOLD_NONPVP = 3
};

extern BOOL JoinServerConnected;
extern BOOL DataServerConnected;
extern BOOL GameServerCreated;
extern BOOL IsEventChipServerConnected;
extern CDragonEvent * DragonEvent;
extern CAttackEvent * AttackEvent;

extern BOOL SpeedHackPlayerBlock;
extern int	gCheckSumSwitch;
extern int  gSpeedHackPenalty;
extern BOOL gEnableEventNPCTalk;
extern BOOL gEnableServerDivision;
extern char gStalkProtocolId[11];
extern BOOL gXMasEvent;
extern BOOL gFireCrackerEvent;
extern BOOL gHeartOfLoveEvent;
extern BOOL gMedalEvent;
extern BOOL gWriteSkillLog;
extern BOOL g_bStoneItemDrop;
extern int	g_iXmasEventLuckNumber1st;
extern int	g_iXmasEventLuckNumber2nd;
extern int g_iHiddenTreasureBoxOfflineRate;
extern BOOL bIsIgnorePacketSpeedHackDetect;
extern BOOL gIsKickDetecHackCountLimit;
extern BOOL gWriteChatLog;
extern BOOL gDisconnectHackUser;
extern BOOL GSInfoSendFlag;
//float gItemBuyPriceMultiplier;
//float gItemSellPriceMultiplier;
extern DWORD JoinServerDCTime;
extern CwsGameServer wsGServer;	// line : 213GameServer
extern wsJoinServerCli wsJServerCli;	// line : 214 Join Server
extern wsJoinServerCli wsDataCli;	// line : 215 DataServer
extern wsJoinServerCli wsExDbCli;	// line : 239 Extra DataBase Server
extern CDirPath gDirPath;	// line : 248 Directory Path
extern MapClass MapC[MAX_MAP_SLOT];	// line 249	// Map Manager (+ instance map slots)
extern char g_szMapAttrFile[MAX_NUMBER_MAP][65];
extern CMonsterAttr gMAttr;	// line 250
extern CMonsterSetBase gMSetBase;	// line 251
extern classdef DCInfo;	// line 252:
extern CWhisperCash WhisperCash;	// line 253
extern PartyClass gParty;	// line 254
extern CGuildClass Guild;	// line 265
extern WzUdp gUdpSoc;	// line 256
extern WzUdp gLauncherUdp;
extern CLoginCount gLCount[3];	// line 329
extern UINT64 * gLevelExperience;
extern char szGameServerExeSerial[24];
extern float gDarkSpiritAddExperience;
extern int  g_iUseCharacterAutoRecuperationSystem;
extern int  g_iCharacterRecuperationMaxLevel;
extern int g_iServerGroupGuildChatting;
extern int g_iServerGroupUnionChatting;
extern int g_iFenrirRepairRate;
extern int g_iFenrirDefaultMaxDurSmall;
extern int g_iFenrirElfMaxDurSmall;
extern int g_iFenrir_01Level_MixRate;
extern int g_iFenrir_02Level_MixRate;
extern int g_iFenrir_03Level_MixRate;
extern int g_iSkillDistanceCheck;
extern int g_iSkillDistanceCheckTemp;
extern int g_iSkillDistanceKick;
extern int g_iSkillDistanceKickCount;
extern int g_iSkillDiatanceKickCheckTime;
extern int g_iShadowPhantomMaxLevel;

extern int g_MaxStrength;
extern int g_MaxAgility;
extern int g_MaxVitality;
extern int g_MaxEnergy;
extern int g_MaxCommand;

extern DWORD dwgCheckSum[MAX_CHECKSUM_KEY];
extern DWORD  gItemNumberCount;
extern BOOL gStalkProtocol;
extern int  giKundunRefillHPSec;
extern int  giKundunRefillHP;
extern int  giKundunRefillHPAdd;
extern int  giKundunRefillHPTime;
extern int  giKundunHPLogSaveTime;
extern BOOL gUseNPGGChecksum;
extern int g_ShieldSystemOn;
extern int g_ShieldAutoRefillOn;
extern int g_ShieldAutoRefillOnSafeZone;
extern BOOL g_bShieldComboMissOptionOn;
extern int g_iShieldPotionLv1MixSuccessRate;
extern int g_iShieldPotionLv1MixMoney;
extern int g_iShieldPotionLv2MixSuccessRate;
extern int g_iShieldPotionLv2MixMoney;
extern int g_iShieldPotionLv3MixSuccessRate;
extern int g_iShieldPotionLv3MixMoney;
extern char szGameServerVersion[24];
extern char szClientVersion[8];
extern bool g_bClientVersionCheck;
extern BOOL bCanTrade;
extern BOOL bCanChaosBox;
extern BOOL bCanWarehouseLock;
extern BOOL gEnableBattleSoccer;
extern int  gLootingTime;
extern int gItemDisapearTime;
extern int  IsMultiWareHouse;
extern int  g_WareHouseCount;
extern BOOL gCreateCharacter;
extern BOOL gItemSerialCheck;
extern int  g_XMasEvent_ItemDropRateForStarOfXMas;
extern int  g_ItemDropRateForGoldMedal;
extern int  g_ItemDropRateForSilverMedal;
extern int  gDQChaosSuccessRateLevel1;
extern int  gDQChaosSuccessRateLevel2;
extern int  gDQChaosSuccessRateLevel3;
extern int  gDQChaosSuccessRateLevel4;
extern int  gDQChaosSuccessRateLevel5;
extern int  gDQChaosSuccessRateLevel6;
extern int	gDQChaosSuccessRateLevel7;
extern DWORD  gAttackSpeedTimeLimit;
extern DWORD  gHackCheckCount;
extern float gDecTimePerAttackSpeed;
extern int  gMinimumAttackSpeedTime;
extern int  gDetectedHackKickCount;
extern int  gQuestNPCTeleportTime;
extern int  gZenDurationTime;

extern char gIsDropCmd;


extern int gSetPartyExp2;
extern int gSetPartyExp3;
extern int gSetPartyExp4;
extern int gSetPartyExp5;
extern int gPartyExp1;
extern int gPartyExp2;
extern int gPartyExp3;
extern int gPartyExp4;
extern int gPartyExp5;


extern int gWeaponDefenseDamage;
extern int gWeaponAttackDamage;

extern CCastleSiege g_CastleSiege;
extern CCastleDeepEvent g_CastleDeepEvent;

extern CLogToFile * GMLog;
extern CLogToFile * MsgLog;
extern CLogToFile * TradeLog;
extern CLogToFile * AntiHackLog;

extern CLogToFile * AntiHackEventLog;	// fixed-field detections, see AntiHackEvent
void AntiHackEvent(LPOBJ lpObj, const char* szCheck, const char* szFormat, ...);
extern CLogToFile * BotShopLog;
extern CLogToFile * SerialCheck;
extern CLogToFile * TradePacketTraceLog;	// [Logs] TradePacketTrace: packets of the users while trading (dump 140401EC0)
extern CLogToFile * UserWatchTraceLog;	// [Logs] UserWatchTrace: packets of the users a GM watches (dump 1404020E0)

//------------------------------------------
// GameMain.cpp Functions - Prototypes List - Completed
//------------------------------------------
void GameMainInit(HWND hWnd);
int GetWarehouseUsedHowMuch(int UserLevel, BOOL IsLock);
void GraphPaint(HWND hWnd);
void GameMonsterAllAdd();
void GameMonsterAllCloseAndReLoad();
void AddBots();
void GameMainFree();
void gObjDisconnectWithReconnect();	// dump 140663D50, menu 32993
BOOL GMJoinServerConnect(char* ConnectServer, DWORD wMsg);
BOOL GMDataServerConnect(char* ConnectServer, WPARAM wMsg);
BOOL ExDataServerConnect(char* ConnectServer, DWORD wMsg);
BOOL GameMainServerCreate(DWORD sMsg, DWORD cMsg);
void GMServerMsgProc( WPARAM wParam, LPARAM lParam);
void GMClientMsgProc( WPARAM wParam, LPARAM lParam);
void GMJoinClientMsgProc(WPARAM wParam, LPARAM lParam);
void ExDataClientMsgProc(WPARAM wParam, LPARAM lParam);
void GMDataClientMsgProc(WPARAM wParam, LPARAM lParam);
void ReadCommonServerInfo();
void ReadAntiHackOriginal();
void GameServerInfoSendStop();
void GameServerInfoSendStart();
void GameServerInfoSend();
void CheckSumFileLoad(char * szCheckSum);
void SetEventTable();
void LoadMapFile();
int GetEventFlag();
void ReadEventInfo(MU_EVENT_TYPE eEventType);
void ReadGameEtcInfo(MU_ETC_TYPE eGameEtcType);
void ReloadEvent(MU_EVENT_RELOAD eReload);
void AuthClientMsgProc(WPARAM wParam, LPARAM lParam);
#endif

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

