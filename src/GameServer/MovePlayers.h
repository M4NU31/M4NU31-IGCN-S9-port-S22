//////////////////////////////////////////////////////////////////////
// MovePlayers.h
// S22 CMovePlayers (dump 1400C0274..1400C0D45, vtable 1409CCCB0): at the scheduled minutes, every playing character
// standing in one of the ActiveMaps of the schedule is moved to Gate. Data\Warps\MovePlayers.xml (not shipped: disabled).
#ifndef MOVEPLAYERS_H
#define MOVEPLAYERS_H

#pragma once

#include <vector>

#define MOVE_PLAYERS_MAX_MAP 200

struct MOVE_PLAYERS_SCHEDULE	// 0xE0 bytes in the dump
{
	int iYear;	// +0x00, -1 = any
	int iMonth;	// +0x04
	int iDay;	// +0x08
	int iDayOfWeek;	// +0x0C, 1 = Sunday
	int iHour;	// +0x10
	int iMinute;	// +0x14
	BYTE btActiveMap[MOVE_PLAYERS_MAX_MAP];	// +0x18
};

class CMovePlayers
{
public:
	CMovePlayers();
	virtual ~CMovePlayers();

	void Init();	// dump 1400C0320
	void LoadFile(LPSTR szFile);	// dump 1400C0360
	void Run();	// dump 1400C0B10, TimerProcQueue 140538D45

private:
	bool CheckTime(MOVE_PLAYERS_SCHEDULE * lpSchedule);	// dump 1400C0C10

	bool m_bEnable;	// +0x08
	int m_iGate;	// +0x0C
	std::vector<MOVE_PLAYERS_SCHEDULE> m_vtSchedule;	// +0x10
	ULONGLONG m_dwLastTick;	// +0x28
};

extern CMovePlayers g_MovePlayers;

#endif
