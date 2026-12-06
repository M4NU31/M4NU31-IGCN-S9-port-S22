//////////////////////////////////////////////////////////////////////
// MasteryItem.cpp
#include "stdafx.h"
#include "MasteryItem.h"
#include "user.h"
#include "configread.h"
#include "TLog.h"
#include "LargeRand.h"
#include "protocol.h"
#include "Lang.h"
#include "LegendaryItem.h"

CMasteryItem g_MasteryItem;

static const char * s_MasteryGroupNodes[MASTERY_GROUP_MAX] = { "Armors", "Shields", "FairyShields", "LancerShields", "RuneWizardShields", "Weapons" };

CMasteryItem::CMasteryItem()
{
	memset(this->m_BonusOption, -1, sizeof(this->m_BonusOption));
}

CMasteryItem::~CMasteryItem()
{
}

void CMasteryItem::Load()
{
	this->LoadBonusOption(g_ConfigRead.GetPath("\\Items\\Mastery\\MasteryItemBonusOption.xml"));

	// Common.ini [MiscEvents] UseMysteriousStoneEventRate
	bool bEvent = GetPrivateProfileInt("MiscEvents", "UseMysteriousStoneEventRate", 0, g_ConfigRead.GetPath("Common.ini")) == 1;
	this->LoadChangeOption(g_ConfigRead.GetPath(bEvent == true ? "\\Items\\Mastery\\MasteryItemChangeOption_Event.xml" : "\\Items\\Mastery\\MasteryItemChangeOption_Regular.xml"));
}

// dump 14044B0E0
bool CMasteryItem::LoadBonusOption(const char * szFile)
{
	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	memset(this->m_BonusOption, -1, sizeof(this->m_BonusOption));

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("[MasteryItemBonusOption] File %s load error (%s)", szFile, res.description());
		return false;
	}

	int iCount = 0;
	char szTemp[32];

	for (pugi::xml_node option = file.child("MasteryItemBonusOption").child("OptionList").child("Option"); option && iCount < MASTERY_BONUS_OPTION_COUNT; option = option.next_sibling())
	{
		MASTERY_BONUS_OPTION_INFO * lpOption = &this->m_BonusOption[iCount++];

		lpOption->iNumber = option.attribute("Number").as_int(-1);
		lpOption->iIndex = option.attribute("Index").as_int(-1);
		lpOption->iOperator = option.attribute("Operator").as_int(0);
		lpOption->iValue = option.attribute("Value").as_int(0);
		lpOption->iFormulaID = option.attribute("FormulaID").as_int(-1);

		for (int i = 0; i < MASTERY_BONUS_KIND_COUNT; i++)
		{
			sprintf(szTemp, "ItemKindA_%d", i + 1);
			lpOption->iKindA[i] = option.attribute(szTemp).as_int(-1);
		}
	}

	static const int s_RateGroups[5] = { MASTERY_GROUP_ARMOR, MASTERY_GROUP_SHIELD, MASTERY_GROUP_FAIRY_SHIELD, MASTERY_GROUP_LANCER_SHIELD, MASTERY_GROUP_WEAPON };
	static const char * s_RateNodes[5] = { "Armors", "Shields", "FairyShields", "LancerShields", "Weapons" };

	for (int n = 0; n < MASTERY_GROUP_MAX; n++)
	{
		this->m_vtBonusRate[n].clear();
	}

	for (int n = 0; n < 5; n++)
	{
		for (pugi::xml_node option = file.child("MasteryItemBonusOption").child("OptionRate").child(s_RateNodes[n]).child("Option"); option &&
			this->m_vtBonusRate[s_RateGroups[n]].size() < MASTERY_BONUS_RATE_COUNT; option = option.next_sibling())
		{
			MASTERY_BONUS_OPTION_RATE Rate;
			Rate.iNumber = option.attribute("Number").as_int(-1);
			Rate.iIndex = option.attribute("Index").as_int(-1);
			Rate.iRate = option.attribute("Rate").as_int(0);
			this->m_vtBonusRate[s_RateGroups[n]].push_back(Rate);
		}
	}

	return true;
}

