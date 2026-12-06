//////////////////////////////////////////////////////////////////////
// WingGradedOption.cpp
#include "stdafx.h"
#include "WingGradedOption.h"
#include "user.h"
#include "TLog.h"
#include "configread.h"

CWingGradedOption g_WingGradedOption;

CWingGradedOption::CWingGradedOption()
{
	for (int i = 0; i < MAX_WING_GRADED_OPTION; i++)
	{
		memset(&this->m_Option[i], 0, sizeof(this->m_Option[i]));
		this->m_Option[i].btIndex = 0xFF;
		this->m_Option[i].iKindB = -1;
	}
}

CWingGradedOption::~CWingGradedOption()
{
}

void CWingGradedOption::Load(LPSTR szFile)
{
	// S22 IGC.GameServer_R_dump.exe sub_1404BC380: the 22 entries are reset with btIndex 0xFF and iKindB / iTextID -1 (+0xC qword)
	for (int i = 0; i < MAX_WING_GRADED_OPTION; i++)
	{
		memset(&this->m_Option[i], 0, sizeof(this->m_Option[i]));
		this->m_Option[i].btIndex = 0xFF;
		this->m_Option[i].iKindB = -1;
		this->m_Option[i].iTextID = -1;
	}

	this->m_mapOptionCount.clear();

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("[Graded Option] Error loading %s file (%s)", szFile, res.description());
		return;
	}

	pugi::xml_node main = file.child("GradedOptions");
	char szAttr[32];

	for (pugi::xml_node count = main.child("OptionMixCount").child("OptionCount"); count; count = count.next_sibling())
	{
		int iKindB = count.attribute("ItemKindB").as_int(0);

		if (this->m_mapOptionCount.find(iKindB) != this->m_mapOptionCount.end())
		{
			continue;
		}

		WING_GRADED_OPTION_COUNT Count;

		for (int i = 0; i < 4; i++)
		{
			sprintf_s(szAttr, sizeof(szAttr), "Rate%d", i + 1);
			Count.iRate[i] = count.attribute(szAttr).as_int(0);
		}

		this->m_mapOptionCount[iKindB] = Count;
	}

	int iCount = 0;

	for (pugi::xml_node kind = main.child("List").child("ItemKind"); kind; kind = kind.next_sibling())
	{
		int iKindB = kind.attribute("B").as_int(0);

		for (pugi::xml_node option = kind.child("Option"); option && iCount < MAX_WING_GRADED_OPTION; option = option.next_sibling())
		{
			int iIndex = option.attribute("Index").as_int(0);

			if (iIndex < 0 || iIndex >= MAX_WING_GRADED_OPTION)
			{
				continue;
			}

			WING_GRADED_OPTION & Option = this->m_Option[iCount++];

			Option.btIndex = iIndex;
			Option.iKindB = iKindB;
			Option.iTextID = option.attribute("TextID").as_int(0);

			for (int i = 0; i < MAX_WING_GRADED_GRADE; i++)
			{
				sprintf_s(szAttr, sizeof(szAttr), "Grade%dVal", i);
				Option.iGradeValue[i] = option.attribute(szAttr).as_int(0);
			}

			Option.iRate = option.attribute("Rate").as_int(0);
		}
	}

	for (pugi::xml_node kind = main.child("GradeRate").child("ItemKind"); kind; kind = kind.next_sibling())
	{
		int iKindB = kind.attribute("B").as_int(0);

		for (pugi::xml_node option = kind.child("Option"); option; option = option.next_sibling())
		{
			int iIndex = option.attribute("Index").as_int(0);

			if (iIndex < 0 || iIndex >= MAX_WING_GRADED_OPTION)
			{
				continue;
			}

			WING_GRADED_OPTION * lpOption = NULL;

			for (int i = 0; i < MAX_WING_GRADED_OPTION; i++)
			{
				if (this->m_Option[i].iKindB == iKindB && this->m_Option[i].btIndex == iIndex)
				{
					lpOption = &this->m_Option[i];
					break;
				}
			}

			if (lpOption == NULL)
			{
				g_Log.MsgBox("[GradedOption] Error - Option %d not found (GradeRate)", iIndex);
				continue;
			}

			for (int i = 0; i < MAX_WING_GRADED_GRADE; i++)
			{
				sprintf_s(szAttr, sizeof(szAttr), "Grade%dRate", i);
				lpOption->iGradeRate[i] = option.attribute(szAttr).as_int(0);
			}
		}
	}
}

