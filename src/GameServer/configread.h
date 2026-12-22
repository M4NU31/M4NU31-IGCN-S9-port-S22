//////////////////////////////////////////////////////////////////////
// configread.h
#ifndef CONFIGREAD_H
#define CONFIGREAD_H

#include "classdef.h"
#include "TLog.h"
#include "MuLua.h"
#include "MapClass.h"

enum SERVER_TYPE
{
	SERVER_NORMAL = 0,
	SERVER_CASTLE = 1,
	SERVER_ARCA = 2,
	SERVER_MARKET = 3,
	SERVER_BATTLECORE = 4,
	SERVER_INSTANCE = 5	// Labyrinth of Dimensions, Imperial Guardian, 4th / 5th class quests
};

enum SERVER_EVENT_TYPE	// GameServer.ini ServerEventType (dump g_ConfigRead+0x48), sent to the Data / ExData / JoinServer as PlayMode
{
	SERVER_EVENT_NORMAL = 0,
	SERVER_EVENT_MANUALPLAY = 1,	// weekly play time limit ([ManualPlayServer] of Common.ini), DefaultClassType_ManualPlay
	SERVER_EVENT_SPEEDSERVER = 2,	// DefaultClassType_SpeedServer, no Doppelganger / ITR, lighter item requirements
};

enum MU_EVENT_TABLE
{
	EV_TABLE_BC = 0,
	EV_TABLE_DS = 1,
	EV_TABLE_CC = 2,
	EV_TABLE_IT = 3,
	EV_TABLE_CS = 4,
	EV_TABLE_DEEP = 5,
	EV_TABLE_CW = 6,
	EV_TABLE_KANTURU = 7,
	EV_TABLE_RAKLION = 8,
	EV_TABLE_DG = 9,
	EV_TABLE_IF = 10,
	EV_TABLE_RING = 11,
	EV_TABLE_XMAS = 12,
	EV_TABLE_ARCA = 13,
	EV_TABLE_ACHERON = 14,
	EV_TABLE_CCF = 15,
	EV_TABLE_DSF = 16,
	EV_TABLE_LMS = 17,
	EV_TABLE_ITL = 18,
	EV_TABLE_DSN = 19,	// Tormented Square Battle run (dump table +0x105, DSNEventInit)
	EV_TABLE_MAX
};

// S22 GameServer.ini [Logs] channels (dump 1402A4ED0, names at 1409C0A80): <Name>Create (default 1) and <Name>Path (default .\Log).
// DebugLog (only with GameServerInfo DebugLog) and PathTrace (CPathTrace) keep their own readers
enum LOG_CHANNEL
{
	LOG_CHANNEL_MAIN = 0,	// Log
	LOG_CHANNEL_CASHSHOP = 1,
	LOG_CHANNEL_CHARSAVE = 2,
	LOG_CHANNEL_COMMAND = 3,
	LOG_CHANNEL_SERVERSTATE = 4,
	LOG_CHANNEL_MESSAGE = 5,
	LOG_CHANNEL_TRADE = 6,
	LOG_CHANNEL_GM = 7,
	LOG_CHANNEL_ANTIHACK = 8,
	LOG_CHANNEL_BOTSHOP = 9,
	LOG_CHANNEL_SERIALCHECK = 10,
	LOG_CHANNEL_PERSONALSTORE = 11,
	LOG_CHANNEL_TRADEPACKETTRACE = 12,	// ProtocolCore while trading (dump 140401EC0)
	LOG_CHANNEL_USERWATCHTRACE = 13,	// ProtocolCore of a user watched by a GM (dump 1404020E0)
	LOG_CHANNEL_ANTIFLOOD = 14,
	LOG_CHANNEL_ITEMBANK = 15,
	MAX_LOG_CHANNEL = 16
};

struct SERVER_CONFIG
{
public:

	void SetEventTable();
	void ReadServerInfo(bool bObjInit);
	bool GetStateFromEventTable(int iServerType, int iEventType) { return this->bEventTable[iServerType][iEventType]; }

	char * GetServerName() { return this->szServerName; }

	int GetGameServerCode() { return this->iGameServerCode; }
	bool IsTestServer() { return this->bIsTestServer; }
	bool IsConnectMemberUse() { return this->bIsConnectMemberUse; }
	bool IsNonPvP() { return this->bIsNonPvP; }
	int GetServerType() { return this->iServerType; }
	int GetServerEventType() { return this->iServerEventType; }
	const char * GetPlayModeFolder();	// the ManualPlay / SpeedServer data folder of the server event type, NULL on a normal server
	const char * GetMapServerInfoPath() { return this->szMapServerInfoPath; }
	const char * GetVipSystemPath() { return this->szVipSystemPath; }

	int GetObjectMax() { return this->iObjectMax; }
	int GetObjectMaxMonster() { return this->iObjectMaxMonster; }
	int GetObjectMaxUser() { return this->iObjectMaxUser; }
	int GetObjectMaxOnlineUser() { return this->iObjectMaxOnlineUser; }
	int GetObjectMaxQueueUser() { return this->iObjectMaxQueueUser; }
	int GetMinQueueTime() { return this->iMinQueueTime; }
	int GetMaxQueueTime() { return this->iMaxQueueTime; }
	bool IsQueueDebugLog() { return this->bQueueDebugLog; }
	int GetObjectMaxItem() { return this->iObjectMaxItem; }
	int GetObjectMaxCallMonster() { return this->iObjectMaxCallMonster; }
	int GetObjectStartUserIndex() { return this->iObjectStartUserIndex; }

	char * GetJoinServerIP() { return this->szJoinServerIP; }
	char * GetDataServerIP() { return this->szDataServerIP; }
	char * GetExDBIP() { return this->szExDBIP; }
	char * GetConnectServerIP() { return this->szConnectServerIP; }

	int GetJoinServerPort() { return this->iJoinServerPort; }
	int GetDataServerPort() { return this->iDataServerPort; }
	int GetExDBPort() { return this->iExDBPort; }
	int GetConnectServerPort() { return this->iConnectServerPort; }
	int GetGameServerPort() { return this->iGameServerPort; }

	bool IsLogCreate() { return this->bLogCreate; }
	int GetLogMaxFileSize() { return this->iLogFileMaxSizeMB; }

	int GetHWIDUseLimit() { return this->iHWIDUseLimit; }
	WORD GetIPLimitGeneral() { return this->wIPLimitGeneral; }
	WORD GetHWIDLimitGeneral() { return this->wHWIDLimitGeneral; }
	WORD GetIPLimitOffPlayer() { return this->wIPLimitOffPlayer; }
	WORD GetHWIDLimitOffPlayer() { return this->wHWIDLimitOffPlayer; }

	bool IsLogChannelCreate(int iChannel) { return this->bLogChannelCreate[iChannel]; }
	char * GetLogChannelPath(int iChannel) { return this->szLogChannelPath[iChannel]; }
	char * GetCashShopLogPath() { return this->szLogChannelPath[LOG_CHANNEL_CASHSHOP]; }
	char * GetUserSaveLogPath() { return this->szLogChannelPath[LOG_CHANNEL_CHARSAVE]; }
	char * GetCommandLogPath() { return this->szLogChannelPath[LOG_CHANNEL_COMMAND]; }
	char * GetServerLogPath() { return this->szLogChannelPath[LOG_CHANNEL_SERVERSTATE]; }
	char * GetGMLogPath() { return this->szLogChannelPath[LOG_CHANNEL_GM]; }
	char * GetTradeLogPath() { return this->szLogChannelPath[LOG_CHANNEL_TRADE]; }
	char * GetMsgLogPath() { return this->szLogChannelPath[LOG_CHANNEL_MESSAGE]; }
	char * GetAntiHackLogPath() { return this->szLogChannelPath[LOG_CHANNEL_ANTIHACK]; }
	char * GetBotShopLogPath() { return this->szLogChannelPath[LOG_CHANNEL_BOTSHOP]; }
	char * GetSerialCheckLogPath() { return this->szLogChannelPath[LOG_CHANNEL_SERIALCHECK]; }

private:
	char szServerName[50];
	int iGameServerCode;
	bool bIsTestServer;
	bool bIsConnectMemberUse;
	bool bIsNonPvP;
	int iServerType;
	int iServerEventType;	// dump server+0x40
	int iMinQueueTime;// GameServer.ini [LoginQueue] MinQueueTime, minutes, -1 off (dump 14135CFF0)
	int iMaxQueueTime;	// MaxQueueTime, minutes, -1 off (dump 14135CFF4)
	bool bQueueDebugLog;	// QueueDebugLog (dump 14135CFF8)

