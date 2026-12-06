// Labyrinth.h: Labyrinth of Dimensions (S22), dump Labyrinth / LabyrinthMission / LabyrinthInfo 140443010..14044A9F0,
// Webzen S12 Labyrinth.cpp for the names. Events\LabyrinthOfDimension\LabyrinthOfDimension.xml / _Path.xml / _League.xml.
// Played on the instance server (ServerType 5): the normal servers send the user to the gate 533 (map 115), the instance
// server gives every player an instance map. Client head 0x77, ExDataServer head 0x77 (league).
#ifndef LABYRINTH_H
#define LABYRINTH_H

#pragma once

#include <map>
#include <vector>
#include "prodef.h"

class OBJECTSTRUCT;
typedef OBJECTSTRUCT * LPOBJ;

#define MAX_LAB_MISSION_TRAIT	6
#define MAX_LAB_GATE			4
#define MAX_LAB_ZONE			100
#define MAX_LAB_MAIN_MISSION	5
#define MAX_LAB_FLOOR			41
#define MAX_LAB_FLOOR_FLAG		50
#define MAX_LAB_LEAGUE_DAY		31
#define MAX_LAB_LEAGUE_RANK		5
#define LABYRINTH_MAP			115
#define LABYRINTH_GATE			533
#define LABYRINTH_ENTER_ITEM	ITEMGET(14,430)	// Elena's Letter
#define LABYRINTH_REWARD_BOX	ITEMGET(14,403)	// Labyrinth Box (Lower) / (Medium) 14,404 / (Higher) 14,405
#define LABYRINTH_POS_X			22
#define LABYRINTH_POS_Y			13

// S22 monster class: native respawn 140425E93 and Labyrinth hit 140670D62.
// Enumerator identity is shared with the S22 client; the owning server enum is local.
enum LABYRINTH_MONSTER_CLASS
{
	MONSTER_LABYRINTH_GOBLIN = 757,
};

enum EN_LAB_GATE_POSITION
{
	LAB_POS_UP = 0,
	LAB_POS_DOWN = 1,
	LAB_POS_LEFT = 2,
	LAB_POS_RIGHT = 3,
};

enum EN_LAB_GATE_STATE
{
	LAB_GATE_CLOSE = 0,
	LAB_GATE_OPENED = 1,
	LAB_GATE_OPTIONED = 2,	// opens when the mission of the zone is done
	LAB_GATE_REQ_USE_KEY = 3,
};

enum EN_LAB_ZONE_TYPE
{
	LAB_ZONE_TYPE_NONE = 0,
	LAB_ZONE_TYPE_ENTRANCE = 1,
	LAB_ZONE_TYPE_NORMAL = 2,
	LAB_ZONE_TYPE_TRAP = 3,
	LAB_ZONE_TYPE_MAIN_MISSION = 4,
};

enum EN_LAB_MISSION	// S22 numbering (LabyrinthOfDimension.xml TypeX)
{
	LAB_MISSION_NONE = -1,
	LAB_MISSION_MONSTER_KILL = 1,
	LAB_MISSION_TIME_LIMIT = 2,	// kill within 60 s
	LAB_MISSION_DAMAGE = 3,
	LAB_MISSION_HELPER_TIME = 4,
	LAB_MISSION_NOT_USE_HEALTH_POTION = 5,
	LAB_MISSION_NOT_USE_MANA_POTION = 6,
	LAB_MISSION_EXP = 7,
};

enum EN_LAB_MISSION_STATE
{
	LAB_MISSION_STATE_NONE = 0,
	LAB_MISSION_ING = 1,
	LAB_MISSION_FAIL = 2,
	LAB_MISSION_SUCCESS = 3,
};

enum EN_LAB_REWARD_STATE
{
	LAB_REWARD_STATE_NONE = 0,
	LAB_REWARD_STATE_SELECTED_REWARD = 1,
	LAB_REWARD_STATE_USER_CHECKED = 2,
	LAB_REWARD_STATE_COMPLETE_REWARD = 3,
};