// dump 14044BCA0 (armors, KindA 15 / 18), 14044BD90 (shields: KindB 15 with KindA 18 / 27 / 33 / 55), 14044BEA0 (weapons, KindA 14):
// the OptionList entries of the item kind in file order, each OptionRate entry of the group with its Number / Index rolled
// (n / 1000000), the first hit gives the Index
BYTE CMasteryItem::MakeBonusOption(int iType)
{
	LPITEM_ATTRIBUTE lpAttr = GetItemAttr(iType);

	if (lpAttr == NULL)
	{
		return 0xFF;
	}

	int iKindA = lpAttr->ItemKindA;
	int iGroup;

	if (lpAttr->ItemKindB == ITEM_KIND_B_SHIELD)
	{
		if (iKindA != ITEM_KIND_A_MASTERY_SHIELD && iKindA != ITEM_KIND_A_MASTERY_FAIRY_SHIELD && iKindA != ITEM_KIND_A_MASTERY_LANCER_SHIELD &&
			iKindA != ITEM_KIND_A_MASTERY_RUNEWIZARD_SHIELD)
		{
			return 0xFF;
		}

		iGroup = MASTERY_GROUP_SHIELD;
	}
	else if (iKindA == ITEM_KIND_A_MASTERY_ARMOR || iKindA == ITEM_KIND_A_MASTERY_SHIELD)
	{
		iGroup = MASTERY_GROUP_ARMOR;
	}
	else if (iKindA == ITEM_KIND_A_MASTERY_WEAPON)
	{
		iGroup = MASTERY_GROUP_WEAPON;
	}
	else
	{
		return 0xFF;
	}

	for (int i = 0; i < MASTERY_BONUS_OPTION_COUNT; i++)
	{
		MASTERY_BONUS_OPTION_INFO * lpOption = &this->m_BonusOption[i];
		bool bKind = false;

		for (int k = 0; k < MASTERY_BONUS_KIND_COUNT; k++)
		{
			if (lpOption->iKindA[k] == iKindA)
			{
				bKind = true;
			}
		}

		if (bKind == false)
		{
			continue;
		}

		for (size_t r = 0; r < this->m_vtBonusRate[iGroup].size(); r++)
		{
			MASTERY_BONUS_OPTION_RATE & Rate = this->m_vtBonusRate[iGroup][r];

			if (Rate.iNumber == lpOption->iNumber && Rate.iIndex == lpOption->iIndex && (int)(GetLargeRand() % 1000000) + 1 <= Rate.iRate)
			{
				return lpOption->iIndex;
			}
		}
	}

	return 0xFF;
}

// dump 1404ACDC0 / 140360A70 / 140454840 / 140498D20 / 140541290: legendary KindA 46 / 45 / 47 / 48 / 49 / 56 (1400ADC60..1400ADF60),
// then mastery shields (KindB 15), armors (KindA 15 / 18) and weapons (KindA 14). The dump also writes 0xFF for any other KindB 15
// item (the 5th slot of a socket shield): only mastery shields here
bool MakeItemBonusOption(int iType, BYTE & btBonus)
{
	LPITEM_ATTRIBUTE lpAttr = GetItemAttr(iType);

	if (lpAttr == NULL)
	{
		return false;
	}

	if (g_LegendaryItem.IsLegendaryItem(iType) == true)
	{
		btBonus = g_LegendaryItem.MakeBonusOption(iType);
		return true;
	}

	int iKindA = lpAttr->ItemKindA;

	if ((lpAttr->ItemKindB == ITEM_KIND_B_SHIELD && (iKindA == ITEM_KIND_A_MASTERY_SHIELD || iKindA == ITEM_KIND_A_MASTERY_FAIRY_SHIELD ||
		iKindA == ITEM_KIND_A_MASTERY_LANCER_SHIELD || iKindA == ITEM_KIND_A_MASTERY_RUNEWIZARD_SHIELD)) ||
		(lpAttr->ItemKindB != ITEM_KIND_B_SHIELD && (iKindA == ITEM_KIND_A_MASTERY_ARMOR || iKindA == ITEM_KIND_A_MASTERY_SHIELD || iKindA == ITEM_KIND_A_MASTERY_WEAPON)))
	{
		btBonus = g_MasteryItem.MakeBonusOption(iType);
		return true;
	}

	return false;
}

