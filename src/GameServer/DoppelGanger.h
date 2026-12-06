//////////////////////////////////////////////////////////////////////
// DoppelGanger.h
// S22 DoppelGanger Renewal (dump CDoppelGangerRenewal 1403A6320..1403B0AE0): 7 rooms by character level on the maps 82..88,
// each with up to 4 parties racing on their own lane. 10 minutes of monster herds (the party fails when 3 reach its magic
// circle), then 3 minutes of team battle; the party with the most members left wins the experience, a Jewel of Life, Gens
// points and the final chest. Events\DoppelGanger\DoppelGanger.ini / _EventInfo.xml / _PositionInfo.xml, no Lua script
#ifndef DOPPELGANGER_H
#define DOPPELGANGER_H

#include "MonsterAttr.h"
#include "MonsterHerd.h"
#include "user.h"
#include "DoppelGangerPosInfo.h"
#include "DoppelGangerEventInfo.h"

#pragma once

#define MAX_DOPPELGANGER_HERD				200
#define MAX_DOPPELGANGER_USER_INFO			5
#define MAX_DOPPELGANGER_LARVA				15
#define MAX_DOPPELGANGER_ICEWORKER			5
#define MAX_DOPPELGANGER_TREASURE_BOX		3
#define MAX_DOPPELGANGER_KILLER				4
#define MAX_DOPPELGANGER_MONSTER_IN_PORTAL	3
#define MAX_DOPPELGANGER_MONSTER_ATTR		20	// Native 20-class table includes Crusader 981; all entries load and participate in lookup.
#define DOPPELGANGER_FIRST_MAP				82	// room r plays on map 82 + r

#define DOPPELGANGER_GATE_START				345	// + 4 * room + party
#define DOPPELGANGER_GATE_BATTLE			381	// + 4 * room + party
#define DOPPELGANGER_GATE_EXIT				503	// Loren Market

enum DOPPELGANGER_STATE
{
	DOPPELGANGER_STATE_NONE = 0,
	DOPPELGANGER_STATE_READY = 1,
	DOPPELGANGER_STATE_PLAY = 2,
	DOPPELGANGER_STATE_END = 3,
	DOPPELGANGER_STATE_TEAM_BATTLE = 4,
};

enum DOPPELGANGER_ENTER_RESULT
{
	DOPPELGANGER_ENTER_OK = 0,
	DOPPELGANGER_ENTER_NO_TICKET = 1,
	DOPPELGANGER_ENTER_ROOM_FULL = 2,
	DOPPELGANGER_ENTER_PK = 3,
	DOPPELGANGER_ENTER_CLOSED = 6,
	DOPPELGANGER_ENTER_PARTY = 7,	// no party or less than MinUserInParty
	DOPPELGANGER_ENTER_LEVEL = 8,	// members of different rooms
	DOPPELGANGER_ENTER_REGISTERED = 9,
	DOPPELGANGER_ENTER_NOT_LOADED = 10,	// entry count asked to the ExDataServer
	DOPPELGANGER_ENTER_COUNT_OVER = 11,
};

enum DOPPELGANGER_RESULT
{
	DOPPELGANGER_RESULT_WIN = 0,
	DOPPELGANGER_RESULT_FAIL = 1,	// left / 3 monsters in the magic circle
	DOPPELGANGER_RESULT_LOSE = 2,
	DOPPELGANGER_RESULT_NOT_STARTED = 3,	// not enough parties
};

class CDoppelGangerMonsterHerd : public MonsterHerd
{
public:
	CDoppelGangerMonsterHerd(void);
	virtual ~CDoppelGangerMonsterHerd(void);

