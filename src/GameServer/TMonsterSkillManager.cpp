// TMonsterSkillManager.cpp: implementation of the TMonsterSkillManager class.
//	GS-N	1.00.18	JPN	0x00558440	-	Completed
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "ClassQuestZone.h"
#include "CoreMagriffi.h"
#include "Ferea.h"
#include "NixiesLake.h"
#include "EvoMon.h"
#include "GodOfDarkness.h"
#include "TMonsterSkillManager.h"
#include "BuffEffectSlot.h"
#include "ObjUseSkill.h"
#include "SkillHitBox.h"
#include "TLog.h"
#include "configread.h"

// S22 IGC.GameServer_R_dump.exe sub_14007DB10 / sub_14064B9A0: reset one internal delay row.
void _ST_MONSTER_SKILL_DELAYTIME_INFO::RESET()
{
	this->iIndex = -1;
	this->iTargetIndex = -1;
	this->qwDelayTime = 0;
	this->bIsUsed = FALSE;
	this->lpMonsterSkillUnit = NULL;
}

// S22 IGC.GameServer_R_dump.exe sub_14064BA90, 14064BAD5..14064BAFF: row validation before object access.
BOOL _ST_MONSTER_SKILL_DELAYTIME_INFO::IsValid()
{
	if (!ObjectMaxRange(this->iIndex) || !ObjectMaxRange(this->iTargetIndex))
	{
		return FALSE;
	}

	if (this->lpMonsterSkillUnit == NULL)
	{
		return FALSE;
	}

	return TRUE;
}

// S22 IGC.GameServer_R_dump.exe sub_14007DB10: static delay-array initialization, one row per iteration.
_ST_MONSTER_SKILL_DELAYTIME_INFO::_ST_MONSTER_SKILL_DELAYTIME_INFO()
{
	this->RESET();
}

TMonsterSkillInfo TMonsterSkillManager::s_MonsterSkillInfoArray[MAX_MONSTER_SKILL_INFO_ARRAY];
_ST_MONSTER_SKILL_DELAYTIME_INFO TMonsterSkillManager::s_MonsterSkillDelayInfoArray[MAX_MONSTER_SKILL_DELAY_INFO_ARRAY];
TSync TMonsterSkillManager::s_Sync;
BOOL TMonsterSkillManager::s_bDataLoad;

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

TMonsterSkillManager::TMonsterSkillManager()
{
	return;
}

TMonsterSkillManager::~TMonsterSkillManager()
{
	return;
}

