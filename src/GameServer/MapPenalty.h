//////////////////////////////////////////////////////////////////////
// MapPenalty.h
// Level penalty of hunting maps, Data\Map\MapPenalty.xml (dump CMapPenalty 1400BF030). Under the PenaltyLevel of the
// map the damage dealt to monsters drops, the damage taken from monsters grows (CalcCharacter.lua
// CalcPenaltyDamageFromUser / CalcPenaltyDamageFromMonster, with the DamageCorrection of MonsterList.xml) and the
// experience drops (ExpCalc.lua ExpPenaltyCalc).
#ifndef MAPPENALTY_H
#define MAPPENALTY_H

#pragma once

#include "MuLua.h"
#include "MapClass.h"

struct OBJECTSTRUCT;

class CMapPenalty
{
public:
	CMapPenalty();
	virtual ~CMapPenalty();

	void Load(LPSTR szFile);
	int GetPenaltyLevel(int iMapNumber);	// dump 1400BF200, 0 none
	INT64 CalcDamageFromUser(OBJECTSTRUCT * lpUser, OBJECTSTRUCT * lpMonster, INT64 iDamage);	// dump 14057BF00
	INT64 CalcDamageFromMonster(OBJECTSTRUCT * lpMonster, OBJECTSTRUCT * lpUser, INT64 iDamage);	// dump 14057BFD0
	UINT64 CalcExp(OBJECTSTRUCT * lpUser, OBJECTSTRUCT * lpMonster, UINT64 iExp);	// dump gObjMonsterExpSingle

private:
	bool m_bEnable;
	int m_iPenaltyLevel[MAX_NUMBER_MAP];
	MULua m_CalcLua;	// Scripts\Character\CalcCharacter.lua
	MULua m_ExpLua;	// Scripts\Misc\ExpCalc.lua
};

extern CMapPenalty g_MapPenalty;

#endif
