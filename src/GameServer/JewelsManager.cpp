//////////////////////////////////////////////////////////////////////
// JewelsManager.cpp
#include "stdafx.h"
#include "ItemUpgradeRestriction.h"
#include "JewelsManager.h"
#include "ItemRestriction.h"
#include "LegendaryItem.h"
#include "user.h"
#include "zzzitem.h"
#include "TLog.h"
#include "configread.h"
#include "IniReader.h"
#include "ItemOptionTypeMng.h"
#include "ItemSocketOptionSystem.h"
#include "PentagramSystem.h"
#include "LuckyItemManager.h"
#include "SetItemOption.h"
#include "StaticOptionSystem.h"

CJewelsManager g_JewelsManager;

CJewelsManager::CJewelsManager()
{
	this->m_bEnabled = false;
}

CJewelsManager::~CJewelsManager()
{
}

void CJewelsManager::ReadKindList(std::vector<int> & vtKind, const std::string & szList)
{
	vtKind.clear();

	char szTemp[512];
	strncpy(szTemp, szList.c_str(), sizeof(szTemp) - 1);
	szTemp[sizeof(szTemp) - 1] = 0;

	char * szToken = strtok(szTemp, ", ");

	while (szToken != NULL && vtKind.size() < 50)
	{
		vtKind.push_back(atoi(szToken));
		szToken = strtok(NULL, ", ");
	}
}

void CJewelsManager::Load(LPSTR szFile)
{
	static char * s_szExcKey[JEWEL_EXC_TARGET_COUNT] =
	{
		"RegularItem", "RegularSetItem", "ExcRegularItem", "ExcRegularSetItem", "MasteryItem", "MasterySetItem", "ExcMasteryItem",
		"ExcMasterySetItem", "LegendaryItem", "LegendarySetItem", "LegendaryWeaponItem", "LegendaryShieldItem", "ExcLegendaryItem",
		"ExcLegendarySetItem",
	};
	static const int s_iExcDefault[JEWEL_EXC_TARGET_COUNT] = { 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0 };

	CIniReader Read(szFile);

	this->m_bEnabled = Read.ReadInt("Jewels", "Enabled", 0) == 1;

	for (int i = 0; i < JEWEL_EXC_TARGET_COUNT; i++)
	{
		this->m_bAllowExc[i] = Read.ReadInt("Jewels", s_szExcKey[i], s_iExcDefault[i]) == 1;
	}

	this->m_bAllowBoundItem = Read.ReadInt("Jewels", "AllowEnchantBoundItemByJewels", 0) == 1;
	this->m_bAllowEventWings = Read.ReadInt("Jewels", "AllowEnchantEventWings", 0) == 1;
	this->m_iDarkBlessRate = Read.ReadInt("Jewels", "DarkBless_Rate", 100);
	this->m_iDarkBlessMaxLevel = Read.ReadInt("Jewels", "DarkBless_UpgradeItemMaxLevel", 5);
	this->m_iDarkBlessToLevel = Read.ReadInt("Jewels", "DarkBless_UpgradeToLevel", 6);
	this->m_iDarkSoulRate = Read.ReadInt("Jewels", "DarkSoul_Rate", 100);
	this->m_iDarkSoulMaxLevel = Read.ReadInt("Jewels", "DarkSoul_UpgradeItemMaxLevel", 8);
	this->m_iDarkSoulToLevel = Read.ReadInt("Jewels", "DarkSoul_UpgradeToLevel", 9);
	this->m_iDarkLifeRate = Read.ReadInt("Jewels", "DarkLife_Rate", 100);
	this->m_iDarkLifeOptLevel = Read.ReadInt("Jewels", "DarkLife_UpgradeOptLevel", 7);
	this->m_iExcessRate = Read.ReadInt("Jewels", "Excess_Rate", 100);
	this->m_iExcessRegularCount = Read.ReadInt("Jewels", "Excess_Regular_OptCount", 3);	// emulated ReadConfig defaults
	this->m_iExcessMasteryCount = Read.ReadInt("Jewels", "Excess_Mastery_OptCount", 3);
	this->m_iExcessLegendarySetCount = Read.ReadInt("Jewels", "Excess_LegendarySetItem_OptCount", 3);
	this->m_iExcessLegendaryWeaponCount = Read.ReadInt("Jewels", "Excess_LegendaryWeapon_OptCount", 3);
	this->m_iLuckRate = Read.ReadInt("Jewels", "Luck_Rate", 100);
	this->ReadKindList(this->m_vtLuckKindA, Read.ReadString("Jewels", "Luck_AllowKindA", "-1"));
	this->ReadKindList(this->m_vtLuckKindB, Read.ReadString("Jewels", "Luck_AllowKindB", "-1"));
	this->m_iScienceRate = Read.ReadInt("Jewels", "Science_Rate", 100);
	this->m_iKundunRate = Read.ReadInt("Jewels", "Kundun_Rate", 100);
	this->m_iKondarRate = Read.ReadInt("Jewels", "Kondar_Rate", 100);
	this->m_iWisdomRate = Read.ReadInt("Jewels", "Wisdom_Rate", 100);
	this->m_iKondarSetAddStatUpgradeRate = Read.ReadInt("Jewels", "Kondar_SetAddStatUpgradeRate", 0);	// emulated ReadConfig
	this->m_iExcMaxOpt = Read.ReadInt("Jewels", "Exc_MaxOpt", 9);
	this->m_iExcRate = Read.ReadInt("Jewels", "Exc_Rate", 100);
	this->m_bExcJewelOnlyOnExcItem = Read.ReadInt("Jewels", "ExcJewelOnlyOnExcItem", 0) == 1;

	if (this->m_iDarkLifeOptLevel < 1) this->m_iDarkLifeOptLevel = 1;
	if (this->m_iDarkLifeOptLevel > 7) this->m_iDarkLifeOptLevel = 7;

	g_Log.Add("[JewelsManager] Loaded, enabled: %d", this->m_bEnabled);
}