	int iObjectMax;
	int iObjectMaxMonster;
	int iObjectMaxUser;			// dump server+0x54: OnlinePlayerCount + QueuePlayerCount (user slots of gObj)
	int iObjectMaxOnlineUser;	// dump server+0x4C: OnlinePlayerCount (800)
	int iObjectMaxQueueUser;	// dump server+0x50: QueuePlayerCount (200)
	int iObjectMaxItem;
	int iObjectMaxCallMonster;
	int iObjectStartUserIndex;

	char szJoinServerIP[20];
	char szDataServerIP[20];
	char szExDBIP[20];
	char szConnectServerIP[20];

	int iJoinServerPort;
	int iDataServerPort;
	int iExDBPort;
	int iConnectServerPort;
	int iGameServerPort;

	bool bLogCreate;
	int iLogFileMaxSizeMB;

	int iHWIDUseLimit;
	WORD wIPLimitGeneral;
	WORD wHWIDLimitGeneral;
	WORD wIPLimitOffPlayer;
	WORD wHWIDLimitOffPlayer;

	char szMapServerInfoPath[MAX_PATH];	// GameServer.ini MapServerInfoFilePath (dump server+0xE8)
	char szVipSystemPath[MAX_PATH];	// VIPSystemFilePath (server+0x108)
	char szManualPlayFolder[MAX_PATH];	// ManualPlayServerFolderPath (server+0x128, 14135D0B0)
	char szSpeedServerFolder[MAX_PATH];	// SpeedServerFolderPath (server+0x148, 14135D0D0)

	bool bLogChannelCreate[MAX_LOG_CHANNEL];
	char szLogChannelPath[MAX_LOG_CHANNEL][100];

	bool bEventTable[SERVER_INSTANCE + 1][EV_TABLE_MAX];
};

struct POTION_CONFIG	// Common.ini [Potions], recovery rates in percent (dump g_ConfigRead+1209..1229)
{
	BYTE AppleRecRate;
	BYTE SmallHealingPotionRecRate;
	BYTE HealingPotionRecRate;
	BYTE LargeHealingPotionRecRate;
	BYTE EliteHealingPotionRecRate;
	BYTE SmallManaPotionRecRate;
	BYTE ManaPotionRecRate;
	BYTE LargeManaPotionRecRate;
	BYTE EliteManaPotionRecRate;
	BYTE HealPotionsRecBonus;
	BYTE ManaPotionsRecBonus;
	BYTE SmallComplexPotionShieldRecRate;
	BYTE SmallComplexPotionHPRecRate;
	BYTE ComplexPotionShieldRecRate;
	BYTE ComplexPotionHPRecRate;
	BYTE LargeComplexPotionShieldRecRate;
	BYTE LargeComplexPotionHPRecRate;
	BYTE SmallSDPotionRecRate;
	BYTE SDPotionRecRate;
	BYTE LargeSDPotionRecRate;
	BYTE EliteSDPotionRecRate;
};

// Common.ini [GuildBuff] (dump g_ConfigRead 14135D4D9..14135D4F0, read by the virtualized CConfigread::ReadConfig: the key
// strings GuildBuff / AddDefense / AddCriticalDamage / AddExcellentDamage / AddPvPDamage / AddMaxLife / AddExp are in the
// dump string pool, the shipped S22 Common.ini has no such section). Each value is per Guild.G_Buff level
// (CObjCalCharacter::CalcGuildBuff, 14058A750)
struct GUILD_BUFF_CONFIG
{
	bool bEnable;	// 14135D4D9 Enable
	int iAddDefense;	// 14135D4DC: defense % of the level
	int iAddCriticalDamage;	// 14135D4E0: critical damage % of the level
	int iAddExcellentDamage;	// 14135D4E4: excellent damage % of the level
	int iAddPvPDamage;	// 14135D4E8: PvP attack damage % of the level
	int iAddMaxLife;	// 14135D4EC: max life % of the level
	int iAddExp;	// 14135D4F0: exp per mille of the level (20 % at most)
};

struct COMMON_CONFIG
{
	POTION_CONFIG potion;
	GUILD_BUFF_CONFIG guildbuff;	// Common.ini [GuildBuff]
	int BossKillRewardUserType;	// [General] 0 last hit, 1 most damage
	int PartyExpScrollBaseAddExp;	// [General] PartyExpScrollBaseAddExp (dump 14135D450): base % of the party exp scroll buff 112
	short GuardTalkChance;	// [General] GuardSpeak_Chance, lang 677, 0 off
	short NPCSpeakMerryChristmasChance;	// [General] NPCSpeakMerryChristmas_Chance, lang 55, 0 off
	short NPCSpeakHappyNewYearChance;	// [General] NPCSpeakHappyNewYear_Chance, lang 56, 0 off
	bool WelcomeMessage;	// [General] WelcomeMessage: lang 678 at the game entry (dump g_ConfigRead+0x26B, JGGetCharacterInfo 1403B541A)
	BYTE EnterGameMessage;
	bool PKEnterEventAllow;
	BYTE AllianceMinGuildMember;
	BYTE AllianceMaxGuilds;
	BYTE PersonalShopMoneyType;
	int PacketLimit;
	bool SavePrivateChat;
	BYTE MaxGuildMember;	
	int SocketExcLimit;
	bool BlockTradeFFFFFFFFItems;
	bool AncHarmonyLimit;	
	int SoulLuckRate;
	int SoulNoLuckRate;
	int LifeRate;
	bool Is28Opt;	
	bool TradeBlock;
	bool EnableSellAllItems;
	int TradeExcItemLimit;
	int StoreExcItemLimit;
	int ShopExcItemLimit;
	bool FullOptionItemAllow[3][3];	// [earring / 4th wing / 5th wing][trade / personal store / sell to shop], CanTradeFull* / CanSellInStoreFull* / CanSellToShopFull*
	int FullOptionItemMaxOpt[3];	// CanSellTradeMaxOpt*
	int TradeHarmonyBlock;
	int Item380DropMap;
	int TempUserManagerClearDataTime;
	bool AllowGetLuckyItemGround;
	int LuckyItemDurabilityTime;
	int LuckyItemAllowUseJewels;
	int SpiritMapDropRate;
	int SpiritMapDropLevel;
	int GoldenDragonBoxCount;
	int GreatGoldenDragonBoxCount;
	int NewYearMonsterType[4];	// EventItemDrop.ini MonsterTypeLevel1..4: monsters of the New Year summons 14,210..213 (9.5: 647..650)
	bool AutoPartySet;
	bool bReconnectSystem;

	// S22 keys sent to the client in FA:A1 (dump 14061C670). The Common.ini reader is virtualized: the
	// g_ConfigRead offsets come from the packet and the ini order around the native users of the neighbours.
	bool AllowRepairLuckyItemDur0;	// [General], g_ConfigRead+776
	bool AllowExcellentOnLucky;	// [General], +786 (ReadConfig 14037805F)
	bool AllowCustomJewelOnLuckyItem;	// [General], +787 (ReadConfig 1403780AF)
	bool Display65kExt;	// [General] 65kDisplayExt, +1012 (right after the AgilityBugFix block of FA:A2)
	bool UseBlessSoulOnItems;	// [General], +1404 (CGUseItemRecv on Bless / Soul)
	int MaxInventoryExpansion;	// [General], not in the dump (it used a fixed 2): Magic Backpack (14,162) limit, 0..4
	bool CustomEventWindowMove;	// [joinmu], +1287: event window entry moves to a gate (GCReqmoveDevilSquare / BC, not on the market server)
	int CustomEventWindowMoveGateBC;	// +1288
	int CustomEventWindowMoveGateDS;	// +1292
	int LuckyCoinExchangeCount;	// [LuckyCoin] ExchangeCount, +928 (CGReqLuckyCoinTrade compares the request count)

	SYSTEMTIME EventEndDate;
	bool EventInventoryOpen;

