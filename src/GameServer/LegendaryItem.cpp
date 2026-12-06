//////////////////////////////////////////////////////////////////////
// LegendaryItem.cpp
#include "stdafx.h"
#include "LegendaryItem.h"
#include "user.h"
#include "configread.h"
#include "FormulaData.h"
#include "TLog.h"
#include "LargeRand.h"
#include "protocol.h"
#include "GameMain.h"
#include "winutil.h"
#include "Lang.h"
#include "DevilSquareNormal.h"

CLegendaryItem g_LegendaryItem;

static const char * s_GroupNodes[LEGENDARY_GROUP_MAX] = { "Armors", "Shields", "FairyShields", "LancerShields", "RuneWizardShields", "Weapons" };
static const char * s_TableNodes[LEGENDARY_TABLE_MAX] = { "Weapon", "Shield", "FairyShield", "LancerShield" };

static int LegendaryRand(int iMax)	// 1 .. iMax (dump 1406AFB90)
{
	return (int)(GetLargeRand() % iMax) + 1;
}

CLegendaryItem::CLegendaryItem()
{
	memset(this->m_ArmorBonus, -1, sizeof(this->m_ArmorBonus));
	memset(this->m_WeaponBonus, -1, sizeof(this->m_WeaponBonus));
	memset(this->m_SetType, -1, sizeof(this->m_SetType));
	this->m_iSetTypeCount = 0;

	for (int i = 0; i < LEGENDARY_TABLE_MAX; i++)
	{
		for (int j = 0; j < LEGENDARY_WEAPON_OPTION_COUNT; j++)
		{
			memset(&this->m_WeaponOption[i][j], 0, sizeof(LEGENDARY_WEAPON_OPTION));
			this->m_WeaponOption[i][j].btNumber = LEGENDARY_WEAPON_OPTION_EMPTY;
			this->m_WeaponOption[i][j].iFormulaID = -1;
		}
	}
}

CLegendaryItem::~CLegendaryItem()
{
}

void CLegendaryItem::Load()
{
	this->LoadBonusOption(g_ConfigRead.GetPath("\\Items\\Legendary\\LegendaryItemBonusOption.xml"));
	this->LoadWeaponOption(g_ConfigRead.GetPath("\\Items\\Legendary\\LegendaryWeaponSetOption.xml"));
	this->LoadSetType(g_ConfigRead.GetPath("\\Items\\Legendary\\LegendaryItemSetType.xml"));

	// Common.ini [MiscEvents] UseMysteriousStoneEventRate (dump byte_14135D45C)
	bool bEvent = GetPrivateProfileInt("MiscEvents", "UseMysteriousStoneEventRate", 0, g_ConfigRead.GetPath("Common.ini")) == 1;
	this->LoadChangeOption(g_ConfigRead.GetPath(bEvent == true ? "\\Items\\Legendary\\LegendaryItemChangeOption_Event.xml" : "\\Items\\Legendary\\LegendaryItemChangeOption_Regular.xml"));
}

// dump 1400AD1A0
bool CLegendaryItem::LoadBonusOption(const char * szFile)
{
	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("[LegendaryItemBonusOption] File %s load error (%s)", szFile, res.description());
		return false;
	}

	memset(this->m_ArmorBonus, -1, sizeof(this->m_ArmorBonus));
	memset(this->m_WeaponBonus, -1, sizeof(this->m_WeaponBonus));

	for (int i = 0; i < LEGENDARY_GROUP_MAX; i++)
	{
		this->m_vtBonusRate[i].clear();
	}

	pugi::xml_node main = file.child("LegendaryItemBonusOption");
	char szTemp[32];

	for (int n = 0; n < 2; n++)
	{
		LEGENDARY_BONUS_OPTION_SET * lpSet = (n == 0) ? this->m_WeaponBonus : this->m_ArmorBonus;
		int iCount = 0;

		for (pugi::xml_node set = main.child(n == 0 ? "WeaponOptionValue" : "ArmorOptionValue").child("OptionSet"); set && iCount < LEGENDARY_BONUS_SET_COUNT; set = set.next_sibling(), iCount++)
		{
			lpSet[iCount].iIndex = set.attribute("Index").as_int(-1);

			for (int i = 0; i < LEGENDARY_BONUS_OPTION_COUNT; i++)
			{
				sprintf(szTemp, "OptionNumber%d", i + 1);
				lpSet[iCount].iOptionNumber[i] = set.attribute(szTemp).as_int(-1);
				sprintf(szTemp, "FormulaID%d", i + 1);
				lpSet[iCount].iFormulaID[i] = set.attribute(szTemp).as_int(-1);
			}
		}
	}

	static const int s_RateGroups[5] = { LEGENDARY_GROUP_ARMOR, LEGENDARY_GROUP_SHIELD, LEGENDARY_GROUP_FAIRY_SHIELD, LEGENDARY_GROUP_LANCER_SHIELD, LEGENDARY_GROUP_WEAPON };
	static const char * s_RateNodes[5] = { "Armors", "Shields", "FairyShields", "LancerShields", "Weapons" };

	for (int n = 0; n < 5; n++)
	{
		for (pugi::xml_node option = main.child("OptionRate").child(s_RateNodes[n]).child("Option"); option; option = option.next_sibling())
		{
			if (this->m_vtBonusRate[s_RateGroups[n]].size() >= LEGENDARY_BONUS_RATE_COUNT)
			{
				break;
			}

			LEGENDARY_BONUS_OPTION_RATE Rate;
			Rate.iNumber = option.attribute("Number").as_int(-1);
			Rate.iIndex = option.attribute("Index").as_int(-1);
			Rate.iRate = option.attribute("Rate").as_int(0);
			this->m_vtBonusRate[s_RateGroups[n]].push_back(Rate);
		}
	}

	return true;
}

