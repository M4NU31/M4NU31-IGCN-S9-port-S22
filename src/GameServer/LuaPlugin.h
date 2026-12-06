//////////////////////////////////////////////////////////////////////
// LuaPlugin.h
// S22 Lua API plugin: Data\Plugins\LuaAPI\Main.lua (dump LuaManager context, string 140A041E0) with the plugin only
// tables (Timer, Scheduler, EventMonsterTracker, DB, UI, Net, LoadScript) and the game callbacks of
// Callbacks.lua / CallbacksDB.lua / CallbacksUI.lua / Timers.lua.
// Native async dispatch and after-unlock packet batches are implemented by
// the owned LuaExecutor component; the plugin retains one shared Lua state.
#ifndef LUAPLUGIN_H
#define LUAPLUGIN_H

#pragma once

#include "MuLua.h"
#include "prodef.h"
#include "LuaExecutor.h"
#include <memory>
#include <set>

class CItem;

#define LUA_PLUGIN_MAIN_FILE	"\\Plugins\\LuaAPI\\Main.lua"

#pragma pack(1)
// C2 FD:00 GS -> DataServer, C2 FC:00 GS -> JoinServer (dump 1403D0600 / 14063FC60), 1040 bytes
struct PMSG_REQ_LUA_QUERY
{
	PWMSG_HEAD2 h;	// 0
	BYTE btReserved[3];	// 5
	int iUserIndex;	// 8
	int iQueryNumber;	// 12
	char szQuery[1024];	// 16
};

// one column of a result row (DataServer sub_14002CD90: name 30, type 1, value 64)
struct LUA_QUERY_RESULT_VALUE
{
	char szColumnName[30];	// 0
	BYTE btColumnType;	// 30
	char szValue[64];	// 31
};

// C2 FD:00 DataServer -> GS (dump 1403D0690), C2 FC:00 JoinServer -> GS (dump 14063FCF0), 24 + rows * columns * 95
struct PMSG_ANS_LUA_QUERY
{
	PWMSG_HEAD2 h;	// 0
	BYTE btReserved[3];	// 5
	int iUserIndex;	// 8
	int iQueryNumber;	// 12
	BYTE btResult;	// 16: 0 = query failed, no callback
	BYTE btIsLastPacket;	// 17
	BYTE btRowCount;	// 18
	BYTE btColumnCount;	// 19
	BYTE btCurrentPacket;	// 20
	BYTE btReserved2[3];	// 21
};

// C1 FA:31 client -> GS: open a Lua window (dump 140622D50)
struct PMSG_REQ_LUA_WINDOW_OPEN
{
	PBMSG_HEAD2 h;	// 0
	WORD wWindowId;	// 4
	DWORD dwParam;	// 6
};

// C1 FA:31 GS -> client: open verdict (dump 140622FE0), 11 bytes
struct PMSG_ANS_LUA_WINDOW_OPEN
{
	PBMSG_HEAD2 h;	// 0
	WORD wWindowId;	// 4
	DWORD dwParam;	// 6
	BYTE btResult;	// 10
};

// C2 FA:31 client -> GS:15-byte prefix plus declared payload; DLL
// LuaPacketWriter wire contract, GS sub_140623050 (protected handler).
struct PMSG_REQ_LUA_WINDOW_USE
{
	PWMSG_HEAD2 h;	// 0
	WORD wWindowId;	// 5
	DWORD dwParam;	// 7
	DWORD dwDataLen;	// 11: required client length (DLL sub_10D6B750); payload at15.
};

// C2 FA:31 GS -> client: UI.SendWindowUse (dump 140623390), 16 + payload (max 8000)
struct PMSG_ANS_LUA_WINDOW_USE
{
	PWMSG_HEAD2 h;	// 0
	WORD wWindowId;	// 5
	DWORD dwParam;	// 7
	BYTE btResult;	// 11
	DWORD dwDataLen;	// 12
	// 16: payload
};

// C1 / C2 FA:32 both ways: general Lua channel (dump 140623500 / 140623820), WORD opcode then the payload
struct PMSG_LUA_PACKET_B
{
	PBMSG_HEAD2 h;	// 0
	WORD wOpcode;	// 4
	// 6: payload
};

