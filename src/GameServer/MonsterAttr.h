//////////////////////////////////////////////////////////////////////
// MonsterAttr.h
#ifndef MONSTERATTR_H
#define MONSTERATTR_H

#include "user.h"

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

// S22 sub_1405441B0: MonsterList row values, not a transmitted structure.
// HP and ScriptHP retain the double result of HPPercent. The four damage
// resistance fields retain int values here; spawning deliberately narrows them
// into the existing OBJECT byte/WORD fields, as sub_140662A70 does.
// RegenTime is seconds; speeds are milliseconds. Index -1 denotes unused rows.
// Storage order is the SDK's; no native E8-byte layout is assumed by consumers.
typedef struct MONSTER_ATTRIBUTE
{
	int m_Index;
	int m_Rate;
	char m_Name[50];
	int m_Level;
	int m_iAINumber;
	double m_iScriptHP;
	double m_Hp;
	int m_Mp;
	int m_DamageMin;
	int m_DamageMax;
	int m_Defense;
	int m_MagicDefense;
	int m_AttackRating;
	int m_Successfulblocking;
	int m_MoveRange;
	int m_AttackRange;
	int m_AttackType;
	int m_ViewRange;
	int m_MoveSpeed;
	int m_AttackSpeed;
	int m_RegenTime;
	int m_Attribute;
	// SDK fields kept for existing consumers; the T4 reader leaves these zero.
	int m_ItemRate;
	int m_MoneyRate;
	int m_MaxItemLevel;
	BYTE m_Resistance[MAX_RESISTENCE_TYPE];
	DWORD m_MonsterSkill; // SDK storage; not read from MonsterList by T4.
	int m_PentagramMainAttribute;
	int m_PentagramAttributePattern;
	int m_PentagramDefense;
	int m_PentagramAttackMin;
	int m_PentagramAttackMax;
	int m_PentagramAttackRating;
	int m_PentagramDefenseRating;
	BYTE m_btExpType; // SDK storage; T4 uses ExpLevel, not this old XML key.
	int m_iExpLevel;
	BYTE m_btIsTrap;
	BYTE m_btIsNpc;
	BYTE m_btNpcType; // Only NPC_WAREHOUSE (2), NPC_CHAOSMIX (3), or zero.
	int m_btCriticalDamageRes;
	int m_btExcellentDamageRes;
	int m_wDebuffApplyRes;
	int m_btDamageAbsorption;
	BYTE m_btEliteMonster;
	BYTE m_btPunishImmune;
	int m_iExtraDefense;
	int m_iExtraDamageMin;
	int m_iExtraDamageMax;
	int m_iDamageCorrection;

} MONSTER_ATTRIBUTE, *LPMONSTER_ATTRIBUTE;

class CMonsterAttr
{

public:

	LPMONSTER_ATTRIBUTE GetAttr(int aClass);
	void LoadAttr(char* filename);

	CMonsterAttr();
	virtual ~CMonsterAttr();

private:

	// Local reset of SDK-owned storage; preserves stable attribute pointers.
	void Init();

	MONSTER_ATTRIBUTE m_MonsterAttr[MAX_MONSTER_TYPE];
};

#endif

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