// S22 IGC.GameServer_R_dump.exe sub_14064B5C0: XML type/unit slots; missing units remain NULL.
BOOL TMonsterSkillManager::LoadData(LPSTR lpszFileName)
{
	TMonsterSkillManager::s_bDataLoad = FALSE;

	if (!lpszFileName || !strcmp(lpszFileName, ""))
	{
		g_Log.MsgBox("[Monster Skill Manager] - File load error : File Name Error");
		return FALSE;
	}

	try
	{
		pugi::xml_document file;
		pugi::xml_parse_result res = file.load_file(lpszFileName);

		if (res.status != pugi::status_ok)
		{
			g_Log.MsgBox("[Monster Skill Manager] - Can't Load %s (%s)", lpszFileName, res.description());
			return FALSE;
		}

		TMonsterSkillManager::DelAllSkillManagerInfo();

		pugi::xml_node main = file.child("MonsterSkill");

		for (pugi::xml_node skill = main.child("Skill"); skill; skill = skill.next_sibling())
		{
			BOOL bVerified = TRUE;
			int iMonsterIndex = skill.attribute("MonsterIndex").as_int();

			int iSkillUnitTypeArray[MAX_MONSTER_SKILL_UNIT_INFO];
			TMonsterSkillUnit *lpSkillUnitArray[MAX_MONSTER_SKILL_UNIT_INFO] = {NULL}; // slots with Unit = -1 stay NULL (was stack garbage)
			int iSkillUnitCount = 0;

			char szTemp[255];
			memset(szTemp, 0x00, sizeof(szTemp));

			for (int i = 0; i < MAX_MONSTER_SKILL_UNIT_INFO; i++)
			{
				sprintf(szTemp, "Type%d", i);
				iSkillUnitTypeArray[i] = skill.attribute(szTemp).as_int();

				sprintf(szTemp, "Unit%d", i);
				int iSkillUnitNumber = skill.attribute(szTemp).as_int();

				if (iSkillUnitNumber == -1)
				{
					continue;
				}

				TMonsterSkillUnit *lpSkillUnit = TMonsterSkillUnit::FindSkillUnit(iSkillUnitNumber);

				if (lpSkillUnit == NULL)
				{
					bVerified = FALSE;
					continue;
				}

				lpSkillUnitArray[i] = lpSkillUnit;
				iSkillUnitCount++;
			}

			if (iMonsterIndex < 0 || iMonsterIndex >= MAX_MONSTER_SKILL_INFO_ARRAY)
			{
				g_Log.MsgBox("[Monster Manager] - MonsterIndex(%d) Error (%s) File. ", iMonsterIndex, lpszFileName);
				continue;
			}

			if (bVerified == FALSE)
			{
				g_Log.AddC(TColor::Red, "[Monster Manager] - Invalid SkillInfo : MIndex(%d)", iMonsterIndex);
			}

			TMonsterSkillInfo *lpInfo = &TMonsterSkillManager::s_MonsterSkillInfoArray[iMonsterIndex];
			lpInfo->m_iMonsterIndex = iMonsterIndex;

			for (int i = 0; i < MAX_MONSTER_SKILL_UNIT_INFO; i++)
			{
				lpInfo->m_iSkillUnitTypeArray[i] = iSkillUnitTypeArray[i];
				lpInfo->m_lpSkillUnitArray[i] = lpSkillUnitArray[i];
			}

			lpInfo->m_iSkillUnitCount = iSkillUnitCount;
		}

		g_Log.AddC(TColor::Red, "[Monster Skill Manager] - %s file is Loaded", lpszFileName);
		TMonsterSkillManager::s_bDataLoad = TRUE;
	}

	catch (DWORD)
	{
		g_Log.MsgBox("[Monster Skill Manager] - Loading Exception Error (%s) File. ", lpszFileName);
	}

	return FALSE;
}


// S22 IGC.GameServer_R_dump.exe sub_14064B9A0: reset 1000 skill records and 3000 delay slots.
void TMonsterSkillManager::DelAllSkillManagerInfo()
{
	for (int i = 0; i < MAX_MONSTER_SKILL_INFO_ARRAY; i++)
	{
		TMonsterSkillManager::s_MonsterSkillInfoArray[i].Reset();
	}

	for (int j = 0; j < MAX_MONSTER_SKILL_DELAY_INFO_ARRAY; j++)
	{
		TMonsterSkillManager::s_MonsterSkillDelayInfoArray[j].RESET();
	}
}

// S22 IGC.GameServer_R_dump.exe sub_14064BA60: class-table bounds and loaded record validity.
BOOL TMonsterSkillManager::CheckMonsterSkill(int iMonsterClass)
{
	if (iMonsterClass < 0 || iMonsterClass >= MAX_MONSTER_SKILL_INFO_ARRAY)
	{
		return FALSE;
	}

	TMonsterSkillInfo *lpMonsterSkillInfo = &TMonsterSkillManager::s_MonsterSkillInfoArray[iMonsterClass];

	if (lpMonsterSkillInfo->IsValid() == FALSE)
	{
		return FALSE;
	}

	return TRUE;
}