enum EN_LAB_ERROR
{
	LAB_ERROR_NONE = 0,
	LAB_ERROR_ACCESS_OUT_OF_RANGE = 3,
	LAB_ERROR_NOT_FOUND_SUB_MISSION_INFO = 4,
	LAB_ERROR_NOT_FOUND_ENTRANCE_ZONE = 5,
	LAB_ERROR_NOT_USER = 6,
	LAB_ERROR_INVALID_USER = 7,
	LAB_ERROR_MISMATCH_ZONE_TYPE_INDEX = 9,
};

enum EN_LAB_ENTER_RESULT	// 77:00 [5]
{
	LAB_ENTER_OK = 0,
	LAB_ENTER_TIME_LIMIT = 2,
	LAB_ENTER_LEVEL = 3,
	LAB_ENTER_INSTANCE_FAIL = 5,
	LAB_ENTER_MAX_ENTRY = 18,
	LAB_ENTER_DB_NOT_LOADED = 100,
};

struct _LAB_ZONE_MISSION_TYPE_TRAIT
{
	int nMissionType;
	int nMissionValue;
};

struct _LAB_ZONE_TRAIT
{
	int nZoneType;
	int nZoneIndex;
	_LAB_ZONE_MISSION_TYPE_TRAIT stMissionTrait[MAX_LAB_MISSION_TRAIT];
	std::map<int, int> mapMonsterGen;	// monster class -> count
};

struct _LAB_ZONE
{
	int nRow;
	int nCol;
	int nLabIndex;	// EventMaps ID the client renders
	int nZoneType;
	int nZoneIndex;
	BYTE btGate[MAX_LAB_GATE];
};

struct _LAB_EVENT_MAP	// S22 LabyrinthOfDimension.xml <EventMaps><Map>, 12 bytes in the dump
{
	int nID;
	WORD wIndex;
	BYTE btStartX;
	BYTE btStartY;
	BYTE btEndX;
	BYTE btEndY;
};

struct _LAB_ZONE_CONFIGURATION
{
	int nLabConfigNum;
	int nRow;
	int nCol;
	_LAB_ZONE stZone[MAX_LAB_ZONE];
};

struct _LAB_REBALANCING_CONST_VALUE
{
	float fHP;
	float fDamageMin;
	float fDamageMax;
	float fDefense;
	float fExpLevel;
};

struct _LAB_MISSION
{
	void Clear()
	{
		nZoneNumber = -1;
		nIsMainMission = 0;
		nMainMissionOrdering = 0;
		nMissionType = LAB_MISSION_NONE;
		nMissionValue = 0;
		nScoreValue = 0;
		dwStartTick = 0;
		nMissionState = LAB_MISSION_STATE_NONE;
		nRewardItemType = -1;
		nRewardValue = 0;
		nRewardState = LAB_REWARD_STATE_NONE;
	}

	int nZoneNumber;
	int nIsMainMission;
	int nMainMissionOrdering;
	int nMissionType;
	DWORD nMissionValue;
	DWORD nScoreValue;
	ULONGLONG dwStartTick;	// time limit missions
	int nMissionState;
	int nRewardItemType;
	int nRewardValue;	// count
	int nRewardState;
};

struct _LAB_SCHEDULE_DAY
{
	int iWeek;	// 1..5, 0 = not in the schedule
	int iDay;
	int iType;	// 0 league start, 1 play, 2 reward
};

class LabyrinthInfo
{
public:
	LabyrinthInfo();

	void Init();	// dump 140449900

	bool IsPlaying() { return this->m_bPlaying; }

	_LAB_MISSION * GetSubMission(int nZoneNumber);
	_LAB_MISSION * GetProgressQuestMission(int nZoneNumber, int nZoneType);
	bool CheckClearMainMission();
	bool CheckClearSubMission(int nZoneNumber);
	bool CheckMissionClear(int nZoneType, int nZoneNumber);
	int GetMiddleZonePathCount();
	void AddZonePath(int nZoneNumber);
	void AddLabyrinthMission(int nZoneNumber, int nMissionType, int nMissionValue, int nIsMainMission, int nMainMissionOrdering);
	void SelectRewardInfo(int aIndex, int nMainMissionOrdering);
	void GiveRewardItem(int aIndex);
	void CheckLabyrinthUserAbility(LPOBJ lpObj);

