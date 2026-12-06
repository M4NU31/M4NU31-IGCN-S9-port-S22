//////////////////////////////////////////////////////////////////////
// MuunOpt.h
// S22 Muun options (dump CMuunOpt / CMuunAddOpt): MuunOption.xml and MuunAddOption.xml rows apply to a player level
// range, several rows may share the Index and the first matching one is used.
#ifndef MUUNOPT_H
#define MUUNOPT_H

#define MAX_MUUN_OPT_LEVEL_VALUE	6	// Value0 evolved, Value1..5 Muun level 1..5

enum MUUN_OPTIONS
{
	MUUN_INC_ATTACK_POWER = 1,
	MUUN_INC_DEFENSE = 2,
	MUUN_INC_EXCELLENT_DAMAGE = 3,
	MUUN_INC_CRITICAL_DAMAGE = 4,
	MUUN_INC_SKILL_POWER = 5,
	MUUN_DEC_ENEMY_DAMAGE = 6,
	MUUN_INC_MAX_ATTACK_POWER = 7,
	MUUN_INC_ATTACK_POWER_NONPVP = 8,	// 8..14 / 20 / 21: nothing against a player (dump 1405512C0)
	MUUN_INC_DEFENSE_NONPVP = 9,
	MUUN_INC_EXCELLENT_DAMAGE_NONPVP = 10,
	MUUN_INC_CRITICAL_DAMAGE_NONPVP = 11,
	MUUN_INC_SKILL_POWER_NONPVP = 12,
	MUUN_DEC_ENEMY_DAMAGE_NONPVP = 13,
	MUUN_INC_MAX_ATTACK_POWER_NONPVP = 14,
	MUUN_DEC_ITEM_REPAIR_FEE = 15,
	MUUN_INC_EXP = 16,	// exp %, CheckItemOptForGetExpExRenewal (dump 14030B669)
	MUUN_INC_ZEN_FROM_MONSTER = 17,
	MUUN_INC_PENTAGRAM_DAMAGE = 18,
	MUUN_INC_PENTAGRAM_DEFENSE = 19,
	MUUN_INC_PENTAGRAM_DAMAGE_NONPVP = 20,
	MUUN_INC_PENTAGRAM_DEFENSE_NONPVP = 21,
	MUUN_INC_ATTACK_POWER_PVP = 22,	// 40 % of the value against a player only (dump 1405513E1)
	MUUN_ATTACK_SKILL = 50,
	MUUN_DEC_ENEMY_ATTACK_SKILL = 51,	// damage absorption
	MUUN_ATTACK_SKILL_2 = 52,	// stun
	MUUN_ATTACK_SKILL_NONPVP = 53,
	MUUN_DEC_ENEMY_ATTACK_SKILL_NONPVP = 54,	// damage absorption (Non-PvP), as 51 (dump 14054E990 / 140557280 / 1405512C0)
	MUUN_ATTACK_SKILL_2_NONPVP = 55	// stun (Non-PvP), as 52 (dump 14054E990 / 140557280)
};

class CMuunOpt	// MuunOption.xml <Option>
{
public:
	CMuunOpt() { this->Clear(); }

	void Clear()
	{
		this->m_iIndex = -1;
		this->m_iPlayerMinLevel = 1;
		this->m_iPlayerMaxLevel = -1;
		this->m_iOptType = 0;
		memset(this->m_iMuunLvVal, 0, sizeof(this->m_iMuunLvVal));
		this->m_iConditionType = 0;
		this->m_iConditionVal1 = 0;
		this->m_iConditionVal2 = 0;
		this->m_iTempestConditionType = 0;
		this->m_iTempestConditionVal1 = 0;
		this->m_iTempestConditionVal2 = 0;
	}

	bool IsPlayerLevel(int iLevel) { return (this->m_iPlayerMinLevel <= iLevel || this->m_iPlayerMinLevel == -1) && (this->m_iPlayerMaxLevel >= iLevel || this->m_iPlayerMaxLevel == -1); }
	int GetOptType() { return this->m_iOptType; }
	int GetMuunLvVal(int iMuunLv) { return (iMuunLv < 0 || iMuunLv >= MAX_MUUN_OPT_LEVEL_VALUE) ? 0 : this->m_iMuunLvVal[iMuunLv]; }
	int GetConditionType(bool bTempest = false) { return bTempest ? this->m_iTempestConditionType : this->m_iConditionType; }	// bTempest: evolved Tempest Muun (dump 140550B70)
	int GetConditionVal1(bool bTempest = false) { return bTempest ? this->m_iTempestConditionVal1 : this->m_iConditionVal1; }
	int GetConditionVal2(bool bTempest = false) { return bTempest ? this->m_iTempestConditionVal2 : this->m_iConditionVal2; }

	int m_iIndex;
	int m_iPlayerMinLevel;
	int m_iPlayerMaxLevel;
	int m_iOptType;
	int m_iMuunLvVal[MAX_MUUN_OPT_LEVEL_VALUE];
	int m_iConditionType;
	int m_iConditionVal1;
	int m_iConditionVal2;
	int m_iTempestConditionType;	// Tempest grade Muuns
	int m_iTempestConditionVal1;
	int m_iTempestConditionVal2;
};

class CMuunAddOpt	// MuunAddOption.xml <Option>
{
public:
	CMuunAddOpt() { this->Clear(); }

	void Clear()
	{
		this->m_iIndex = -1;
		this->m_iPlayerMinLevel = 1;
		this->m_iPlayerMaxLevel = -1;
		this->m_iAddOptType = 0;
		memset(this->m_iMuunLvVal, 0, sizeof(this->m_iMuunLvVal));
	}

	bool IsPlayerLevel(int iLevel) { return (this->m_iPlayerMinLevel <= iLevel || this->m_iPlayerMinLevel == -1) && (this->m_iPlayerMaxLevel >= iLevel || this->m_iPlayerMaxLevel == -1); }
	int GetAddOptType() { return this->m_iAddOptType; }	// 1 multiply, 2 add, 3 option value only
	int GetMuunLvVal(int iMuunLv) { return (iMuunLv < 0 || iMuunLv >= MAX_MUUN_OPT_LEVEL_VALUE) ? 0 : this->m_iMuunLvVal[iMuunLv]; }

	int m_iIndex;
	int m_iPlayerMinLevel;
	int m_iPlayerMaxLevel;
	int m_iAddOptType;
	int m_iMuunLvVal[MAX_MUUN_OPT_LEVEL_VALUE];
};

#endif