struct PMSG_LUA_PACKET_W
{
	PWMSG_HEAD2 h;	// 0
	WORD wOpcode;	// 5
	// 7: payload
};
#pragma pack()


#define LUA_PLUGIN_MAX_PAYLOAD	8000



// Owned callback snapshots. Wire-result bytes and strings outlive the receiver;
// Item copies are used only by the native value-capturing event-sale callback.
struct LUA_PLUGIN_ARGUMENT
{
	char Type;
	int iValue;
	INT64 i64Value = 0;	// local snapshot format l: signed64 integer, owned across queued copies.
	void* lpValue;
	std::string Text;
	std::vector<BYTE> Data;
	std::shared_ptr<CItem> Item;
};

struct LUA_TIMER	// dump map node + 0x28
{
	int iID;	// +0x00
	std::string szName;	// +0x08
	DWORD64 dwLastTick;	// +0x28: creation, Start and every repeating run; the interval counts from here
	DWORD64 dwCreateTick;	// +0x30: the alive time counts from here
	DWORD dwInterval;	// +0x38: ms
	__int64 i64AliveTime;	// +0x40: ms, -1 = no limit
	int iRef;	// +0x48: the callback (registry reference)
	bool bActive;	// +0x68: Stop clears it
	bool bRepeat;	// +0x69
	int iCount;	// +0x6C: RepeatNTimes, 0 = unlimited
	int iCurrent;	// +0x70: runs done
	std::vector<int> vtPlayers;	// +0x78: visual players (A5:01 event timer)
	BYTE btDisplayType;	// +0x90: A5:01 type
	BYTE btCountUp;	// +0x91: A5:01 sub type
};

struct LUA_TIMER_CALL	// dump 0x58 bytes queue entry
{
	int iRef;	// own reference of the callback
	int iID;
	std::string szName;
	int iCurrent;	// run number (1..count)
	int iCount;
	DWORD64 dwQueueTick;
};

struct LUA_TIMER_PERF	// dump manager +0x60 / +0x68 / +0x70
{
	unsigned __int64 i64TotalTime;	// ms
	unsigned __int64 i64Callbacks;
	unsigned __int64 i64SlowCallbacks;	// > 50 ms
};

struct LUA_TIMER_STATS	// dump 1400BBA80 result (TimerMonitorStats)
{
	int iTotal;
	int iActive;
	int iRepeating;
	int iUnlimited;	// no alive time
	DWORD64 dwTick;
};

struct LUA_SCHED_START	// dump 0x38 bytes: -1 matches any value
{
	int iYear;
	int iMonth;
	int iDay;
	int iDayOfWeek;
	int iHour;
	int iMinute;
	int iSecond;
	time_t tLastStart;	// +0x20
	time_t tLastNotice;	// +0x28
	time_t tStartTime;	// +0x30: running since, 0 = not running
};

struct LUA_SCHED_EVENT	// dump 0x48 bytes, vector 1410C2528
{
	int iType;
	std::string szName;
	int iNoticePeriod;	// s, 0 = no notice
	int iDuration;	// s, 0 = no end
	std::vector<LUA_SCHED_START> vtStart;
};

struct LUA_TRACKED_OBJECT	// dump inner node + 0x14
{
	int iClass;
	int iType;	// OBJ_MONSTER / OBJ_NPC
};

class CLuaPlugin
{
public:
	CLuaPlugin();
	virtual ~CLuaPlugin();

	void Load();	// GameMainInit; reload drains old work before replacing its VM.
	void Shutdown();
	void CallAsync(const char* lpszFunction, const char* lpszSignature, ...);
	void QueueItemRepair(int iUserIndex, CItem* lpItem);
	bool IsLoaded() { return this->m_bLoaded; }

	// MuTimer: Lua timers (100 ms) and onTimerProcessSecond / Minute / Hour / DayChange (dump sub_14034EAE0 0/1/2/3)
	void TimerProc();
	void TimerProcess(int iType);
	void LogTimerMonitor();	// dump 14034F920, every minute
	void ClearTimers();	// dump 1400BB980 (script reload of the dump, no native caller)