bool CWingGradedOption::IsGradedWing(int iItemCode)
{
	if (iItemCode < 0 || iItemCode >= MAX_ITEMS)
	{
		return false;
	}

	return ItemAttribute[iItemCode].ItemKindB == WING_GRADED_KINDB_4TH || ItemAttribute[iItemCode].ItemKindB == WING_GRADED_KINDB_5TH;
}

int CWingGradedOption::GetMaxOptionCount(int iKindB)
{
	if (iKindB == WING_GRADED_KINDB_4TH)
	{
		return 4;
	}

	if (iKindB == WING_GRADED_KINDB_5TH)
	{
		return 2;
	}

	return 0;
}

int CWingGradedOption::GetMixOptionCount(int iKindB)
{
	int iRand = rand() % 10000 + 1;
	std::map<int, WING_GRADED_OPTION_COUNT>::iterator it = this->m_mapOptionCount.find(iKindB);

	if (it == this->m_mapOptionCount.end())
	{
		return 0;
	}

	int iMax = this->GetMaxOptionCount(iKindB);
	int iSum = 0;

	for (int i = 0; i < iMax; i++)
	{
		iSum += it->second.iRate[i];

		if (iRand <= iSum)
		{
			return i + 1;
		}
	}

	return 0;
}

int CWingGradedOption::GetOptionCount(LPBYTE lpSocketOption, LPBYTE lpExtOption, int iKindB)
{
	if (lpSocketOption == NULL || lpExtOption == NULL)
	{
		return 0;
	}

	int iCount = 0;

	if (iKindB == WING_GRADED_KINDB_4TH)
	{
		for (int i = 0; i < 4; i++)
		{
			if ((lpSocketOption[i] & 0xF0) != 0xF0)
			{
				iCount++;
			}
		}
	}
	else if (iKindB == WING_GRADED_KINDB_5TH)
	{
		for (int i = 0; i < 2; i++)
		{
			if (lpExtOption[i] != 0xFF)
			{
				iCount++;
			}
		}
	}

	return iCount;
}

bool CWingGradedOption::HasOption(LPBYTE lpSocketOption, LPBYTE lpExtOption, int iKindB, BYTE btOption)
{
	if (lpSocketOption == NULL)
	{
		return false;
	}

	if (iKindB == WING_GRADED_KINDB_4TH)
	{
		for (int i = 0; i < 4; i++)
		{
			if ((lpSocketOption[i] >> 4) == btOption)
			{
				return true;
			}
		}
	}
	else if (iKindB == WING_GRADED_KINDB_5TH)
	{
		for (int i = 0; i < 2; i++)
		{
			if (lpExtOption[i] == btOption)
			{
				return true;
			}
		}
	}

	return false;
}

