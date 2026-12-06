//////////////////////////////////////////////////////////////////////
// MonsterRegenSystem.h
// Monster group spawns, Data\Monsters\MonsterSpawn_Group.xml (dump CMonsterRegenSystem 140547960..140549610)
#ifndef MONSTERREGENSYSTEM_H
#define MONSTERREGENSYSTEM_H

#include <ctime>
#include <string>

#define MAX_REGEN_AREA 50
#define MAX_MONSTER_INDEX_INFO 50
#define MAX_REGEN_TIME_TABLE 50
#define MAX_MONSTER_ACCOUNT_NUM_INFO 255
#define MAX_MONSTER_GROUP_INFO 255
#define MAX_REGEN_PRE_NOTICE 5	// minutes before the spawn

// One exclusive rectangle of a group map; coordinates are terrain tiles.
struct _stRegenArea
{
	_stRegenArea()
	{
		this->m_nBeginX = -1;
		this->m_nBeginY = -1;
		this->m_nEndX = -1;
		this->m_nEndY = -1;
	}

	int m_nBeginX;
	int m_nBeginY;
	int m_nEndX;
	int m_nEndY;
};

// One of 50 configured monster rows. Count/MoveRange/SpawnType are counts/tiles;
// HP is double, attributes override only when OverrideDefaultSettings == 1.
struct _stMonsterIndexInf
{
	// S22 IGC.GameServer_R_dump.exe sub_1405475D0: defaults of one monster row.
	_stMonsterIndexInf()
	{
		this->m_nMonsterIndex = -1;
		this->m_nCnt = 0;
		this->m_nMoveRange = 0;
		this->m_nSpawnType = 0;
		this->m_nOverrideDefaultSettings = 0;
		this->m_nEventId = -1;
		this->m_dHP = 0.0;
		this->m_nDamageMin = 0;
		this->m_nDamageMax = 0;
		this->m_nDefense = 0;
		this->m_nAttackRate = 0;
		this->m_nDefenseRate = 0;
		this->m_bSendKillNotice = false;
		this->m_nKillCount = 0;
		this->m_bEliteMark = false;
	}

	int m_nMonsterIndex;
	int m_nCnt;
	int m_nMoveRange;
	int m_nSpawnType;	// > 0: spawned around the boss at this distance
	int m_nOverrideDefaultSettings;
	int m_nEventId;	// event bag of ItemBagScript.lua
	double m_dHP;
	int m_nDamageMin;
	int m_nDamageMax;
	int m_nDefense;
	int m_nAttackRate;
	int m_nDefenseRate;
	bool m_bSendKillNotice;
	std::string m_sKillNotice;
	int m_nKillCount;
	bool m_bEliteMark;
};

// Group rectangles and monster definitions; group index is 0..254, -1 unused.
struct _stMonsterPosition
{
	_stMonsterPosition()
	{
		this->m_nGroupNumber = -1;
		this->m_nRegenAreaCnt = 0;
	}

	_stRegenArea m_stRegenArea[MAX_REGEN_AREA];
	_stMonsterIndexInf m_stMonsterIndexInfo[MAX_MONSTER_INDEX_INFO];
	int m_nGroupNumber;
	int m_nRegenAreaCnt;
};

// One of 50 local-calendar schedules. -1 day/month-week means any day; hour
// and minute are 0..23 / 0..59. AppearanceRate uses rand()%100 < rate.
// Regen/failed flags suppress retries within the same minute; notices use 1..5.
struct _stRegenTimeTable
{
	_stRegenTimeTable()
	{
		this->m_nDayOfMonth = -1;
		this->m_nDayOfWeek = -1;
		this->m_nHour = -1;
		this->m_nMinute = -1;
		this->m_nAppearanceRate = 0;
		this->m_bRegen = false;
		this->m_bFailedAppearanceRate = false;
		memset(this->m_bPreNoticeSent, 0, sizeof(this->m_bPreNoticeSent));
	}

	int m_nDayOfMonth;	// -1 any
	int m_nDayOfWeek;	// 1 Sunday .. 7 Saturday, -1 any
	int m_nHour;
	int m_nMinute;
	int m_nAppearanceRate;
	bool m_bRegen;
	bool m_bFailedAppearanceRate;
	bool m_bPreNoticeSent[MAX_REGEN_PRE_NOTICE + 1];
};