	float AddZen;
	short MLPointPerLevel;
	WORD  MLMonsterMinLevel;	// S22 [General] MonsterMinLevelFor3rdClassMLExp (dump +0x332)
	WORD  MLMonsterMinLevel4th;	// S22 [General] MonsterMinLevelFor4thClassMLExp (dump +0x334): majestic characters (1405282B0)
	WORD  MLUserMaxLevel;
	WORD  MLMaxLevelFor3rdClass;	// S22 Common.ini MaxMasterLevelFor3rdClass
	WORD  MLMaxLevelFor4thClassPoint;	// S22 Common.ini MaxMasterLevelFor4thClassPoint
	WORD  UserMaxLevel;
	INT64 ManualPlayMaxTime;	// Common.ini [ManualPlayServer] MaxPlayTime, seconds a week (dump +0x588)
	int ManualPlayResetDayOfWeek;	// ResetDayOfWeek, 1 = Sunday .. 7 (dump +0x590)

	int PetEventBookMoonRabbitSpawnRate;
	int PetEventBookLuckyBagSpawnRate;
	int PetEventBookFireFlameSpawnRate;
	int PetEventBookGoldGoblinSpawnRate;

	bool GuildCreate;
	bool GuildDestroy;
	int GuildCreateLevel;
	bool CastleGuildDestroyLimit;
	bool FreeWarehouse;

	bool CancelItemSaleEnable;
	int CancelItemSaleMultipler;	// % added to the sell price of a restored item (CRestoreSoldItem +12)
	int CancelItemSaleExpiryTime;

	int XMasSantaMinReset;
	int XMasSantaFirstPrizeMaxCount;
	int XMasSantaSecondPrizeMaxCount;

	bool CheckValidItem;

	bool BossKillMessage;

	bool bHitHackDetection;
	int  iHitHackMaxAgility;

	bool joinmuIsDecreaseAllow;
	bool joinmuFruitRequireUnWearItem;
	bool joinmuDropItemUnderCharacter[MAX_TYPE_PLAYER];
	bool joinmuDurabilityDownDisable;

	bool IsJoinMu;
	bool joinmuSellPriceZero;
	int EnabledMuunTradePStore;	// [Custom] g_ConfigRead+0x524: Muuns can leave the Muun inventory for the inventory (market / trade)
	bool CSFakeOnlineMod;	// [Custom] g_ConfigRead+0x4DD: the load sent to the ConnectServer counts MaxUser / CSFakeOnlineDivisor
	int CSFakeOnlineDivisor;	// +0x4E0
	int MapServerAuthDelay;	// [SWITCHFIX] [General] MapServerAuthDelay, ms the destination GameServer of a map move waits before the join auth (default 5000, 500..10000)
	BYTE CloseGameDelayTime;	// [Custom] g_ConfigRead+0x578: seconds of the close count (gObjCloseSet)
	bool DropMonsterBagUnderChar;	// [Custom] +0x4B2: monster bag items drop under the killer
	int PostGPReward;	// [Custom] +0x51C: Goblin Points for using the post / global post command
	BYTE btEventTimerMessageRGB[3];	// [EventTimerCMD] +0x504 EventTimerMessageRed / Green / Blue
	int MaxMonStatGain;	// [Custom] g_ConfigRead+0x530: stat points a character can get from MonsterGP_Info.xml StatGain
	BYTE btMonStatRGB[3];	// +0x534 MonStatRed / MonStatGreen / MonStatBlue, color of the notice
	bool GensKillFirework;	// [Custom] g_ConfigRead+0x4A0: fireworks on the killer of a player of another gens family
	bool GensKillNotice;	// +0x4A1: notice 718 to everybody
	int PVPExpSteal;	// [Custom] +0x4FC: experience the killer takes from a player of another gens family
	bool IsmrDoc;	// [Custom] +0x4E4: master / 4th tree points without the master level condition, muun options 100 / 101 change the damage
	int IsKKSA;	// [Custom] +0x4E8, with KKSAComboMod = 1 the skills 1071 / 1072 three times in a row make a combo
	int KKSAComboMod;	// [Custom] +0x4EC
	int IsKimgyeson;	// [Custom] +0x4F0, 1: PvP Goblin Point reward, no damage stuck, global post type 0, +13..+15 mix notices
	int PVPMinReward;	// [Custom] +0x4F4: Goblin Points the killer takes from the victim with IsKimgyeson (random in [min, max))
	int PVPMaxReward;	// [Custom] +0x4F8
	bool GensPvPProtection;	// [Custom] g_ConfigRead+0x4A2: gens combat time (obj+5024) with penalties for leaving the fight
	int GensPvPProtectionTime;	// +0x4A4, seconds
	int GensPvPProtectionBanTime;	// +0x4A8, seconds of the account ban (logout / channel change in combat)
	int GensPvPProtectionContributionReduction;	// +0x4AC, % of the contribution lost
	bool BlockPartySameIP;	// [General] g_ConfigRead+0x53C: no party between two users of the same IP (texts 827 / 828)
	bool AllowSplitCashShopItems;	// [General] +0x2FC: cash shop / premium items can be split and bundled
	bool Keep4thResetAddStats;	// g_ConfigRead+0x540 (byte_14135D4C0): [Custom] Keep4thResetAddStats, the 4th tree reset keeps the added stats
	bool IsMasterExpPotionLevelUp;	// g_ConfigRead+0x502 (CGUseItemRecv 1406A125B / 1406A3DC9): 14,280 gives a full master level; reader virtualized, key = string 140A0C780
	bool MasterLevelUpNormalPoint;	// g_ConfigRead+0x520 (MasterLevelUp 140527EFA): a master level up also gives <class>LevelUpPoint; reader virtualized, key = string 140A0C7A0 (Common.ini [Custom] assumed)
	bool joinmuRemoveItemSellDropRestriction;

