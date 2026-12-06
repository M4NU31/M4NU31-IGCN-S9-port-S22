//////////////////////////////////////////////////////////////////////
// MonsterRegenSpanTime.h
// Random respawn delay of monsters of MonsterSpawn.xml, Data\Monsters\MonsterRegenSpanTime.xml (dump CMonsterRegenSpanTime 1400BFCE0)
#ifndef MONSTERREGENSPANTIME_H
#define MONSTERREGENSPANTIME_H

#pragma once

#include <map>

// MonsterRegenSpanTime.xml: independent inclusive hour/minute/second ranges.
// A reversed range selects its minimum. The result uses the original DWORD-ms
// arithmetic; it changes only the runtime MaxRegenTime of configured spawns.
struct MONSTER_REGEN_SPAN_TIME
{
	int iMinHour;
	int iMinMinute;
	int iMinSecond;
	int iMaxHour;
	int iMaxMinute;
	int iMaxSecond;
};

struct OBJECTSTRUCT;

class CMonsterRegenSpanTime
{
public:
	CMonsterRegenSpanTime();
	virtual ~CMonsterRegenSpanTime();

	void Load(LPSTR szFile);
	void SetRegenTime(OBJECTSTRUCT * lpObj);	// on death, MaxRegenTime of the monster

private:
	std::map<int, MONSTER_REGEN_SPAN_TIME> m_mapSpanTime;	// by monster class
};

extern CMonsterRegenSpanTime g_MonsterRegenSpanTime;

#endif