// dump 14044C730
bool CMasteryItem::LoadChangeOption(const char * szFile)
{
	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	// dump 14044C6A0: empty lists, MaxExcOption 3 until the file sets it
	for (int n = 0; n < MASTERY_GROUP_MAX; n++)
	{
		this->m_ChangeGroup[n].iMaxExcOption = 3;

		for (int i = 0; i < 2; i++)
		{
			this->m_ChangeGroup[n].vtOption[i].clear();
			this->m_ChangeGroup[n].vtBonus[i].clear();
		}
	}

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("Error loading %s file (%s)", szFile, res.description());
		return false;
	}

	pugi::xml_node main = file.child("MasteryItemChangeOption");
	char szTemp[32];

	for (int n = 0; n < MASTERY_GROUP_MAX; n++)
	{
		pugi::xml_node group = main.child(s_MasteryGroupNodes[n]);
		MASTERY_CHANGE_GROUP * lpGroup = &this->m_ChangeGroup[n];
		int iMax = (n == MASTERY_GROUP_ARMOR) ? MASTERY_CHANGE_ARMOR_COUNT : MASTERY_CHANGE_COUNT;

		// dump 14044C730: Armors has no MaxExcOption (it uses the set option); the RuneWizardShields value is stored in the LancerShields
		// slot (+0x46B0, read after it) and RuneWizardShields keeps its 3
		if (n == MASTERY_GROUP_RUNEWIZARD_SHIELD)
		{
			this->m_ChangeGroup[MASTERY_GROUP_LANCER_SHIELD].iMaxExcOption = group.attribute("MaxExcOption").as_int(0);
		}
		else if (n != MASTERY_GROUP_ARMOR)
		{
			lpGroup->iMaxExcOption = group.attribute("MaxExcOption").as_int(0);
		}

		for (int i = 0; i < 2; i++)
		{
			const char * szNode = (i == 0) ? "CommonItem" : "PeriodItem";

			for (pugi::xml_node option = group.child("OptionRand").child(szNode).child("Option"); option && (int)lpGroup->vtOption[i].size() < iMax; option = option.next_sibling())
			{
				MASTERY_CHANGE_OPTION Option;

				for (int e = 0; e < 9; e++)
				{
					sprintf(szTemp, "Exc%d", e + 1);
					Option.btExc[e] = option.attribute(szTemp).as_int(-1);
				}

				Option.btSet = (n == MASTERY_GROUP_ARMOR) ? option.attribute("Set").as_int(-1) : 0xFF;
				Option.btLuck = option.attribute("Luck").as_int(-1);
				Option.btBonusOption = option.attribute("MasteryBonusOption").as_int(-1);
				Option.iRate = option.attribute("Rate").as_int(0);
				lpGroup->vtOption[i].push_back(Option);
			}

			for (pugi::xml_node option = group.child("BonusOptionRand").child(szNode).child("Option"); option && (int)lpGroup->vtBonus[i].size() < iMax; option = option.next_sibling())
			{
				MASTERY_CHANGE_BONUS Bonus;
				Bonus.btBonusOption = option.attribute("MasteryBonus").as_int(-1);
				Bonus.iRate = option.attribute("Rate").as_int(0);
				lpGroup->vtBonus[i].push_back(Bonus);
			}
		}
	}

	return true;
}

bool CMasteryItem::IsMasteryItem(int iType)
{
	LPITEM_ATTRIBUTE lpAttr = GetItemAttr(iType);

	if (lpAttr == NULL)
	{
		return false;
	}

	switch (lpAttr->ItemKindA)
	{
		case ITEM_KIND_A_MASTERY_WEAPON:
		case ITEM_KIND_A_MASTERY_ARMOR:
		case ITEM_KIND_A_MASTERY_SHIELD:
		case ITEM_KIND_A_MASTERY_FAIRY_SHIELD:
		case ITEM_KIND_A_MASTERY_LANCER_SHIELD:
		case ITEM_KIND_A_MASTERY_RUNEWIZARD_SHIELD:
			return true;
	}

	return false;
}

MASTERY_BONUS_OPTION_INFO * CMasteryItem::GetBonusOption(int iType, int iIndex)
{
	int iKindA = ItemAttribute[iType].ItemKindA;

	for (int i = 0; i < MASTERY_BONUS_OPTION_COUNT; i++)
	{
		if (this->m_BonusOption[i].iIndex != iIndex)
		{
			continue;
		}

		for (int k = 0; k < MASTERY_BONUS_KIND_COUNT; k++)
		{
			if (this->m_BonusOption[i].iKindA[k] == iKindA)
			{
				return &this->m_BonusOption[i];
			}
		}
	}

	return NULL;
}