	// S22 Common.ini keys whose readers live in CConfigread::ReadConfig (dump 140375070, offsets from g_ConfigRead 14135CF80)
	bool GMEntryNotification;	// [General] +0x26C: lang 779 to the online players when a GM enters (JGGetCharacterInfo 1403B544D)
	int GMTypeEntryNotification;	// +0x270: Authority bits that must all be set
	int GMTypeEntryNotificationMinVipLevel;	// +0x274: VIP type whose level (CVipSystem::GetVipLevel) the receivers need, -1 any
	int GMTypeEntryNotificationMsgType;	// +0x278: GCServerMsgStringSend type, 0 golden, 1 blue
	bool MaxLevelReachedText;	// [General] +0x33E: lang 45 when the (master) level is at its maximum
	int MultiWarehouseSwitchDelay;	// [General] +0x3FC: seconds between two /ware switches (CGMMng 140412341)
	int SocketOptionLimit[3];	// [General] SocketOptionLimitShop / Trade / Store, +0x2C8..0x2D0: sockets that block the item (0 off)
	int SelfItemRepairMinLevel;	// [General] +0x3AC: level for the repair from the inventory (CGModifyRequestItem 1405E21D7)
	bool AllowGetBoundItemGround;	// [General] AllowToGetBoundItemFromGround, +0x30A (CGItemGetRequest 1405D2FDA)
	int AgilityBugFix[MAX_TYPE_PLAYER];	// [General] AgilityBugFix<class>, +0x3B4: FA:A2 value at the game entry (14061A9C0)
	int PartyMaxLevelGap;	// [General] +0x538: gObjExpParty 14066FD63, 0 off
	bool DisableDurDownTransfRing;	// [General] +0x548 (CItem::DurabilityDown 1406BA9DC, gObjChangeDurProc 14066DCBB)
	bool DisableDurDownWizardRing;	// [General] +0x549 (ring durability 14066D99F)
	bool OverrideDefense;	// [General] +0x557, FA:A1 byte 0x61
	bool ExpToolTipMod;	// [General] +0x57F, FA:A1 byte 0x80
	bool AllowExcellentOnSocket;	// [General] +0x311, FA:A1 byte 0x56 (not in the shipped Common.ini)
	BYTE BlessOfLightBuffMode;	// [General] +0x574: 1 keeps the Bless of Light buffs as period items (CGUseItemRecv, gObjClearBuffEffect)
	bool CanAttackGM;	// [General] +0x57D: players may attack Authority 0x20 characters (CObjAttack::Attack 140561B37)
	bool CanAttackAdmin;	// [General] +0x57E: players may attack Authority 2 characters (140561B11)
	bool IsGlory;	// [Custom] +0x556: loads AntiAFK.xml (14030DA50) and Monsters\MonsterStatCalcCustom.xml (14054ADF0, applied at the monster regen 140662A70)
	bool CustomLockCaoz;	// [Custom] +0x503: the security lock (/unlock) only blocks commands, the rest of the game goes on (PChatProc, PMoveProc, attacks, map move, item use)
	int HPRecoveryOptionLevel[7];	// [HPRecovery] OptionLevel1..7, +0x594..0x5AF (ReadConfig, virtualized block), FA:A1 0x84
	bool ShadowPhantomIgnoreChangeUp;	// [QuestNPC] +0x324 (Npc_Dialog 14056157E)
	bool BlockAlliedAttack;	// [Guilds] +0x518: no damage between members of the same guild / union (14056210C, 14057295A)
	int KalimaGateAppearanceTime;	// [Kalima] GateAppearanceTime, +0x3A4: seconds of the next floor gate (KalimaGateAct2 1404F035D)
	bool KalimaLeaveMode;	// [Kalima] +0x558: 1 moves the characters entering in Kalima to Devias (gObjSetCharacter 14065D666)
	bool EventBanner[5];	// [EventBanner] LunarRabbit / MerryChristmas / NewYear / Egg / Chicken, +0x4B4..0x4B8 (DGLoadEventInvenItem 1403C97D9)
	bool SwitchUIEnable;	// [SwitchUI] Enable, +0x4D4
	bool SwitchUIIsFree;	// [SwitchUI] IsFree, +0x4D5: free switch scroll buff 292 (gObjSetCharacter 140661119, gObjSetState 140686FF6)
	int MinCharLevelToAttackPowerChicken;	// [MiscEvents] +0x4D8 (CObjAttack::Attack 140562BCE)
	int SantaBuffValue[6];	// [SantaVillage] SantaBuff<Life/Mana/Damage/Defense/AttackSpeed/AGRecovery>Value, +0x370.. (NPC talk 14055E3E5)
	int SantaBuffTime[6];	// SantaBuff<...>Time
	bool ServerGroupWhisper;	// [General] +0x555 (140377DFB): 1 relays the whisper to a character that is not on this server to the ExDataServer (C1:53, CGChatWhisperRecv 1405CFE89)
	// [MonsterMove] (ReadConfig 1403796EB..1403797F8), improved monster movement of PathSystem.cpp
	bool PathSystem;	// PathSystem, +0x54A: 0 = the original movement
	bool ChaseAroundWalls;	// ChaseAroundWalls, +0x54B: chase the target when a path reaches the spot next to it (14042AD40)
	int ClientPathRange;	// ClientPathRange, +0x54C: tiles over the view range where the client path finder is copied, < 0 everywhere (14042B170)
	int StepDelay;	// StepDelay, +0x550: ms between a path and its first client step, never < 0
	bool PathPerfLog;	// PerfLog, +0x554: CPathTrace timings, one line per minute
	bool PathDebug;	// PathDebug (14037F770): the PathTrace log (MOVE / STEP / SIGHT lines)
};


struct POST
{
	bool bPostEnable;
	bool bGPostEnable;
	int iPostPrice;
	int iGPostPrice;
	WORD wPostLevel;
	WORD wGPostLevel;
	BYTE btPostColorRGB[3];
	BYTE btGPostColorRGB[3];
	DWORD dwPostCooldown;
	DWORD dwGPostCooldown;
	WORD wPostMinReset;	// dump word_14135D638, Lang 786
	WORD wGPostMinReset;	// dump word_14135D63A
};

// prices and limits of the hidden chat commands (dump g_ConfigRead +0x42C..+0x49C). The keys are S22 strings read by the
// virtualized CConfigread::ReadConfig; Common.ini [Custom] holds the Class*QuestChangeMinLevel ones of the same block
struct CUSTOM_COMMAND_CONFIG
{
	int iClassQuestMinLevel[4];	// Class2..5QuestChangeMinLevel (14135D3AC..3B8)
	int iClass5thQuestCreationCount;	// ClassQuest5thQuestRequireCreationCnt (14135D3BC)
	int iChangeClassCost;	// 14135D3C0
	int iChangeClassCoinType;	// 14135D3C4, coin types are 1-based (1 WCoin, 2 Goblin Point)
	int iOptionRemoveCoinType;	// 14135D3C8
	int iOptionRemoveCost;	// 14135D3CC
	int iTraceGPCoinType;	// 14135D3D0
	int iTraceGPCost;	// 14135D3D4, checked
	int iTraceGPComission;	// 14135D3D8, charged and given to the target
	int iClearInventoryCoinType;	// 14135D3DC
	int iClearInventoryCoinValue;	// 14135D3E0
	int iShopOpenCoinType;	// 14135D3E4
	int iShopOpenCoinValue;	// 14135D3E8
	int iWarehouseOpenCoinType;	// 14135D3EC
	int iWarehouseOpenCoinValue;	// 14135D3F0
	int iDecStatCoinType;	// 14135D3F4
	int iDecStatCoinValue;	// 14135D3F8
	int iCashShopGPTax;	// 14135D3FC CashShopGPTax: % of the price of each cash shop item (and of the hunt zone coin fee) paid in Goblin Points to the master of the castle owner guild
	int iHuntZoneCoinType;	// 14135D400 HuntZoneCoinType (1 WCoin, 2 Goblin Point)
	int iHuntZoneCoinValue;	// 14135D404 HuntZoneCoinValue: coins to enter the castle hunt zone (replaces the permission check)
	int iChangeZenValue;	// 14135D408 [Custom] ChangeGPValue: zen per goblin point (ChangeGPCMD)
	int iChangeGPValue;	// 14135D40C [Custom] ChangeZenValue: zen per goblin point (ChangeZENCMD)
	int iBuyStatCoinMaxPoint;	// 14135D410
	int iBuyStatCoinCoinPerPoint;	// 14135D414
	int iBuyStatGPMaxPoint;	// 14135D418
	int iBuyStatGPCoinPerPoint;	// 14135D41C
	bool bItemLockSystem;	// Common.ini [Custom] ItemLockSystem (byte_14135D481): the item lock code (AccountCharacter.ILC) and /itemlock
	int iPKDelayPKClearAfterPKSec;	// 14135D490 PKDelayPKClearAfterPKSec: /pkclear delay after a player kill (0 = no delays)
	int iPKClearCoolDownSec;	// 14135D494 PKClearCoolDownSec: /pkclear delay after a pk clear

	// Common.ini [AutoStatDistributionCMD] (dump 14135D254..14135D260)
	bool bAutoStatEnable;
	int iAutoStatMinVipType;
	int iAutoStatCoinType;	// 0 Zen, 1 WCoin, 2 Goblin Point, 3 Ruud
	int iAutoStatCost;
};

struct CHAT_COLORS
{
	BYTE btInfoMsg[3];
	BYTE btErrorMsg[3];
	BYTE btChatMsg[3];
	BYTE btWhisperMsg[3];
	BYTE btPartyMsg[3];
	BYTE btGuildMsg[3];
	BYTE btGensMsg[3];
	BYTE btAllianceMsg[3];
	BYTE btGMChatMsg[3];
};

