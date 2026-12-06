//////////////////////////////////////////////////////////////////////
// ComboAttack.cpp
#include "stdafx.h"
#include "ComboAttack.h"
#include "user.h"
#include "MasterLevelSkillTreeSystem.h"
#include "MagicDamage.h"
// GS-N 0.99.60T 0x004A42C0 : Completed
//	GS-N	1.00.18	JPN	0x004C2270	-	Completed

CComboAttack gComboAttack;

CComboAttack::CComboAttack()
{
	return;
}

CComboAttack::~CComboAttack()
{
	return;
}

// S22 IGC.GameServer_R_dump.exe sub_140373100: combo position of a skill, 0 first skill, 1 second/third skill, -1 none. The
// master skills are matched by GetBaseMasterLevelSkill (the skill itself when it is a master skill), the 4th tree skills by
// their skill use type (8 and 14). The dump list has no 332, 333, 340, 342 nor 343 (the S9 table did)
int CComboAttack::GetSkillPos(int skillnum)
{
	int iMasterSkill = g_MasterLevelSkillTreeSystem.GetBaseMasterLevelSkill(skillnum);
	int iUseType8Skill = (MagicDamageC.GetSkillUseType(skillnum) == 8) ? skillnum : -1;
	int iUseType14Skill = (MagicDamageC.GetSkillUseType(skillnum) == 14) ? skillnum : -1;

	if ((iMasterSkill >= 326 && iMasterSkill <= 329) || iMasterSkill == 631 || iMasterSkill == 813)
	{
		return 0;
	}

	if (iMasterSkill == 330 || iMasterSkill == 331 || iMasterSkill == 811 || iMasterSkill == 812 || iUseType8Skill == 1069 ||
		iMasterSkill == 336 || iMasterSkill == 339 || iUseType8Skill == 1071 || iMasterSkill == 337 || iMasterSkill == 807 ||
		iMasterSkill == 809 || iUseType8Skill == 1202 || iUseType14Skill == 2043 || iMasterSkill == 344 || iMasterSkill == 346 ||
		iUseType8Skill == 1072 || iUseType8Skill == 1203 || iUseType14Skill == 2040)
	{
		return 1;
	}

	switch (skillnum)
	{
		case 19:
		case 20:
		case 21:
		case 22:
		case 23:
		{
			return 0;
		}

		case 41:
		case 42:
		case 43:
		case 232:
		case 723:
		case 1501:
		{
			return 1;
		}

		default:
		{
			return -1;
		}
	}
}

BOOL CComboAttack::CheckCombo(int aIndex, int skillnum)
{
	LPOBJ lpObj = &gObj[aIndex];

	if ( lpObj->Type != OBJ_USER )
	{
		return 0;
	}
	
	if ( lpObj->m_PlayerData->ComboSkillquestClear  != false )
	{
		int sp = this->GetSkillPos(skillnum);

		if ( sp == 0 )
		{
			lpObj->m_PlayerData->comboSkill.ProgressIndex  = 0;
			lpObj->m_PlayerData->comboSkill.dwTime = GetTickCount() + 3000;
			lpObj->m_PlayerData->comboSkill.Skill[0]  = skillnum;
		}
		else if ( sp == 1 )
		{
			if ( lpObj->m_PlayerData->comboSkill.Skill[0]  == 0xFFFF )
			{
				lpObj->m_PlayerData->comboSkill.Init();
				return 0;
			}

			int Time =GetTickCount();

			if (lpObj->m_PlayerData->comboSkill.dwTime < GetTickCount() )
			{
				lpObj->m_PlayerData->comboSkill.Init();
				return 0;
			}

			if ( lpObj->m_PlayerData->comboSkill.ProgressIndex == 0 )
			{
				lpObj->m_PlayerData->comboSkill.ProgressIndex = 1;
				lpObj->m_PlayerData->comboSkill.dwTime = GetTickCount() + 3000;
				lpObj->m_PlayerData->comboSkill.Skill[1] = skillnum;
			}
			else if ( lpObj->m_PlayerData->comboSkill.Skill[1] != skillnum )
			{
				lpObj->m_PlayerData->comboSkill.Init();

				if((GetTickCount() - lpObj->m_PlayerData->comboSkill.dwTime) < 1000)
				{
					return 0;
				}

				return 1;
			}
			else
			{
				lpObj->m_PlayerData->comboSkill.Init();
			}
		}
		else
		{
			lpObj->m_PlayerData->comboSkill.ProgressIndex= -1;
			lpObj->m_PlayerData->comboSkill.dwTime = 0;
			lpObj->m_PlayerData->comboSkill.Skill[0] = -1;
		}
	}

	return 0;
}
			



//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

