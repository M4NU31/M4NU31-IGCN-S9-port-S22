//////////////////////////////////////////////////////////////////////
// MonsterStatCalc.h
#include "user.h"
#include "MonsterAttr.h"

#pragma once

// ImperialGuardian_Monster_Info.xml (S22): multipliers of the MonsterList values per event level
struct _stMonsterStatRef
{
	int m_nEventLevel;
	int m_nLevel;
	int m_nHp;
	int m_nMp;
	int m_nDamageMin;
	int m_nDamageMax;
	int m_nDefense;
	int m_nMagicDefense;
	int m_nAttackRating;
	int m_nSuccessfulblocking;
	int m_nPentagramDamageMin;
	int m_nPentagramDamageMax;
	int m_nPentagramAttackRate;
	int m_nPentagramDefense;
	int m_nPentagramDefenseRate;
};

// Monsters\MonsterStatCalcCustom.xml (S22, only with Common.ini [Custom] IsGlory): float multipliers per monster class
struct _stMonsterStatCustom
{
	int m_nClass;
	float m_fHp;
	float m_fMp;
	float m_fDamageMin;
	float m_fDamageMax;
	float m_fDefense;
	float m_fMagicDefense;
	float m_fAttackRating;
	float m_fSuccessfulblocking;
	float m_fPentagramDamageMin;
	float m_fPentagramDamageMax;
	float m_fPentagramAttackRate;
	float m_fPentagramDefense;
	float m_fPentagramDefenseRate;
};

class CMonsterStatCalc
{
public:
	CMonsterStatCalc(void);
	virtual ~CMonsterStatCalc(void);
	
	void LoadScript(LPSTR Filename);
	// iElement 1..5 replaces the pentagram main attribute (ImperialGuardian.xml ElementInfo of the week), 0 keeps MonsterList's
	BOOL ConvertMonsterStat(LPOBJ lpObj, int iEventLevel, int iElement);
	bool IsEventLevel(int iEventLevel) { return this->m_mapMonsterStatRef.find(iEventLevel) != this->m_mapMonsterStatRef.end(); }
	int GetEventLevelCount() { return this->m_mapMonsterStatRef.size(); }

	void LoadCustomScript(LPSTR Filename);	// dump 14054ADF0
	BOOL ConvertMonsterStatCustom(LPOBJ lpObj);	// dump 14054B740

private:
	void SetMonsterAttr(LPOBJ lpObj, LPMONSTER_ATTRIBUTE lpAttr);

	bool m_bLoad;	// +8
	bool m_bCustomLoad;	// +9
	std::map<int, _stMonsterStatRef> m_mapMonsterStatRef;	// +0x10
	std::map<int, _stMonsterStatCustom> m_mapMonsterStatCustom;	// +0x20
};

extern CMonsterStatCalc g_MonsterStatCalc;


//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

