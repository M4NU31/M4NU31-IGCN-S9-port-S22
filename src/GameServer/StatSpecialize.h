//////////////////////////////////////////////////////////////////////
// StatSpecialize.h
#ifndef STATSPECIALIZE_H
#define STATSPECIALIZE_H

#include "user.h"
#include "classdef.h"
#include "MuLua.h"

// S22 StatSpecialize.xml Index (dump 14049BDB0 cases): the option gives a part of the base value of its CalcCharacter.lua formula,
// computed from the character stats only (without items)
enum STAT_SPECIALIZE_OPTIONS
{
	STAT_OPTION_INC_ATTACK_POWER = 1,
	STAT_OPTION_INC_ATTACK_RATE = 2,
	STAT_OPTION_INC_ATTACK_RATE_PVP = 3,
	STAT_OPTION_INC_DEFENSE = 4,
	STAT_OPTION_INC_ATTACK_SPEED = 5,
	STAT_OPTION_INC_DEFENSE_RATE = 6,
	STAT_OPTION_INC_DEFENSE_RATE_PVP = 7,
	STAT_OPTION_INC_LIFE = 8,
	STAT_OPTION_INC_MAGIC_DAMAGE = 9,
	STAT_OPTION_INC_CURSE_DAMAGE = 10,
	STAT_OPTION_INC_MANA = 11,
	STAT_OPTION_INC_PET_DAMAGE = 12
};

#define MAX_STAT_OPTION_INDEX 21	// Index 1..20 in the file (dump 14049B4C0), 1..19 applied (14049BD6A)
#define MAX_STAT_SPEC_STEPS 5
#define MAX_STAT_SPEC_TYPES 5	// StatType 1..5: Strength, Agility, Vitality, Energy, Command
#define STAT_SPEC_TYPE_NONE 0xFF

// S22 StatSpecialize.xml <Option> of a class (dump 14049B2E0, 44 bytes a record): StatType - 1 (STAT_SPEC_TYPE_NONE = not set) and
// up to 5 steps: StatLimit (-1 = not used, "MAX" = max stat of the type in CalcCharacter.ini) and StatVal / 100
struct STAT_OPTION
{
	BYTE StatType;
	int StatLimit[MAX_STAT_SPEC_STEPS];
	float StatVal[MAX_STAT_SPEC_STEPS];
};

// one option of the 59:00 list (dump 14049D440): the option index and its two values (CStatSpecialize::GetOptionValue)
struct PMSG_STAT_SPEC_OPTION_INFO
{
	WORD StatOptionID;
	WORD StatOptionValue1;
	WORD StatOptionValue2;
};

// GS -> client, the active stat options (dump 14049D440, 34 bytes, the unused entries are 0)
struct PMSG_STAT_SPEC_OPTION
{
	PBMSG_HEAD2 h;	// C1:59:00
	PMSG_STAT_SPEC_OPTION_INFO m_StatOption[MAX_USER_STAT_OPTIONS];
};

#pragma once
class CStatSpecialize
{
public:
	CStatSpecialize(void);
	virtual ~CStatSpecialize(void);

	bool LoadFile(char *szFile);
	void CalcStatOption(OBJECTSTRUCT *lpObj);
	bool GetOptionValue(OBJECTSTRUCT *lpObj, int StatOptionID, int *lpValue1, int *lpValue2);
	void SendOptionList(OBJECTSTRUCT *lpObj);
	void ClearUserOption(OBJECTSTRUCT *lpObj);

private:
	void ResetTable();
	float GetOptionPercent(const STAT_OPTION* lpOption, int iStat);
	int GetStatValue(OBJECTSTRUCT *lpObj, int StatType);
	int GetMaxStatValue(int StatType);

	void CalcAttackPower(OBJECTSTRUCT *lpObj, WORD *lpStat, float fPercent, int *lpValue1, int *lpValue2);
	void CalcSuccessRate(OBJECTSTRUCT *lpObj, WORD *lpStat, float fPercent, int *lpValue1, const char *szFunction, bool bCommand);
	void CalcDefense(OBJECTSTRUCT *lpObj, WORD *lpStat, float fPercent, int *lpValue1);
	void CalcAttackSpeed(OBJECTSTRUCT *lpObj, WORD *lpStat, float fPercent, int *lpValue1, int *lpValue2);
	void CalcLife(OBJECTSTRUCT *lpObj, WORD *lpStat, float fPercent, int *lpValue1);
	void CalcMagicDamage(OBJECTSTRUCT *lpObj, WORD *lpStat, float fPercent, int *lpValue1, int *lpValue2, bool bCurse);
	void CalcMana(OBJECTSTRUCT *lpObj, WORD *lpStat, float fPercent, int *lpValue1);
	void CalcPetDamage(OBJECTSTRUCT *lpObj, WORD *lpStat, float fPercent, int *lpValue1, int *lpValue2);

	float m_fMaxStatValue;
	STAT_OPTION m_StatOptions[MAX_TYPE_PLAYER][MAX_STAT_OPTION_INDEX];
};

extern CStatSpecialize g_StatSpec;

#endif

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG
//////////////////////////////////////////////////////////////////////