// S22 IGC.GameServer_R_dump.exe sub_14064BA90: original now < deadline condition is preserved.
// No enqueue producer is recovered in the original or SDK; this only consumes existing internal rows.
void TMonsterSkillManager::MonsterSkillProc()
{
	ULONGLONG qwCurrentTick = GetTickCount64();

	for (int i = 0; i < MAX_MONSTER_SKILL_DELAY_INFO_ARRAY; i++)
	{
		_ST_MONSTER_SKILL_DELAYTIME_INFO *lpInfo = &TMonsterSkillManager::s_MonsterSkillDelayInfoArray[i];

		if (lpInfo->bIsUsed != TRUE || qwCurrentTick >= lpInfo->qwDelayTime)
		{
			continue;
		}

		if (lpInfo->IsValid() == FALSE)
		{
			lpInfo->RESET();
			continue;
		}

		LPOBJ lpMonster = &gObj[lpInfo->iIndex];
		LPOBJ lpTarget = &gObj[lpInfo->iTargetIndex];

		if (!lpMonster->Live || !lpTarget->Live || !gObjIsConnected(lpTarget))
		{
			lpInfo->RESET();
			continue;
		}

		gObjAttack(lpMonster, lpTarget, NULL, 0, 0, 0, 0, 0, 0);
		lpInfo->lpMonsterSkillUnit->RunSkill(lpInfo->iIndex, lpInfo->iTargetIndex);
		lpInfo->RESET();
	}
}

// S22 IGC.GameServer_R_dump.exe sub_14064BBC0: random skill unit of the type, limited by EvoMon / 716 / 734 / 746 / 763
TMonsterSkillUnit *TMonsterSkillManager::FindMonsterSkillUnit(int iIndex, int iMonsterSkillUnitType)
{
	if (!ObjectMaxRange(iIndex))
	{
		return NULL;
	}

	LPOBJ lpMonster = &gObj[iIndex];

	if (lpMonster->Class < 0 || lpMonster->Class >= MAX_MONSTER_SKILL_INFO_ARRAY)
	{
		return NULL;
	}

	TMonsterSkillInfo *lpMonsterSkillInfo = &TMonsterSkillManager::s_MonsterSkillInfoArray[lpMonster->Class];

	if (lpMonsterSkillInfo->IsValid() == FALSE)
	{
		return NULL;
	}

	int iFoundSkillArray[MAX_MONSTER_SKILL_UNIT_INFO] = {-1};
	int iFoundSkillCount = 0;

	for (int i = 0; i < MAX_MONSTER_SKILL_UNIT_INFO; i++)
	{
		if (lpMonsterSkillInfo->m_lpSkillUnitArray[i] == NULL)
		{
			continue;
		}

		if (iMonsterSkillUnitType == lpMonsterSkillInfo->m_iSkillUnitTypeArray[i])
		{
			iFoundSkillArray[iFoundSkillCount] = i;
			iFoundSkillCount++;
		}
	}

	if (iFoundSkillCount > 0 && g_EvoMonRenewal.IsEvolutionMonster(lpMonster->Class) == true) // EvoMon: 1..4 skills by the appear mode
	{
		int iSkillCount = g_EvoMonRenewal.GetEvolutionMonsterAppearMode(lpMonster, lpMonster->m_wEvoMonLevel);

		if (iSkillCount < iFoundSkillCount)
		{
			iFoundSkillCount = iSkillCount;
		}
	}

	if (iFoundSkillCount > 0 && lpMonster->Class == 734) // Lord of Ferea: 2..3 skills by the life phase (also sets the mine count)
	{
		int iSkillCount = g_FereaBoss.GetAttackSkillCount(lpMonster);

		if (iSkillCount < iFoundSkillCount)
		{
			iFoundSkillCount = iSkillCount;
		}
	}

	if (iFoundSkillCount > 0 && lpMonster->Class == 763) // Cent: 3 or 6 skills by the quest (dump 140084980)
	{
		int iSkillCount = g_4thClassQuest.GetCentSkillCount(lpMonster);

		if (iSkillCount < iFoundSkillCount)
		{
			iFoundSkillCount = iSkillCount;
		}
	}

	// S22 IGC.GameServer_R_dump.exe sub_14064BBC0: Nix (746) limits every skill unit type (only Core Magriffi 716 checks type 0).
	// The dump replaces the found count with these limits; we keep the minimum so rand() never picks an empty slot
	if (iFoundSkillCount > 0 && lpMonster->Class == NIXIES_BOSS_CLASS) // Nix: 3 skills, 4 below 90 % without Devil Ice
	{
		int iSkillCount = g_NixiesLakeBoss.GetAvailableAttackSkillCount(lpMonster);

		if (iSkillCount < iFoundSkillCount)
		{
			iFoundSkillCount = iSkillCount;
		}
	}

	if (iFoundSkillCount > 0 && lpMonster->Class == CORE_MAGRIFFI_CLASS && iMonsterSkillUnitType == 0)
	{
		int iSkillCount = g_CoreMagriffi.GetAvailableAttackSkillCount(lpMonster);

		if (iSkillCount < iFoundSkillCount)
		{
			iFoundSkillCount = iSkillCount;
		}
	}

	if (iFoundSkillCount > 0)
	{
		int iSlot = iFoundSkillArray[rand() % iFoundSkillCount];

		if (iSlot == -1)
		{
			return NULL;
		}

		TMonsterSkillUnit *lpMonsterSkillUnit = lpMonsterSkillInfo->m_lpSkillUnitArray[iSlot];

		return lpMonsterSkillUnit;
	}

	return NULL;
}