bool CJewelsManager::IsAllowedKind(std::vector<int> & vtKind, int iKind)
{
	for (std::vector<int>::iterator it = vtKind.begin(); it != vtKind.end(); it++)
	{
		if (*it == -1 || *it == iKind)
		{
			return true;
		}
	}

	return false;
}

// dump 1404EA140: socket, pentagram and errtel items, items without options in ItemList, 2.5 and 4th wings are refused (541);
// the item group (regular / mastery KindA 14,15,18,27,33,55 / legendary armor 46, legendary weapons and shields when ancient),
// excellent and ancient pick the JewelsManager.ini key (684); then the item must have room for one more option (684)
int CJewelsManager::CheckExcJewelTarget(LPOBJ lpObj, CItem * lpItem, bool bExcess)
{
	LPITEM_ATTRIBUTE lpAttr = GetItemAttr(lpItem->m_Type);

	if (lpAttr == NULL || g_SocketOptionSystem.IsEnableSocketItem(lpItem) == true || g_PentagramSystem.IsKindPentagram(lpItem->m_Type) == true ||
		g_PentagramSystem.IsPentagramJewel(lpItem->m_Type) == true || lpAttr->OptionFlag == 0 || lpAttr->ItemKindB == ITEM_KIND_B_WING_2_5 ||
		lpAttr->ItemKindB == ITEM_KIND_B_WING_4TH)
	{
		return 541;
	}

	int iKindA = lpAttr->ItemKindA;
	bool bExc = lpItem->IsExtItem() != FALSE;
	bool bSet = lpItem->IsSetItem() != FALSE;

	if (bExcess == true && bExc == false && this->m_bExcJewelOnlyOnExcItem == true)	// dump 1404EA896: [Jewels] ExcJewelOnlyOnExcItem
	{
		return 684;
	}
	bool bMastery = iKindA == ITEM_KIND_A_MASTERY_WEAPON || iKindA == ITEM_KIND_A_MASTERY_ARMOR || iKindA == ITEM_KIND_A_MASTERY_SHIELD ||
		iKindA == ITEM_KIND_A_MASTERY_FAIRY_SHIELD || iKindA == ITEM_KIND_A_MASTERY_LANCER_SHIELD || iKindA == ITEM_KIND_A_MASTERY_RUNEWIZARD_SHIELD;
	bool bLegendaryArmor = iKindA == ITEM_KIND_A_LEGENDARY_ARMOR;
	int iTarget;

	if (bSet == true && iKindA == ITEM_KIND_A_LEGENDARY_WEAPON)	// 1406BDF90
	{
		iTarget = JEWEL_EXC_LEGENDARY_WEAPON;
	}
	else if (bSet == true && g_LegendaryItem.IsLegendaryWeapon(lpItem->m_Type) == true)	// 1406BDFB0: the shields
	{
		iTarget = JEWEL_EXC_LEGENDARY_SHIELD;
	}
	else if (bLegendaryArmor == true)
	{
		iTarget = bExc ? (bSet ? JEWEL_EXC_EXC_LEGENDARY_SET : JEWEL_EXC_EXC_LEGENDARY) : (bSet ? JEWEL_EXC_LEGENDARY_SET : JEWEL_EXC_LEGENDARY);
	}
	else if (bMastery == true)
	{
		iTarget = bExc ? (bSet ? JEWEL_EXC_EXC_MASTERY_SET : JEWEL_EXC_EXC_MASTERY) : (bSet ? JEWEL_EXC_MASTERY_SET : JEWEL_EXC_MASTERY);
	}
	else
	{
		iTarget = bExc ? (bSet ? JEWEL_EXC_EXC_REGULAR_SET : JEWEL_EXC_EXC_REGULAR) : (bSet ? JEWEL_EXC_REGULAR_SET : JEWEL_EXC_REGULAR);
	}

	if (this->m_bAllowExc[iTarget] == false)
	{
		return 684;
	}

	int iCount;
	int iMaxCount;

	if (g_LegendaryItem.IsLegendaryWeapon(lpItem->m_Type) == true)
	{
		iCount = g_LegendaryItem.GetWeaponOptionMatchCount(lpItem);	// 1400B3050
		iMaxCount = 3;
	}
	else
	{
		iMaxCount = (iKindA == ITEM_KIND_A_WING) ? g_ItemOptionTypeMng.GetWingExcOptionMaxCount(lpItem->m_Type) : g_ItemOptionTypeMng.GetExcOptionMaxCount(lpItem->m_Type);
		iCount = GetItemExcellentOptionCount(lpItem);	// 1406BD840
	}

	if (iMaxCount == 0 || iCount >= iMaxCount || iCount >= MAX_EXCELLENT_OPTION_COUNT || iCount >= this->m_iExcMaxOpt)	// [Jewels] Exc_MaxOpt
	{
		return 684;
	}

	return 0;
}

