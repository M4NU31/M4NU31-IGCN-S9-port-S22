//////////////////////////////////////////////////////////////////////
// ComboSkill.cpp
#include "stdafx.h"
#include "ComboSkill.h"
#include "user.h"
#include "TLog.h"
#include "configread.h"

CComboSkill g_ComboSkill;

CComboSkill::CComboSkill()
{
	this->m_bEnable = false;

	for (int i = 0; i < MAX_COMBO_SKILL_CLASS; i++)
	{
		this->m_Class[i].btStaminaCost = 0;
		this->m_Class[i].btComboTriggerCount = 0;
	}
}

CComboSkill::~CComboSkill()
{
}

void CComboSkill::Load(LPSTR szFile)
{
	this->m_bEnable = false;

	for (int i = 0; i < MAX_COMBO_SKILL_CLASS; i++)
	{
		this->m_Class[i].btStaminaCost = 0;
		this->m_Class[i].btComboTriggerCount = 0;
		this->m_Class[i].mapSkill.clear();
	}

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		return;
	}

	pugi::xml_node main = file.child("ComboSettings");

	this->m_bEnable = main.attribute("Enabled").as_bool(false);

	if (this->m_bEnable == false)
	{
		return;
	}

	for (pugi::xml_node cls = main.child("Class"); cls; cls = cls.next_sibling())
	{
		int iClass = cls.attribute("Id").as_int(0);

		if (iClass < 0 || iClass >= MAX_COMBO_SKILL_CLASS)
		{
			g_Log.MsgBox("ComboSettings : Class > %d. System Disabled", MAX_COMBO_SKILL_CLASS - 1);
			this->m_bEnable = false;
			return;
		}

		COMBO_SKILL_CLASS & Class = this->m_Class[iClass];

		Class.btStaminaCost = cls.attribute("StaminaCost").as_int(0);
		Class.btComboTriggerCount = cls.attribute("ComboTriggerCount").as_int(0);

		for (pugi::xml_node skill = cls.child("Skill"); skill; skill = skill.next_sibling())
		{
			Class.mapSkill.insert(std::pair<WORD, BYTE>(skill.attribute("SkillId").as_int(0), skill.attribute("Pos").as_int(0)));
		}
	}

	g_Log.Add("Combo Defines loaded!");
}

int CComboSkill::GetSkillPos(int iSkill, int iClass)
{
	if (this->m_bEnable == false || iClass < 0 || iClass >= MAX_COMBO_SKILL_CLASS)
	{
		return -1;
	}

	std::map<WORD, BYTE>::iterator It = this->m_Class[iClass].mapSkill.find(iSkill);

	if (It == this->m_Class[iClass].mapSkill.end())
	{
		return -1;
	}

	return It->second;
}

int CComboSkill::GetStaminaCost(OBJECTSTRUCT * lpObj)
{
	if (lpObj->Class >= MAX_COMBO_SKILL_CLASS)
	{
		return 0;
	}

	return lpObj->MaxBP / 100 * this->m_Class[lpObj->Class].btStaminaCost;
}

bool CComboSkill::CheckCombo(int aIndex, int iSkill)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER)
	{
		return false;
	}

	if ((lpObj->m_PlayerData->ComboSkillquestClear == false || lpObj->Class == CLASS_GROWLANCER) && this->m_bEnable == false)
	{
		return false;
	}

	ComboSkillData & Combo = lpObj->m_PlayerData->comboSkill;

	// dump 1403732A0 -> 1403734E0: Common.ini [Custom] IsKKSA and KKSAComboMod, the skill 1071 or 1072 three times in a row
	if (g_ConfigRead.data.common.IsKKSA == 1 && g_ConfigRead.data.common.KKSAComboMod == 1 && (iSkill == 1071 || iSkill == 1072))
	{
		if (Combo.ProgressIndex <= 0)
		{
			Combo.ProgressIndex = 1;
			Combo.Skill[0] = iSkill;
			return false;
		}

		if (Combo.ProgressIndex == 1)
		{
			if (Combo.Skill[0] != iSkill)
			{
				Combo.Init();
			}
			else
			{
				Combo.ProgressIndex = 2;
				Combo.Skill[1] = iSkill;
				return false;
			}
		}
		else if (Combo.ProgressIndex == 2 && Combo.Skill[1] == iSkill)
		{
			Combo.Init();
			return true;
		}
	}

	int iPos = this->GetSkillPos(iSkill, lpObj->Class);

	if (iPos == 0)
	{
		Combo.ProgressIndex = 0;
		Combo.dwTime = GetTickCount() + 3000;
		Combo.Skill[0] = iSkill;

		if (this->m_Class[lpObj->Class].btComboTriggerCount == 1)
		{
			Combo.Init();
			return true;
		}

		return false;
	}

	if (iPos != 1)
	{
		Combo.ProgressIndex = -1;
		Combo.dwTime = 0;
		Combo.Skill[0] = -1;
		return false;
	}

	if (Combo.Skill[0] == 0xFFFF || Combo.dwTime < GetTickCount())
	{
		Combo.Init();
		return false;
	}

	if (Combo.ProgressIndex == 0)
	{
		Combo.ProgressIndex = 1;
		Combo.dwTime = GetTickCount() + 3000;
		Combo.Skill[1] = iSkill;

		if (this->m_Class[lpObj->Class].btComboTriggerCount == 2)
		{
			Combo.Init();
			return true;
		}

		return false;
	}

	WORD wSecond = Combo.Skill[1];
	Combo.Init();

	// the dump compares the elapsed time with the time it has just cleared, a different third skill always combos
	return wSecond != iSkill;
}