	BOOL	Start();
	void Stop(); // existing MonsterHerd virtual slot; event-owned cleanup only
	BOOL	MonsterHerdItemDrop(OBJECTSTRUCT* lpObj);
	void	MonsterAttackAction(OBJECTSTRUCT *lpObj, OBJECTSTRUCT *lpTargetObj);
	int		AddMonsterEX(int iMonsterType, int bAttackFirst, int nMonsterLevel, int nMonsterHp, int nMonsterAttMin, int nMonsterAttMax, int nMonsterDef);
	BOOL	GetRandomLocation(BYTE &cX, BYTE &cY);
	BOOL	SetTotalInfo(int iRoom, int iParty, int nPosInfo, int bMove);	// dump 1403A5570
	void	MonsterBaseAct(OBJECTSTRUCT* lpObj);	// dump vfunc16 1403A55E0
	BOOL	MoveHerd();	// dump 1403A59F0
	void	ArrangeMonsterHerd();	// dump 1403A5A80
	BOOL	IsActive();
	void	SetActive(BOOL bActive);
	void	SetPosIndex(int nPosIndex);
	int		GetMonsterSize();
	void	SetEndPosition(int nPosIndex);
	int		GetPosIndex();
	int		GetEndPosIndex();
	int		IsMove();

private:
	int		m_iRoom;
	int		m_iParty;
	int		m_nPosIndex;
	int		m_nStartPosInfo;
	int		m_nEndPosInfo;
	BOOL	m_bMove;
};

#pragma pack (1)
struct PMSG_DOPPELGANGER_ENTER_RESULT	// C1 BF:0E, 16 bytes
{
	PBMSG_HEAD2 h;
	BYTE btResult;	// 4 - DOPPELGANGER_ENTER_RESULT
	char szName[MAX_ACCOUNT_LEN+1];	// 5 - member that cannot enter (10 / 11)
};

struct PMSG_DOPPELGANGER_MONSTER_POS	// C1 BF:0F, 5 bytes: lane position of the leading monster
{
	PBMSG_HEAD2 h;
	BYTE btPos;	// 4
};

struct PMSG_DOPPELGANGER_STATE	// C1 BF:10, 5 bytes
{
	PBMSG_HEAD2 h;
	BYTE btState;	// 4
};

struct PMSG_DOPPELGANGER_ICEWORKER_INFO	// C1 BF:11, 6 bytes
{
	PBMSG_HEAD2 h;
	BYTE btIceWorkerState;	// 4 - 0 appeared, 1 gone
	BYTE btIceWorkerPos;	// 5
};

struct PMSG_DOPPELGANGER_USER_POS	// C1 BF:12, 8 + 4 * count
{
	PBMSG_HEAD2 h;
	WORD wLeftTime;	// 4 - seconds
	BYTE btCount;	// 6
	BYTE btUnk7;	// 7
};

struct DOPPELGANGER_USER_POS
{
	WORD wIndex;	// 0
	BYTE btMapNumber;	// 2
	BYTE btPosIndex;	// 3
};

struct PMSG_DOPPELGANGER_MISSION_RESULT	// C1 BF:13, 12 bytes
{
	PBMSG_HEAD2 h;
	BYTE btMissionResult;	// 4 - DOPPELGANGER_RESULT
	BYTE btUnk5[3];	// 5
	DWORD dwRewardExp;	// 8
};

struct PMSG_DOPPELGANGER_GOAL_COUNT	// C1 BF:14, 6 bytes
{
	PBMSG_HEAD2 h;
	BYTE btMaxGoalCount;	// 4
	BYTE btCurGoalCount;	// 5
};

struct PMSG_DOPPELGANGER_NOTICE	// C1 92, 4 bytes: event message (17 enough parties, 18 ice workers fleeing)
{
	PBMSG_HEAD h;
	BYTE btMsg;	// 3
};

struct PMSG_DOPPELGANGER_MAP_ATTR	// C1 46, 11 bytes: the wall of the waiting zone (4 set, 1 removed)
{
	PBMSG_HEAD h;
	BYTE btType;	// 3
	BYTE btMapAttr;	// 4
	BYTE btMapSetType;	// 5
	BYTE btCount;	// 6
	BYTE btX1;	// 7
	BYTE btY1;	// 8
	BYTE btX2;	// 9
	BYTE btY2;	// 10
};