// dump 1400B24B0
bool CLegendaryItem::LoadWeaponOption(const char * szFile)
{
	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("[LegendaryWeaponSetOption] File %s load error (%s)", szFile, res.description());
		return false;
	}

	pugi::xml_node main = file.child("LegendaryWeaponSetOption");

	for (int n = 0; n < LEGENDARY_TABLE_MAX; n++)
	{
		int iCount = 0;

		for (int i = 0; i < LEGENDARY_WEAPON_OPTION_COUNT; i++)
		{
			memset(&this->m_WeaponOption[n][i], 0, sizeof(LEGENDARY_WEAPON_OPTION));
			this->m_WeaponOption[n][i].btNumber = LEGENDARY_WEAPON_OPTION_EMPTY;
			this->m_WeaponOption[n][i].iFormulaID = -1;
		}

		for (pugi::xml_node option = main.child(s_TableNodes[n]).child("Option"); option && iCount < LEGENDARY_WEAPON_OPTION_COUNT; option = option.next_sibling(), iCount++)
		{
			LEGENDARY_WEAPON_OPTION * lpOption = &this->m_WeaponOption[n][iCount];

			lpOption->btNumber = option.attribute("Number").as_int(LEGENDARY_WEAPON_OPTION_EMPTY);
			strncpy(lpOption->szName, option.attribute("Name").as_string(""), sizeof(lpOption->szName) - 1);
			lpOption->iFormulaID = option.attribute("FormulaID").as_int(-1);
			lpOption->iUnk1 = option.attribute("Unk1").as_int(0);
			lpOption->iUnk2 = option.attribute("Unk2").as_int(0);
			lpOption->iRate = option.attribute("Rate").as_int(0);
		}
	}

	return true;
}

// S22 IGC.GameServer_R_dump.exe sub_1400B3DB0: the 50 set types are reset to -1 (sub_1400B3D80) before the file is opened, so a
// failed reload leaves no set type. The dump reads the missing attributes as 0 (item 0,0); -1 is kept here so an empty slot never
// matches the Kris (0,0)
bool CLegendaryItem::LoadSetType(const char * szFile)
{
	memset(this->m_SetType, -1, sizeof(this->m_SetType));	// 1400B3DD8
	this->m_iSetTypeCount = 0;

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("[LegendaryItemSetType] File %s load error (%s)", szFile, res.description());
		return false;
	}

	char szTemp[32];

	for (pugi::xml_node item = file.child("LegendaryItemSetType").child("Item"); item && this->m_iSetTypeCount < LEGENDARY_SET_TYPE_COUNT; item = item.next_sibling())
	{
		LEGENDARY_SET_TYPE * lpType = &this->m_SetType[this->m_iSetTypeCount++];

		lpType->iSetOptionID = item.attribute("SetOptionID").as_int(-1);

		for (int i = 0; i < 4; i++)
		{
			sprintf(szTemp, "Cat%d", i + 1);
			lpType->iCat[i] = item.attribute(szTemp).as_int(-1);
			sprintf(szTemp, "Index%d", i + 1);
			lpType->iIndex[i] = item.attribute(szTemp).as_int(-1);
		}
	}

	return true;
}

// dump 1400AE9E0
bool CLegendaryItem::LoadChangeOption(const char * szFile)
{
	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	for (int n = 0; n < LEGENDARY_GROUP_MAX; n++)	// dump 1400AE950: empty lists, MaxExcOption 3 until the file sets it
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

	pugi::xml_node main = file.child("LegendaryItemChangeOption");
	char szTemp[32];

	for (int n = 0; n < LEGENDARY_GROUP_MAX; n++)
	{
		pugi::xml_node group = main.child(s_GroupNodes[n]);
		LEGENDARY_CHANGE_GROUP * lpGroup = &this->m_ChangeGroup[n];
		int iMax = (n == LEGENDARY_GROUP_ARMOR) ? LEGENDARY_CHANGE_ARMOR_COUNT : LEGENDARY_CHANGE_COUNT;
		int iExcCount = (n == LEGENDARY_GROUP_ARMOR) ? 9 : 2;

		// dump 1400AE9E0: Armors has no MaxExcOption (1400AE950 / 1400B16D0 keep one per shield kind and the weapons only, +34088..
		// +34104, each read from its own node; unlike the mastery loader there is no slot shift)
		if (n != LEGENDARY_GROUP_ARMOR)
		{
			lpGroup->iMaxExcOption = group.attribute("MaxExcOption").as_int(0);
		}

		for (int i = 0; i < 2; i++)
		{
			const char * szNode = (i == 0) ? "CommonItem" : "PeriodItem";

			for (pugi::xml_node option = group.child("OptionRand").child(szNode).child("Option"); option && (int)lpGroup->vtOption[i].size() < iMax; option = option.next_sibling())
			{
				LEGENDARY_CHANGE_OPTION Option;
				memset(Option.btExc, 0xFF, sizeof(Option.btExc));

				for (int e = 0; e < iExcCount; e++)
				{
					sprintf(szTemp, "Exc%d", e + 1);
					Option.btExc[e] = option.attribute(szTemp).as_int(-1);
				}

				Option.btSet = option.attribute("Set").as_int(-1);
				Option.btLuck = option.attribute("Luck").as_int(-1);
				Option.btBonusOption = option.attribute("LegendaryBonusOption").as_int(-1);
				Option.iRate = option.attribute("Rate").as_int(0);
				lpGroup->vtOption[i].push_back(Option);
			}

			for (pugi::xml_node option = group.child("BonusOptionRand").child(szNode).child("Option"); option && (int)lpGroup->vtBonus[i].size() < iMax; option = option.next_sibling())
			{
				LEGENDARY_CHANGE_BONUS Bonus;
				Bonus.btBonusOption = option.attribute("LegendaryBonus").as_int(-1);
				Bonus.iRate = option.attribute("Rate").as_int(0);
				lpGroup->vtBonus[i].push_back(Bonus);
			}
		}
	}

	return true;
}

