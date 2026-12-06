//////////////////////////////////////////////////////////////////////
// EarringAttribute.cpp
#include "stdafx.h"
#include "EarringAttribute.h"
#include "user.h"
#include "TLog.h"
#include "FormulaData.h"

CEarringAttribute g_EarringAttribute;

CEarringAttribute::CEarringAttribute()
{
	this->m_bLoaded = false;
	memset(this->m_iOptionValue, -1, sizeof(this->m_iOptionValue));
}

CEarringAttribute::~CEarringAttribute()
{
}

void CEarringAttribute::Load(LPSTR szFile)
{
	this->m_bLoaded = false;
	this->m_mapEdition.clear();
	this->m_mapOptionLink.clear();
	this->m_vtLinkedOption.clear();
	memset(this->m_iOptionValue, -1, sizeof(this->m_iOptionValue));

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("Error loading %s file (%s)", szFile, res.description());
		return;
	}

	pugi::xml_node main = file.child("EarringAttribute");
	char szAttr[32];

	for (pugi::xml_node edition = main.child("EditionSettings").child("Edition"); edition; edition = edition.next_sibling())
	{
		EARRING_EDITION Edition;

		Edition.iID = edition.attribute("ID").as_int(0);

		for (int i = 0; i < MAX_EARRING_OPTION; i++)
		{
			sprintf_s(szAttr, sizeof(szAttr), "OptionRate%d", i + 1);
			Edition.iOptionRate[i] = edition.attribute(szAttr).as_int(0);
		}

		this->m_mapEdition.insert(std::pair<int, EARRING_EDITION>(Edition.iID, Edition));
	}

	for (pugi::xml_node option = main.child("OptionLinkSettings").child("Option"); option; option = option.next_sibling())
	{
		EARRING_OPTION_LINK Link;

		Link.iLinkID = option.attribute("LinkID").as_int(0);

		for (int i = 0; i < MAX_EARRING_OPTION; i++)
		{
			sprintf_s(szAttr, sizeof(szAttr), "Index%d", i + 1);
			Link.iIndex[i] = option.attribute(szAttr).as_int(0);
			sprintf_s(szAttr, sizeof(szAttr), "ValueIdx%d", i + 1);
			Link.iValueIdx[i] = option.attribute(szAttr).as_int(0);
			sprintf_s(szAttr, sizeof(szAttr), "Rate%d", i + 1);
			Link.iRate[i] = option.attribute(szAttr).as_int(0);
		}

		Link.iEdition = option.attribute("Edition").as_int(0);
		Link.iItemCode = ITEMGET(option.attribute("ItemCat").as_int(0), option.attribute("ItemIndex").as_int(0));
		this->m_mapOptionLink.insert(std::pair<int, EARRING_OPTION_LINK>(Link.iItemCode, Link));
	}

	for (pugi::xml_node link = main.child("LinkedOptionActivation").child("Link"); link; link = link.next_sibling())
	{
		EARRING_LINKED_OPTION Linked;

		Linked.iLinkID1 = link.attribute("ID1").as_int(0);
		Linked.iLinkID2 = link.attribute("ID2").as_int(0);

		for (int i = 0; i < MAX_EARRING_LINK_OPTION; i++)
		{
			sprintf_s(szAttr, sizeof(szAttr), "OptIdx%d", i + 1);
			Linked.iOptIdx[i] = link.attribute(szAttr).as_int(0);
			sprintf_s(szAttr, sizeof(szAttr), "OptValIdx%d", i + 1);
			Linked.iOptValIdx[i] = link.attribute(szAttr).as_int(0);
		}

		bool bExist = false;

		for (std::vector<EARRING_LINKED_OPTION>::iterator it = this->m_vtLinkedOption.begin(); it != this->m_vtLinkedOption.end(); it++)
		{
			if (it->iLinkID1 == Linked.iLinkID1 && it->iLinkID2 == Linked.iLinkID2)
			{
				bExist = true;
				break;
			}
		}

		if (bExist == false)
		{
			this->m_vtLinkedOption.push_back(Linked);
		}
	}

	for (pugi::xml_node set = main.child("OptionSettings").child("OptionSet"); set; set = set.next_sibling())
	{
		int iIndex = set.attribute("Index").as_int(0);
		int iEdition = set.attribute("Edition").as_int(0);

		if (iIndex < 0 || iIndex >= MAX_EARRING_VALUE_INDEX || iEdition < 1 || iEdition > MAX_EARRING_EDITION)
		{
			continue;
		}

		this->m_iOptionValue[iEdition - 1][iIndex] = set.attribute("Value").as_int(0);
	}

	this->m_bLoaded = true;
}