struct ANTIHACK_CONFIG	// Data\AntiHack.ini (dump CConfigread 140380D80)
{
	bool AntiFloodEnable;	// [AntiFlood] Enable
	int AntiFloodConnectionLimit;	// [AntiFlood] ConnectionLimit
	bool EnabledAgiCheck;
	BYTE EnablePacketTimeCheck;
	DWORD PacketTimeMinTime;
	BYTE EnableHackDetectMessage;
	std::string HackDetectMessage;
	BYTE EnableAutoBanUserAccount;
	BYTE EnableAttackBlockInSafeZone;
	DWORD MainCRC;
	DWORD DLLCRC;
	DWORD PlayerCRC;
	DWORD SkillCRC;
	bool isInvalidDLLVersionDC;
	bool EnabledAntiRefTimeCheck;
	DWORD AntiRefCheckTime;
	DWORD AgilityDelayCheckTime;
	bool EnabledSkillCheckTime;
	bool EnabledSkillCheckDC;
	DWORD SkillCheckWrongCastsToDC;
	bool EnabledSkillCheckDebugMode;
	bool AntiHackBreachDisconnectUser;
	bool AntiHackRecvHookProtect;
	bool EnableAttackSerialization;	// key of CGAttack (dump 1405F3AF0)
	bool EnableFPSHackDetection;	// FA:F0 reports (dump 14061AE60, CConfigread+2336)
	bool DisconnectFPSHack;	// FPS over 25 (CConfigread+2337)
	DWORD PotionDelayTime[MAX_POTION_DELAY_TYPE];
	bool EnablePositionCheck;	// RecvPositionSetProc, 7 tiles
	bool EnableMoveTileCheck;	// PMoveProc, 15 tiles
	bool EnableCheckComboDelay;
	DWORD CheckComboDelayTime;
	bool EnableSpeedHackTable;	// CAttackSpeedData
	bool SpeedHackTableDebugLog;
	bool DisableTableonHighAttackSpeed;
	int SpeedHackTableMode;	// 0 table, 1 table + model log, 2 model
	int SpeedHackDataTolerance;	// percent of the client time
	int SpeedHackDataSpeedMargin;
	int SpeedHackDataBurstCredit;	// ms
	bool SpeedHackDataTrace;	// g_ConfigRead+0x1988: [AttackSpeedTrace] log of the model and of the attack packets
	std::string SpeedHackDataTraceCharacter;	// +0x19A0: only this character (empty = everybody)
	bool WalkSpeedCheck;	// dump 1406A2640
	int WalkSpeedErrorDistance;
	bool WalkSpeedCheckKick;
	bool WalkSpeedAutoBan;
	bool BeAttackSkillCheck;	// dump 1406A2920
	int BeAttackMagicCountExcessLimit;
	int BeAttackDurationKeyExcessLimit;
	int BeAttackSkillTimerReset;	// seconds
	bool BeAttackSkillCheckKick;
	bool BeAttackSkillCheckBan;
	int BeAttackEffectPositionCheckMaxCount;
	bool EnableClientScan;	// g_ConfigRead+6620, client side only (FA:A1)
	bool BlockVirtualMachine;	// g_ConfigRead+6656, client side only (FA:A1)
};

#define MAX_MUBOT_CHARGE_RANGE	5

struct MUBOT_CONFIG	// Data\MuHelper.xml <Helper>, dump CMuHelperSystem
{
	bool enable;
	int minlevel;	// Level + MasterLevel
	int viplevel;	// -1 everybody
	int chargeinterval;	// minutes
	float generalmultiplier;
	float discountmultiplier;
	float eventmultiplier;
	int maxusetime;	// minutes
	float chargerate[MAX_MUBOT_CHARGE_RANGE];
	int rangemin[MAX_MUBOT_CHARGE_RANGE];
	int rangemax[MAX_MUBOT_CHARGE_RANGE];
};

#define MAX_NORMAL_EXP_POTION	4
#define MAX_MASTER_EXP_POTION	6

struct GENERIC_ITEM_SETTINGS	// Items\GenericItemSettings.xml
{
	INT64 NormalExpPotionExp[MAX_NORMAL_EXP_POTION];	// 14,269..272, -1 disabled
	INT64 MasterExpPotionExp[MAX_MASTER_EXP_POTION];	// 14,273..276, 14,279, 14,280
	bool ExpPotionMultipleLevelUp;	// g_ConfigRead+13016 (dump 1406A10D0)
	bool ExpPotionUseAnyChangeUp;	// g_ConfigRead+13017, sent in FA:A1
};

#define MAX_CUSTOM_ITEM_LEVEL	16

struct CUSTOM_ITEM_LEVEL_MOD	// Items\CustomItemLevelMod.xml (dump g_ConfigRead+0x3294..+0x32D5, loader 140383C70)
{
	bool Enable;	// true only when the file loads and every Lvl is 0..15
	WORD AttackPowerLevelMod[MAX_CUSTOM_ITEM_LEVEL];	// Percentraise of m_DamageMin/m_DamageMax by item level
	WORD DefenseLevelMod[MAX_CUSTOM_ITEM_LEVEL];	// Percentraise of m_Defense by item level
};

struct CONFIG_STRUCT
{
	COMMON_CONFIG common;
	POST post;
	CUSTOM_COMMAND_CONFIG cmd;
	MUBOT_CONFIG mubot;	// MuHelper.xml
	CHAT_COLORS chatcolor;
	GENERIC_ITEM_SETTINGS item;
	CUSTOM_ITEM_LEVEL_MOD itemlevelmod;	// Items\CustomItemLevelMod.xml
};

struct CHAOS_MACHINE
{
	BYTE DarkHorseMix;
	BYTE DarkRavenMix;

	BYTE BlessPotionMix;
	BYTE SoulPotionMix;
	BYTE LifeStoneMix;
	BYTE CastleLordMix;

	BYTE Fenrir1stLevel;
	BYTE Fenrir2ndLevel;
	BYTE Fenrir3rdLevel;

	BYTE DSDefault;
	BYTE DS1;
	BYTE DS2;
	BYTE DS3;
	BYTE DS4;
	BYTE DS5;
	BYTE DS6;
	BYTE DS7;

	BYTE DinorantMix;

	BYTE ITMix;

	BYTE SocketWeaponMaxRate;
	int SocketWeaponRequireMoney;


	// S22 ChaosBox.ini, sent in FA:A1
	bool IsElementalBoxMix;	// [Lahap] g_ConfigRead+0x1A73: elemental box mix (14,351) at Lahap
	bool MasteryUpgradeEvent;	// [Event] +0x1A8C: a failed +10..+11 mix keeps the mastery item at +0 (banner 18)
	bool PentagramUpgradeEvent;	// [Event] +0x1A8D: same for pentagrams (banner 20)
	bool AllowTOCAWithTOL;	// [Common], g_ConfigRead+6776
	bool AllowETOCAWithETOL;	// [Common], +6777
	bool SpellStoneAllowMixAllItem;	// [SpellStone] AllowMixAllItem, +6798
	BYTE SpellStoneCreateCount[4];	// [SpellStone] StoneCreateCountNormal / Exc / Anc / Mastery, +6799..6802
	BYTE SpellStoneCreateItemMinLevel;	// +6803
	BYTE SpellStoneCreateItemMinOption;	// +6804
	int SpellStoneMixRequireMoney;	// +6808
	int ArtifactFragmentCount;	// [Artifact] SpiderFragmentCount, dword_14135E9FC
	int ArtifactJoCCount;	// SpiderJoCCount, dword_14135EA00
	int ArtifactSuccessRate;	// SpiderSuccessRate, dword_14135EA04
	int ArtifactReqMoney;	// SpiderReqMoney, dword_14135EA08
};

enum PET_DAMAGE_TYPES
{
	DAMAGE_OFF_ANGEL = 0,
	DAMAGE_OFF_SATAN = 1,
	DAMAGE_OFF_UNIRIA = 2,
	DAMAGE_OFF_DINORANT = 3,
	DAMAGE_OFF_DLHORSE = 4,
	DAMAGE_OFF_RAVEN = 5,
	DAMAGE_OFF_FENRIR = 6,
	DAMAGE_OFF_DEMON = 7,
	DAMAGE_OFF_SPIRIT_ANGEL = 8,
	DAMAGE_OFF_RUDOLF = 9,
	DAMAGE_OFF_PANDA = 10,
	DAMAGE_OFF_UNICORN = 11,
	DAMAGE_OFF_SKELETON = 12,
	DAMAGE_OFF_MUUN = 13,
	DAMAGE_OFF_GUARDIAN = 14,	// guardian mounts (ItemList KindB 79)
	MAX_DAMAGE_OFF_PET = 15
};
	
struct PETCONFIG
{
	WORD GoldFenrirDefenseRise;
	WORD GoldFenrirAttackRise;
	WORD GoldFenrirDurabilityRate;

	WORD RedFenrirAddExp;
	WORD BlueFenrirAddExp;
	WORD BlackFenrirAddExp;
	WORD GoldFenrirAddExp;
	int PetRideDelay;	// [Pet] seconds between two pet rides (C2S 4E:11)
	bool UseMountWithGuardian;	// [Pet] ride pet and guardian mount at the same time (dump g_ConfigRead+7096)