bool CLegendaryItem::IsLegendaryArmor(int iType)
{
	LPITEM_ATTRIBUTE lpAttr = GetItemAttr(iType);
	return lpAttr != NULL && lpAttr->ItemKindA == ITEM_KIND_A_LEGENDARY_ARMOR;
}

bool CLegendaryItem::IsLegendaryWeapon(int iType)
{
	LPITEM_ATTRIBUTE lpAttr = GetItemAttr(iType);

	if (lpAttr == NULL)
	{
		return false;
	}

	return lpAttr->ItemKindA == ITEM_KIND_A_LEGENDARY_WEAPON || lpAttr->ItemKindA == ITEM_KIND_A_LEGENDARY_SHIELD ||
		lpAttr->ItemKindA == ITEM_KIND_A_LEGENDARY_FAIRY_SHIELD || lpAttr->ItemKindA == ITEM_KIND_A_LEGENDARY_LANCER_SHIELD ||
		lpAttr->ItemKindA == ITEM_KIND_A_LEGENDARY_RUNEWIZARD_SHIELD;
}

bool CLegendaryItem::IsLegendaryItem(int iType)
{
	return this->IsLegendaryArmor(iType) == true || this->IsLegendaryWeapon(iType) == true;
}

LEGENDARY_BONUS_OPTION_SET * CLegendaryItem::GetBonusOptionSet(int iType, int iIndex)
{
	LEGENDARY_BONUS_OPTION_SET * lpSet = (ItemAttribute[iType].ItemKindA == ITEM_KIND_A_LEGENDARY_WEAPON) ? this->m_WeaponBonus : this->m_ArmorBonus;

	for (int i = 0; i < LEGENDARY_BONUS_SET_COUNT; i++)
	{
		if (lpSet[i].iIndex == iIndex)
		{
			return &lpSet[i];
		}
	}

	return NULL;
}

// dump 1400AE0B0: bStat = the all stats pass (before the stats are used), else the other options
void CLegendaryItem::CalcBonusOption(OBJECTSTRUCT * lpObj, bool bStat)
{
	if (lpObj->Type != OBJ_USER)
	{
		return;
	}

	for (int i = 0; i < INVETORY_WEAR_SIZE; i++)
	{
		CItem * lpItem = &lpObj->pInventory[i];

		if (lpItem->IsItem() == FALSE || this->IsLegendaryItem(lpItem->m_Type) == false || lpItem->m_IsValidItem == false ||
			lpItem->m_SocketOption[LEGENDARY_SOCKET_BONUS_OPTION] == 0xFF)
		{
			continue;
		}

		LEGENDARY_BONUS_OPTION_SET * lpSet = this->GetBonusOptionSet(lpItem->m_Type, lpItem->m_SocketOption[LEGENDARY_SOCKET_BONUS_OPTION]);

		if (lpSet == NULL)
		{
			continue;
		}

		for (int n = 0; n < LEGENDARY_BONUS_OPTION_COUNT; n++)
		{
			if (lpSet->iOptionNumber[n] == -1)
			{
				continue;
			}

			double dArg = lpItem->m_Level;
			double dValue = 0.0;
			g_FormulaData.GetValue(FORMULA_TYPE_EXCELLENT_OPTION, lpSet->iFormulaID[n], &dArg, 1, dValue);

			this->ApplyBonusOption(lpObj, lpSet->iOptionNumber[n], (int)dValue, bStat);
		}
	}
}

void CLegendaryItem::ApplyBonusOption(OBJECTSTRUCT * lpObj, int iOption, int iValue, bool bStat)
{
	if (bStat == true)
	{
		if (iOption == LEGENDARY_BONUS_ALL_STATS)
		{
			EnterCriticalSection(&lpObj->m_PlayerData->AgiCheckCriti);
			lpObj->m_PlayerData->AgilityCheckDelay = GetTickCount();
			lpObj->AddDexterity += iValue;
			LeaveCriticalSection(&lpObj->m_PlayerData->AgiCheckCriti);
			lpObj->AddStrength += iValue;
			lpObj->AddVitality += iValue;
			lpObj->AddEnergy += iValue;

			if (lpObj->Class == CLASS_DARKLORD)
			{
				lpObj->AddLeadership += iValue;
			}
		}

		return;
	}

	switch (iOption)
	{
		case LEGENDARY_BONUS_DEFENSE:
			lpObj->m_Defense += iValue;
			break;
		case LEGENDARY_BONUS_EXTRA_DEFENSE:
			lpObj->m_iExtraDefense += iValue;
			break;
		case LEGENDARY_BONUS_NUKE_POWER:
		case LEGENDARY_BONUS_BOLT_POWER:
		case LEGENDARY_BONUS_WIDE_AREA_POWER:
			lpObj->m_PlayerData->m_iLegendaryExtraAttack[iOption - LEGENDARY_BONUS_NUKE_POWER] += iValue;
			break;
	}
}

LEGENDARY_WEAPON_OPTION * CLegendaryItem::GetWeaponOptionTable(int iKindA)
{
	switch (iKindA)
	{
		case ITEM_KIND_A_LEGENDARY_WEAPON:
			return this->m_WeaponOption[LEGENDARY_TABLE_WEAPON];
		case ITEM_KIND_A_LEGENDARY_SHIELD:
		case ITEM_KIND_A_LEGENDARY_RUNEWIZARD_SHIELD:
			return this->m_WeaponOption[LEGENDARY_TABLE_SHIELD];
		case ITEM_KIND_A_LEGENDARY_FAIRY_SHIELD:
			return this->m_WeaponOption[LEGENDARY_TABLE_FAIRY_SHIELD];
		case ITEM_KIND_A_LEGENDARY_LANCER_SHIELD:
			return this->m_WeaponOption[LEGENDARY_TABLE_LANCER_SHIELD];
	}

	return NULL;
}