void CWingGradedOption::AddRandomOption(LPBYTE lpSocketOption, LPBYTE lpExtOption, int iKindB)
{
	if (lpSocketOption == NULL || lpExtOption == NULL)
	{
		return;
	}

	int iMax = this->GetMaxOptionCount(iKindB);

	if (iMax == 0 || this->GetOptionCount(lpSocketOption, lpExtOption, iKindB) >= iMax)
	{
		return;
	}

	std::vector<WING_GRADED_OPTION *> vtOption;

	for (int i = 0; i < MAX_WING_GRADED_OPTION; i++)
	{
		if (this->m_Option[i].iKindB == iKindB)
		{
			vtOption.push_back(&this->m_Option[i]);
		}
	}

	if (vtOption.empty() == true)
	{
		return;
	}

	WING_GRADED_OPTION * lpOption = NULL;

	for (int iTry = 0; iTry < 10000 && lpOption == NULL; iTry++)
	{
		WING_GRADED_OPTION * lpPick = vtOption[rand() % vtOption.size()];

		if (lpPick->iRate > 0 && this->HasOption(lpSocketOption, lpExtOption, iKindB, lpPick->btIndex) == false && rand() % 10000 + 1 <= lpPick->iRate)
		{
			lpOption = lpPick;
		}
	}

	if (lpOption == NULL)
	{
		return;
	}

	if (iKindB == WING_GRADED_KINDB_4TH)
	{
		int iRand = rand() % 1000000 + 1;
		int iSum = 0;
		BYTE btGrade = 0;

		for (int i = 0; i < MAX_WING_GRADED_GRADE; i++)
		{
			iSum += lpOption->iGradeRate[i];

			if (iRand <= iSum)
			{
				btGrade = i;
				break;
			}
		}

		for (int i = 0; i < 4; i++)
		{
			if ((lpSocketOption[i] & 0xF0) == 0xF0)
			{
				lpSocketOption[i] = (lpOption->btIndex << 4) | (btGrade & 0x0F);
				break;
			}
		}
	}
	else
	{
		for (int i = 0; i < 2; i++)
		{
			if (lpExtOption[i] == 0xFF)
			{
				lpExtOption[i] = lpOption->btIndex;
				break;
			}
		}
	}
}

bool CWingGradedOption::MakeRandomOptions(int iItemCode, LPBYTE lpSocketOption, LPBYTE lpExtOption, int iCount)
{
	if (this->IsGradedWing(iItemCode) == false || lpSocketOption == NULL || lpExtOption == NULL)
	{
		return false;
	}

	int iKindB = ItemAttribute[iItemCode].ItemKindB;

	if (iCount <= 0)
	{
		iCount = rand() % this->GetMaxOptionCount(iKindB) + 1;
	}

	for (int i = 0; i < iCount; i++)
	{
		this->AddRandomOption(lpSocketOption, lpExtOption, iKindB);
	}

	return true;
}

void CWingGradedOption::MakeMixOptions(int iItemCode, LPBYTE lpSocketOption, LPBYTE lpExtOption)
{
	if (this->IsGradedWing(iItemCode) == false)
	{
		return;
	}

	int iKindB = ItemAttribute[iItemCode].ItemKindB;
	int iCount = this->GetMixOptionCount(iKindB);

	for (int i = 0; i < iCount; i++)
	{
		this->AddRandomOption(lpSocketOption, lpExtOption, iKindB);
	}
}

int CWingGradedOption::GetOptionValue(BYTE btOption, BYTE btGrade, int iKindB)
{
	if (btGrade >= MAX_WING_GRADED_GRADE)
	{
		return 0;
	}

	for (int i = 0; i < MAX_WING_GRADED_OPTION; i++)
	{
		if (this->m_Option[i].btIndex == btOption && this->m_Option[i].iKindB == iKindB)
		{
			return this->m_Option[i].iGradeValue[btGrade];
		}
	}

	return 0;
}

// S22 IGC.GameServer_R_dump.exe sub_1404BD5E0 (CalcStatOption 1404BD370 / CalcOption 1404BD490): one graded wing option
void CWingGradedOption::ApplyOption(LPOBJ lpObj, BYTE btOption, int iValue)
{
	switch (btOption)
	{
		case WING_GRADED_OPT_RECOVER_MANA:
			lpObj->m_PlayerData->m_WingExcOption.iWingOpRecoveryMana = iValue;
			break;
		case WING_GRADED_OPT_RECOVER_LIFE:
			lpObj->m_PlayerData->m_WingExcOption.iWingOpRecoveryHP = iValue;
			break;
		case WING_GRADED_OPT_RETURN_DAMAGE:
			lpObj->m_PlayerData->m_WingExcOption.iWingOpReturnEnemyDamage = iValue;
			break;
		case WING_GRADED_OPT_IGNORE_DEFENSE:
			lpObj->m_PlayerData->m_WingExcOption.iWingOpIgnoreEnemyDefense = iValue;
			break;
		case WING_GRADED_OPT_ATTACK_SPEED:	// dump 1404BD63E: both capped at the class maximum (obj+0xA54, CalcCharacter.ini MaxAttackSpeed)
			lpObj->m_AttackSpeed = min(lpObj->m_AttackSpeed + iValue, g_ConfigRead.calc.MaxAttackSpeed[lpObj->Class]);
			lpObj->m_MagicSpeed = min(lpObj->m_MagicSpeed + iValue, g_ConfigRead.calc.MaxAttackSpeed[lpObj->Class]);
			break;
		case WING_GRADED_OPT_EXCELLENT_DAMAGE:
			lpObj->m_ExcelentDamage += iValue;
			break;
		case WING_GRADED_OPT_DOUBLE_DAMAGE:
			lpObj->m_PlayerData->SetOpDoubleDamage += iValue;
			break;
		case WING_GRADED_OPT_STRENGTH:
			lpObj->AddStrength += iValue;
			break;
		case WING_GRADED_OPT_VITALITY:
			lpObj->AddVitality += iValue;
			break;
		case WING_GRADED_OPT_ENERGY:
			lpObj->AddEnergy += iValue;
			break;
		case WING_GRADED_OPT_DEXTERITY:
			lpObj->AddDexterity += iValue;
			break;
	}
}