	// packets
	void CGWindowOpen(BYTE * aRecv, int aIndex);	// C1 FA:31
	void CGWindowUse(BYTE * aRecv, int aIndex);		// C2 FA:31
	void CGLuaPacket(BYTE * aRecv, int aIndex);		// C1 / C2 FA:32
	void DGQueryResult(BYTE* lpData, bool bJoinServer);	// DataServer FD, JoinServer FC

	MULua m_Lua;

	// callback calls: szSig o = object index, O = object index (nil when -1), i = int32, l = INT64, b = bool, s = string,
	// I = CItem *, W = MoveReq entry, L = cash shop list, N = cash shop info, d = (const BYTE *, int) payload;
	// returns the integer result of the function (0 when it is missing or returned nothing)
	int Call(const char * szFunc, const char * szSig, ...);

private:
	bool LoadScript(const char * szFile);
	static std::vector<LUA_PLUGIN_ARGUMENT> CaptureArguments(const char* lpszSignature, va_list lpArguments, bool bAsync);
	int DispatchArguments(const char* lpszFunction, const std::vector<LUA_PLUGIN_ARGUMENT>& Arguments);
	static bool IsAsyncFunction(const char* lpszFunction);
	std::recursive_mutex m_StateLock;
	CLuaExecutor m_Executor;
	std::set<std::string> m_MissingFunctions;

	std::atomic<bool> m_bLoaded;
};

extern CLuaPlugin g_LuaPlugin;

// ---------------------------------------------------------------- game callbacks (Callbacks.lua)