// dump 14044C010 / 14044C180: bStat = the all stats pass, else the damage decrease
void CMasteryItem::CalcBonusOption(OBJECTSTRUCT * lpObj, bool bStat)
{
	if (lpObj->Type != OBJ_USER)
	{
		return;
	}

	for (int i = 0; i < INVETORY_WEAR_SIZE; i++)
	{
		CItem * lpItem = &lpObj->pInventory[i];

		if (lpItem->IsItem() == FALSE || this->IsMasteryItem(lpItem->m_Type) == false || lpItem->m_IsValidItem == false ||
			lpItem->m_SocketOption[MASTERY_SOCKET_BONUS_OPTION] == 0xFF)
		{
			continue;
		}

		MASTERY_BONUS_OPTION_INFO * lpOption = this->GetBonusOption(lpItem->m_Type, lpItem->m_SocketOption[MASTERY_SOCKET_BONUS_OPTION]);

		if (lpOption == NULL)
		{
			continue;
		}

		if (bStat == true && lpOption->iNumber == MASTERY_BONUS_ALL_STATS)
		{
			EnterCriticalSection(&lpObj->m_PlayerData->AgiCheckCriti);
			lpObj->m_PlayerData->AgilityCheckDelay = GetTickCount();
			lpObj->AddDexterity += lpOption->iValue;
			LeaveCriticalSection(&lpObj->m_PlayerData->AgiCheckCriti);
			lpObj->AddStrength += lpOption->iValue;
			lpObj->AddVitality += lpOption->iValue;
			lpObj->AddEnergy += lpOption->iValue;

			if (lpObj->Class == CLASS_DARKLORD)
			{
				lpObj->AddLeadership += lpOption->iValue;
			}
		}
		else if (bStat == false && lpOption->iNumber == MASTERY_BONUS_DAMAGE_DECREASE)
		{
			lpObj->m_iDamageDecrease += lpOption->iValue;
		}
	}
}

int CMasteryItem::GetChangeGroup(int iType)
{
	int iKindA = ItemAttribute[iType].ItemKindA;
	int iKindB = ItemAttribute[iType].ItemKindB;

	if ((iKindA == ITEM_KIND_A_MASTERY_ARMOR || iKindA == ITEM_KIND_A_MASTERY_SHIELD) && iKindB != ITEM_KIND_B_SHIELD)
	{
		return MASTERY_GROUP_ARMOR;
	}

	switch (iKindA)
	{
		case ITEM_KIND_A_MASTERY_FAIRY_SHIELD: return MASTERY_GROUP_FAIRY_SHIELD;
		case ITEM_KIND_A_MASTERY_LANCER_SHIELD: return MASTERY_GROUP_LANCER_SHIELD;
		case ITEM_KIND_A_MASTERY_RUNEWIZARD_SHIELD: return MASTERY_GROUP_RUNEWIZARD_SHIELD;
		case ITEM_KIND_A_MASTERY_WEAPON: return MASTERY_GROUP_WEAPON;
	}

	if (iKindB == ITEM_KIND_B_SHIELD)
	{
		return MASTERY_GROUP_SHIELD;
	}

	return -1;
}

int CMasteryItem::GetExcOptionCount(CItem * lpItem)
{
	int iCount = 0;

	for (int i = 0; i < 6; i++)
	{
		if ((lpItem->m_NewOption & (1 << i)) != 0)
		{
			iCount++;
		}
	}

	for (int i = 0; i < 3; i++)
	{
		if (lpItem->m_SocketOption[i] != 0xFF)
		{
			iCount++;
		}
	}

	return iCount;
}

// dump 1404503A0: luck and all stats +15 (armors) or MaxExcOption excellent options
bool CMasteryItem::IsMaxOption(CItem * lpItem, int iGroup)
{
	if (lpItem->m_Option2 != 1)
	{
		return false;
	}

	if (iGroup == MASTERY_GROUP_ARMOR)
	{
		return lpItem->IsSetItem() != 0 && (lpItem->m_SetOption & 8) != 0;
	}

	return this->GetExcOptionCount(lpItem) >= this->m_ChangeGroup[iGroup].iMaxExcOption;
}