bool CEarringAttribute::IsEarring(int iItemCode)
{
	if (iItemCode < 0 || iItemCode >= MAX_ITEMS)
	{
		return false;
	}

	return ItemAttribute[iItemCode].ItemKindA == ITEM_KIND_A_EARRING;
}

int CEarringAttribute::GetOptionCount(LPBYTE lpSocketOption)
{
	if (lpSocketOption == NULL)
	{
		return 0;
	}

	int iCount = 0;

	for (int i = 0; i < MAX_EARRING_OPTION; i++)
	{
		if (lpSocketOption[i] != 0xFF)
		{
			iCount++;
		}
	}

	return iCount;
}

EARRING_OPTION_LINK * CEarringAttribute::GetOptionLink(int iItemCode)
{
	std::map<int, EARRING_OPTION_LINK>::iterator it = this->m_mapOptionLink.find(iItemCode);

	return (it == this->m_mapOptionLink.end()) ? NULL : &it->second;
}

EARRING_EDITION * CEarringAttribute::GetEdition(int iEdition)
{
	std::map<int, EARRING_EDITION>::iterator it = this->m_mapEdition.find(iEdition);

	return (it == this->m_mapEdition.end()) ? NULL : &it->second;
}

// random option of the 5 of the link entry (a slot pair can not repeat), accepted by its Rate
void CEarringAttribute::AddOptions(EARRING_OPTION_LINK * lpLink, LPBYTE lpSocketOption, int iCount)
{
	memset(lpSocketOption, 0xFF, MAX_EARRING_OPTION);

	int iValid = 0;

	for (int i = 0; i < MAX_EARRING_OPTION; i++)
	{
		if (lpLink->iIndex[i] != -1 && lpLink->iValueIdx[i] != -1 && lpLink->iRate[i] > 0)
		{
			iValid++;
		}
	}

	if (iCount > iValid)
	{
		iCount = iValid;
	}

	int iAdded = 0;

	for (int iTry = 0; iTry < 100000 && iAdded < iCount; iTry++)
	{
		int k = rand() % MAX_EARRING_OPTION;

		if (lpLink->iIndex[k] == -1 || lpLink->iValueIdx[k] == -1)
		{
			continue;
		}

		BYTE btOption = (BYTE)(((lpLink->iIndex[k] & 0x1F) << 3) | (lpLink->iValueIdx[k] & 7));
		bool bExist = false;

		for (int j = 0; j < MAX_EARRING_OPTION; j++)
		{
			if (lpSocketOption[j] == btOption)
			{
				bExist = true;
				break;
			}
		}

		if (bExist == true || rand() % 10000 + 1 >= lpLink->iRate[k])
		{
			continue;
		}

		for (int j = 0; j < MAX_EARRING_OPTION; j++)
		{
			if (lpSocketOption[j] == 0xFF)
			{
				lpSocketOption[j] = btOption;
				iAdded++;
				break;
			}
		}
	}
}

bool CEarringAttribute::MakeRandomOptions(int iItemCode, LPBYTE lpSocketOption)
{
	if (this->IsEarring(iItemCode) == false || lpSocketOption == NULL)
	{
		return false;
	}

	EARRING_OPTION_LINK * lpLink = this->GetOptionLink(iItemCode);

	if (lpLink == NULL)
	{
		return false;
	}

	EARRING_EDITION * lpEdition = this->GetEdition(lpLink->iEdition);

	if (lpEdition == NULL)
	{
		return false;
	}

	int iRand = rand() % 100 + 1;
	int iSum = 0;
	int iCount = 0;

	for (int i = 0; i < MAX_EARRING_OPTION; i++)
	{
		iSum += lpEdition->iOptionRate[i];

		if (iRand <= iSum)
		{
			iCount = i + 1;
			break;
		}
	}

	this->AddOptions(lpLink, lpSocketOption, iCount);
	return true;
}