int CLegendaryItem::GetWeaponOptionCount(BYTE btOption)	// with the base option (dump 1400B16D0)
{
	return 1 + (((btOption >> 3) & 7) != 7 ? 1 : 0) + ((btOption & 7) != 7 ? 1 : 0);
}

// dump 1400B3050: the entries of the option table of the item that are always added (Number 255) or match one of its two
// options (m_SocketOption[3] bits 3-5 / 0-2)
int CLegendaryItem::GetWeaponOptionMatchCount(CItem * lpItem)
{
	LPITEM_ATTRIBUTE lpAttr = GetItemAttr(lpItem->m_Type);

	if (lpAttr == NULL)
	{
		return 0;
	}

	LEGENDARY_WEAPON_OPTION * lpTable = this->GetWeaponOptionTable(lpAttr->ItemKindA);	// 1406BE140 / 1400B3BE0

	if (lpTable == NULL)
	{
		return 0;
	}

	BYTE btOption = lpItem->m_SocketOption[LEGENDARY_SOCKET_WEAPON_OPTION];
	int iCount = 0;

	for (int i = 0; i < LEGENDARY_WEAPON_OPTION_COUNT; i++)
	{
		BYTE btNumber = lpTable[i].btNumber;

		if (btNumber == LEGENDARY_WEAPON_OPTION_BASE)
		{
			iCount++;
		}

		if (((btOption >> 3) & 7) == btNumber)
		{
			iCount++;
		}

		if ((btOption & 7) == btNumber)
		{
			iCount++;
		}
	}

	return iCount;
}

bool CLegendaryItem::HasWeaponOption(BYTE btOption, BYTE btNumber, int iKindA)
{
	if (btOption == 0)
	{
		return false;
	}

	LEGENDARY_WEAPON_OPTION * lpTable = this->GetWeaponOptionTable(iKindA);

	if (lpTable == NULL)
	{
		return false;
	}

	for (int i = 0; i < LEGENDARY_WEAPON_OPTION_COUNT; i++)
	{
		if (lpTable[i].btNumber == btNumber && (((btOption >> 3) & 7) == btNumber || (btOption & 7) == btNumber))
		{
			return true;
		}
	}

	return false;
}

// dump 1400B3740: FormulaData.xml ExcellentOption (item drop level, character level + master level)
int CLegendaryItem::GetWeaponOptionValue(OBJECTSTRUCT * lpObj, int iType, BYTE btNumber)
{
	LEGENDARY_WEAPON_OPTION * lpTable = this->GetWeaponOptionTable(ItemAttribute[iType].ItemKindA);

	if (lpTable == NULL)
	{
		return 0;
	}

	for (int i = 0; i < LEGENDARY_WEAPON_OPTION_COUNT; i++)
	{
		if (lpTable[i].btNumber != btNumber)
		{
			continue;
		}

		double dArgs[2] = { (double)ItemAttribute[iType].Level, (double)(lpObj->Level + lpObj->m_PlayerData->MasterLevel) };
		double dValue = 0.0;
		g_FormulaData.GetValue(FORMULA_TYPE_EXCELLENT_OPTION, lpTable[i].iFormulaID, dArgs, 2, dValue);
		return (int)dValue;
	}

	return 0;
}

// dump 1400B3510
void CLegendaryItem::ApplyWeaponOption(OBJECTSTRUCT * lpObj, BYTE btNumber, int iValue, int iKindA, int iKindB)
{
	if (iKindA == ITEM_KIND_A_LEGENDARY_WEAPON)
	{
		switch (btNumber)
		{
			case 0:	// attack (wizardry) speed
			{
				int iMaxSpeed = g_ConfigRead.calc.MaxAttackSpeed[lpObj->Class];

				lpObj->m_AttackSpeed = min(lpObj->m_AttackSpeed + iValue, iMaxSpeed);
				lpObj->m_MagicSpeed = min(lpObj->m_MagicSpeed + iValue, iMaxSpeed);
			}
				break;
			case 1:	// life / 8 per kill
				lpObj->MonsterDieGetLife++;
				break;
			case 2:	// mana / 8 per kill
				lpObj->MonsterDieGetMana++;
				break;
			case 3:	// damage every 20 levels
			case 4:	// damage
			{
				int iBit = iKindB - 78;

				if (iKindB == 12 || iKindB == 13 || iKindB == 30 || (iBit >= 0 && iBit <= 46 && ((0x403000001841ULL >> iBit) & 1) != 0))
				{
					lpObj->m_MagicDamageMin += iValue;
					lpObj->m_MagicDamageMax += iValue;
				}
				else if (iKindB == 14)
				{
					lpObj->m_CurseDamageMin += iValue;
					lpObj->m_CurseDamageMax += iValue;
				}
				else
				{
					lpObj->m_AttackDamageMinLeft += iValue;
					lpObj->m_AttackDamageMaxLeft += iValue;
					lpObj->m_AttackDamageMinRight += iValue;
					lpObj->m_AttackDamageMaxRight += iValue;
				}
			}
				break;
			case LEGENDARY_WEAPON_OPTION_BASE:	// excellent damage rate
				lpObj->m_ExcelentDamage += iValue;
				break;
		}

		return;
	}

	switch (btNumber)
	{
		case 0:	// reflect damage
			lpObj->DamageReflect += iValue;
			break;
		case 1:	// defense success rate %
			lpObj->m_SuccessfulBlocking += lpObj->m_SuccessfulBlocking * iValue / 100;

			if (g_ConfigRead.calc.ExcDefenseSuccessRateAffectsPvP == true)	// dump 1400B36C2: the PvP defense rate too
			{
				lpObj->m_PlayerData->m_DefenseRatePvP += iValue * lpObj->m_PlayerData->m_DefenseRatePvP / 100.0;
			}
			break;
		case 2:
			lpObj->AddLife += iValue;
			break;
		case 3:
			lpObj->AddMana += iValue;
			break;
		case 4:
			if (iKindA == ITEM_KIND_A_LEGENDARY_LANCER_SHIELD)
			{
				lpObj->m_PlayerData->m_wLegendaryObsidian = iValue;	// obsidian effect
			}
			else
			{
				lpObj->m_iDamageDecrease += iValue;	// decrease damage
			}
			break;
		case LEGENDARY_WEAPON_OPTION_BASE:
			if (iKindA == ITEM_KIND_A_LEGENDARY_FAIRY_SHIELD)
			{
				lpObj->m_PlayerData->m_wLegendaryElementalDefense += iValue;	// elemental defense %
			}
			else
			{
				lpObj->m_PlayerData->m_wSetOpAddDefense2 += iValue;	// defense every 20 levels
			}
			break;
	}
}

