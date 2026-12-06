//////////////////////////////////////////////////////////////////////
// EGSetBonus.h
// S22 Plugins\EGSetBonus.ini (dump loader 1402DA150, object 141296280, instance 1402DA140): two CalcCharacter bonuses of the non bot
// players. [SetBonus] (1402DAA50): a score of the equipped items 0..6 (drop levels, item levels, luck, excellent options) with a class
// percent gives a percent of the attack / magic damage / defense, critical damage and life, buff 97 as its mark and C1 FA:B3.
// [LvlBonus] (1402DA760): the Character.LVLB value of the DataServer gives life, excellent damage and percents of the attack / magic
// damage / defense, buff 93 as its mark and C1 FA:B5
#ifndef EGSETBONUS_H
#define EGSETBONUS_H

#pragma once

#include "prodef.h"

struct OBJECTSTRUCT;

#define MAX_EGSETBONUS_CLASS	16	// "%sPercent" keys of the short class names (dump 1406A2E50: DW .. CR)
#define MAX_EGSETBONUS_STEP		9	// SetIndex1..9 / MaxRate1..9

#pragma pack (1)
struct PMSG_EG_SETBONUS_INFO	// C1:FA:B3, GS -> client, 28 bytes (dump 1402DAF50)
{
	PBMSG_HEAD2 h;	// C1:FA:B3
	int iScore;	// 4: the score of the equipped items
	int iAttackRate;	// 8: the three are the same DmgDefPercent of the score (attack / magic damage / defense percent)
	int iMagicRate;	// C
	int iDefenseRate;	// 10
	int iCriticalDamage;	// 14
	int iLife;	// 18
};

struct PMSG_EG_LVLBONUS_INFO	// C1:FA:B5, GS -> client, 36 bytes (dump 1402DA97A)
{
	PBMSG_HEAD2 h;	// C1:FA:B5
	int iLvlBonus;	// 4: Character.LVLB
	int iDefenseRate;	// 8
	int iAttackRate;	// C
	int iMagicRate;	// 10: the attack rate again
	int iExcellentDamage;	// 14
	int iUnk18[2];	// 18: 0
	int iLife;	// 20
};
#pragma pack ()

class CEGSetBonus
{
public:

	CEGSetBonus();
	virtual ~CEGSetBonus();

	void Load(LPSTR szFile);	// dump 1402DA150
	void CalcSetBonus(OBJECTSTRUCT * lpObj);	// dump 1402DAA50
	void CalcLvlBonus(OBJECTSTRUCT * lpObj);	// dump 1402DA760

	bool IsSetBonusEnabled() { return this->m_bSetBonusEnabled; }
	bool IsLvlBonusEnabled() { return this->m_iLvlBonusEnabled != 0; }

private:

	// [SetBonus]
	bool m_bSetBonusEnabled;	// dump +0
	int m_iAllExcellentMultplr;	// dump +4
	int m_iAllLuckMultplr;	// dump +8
	int m_iAllLevelDivider;	// dump +12: divides the drop levels (ItemList Level) of the items
	int m_iAllZatockaDivider;	// dump +16: divides the item levels (+0..+15)
	int m_iDmgDefPercent;	// dump +20
	int m_iCritDmgPercent;	// dump +24
	int m_iSetIndex[MAX_EGSETBONUS_STEP];	// dump +92 (SetIndex1) .. +28 (SetIndex9)
	int m_iMaxRate[MAX_EGSETBONUS_STEP];	// dump +96 (MaxRate1) .. +32 (MaxRate9)
	double m_dClassPercent[MAX_EGSETBONUS_CLASS];	// dump +104
	// [LvlBonus]
	int m_iLvlBonusEnabled;	// dump +232 (141296368)
	int m_iLifeMultpr;	// dump +236
	int m_iLifeDivider;	// dump +240
	int m_iExDmgMultpr;	// dump +244
	int m_iExDmgDivider;	// dump +248
	int m_iDmgMultpr;	// dump +252
	int m_iDmgDivider;	// dump +256
	int m_iDefMultpr;	// dump +260
	int m_iDefDivider;	// dump +264
};

extern CEGSetBonus g_EGSetBonus;

#endif