struct PMSG_DOPPELGANGER_LUGARD_TALK	// C3 A7 (NPC talk 0x23), 13 bytes: time to the next event
{
	PBMSG_HEAD h;
	BYTE btResult;	// 3 - 0x23
	BYTE btHour;	// 4
	BYTE btMinute;	// 5
	BYTE btUnk6[7];	// 6
};
#pragma pack ()

struct DOPPELGANGER_PARTY	// dump room + 8 + 24424 * party
{
	int iPartyNumber;	// +0
	int iUserCount;	// +4
	bool bActive;	// +8
	bool bEntered;	// +9 - ticket used, moved to the lane
	int iKillCount;	// +12
	int iLeader;	// +20
	ULONGLONG i64CountdownTick;	// +24
	int iCountdown;	// +32 - seconds before entering
	BYTE btTicketPos;	// +36
	int iTotalLevel;	// +40
	int iIceWorkerIndex[MAX_DOPPELGANGER_ICEWORKER];	// +52
	ULONGLONG i64IceWorkerTick;	// +72
	BYTE btIceWorkerState;	// +80 - 0 alive, 1 none / done
	BYTE btKillerState;	// +81 - 1 regen, 2 alive, 3 in the circle (hp kept), 4 killed
	int iKillerHp;	// +84
	BYTE btAngerKillerState;	// +88
	int iAngerKillerHp;	// +92
	int iLarvaIndex[MAX_DOPPELGANGER_LARVA];	// +96
	int iKillerIndex[MAX_DOPPELGANGER_KILLER];	// +156
	bool bMiddleBossKill[MAX_DOPPELGANGER_KILLER];	// +172
	int iMiddleBoxIndex[MAX_DOPPELGANGER_TREASURE_BOX];	// +176
	int iLastBoxIndex;	// +188
	bool bMiddleBoxOpen;	// +192
	ULONGLONG i64MiddleBoxTick;	// +200
	bool bMiddleBoxRegen;	// +208
	bool bLastBoxOpen;	// +209
	int iGoalCount;	// +212
	int iFirstMonsterIndex;	// +216
	BYTE btFirstMonsterPos;	// +220
	bool bMissionFail;	// +222
	ULONGLONG i64FailTick;	// +224
	bool bIceWorkerMission;	// +232 - false: herd monsters with twice the stats
	bool bIceWorkerNotice;	// +234
	int iHerdStage;	// +236
	ULONGLONG i64HerdTick;	// +240
	int iUser[MAX_DOPPELGANGER_USER_INFO];	// +24344
	CDoppelGangerMonsterHerd Herd[MAX_DOPPELGANGER_HERD];	// +256
	CRITICAL_SECTION critBox;	// +24296
};

struct DOPPELGANGER_ROOM	// dump G + 2216 + 98040 * room
{
	DOPPELGANGER_PARTY Party[MAX_DOPPELGANGER_PARTY];
	BYTE btState;	// +97856
	int iUserCount;	// +97904
	int iPartyCount;	// +97908
	int iWinner;	// +97912
	ULONGLONG i64ReadyTick;	// +97920
	ULONGLONG i64HerdTick;	// +97944
	ULONGLONG i64PosTick;	// +97952
	ULONGLONG i64StateTick;	// +97960
	bool bEndNotice;	// +97969
	bool bResult;	// +97970
	ULONGLONG i64ResultTick;	// +97976
	int iCloseStep;	// +97984
	bool bReadyNotice;	// +97988
};

class CDoppelGanger
{
public:
	CDoppelGanger(void);
	virtual ~CDoppelGanger(void);

	void DoppelgangerInfoLoad();	// dump 1403ACDA0 (DoppelGanger.ini)
	void DoppelgangerProcessInit();	// dump 1403ACCB0

	void ProcDoppelganger();	// dump 1403A6570
	void MoveDoppelgangerMonsterProc();	// dump 1403AC880

	BYTE GetState(int iRoom);	// dump 1403A95A0
	void SetState(int iRoom, BYTE btState);	// dump 1403A95D0
	bool IsEventEnable() { return this->m_bDoppelGangerEnable; }

