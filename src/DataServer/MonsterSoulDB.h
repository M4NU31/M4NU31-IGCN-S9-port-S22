//////////////////////////////////////////////////////////////////////
// MonsterSoulDB.h
// S22: MonsterSoulDB of the dump (member of g_MonsterSoulDS at +0x1440, RTTI .?AVMonsterSoulDB@@, 0x7408 bytes,
// 140057A20..140057E29): IGC_MonsterSoul_Config (week info) and IGC_MonsterSoul_ItemBuyLimit.
#ifndef MONSTERSOULDB_H
#define MONSTERSOULDB_H

#pragma once

#define MAX_MONSTERSOUL_LEVEL			5
#define MAX_MONSTERSOUL_WEEK_MONSTER	4

#pragma pack(push, 1)
struct MONSTERSOUL_WEEK_INFO	// 0x58 bytes (IGC_MonsterSoul_Config, 4D:00 +0x08)
{
	INT64 i64NextResetTime;		// +0x00 NextResetTime (time_t)
	int iMonsterType[MAX_MONSTERSOUL_LEVEL][MAX_MONSTERSOUL_WEEK_MONSTER];	// +0x08 Level%dMonsterType%d (area ID, -1 none)
};
static_assert(sizeof(MONSTERSOUL_WEEK_INFO) == 0x58, "MONSTERSOUL_WEEK_INFO size");
#pragma pack(pop)

class MonsterSoulDB
{
public:
	MonsterSoulDB();							// 140057A20
	virtual ~MonsterSoulDB();					// 140057A50

	BOOL Connect();								// 140057AB0
	bool LoadWeekInfo(MONSTERSOUL_WEEK_INFO * lpInfo);	// 140057B50
	void SaveWeekInfo(MONSTERSOUL_WEEK_INFO * lpInfo);	// 140057CD0
	void SetBuyLimit(int iAvailablePurchases);	// 140057E00

	CQuery m_DBQuery;							// +0x08
};

#endif