	bool m_bPlaying;
	int m_nConfigNum;
	int m_nCurrentZone;
	int m_nDimensionLevel;
	ULONGLONG m_dwEnterTick;
	UINT64 m_nEntireKillMonCnt;
	UINT64 m_nEntireExp;
	bool m_bGoblinKilled;	// dump +0x30: set when the goblin (757) is hit, gives the goblin point of the clear
	bool m_bDBInfoLoad;
	std::vector<int> m_vecZonePath;
	std::map<int, _LAB_MISSION> m_mapSubMission;
	std::vector<_LAB_MISSION> m_vecMainMission;
	int m_nLeaguePoint;	// EDS Point
	int m_nClearPoint;
	int m_nTodayClear;	// EDS TodayClear
	BYTE m_btFloorFlag[MAX_LAB_FLOOR_FLAG];	// floors cleared in this league (EDS VisitedFloor)
	int m_nLabAttackMaxValue;
	int m_nLabAttackMinValue;
	int m_nLabDefenceValue;
};

#pragma pack(1)

struct PMSG_REQ_LABYRINTH_FLOOR	// C1 77:00 / 77:01
{
	PBMSG_HEAD2 h;
	WORD wFloor;	// 4
};

struct PMSG_REQ_MOVE_LABYRINTH_ZONE	// C1 77:05
{
	PBMSG_HEAD2 h;
	BYTE btGatePosition;	// 4
};

struct PMSG_ANS_LABYRINTH_ENTER	// C1 77:00, 12 bytes
{
	PBMSG_HEAD2 h;
	BYTE btFlag;	// 4: 1 = instance ready, send 77:01
	BYTE btResult;	// 5
	BYTE btReserved[2];
	DWORD dwValue;	// 8: 10 with the time limit
};

struct PMSG_ANS_MOVE_LABYRINTH_ZONE	// C3 77:01, 19 bytes
{
	PBMSG_HEAD2 h;
	BYTE btResult;	// 4
	BYTE btMapNumber;	// 5
	BYTE btX;	// 6
	BYTE btY;	// 7
	BYTE btMaxColumn;	// 8
	BYTE btMaxRow;	// 9
	BYTE btColumn;	// 10
	BYTE btRow;	// 11
	BYTE btMapIndex;	// 12
	BYTE btZoneType;	// 13
	BYTE btZoneIndex;	// 14
	BYTE btGate[MAX_LAB_GATE];	// 15
};

struct PMSG_LABYRINTH_ZONE_PATH_HEAD	// C2 77:04, 6 + count * 6
{
	PWMSG_HEAD2 h;
	BYTE btCount;	// 5
};

struct PMSG_LABYRINTH_ZONE_PATH	// 6 bytes
{
	BYTE btZoneNumber;	// 0
	BYTE btZoneType;	// 1
	BYTE btGate[MAX_LAB_GATE];	// 2
};

struct PMSG_LABYRINTH_MAIN_MISSION_HEAD	// C1 77:06, 5 + count * 12
{
	PBMSG_HEAD2 h;
	BYTE btCount;	// 4
};

struct PMSG_LABYRINTH_MAIN_MISSION	// 12 bytes
{
	BYTE btOrder;	// 0
	BYTE btState;	// 1
	BYTE btType;	// 2
	BYTE btReserved;
	DWORD dwScoreValue;	// 4
	DWORD dwMissionValue;	// 8
};

struct PMSG_LABYRINTH_DIMENSION_LEVEL	// C1 77:15, 12 bytes
{
	PBMSG_HEAD2 h;
	BYTE btFloor;	// 4
	BYTE btReserved[3];
	DWORD dwReserved;	// 8
};

