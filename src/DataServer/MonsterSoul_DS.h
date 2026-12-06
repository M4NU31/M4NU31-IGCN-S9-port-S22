//////////////////////////////////////////////////////////////////////
// MonsterSoul_DS.h
// S22: MonsterSoul_DS of the dump (object g_MonsterSoulDS 1402CE478, RTTI .?AVMonsterSoul_DS@@, 0x8848 bytes,
// 140056BD0..1400579FD). Monster Soul converter: MonsterSoulConversion.xml (g_Config.MonsterSoulPath) and the
// monsters (areas) of the week chosen at random for each converter level, renewed at WeeklyReset and broadcast to the
// GameServers. ExDataServer head 4D: C1 4D:00 week info request -> C1 4D:00 (also broadcast at the reset).
#ifndef MONSTERSOUL_DS_H
#define MONSTERSOUL_DS_H

#pragma once

#include "MonsterSoulDB.h"

#define MAX_MONSTERSOUL_AREA	50	// 0x32

#pragma pack(push, 1)
struct MONSTERSOUL_AREA_INFO	// 0x14 bytes (MonsterSettings/Converter/Area)
{
	int iID;				// +0x00 ID (0..49, -1 none)
	int iMapNumber;			// +0x04 MapNumber
	int iMonsterIndex;		// +0x08 MonsterIndex
	int iReqSoulNumber;		// +0x0C ReqSoulNumber
	int iDropRate;			// +0x10 DropRate
};

struct MONSTERSOUL_CONVERTER_INFO	// 0x3F4 bytes (ConverterSettings/Converter)
{
	int iLevel;				// +0x00 Level 1..5 (-1 none)
	int iItemCode;			// +0x04 Cat * 512 + Index
	int iReqSoulNumber;		// +0x08 ReqSoulNumber: number of monsters of the week
	MONSTERSOUL_AREA_INFO m_Area[MAX_MONSTERSOUL_AREA];	// +0x0C
};
static_assert(sizeof(MONSTERSOUL_CONVERTER_INFO) == 0x3F4, "MONSTERSOUL_CONVERTER_INFO size");

struct PMSG_REQ_MONSTERSOUL_WEEK_INFO	// C1 4D:00 GS -> ExDataServer (14003B690)
{
	PBMSG_HEAD2 h;			// +0x00
};

struct SDHP_MONSTERSOUL_WEEK_INFO	// C1 4D:00 ExDataServer -> GS, 0x60 bytes (14003B690 answer, 1400577F0 broadcast)
{
	PBMSG_HEAD2 h;			// +0x00
	BYTE btResult;			// +0x04 1 = info loaded
	BYTE btReset;			// +0x05 1 = broadcast of a new week
	BYTE btPad06[2];		// +0x06
	MONSTERSOUL_WEEK_INFO m_WeekInfo;	// +0x08
};
static_assert(sizeof(SDHP_MONSTERSOUL_WEEK_INFO) == 0x60, "SDHP_MONSTERSOUL_WEEK_INFO size");
#pragma pack(pop)

class MonsterSoul_DS
{
public:
	MonsterSoul_DS();						// 140056BD0
	virtual ~MonsterSoul_DS();				// 140056C60 / 140056CA0

	void Init();							// 140056CC0
	void LoadFile(const char * szFile);		// 140056D00
	void LoadWeekInfo();					// 1400572E0
	void InitWeekInfo();					// 140057340
	bool GetWeekInfo(MONSTERSOUL_WEEK_INFO * lpInfo);	// 1400577B0
	void SecondProc();						// 1400577F0 (timer 0x3E8)
	MONSTERSOUL_CONVERTER_INFO * GetConverter(int iLevel);	// 140057940
	time_t GetNextResetTime();				// 140057980

	MONSTERSOUL_WEEK_INFO m_WeekInfo;		// +0x0008
	bool m_bLoaded;							// +0x0060
	int m_iWeeklyPurchasesNumber;			// +0x0064 MonsterSoulConversion WeeklyPurchasesNumber (3)
	int m_iResetDay;						// +0x0068 WeeklyReset Day (4, tm_wday)
	int m_iResetHour;						// +0x006C Hour (10)
	int m_iResetMinute;						// +0x0070 Minute (30)
	int m_iResetSecond;						// +0x0074 Second (0)
	MONSTERSOUL_CONVERTER_INFO m_Converter[MAX_MONSTERSOUL_LEVEL];	// +0x0078
	MonsterSoulDB m_DB;						// +0x1440
};

extern MonsterSoul_DS g_MonsterSoulDS;

void GDReqMonsterSoulWeekInfo(int aIndex, PMSG_REQ_MONSTERSOUL_WEEK_INFO * lpMsg);	// 4D:00 14003B690

#endif
