//////////////////////////////////////////////////////////////////////
// ImperialGuardian.h
// S22 CImperialGuardian (dump 1404D5990..1404DB490, Events\ImperialGuardian\*.xml): the instance server (ServerType 5)
// runs the event in a private instance per player (InstanceSystem.xml types 3..6 = maps 69..72 by the day of the
// gate). Each player keeps his 4 zones in USER_DATA (CImperialGuardianInfo, dump PlayerData +84248): wait, time attack,
// loot, the portal to the next zone, mission clear (reward bag to the Gremory Case) or fail. The other servers send
// the player to the entrance of the instance server (gate 680).
#ifndef IMPERIALGUARDIAN_H
#define IMPERIALGUARDIAN_H

#pragma once

#include <map>
#include "user.h"

#define IG_MAX_ZONE				4
#define IG_MAX_ZONE_MONSTER		50
#define IG_MAX_EVENT_LEVEL		50
#define IG_MAX_WEEK				52
#define IG_ENTRANCE_GATE		680	// Labyrinth entrance (map 114) of the instance server
#define IG_ENTRANCE_TICKET		ITEMGET(20,108)

enum IG_ZONE_STATE
{
	IG_STATE_READY = 0,
	IG_STATE_TIMEATTACK = 1,
	IG_STATE_WAITPLAYER = 2,
	IG_STATE_LOOTTIME = 3,
	IG_STATE_WARPNEXTZONE = 4,
	IG_STATE_MISSIONFAIL = 5,
	IG_STATE_ALLKICK = 6,
	IG_STATE_MISSIONCLEAR = 7,
};

struct IG_ZONE_MONSTER	// 12 bytes in the dump
{
	bool bUsed;
	int iIndex;
	bool bLive;	// a monster of the time attack (not a gate / trap)
	bool bAttackAble;
};

struct IG_ZONE_INFO	// 688 bytes in the dump
{
	int iState;	// +16
	int iMapNumber;	// +20, map slot of the instance
	bool bGoTimeAttack;	// +25
	bool bGoLooting;	// +26
	bool bGoWaitPlayer;	// +27
	bool bAblePortal;	// +28
	bool bStartRegenMonster;	// +29
	short sDayOfWeek;	// +30, monster table of the day, -1 none
	int iEventLevel;	// +32
	int iUserIndex;	// +36
	IG_ZONE_MONSTER Monster[IG_MAX_ZONE_MONSTER];	// +40
	int iRemainTimeAttack;	// +640, ms
	int iRemainLootTime;	// +644
	int iRemainWaitPlayerTime;	// +648
	ULONGLONG i64WaitPlayerTick;	// +656
	ULONGLONG i64LootTick;	// +664
	ULONGLONG i64TimeAttackTick;	// +672
	std::vector<int> vtOpenedGate;	// +680
};

class CImperialGuardianInfo	// dump PlayerData +84248
{
public:
	CImperialGuardianInfo() { this->Clear(); }

	void Clear();	// dump 1404DB2A0
	void ClearZone(int iZone);	// dump 1404DB2E0

	int m_iInstanceIndex;	// -1 none
	IG_ZONE_INFO m_Zone[IG_MAX_ZONE];
};

struct _stIFMonsterPos	// ImperialGuardian_Monster_Spawn.xml Spawn, 10 bytes in the dump (1404D61F8)
{
	WORD m_Type;	// +0 Index
	WORD m_MapNumber;	// +2 Map Number (not in the S22 file, unused)
	BYTE m_Dis;	// +4 Distance
	BYTE m_X;	// +5 StartX
	BYTE m_Y;	// +6 StartY
	BYTE m_Dir;	// +7 Dir
	BYTE m_Zone;	// +8 Zone 0..3
	BYTE m_Day;	// +9 Map Day 0..6
};

class CImperialGuardian
{
public:
	CImperialGuardian();
	virtual ~CImperialGuardian();

	void LoadScript(LPSTR szFileName);	// dump 1404D5B80
	void ImperialGuardianProcessInit();
	void Run();	// dump 1404D6460

	// client requests (C1 31:xx), answers C1 3A:00 / 3A:06 / 3A:08
	void CGReqEventInfo(int aIndex);	// 31:00, dump 1404D73B0
	void CGReqNpcTalk(int aIndex);	// 31:07, dump 1404D72B0
	void CGReqEnterEvent(int aIndex, int iEventLevel);	// 31:01, dump 1404D75F0
	void CGEnterPortal(int aIndex, int iDestZone);	// dump 1404D8090 (CGTeleportRecv)
	void LeaveUser(int aIndex);	// dump 1404D8420

	int GetCurrentZoneIndex(int aIndex);	// dump 1404D9420
	bool IsAttackAbleMonster(int iMonsterIndex);	// dump 1404DA4A0
	void DestroyGate(int iOwner, int iZone, int iGateIndex, int iAttacker);	// dump 1404DAA40
	void SetTargetMoveAllMonster(int iOwner, int iZone, int iTargetIndex);	// dump 1404DA870
	IG_ZONE_INFO * GetZoneInfo(int iOwner, int iZone);	// dump 1404DA800
	void MonsterBaseAct(LPOBJ lpObj);	// dump 1404DABF0