bool CEarringAttribute::MakeOptions(int iItemCode, LPBYTE lpSocketOption, int iCount, bool bRandomCount)
{
	if (this->IsEarring(iItemCode) == false || lpSocketOption == NULL)
	{
		return false;
	}

	if (bRandomCount == true)
	{
		if (iCount < 2)
		{
			iCount = 2;
		}

		iCount = 2 + rand() % (iCount - 1);
	}

	if (iCount > MAX_EARRING_OPTION)
	{
		iCount = MAX_EARRING_OPTION;
	}

	EARRING_OPTION_LINK * lpLink = this->GetOptionLink(iItemCode);

	if (lpLink == NULL)
	{
		return false;
	}

	this->AddOptions(lpLink, lpSocketOption, iCount);
	return true;
}

// S22 IGC.GameServer_R_dump.exe sub_1403D4060: value index 0..99 and edition 1..9, options 28..31 go through formula type 10
// with the item level, the others give the table value
int CEarringAttribute::GetOptionValue(int iOption, int iValueIdx, int iLevel, int iEdition)
{
	if (iValueIdx < 0 || iValueIdx >= MAX_EARRING_VALUE_INDEX || iEdition < 1 || iEdition > MAX_EARRING_EDITION)
	{
		return 0;
	}

	int iValue = this->m_iOptionValue[iEdition - 1][iValueIdx];

	if (iOption >= EARRING_OPT_ATTACK_MAGIC_DAMAGE_FORMULA && iOption <= EARRING_OPT_ATTACK_DAMAGE_FORMULA)
	{
		double dArg = iLevel;
		double dValue = 0.0;

		g_FormulaData.GetValue(FORMULA_TYPE_EARRINGS, iValue, &dArg, 1, dValue);
		return (int)dValue;
	}

	return iValue;
}

void CEarringAttribute::ApplyOption(LPOBJ lpObj, int iOption, int iValue, int iPhase)
{
	if (lpObj->Type != OBJ_USER)
	{
		return;
	}

	bool bStatOption = iOption <= 4 || iOption == EARRING_OPT_ALL_STATS;

	if (bStatOption != (iPhase == EARRING_CALC_STAT))
	{
		return;
	}

	switch (iOption)
	{
		case EARRING_OPT_ATTACK_SPEED:
			lpObj->m_AttackSpeed += iValue;
			lpObj->m_MagicSpeed += iValue;
			break;
		case EARRING_OPT_MAX_LIFE:
			lpObj->AddLife += iValue;
			break;
		case EARRING_OPT_MAX_MANA:
			lpObj->AddMana += iValue;
			break;
		case EARRING_OPT_AG_RECOVERY:
			lpObj->m_PlayerData->SetOpIncAGValue += iValue;
			break;
		case EARRING_OPT_CRITICAL_DAMAGE_RATE:
			lpObj->m_CriticalDamage += iValue;
			break;
		case EARRING_OPT_CRITICAL_DAMAGE:
		case EARRING_OPT_CRITICAL_DAMAGE_FORMULA:
			lpObj->m_PlayerData->SetOpAddCriticalDamage += iValue;
			break;
		case EARRING_OPT_EXCELLENT_DAMAGE_RATE:
			lpObj->m_ExcelentDamage += iValue;
			break;
		case EARRING_OPT_EXCELLENT_DAMAGE:
		case EARRING_OPT_EXCELLENT_DAMAGE_FORMULA:
			lpObj->m_PlayerData->SetOpAddExDamage += iValue;
			break;
		case EARRING_OPT_SKILL_DAMAGE:
			lpObj->m_PlayerData->SetOpAddSkillAttack += iValue;
			break;
		case EARRING_OPT_DOUBLE_DAMAGE:
			lpObj->m_PlayerData->SetOpDoubleDamage += iValue;
			break;
		case EARRING_OPT_IGNORE_DEFENSE:
			lpObj->m_PlayerData->SetOpIgnoreDefense += iValue;
			break;
		case EARRING_OPT_ATTACK_DAMAGE:
			lpObj->m_PlayerData->SetOpAddAttackDamage += iValue;
			break;
		case EARRING_OPT_ALL_STATS:
			lpObj->AddStrength += iValue;
			lpObj->AddDexterity += iValue;
			lpObj->AddVitality += iValue;
			lpObj->AddEnergy += iValue;

			if (lpObj->Class == CLASS_DARKLORD)
			{
				lpObj->AddLeadership += iValue;
			}
			break;
		case EARRING_OPT_ATTACK_MAGIC_DAMAGE_FORMULA:
			lpObj->m_AttackDamageMinLeft += iValue;
			lpObj->m_AttackDamageMaxLeft += iValue;
			lpObj->m_AttackDamageMinRight += iValue;
			lpObj->m_AttackDamageMaxRight += iValue;
			lpObj->m_MagicDamageMin += iValue;
			lpObj->m_MagicDamageMax += iValue;
			break;
		case EARRING_OPT_ATTACK_DAMAGE_FORMULA:
			lpObj->m_AttackDamageMinLeft += iValue;
			lpObj->m_AttackDamageMaxLeft += iValue;
			lpObj->m_AttackDamageMinRight += iValue;
			lpObj->m_AttackDamageMaxRight += iValue;
			break;
	}
}

