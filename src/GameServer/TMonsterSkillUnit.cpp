// TMonsterSkillUnit.cpp: implementation of the TMonsterSkillUnit class.
//	GS-N	1.00.18	JPN	0x00559910	-	Completed
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "TMonsterSkillUnit.h"
#include "TLog.h"

TMonsterSkillUnit TMonsterSkillUnit::s_MonsterSkillUnitArray[MAX_MONSTER_SKILL_UNIT_ARRAY];
BOOL TMonsterSkillUnit::s_bDataLoad = FALSE;

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

// S22 IGC.GameServer_R_dump.exe sub_14064C750.
TMonsterSkillUnit::TMonsterSkillUnit()
{
	this->Reset();
}


// S22 IGC.GameServer_R_dump.exe sub_14064C7B0.
TMonsterSkillUnit::~TMonsterSkillUnit()
{
	return;
}


// S22 IGC.GameServer_R_dump.exe sub_14064C7C0.
void TMonsterSkillUnit::Reset()
{
	this->m_iUnitTargetType = -1;
	this->m_iUnitScopeType = -1;
	this->m_iUnitScopeValue = -1;
	this->m_iUnitScopeAngle = -1; // dump 14064C7CA (+0x48 / +0x4C = -1)
	this->m_iDelay = -1;
	this->m_iUnitNumber = -1;
	memset(this->m_szUnitName, 0, sizeof(this->m_szUnitName));
	this->m_iElementsCount = -1;

	for (int i = 0; i < MAX_MONSTER_SKILL_ELEMENT_INFO; i++)
	{
		this->m_lpElementsSlot[i] = NULL;
	}
}




// S22 IGC.GameServer_R_dump.exe sub_14064C810; local corrections: bounded 50-byte name, dense ordered elements and duplicate-row reset.
BOOL TMonsterSkillUnit::LoadData(LPSTR lpszFileName)
{
	TMonsterSkillUnit::s_bDataLoad = FALSE;

	if (lpszFileName == NULL || lpszFileName[0] == 0)
	{
		g_Log.MsgBox("[Monster Skill Unit] - File load error : File Name Error");
		return FALSE;
	}

	try
	{
		pugi::xml_document file;
		pugi::xml_parse_result res = file.load_file(lpszFileName);

		if (res.status != pugi::status_ok)
		{
			g_Log.MsgBox("[Monster Skill Unit] - Can't Load %s (%s)", lpszFileName, res.description());
			return FALSE;
		}

		TMonsterSkillUnit::DelAllSkillUnit();
		pugi::xml_node main = file.child("MonsterSkill");

		for (pugi::xml_node unit = main.child("Unit"); unit; unit = unit.next_sibling())
		{
			int iUnitNumber = unit.attribute("Number").as_int();

			if (iUnitNumber < 0 || iUnitNumber >= MAX_MONSTER_SKILL_UNIT_ARRAY)
			{
				g_Log.MsgBox("[Monster Skill Unit] - UnitNumber(%d) Error (%s) File. ", iUnitNumber, lpszFileName);
				continue;
			}

			TMonsterSkillUnit* lpUnit = &TMonsterSkillUnit::s_MonsterSkillUnitArray[iUnitNumber];
			lpUnit->Reset();
			lpUnit->m_iUnitNumber = iUnitNumber;
			lpUnit->m_iUnitTargetType = unit.attribute("TargetType").as_int();
			lpUnit->m_iUnitScopeType = unit.attribute("ScopeType").as_int();
			lpUnit->m_iUnitScopeAngle = unit.attribute("ScopeAngle").as_int();
			lpUnit->m_iUnitScopeValue = unit.attribute("ScopeValue").as_int();
			lpUnit->m_iDelay = unit.attribute("Delay").as_int();
			lpUnit->m_iElementsCount = 0;
			strncpy_s(lpUnit->m_szUnitName, sizeof(lpUnit->m_szUnitName), unit.attribute("Name").as_string(), _TRUNCATE);

			for (int i = 0; i < MAX_MONSTER_SKILL_ELEMENT_INFO; i++)
			{
				char szTemp[50] = {0};
				sprintf_s(szTemp, "ElementSlot%d", i);
				int iElementNumber = unit.attribute(szTemp).as_int();

				if (iElementNumber == -1)
				{
					continue;
				}

				TMonsterSkillElement* lpElement = TMonsterSkillElement::FindSkillElement(iElementNumber);

				if (lpElement == NULL)
				{
					g_Log.AddC(TColor::Red, "[Monster Skill Unit] - Not Found SkillElement (%d)", iElementNumber);
					continue;
				}

				// Local correction: retain XML order in a dense prefix, which RunSkill counts.
				lpUnit->m_lpElementsSlot[lpUnit->m_iElementsCount] = lpElement;
				lpUnit->m_iElementsCount++;
			}
		}

		g_Log.AddC(TColor::Red, "[Monster Skill Unit] - %s file is Loaded", lpszFileName);
		TMonsterSkillUnit::s_bDataLoad = TRUE;
	}
	catch (DWORD)
	{
		g_Log.MsgBox("[Monster Skill Unit] - Loading Exception Error (%s) File. ", lpszFileName);
	}

	return FALSE;
}



// S22 IGC.GameServer_R_dump.exe sub_14064CC50.
BOOL TMonsterSkillUnit::DelAllSkillUnit()
{
	for (int i = 0; i < MAX_MONSTER_SKILL_UNIT_ARRAY; i++)
	{
		TMonsterSkillUnit::s_MonsterSkillUnitArray[i].Reset();
	}

	return FALSE;
}



// S22 IGC.GameServer_R_dump.exe sub_14064CC80.
TMonsterSkillUnit* TMonsterSkillUnit::FindSkillUnit(int iUnitNumber)
{
	if (iUnitNumber < 0 || iUnitNumber >= MAX_MONSTER_SKILL_UNIT_ARRAY)
	{
		g_Log.Add("[Monster SkillUnit] FindSkillUnit() Error - (UnitNumber=%d) ",
				  iUnitNumber);

		return NULL;
	}

	if (TMonsterSkillUnit::s_MonsterSkillUnitArray[iUnitNumber].m_iUnitNumber == iUnitNumber)
	{
		return &TMonsterSkillUnit::s_MonsterSkillUnitArray[iUnitNumber];
	}

	g_Log.Add("[Monster SkillUnit] FindSkillUnit() Error - (UnitNumber=%d) ",
			  iUnitNumber);

	return NULL;
}


// S22 IGC.GameServer_R_dump.exe sub_14064CCD0; local bound prevents an invalid count from reading beyond the five owned pointers.
void TMonsterSkillUnit::RunSkill(int iIndex, int iTargetIndex)
{
	for (int i = 0; i < this->m_iElementsCount && i < MAX_MONSTER_SKILL_ELEMENT_INFO; i++)
	{
		if (this->m_lpElementsSlot[i] == NULL)
		{
			g_Log.AddC(TColor::Red, "[Monster SkillUnit] SkillElement is NULL");
			continue;
		}

		this->m_lpElementsSlot[i]->ForceSkillElement(iIndex, iTargetIndex);
	}
}



//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

