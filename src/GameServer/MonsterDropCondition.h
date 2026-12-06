//////////////////////////////////////////////////////////////////////
// MonsterDropCondition.h
// Extra monster drop while the killer (or a party member in view) has a required item equipped,
// Data\Items\Drop\Monster_DropCondition.xml (dump loader 1404DE140, 200 conditions; use 1404E1C40 solo / 1404E1FA0 party).
// The extra drop does not replace the regular drop of the monster.
#ifndef MONSTERDROPCONDITION_H
#define MONSTERDROPCONDITION_H

#pragma once

#include <vector>

struct MONSTER_DROP_CONDITION
{
	int iTableIndex;
	int iReqKindA;	// -1 any
	int iReqKindB;
	int iReqItemType;	// ItemList.xml Type
	int iReqItemCode;	// -1 any
	int iReqItemLevel;	// 0 any
	int iMonsterClass;
	int iDropItemCode;
	int iDropItemLevel;
	int iDropRate;	// n/1000000
};

struct OBJECTSTRUCT;

class CMonsterDropCondition
{
public:
	CMonsterDropCondition();
	virtual ~CMonsterDropCondition();

	void Load(LPSTR szFile);
	void MonsterDie(OBJECTSTRUCT * lpMonster);	// dump 1404E1C40

private:
	bool HasRequiredItem(OBJECTSTRUCT * lpUser, MONSTER_DROP_CONDITION & Condition);
	void PartyDrop(OBJECTSTRUCT * lpMonster, OBJECTSTRUCT * lpKiller);	// dump 1404E1FA0
	void CreateDropItem(OBJECTSTRUCT * lpKiller, MONSTER_DROP_CONDITION & Condition);

	bool m_bAllowPartyDrop;
	std::vector<MONSTER_DROP_CONDITION> m_vtCondition;
};

extern CMonsterDropCondition g_MonsterDropCondition;

#endif