// S22 IGC.GameServer_R_dump.exe sub_14064C460: monsters 963..980 check only the first 2..5 viewport slots in the scope loop of
// UseMonsterSkill (the dump counts slots, not hit targets; reproduced as is), -1 = the whole viewport
int TMonsterSkillManager::GetMonsterSkillScopeSlotLimit(int iClass)
{
	switch (iClass)
	{
	case 963:
	case 975:
	case 978:
		return 2;
	case 970:
	case 973:
		return 3;
	case 964:
		return 4;
	case 965:
	case 971:
	case 974:
	case 976:
	case 977:
	case 979:
	case 980:
		return 5;
	}

	return -1;
}

// S22 IGC.GameServer_R_dump.exe sub_14064BDC0: select, retarget, notify and execute scoped units.
// Local corrections: bounds before object access and keep the Imperial temporary magic alive until execution ends.
void TMonsterSkillManager::UseMonsterSkill(int iIndex, int iTargetIndex, int iMonsterSkillUnitType, int iMonsterSkillUnit, CMagicInf *lpMagic)
{
	if (!OBJMON_RANGE(iIndex))
	{
		g_Log.AddC(TColor::Red, "[TMonsterSkillManager][UserMonsterSkill] error: iIndex(%d)", iIndex);
		return;
	}

	if (!ObjectMaxRange(iTargetIndex))
	{
		g_Log.AddC(TColor::Red, "[TMonsterSkillManager][UserMonsterSkill] error: iTargetIndex(%d)", iTargetIndex);
		return;
	}

	LPOBJ lpMonster = &gObj[iIndex];
	LPOBJ lpTarget = &gObj[iTargetIndex];

	if (lpMonster->Class < 0 || lpMonster->Class >= MAX_MONSTER_SKILL_INFO_ARRAY)
	{
		return;
	}

	TMonsterSkillInfo *lpMonsterSkillInfo = &TMonsterSkillManager::s_MonsterSkillInfoArray[lpMonster->Class];

	if (lpMonsterSkillInfo->IsValid() == FALSE)
	{
		return;
	}

	TMonsterSkillUnit *lpMonsterSkillUnit;

	if (iMonsterSkillUnit <= -1)
	{
		lpMonsterSkillUnit = TMonsterSkillManager::FindMonsterSkillUnit(iIndex, iMonsterSkillUnitType);
	}
	else if (iMonsterSkillUnit >= MAX_MONSTER_SKILL_UNIT_INFO)
	{
		lpMonsterSkillUnit = NULL;
	}
	else
	{
		lpMonsterSkillUnit = lpMonsterSkillInfo->m_lpSkillUnitArray[iMonsterSkillUnit];
	}

	if (lpMonsterSkillUnit == NULL)
	{
		g_Log.AddC(TColor::Red, "[Monster Skill Manager] SkillUnit is NULL ");
		return;
	}

	CMagicInf cMagicInf;

	if (IMPERIAL_MAP_RANGE(lpMonster->MapNumber) == TRUE)
	{
		memset(&cMagicInf, 0x00, sizeof(cMagicInf));

		if (lpMonster->Class == 519 && lpMonsterSkillUnit->m_iUnitNumber == 46)
		{
			int nTargetIndex = gGetLowHPMonster(lpMonster->m_nZoneIndex, lpMonster->m_Index, 6);

			if (!ObjectMaxRange(nTargetIndex))
			{
				GSProtocol.GCActionSend(lpMonster, 120, lpMonster->m_Index, lpMonster->TargetNumber);
				gObjAttack(lpMonster, lpTarget, 0, 0, 0, 0, 0, 0, 0);
				return;
			}

			LPOBJ lpHealTarget = &gObj[nTargetIndex];
			lpTarget = lpHealTarget;
			iTargetIndex = nTargetIndex;
		}

		if (lpMonsterSkillUnit->m_iUnitTargetType == 5)
		{
			lpTarget = lpMonster;
			iTargetIndex = iIndex;
		}

		if (!lpMagic)
		{
			TMonsterSkillManager::FindMagicInf(lpMonsterSkillUnit, &cMagicInf);
			lpMagic = &cMagicInf;
		}
	}

	if (lpMonsterSkillUnit->m_iUnitNumber == MONSTER_SKILL_UNIT_EVOMON_LIGHTNING)
	{
		gObjAddBuffEffect(lpTarget, BUFFTYPE_GIGANTICSTORM, 0, 0, 0, 0, 1);
	}

	GSProtocol.GCUseMonsterSkillSend(lpMonster, lpTarget, lpMonsterSkillUnit->m_iUnitNumber);

	if (lpMonsterSkillUnit->m_iUnitScopeType == -1)
	{
		if (lpMonster->MapNumber == MAP_INDEX_RAKLION)
		{
			gObjAttack(lpMonster, lpTarget, NULL, NULL, NULL, NULL, NULL, 0, 0);
		}
		else if (lpMonster->MapNumber == MAP_INDEX_HATCHERY)
		{
			if (lpMonster->Class == 459)
			{
				if (lpMonsterSkillUnit->m_iUnitNumber == 40)
				{
					gObjAttack(lpMonster, lpTarget, 0, 0, 0, 0, 0, 0, 0);
				}
				else if (lpMagic)
				{
					gObjAttack(lpMonster, lpTarget, lpMagic, 0, 0, 0, 0, 0, 0);
				}
			}
			else
			{
				gObjAttack(lpMonster, lpTarget, 0, 0, 0, 0, 0, 0, 0);
			}
		}
		lpMonsterSkillUnit->RunSkill(iIndex, iTargetIndex);
	}
	else
	{
		int iCount = 0;
		int iRangeTargetIndex = -1;
		int iAngle = gObjUseSkill.GetAngle(lpMonster->X, lpMonster->Y, lpTarget->X, lpTarget->Y);
		int iSlotLimit = TMonsterSkillManager::GetMonsterSkillScopeSlotLimit(lpMonster->Class); // dump 14064C0E9

		while (true)
		{
			if (lpMonster->VpPlayer2[iCount].state)
			{
				iRangeTargetIndex = lpMonster->VpPlayer2[iCount].number;

				if (ObjectMaxRange(iRangeTargetIndex))
				{
					LPOBJ lpRangeTarget = &gObj[iRangeTargetIndex];

					if (lpRangeTarget->Type == OBJ_USER)
					{
						BOOL bTargetOK = FALSE;

						if (lpMonsterSkillUnit->m_iUnitScopeType == 0)
						{
							if (gObjCalDistance(lpMonster, lpRangeTarget) < lpMonsterSkillUnit->m_iUnitScopeValue)
							{
								bTargetOK = TRUE;
							}
						}
						else if (lpMonsterSkillUnit->m_iUnitScopeType == 1)
						{
							if (SkillElectricSparkHitBox.HitCheck(iAngle, lpMonster->X, lpMonster->Y,
																  lpRangeTarget->X, lpRangeTarget->Y))
							{
								bTargetOK = TRUE;
							}
						}
						else if (lpMonsterSkillUnit->m_iUnitScopeType == 2)
						{
							bTargetOK = TRUE;
						}
						else if (lpMonsterSkillUnit->m_iUnitScopeType == 3)
						{
							bTargetOK = TRUE;
						}
						else if (lpMonsterSkillUnit->m_iUnitScopeType == 4)
						{
							// S22 dump 14064C1F0: sector towards the target, ScopeValue long and tan(ScopeAngle / 2) * ScopeValue wide at its end
							// (frustum 14064C4F0 = SkillFrustrum3 with the far side at the monster, test 14064C6A0 = SkillTestFrustrum).
							// The dump passes the angle as a byte (iAngle * 255 / 360) and rotates by (byte * 360 / 255) whole degrees.
							int iByteAngle = (BYTE)(iAngle * 255 / 360);
							float fWidth = (float)(BYTE)(int)(tan((double)(float)(lpMonsterSkillUnit->m_iUnitScopeAngle * 0.5) * 3.1415927410125732 / 180.0) * (double)lpMonsterSkillUnit->m_iUnitScopeValue);

							gObjUseSkill.SkillFrustrum3(lpMonster->m_Index, (float)(iByteAngle * 360 / 255) * 255.0f / 360.0f, fWidth, (float)(BYTE)lpMonsterSkillUnit->m_iUnitScopeValue, 0.0f, 0.0f);

							if (SkillTestFrustrum(lpRangeTarget->X, lpRangeTarget->Y, lpMonster->m_Index) == TRUE)
							{
								bTargetOK = TRUE;
							}
						}

						if (bTargetOK)
						{
							if (lpMonster->MapNumber == MAP_INDEX_RAKLION)
							{
								gObjAttack(lpMonster, lpTarget, NULL, NULL, NULL, NULL, NULL, 0, 0);
							}
							else if (lpMonster->MapNumber == MAP_INDEX_HATCHERY)
							{
								if (lpMonster->Class == 459)
								{
									if (lpMonsterSkillUnit->m_iUnitNumber == 40)
									{
										gObjAttack(lpMonster, lpTarget, 0, 0, 0, 0, 0, 0, 0);
									}
									else if (lpMagic)
									{
										gObjAttack(lpMonster, lpTarget, lpMagic, 0, 0, 0, 0, 0, 0);
									}
								}
								else
								{
									gObjAttack(lpMonster, lpTarget, 0, 0, 0, 0, 0, 0, 0);
								}
							}
							else if (lpMonster->Class >= 504 && lpMonster->Class <= 521)
							{
								if (lpMagic)
								{
									gObjAttack(lpMonster, lpTarget, lpMagic, 0, 0, 0, 0, 0, 0);
								}
								else
								{
									gObjAttack(lpMonster, lpTarget, 0, 0, 0, 0, 0, 0, 0);
								}
							}
							lpMonsterSkillUnit->RunSkill(iIndex, iRangeTargetIndex);

							// dump 14064C321: monsters 791 / 792 of the God of Darkness show the effect 2 of their unit 135
							if ((lpMonster->Class == 791 || lpMonster->Class == 792) && lpMonsterSkillUnit->m_iUnitNumber == 135)
							{
								g_GodOfDarkness.SendSkillEffect(lpMonster, 2);
							}
						}
					}
				}
			}

			iCount++;

			if (iSlotLimit > 0 && iCount >= iSlotLimit) // dump 14064C391
			{
				break;
			}

			if (iCount >= MaxViewportMonster)
			{
				break;
			}
		}
	}
}

// S22 IGC.GameServer_R_dump.exe sub_14064C410: Imperial skill-unit to ordinary magic mapping.
bool TMonsterSkillManager::FindMagicInf(TMonsterSkillUnit *lpMonsterSkillUnit, CMagicInf *lpOutMagic)
{
	if (!lpMonsterSkillUnit)
	{
		return false;
	}

	if (!lpOutMagic)
	{
		return false;
	}

	switch (lpMonsterSkillUnit->m_iUnitNumber)
	{
	case 64:
		lpOutMagic->m_Skill = 55;
		return true;
	case 65:
		lpOutMagic->m_Skill = 237;
		return true;
	case 66:
		lpOutMagic->m_Skill = 236;
		return true;
	case 51:
		lpOutMagic->m_Skill = 5;
		return true;
	default:
		return false;
	}

	return false;
}





//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG
//////////////////////////////////////////////////////////////////////