void CEarringAttribute::CalcOption(LPOBJ lpObj, int iPhase)
{
	if (lpObj->Type != OBJ_USER || this->m_bLoaded == false)
	{
		return;
	}

	for (int iPos = INVENTORY_EARRING_L; iPos <= INVENTORY_EARRING_R; iPos++)
	{
		CItem * lpItem = &lpObj->pInventory[iPos];

		if (lpItem->IsItem() == FALSE || this->IsEarring(lpItem->m_Type) == false || lpItem->m_IsValidItem == false)
		{
			continue;
		}

		EARRING_OPTION_LINK * lpLink = this->GetOptionLink(lpItem->m_Type);

		if (lpLink == NULL)
		{
			continue;
		}

		for (int i = 0; i < MAX_EARRING_OPTION; i++)
		{
			if (lpItem->m_SocketOption[i] == 0xFF)
			{
				continue;
			}

			int iOption = lpItem->m_SocketOption[i] >> 3;
			int iValueIdx = lpItem->m_SocketOption[i] & 7;

			for (int k = 0; k < MAX_EARRING_OPTION; k++)
			{
				if (lpLink->iIndex[k] != iOption || lpLink->iValueIdx[k] != iValueIdx)
				{
					continue;
				}

				int iValue = this->GetOptionValue(iOption, iValueIdx, lpItem->m_Level, lpLink->iEdition);

				if (iValue > 0)
				{
					this->ApplyOption(lpObj, iOption, iValue, iPhase);
					break;
				}
			}
		}
	}

	CItem * lpFirst = &lpObj->pInventory[INVENTORY_EARRING_L];
	CItem * lpSecond = &lpObj->pInventory[INVENTORY_EARRING_R];

	if (lpFirst->IsItem() == FALSE || lpSecond->IsItem() == FALSE)
	{
		return;
	}

	EARRING_OPTION_LINK * lpFirstLink = this->GetOptionLink(lpFirst->m_Type);
	EARRING_OPTION_LINK * lpSecondLink = this->GetOptionLink(lpSecond->m_Type);

	if (lpFirstLink == NULL || lpSecondLink == NULL)
	{
		return;
	}

	// dump: ID1 is the link of the earring of slot 238, ID2 the one of slot 237
	for (std::vector<EARRING_LINKED_OPTION>::iterator it = this->m_vtLinkedOption.begin(); it != this->m_vtLinkedOption.end(); it++)
	{
		if (it->iLinkID1 != lpSecondLink->iLinkID || it->iLinkID2 != lpFirstLink->iLinkID)
		{
			continue;
		}

		for (int i = 0; i < MAX_EARRING_LINK_OPTION; i++)
		{
			if (it->iOptIdx[i] < 0 || it->iOptValIdx[i] < 0)
			{
				continue;
			}

			int iValue = this->GetOptionValue(it->iOptIdx[i], it->iOptValIdx[i], lpFirst->m_Level, lpFirstLink->iEdition);

			if (it->iOptIdx[i] >= EARRING_OPT_ATTACK_MAGIC_DAMAGE_FORMULA && it->iOptIdx[i] <= EARRING_OPT_ATTACK_DAMAGE_FORMULA)
			{
				iValue += this->GetOptionValue(it->iOptIdx[i], it->iOptValIdx[i], lpSecond->m_Level, lpFirstLink->iEdition);
			}

			this->ApplyOption(lpObj, it->iOptIdx[i], iValue, iPhase);
		}

		break;
	}
}