	void SetDayOfWeekGM(int nDayOfWeeks) { this->m_nDayOfWeeksForCheat = nDayOfWeeks; }
	void SetCheatModeGM(WORD nCheatMode) { this->m_nCheatMode = nCheatMode; }
	void WarpZoneGM(int aIndex, int iZone);
	int GetMixNeedZen() { return this->m_nMixNeedZen; }
	int GetDefaultLootTime() { return this->m_dwDefaultLootTime; }	// dump 1404DB0E0
	int GetDefaultWaitPlayerTime() { return this->m_dwDefaultWaitPlayerTime; }	// dump 1404DB0D0
	int GetDefaultTimeAttackTime() { return this->m_dwDefaultTimeAttackTime; }	// dump 1404DB0F0
	int GetWeekElement();	// dump 1404D7420

private:
	CImperialGuardianInfo * GetInfo(int aIndex);
	void LoadMonsterScript(LPSTR szFileName);	// dump 1404D5FB0
	void LoadRewardScript(LPSTR szFileName);	// dump 1404D62B0
	int GetWeekOfYear();	// dump 1404D7470

	void ProcReady(int aIndex, int iZone);	// dump 1404D6600
	void ProcBeginTimeAttack(int aIndex, int iZone);	// dump 1404D6690
	void ProcBeginWaitPlayer(int aIndex, int iZone);	// dump 1404D6B90
	void ProcBeginLootTime(int aIndex, int iZone);	// dump 1404D6900
	void ProcAllWarpNextZone(int aIndex, int iZone);	// dump 1404D6D00
	void ProcMissionFail(int aIndex, int iZone);	// dump 1404D6F00
	void ProcAllKick(int aIndex, int iZone);	// dump 1404D6DC0
	void ProcMissionClear(int aIndex, int iZone);	// dump 1404D6FB0
	void ProcCheckDungeon(int aIndex, int iZone);	// dump 1404D8EF0
	void KickInvalidUser();	// dump CImperialGuardian::KickInvalidUser 1404D7100
	bool SetZoneState(int aIndex, int iZone, int iState);	// dump 1404D7270

	void RegenMonster(int aIndex, int iZone, int iDayOfWeek, int iEventLevel, bool bOnlyCreateGate);	// dump 1404D85B0
	void DeleteMonster(int aIndex, int iZone);	// dump 1404D89F0
	bool SetPosMonster(int iIndex, const _stIFMonsterPos & Pos, int iMapNumber);	// dump 1404D8AE0
	bool SetMonster(int iIndex, int iMonsterClass, int iEventLevel);	// dump 1404D8BA0
	int GetGateNumber(int iZone, int iDayOfWeek);	// dump 1404D8D30
	int GetMapNumber(int iDayOfWeek);	// dump 1404D8EB0
	int GetLiveMonsterCount(int aIndex, int iZone);	// dump 1404D9020
	int GetMonsterCount(int aIndex, int iZone);	// dump 1404D91A0
	void CheckLiveMonster(int aIndex, int iZone);	// dump 1404D92F0
	bool IsLastZone(int aIndex, int iZone);	// dump 1404D9480
	void SetAttackAbleState(int aIndex, int iZone, int iMonsterClass);	// dump 1404DA580

	void GCNotifyAllZoneClear(int aIndex, int iZone);	// dump 1404D94E0
	void GCMissionFail(int aIndex, int iZone);	// dump 1404D9840
	void GCSendDataToUser(int aIndex, LPBYTE lpMsg, int iSize);	// dump 1404D9910
	void GCNotifyRemainTickCount(int aIndex, int iZone, BYTE btMsgType);	// dump 1404D9960
	void SendTalkResult(int aIndex, BYTE btResult);	// dump 1404D9A90
	void SendEnterResult(int aIndex, BYTE btResult, IG_ZONE_INFO * lpZone, int iZone);
	void SetGateBlockState(int iMapNumber, int iX, int iY, bool bBlock, int iDir);	// dump 1404D9B40
	void GCSendCastleGateInfo(int iGateIndex, int iZone, int aIndex);	// dump 1404D9FE0
	void RollBackUserPos(int aIndex);	// dump 1404DA280
	int CheckGaionOrderPaper(int aIndex);	// dump 1404DA350
	void GiveClearReward(int aIndex, int iEventLevel, int & iRewardItem, int & iRewardCount);

	bool m_bLoadScript;
	bool m_bEnableEvent;
	WORD m_nCheatMode;	// 1: no ticket / entry limit
	int m_nDayOfWeeksForCheat;
	int m_iWeather;	// dump dword_141ACFB00, 0..3 every day
	int m_iWeatherDay;
	int m_dwDefaultLootTime;	// seconds
	int m_dwDefaultWaitPlayerTime;
	int m_dwDefaultTimeAttackTime;
	int m_nMixNeedZen;
	int m_iEventReqLevel[IG_MAX_EVENT_LEVEL + 1];	// EventEntry ReqLevel (level + master level), 0 = level not defined
	int m_iAdditionalRewardBag[IG_MAX_EVENT_LEVEL + 1];	// EventEntry AdditionalRewardBagID, -1 none
	int m_iWeekElement[IG_MAX_WEEK + 1];	// ElementInfo, -1 drawn at load
	int m_iCurrentWeekOfYear;	// dump dword_141ACFDB0, last week of GetWeekOfYear
	std::map<int, int> m_mapRewardBag;	// ImperialGuardian_Reward_Info.xml EventLevel -> ItemBagID
	std::vector<_stIFMonsterPos> m_vtMonsterPosInfo;
	CRITICAL_SECTION m_criUserIndex;
};

extern CImperialGuardian g_ImperialGuardian;

#endif