	BOOL EnterDoppelgangerEvent(int aIndex, BYTE btItemPos);	// dump 1403A8150
	void UserLeave(LPOBJ lpObj, bool bFailMsg);	// dump 1403AAE60 + 1403AD440 from the close / move / die hooks
	bool IsTeamBattle(LPOBJ lpObj, LPOBJ lpTargetObj);	// gObjPlayerKiller: no PK in the team battle
	bool IsHerdMonster(int iClass);	// dump 1403B08E0
	bool CanTeleport(LPOBJ lpObj);

	void PlatformLugardAct(OBJECTSTRUCT *lpNpc, OBJECTSTRUCT *lpObj);	// dump 1403AD4E0
	void MiddleTreasureAct(OBJECTSTRUCT *lpNpc, OBJECTSTRUCT *lpObj);	// dump 1403ADD70
	void LastTreasureAct(OBJECTSTRUCT *lpNpc, OBJECTSTRUCT *lpObj);	// dump 1403AE4C0

	void CheckDoppelgangerMonsterPos(OBJECTSTRUCT *lpObj);	// dump 1403ACF40
	void MonsterDie(LPOBJ lpObj);	// gObjLifeCheck dump 704940
	void AddKillCount(LPOBJ lpObj);	// dump 1403AD910
	void DelTreasureBox(int nIndex, int nMonsterClass);

	void SelfExplosion(int aIndex, CMagicInf *lpMagic, int aTargetIndex);	// dump 1403B00A0
	void AngerKillerAttack(OBJECTSTRUCT *lpObj);	// dump 1403B0280

	float GetDoppelGangerExpRate() { return this->m_fDPExpRate; }
	float GetDoppelGangerMLExpRate() { return this->m_fDPMasterLevelExpRate; }
	float GetDoppelGangerMJExpRate() { return this->m_fDPMajesticExpRate; }	// dump 14136A3FC (gObjExpPartyRenewal 140670799)

	void GetNextEventTime(BYTE * lpHour, BYTE * lpMinute);	// dump 1403B09A0, also the ExDataServer remain time answer (1403EADAC)

private:
	DOPPELGANGER_PARTY * GetParty(int iRoom, int iParty);
	LPOBJ GetPartyUser(int iRoom, int iParty, int aIndex); // local: playing user linked to this room0..6 / lane0..3 and roster
	void DeleteRoomMonster(int iRoom, int iParty, int iMonster, int iClass); // local: delete only a class/map/room/lane match
	CItem* GetEnterTicket(LPOBJ lpObj, BYTE btItemPos); // local: bag-relative wire position; NULL for wrapped/outside slots
	void ClearRoomInfo(int iRoom);	// dump 1403A9F50
	void ProcState_None(int iRoom);	// dump 1403A65E0
	void ProcState_Ready(int iRoom);	// dump 1403A6850
	void ProcState_Playing(int iRoom);	// dump 1403A6CC0
	void ProcState_End(int iRoom);	// dump 1403A7900
	void ProcState_TeamBattle(int iRoom);	// dump 1403A6F70
	void SetState_None(int iRoom);	// dump 1403A9670
	void SetState_Ready(int iRoom);	// dump 1403A9820
	void SetState_Playing(int iRoom);	// dump 1403A99F0
	void SetState_End(int iRoom);	// dump 1403A9C90
	void SetState_TeamBattle(int iRoom);	// dump 1403A9DF0

	int RegisterParty(int iRoom, int iPartyNumber);	// dump 1403A8E60
	void UnregisterParty(int iRoom, int iParty);	// dump 1403AF330
	BOOL EnterParty(int iRoom, int aIndex, BYTE btItemPos);	// dump 1403A8B20
	void MovePartyToLane(int iRoom, int iParty);	// dump 1403A9460
	void KickParty(int iRoom, int iParty);	// dump 1403A7EA0
	void KickRoom(int iRoom);	// dump 1403A7C40
	void RestoreTicket(int aIndex);	// dump 1403ADB50
	void UpdateRoomUserCount(int iRoom);	// dump 1403AD410
	int GetWinner(int iRoom);	// dump 1403AD6B0
	void GiveWinnerReward(int iRoom, int iParty);
	void SendResult(int iRoom, int iParty, BYTE btResult);	// dump 1403AF5B0
	UINT64 LevelUp(int iUserIndex, UINT64 iAddExp);	// dump 1403AF930
	void SendResultToUser(LPOBJ lpObj, BYTE btResult);	// dump 1403AD440