// dump 140450860 (after the legendary items, CGUseItemRecv 14,345 / 14,420)
bool CMasteryItem::UseMysteriousStone(OBJECTSTRUCT * lpObj, int iStonePos, int iTargetPos)
{
	if (iStonePos < 0 || iStonePos >= MAIN_INVENTORY_SIZE || iTargetPos < 0 || iTargetPos >= MAIN_INVENTORY_SIZE)
	{
		return false;
	}

	CItem * lpItem = &lpObj->pInventory[iTargetPos];

	if (lpObj->pInventory[iStonePos].IsItem() == FALSE || lpItem->IsItem() == FALSE)
	{
		return false;
	}

	int iGroup = this->GetChangeGroup(lpItem->m_Type);

	if (iGroup == -1)
	{
		return false;
	}

	if ((iGroup == MASTERY_GROUP_ARMOR && lpItem->IsSetItem() == 0) || (iGroup != MASTERY_GROUP_ARMOR && lpItem->IsExtItem() == FALSE))	// dump 14044F7F0
	{
		return false;
	}

	int iPeriod = (lpItem->m_PeriodItemOption & 1) != 0 ? 1 : 0;
	BYTE btBonus = lpItem->m_SocketOption[MASTERY_SOCKET_BONUS_OPTION];

	if (this->IsMaxOption(lpItem, iGroup) == true)
	{
		if (btBonus == 3 && this->GetBonusOption(lpItem->m_Type, btBonus) != NULL)	// dump 140450800
		{
			GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID, 696), lpObj->m_Index, 1);
			return false;
		}

		std::vector<MASTERY_CHANGE_BONUS> & vtBonus = this->m_ChangeGroup[iGroup].vtBonus[iPeriod];
		int iRand = (int)(GetLargeRand() % 1000000) + 1;
		int iSum = 0;

		for (size_t i = 0; i < vtBonus.size(); i++)
		{
			iSum += vtBonus[i].iRate;

			if (iRand <= iSum)
			{
				g_Log.Add("[MasteryItemChangeOption] [%s][%s] pos: %d, nType: %d, Sn: %I64d, Old BonusOption [%d], New BonusOption [%d] ",
					lpObj->AccountID, lpObj->Name, iTargetPos, lpItem->m_Type, lpItem->m_Number, btBonus, (char)vtBonus[i].btBonusOption);
				lpItem->m_SocketOption[MASTERY_SOCKET_BONUS_OPTION] = vtBonus[i].btBonusOption;
				return true;
			}
		}

		g_Log.Add("[MasteryItemChangeOption] getMasteryItemChangeBonusOption Fail [%s] [%s]", lpObj->AccountID, lpObj->Name);
		return false;
	}

	std::vector<MASTERY_CHANGE_OPTION> & vtOption = this->m_ChangeGroup[iGroup].vtOption[iPeriod];
	MASTERY_CHANGE_OPTION * lpOption = NULL;
	int iRand = (int)(GetLargeRand() % 1000000) + 1;
	int iSum = 0;

	for (size_t i = 0; i < vtOption.size(); i++)
	{
		iSum += vtOption[i].iRate;

		if (iRand <= iSum)
		{
			lpOption = &vtOption[i];
			break;
		}
	}

	BYTE btSetOption = lpItem->m_SetOption;

	if (lpOption != NULL && iGroup == MASTERY_GROUP_ARMOR)
	{
		if (lpOption->btSet != 1 && lpOption->btSet != 2)
		{
			g_Log.Add("[MasteryItemChangeOption][getMasteryItemChangeOption] error can not find set option");
			lpOption = NULL;
		}
		else
		{
			btSetOption = (lpItem->m_SetOption & 0x33) | (lpOption->btSet == 1 ? 4 : 8);
		}
	}

	if (lpOption == NULL)
	{
		g_Log.Add("[MasteryItemChangeOption] getMasteryItemChangeOption Fail [%s] [%s]", lpObj->AccountID, lpObj->Name);
		return false;
	}

	g_Log.Add("[MasteryItemChangeOption] [%s][%s] pos: %d, nType: %d, Sn: %I64d, Old [%d] [%d] [%d], New [%d] [%d] [%d]",
		lpObj->AccountID, lpObj->Name, iTargetPos, lpItem->m_Type, lpItem->m_Number, lpItem->m_SetOption, lpItem->m_NewOption, lpItem->m_Option2,
		btSetOption, lpOption->btExc[0], lpOption->btLuck);

	int iSlot = 0;

	lpItem->m_SetOption = btSetOption;
	lpItem->m_NewOption = 0;
	memset(lpItem->m_SocketOption, 0xFF, 5);

	for (int i = 0; i < 9; i++)
	{
		BYTE btExc = lpOption->btExc[i];

		if (btExc == 0xFF)
		{
			continue;
		}

		if (btExc < 6)
		{
			lpItem->m_NewOption |= 1 << (5 - btExc);
		}
		else if (iSlot < 5)
		{
			lpItem->m_SocketOption[iSlot++] = btExc;
		}
		else
		{
			g_Log.Add("[MasteryItemChangeOption] error m_SocketOption over SlotCount [%s] [%s] SlotCount %d", lpObj->AccountID, lpObj->Name, iSlot);
			break;
		}
	}

	lpItem->m_Option2 = lpOption->btLuck;
	lpItem->m_SocketOption[MASTERY_SOCKET_BONUS_OPTION] = lpOption->btBonusOption;
	return true;
}