void CWingGradedOption::CalcWingOption(LPOBJ lpObj, bool bStat)
{
	CItem * lpWing = &lpObj->pInventory[7];

	if (lpWing->IsItem() == FALSE || lpWing->m_Durability == 0.0f || lpWing->m_IsValidItem == false)
	{
		return;
	}

	int iKindB = ItemAttribute[lpWing->m_Type].ItemKindB;
	int iMax = this->GetMaxOptionCount(iKindB);

	for (int i = 0; i < iMax; i++)
	{
		BYTE btOption;
		BYTE btGrade;

		if (iKindB == WING_GRADED_KINDB_4TH)
		{
			btOption = lpWing->m_SocketOption[i] >> 4;
			btGrade = lpWing->m_SocketOption[i] & 0x0F;
		}
		else
		{
			btOption = lpWing->m_ExtOption[i];
			btGrade = 0;
		}

		if (btOption >= MAX_WING_GRADED_OPTION || btGrade >= MAX_WING_GRADED_GRADE)
		{
			continue;
		}

		bool bStatOption = btOption >= WING_GRADED_OPT_STRENGTH && btOption <= WING_GRADED_OPT_DEXTERITY;

		if (bStatOption == bStat)
		{
			this->ApplyOption(lpObj, btOption, this->GetOptionValue(btOption, btGrade, iKindB));
		}
	}
}

void CWingGradedOption::CalcStatOption(LPOBJ lpObj)
{
	this->CalcWingOption(lpObj, true);
}

void CWingGradedOption::CalcOption(LPOBJ lpObj)
{
	this->CalcWingOption(lpObj, false);
}

// 8 byte option format of the scripts: 0xFF none, 0xFE random count, 0xFD [1] random options, else option / grade pairs
void CWingGradedOption::ApplyScriptOptions(int iItemCode, LPBYTE lpSpec, LPBYTE lpSocketOption, LPBYTE lpExtOption)
{
	if (lpSpec == NULL || lpSpec[0] == 0xFF || this->IsGradedWing(iItemCode) == false)
	{
		return;
	}

	if (lpSpec[0] == 0xFE)
	{
		this->MakeRandomOptions(iItemCode, lpSocketOption, lpExtOption, 0);
		return;
	}

	if (lpSpec[0] == 0xFD)
	{
		this->MakeRandomOptions(iItemCode, lpSocketOption, lpExtOption, lpSpec[1]);
		return;
	}

	int iKindB = ItemAttribute[iItemCode].ItemKindB;
	int iMax = this->GetMaxOptionCount(iKindB);

	for (int i = 0; i < iMax; i++)
	{
		BYTE btOption = lpSpec[i * 2];
		BYTE btGrade = lpSpec[i * 2 + 1];

		if (btOption > MAX_WING_GRADED_OPTION || btGrade > MAX_WING_GRADED_GRADE)
		{
			continue;
		}

		if (iKindB == WING_GRADED_KINDB_4TH)
		{
			lpSocketOption[i] = (btOption << 4) | (btGrade & 0x0F);
		}
		else
		{
			lpExtOption[i] = btOption;
		}
	}
}