// dump 1400B3340: the options of the equipped legendary weapons / shields with a set option
void CLegendaryItem::CalcWeaponOption(OBJECTSTRUCT * lpObj)
{
	if (lpObj->Type != OBJ_USER)
	{
		return;
	}

	for (int i = 0; i < INVETORY_WEAR_SIZE; i++)
	{
		CItem * lpItem = &lpObj->pInventory[i];

		if (lpItem->IsItem() == FALSE || lpItem->m_Durability <= 0.0f || lpItem->m_IsValidItem == false ||
			this->IsLegendaryWeapon(lpItem->m_Type) == false || lpItem->IsSetItem() == 0)
		{
			continue;
		}

		int iKindA = ItemAttribute[lpItem->m_Type].ItemKindA;
		int iKindB = ItemAttribute[lpItem->m_Type].ItemKindB;
		LEGENDARY_WEAPON_OPTION * lpTable = this->GetWeaponOptionTable(iKindA);

		if (lpTable == NULL)
		{
			continue;
		}

		this->ApplyWeaponOption(lpObj, LEGENDARY_WEAPON_OPTION_BASE, this->GetWeaponOptionValue(lpObj, lpItem->m_Type, LEGENDARY_WEAPON_OPTION_BASE), iKindA, iKindB);

		for (int n = 0; n < LEGENDARY_WEAPON_OPTION_COUNT; n++)
		{
			BYTE btNumber = lpTable[n].btNumber;

			if (btNumber == LEGENDARY_WEAPON_OPTION_BASE || btNumber == LEGENDARY_WEAPON_OPTION_EMPTY)
			{
				continue;
			}

			if (this->HasWeaponOption(lpItem->m_SocketOption[LEGENDARY_SOCKET_WEAPON_OPTION], btNumber, iKindA) == true)
			{
				this->ApplyWeaponOption(lpObj, btNumber, this->GetWeaponOptionValue(lpObj, lpItem->m_Type, btNumber), iKindA, iKindB);
			}
		}
	}
}

// dump 1400B40B0: every weapon of the LegendaryItemSetType.xml entry is in one of the hands (a set item)
bool CLegendaryItem::IsSetWeaponEquipped(OBJECTSTRUCT * lpObj, int iSetOptionID)
{
	if (lpObj->Type != OBJ_USER)
	{
		return false;
	}

	LEGENDARY_SET_TYPE * lpType = NULL;

	for (int i = 0; i < this->m_iSetTypeCount; i++)
	{
		if (this->m_SetType[i].iSetOptionID == iSetOptionID)
		{
			lpType = &this->m_SetType[i];
			break;
		}
	}

	if (lpType == NULL)
	{
		return false;
	}

	int iCount = 0;

	for (int n = 0; n < 4; n++)
	{
		if (lpType->iCat[n] == -1 && lpType->iIndex[n] == -1)
		{
			iCount++;
			continue;
		}

		for (int i = 0; i < 2; i++)
		{
			CItem * lpItem = &lpObj->pInventory[i];

			if (lpItem->IsItem() == TRUE && lpItem->IsSetItem() != 0 && lpItem->m_Type == ITEMGET(lpType->iCat[n], lpType->iIndex[n]))
			{
				iCount++;
				break;
			}
		}
	}

	return iCount >= 4;
}

// dump 140572DC0 (end of the extra ability hit 1405724B0, after its gObjLifeCheck): the legendary set option 300 (LegendaryOptIdx 140,
// PlayerData+43026, the formula value / 100) is the rate n / 10000 of hitting the target again with the same damage; the Chaos
// Goblin takes 1, only the life (no shield), sent as DamageSendType 4 (the damage packet with the flag 1, dump 1406726CE)
void CLegendaryItem::ExtraAdditionalAttack(OBJECTSTRUCT * lpObj, OBJECTSTRUCT * lpTargetObj, int iDamage, int MsgDamage)
{
	if (lpObj->Type != OBJ_USER)
	{
		return;
	}

	if (rand() % 10000 >= lpObj->m_PlayerData->m_wSetExtraAdditionalRate)
	{
		return;
	}

	if (g_DevilSquareNormal.IsGoblinMonster(lpTargetObj->Class) == TRUE)
	{
		iDamage = 1;
	}

	if ((double)iDamage >= lpTargetObj->Life)
	{
		lpTargetObj->Life = 0.0;
	}
	else
	{
		lpTargetObj->Life -= iDamage;
	}

	gObjLifeCheck(lpTargetObj, lpObj, iDamage, 4, 0, MsgDamage, 0, 0, 0);
}