struct PMSG_LABYRINTH_MISSION_FAIL	// C1 77:16, 4 bytes: back to the entrance
{
	PBMSG_HEAD2 h;
};

struct PMSG_LABYRINTH_TIME_LIMIT	// C1 77:17, 8 bytes
{
	PBMSG_HEAD2 h;
	DWORD dwTime;	// 4: ms
};

struct PMSG_LABYRINTH_GOBLIN_KILL	// C1 77:19, 6 bytes
{
	PBMSG_HEAD2 h;
	BYTE btResult;	// 4: 1
	BYTE btValue;	// 5: 0xFF
};

struct PMSG_LABYRINTH_VISITED_FLOOR_HEAD	// C1 77:21, 4 + count: one byte per floor cleared in the league
{
	PBMSG_HEAD2 h;
};

struct PMSG_LABYRINTH_MISSION_INFO	// C1 77:03 sub mission / 77:07 main mission, 16 bytes
{
	PBMSG_HEAD2 h;
	BYTE btData[4];	// 77:03: state, type / 77:07: order, state, type
	DWORD dwScoreValue;	// 8
	DWORD dwMissionValue;	// 12
};

struct PMSG_LABYRINTH_CLEAR	// C1 77:14, 40 bytes
{
	PBMSG_HEAD2 h;
	WORD wFloor;	// 4
	WORD wReserved;
	UINT64 nEntireExp;	// 8
	UINT64 nEntireKillMonCnt;	// 16
	WORD wRewardItem;	// 24
	WORD wFloorPoint;	// 26
	WORD wGoblinPoint;	// 28
	WORD wFirstPlayPoint;	// 30
	WORD wFastFinishPoint;	// 32
	WORD wReserved2;
	DWORD dwClearSeconds;	// 36
};

struct PMSG_LABYRINTH_LEAGUE_RANK
{
	char szName[MAX_ACCOUNT_LEN + 1];	// 0
	BYTE btReserved[5];
	UINT64 nPoint;	// 16
	WORD wReserved;	// 24
	BYTE btClass;	// 26
	BYTE btReserved2[5];
};

struct PMSG_LABYRINTH_LEAGUE_INFO	// C1 77:18, 192 bytes
{
	PBMSG_HEAD2 h;
	DWORD dwGroupNum;	// 4
	WORD wGroupLevel;	// 8
	WORD wWeek;	// 10
	DWORD dwTopLevelGroup;	// 12
	UINT64 nLeftSeconds;	// 16
	PMSG_LABYRINTH_LEAGUE_RANK Rank[MAX_LAB_LEAGUE_RANK];	// 24
	DWORD dwValue;	// 184
	BYTE btReserved[4];
};

// ExDataServer

struct PMSG_GD_LABYRINTH_USER	// C2 77:00 (32) / 77:01 (36) / 77:02 (40) / 77:03 (96)
{
	PWMSG_HEAD2 h;
	char szAccountID[MAX_ACCOUNT_LEN + 1];	// 5
	char szName[MAX_ACCOUNT_LEN + 1];	// 16
	BYTE btReserved;
	int nUserIndex;	// 28
};

struct PMSG_GD_LABYRINTH_LEAGUE_INFO	// C2 77:01, 36 bytes
{
	PMSG_GD_LABYRINTH_USER User;
	BYTE btClass;	// 32
	BYTE btReserved[3];
};

struct PMSG_GD_LABYRINTH_LEAGUE_LOG	// C2 77:02, 40 bytes: IGC_LabyrinthLeagueLogSetSave
{
	PMSG_GD_LABYRINTH_USER User;
	int nFloor;	// 32
	int nPoint;	// 36
};

struct PMSG_GD_LABYRINTH_LEAGUE_POINT	// C2 77:03, 96 bytes: IGC_LabyrinthLeagueSavePoint + VisitedFloor
{
	PMSG_GD_LABYRINTH_USER User;
	int nPoint;	// 32
	BYTE btVisitedFloor[MAX_LAB_FLOOR_FLAG];	// 36
	BYTE btReserved[2];
	INT64 tTime;	// 88
};