// dump 1404EA140 case 0x29F7: a new set of options, Excess_*_OptCount of them; an ancient legendary weapon gets its weapon
// options (a non-ancient one is made ancient first)
void CJewelsManager::UseExcess(CItem * lpItem)
{
	int iKindA = ItemAttribute[lpItem->m_Type].ItemKindA;

	lpItem->m_NewOption = 0;

	if (iKindA == ITEM_KIND_A_WING)
	{
		g_ItemOptionTypeMng.MakeWingExcOptionCount(lpItem->m_Type, this->m_iExcessRegularCount, lpItem->m_NewOption, lpItem->m_SocketOption);	// 1404E0300
	}
	else if (g_LegendaryItem.IsLegendaryWeapon(lpItem->m_Type) == true)
	{
		if (lpItem->IsSetItem() == FALSE)
		{
			lpItem->m_SetOption = gSetItemOption.GenSetOption(lpItem->m_Type);	// 140637FE0
		}

		g_LegendaryItem.MakeRandomWeaponOption(lpItem->m_Type, lpItem->m_SocketOption, this->m_iExcessLegendaryWeaponCount);	// 1400B3980
	}
	else
	{
		int iCount = this->m_iExcessRegularCount;

		if (iKindA == ITEM_KIND_A_LEGENDARY_ARMOR)
		{
			iCount = this->m_iExcessLegendarySetCount;
		}
		else if (iKindA == ITEM_KIND_A_MASTERY_WEAPON || iKindA == ITEM_KIND_A_MASTERY_ARMOR || iKindA == ITEM_KIND_A_MASTERY_SHIELD ||
			iKindA == ITEM_KIND_A_MASTERY_FAIRY_SHIELD || iKindA == ITEM_KIND_A_MASTERY_LANCER_SHIELD || iKindA == ITEM_KIND_A_MASTERY_RUNEWIZARD_SHIELD)
		{
			iCount = this->m_iExcessMasteryCount;
		}

		memset(lpItem->m_SocketOption, 0xFF, MAX_EXCELLENT_SOCKET_SLOT);
		g_ItemOptionTypeMng.MakeExcOptionCount(lpItem->m_Type, iCount, lpItem->m_NewOption, lpItem->m_SocketOption);	// 1404DF550
	}
}