	void ArrangeMonsterHerd(int iRoom, int iParty);	// dump 1403AA9D0
	void ProcMonsterHerd(int iRoom, ULONGLONG i64CurTime);	// dump 1403AB130
	int GetFreeHerdIndex(int iRoom, int iParty);	// dump 1403AB380
	void AddRandomHerdMonsters(int iRoom, int iParty, int iHerd);	// dump 1403AB4D0
	void AddMonsterHerd(int iRoom, int iParty, int iHerd, int iClass, BOOL bAttackFirst);	// dump 1403AB640
	void StopAllHerds(int iRoom, int iParty);	// dump 1403AEBD0
	void SetIceWorkerRegen(int iRoom, int iParty, BYTE btPos);	// dump 1403AC630
	void DelIceWorkerIndex(int iRoom, int iParty, int iIndex);	// dump 1403ABCC0 / 1403ABD70
	int GetMonsterAttr(int iClass, int iType);	// dump 1403ABAF0: 0 level, 1 hp, 2 / 3 damage, 4 defense

	BOOL AddMiddleTreasureBoxAll(int iRoom, int iParty, BYTE btX, BYTE btY);	// dump 1403AEEB0
	int AddMiddleTreasureBox(int iRoom, int iParty, BYTE btX, BYTE btY);	// dump 1403AF140
	BOOL AddLastTreasureBox(int iRoom, int iParty);	// dump 1403AD960
	int AddMonsterLarva(int iRoom, int iParty, BYTE btX, BYTE btY, int nLevel, int nHp, int nAttMin, int nAttMax, int nDef);	// dump 1403AE7F0
	void DelLarvaAll(int iRoom, int iParty);	// dump 1403AA350

	void SendState(int iRoom, BYTE btState);	// dump 1403AA130 BF:10
	void SendNotice(int iRoom, BYTE btMsg);	// dump 1403AEA70 0x92
	void SendPartyMsgLang(int iRoom, int iParty, int iTextID, ...);	// Lang text in the language of each user
	void SendMonsterPos(int iRoom, int iParty);	// dump 1403AA3E0 BF:0F
	void SendUserPos(int iRoom, int iParty);	// dump 1403AA590 BF:12
	void SendGoalCount(int iRoom, int iParty);	// dump 1403AD230 BF:14
	void SendIceWorkerInfo(int iRoom, int iParty, BYTE btState, BYTE btPos);	// BF:11
	void SendWaitingZone(int iRoom, int iParty, BYTE btMapSetType);	// dump 1403AED10 0x46

	bool m_bDoppelGangerEnable;
	float m_fDPExpRate;
	float m_fDPMasterLevelExpRate;
	float m_fDPMajesticExpRate;
	int m_iBaseContributionReward;
	int m_iContributionRewardLevelCalcValue;
	CDoppelGangerPosInfo m_PosInfo;
	CDoppelGangerEventInfo m_DPEventInfo;
	LPMONSTER_ATTRIBUTE m_pDoppelGangerAttr[MAX_DOPPELGANGER_MONSTER_ATTR];
	DOPPELGANGER_ROOM m_Room[MAX_DOPPELGANGER_ROOM];
	CRITICAL_SECTION m_critUserData;	// dump unk_1414123E8
	bool m_bNotifyStarted;	// dump byte_1414123D8
	ULONGLONG m_i64NotifyTick;	// dump qword_1414123D0

	friend class CDoppelGangerMonsterHerd;
};

extern CDoppelGanger g_DoppelGanger;

#endif