struct PMSG_GD_LABYRINTH_LEAGUE_REWARD	// C2 77:04, 16 bytes
{
	PWMSG_HEAD2 h;
	BYTE btReserved[3];
	int nMonth;	// 8
	int bRewardDay;	// 12
};

struct PMSG_DG_LABYRINTH_INFO	// C2 77:00, 76 bytes: IGC_Labyrinth_LoadUserInfo
{
	PWMSG_HEAD2 h;
	BYTE btReserved[3];
	int nUserIndex;	// 8
	BYTE btResult;	// 12: 0 ok, 1 empty, 2 abnormal
	BYTE btReserved2[3];
	int nPoint;	// 16
	int nTodayClear;	// 20
	BYTE btVisitedFloor[MAX_LAB_FLOOR_FLAG];	// 24
	BYTE btReserved3[2];
};

struct PMSG_DG_LABYRINTH_LEAGUE_RANK
{
	BYTE btReserved[11];
	char szName[MAX_ACCOUNT_LEN + 1];	// 11
	BYTE btReserved2[2];
	UINT64 nPoint;	// 24
	WORD wReserved;	// 32
	BYTE btClass;	// 34
	BYTE btReserved3[21];
};

struct PMSG_DG_LABYRINTH_LEAGUE_INFO	// C2 77:01, 320 bytes: IGC_Labyrinth_LoadUserLeagueData
{
	PWMSG_HEAD2 h;
	BYTE btReserved[3];
	int nUserIndex;	// 8
	BYTE btResult;	// 12
	BYTE btReserved2[3];
	int nTopLevelGroup;	// 16
	BYTE btReserved3[4];
	int nGroupNum;	// 24
	int nGroupLevel;	// 28
	int nCount;	// 32
	BYTE btReserved4[4];
	PMSG_DG_LABYRINTH_LEAGUE_RANK Rank[MAX_LAB_LEAGUE_RANK];	// 40
};

struct PMSG_DG_LABYRINTH_LEAGUE_WINNER	// C2 77:05, 40 bytes: DataServer SDHP_LABYRINTH_LEAGUE_WINNER, read by dump 140446C40 (+8 account, +0x13 name)
{
	PWMSG_HEAD2 h;
	BYTE btReserved[3];
	char szAccountID[MAX_ACCOUNT_LEN + 1];	// 8
	char szName[MAX_ACCOUNT_LEN + 1];	// 19
	BYTE btReserved2[2];
	int nLevel;	// 32: 0..3
	int bOffline;	// 36: 1 the winner is not connected
};

#pragma pack()