// Runtime owner for at most 255 spawned objects. Arrays track object index,
// its configuration row and whether its death was already counted. The latter
// two are local corrections, not fields transmitted to the client or database.
struct _stMonsterGroupInfo
{
	// S22 IGC.GameServer_R_dump.exe sub_1405476A0: group defaults. The exact-row
	// and consumed-death arrays below are local SDK corrections.
	_stMonsterGroupInfo()
	{
		this->m_bEnable = false;
		this->m_nGroupNumber = -1;
		this->m_nMapNumber = -1;
		this->m_nBossMonsterClass = -1;
		this->m_nBossMonsterIndex = -1;
		this->m_nDuration = -1;
		this->m_nLiveCount = 0;
		this->m_bAllowMove = false;
		this->m_nRegenType = -1;
		this->m_ui64RegenTick = 0;

		for (int i = 0; i < MAX_MONSTER_ACCOUNT_NUM_INFO; i++)
		{
			this->m_nMonsterAccountNum[i] = -1;
			this->m_nMonsterInfoIndex[i] = -1;
			this->m_bMonsterKilled[i] = false;
		}
	}

	bool m_bEnable;
	int m_nGroupNumber;
	int m_nMapNumber;
	int m_nBossMonsterClass;
	int m_nBossMonsterIndex;
	int m_nDuration;	// minutes, -1 until killed
	int m_nLiveCount;
	bool m_bAllowMove;
	int m_nRegenType;	// 0 by the time table
	UINT64 m_ui64RegenTick;
	std::string m_sSpawnNotice;
	std::string m_sDespawnNotice;
	std::string m_sPreNotice;	// %d minutes
	_stRegenTimeTable m_stRegenTimeTable[MAX_REGEN_TIME_TABLE];
	int m_nMonsterAccountNum[MAX_MONSTER_ACCOUNT_NUM_INFO];
	int m_nMonsterInfoIndex[MAX_MONSTER_ACCOUNT_NUM_INFO]; // 0..49 of m_stMonsterIndexInfo, -1 unused.
	bool m_bMonsterKilled[MAX_MONSTER_ACCOUNT_NUM_INFO]; // Exactly one counter/reward transition per spawn.
};

class CMonsterRegenSystem
{
public:
	CMonsterRegenSystem(void);
	virtual ~CMonsterRegenSystem(void);

	void LoadScript(char* lpFileName);
	void ClearMonsters(); // Local lifecycle integration: end owned spawns before a global object reload.
	void Run();	// dump 1405484C0
	bool MonsterKillCheck(LPOBJ lpPlayer, LPOBJ lpMonster);	// dump 140549370
	int GetRegenRemainMinutes(int nBossClass); // 140549710; SDK extension: class parameter, -1 if unavailable.
	bool IsLiveBossState(int nGroupNumber);	// dump 140548E50 (also Lua Monster.IsGroupRegenLiveBossState)
	int GetLiveBossIndex(int nGroupNumber);	// dump 140548EA0 (group 0, event panel): boss index while alive, -1 otherwise
	bool IsGroupMonster(LPOBJ lpMonster); // Local ownership validation for the movement consumer.
	bool IsAllowMove(int nGroupNumber);	// dump 1405496E0: AllowMove of the group (gObjMonsterMoveCheck)

private:
	void RegenMonster(int nGroupNumber);	// dump 140548680
	bool SetPosMonster(int aIndex, int nMapNumber, int nBeginX, int nBeginY, int nEndX, int nEndY);
	bool GetBoxPosition(int mapnumber, int ax, int ay, int aw, int ah, short &mx, short &my);
	bool IsDurationOver(int nGroupNumber);	// dump 140549610
	void DeleteMonster(int nGroupNumber, bool bNotice);	// dump 140548EE0
	void SendNoticeAll(const char * szMsg);
	bool IsRegenTime(int nGroupNumber, time_t tNow); // 140549040; one clock snapshot, including midnight/date corrections.
	bool IsOwnedMonster(int nGroupNumber, int nSlot, LPOBJ lpMonster); // Local group/slot/object identity check.
	time_t GetNextSpawnTime(const _stRegenTimeTable* lpTime, time_t tNow); // Local calendar correction for 140549040/140549710.

	bool						m_bLoadScript;
	bool						m_bSendMessage;
	int							m_nKillRewardType;	// 0 last hit, 1 most damage
	_stMonsterPosition			m_stMonsterPosition[MAX_MONSTER_GROUP_INFO];
	_stMonsterGroupInfo			m_stMonsterGroupInfo[MAX_MONSTER_GROUP_INFO];
};

extern CMonsterRegenSystem g_MonsterRegenSystem;

#endif

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG
//////////////////////////////////////////////////////////////////////