// dump 1404EA140 case 0x29FB: every option (wings keep theirs and get the missing ones, the others are rolled again with up
// to 3 socket options); an ancient legendary weapon gets both weapon options (a non-ancient one is made ancient first)
void CJewelsManager::UseKondar(CItem * lpItem)
{
	LPITEM_ATTRIBUTE lpAttr = &ItemAttribute[lpItem->m_Type];

	if (g_LegendaryItem.IsLegendaryWeapon(lpItem->m_Type) == true)
	{
		if (lpItem->IsSetItem() == FALSE)
		{
			lpItem->m_SetOption = gSetItemOption.GenSetOption(lpItem->m_Type);
		}

		g_LegendaryItem.MakeRandomWeaponOption(lpItem->m_Type, lpItem->m_SocketOption, 3);
	}
	else if (lpAttr->ItemKindA == ITEM_KIND_A_WING)
	{
		g_ItemOptionTypeMng.MakeFullWingExcOption(lpItem->m_Type, lpItem->m_NewOption, lpItem->m_SocketOption);	// 1404DFC90
	}
	else
	{
		lpItem->m_NewOption = 0;

		if (lpAttr->ItemCategory != ITEMTYPE_SOCKET)
		{
			memset(lpItem->m_SocketOption, 0xFF, MAX_EXCELLENT_SOCKET_SLOT);
		}

		g_ItemOptionTypeMng.MakeFullExcOption(lpItem->m_Type, lpItem->m_NewOption, lpItem->m_SocketOption);	// 1404DF8F0

		// dump 1404EB299: [Jewels] Kondar_SetAddStatUpgradeRate, the +5 ancient stat (bit 2) becomes +10 (bit 3)
		if (this->m_iKondarSetAddStatUpgradeRate > 0 && (rand() % 100) + 1 <= this->m_iKondarSetAddStatUpgradeRate && (lpItem->m_SetOption & 4) != 0)
		{
			lpItem->m_SetOption = (lpItem->m_SetOption & 0xF3) | 8;
		}
	}
}