	WORD WizardRingAddDamage;
	WORD WizardRingAddMagicDamage;
	WORD WizardRingAddAttackSpeed;

	WORD LethalRingAddDamage;
	WORD LethalRingAddMagicDamage;
	WORD LethalRingAddAttackSpeed;

	WORD UnicornAddDefense;

	WORD EliteSkeletonPetAddDamage;
	WORD EliteSkeletonPetAddAttackSpeed;

	WORD EliteSkeletonRingAddDefense;

	WORD ChristmasRingAddDamage;
	WORD ChristmasRingAddMagicDamage;

	WORD PandaRingAddDamage;
	WORD BrownPandaRingAddDamage;
	WORD PinkPandaRingAddDamage;
	
	WORD SkeletonRingAddDamage;

	WORD RobotKnightRingAddDefense;
	WORD RobotKnightRingAddDamage;

	WORD MiniRobotRingAddAttackSpeed;
	WORD MiniRobotRingAddDamage;

	WORD MageRingAddDamage;

	WORD DecorationRingAddDamage;
	WORD DecorationRingAddAttackSpeed;

	WORD BlessedDecorationRingAddDamage;
	WORD BlessedDecorationRingAddAttackSpeed;

	WORD DSFRingAddDamage;
	WORD DSFRingAddAttackSpeed;
	WORD DSFRingAddDefense;
	WORD DSFRingAddHP;

	WORD AngelAddHP;
	WORD AngelAddDefense;

	WORD SatanAddDamage;

	WORD DemonAddDamage;
	WORD DemonAddAttackSpeed;

	WORD SafeGuardAddHP;
	WORD SafeGuardAddDefense;

	WORD PandaPetAddDefense;

	bool DamageDisableForPet[MAX_DAMAGE_OFF_PET];	// [Pet] DurDownDisable_* (dump g_ConfigRead 14135EB24..14135EB32)

	// S22 PetSettings.ini (dump g_ConfigRead 14135EA98..14135EB54; the fenrir tables are by CItem::GetFenrirType: 0 red, 1 black,
	// 2 blue, 3 gold)
	WORD BlackFenrirIncDmg;	// 14135EA9C
	WORD BlueFenrirDecDmg;	// 14135EA9E
	WORD FenrirDurabilityRate[4];	// 14135EAA0 (GoldFenrirDurabilityRate = [3])
	WORD FenrirRepairRate[4];	// 14135EAA8, n/10000
	BYTE FenrirStaticRepairValue;	// 14135EAB8
	BYTE FenrirRandomRepairValue;	// 14135EAB9
	WORD GuardianDurabilityRate;	// 14135EB1E
	WORD EliteSkeletonPetAddExp;	// 14135EAD2
	WORD PandaPetAddExp;	// 14135EB12
	WORD PetWithTransformRingAddExp;	// 14135EB20
	WORD PetWithPinkPandaRingAddExp;	// 14135EB22
	WORD BrownPandaRingAddExp;	// 14135EAE0
	WORD PinkPandaRingAddExp;	// 14135EAE2
	WORD DinorantDamageIncrease;	// 14135EB14
	WORD DinorantDamageAbsorb;	// 14135EB16
	WORD DinorantAdditionalDamageAbsorb;	// 14135EB18
	WORD DinorantAttackSpeedIncrease;	// 14135EB1A
	WORD DinorantMaxAGIncrease;	// 14135EB1C
	WORD GloryRingAddDamage;	// 14135EAC0, Wizard's Ring (13,20) +3
	WORD GloryRingAddMagicDamage;	// 14135EAC2
	WORD GloryRingAddAttackSpeed;	// 14135EAC4
	BYTE DarkTransformRingDurRepairValue;	// 14135EB00
	bool AllowRavenAttackElementalMonsters;	// 14135EB39
	float DLPetsExpMultiplier;	// [DLPets] 14135EB3C
	float DarkHorseAndDarkRavenExp;	// 14135EB40
	float DarkHorseExp;	// 14135EB44
	float DarkRavenExp;	// 14135EB48
	float DivineHorseAndDivineSpiritExp;	// 14135EB4C
	float DivineHorseExp;	// 14135EB50
	float DivineSpiritExp;	// 14135EB54
};

struct OFFTRADE
{
	bool enabled;
	int MaxTime;	// minutes of off-trade before the character is closed, -1 = no limit (dump COffTrading+212)
	BYTE Maps[MAX_NUMBER_MAP];
	BYTE CoinType;
};

struct CALCHAR
{
	// S22 0x14037d460: INI double rates are stored as float; core/companion arithmetic uses those float coefficients.
	float PvPDamageRate[MAX_TYPE_PLAYER][MAX_TYPE_PLAYER];
	WORD DamageStuckRate[MAX_TYPE_PLAYER];	// [PvPDamage] <class>DamageStuckRate, % a hit player gets stuck (g_ConfigRead+0x2EE4)
	float ElementalPvPDamageRate[MAX_TYPE_PLAYER][MAX_TYPE_PLAYER];	// dump 14135EFE8
	float PvMDamageRate[MAX_TYPE_PLAYER];
	float ElementalPvMDamageRate[MAX_TYPE_PLAYER];	// dump 14135F428
	float PvPDamageRate_DarkSpirit[MAX_TYPE_PLAYER][MAX_TYPE_PLAYER];
	float PvMDamageRate_DarkSpirit;
	// S22 sub_14037D460: ComboDamage rates, double INI values stored as float at 14037D915/14037D952.
	float PvPDamageRate_Combo[MAX_TYPE_PLAYER][MAX_TYPE_PLAYER];
	float PvMDamageRate_Combo;
	WORD MaximumDamageDec;
	bool ElementalDamageAffectSDOnly;
	int RadianceParalyzeCooldown;	// dump g_ConfigRead+11712, [Elemental] seconds between two paralysis of the same attacker
	// S22 [Elemental] element relations (dump 14135FC70..14135FD4C, 14135FED0, 14135FEE4); element index 0..4 = fire..darkness, 5 = no element
	WORD ElementRelationPvP[5][6];	// <A>To<B>_PvPDamageRate
	WORD ElementRelationPvM[5][6];	// <A>To<B>_PvMDamageRate
	WORD ElementRelationMvP[5];	// <A>ToNoElement_MvPDamageRate
	WORD ElementDefenseRelation[5][5];	// <defender>To<attacker>_DefenseRate
	WORD NoElementDefenseRatePvP;
	WORD NoElementDefenseRateMvP;
	WORD NoElementDefenseRatePvM;
	bool PentagramPunishPvP;
	bool PentagramPunishPvM;
	INT64 PunishMaxDamagePvP;
	INT64 PunishMaxDamagePvM;
	int MaxDamageCap;	// [General] MaxDamageCap, g_ConfigRead+7136 (dword_14135EB60): a damage over 2000000000 becomes this
	bool ErrtelRank45OptionDecimal;	// [Custom], g_ConfigRead+12148 (byte_14135FEF4): Anger rank 4 / 5 as flat elemental attack
	int RadianceBastionCooldown;
	int RadianceBleedingCooldown;
	int RadianceBindingCooldown;
	int RadianceBlindCooldown;
	int RadiancePunishCooldown;
	bool ElementalDamageIncByWings[MAX_TYPE_PLAYER];	// <class>ElementalDamageIncByWings
	float DarkHorseDamageMultiplier;
	float DarkRavenDamageMultiplier;
	WORD MaxExcellentDamageRate;	// [OptionLimit] g_ConfigRead+0x2DD0, %
	WORD MaxCriticalDamageRate;	// +0x2DD2
	WORD MaxDamageDecreaseRate;	// +0x2DD4 (DamageMinus)
	WORD ReflectDamage;	// +0x2DD6 MaxDamageReflectRate
	WORD MaxShieldProtectionIncreaseRate;	// +0x2DD8: cap of PlayerData+42998 = SetOpImproveSheldDefence (WORD), applied in SetItemApply 140586C48
	WORD MaxDoubleDamageRate;	// [OptionLimit] +0x2DDA, %
	WORD MaxTripleDamageRate;	// +0x2DDC
	bool DisableKnockBack;	// [Custom] g_ConfigRead+0x2F60: no knock back on users (gObjBackSpring / 2)
	bool DisableKnockBackPVE;	// +0x2F61: on monsters
	bool EnableLevelBasedDmg;	// [General] +0x2F62: minimum damage of 1 every 10 levels
	bool ReduceDefenseFromFullDamage;	// [General] +0x2F63: GetAttackDamage keeps a negative damage
	bool ExtraDamageUseOnPvM;	// [ExtraDamage] UseOnPvM +0x2F76
	bool ExtraDamageUseOnPvP;	// [ExtraDamage] UseOnPvP +0x2F77
	bool ExcDefenseSuccessRateAffectsPvP;	// [Options] +0x2DDE: the defense success rate options also raise the PvP defense rate
	int MaxAttackSpeed[MAX_TYPE_PLAYER];
	int LevelUpPoint[MAX_TYPE_PLAYER];	// [General] <class>LevelUpPoint, the 9.5 commonserver.cfg LevelUpPointNormal / MGDL	// [General] <class>MaxAttackSpeed (dump obj+2644)
	// S22 [ShieldGage] per class (dump ReadCommonServerInfo 14037D460, g_ConfigRead+11744..)
	int DamageDevideToSD[MAX_TYPE_PLAYER];			// indexed by the attacker class
	float SuccessAttackRateOption[MAX_TYPE_PLAYER];	// indexed by the attacker class
	int LevelUp3rdTreePoint[MAX_TYPE_PLAYER];	// [General] <class>LevelUp3rdTreePoint
	int LevelUp4thTreePoint[MAX_TYPE_PLAYER];	// [General] <class>LevelUp4thTreePoint
	int ShieldGageConstA[MAX_TYPE_PLAYER];
	int ShieldGageConstB[MAX_TYPE_PLAYER];
	bool NotAddMasterLevelToLevel;	// [General], g_ConfigRead+12036 (dump ReadCommonServerInfo 14037D460)
	bool SteelArmorLimitByDefense;	// [General], g_ConfigRead+12149: the perfect defense is at most the object defense (dump 14057B820)
	// [Custom] coins / Ruud of every level up (dump ReadCommonServerInfo 14037EF18.., gObjLevelUp 140668A53 / MasterLevelUp 1405280F1)
	int WCoinPerLevel;	// +0x1BE4
	int GPPerLevel;	// +0x1BE8
	int RuudPerLevel;	// +0x1BEC
	int RuudPerML;	// +0x1BF0
	int WCoinPerML;	// +0x1BF4
	int GPPerML;	// +0x1BF8