// dump 1400B37E0: Exc tokens of the item scripts for legendary weapons: -2 random, -3;X X random options, else the option numbers
bool CLegendaryItem::MakeWeaponOption(int iType, const int * lpExcTokens, int iTokenCount, BYTE * lpSocketOption)
{
	if (iTokenCount <= 0 || lpExcTokens[0] == -1)
	{
		return false;
	}

	if (lpExcTokens[0] == -2)
	{
		return this->MakeRandomWeaponOption(iType, lpSocketOption, 0);
	}

	if (lpExcTokens[0] == -3)
	{
		return this->MakeRandomWeaponOption(iType, lpSocketOption, (iTokenCount > 1) ? lpExcTokens[1] : 0);
	}

	LEGENDARY_WEAPON_OPTION * lpTable = this->GetWeaponOptionTable(ItemAttribute[iType].ItemKindA);

	if (lpTable == NULL)
	{
		return false;
	}

	int iFound = 0;
	BYTE btOption = 0;

	for (int t = 0; t < 3 && t < iTokenCount && iFound < 2; t++)
	{
		if (lpExcTokens[t] < 0 || lpExcTokens[t] > 0x3F)
		{
			continue;
		}

		for (int i = 0; i < LEGENDARY_WEAPON_OPTION_COUNT; i++)
		{
			if (lpTable[i].btNumber != LEGENDARY_WEAPON_OPTION_BASE && lpTable[i].btNumber != LEGENDARY_WEAPON_OPTION_EMPTY && lpTable[i].btNumber == lpExcTokens[t])
			{
				btOption |= (iFound == 0) ? (lpTable[i].btNumber << 3) : lpTable[i].btNumber;
				iFound++;
				break;
			}
		}
	}

	if (iFound == 0)
	{
		btOption = 0x3F;
	}
	else if (iFound == 1)
	{
		btOption |= 7;
	}

	lpSocketOption[LEGENDARY_SOCKET_WEAPON_OPTION] = btOption;
	return true;
}

// dump 1400B3980: iCount options (0 = 1..2) drawn by the Rate of LegendaryWeaponSetOption.xml
bool CLegendaryItem::MakeRandomWeaponOption(int iType, BYTE * lpSocketOption, int iCount)
{
	LEGENDARY_WEAPON_OPTION * lpTable = this->GetWeaponOptionTable(ItemAttribute[iType].ItemKindA);

	if (lpTable == NULL)
	{
		return false;
	}

	BYTE btNumbers[LEGENDARY_WEAPON_OPTION_COUNT];
	int iRates[LEGENDARY_WEAPON_OPTION_COUNT];
	int iOptions = 0;

	for (int i = 0; i < LEGENDARY_WEAPON_OPTION_COUNT; i++)
	{
		if (lpTable[i].btNumber == LEGENDARY_WEAPON_OPTION_EMPTY || lpTable[i].btNumber == LEGENDARY_WEAPON_OPTION_BASE || lpTable[i].iRate <= 0)
		{
			continue;
		}

		bool bFound = false;

		for (int j = 0; j < iOptions; j++)
		{
			if (btNumbers[j] == lpTable[i].btNumber)
			{
				bFound = true;
			}
		}

		if (bFound == false)
		{
			btNumbers[iOptions] = lpTable[i].btNumber;
			iRates[iOptions] = lpTable[i].iRate;
			iOptions++;
		}
	}

	if (iOptions <= 0)
	{
		lpSocketOption[LEGENDARY_SOCKET_WEAPON_OPTION] = 0x3F;
		return false;
	}

	if (iCount <= 0)
	{
		iCount = rand() % 2 + 1;
	}

	iCount = min(min(iCount, 2), iOptions);

	BYTE btPicked[2] = { LEGENDARY_WEAPON_OPTION_EMPTY, 7 };
	int iPicked = 0;

	for (int n = 0; n < 4096 && iPicked < iCount; n++)
	{
		int iPick = rand() % iOptions;
		BYTE btNumber = btNumbers[iPick];

		if (btNumber == btPicked[0] || btNumber == btPicked[1] || LegendaryRand(10000) > iRates[iPick])
		{
			continue;
		}

		btPicked[iPicked++] = btNumber;
	}

	switch (iPicked)
	{
		case 0:
			lpSocketOption[LEGENDARY_SOCKET_WEAPON_OPTION] = 0x3F;
			break;
		case 1:
			lpSocketOption[LEGENDARY_SOCKET_WEAPON_OPTION] = (btPicked[0] << 3) | 7;
			break;
		default:
			lpSocketOption[LEGENDARY_SOCKET_WEAPON_OPTION] = (btPicked[0] << 3) | btPicked[1];
			break;
	}

	return true;
}

// S22 IGC.GameServer_R_dump.exe sub_1400B31E0: the LegendaryWeaponSetOption.xml Number that an excellent option number (0..5 the
// m_NewOption bits, 6..12 the socket ones) becomes on a legendary weapon / shield of the KindA; 7 and 0xFF = none
BYTE CLegendaryItem::GetExcToWeaponOptionNumber(BYTE btExcNumber, int iKindA)
{
	static const BYTE s_btWeapon[8] = { 0xFF, 3, 4, 0, 1, 2, 3, 4 };	// KindA 45
	static const BYTE s_btShield[11] = { 2, 3, 4, 0, 1, 7, 2, 3, 4, 7, 0xFF };	// KindA 47
	static const BYTE s_btFairyShield[12] = { 2, 3, 4, 0, 1, 7, 2, 3, 4, 7, 7, 0xFF };	// KindA 48
	static const BYTE s_btLancerShield[13] = { 2, 3, 7, 0, 1, 7, 2, 3, 7, 7, 0xFF, 7, 4 };	// KindA 49

	switch (iKindA)
	{
		case ITEM_KIND_A_LEGENDARY_WEAPON:
			return (btExcNumber < 8) ? s_btWeapon[btExcNumber] : 7;
		case ITEM_KIND_A_LEGENDARY_SHIELD:
			return (btExcNumber < 11) ? s_btShield[btExcNumber] : 7;
		case ITEM_KIND_A_LEGENDARY_FAIRY_SHIELD:
			return (btExcNumber < 12) ? s_btFairyShield[btExcNumber] : 7;
		case ITEM_KIND_A_LEGENDARY_LANCER_SHIELD:
			return (btExcNumber < 13) ? s_btLancerShield[btExcNumber] : 7;
	}

	return 7;
}