// connection
void LuaPlugin_OnCharacterSelectEnter(int aIndex);	// JGPGetCharList
void LuaPlugin_OnPlayerConnect(int aIndex);			// SCPJoinResultSend (dump 1405CFFE0)
void LuaPlugin_OnPlayerLogin(int aIndex);			// GCJoinResult (dump 1405D0990)
void LuaPlugin_OnPlayerDisconnect(int aIndex);		// gObjDel (dump 1406A8A90)
// server
void LuaPlugin_OnGameServerStart();
void LuaPlugin_OnDisconnectAllPlayers();			// gObjAllDisconnect with gDisconnect (dump 140663AC0)
void LuaPlugin_OnLogOutAllPlayers();
// warehouse
void LuaPlugin_OnOpenWarehouse(int aIndex);			// GDGetWarehouseNoItem / GCUserWarehouseSend
void LuaPlugin_OnCloseWarehouse(int aIndex);		// DGSetWarehouseList result
// trade (sync: non-zero blocks)
int LuaPlugin_OnTradeRequestSend(int aIndex, int aTargetIndex);
int LuaPlugin_OnTradeResponseReceive(int aIndex, int aTargetIndex, bool bResponse);
int LuaPlugin_OnTradeAccept(int aIndex, int aTargetIndex);
int LuaPlugin_OnTradeCancel(int aIndex, int aTargetIndex);
// events
void LuaPlugin_OnBloodCastleEnter(int aIndex, int iEventLevel);
void LuaPlugin_OnChaosCastleEnter(int aIndex, int iEventLevel);
void LuaPlugin_OnDevilSquareEnter(int aIndex, int iEventLevel);
// progression
void LuaPlugin_OnPlayerLevelUp(int aIndex);
void LuaPlugin_OnPlayerMasterLevelUp(int aIndex);
int LuaPlugin_OnUseCommand(int aIndex, const char * szCmd);
void LuaPlugin_OnPlayerReset(int aIndex);
// npc
int LuaPlugin_OnNpcTalk(int aIndex, int aNpcIndex);
int LuaPlugin_OnCloseWindow(int aIndex);
// items
int LuaPlugin_OnItemUse(int aIndex, CItem * lpItem, int iSourcePos, int iTargetPos);
void LuaPlugin_OnInventoryMoveItem(int aIndex, int iSourcePos, int iTargetPos, int iResult);
void LuaPlugin_OnEventInventoryMoveItem(int aIndex, int iSourcePos, int iTargetPos, int iResult);
void LuaPlugin_OnMuunInventoryMoveItem(int aIndex, int iSourcePos, int iTargetPos, int iResult);
void LuaPlugin_OnItemGet(int aIndex, int iItemPos, int iType, int iLevel, int iDur, int iElement);
void LuaPlugin_OnEventItemGet(int aIndex, int iItemPos, int iType, int iLevel, int iDur, int iElement);
void LuaPlugin_OnMuunItemGet(int aIndex, int iItemPos, int iType, int iLevel, int iDur, int iElement);
void LuaPlugin_OnInventoryInsertItem(int aIndex, int iItemPos, int iType);
void LuaPlugin_OnMuunInventoryInsertItem(int aIndex, int iItemPos, int iType);
void LuaPlugin_OnEventInventoryInsertItem(int aIndex, int iItemPos, int iType);
void LuaPlugin_OnItemEquip(int aIndex, int iSourcePos, int iTargetPos, int iResult);
void LuaPlugin_OnItemUnEquip(int aIndex, int iSourcePos, int iTargetPos, int iResult);
void LuaPlugin_OnItemRepair(int aIndex, CItem * lpItem);
// moves
void LuaPlugin_OnCharacterJoinMap(int aIndex);
void LuaPlugin_OnMoveMap(int aIndex, int iMapNumber, int iX, int iY, int iGateNumber);
void LuaPlugin_OnMapTeleport(int aIndex, int iGateNumber);
void LuaPlugin_OnTeleport(int aIndex, int iMapNumber, int iX, int iY);
int LuaPlugin_OnMapMoveRequest(int aIndex, int iMoveIndex);
void LuaPlugin_OnTeleportMagicUse(int aIndex, int iX, int iY);
// combat
void LuaPlugin_OnPlayerKill(int aIndex, int aTargetIndex);
void LuaPlugin_OnPlayerDie(int aIndex, int aKillerIndex);
void LuaPlugin_OnPlayerRespawn(int aIndex);
void LuaPlugin_OnMonsterKill(int aIndex, int aMonsterIndex);
void LuaPlugin_OnMonsterDie(int aIndex, int aMonsterIndex);
void LuaPlugin_OnMonsterSpawn(int aIndex);
void LuaPlugin_OnMonsterRespawn(int aIndex);
int LuaPlugin_OnCheckUserTarget(int aIndex, int aTargetIndex);
int LuaPlugin_OnUseDurationSkill(int aIndex, int aTargetIndex, int iSkill, int iX, int iY, int iDir);
int LuaPlugin_OnUseNormalSkill(int aIndex, int aTargetIndex, int iSkill);
// S22 sub_140398920: signed64 attack/life/SD amounts; bool and callback verdict retain their original types.
int LuaPlugin_OnShieldEffectSend(int aIndex, int aTargetIndex, INT64 iAttackDamage, INT64 iReduceLife, INT64 iReduceShield, bool bReduceShieldGage);
// shops
int LuaPlugin_OnShopBuyItem(int aIndex, CItem * lpItem);
int LuaPlugin_OnShopSellItem(int aIndex, CItem * lpItem);
void LuaPlugin_OnShopSellEventItem(int aIndex, CItem * lpItem);
int LuaPlugin_OnMossMerchantUse(int aIndex, int iSectionId);
// cash shop (sync: the non-zero result is sent as the result code)
int LuaPlugin_OnCashShopItemBuy(int aIndex, void * lpItemList, void * lpItemInfo);
int LuaPlugin_OnCashShopPackageBuy(int aIndex, void * lpItemList);
int LuaPlugin_OnCashShopItemGift(int aIndex, void * lpItemList, void * lpItemInfo, const char * szTargetName, const char * szMessage);
int LuaPlugin_OnCashShopPackageGift(int aIndex, void * lpItemList, const char * szTargetName, const char * szMessage);
int LuaPlugin_OnCashShopItemUse(int aIndex, int iUniqueCode, int iAuthCode, int iItemID);

#endif