	int GetDamageDevideToSD(int iClass) const { return (iClass >= 0 && iClass < MAX_TYPE_PLAYER) ? DamageDevideToSD[iClass] : 90; }
	float GetSuccessAttackRateOption(int iClass) const { return (iClass >= 0 && iClass < MAX_TYPE_PLAYER) ? SuccessAttackRateOption[iClass] : 2.0f; }
	int GetShieldGageConstA(int iClass) const { return (iClass >= 0 && iClass < MAX_TYPE_PLAYER && ShieldGageConstA[iClass] != 0) ? ShieldGageConstA[iClass] : 12; }
	int GetShieldGageConstB(int iClass) const { return (iClass >= 0 && iClass < MAX_TYPE_PLAYER && ShieldGageConstB[iClass] != 0) ? ShieldGageConstB[iClass] : 30; }
};

struct ITEM_PRICES
{
	BYTE btItemSellPriceDivisor;
	int iJewelOfBlessPrice;
	int	iJewelOfSoulPrice;
	int iJewelOfChaosPrice;
	int iJewelOfLifePrice;
	int iJewelOfCreationPrice;
	int iCrestOfMonarchPrice;
	int iLochFeatherPrice;
	int iJewelOfGuardianPrice;
	int iWereRabbitEggPrice;
	int iAngelPrice;
	int iImpPrice;
	int iUniriaPrice;
	int iDinorantPrice;
	int iInvisiblityCloakPrice;
	int iMoonstonePendantPrice;
	int iArmorOfGuardianPrice;
	int iDevilSquareInvitationPrice;
	int iKalimaTicketPrice;
	int iIllusionTempleTicketPrice;
	int iElementalRuneBuyPrice;	// g_ConfigRead+0x3000, price per durability of the Elemental Rune (12,288)
	int iElementalRuneSellPrice;	// +0x3004
	float fValueMultiplier[8];	// +0x3008 [ItemOption] ValueMultiplier_0..7 (options +0..+28), only sent to the client (FA:A4)
};

struct PK_EXP_DECREASE
{
	int iLevelMin;
	int iLevelMax;
	int iDecRate;
};

// PlayerKillSystem.xml <PKFreeArea><Area> (dump record of 8 bytes in g_ConfigRead+0x31F0, 1403805C6)
struct PK_FREE_AREA
{
	WORD wMapNumber;
	BYTE btStartX;
	BYTE btStartY;
	BYTE btEndX;
	BYTE btEndY;
	bool bEnable;
};

struct PK_CUSTOM_DROP_SLOT	// <PKCustomItemDrop><Slot Id Rate> (dump vector +0x3230, 4 bytes each)
{
	short sId;	// inventory slot; 13..20 = the pet / horse / guardian / sculpture / charm / artifact / exp charm slot
	short sRate;	// %, 0 = always
};

struct PK_LEVEL_CONFIG
{
	BYTE btPKLevel;
	int iPKReqPoint;
	int iItemDropRate_Monster;
	int iItemDropRate_Character;
	int iZenLossRate_Monster;
	int iZenLossRate_Character;
	int iWarpCostMultiplier;
	bool bCanSummonByDarkLord;
	bool bCanTeleportByMarry;	// S22
	std::vector<PK_EXP_DECREASE> m_vtExpDec;
};

struct PK_CONFIG
{
	int iPKPointDeductionDivisor;
	int iPKPointIncForMurderer;
	bool bPkLevelIncreaseOff;
	bool bPkPenaltyDisable;
	bool bPkClearEnable;
	bool bPkCanUseShops;
	bool bPkDropExpensiveItems;
	int iPkMaxLevelItemDrop;
	int iPkClearCost;
	bool bIsCostMultiplyByKillCount;
	// S22
	int iMinLevelForPK;
	bool bPkCanUseMapMove;
	bool bAllowAllMapPKCtrlMode;	// PlayerKillSystem.xml AllowAllMapPKCtrlMode, g_ConfigRead+0x3061 (FA:A1 byte 0x7D)
	bool bLiftPKPartyRestriction;	// LiftPKPartyRestriction, +0x3060 (FA:A1 byte 0x55, gObjPlayerKiller)
	int iLimitPKCount;	// LimitPKCount, +0x305C
	bool bSelfDefenseCanWarp;	// <SelfDefenseActive CanWarp>, +0x304E
	int iSelfDefenseBanMinutes;	// <SelfDefenseActive BanMinutes>, +0x3220 (default 0 = off): account ban when leaving with an active self-defense (gObjGameClose 140665168)
	// <PKLimit> daily window without player vs player attacks: Enable +0x3208 (0 = off), StartHour +0x320C, StartMinute +0x3210,
	// EndHour +0x3214, EndMinute +0x3218 (hours 0..23, minutes 0..59, the window may cross midnight); bPKLimitTime +0x321C is
	// recalculated every second (TimerProcQueue 140538CC5) and read by CObjAttack::Attack (140561B5D)
	int iPKLimitEnable;
	int iPKLimitStartHour;
	int iPKLimitStartMinute;
	int iPKLimitEndHour;
	int iPKLimitEndMinute;
	bool bPKLimitTime;
	PK_LEVEL_CONFIG m_LevelConfig[7];
	std::vector<PK_FREE_AREA> m_vtFreeArea;	// S22 <PKFreeArea>
	bool bPKCustomItemDrop;	// <PKCustomItemDrop Enabled> g_ConfigRead+0x3224, with MapAttribute.xml PKCustomItemDropEnable
	short sPKCustomRecycleItemRate;	// RecycleItemRate +0x324A: % of the dropped item getting CItem::m_btDropFlag
	short sPKCustomDropFromSlotsRate;	// DropFromSlotsRate +0x3248: % of the death drop coming from the <Slot> list
	std::vector<PK_CUSTOM_DROP_SLOT> m_vtPKCustomDropSlot;