// S22 IGC.GameServer_R_dump.exe sub_1400B2B90 (CEnchantItemMix::MasteryItemMix 1404AE1CF, OptKeepType 256 with a legendary
// weapon / shield result): the excellent options of the source item become up to two weapon options of the result (the table
// entries of the KindA that one of them maps to, drawn at random), returned as the m_SocketOption[3] byte (bits 3..5 / 0..2,
// 0x3F none); 0xFF without a table. The dump also clears the scratch copies of the source options it receives.
BYTE CLegendaryItem::ConvertExcToWeaponOption(BYTE btNewOption, const BYTE * lpSocketOption, int iKindA)
{
	LEGENDARY_WEAPON_OPTION * lpTable = this->GetWeaponOptionTable(iKindA);

	if (lpTable == NULL)
	{
		return 0xFF;
	}

	bool bOwned[13];

	memset(bOwned, 0, sizeof(bOwned));

	for (int i = 0; i < 6; i++)
	{
		bOwned[i] = (btNewOption & (0x20 >> i)) != 0;
	}

	for (int i = 0; i < 3; i++)
	{
		if (lpSocketOption[i] >= 6 && lpSocketOption[i] <= 12)
		{
			bOwned[lpSocketOption[i]] = true;
		}
	}

	BYTE btCandidates[LEGENDARY_WEAPON_OPTION_COUNT];
	int iCandidates = 0;

	for (int i = 0; i < LEGENDARY_WEAPON_OPTION_COUNT; i++)
	{
		BYTE btNumber = lpTable[i].btNumber;

		if (btNumber == LEGENDARY_WEAPON_OPTION_EMPTY || btNumber == LEGENDARY_WEAPON_OPTION_BASE || lpTable[i].iRate <= 0)
		{
			continue;
		}

		bool bFound = false;

		for (int j = 0; j < iCandidates; j++)
		{
			if (btCandidates[j] == btNumber)
			{
				bFound = true;
				break;
			}
		}

		if (bFound == false)
		{
			btCandidates[iCandidates++] = btNumber;
		}
	}

	std::set<BYTE> setMapped;

	for (int i = 0; i < 13; i++)
	{
		if (bOwned[i] == false)
		{
			continue;
		}

		BYTE btNumber = this->GetExcToWeaponOptionNumber(i, iKindA);

		if (btNumber != 7 && btNumber != 0xFF)
		{
			setMapped.insert(btNumber);
		}
	}

	int iMaxCount = min((int)setMapped.size(), 2);
	BYTE btMatch[LEGENDARY_WEAPON_OPTION_COUNT];
	int iMatch = 0;

	for (int i = 0; i < iCandidates; i++)
	{
		if (setMapped.find(btCandidates[i]) != setMapped.end())
		{
			btMatch[iMatch++] = btCandidates[i];
		}
	}

	int iCount = min(iMaxCount, iMatch);
	BYTE btFirst = LEGENDARY_WEAPON_OPTION_EMPTY;
	BYTE btSecond = 7;

	for (int n = 0; n < iCount; n++)
	{
		int iPick = rand() % iMatch;
		BYTE btNumber = btMatch[iPick];

		btMatch[iPick] = btMatch[--iMatch];

		if (n == 0)
		{
			btFirst = btNumber;
		}
		else
		{
			btSecond = btNumber;
		}
	}

	if (iCount == 0)
	{
		return 0x3F;
	}

	if (iCount == 1)
	{
		return (btFirst << 3) | 7;
	}

	return (btFirst << 3) | btSecond;
}

// dump 1400ADC60 (KindA 46), 1400ADD20 (47, also called for 56 but it only accepts 47), 1400ADDE0 (48), 1400ADEA0 (49), 1400ADF60 (45):
// the option sets (ArmorOptionValue, WeaponOptionValue for the weapons) in order, each OptionRate entry of the group with the
// set Index rolled (n / 1000000), the first hit gives the Index
BYTE CLegendaryItem::MakeBonusOption(int iType)
{
	int iKindA = ItemAttribute[iType].ItemKindA;
	int iGroup = this->GetChangeGroup(iKindA);

	if (iGroup == -1 || iKindA == ITEM_KIND_A_LEGENDARY_RUNEWIZARD_SHIELD)
	{
		return 0xFF;
	}

	LEGENDARY_BONUS_OPTION_SET * lpSets = (iGroup == LEGENDARY_GROUP_WEAPON) ? this->m_WeaponBonus : this->m_ArmorBonus;

	for (int i = 0; i < LEGENDARY_BONUS_SET_COUNT; i++)
	{
		for (size_t r = 0; r < this->m_vtBonusRate[iGroup].size(); r++)
		{
			if (this->m_vtBonusRate[iGroup][r].iIndex == lpSets[i].iIndex && LegendaryRand(1000000) <= this->m_vtBonusRate[iGroup][r].iRate)
			{
				return lpSets[i].iIndex;
			}
		}
	}

	return 0xFF;
}

int CLegendaryItem::GetChangeGroup(int iKindA)
{
	switch (iKindA)
	{
		case ITEM_KIND_A_LEGENDARY_ARMOR: return LEGENDARY_GROUP_ARMOR;
		case ITEM_KIND_A_LEGENDARY_SHIELD: return LEGENDARY_GROUP_SHIELD;
		case ITEM_KIND_A_LEGENDARY_FAIRY_SHIELD: return LEGENDARY_GROUP_FAIRY_SHIELD;
		case ITEM_KIND_A_LEGENDARY_LANCER_SHIELD: return LEGENDARY_GROUP_LANCER_SHIELD;
		case ITEM_KIND_A_LEGENDARY_RUNEWIZARD_SHIELD: return LEGENDARY_GROUP_RUNEWIZARD_SHIELD;
		case ITEM_KIND_A_LEGENDARY_WEAPON: return LEGENDARY_GROUP_WEAPON;
	}

	return -1;
}