static_assert(sizeof(PMSG_ANS_LABYRINTH_ENTER) == 12, "PMSG_ANS_LABYRINTH_ENTER size");
static_assert(sizeof(PMSG_LABYRINTH_ZONE_PATH_HEAD) == 6, "PMSG_LABYRINTH_ZONE_PATH_HEAD size");
static_assert(sizeof(PMSG_LABYRINTH_ZONE_PATH) == 6, "PMSG_LABYRINTH_ZONE_PATH size");
static_assert(sizeof(PMSG_LABYRINTH_MAIN_MISSION_HEAD) == 5, "PMSG_LABYRINTH_MAIN_MISSION_HEAD size");
static_assert(sizeof(PMSG_LABYRINTH_MAIN_MISSION) == 12, "PMSG_LABYRINTH_MAIN_MISSION size");
static_assert(sizeof(PMSG_LABYRINTH_DIMENSION_LEVEL) == 12, "PMSG_LABYRINTH_DIMENSION_LEVEL size");
static_assert(sizeof(PMSG_LABYRINTH_TIME_LIMIT) == 8, "PMSG_LABYRINTH_TIME_LIMIT size");
static_assert(sizeof(PMSG_LABYRINTH_GOBLIN_KILL) == 6, "PMSG_LABYRINTH_GOBLIN_KILL size");
static_assert(sizeof(PMSG_ANS_MOVE_LABYRINTH_ZONE) == 19, "PMSG_ANS_MOVE_LABYRINTH_ZONE size");
static_assert(sizeof(PMSG_LABYRINTH_MISSION_INFO) == 16, "PMSG_LABYRINTH_MISSION_INFO size");
static_assert(sizeof(PMSG_LABYRINTH_CLEAR) == 40, "PMSG_LABYRINTH_CLEAR size");
static_assert(sizeof(PMSG_LABYRINTH_LEAGUE_RANK) == 32, "PMSG_LABYRINTH_LEAGUE_RANK size");
static_assert(sizeof(PMSG_LABYRINTH_LEAGUE_INFO) == 192, "PMSG_LABYRINTH_LEAGUE_INFO size");
static_assert(sizeof(PMSG_GD_LABYRINTH_USER) == 32, "PMSG_GD_LABYRINTH_USER size");
static_assert(sizeof(PMSG_GD_LABYRINTH_LEAGUE_INFO) == 36, "PMSG_GD_LABYRINTH_LEAGUE_INFO size");
static_assert(sizeof(PMSG_GD_LABYRINTH_LEAGUE_LOG) == 40, "PMSG_GD_LABYRINTH_LEAGUE_LOG size");
static_assert(sizeof(PMSG_GD_LABYRINTH_LEAGUE_POINT) == 96, "PMSG_GD_LABYRINTH_LEAGUE_POINT size");
static_assert(sizeof(PMSG_GD_LABYRINTH_LEAGUE_REWARD) == 16, "PMSG_GD_LABYRINTH_LEAGUE_REWARD size");
static_assert(sizeof(PMSG_DG_LABYRINTH_INFO) == 76, "PMSG_DG_LABYRINTH_INFO size");
static_assert(sizeof(PMSG_DG_LABYRINTH_LEAGUE_RANK) == 56, "PMSG_DG_LABYRINTH_LEAGUE_RANK size");
static_assert(sizeof(PMSG_DG_LABYRINTH_LEAGUE_INFO) == 320, "PMSG_DG_LABYRINTH_LEAGUE_INFO size");
static_assert(sizeof(PMSG_DG_LABYRINTH_LEAGUE_WINNER) == 40, "PMSG_DG_LABYRINTH_LEAGUE_WINNER size");

class Labyrinth
{
public:
	Labyrinth();
	virtual ~Labyrinth();

	void LoadScript(const char *szFileName);
	void LoadPathScript(const char *szFileName);
	void LoadLeagueScript(const char *szFileName);

	_LAB_ZONE * GetLabyrinthZone(int nLabConfigNum, int nZoneNumber);
	_LAB_ZONE_TRAIT * GetZoneTrait(int nZoneType, int nZoneIndex);
	int ChangeExpMission(int aIndex, int nZoneType, int nZoneIndex, int &nMissionType, int &nMissionValue);

	int AddLabyrinthMissionDataSet(int aIndex, int nLabConfigNum);
	int FindEntranceZone(int nLabConfigNum, int &nZoneNumber);
	int FindMainMissionZone(int nLabConfigNum, int &nZoneNumber);
	int MoveLabyrinthZone(int aIndex, int nLabConfigNum, int nMoveZoneNumber);
	int LeaveLabyrinth(int aIndex);
	void LoggingLabyrinthMissionInfo(int aIndex);	// dump 140447D50
	void ReBalanceMonster(LPOBJ lpObj, LPOBJ lpMonsterObj);
	void AddLabyrinthMonster(LPOBJ lpObj, int nInstanceIndex, int nMonsterClass);

	bool IsPlayLimitTime();	// league start / reward days
	int GetScheduleWeek();
	int GetScheduleType();
	INT64 GetLeftLeagueSeconds();