	// dump gObjPlayerKiller 140669E7D: an enabled area of the map holding the position
	bool IsPKFreeArea(int iMapNumber, int iX, int iY)
	{
		for (std::vector<PK_FREE_AREA>::iterator It = this->m_vtFreeArea.begin(); It != this->m_vtFreeArea.end(); It++)
		{
			if (It->wMapNumber == iMapNumber && It->bEnable == true && iX >= It->btStartX && iX <= It->btEndX && iY >= It->btStartY && iY <= It->btEndY)
			{
				return true;
			}
		}

		return false;
	}

	int GetPKReqPoint(int iPKLevel)
	{
		if (iPKLevel < 0 || iPKLevel >= 7)
		{
			g_Log.AddC(TColor::Red, "Error %s - wrong PK Level (%d)", __FUNCTION__, iPKLevel);
			return 0;
		}

		return this->m_LevelConfig[iPKLevel].iPKReqPoint;
	}

	int GetItemDropRate(int iPKLevel, bool bIsPvP)
	{
		if (iPKLevel < 0 || iPKLevel >= 7)
		{
			g_Log.AddC(TColor::Red, "Error %s - wrong PK Level (%d)", __FUNCTION__, iPKLevel);
			return 0;
		}

		if (bIsPvP == true)
		{
			return this->m_LevelConfig[iPKLevel].iItemDropRate_Character;
		}

		else
		{
			return this->m_LevelConfig[iPKLevel].iItemDropRate_Monster;
		}
	}

	int GetZenLossRate(int iPKLevel, bool bIsPvP)
	{
		if (iPKLevel < 0 || iPKLevel >= 7)
		{
			g_Log.AddC(TColor::Red, "Error %s - wrong PK Level (%d)", __FUNCTION__, iPKLevel);
			return 0;
		}

		if (bIsPvP == true)
		{
			return this->m_LevelConfig[iPKLevel].iZenLossRate_Character;
		}

		else
		{
			return this->m_LevelConfig[iPKLevel].iZenLossRate_Monster;
		}
	}

	bool CanTeleportByMarry(int iPKLevel)	// dump 140421163 (inlined in CheckTraceMarryCondition)
	{
		if (iPKLevel < 0 || iPKLevel >= 7)
		{
			g_Log.AddC(TColor::Red, "Error %s - wrong PK Level (%d)", __FUNCTION__, iPKLevel);
			return true;
		}

		return this->m_LevelConfig[iPKLevel].bCanTeleportByMarry;
	}

	int GetWarpCostMultiplier(int iPKLevel)
	{
		if (iPKLevel < 0 || iPKLevel >= 7)
		{
			g_Log.AddC(TColor::Red, "Error %s - wrong PK Level (%d)", __FUNCTION__, iPKLevel);
			return 0;
		}

		return this->m_LevelConfig[iPKLevel].iWarpCostMultiplier;
	}

	bool CanSummonByDarkLord(int iPKLevel)
	{
		if (iPKLevel < 0 || iPKLevel >= 7)
		{
			g_Log.AddC(TColor::Red, "Error %s - wrong PK Level (%d)", __FUNCTION__, iPKLevel);
			return true;
		}

		return this->m_LevelConfig[iPKLevel].bCanSummonByDarkLord;
	}

	int GetExpDecreaseRate(int iPKLevel, int iLevel)
	{
		if (iPKLevel < 0 || iPKLevel >= 7)
		{
			g_Log.AddC(TColor::Red, "Error %s - wrong PK Level (%d)", __FUNCTION__, iPKLevel);
			return 0;
		}

		for (std::vector<PK_EXP_DECREASE>::iterator It = this->m_LevelConfig[iPKLevel].m_vtExpDec.begin(); It != this->m_LevelConfig[iPKLevel].m_vtExpDec.end(); It++)
		{
			if (iLevel >= It->iLevelMin && iLevel <= It->iLevelMax)
			{
				return It->iDecRate;
			}
		}

		return 0;
	}
};

#define MAX_COMMAND_PANEL_BUTTON 10
#define MAX_LUA_SCRIPT_KEY 32

// Plugins\PluginSettings.ini (dump 141E7CC68, read by the virtualized ReadConfig, sent by FA:20 140622CF0 / FA:AA 14061C8C0)
struct PLUGIN_SETTINGS
{
	bool bCommandPanel[MAX_COMMAND_PANEL_BUTTON];	// [CommandPanelUI] Enable, ResetButton, ClearInventoryButton, ActivateOfflevelButton,
													// ActivateOfftradeButton, EventTimerButton, AddStatsButton, RankingPanelButton, ItemBankButton, DailyRewardButton
	bool bCamera3D;	// [Camera3D] Enable
	bool bClientDevMode;	// [Lua] ClientDevMode, only for the accounts of DevModeAccounts
	std::vector<std::string> vtDevModeAccounts;	// [Lua] DevModeAccounts, up to 10, comma separated
	bool bLuaUIEnable;	// [Lua] LuaUIEnable
	char szLuaUIScriptKey[MAX_LUA_SCRIPT_KEY + 1];	// [Lua] LuaUIScriptKey
	bool bLuaCustomMapEnable;	// [Lua] LuaCustomMapEnable
	char szLuaGameScriptKey[MAX_LUA_SCRIPT_KEY + 1];	// [Lua] LuaGameScriptKey
};

// dump 1402DB0F0 (CSimpleIni GetBoolValue): an ini boolean, see configread.cpp
bool IniReadBool(CIniReader & Ini, LPSTR szSection, LPSTR szKey, bool bDefault);

class CConfigread
{
public:
	void ReadMuHelperConfig(LPSTR szFile);
	void ReadGenericItemSettings(LPSTR szFile);
	void ReadCustomItemLevelMod();
	void ReadPlayGuide();

	CConfigread();
	virtual ~CConfigread();

	void ReadServerInfo(bool bObjInit)
	{
		this->server.ReadServerInfo(bObjInit);
	}

	void SetEventTable() { this->server.SetEventTable(); }

	void ReadConfig();
	void ReadCustomCommandConfig(class CIniReader & ReadCommon);
	void ReadCommonS22Keys(class CIniReader & ReadCommon);	// S22 Common.ini keys of the ported consumers (dump ReadConfig 140375070)
	void ReadAntiHack();
	void ReadOffTradeConfig();
	void ReadPetSettings();
	void ReadPKSettings();
	void ReadFlagItemOption();
	void ReadPluginSettings();
	bool IsDevModeAccount(LPSTR szAccountID);
	bool GetFlagItemExpBonus(int iItemType, float & fExpBonus);

	void ReadCalcCharacter();
	LPSTR GetPath(LPSTR path);
	LPSTR GetCommonPath();	// dump 14037F640

	SERVER_CONFIG server;
	CONFIG_STRUCT data;
	ANTIHACK_CONFIG antihack;
	CHAOS_MACHINE mix;
	OFFTRADE offtrade;
	PETCONFIG pet;
	CALCHAR calc;
	ITEM_PRICES itemPrices;
	PK_CONFIG pk;
	PLUGIN_SETTINGS plugin;
	bool bFlagItemOptionEnable;	// Plugins\FlagItemOption.xml Enable, default 0 (+0x3028, FA:AA byte 4)
	std::map<int, float> m_mapFlagItemExpBonus;	// Plugins\FlagItemOption.xml, item type -> ExpBonus (dump g_ConfigRead map 14135FFA8)

	// S22 CConfigread PlayGuide.xml (sub_14037F490): OpenLevel values in file order.
	// The native 32-bit counter starts at zero and increments per row, including
	// reloads; it is not the current vector size. Its gameplay consumer is pending.
	std::vector<int> m_PlayGuideOpenLevels;
	DWORD m_dwPlayGuideReadCount;

	bool OffLevel;
	bool SeasonX;

	char FTPAddress[200];
	char HashCode[200];

	char IGCData[20];

	char CurrPath[260];

	MULua m_ItemCalcLua;
	MULua m_MiscCalcLua;	// Scripts\Misc\MiscCalc.lua (ShadowPhantomBuffCalc, dump 1405615AD)

}; extern CConfigread g_ConfigRead;

#endif

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