int CJewelsManager::UseJewel(LPOBJ lpObj, int source, int target)
{
	if (source < 0 || source > MAIN_INVENTORY_SIZE - 1 || target < 0 || target > MAIN_INVENTORY_SIZE - 1)
	{
		return JEWEL_USE_INVALID;
	}

	CItem * lpJewel = &lpObj->pInventory[source];
	CItem * lpItem = &lpObj->pInventory[target];

	if (lpJewel->IsItem() == FALSE || lpItem->IsItem() == FALSE || this->IsCustomJewel(lpJewel->m_Type) == false)
	{
		return JEWEL_USE_INVALID;
	}

	// dump 1404EA203: 14069D720 with the set flag, the jewel and AllowEnchantEventWings (14135D67F); the event wings check is the
	// ItemKindB 60 / 62 one of 14069D720 (12,266 / 12,267), 12,268 is a 3rd wing (KindB 25) and takes the jewels
	if (IsNotApplyJewelToItems(lpItem->m_Type, lpItem->IsSetItem(), lpJewel->m_Type, this->m_bAllowEventWings) == TRUE || lpItem->m_Type >= ITEMGET(13,0) || lpItem->IsPeriodItem() == TRUE)
	{
		return JEWEL_USE_INVALID;
	}

	if (this->m_bAllowBoundItem == false && strncmp(ItemAttribute[lpItem->m_Type].Name, "[Bound]", 7) == 0)
	{
		return JEWEL_USE_INVALID;
	}

	if (g_LuckyItemManager.IsLuckyItemEquipment(lpItem->m_Type) != FALSE && g_ConfigRead.data.common.AllowCustomJewelOnLuckyItem == false)	// 140502BD0
	{
		return JEWEL_USE_INVALID;
	}

	if (g_ItemRestriction.IsBlocked(lpObj, lpItem, g_ItemRestriction.m_bAllowUseJewel) == true)	// dump 1404EA140
	{
		return JEWEL_USE_INVALID;
	}

	if (g_ItemUpgradeRestriction.IsAllowed(lpItem->m_Type, ITEM_UPGRADE_CUSTOM_JEWEL) == false)	// dump 1404EA140
	{
		MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID,863));
		return JEWEL_USE_INVALID;
	}

	int iRate = 0;
	LPITEM_ATTRIBUTE lpAttr = &ItemAttribute[lpItem->m_Type];
	bool bPentagram = g_PentagramSystem.IsKindPentagram(lpItem->m_Type) == true || g_PentagramSystem.IsPentagramJewel(lpItem->m_Type) == true;

	switch (lpJewel->m_Type)
	{
		case JEWEL_OF_DARK_BLESS:
			if (lpItem->m_Level > this->m_iDarkBlessMaxLevel) return JEWEL_USE_INVALID;
			iRate = this->m_iDarkBlessRate;
			break;
		case JEWEL_OF_DARK_SOUL:
			if (lpItem->m_Level > this->m_iDarkSoulMaxLevel) return JEWEL_USE_INVALID;
			iRate = this->m_iDarkSoulRate;
			break;
		case JEWEL_OF_KUNDUN:
			if ((g_LegendaryItem.IsLegendaryItem(lpItem->m_Type) == true && lpItem->IsSetItem() != FALSE) || lpItem->m_Level >= 15) return JEWEL_USE_INVALID;	// 1406BE010
			iRate = this->m_iKundunRate;
			break;
		case JEWEL_OF_DARK_LIFE:
			if (bPentagram == true || lpItem->m_Option3 >= 7 || this->m_iDarkLifeOptLevel > (g_ConfigRead.data.common.Is28Opt == true ? 7 : 4) ||
				lpItem->m_Option3 >= this->m_iDarkLifeOptLevel) return JEWEL_USE_INVALID;	// 1404EBA30
			iRate = this->m_iDarkLifeRate;
			break;
		case JEWEL_OF_EXCESS:
		case JEWEL_OF_KONDAR:
		{
			int iText = this->CheckExcJewelTarget(lpObj, lpItem, lpJewel->m_Type == JEWEL_OF_EXCESS);

			if (iText != 0)
			{
				MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID, iText));
				return JEWEL_USE_INVALID;
			}

			iRate = (lpJewel->m_Type == JEWEL_OF_EXCESS) ? this->m_iExcessRate : this->m_iKondarRate;
			break;
		}
		case JEWEL_OF_LUCK:
			if (lpItem->m_Option2 != 0 || lpAttr->OptionFlag != 1 || bPentagram == true || this->IsAllowedKind(this->m_vtLuckKindA, lpAttr->ItemKindA) == false ||
				this->IsAllowedKind(this->m_vtLuckKindB, lpAttr->ItemKindB) == false)
			{
				MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID,850));
				return JEWEL_USE_INVALID;
			}
			iRate = this->m_iLuckRate;
			break;
		case JEWEL_OF_SCIENCE:
			if (lpAttr->ItemKindA == ITEM_KIND_A_WING || bPentagram == true || lpItem->m_Option1 != 0 || lpAttr->SkillType == 0) return JEWEL_USE_INVALID;
			iRate = this->m_iScienceRate;
			break;
		case JEWEL_OF_WISDOM:
			if (g_SocketOptionSystem.IsEnableSocketItem(lpItem) == false || GetItemSocketSlotCount(lpItem) >= MAX_SOCKET_OPTION)	// 1404E4AF0
			{
				MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID,542));
				return JEWEL_USE_INVALID;
			}
			iRate = this->m_iWisdomRate;
			break;
		default:
			return JEWEL_USE_INVALID;
	}

	g_Log.Add("[JewelsManager] [%s][%s] Jewel %d on (%s) serial:(%I64d) level:%d option:%d exc:%d",
		lpObj->AccountID, lpObj->Name, lpJewel->m_Type, lpItem->GetName(), lpItem->m_Number, lpItem->m_Level, lpItem->m_Option3, lpItem->m_NewOption);

	if (rand() % 100 >= iRate)
	{
		g_Log.Add("[JewelsManager] [%s][%s] Jewel %d failed", lpObj->AccountID, lpObj->Name, lpJewel->m_Type);

		if (lpJewel->m_Type == JEWEL_OF_LUCK)
		{
			MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID,849));
		}

		return JEWEL_USE_FAIL;
	}

	switch (lpJewel->m_Type)
	{
		case JEWEL_OF_DARK_BLESS:	lpItem->m_Level = this->m_iDarkBlessToLevel; break;
		case JEWEL_OF_DARK_SOUL:	lpItem->m_Level = this->m_iDarkSoulToLevel; break;
		case JEWEL_OF_KUNDUN:		lpItem->m_Level = 15; break;
		case JEWEL_OF_DARK_LIFE:	lpItem->m_Option3 = this->m_iDarkLifeOptLevel; break;
		case JEWEL_OF_EXCESS:		this->UseExcess(lpItem); break;
		case JEWEL_OF_KONDAR:		this->UseKondar(lpItem); break;
		case JEWEL_OF_LUCK:			lpItem->m_Option2 = 1; break;
		case JEWEL_OF_SCIENCE:		lpItem->m_Option1 = 1; break;
		case JEWEL_OF_WISDOM:		lpItem->m_SocketOption[GetItemSocketSlotCount(lpItem)] = 0xFE; break;	// the next slot
	}

	float fDurability = ItemGetDurability(lpItem->m_Type, lpItem->m_Level, lpItem->IsExtItem(), lpItem->IsSetItem());

	if (lpItem->m_BaseDurability > 0.0f)
	{
		lpItem->m_Durability = fDurability * lpItem->m_Durability / lpItem->m_BaseDurability;
	}

	lpItem->Convert(lpItem->m_Type, lpItem->m_Option1, lpItem->m_Option2, lpItem->m_Option3, lpItem->m_NewOption,
		lpItem->m_SetOption, lpItem->m_ItemOptionEx, lpItem->m_SocketOption, lpItem->m_BonusSocketOption, 0, CURRENT_DB_VERSION);

	gObjMakePreviewCharSet(lpObj->m_Index);

	g_Log.Add("[JewelsManager] [%s][%s] Jewel %d success: (%s) level:%d option:%d exc:%d",
		lpObj->AccountID, lpObj->Name, lpJewel->m_Type, lpItem->GetName(), lpItem->m_Level, lpItem->m_Option3, lpItem->m_NewOption);

	return JEWEL_USE_SUCCESS;
}