	void CGReqLabyrinth(BYTE *aRecv, int aIndex);	// 0x77
	void CGReqCheckLabyrinthEntering(int aIndex, PMSG_REQ_LABYRINTH_FLOOR *lpMsg);
	void CGReqEnterLabyrinth(int aIndex, PMSG_REQ_LABYRINTH_FLOOR *lpMsg);
	void LoggingLabyrinthInfo(int aIndex);	// entry log: user info and the zone layout of its configuration
	void CGReqMoveLabyrinthZone(int aIndex, PMSG_REQ_MOVE_LABYRINTH_ZONE *lpMsg);
	void CGReqGetLabyrinthLeagueInfo(int aIndex);
	void CGReqLeaveLabyrinth(int aIndex);

	void GDReqLabyrinthInfo(int aIndex);
	void GDReqLabyrinthUserLeagueInfo(int aIndex);
	void GDReqLeagueLogSave(int aIndex, int nFloor, int nPoint);
	void GDReqLeagueSavePoint(int aIndex, int nPoint);
	void GDReqLeagueReward();	// TimerProcQueue timers 1009 / 1011 (MuTimer.cpp)
	void DGLabyrinthProtocol(BYTE *aRecv);	// ExDataServer 0x77
	void DGAnsLabyrinthInfo(PMSG_DG_LABYRINTH_INFO *lpMsg);
	void DGAnsLabyrinthUserLeagueInfo(PMSG_DG_LABYRINTH_LEAGUE_INFO *lpMsg);
	void DGAnsLeagueWinner(PMSG_DG_LABYRINTH_LEAGUE_WINNER *lpMsg);

	void SendRequestEnterResult(int aIndex, BYTE btFlag, BYTE btResult);
	void SendZonePath(int aIndex);
	void SendCurrentZoneMissionInfo(int aIndex, int nZoneNumber);
	void SendMainMissionInfo(int aIndex);
	void SendDimensionLevel(int aIndex);
	void SendVisitedFloor(int aIndex);
	void SendGoblinKill(int aIndex);

	void CheckPlayMission(int aIndex, int nObtainValue, int nMissionType);
	void ClearLabyrinth(int aIndex, bool bGMCheat = false);
	void CheatClearMission(int aIndex);	// dump 140447DB0, /labtestclear
	void MonsterDie(LPOBJ lpMonsterObj, LPOBJ lpObj);
	void AddExp(int aIndex, INT64 i64Exp);
	void LevelUpExp(LPOBJ lpObj, UINT64 ui64Exp);

	bool IsLabyrinthMap(int iMapNumber);
	int DrawRewardBox(int nFloor);

	bool m_bEnable;

private:
	int m_nGoblinType;
	int m_nGoblinRate;
	int m_nGoblinMaxZoneOpen;
	std::map<int, _LAB_REBALANCING_CONST_VALUE> m_mapRebalanceValue;
	std::vector<_LAB_ZONE_TRAIT> m_vecZoneTrait;
	std::vector<_LAB_EVENT_MAP> m_vecEventMap;	// S22 <EventMaps> (dump Labyrinth +0x8, loader 140443566; no reader in the dump)
	std::vector<_LAB_ZONE_CONFIGURATION> m_vecZoneConfig;

	_LAB_SCHEDULE_DAY m_Schedule[MAX_LAB_LEAGUE_DAY + 1];
	int m_nKillGoblinPoint;
	int m_nFirstPlayPoint;
	int m_nFastFinishPoint;
	int m_nFastFinishMaxTime;
	int m_nFloorFirstPoint[MAX_LAB_FLOOR + 1];
	int m_nFloorRepeatPoint[MAX_LAB_FLOOR + 1];
	int m_nRewardRate[3][MAX_LAB_FLOOR + 1];
	int m_nLeagueWinnerItem[4];
	int m_nLeagueWinnerItemCount[4];
};

extern Labyrinth g_Labyrinth;
extern int g_iLabyrinthMonsterElement;	// dump 1410ADF88: element 1..5 of the labyrinth monsters (gObjSetMonster), C1 77:18 value

#endif