// dump 1400B16D0: luck, all stats +15 and (weapons) MaxExcOption options with the base one
bool CLegendaryItem::IsMaxOption(CItem * lpItem, int iKindA)
{
	if (lpItem->m_Option2 != 1 || lpItem->IsSetItem() == 0 || (lpItem->m_SetOption & 8) == 0)
	{
		return false;
	}

	int iGroup = this->GetChangeGroup(iKindA);

	if (iGroup == LEGENDARY_GROUP_ARMOR)
	{
		return true;
	}

	return this->GetWeaponOptionCount(lpItem->m_SocketOption[LEGENDARY_SOCKET_WEAPON_OPTION]) >= this->m_ChangeGroup[iGroup].iMaxExcOption;
}

// dump 1400B1AC0 / 1400AE020
bool CLegendaryItem::IsMaxBonusOption(CItem * lpItem)
{
	BYTE btBonus = lpItem->m_SocketOption[LEGENDARY_SOCKET_BONUS_OPTION];
	return btBonus != 0xFF && this->GetBonusOptionSet(lpItem->m_Type, btBonus) != NULL && btBonus == 3;
}

// dump 1400B1B10 (CGUseItemRecv 14,345 / 14,420): false = not a legendary item with a set option (the mastery items are next)
bool CLegendaryItem::UseMysteriousStone(OBJECTSTRUCT * lpObj, int iStonePos, int iTargetPos)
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

	int iKindA = ItemAttribute[lpItem->m_Type].ItemKindA;
	int iGroup = this->GetChangeGroup(iKindA);

	if (iGroup == -1 || lpItem->IsSetItem() == 0)
	{
		return false;
	}

	int iPeriod = (lpItem->m_PeriodItemOption & 1) != 0 ? 1 : 0;

	if (this->IsMaxOption(lpItem, iKindA) == true)
	{
		if (this->IsMaxBonusOption(lpItem) == true)
		{
			GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID, 696), lpObj->m_Index, 1);
			return false;
		}

		// the bonus table of the armors for every kind, as the dump (1400B15F0)
		std::vector<LEGENDARY_CHANGE_BONUS> & vtBonus = this->m_ChangeGroup[LEGENDARY_GROUP_ARMOR].vtBonus[iPeriod];
		int iRand = LegendaryRand(1000000);
		int iSum = 0;

		for (size_t i = 0; i < vtBonus.size(); i++)
		{
			iSum += vtBonus[i].iRate;

			if (iRand <= iSum)
			{
				g_Log.Add("[LegendaryItemChangeOption] [%s][%s] pos: %d, nType: %d, Sn: %I64d, Old BonusOption [%d], New BonusOption [%d] ",
					lpObj->AccountID, lpObj->Name, iTargetPos, lpItem->m_Type, lpItem->m_Number, lpItem->m_SocketOption[LEGENDARY_SOCKET_BONUS_OPTION],
					(char)vtBonus[i].btBonusOption);
				lpItem->m_SocketOption[LEGENDARY_SOCKET_BONUS_OPTION] = vtBonus[i].btBonusOption;
				return true;
			}
		}

		g_Log.Add("[LegendaryItemChangeOption] getLegendaryItemChangeBonusOption Fail [%s] [%s]", lpObj->AccountID, lpObj->Name);
		return false;
	}

	std::vector<LEGENDARY_CHANGE_OPTION> & vtOption = this->m_ChangeGroup[iGroup].vtOption[iPeriod];
	LEGENDARY_CHANGE_OPTION * lpOption = NULL;
	int iRand = LegendaryRand(1000000);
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

	if (lpOption == NULL || (lpOption->btSet != 1 && lpOption->btSet != 2))
	{
		if (lpOption != NULL)
		{
			g_Log.Add("[LegendaryItemChangeOption][getLegendaryItemChangeOption] error can not find set option");
		}

		g_Log.Add("[LegendaryItemChangeOption] getLegendaryItemChangeOption Fail [%s] [%s]", lpObj->AccountID, lpObj->Name);
		return false;
	}

	BYTE btSetOption = (lpItem->m_SetOption & 0x33) | (lpOption->btSet == 1 ? 4 : 8);

	g_Log.Add("[LegendaryItemChangeOption] [%s][%s] pos: %d, nType: %d, Sn: %I64d, Old [%d] [%d] [%d], New [%d] [%d] [%d]",
		lpObj->AccountID, lpObj->Name, iTargetPos, lpItem->m_Type, lpItem->m_Number, lpItem->m_SetOption, lpItem->m_NewOption, lpItem->m_Option2,
		btSetOption, lpOption->btExc[0], lpOption->btLuck);

	if (iGroup == LEGENDARY_GROUP_ARMOR)
	{
		int iSlot = 0;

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
				lpItem->m_SocketOption[iSlot++] = btExc;	// ExcellentOptions.xml numbers 6.. are kept in the sockets
			}
			else
			{
				g_Log.Add("[LegendaryItemChangeOption] error m_SocketOption over SlotCount [%s] [%s] SlotCount %d", lpObj->AccountID, lpObj->Name, iSlot);
				break;
			}
		}
	}
	else
	{
		BYTE btOption = 0;
		btOption |= (lpOption->btExc[0] == 0xFF) ? 0x38 : (lpOption->btExc[0] << 3);
		btOption |= (lpOption->btExc[1] == 0xFF) ? 7 : lpOption->btExc[1];
		lpItem->m_SocketOption[LEGENDARY_SOCKET_WEAPON_OPTION] = btOption;
	}

	lpItem->m_SetOption = btSetOption;
	lpItem->m_Option2 = lpOption->btLuck;
	lpItem->m_SocketOption[LEGENDARY_SOCKET_BONUS_OPTION] = lpOption->btBonusOption;
	return true;
}
