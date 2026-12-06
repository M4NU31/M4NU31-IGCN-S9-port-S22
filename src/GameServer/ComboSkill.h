//////////////////////////////////////////////////////////////////////
// ComboSkill.h
// S22 Plugins\ComboSkill.xml (dump object 1412CFAD0, loader 14032FD70, check 1403301B0): combo skills set per class.
// Enabled, it replaces the built in combo of CComboAttack for every class (no combo quest needed): a combo marks the
// player (PlayerData+73256) and the next hit adds the Lua Combo damage when the player has more AG than StaminaCost
// percent of the maximum, that AG is spent.
#ifndef COMBOSKILL_H
#define COMBOSKILL_H

#pragma once

#define MAX_COMBO_SKILL_CLASS	16

struct COMBO_SKILL_CLASS	// dump 24 bytes
{
	BYTE btStaminaCost;	// percent of the maximum AG
	BYTE btComboTriggerCount;	// 1 or 2: the combo comes with the first or second skill, else with the third
	std::map<WORD, BYTE> mapSkill;	// skill -> position (0 first, 1 second / third)
};

struct OBJECTSTRUCT;

class CComboSkill
{
public:
	CComboSkill();
	virtual ~CComboSkill();

	void Load(LPSTR szFile);	// dump 14032FD70
	bool IsEnable() { return this->m_bEnable; }
	bool CheckCombo(int aIndex, int iSkill);	// dump 1403301B0
	int GetStaminaCost(OBJECTSTRUCT * lpObj);

private:
	int GetSkillPos(int iSkill, int iClass);	// dump 140330150

	COMBO_SKILL_CLASS m_Class[MAX_COMBO_SKILL_CLASS];
	bool m_bEnable;	// +384
};

extern CComboSkill g_ComboSkill;

#endif
