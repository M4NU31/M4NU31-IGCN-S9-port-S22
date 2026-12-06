//////////////////////////////////////////////////////////////////////
// ItemSocketOptionSystem.cpp
#include "stdafx.h"
#include "ItemSocketOptionSystem.h"
#include "LargeRand.h"
#include "user.h"
#include "Protocol.h"
#include "TLog.h"
#include "configread.h"
#include "PentagramSystem.h"

CItemSocketOptionSystem	g_SocketOptionSystem;

CItemSocketOptionSystem::CItemSocketOptionSystem()
{
	this->m_RequireMoneyForSeedExtract = 0;
	this->m_RequireMoneyForSeedSphereComposite = 0;
	this->m_RequireMoneyForSeedSphereSet = 0;
	this->m_RequireMoneyForSeedSphereRemove = 0;
	this->m_RequireMoneyForDeleteSocket = 0;
	this->m_RemoveSeedSphereRate = 0;
	this->m_TotalWeaponSocketLimit = 0;
	memset(this->m_SocketBonusTier, 0, sizeof(this->m_SocketBonusTier));
	this->m_bUseLevelBasedSeedOption = false;
}

CItemSocketOptionSystem::~CItemSocketOptionSystem()
{

}

// dump 1404E3560
void CItemSocketOptionSystem::Initialize()
{
	for (int i = 0; i < MAX_SEED_OPTION; i++)
	{
		this->m_SeedData[i].Clear();
	}

	for (int i = 0; i < MAX_BONUS_SOCKET_OPTION; i++)
	{
		this->m_BonusSocketOptionData[i].Clear();
	}

	memset(this->m_SetSocketOptionData, 0, sizeof(this->m_SetSocketOptionData));

	this->m_SeedExtractPool.InitPool();
	this->m_bUseLevelBasedSeedOption = false;	// dump 1404E3560 (the tiers are not reset)
}

// dump CItemSocketOptionSystem::LoadOptionScript 1404E3600
bool CItemSocketOptionSystem::LoadOptionScript(char *pchFileName)
{
	this->Initialize();

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(pchFileName);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("[SocketOption] SocketOption Script file Load failed. (%s) (%s)",pchFileName, res.description());
		return false;
	}

	char szName[32];
	int iSeedOptionDataCount = 0;
	pugi::xml_node main = file.child("SocketSystem");

	for (pugi::xml_node option = main.child("SocketItemOptionSettings").child("Option"); option; option = option.next_sibling())
	{
		if (iSeedOptionDataCount >= MAX_SEED_OPTION)
		{
			g_Log.MsgBox("[ERROR] MAX SeedSphere Option Data Overflow! [%d]", iSeedOptionDataCount);
			break;
		}

		int iOptionValue[MAX_SEED_SPHERE_LEVEL];

		for (int i = 0; i < MAX_SEED_SPHERE_LEVEL; i++)
		{
			sprintf(szName, "BonusValue%d", i + 1);
			iOptionValue[i] = option.attribute(szName).as_int();
		}

		BYTE btSeedIndex = option.attribute("Index").as_int();
		int iExtractRate = option.attribute("PoolValue").as_int();

		this->m_SeedExtractPool.AddValue(btSeedIndex, iExtractRate);
		this->m_SeedData[iSeedOptionDataCount].SetOption(btSeedIndex, option.attribute("ElementType").as_int(), option.attribute("Level").as_int(),
			option.attribute("BonusType").as_int(), iOptionValue, iExtractRate);
		iSeedOptionDataCount++;
	}

	// dump 1404E3B51: <SocketBonusSettings UseLevelBasedSeedOption> (as_bool, default off), and only with it the tiers of
	// <SocketBonusTierSettings> (a Tier Index out of 0..4 stops the server, 1404E3BC7 / 1404E3EDC)
	pugi::xml_node bonus_settings = main.child("SocketBonusSettings");

	this->m_bUseLevelBasedSeedOption = bonus_settings.attribute("UseLevelBasedSeedOption").as_bool(false);

	if (this->m_bUseLevelBasedSeedOption == true)
	{
		for (pugi::xml_node tier = main.child("SocketBonusTierSettings").child("Tier"); tier; tier = tier.next_sibling())
		{
			int iTierIndex = tier.attribute("Index").as_int();

			if ((unsigned int)iTierIndex >= MAX_SOCKET_BONUS_TIER)
			{
				MessageBoxA(NULL, "SocketBonusTierSettings Tier Index out of range (min 0 max 4 ", "SocketOption.xml", MB_OK);
				ExitProcess(0);
			}

			this->m_SocketBonusTier[iTierIndex].Index = iTierIndex;
			this->m_SocketBonusTier[iTierIndex].SeedMinLevel = tier.attribute("SeedMinLevel").as_int();
			this->m_SocketBonusTier[iTierIndex].SeedMaxLevel = tier.attribute("SeedMaxLevel").as_int();
			this->m_SocketBonusTier[iTierIndex].BonusStartIndex = tier.attribute("BonusStartIndex").as_int();
			this->m_SocketBonusTier[iTierIndex].BonusEndIndex = tier.attribute("BonusEndIndex").as_int();
		}
	}

	int iBonusCount = 0;

	for (pugi::xml_node option = bonus_settings.child("Option"); option && iBonusCount < MAX_BONUS_SOCKET_OPTION; option = option.next_sibling())
	{
		LPBONUS_SOCKET_OPTION lpBonus = &this->m_BonusSocketOptionData[iBonusCount++];

		lpBonus->OptionIndex = option.attribute("Index").as_int();
		lpBonus->SeedMinLevel = option.attribute("SeedMinLevel").as_int();	// dump 1404E3600: read, not used
		lpBonus->SeedMaxLevel = option.attribute("SeedMaxLevel").as_int();
		lpBonus->OptionValueType = option.attribute("BonusType").as_int();
		lpBonus->OptionValue = option.attribute("BonusValue").as_int();
		lpBonus->ExtractRate = option.attribute("BonusRate").as_int();

		for (int i = 0; i < 5; i++)
		{
			sprintf(szName, "ElementType%d", i + 1);
			lpBonus->SocketSlotType[i] = option.attribute(szName).as_int();

			if (lpBonus->SocketSlotType[i] != 0)
			{
				lpBonus->SocketSlotCount++;
			}
		}

		// every 6 options: weapon attack, weapon skill, staff attack, staff skill, defense, max life
		switch (lpBonus->OptionIndex % 6)
		{
			case 0:
			case 2:	lpBonus->EffectType = SEED_EFFECT_TYPE_MIN_MAX_ATTACK_POWER;	break;
			case 1:
			case 3:	lpBonus->EffectType = SEED_EFFECT_TYPE_ATTACK_SKILL_POWER;		break;
			case 4:	lpBonus->EffectType = SEED_EFFECT_TYPE_BLOCK_POWER;				break;
			case 5:	lpBonus->EffectType = SEED_EFFECT_TYPE_MAX_HP_INC;				break;
		}
	}

	for (pugi::xml_node option = main.child("SocketBonusItemType").child("Option"); option; option = option.next_sibling())
	{
		LPBONUS_SOCKET_OPTION lpBonus = this->GetBonusSocketOption(option.attribute("Index").as_int());

		if (lpBonus == NULL)
		{
			continue;
		}

		for (int i = 0; i < MAX_BONUS_SOCKET_ITEM_KIND; i++)
		{
			sprintf(szName, "KindB_%d", i + 1);
			lpBonus->ItemKind[i] = option.attribute(szName).as_int(-1);
		}
	}

	int iSetCount = 0;

	for (pugi::xml_node option = main.child("SpecialOptionSettings").child("Option"); option && iSetCount < MAX_SET_SOCKET_OPTION; option = option.next_sibling())
	{
		SET_SOCKET_OPTION * lpSet = &this->m_SetSocketOptionData[iSetCount++];

		lpSet->OptionIndex = option.attribute("Index").as_int();
		lpSet->OptionValueType = option.attribute("BonusType").as_int();
		lpSet->OptionValue = option.attribute("BonusValue").as_int();
		lpSet->ExtractRate = option.attribute("BonusRate").as_int();
		lpSet->SeedTypeTable[0] = option.attribute("SeedCountFire").as_int();
		lpSet->SeedTypeTable[1] = option.attribute("SeedCountWater").as_int();
		lpSet->SeedTypeTable[2] = option.attribute("SeedCountIce").as_int();
		lpSet->SeedTypeTable[3] = option.attribute("SeedCountWind").as_int();
		lpSet->SeedTypeTable[4] = option.attribute("SeedCountLight").as_int();
		lpSet->SeedTypeTable[5] = option.attribute("SeedCountEarth").as_int();
		lpSet->EffectType = (lpSet->OptionIndex == SET_OPTION_DOUBLE_DAMAGE_RATE_INC) ? SEED_EFFECT_TYPE_SET_DOUBLE_DAMAGE_RATE_INC : SEED_EFFECT_TYPE_SET_IGNORE_ENERMY_DEFENSE;
	}

	this->LoadScript();
	return true;
}

// dump 1404E4340 (Items\Sockets\SocketSystem.xml)
void CItemSocketOptionSystem::LoadScript()
{
	this->m_mapSocketSlotCountPool.clear();
	this->m_TwoHandWeaponMakeSocketSlotCountPool.InitPool();

	LPSTR pchFileName = g_ConfigRead.GetPath("\\Items\\Sockets\\SocketSystem.xml");

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(pchFileName);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("%s load fail (%s)", pchFileName, res.description());
		return;
	}

	pugi::xml_node main = file.child("SocketSystem");
	pugi::xml_node cost = main.child("SocketMix").child("Cost");

	this->m_TotalWeaponSocketLimit = main.attribute("TotalWeaponSocketLimit").as_int();
	this->m_RequireMoneyForSeedExtract = cost.attribute("ExtractSeedMoney").as_int();
	this->m_RequireMoneyForSeedSphereComposite = cost.attribute("SeedSphereComposite").as_int();
	this->m_RequireMoneyForSeedSphereSet = cost.attribute("SetSeedSphere").as_int();
	this->m_RequireMoneyForSeedSphereRemove = cost.attribute("RemoveSeedSphere").as_int();
	this->m_RequireMoneyForDeleteSocket = cost.attribute("DeleteSocket").as_int();
	this->m_RemoveSeedSphereRate = main.child("SocketMix").child("SuccessRate").attribute("RemoveSeedSphere").as_int();

	char szName[16];
	pugi::xml_node socketrate = main.child("SocketRateSettings");

	for (pugi::xml_node socket = socketrate.child("Socket"); socket; socket = socket.next_sibling())
	{
		TRandomPoolMgr Pool;
		int ItemCat = socket.attribute("CatID").as_int();
		int iMaxCount = (ItemCat == 20) ? 3 : 5;	// necklaces have 3 slots

		for (int i = 0; i < iMaxCount; i++)
		{
			sprintf(szName, "Count%d", i + 1);
			Pool.AddValue(i + 1, socket.attribute(szName).as_int());
		}

		this->m_mapSocketSlotCountPool.insert(std::pair<int, TRandomPoolMgr>(ItemCat, Pool));
	}

	pugi::xml_node twohand = socketrate.child("TwoHandWeapons");

	for (int i = 0; i < 5; i++)
	{
		sprintf(szName, "Count%d", i + 1);
		this->m_TwoHandWeaponMakeSocketSlotCountPool.AddValue(i + 1, twohand.attribute(szName).as_int());
	}
}

bool CItemSocketOptionSystem::IsEnableSocketItem(CItem *lpItemData)
{
	if (lpItemData == NULL)	return false;

	if (lpItemData->IsItem() == FALSE)	return false;

	return IsEnableSocketItem(lpItemData->m_Type);
}

bool CItemSocketOptionSystem::IsEnableSocketItem(int iItemCode)
{
	return GetItemGroup(iItemCode) == ITEMTYPE_SOCKET;
}

// dump 1406BE1D0: the socket necklaces (20,39..42) have 3 slots
BYTE CItemSocketOptionSystem::GetSlotCount(int ItemCode)
{
	if (ItemCode >= ITEMGET(20,39) && ItemCode <= ITEMGET(20,42))
	{
		return 3;
	}

	return 5;
}

// dump 1404E6AC0: raw 10-bit slot value (254 / 255 = empty / no slot)
WORD CItemSocketOptionSystem::GetSocketSlot(CItem* lpItemData, BYTE btSlot)
{
	WORD wLow = lpItemData->m_SocketOption[btSlot];
	WORD wHigh = 0;

	switch (btSlot)
	{
		case 0:	wHigh = (lpItemData->m_SetOption & 0xC0) << 2;	break;
		case 1:	wHigh = (lpItemData->m_SetOption & 0x30) << 4;	break;
		case 2:	wHigh = (lpItemData->m_SetOption & 0x0C) << 6;	break;
		case 3:	wHigh = (lpItemData->m_SetOption & 0x03) << 8;	break;
		case 4:	wHigh = (lpItemData->m_NewOption & 0x30) << 4;	break;
		default:	return SOCKET_SLOT_NONE;
	}

	return wLow | wHigh;
}

// dump 1404E6A40
void CItemSocketOptionSystem::SetSocketSlotRaw(CItem* lpItemData, BYTE btSlot, WORD wRaw)
{
	lpItemData->m_SocketOption[btSlot] = wRaw & 0xFF;

	switch (btSlot)
	{
		case 0:	lpItemData->m_SetOption = (lpItemData->m_SetOption & 0x3F) | ((wRaw >> 2) & 0xC0);	break;
		case 1:	lpItemData->m_SetOption = (lpItemData->m_SetOption & 0xCF) | ((wRaw >> 4) & 0x30);	break;
		case 2:	lpItemData->m_SetOption = (lpItemData->m_SetOption & 0xF3) | ((wRaw >> 6) & 0x0C);	break;
		case 3:	lpItemData->m_SetOption = (lpItemData->m_SetOption & 0xFC) | ((wRaw >> 8) & 0x03);	break;
		case 4:	lpItemData->m_NewOption = (lpItemData->m_NewOption & 0xCF) | ((wRaw >> 4) & 0x30);	break;
	}
}

// dump 1404E6C90 / 1404E50A0: the seed sphere index of the slot
WORD CItemSocketOptionSystem::GetSeedSphereIndex(CItem* lpItemData, BYTE btSlot)
{
	WORD wRaw = this->GetSocketSlot(lpItemData, btSlot);

	if (wRaw == SOCKET_SLOT_EMPTY || wRaw == SOCKET_SLOT_NONE)
	{
		return SEED_SPHERE_INDEX_NONE;
	}

	return (wRaw > 0xFF) ? (wRaw - 2) : wRaw;
}

bool CItemSocketOptionSystem::IsSeedSphereSlot(CItem* lpItemData, BYTE btSlot)
{
	return this->GetSeedSphereIndex(lpItemData, btSlot) != SEED_SPHERE_INDEX_NONE;
}

// local integration of the cmov of 1404E4A46 / 1404E4B16 / 1404E4BF0: ITEMGET(0,20) has 3 socket slots, the others 5
int CItemSocketOptionSystem::GetSocketSlotLimit(CItem *lpItemData)
{
	return (lpItemData->m_Type == ITEMGET(0, 20)) ? 3 : 5;
}

// dump 1404E4A20: 0 for an item that is not a socket item
BYTE CItemSocketOptionSystem::GetEmptySlotCount(CItem *lpItemData)
{
	BYTE btEmptySlotCount = 0;

	if (this->IsEnableSocketItem(lpItemData) == false)
	{
		return 0;
	}

	int iSlotLimit = this->GetSocketSlotLimit(lpItemData);

	for (int i = 0; i < iSlotLimit; i++)
	{
		if (this->GetSocketSlot(lpItemData, i) == SOCKET_SLOT_EMPTY)
		{
			btEmptySlotCount++;
		}
	}

	return btEmptySlotCount;
}

// dump 1404E4BC0: only the slots of the item are copied (3 for ITEMGET(0,20))
void CItemSocketOptionSystem::GetSocketOption(CItem *lpItemData, BYTE *pbSocketOption, BYTE& pbSocketBonusOption)
{
	if (lpItemData == NULL)	return;

	if (lpItemData->IsItem() == FALSE ||
		IsEnableSocketItem(lpItemData) == false) return;

	int iSlotLimit = this->GetSocketSlotLimit(lpItemData);

	for (int i = 0; i < iSlotLimit; i++)
	{
		pbSocketOption[i] = lpItemData->m_SocketOption[i];
	}

	pbSocketBonusOption = lpItemData->m_BonusSocketOption;
}

bool CItemSocketOptionSystem::IsSocketItem(CItem *lpItemData)
{
	if (lpItemData == NULL)	return false;

	if (lpItemData->IsItem() == FALSE)	return false;

	if (!IsEnableSocketItem(lpItemData))		return false;

	for (int i = 0; i < 5; i++ )
	{
		if (this->GetSocketSlot(lpItemData, i) != SOCKET_SLOT_NONE)	return true;
	}

	return false;
}

// dump 1404E4C70
bool CItemSocketOptionSystem::IsSeedItem(int ItemCode)
{
	return ItemCode >= ITEMGET(12,60) && ItemCode <= ITEMGET(12,65);
}

// dump 1404E4CB0: only the sphere (12,70), the higher levels come from SeedSphere_Upgrade.xml
bool CItemSocketOptionSystem::IsSphereItem(int ItemCode)
{
	return ItemCode == ITEMGET(12,70);
}

// dump 1404E4CC0
bool CItemSocketOptionSystem::IsSeedSphereItem(int ItemCode)
{
	return (ItemCode >= ITEMGET(12,100) && ItemCode <= ITEMGET(12,129)) || (ItemCode >= ITEMGET(12,311) && ItemCode <= ITEMGET(12,400));
}

// dump 1404E4E40: sphere level 1..20 of a seed sphere item
BYTE CItemSocketOptionSystem::GetSeedSphereItemLevel(int ItemCode)
{
	if (this->IsSeedSphereItem(ItemCode) == false)
	{
		return 0;
	}

	int iIndex = ITEM_GET_INDEX(ItemCode);

	if (iIndex >= 311)
	{
		return (iIndex - 311) / 6 + 6;
	}

	return (iIndex - 100) / 6 + 1;
}

BYTE CItemSocketOptionSystem::GetSeedSphereItemType(int ItemCode)
{
	if (this->IsSeedSphereItem(ItemCode) == false)
	{
		return SEED_TYPE_NONE;
	}

	int iIndex = ITEM_GET_INDEX(ItemCode);

	return ((iIndex >= 311) ? (iIndex - 311) : (iIndex - 100)) % 6 + 1;
}

// S22 IGC.GameServer_R_dump.exe sub_1404E4D00 (registry name GetSeedIndexByType): seed data by ItemCode (+0x54) and level (+2)
BYTE CItemSocketOptionSystem::GetSeedIndex(int ItemCode, BYTE ItemLevel)
{
	for (int i = 0; i < MAX_SEED_OPTION; i++)
	{
		if (this->m_SeedData[i].m_ItemCode == ItemCode && this->m_SeedData[i].m_ItemLevel == ItemLevel)
		{
			return this->m_SeedData[i].m_SeedIndex;
		}
	}

	return 0xFF;
}

// local helper: seed data by seed type and level (the dump 1404E4D00 search by ItemCode is GetSeedIndex)
BYTE CItemSocketOptionSystem::GetSeedIndexByType(BYTE btSeedType, BYTE ItemLevel)
{
	for (int i = 0; i < MAX_SEED_OPTION; i++)
	{
		if (this->m_SeedData[i].m_SeedType == btSeedType && this->m_SeedData[i].m_ItemLevel == ItemLevel)
		{
			return this->m_SeedData[i].m_SeedIndex;
		}
	}

	return 0xFF;
}

// dump 1404E4D40: a socket item can hold each seed option once
bool CItemSocketOptionSystem::CheckItemForSameSeedType(CItem *lpItemData, WORD wSeedSphereIndex)
{
	if (!IsEnableSocketItem(lpItemData) || wSeedSphereIndex == SEED_SPHERE_INDEX_NONE)	return false;

	BYTE btSlotCount = this->GetSlotCount(lpItemData->m_Type);

	for (int i = 0; i < btSlotCount; i++ )
	{
		WORD wIndex = this->GetSeedSphereIndex(lpItemData, i);

		if (wIndex != SEED_SPHERE_INDEX_NONE && (wIndex % 50) == (wSeedSphereIndex % 50))	return false;
	}

	return true;
}

// dump 1404E4E40
WORD CItemSocketOptionSystem::GetSeedSphereIndexForItemCode(int ItemCode, BYTE ItemLevel)
{
	BYTE btSphereLevel = this->GetSeedSphereItemLevel(ItemCode);
	BYTE btSeedIndex = this->GetSeedIndexByType(this->GetSeedSphereItemType(ItemCode), ItemLevel);

	if (btSphereLevel == 0 || btSeedIndex == 0xFF)
	{
		return SEED_SPHERE_INDEX_NONE;
	}

	return (btSphereLevel - 1) * 50 + btSeedIndex;
}

DWORD CItemSocketOptionSystem::GetSeedSphereValue(WORD wSeedSphereIndex)
{
	CSeedSphereItem SeedSphere;

	if (this->MakeSeedSphere(&SeedSphere, wSeedSphereIndex % 50, wSeedSphereIndex / 50 + 1) == false)	return 0;

	return ItemAttribute[SeedSphere.GetItemCode()].BuyMoney;
}

// dump 1404E4F50: weapons take fire / ice / lightning, armors and necklaces water / wind / earth
bool CItemSocketOptionSystem::CheckSetSeedSphereItemType(CItem *lpItemData, WORD wSeedSphereIndex)
{
	if (!IsEnableSocketItem(lpItemData))	return false;

	BYTE btItemType = ITEM_GET_TYPE(lpItemData->m_Type);
	BYTE btSeedSphereType = this->GetSocketType(wSeedSphereIndex);

	if (btItemType <= 5)
	{
		return btSeedSphereType == SEED_TYPE_FIRE || btSeedSphereType == SEED_TYPE_ICE || btSeedSphereType == SEED_TYPE_LIGHTNING;
	}

	if ((btItemType >= 6 && btItemType <= 11) || btItemType == 20)
	{
		return btSeedSphereType == SEED_TYPE_WATER || btSeedSphereType == SEED_TYPE_WIND || btSeedSphereType == SEED_TYPE_EARTH;
	}

	return false;
}

bool CItemSocketOptionSystem::MakeSeedSphere(CSeedSphereItem *lpSeedSphere, BYTE btSeedIndex, BYTE btSphereLevel)
{
	CSeedItem* lpSeedData = this->GetSeedData(btSeedIndex);

	if (lpSeedData == NULL)	return false;

	return lpSeedSphere->SetOption(lpSeedData, btSphereLevel);
}

CSeedItem * CItemSocketOptionSystem::GetSeedData(BYTE btSeedIndex)
{
	for (int i = 0; i < MAX_SEED_OPTION; i++)
	{
		if (this->m_SeedData[i].m_SeedType != SEED_TYPE_NONE && this->m_SeedData[i].m_SeedIndex == btSeedIndex)
		{
			return &this->m_SeedData[i];
		}
	}

	return NULL;
}

BYTE CItemSocketOptionSystem::GetExtractSeed()
{
	return this->m_SeedExtractPool.GetRandomValue(eRANDOMPOOL_BY_WEIGHT);
}

// dump 1404E5070
BYTE CItemSocketOptionSystem::GetSocketType(WORD wSeedSphereIndex)
{
	if (wSeedSphereIndex == SEED_SPHERE_INDEX_NONE)	return SEED_TYPE_NONE;

	CSeedItem* lpSeedData = this->GetSeedData(wSeedSphereIndex % 50);

	if (lpSeedData == NULL)	return SEED_TYPE_NONE;

	return lpSeedData->m_SeedType;
}

// sphere level - 1 (0..19)
int CItemSocketOptionSystem::GetSeedSphereLevel(WORD wSeedSphereIndex)
{
	return wSeedSphereIndex / 50;
}

BONUS_SOCKET_OPTION * CItemSocketOptionSystem::GetBonusSocketOption(BYTE btBonusSocketOptionIndex)
{
	for (int i = 0 ; i < MAX_BONUS_SOCKET_OPTION; i++)
	{
		if (this->m_BonusSocketOptionData[i].OptionIndex == btBonusSocketOptionIndex)
		{
			return &this->m_BonusSocketOptionData[i];
		}
	}

	return NULL;
}

// dump 1404E5130: bStat (r8d) picks sub_1404E5860 (earth stat seeds, stat phase) or SetEffect (the rest). With bStat the dump
// also calls SetRequireStatOption 1404E62D0 on every equipped socket item; that is not reproduced: 1404E62D0 adds to
// m_HJOpStrength / m_HJOpDexterity, which only CItem::Convert resets, so each CalcCharacter would raise the requirement
// reduction again (original defect). Convert (zzzitem.cpp) already applies it once per item
int CItemSocketOptionSystem::ApplySeedSphereEffect(LPOBJECTSTRUCT lpObj, bool bStat)
{
	int iTotalSeedSphereCount = 0;
	CSeedSphereItem SeedSphere;

	for (int iEquip = 0; iEquip < INVETORY_WEAR_SIZE; iEquip++)
	{
		CItem * lpItem = &lpObj->pInventory[iEquip];

		if (!IsEnableSocketItem(lpItem) || lpItem->m_IsValidItem == false)	continue;

		BYTE btSlotCount = this->GetSlotCount(lpItem->m_Type);

		for (int i = 0; i < btSlotCount; i++)
		{
			WORD wSeedSphereIndex = this->GetSeedSphereIndex(lpItem, i);

			if (wSeedSphereIndex == SEED_SPHERE_INDEX_NONE)
			{
				continue;
			}

			BYTE SeedIndex = wSeedSphereIndex % 50;

			if (!this->MakeSeedSphere(&SeedSphere, SeedIndex, wSeedSphereIndex / 50 + 1))	continue;

			if (bStat == true)
			{
				this->SetStatEffect(lpObj, SOCKET_OPTION_TYPE_SEED, SeedIndex, SeedSphere.m_SeedOptionValueType, SeedSphere.m_SeedOptionValue);
			}
			else
			{
				this->SetEffect(lpObj, SOCKET_OPTION_TYPE_SEED, SeedIndex, SeedSphere.m_SeedOptionValueType, SeedSphere.m_SeedOptionValue);
			}

			iTotalSeedSphereCount++;
		}
	}

	return iTotalSeedSphereCount;
}

// dump CItemSocketOptionSystem::ApplyBonusOptionEffect 1404E52D0
void CItemSocketOptionSystem::ApplyBonusOptionEffect(LPOBJECTSTRUCT lpObj)
{
	for (int iEquip = 0; iEquip < INVETORY_WEAR_SIZE; iEquip++)
	{
		if (!IsEnableSocketItem(&lpObj->pInventory[iEquip]))	continue;

		BYTE btBonusSocketIndex = lpObj->pInventory[iEquip].m_BonusSocketOption;

		if (btBonusSocketIndex == 0xFF || btBonusSocketIndex == 0xFE)
		{
			continue;
		}

		LPBONUS_SOCKET_OPTION lpBonusOptionData = this->GetBonusSocketOption(btBonusSocketIndex);

		if (lpBonusOptionData == NULL)	continue;

		this->SetEffect(lpObj, SOCKET_OPTION_TYPE_BONUS, lpBonusOptionData->EffectType, lpBonusOptionData->OptionValueType, lpBonusOptionData->OptionValue);
	}
}

// dump 1404E53B0: special options by the seed elements of all the equipment
void CItemSocketOptionSystem::ApplySetOptionEffect(LPOBJECTSTRUCT lpObj)
{
	if (lpObj->Type != OBJ_USER)
	{
		return;
	}

	BYTE btTotalSeedTypeList[SEED_TYPE_MAX];
	memset(btTotalSeedTypeList, 0, sizeof(btTotalSeedTypeList));

	for (int iUserSocketIndex = 0; iUserSocketIndex < MAX_SEED_OPTION_LIST; iUserSocketIndex++)
	{
		if (lpObj->m_PlayerData->m_SeedOptionList[iUserSocketIndex].m_SocketOptionIndex == 0xFF)	break;

		BYTE btSeedType = this->GetSocketType(lpObj->m_PlayerData->m_SeedOptionList[iUserSocketIndex].m_SocketOptionIndex);

		if (btSeedType == SEED_TYPE_NONE)	break;

		btTotalSeedTypeList[btSeedType - 1] += lpObj->m_PlayerData->m_SeedOptionList[iUserSocketIndex].m_SocketOptionCount;
	}

	for (int iSetOptionIndex = 0; iSetOptionIndex < MAX_SET_SOCKET_OPTION; iSetOptionIndex++)
	{
		BYTE btMatchedCount = 0;

		for (int i = 0; i < 6; i++)
		{
			if (this->m_SetSocketOptionData[iSetOptionIndex].SeedTypeTable[i] <= btTotalSeedTypeList[i])
			{
				btMatchedCount++;
			}
		}

		if (btMatchedCount == 6)
		{
			this->SetEffect(lpObj, SOCKET_OPTION_TYPE_SET, this->m_SetSocketOptionData[iSetOptionIndex].EffectType,
				this->m_SetSocketOptionData[iSetOptionIndex].OptionValueType, this->m_SetSocketOptionData[iSetOptionIndex].OptionValue);
		}
	}
}

// dump 1404E5560: CalcCharacter calls it twice, 14057C863 in the stat phase (r8d 1) and 140581E20 after ApplyFor380Option (r8d 0);
// the bonus and set options only in the second one
bool CItemSocketOptionSystem::SetApplySocketEffect(LPOBJECTSTRUCT lpObj, bool bStat)
{
	if (lpObj == NULL)	return false;

	if (lpObj->Type != OBJ_USER ||
		lpObj->Connected < PLAYER_PLAYING)	return false;

	this->SetClearSocketEffect(lpObj);

	if (this->ApplySeedSphereEffect(lpObj, bStat) <= 0)	return false;

	if (bStat == false)
	{
		this->ApplyBonusOptionEffect(lpObj);
		this->ApplySetOptionEffect(lpObj);
	}

	return true;
}

// dump 1404E55D0
void CItemSocketOptionSystem::SetClearSocketEffect(LPOBJECTSTRUCT lpObj)
{
	if (lpObj == NULL)	return;

	if (lpObj->Type != OBJ_USER ||
		lpObj->Connected < PLAYER_PLAYING)	return;

	this->ClearUserData(lpObj);

	lpObj->m_PlayerData->m_btRefillHPSocketOption = 0;
	lpObj->m_PlayerData->m_btRefillMPSocketOption = 0;
	lpObj->m_PlayerData->m_wSocketOptionMonsterDieGetHp = 0;
	lpObj->m_PlayerData->m_wSocketOptionMonsterDieGetMana = 0;
	lpObj->m_PlayerData->m_btAGReduceRate = 0;
}

// dump 1404E56E0: the earth seeds 34..40 (stats) are not applied here, the stat phase applies them (SetStatEffect 1404E5860);
// the list still records them
void CItemSocketOptionSystem::SetEffect(LPOBJECTSTRUCT lpObj, BYTE btOptionType, BYTE btEffectType, BYTE btEffectValueType, WORD wEffectValue)
{
	if (btEffectType <= 9)
	{
		this->_SetFireEffect(lpObj, btEffectType, btEffectValueType, wEffectValue);
	}
	else if (btEffectType >= 10 && btEffectType <= 15)
	{
		this->_SetWaterEffect(lpObj, btEffectType, btEffectValueType, wEffectValue);
	}
	else if (btEffectType >= 16 && btEffectType <= 20)
	{
		this->_SetIceEffect(lpObj, btEffectType, btEffectValueType, wEffectValue);
	}
	else if (btEffectType >= 21 && btEffectType <= 28)
	{
		this->_SetWindEffect(lpObj, btEffectType, btEffectValueType, wEffectValue);
	}
	else if (btEffectType >= 29 && btEffectType <= 33)
	{
		this->_SetThunderEffect(lpObj, btEffectType, btEffectValueType, wEffectValue);
	}
	else if (btEffectType >= 44 && btEffectType <= 45)
	{
		this->_SetSetEffect(lpObj, btEffectType, btEffectValueType, wEffectValue);
	}

	this->AddSeedOptionList(lpObj, btEffectType, btEffectValueType, wEffectValue);
}

// S22 IGC.GameServer_R_dump.exe sub_1404E5860: stat phase of the seeds, only the earth seeds 34..40 change the stats, then the
// same option list as SetEffect 1404E56E0
void CItemSocketOptionSystem::SetStatEffect(LPOBJECTSTRUCT lpObj, BYTE btOptionType, BYTE btEffectType, BYTE btEffectValueType, WORD wEffectValue)
{
	if (btEffectType >= 34 && btEffectType <= 40)
	{
		this->_SetEarthEffect(lpObj, btEffectType, btEffectValueType, wEffectValue);
	}

	this->AddSeedOptionList(lpObj, btEffectType, btEffectValueType, wEffectValue);
}

// Local integration: the option list loop shared by SetEffect 1404E57A3 and sub_1404E5860 1404E589C (46 entries of PlayerData+0x18C)
void CItemSocketOptionSystem::AddSeedOptionList(LPOBJECTSTRUCT lpObj, BYTE btEffectType, BYTE btEffectValueType, WORD wEffectValue)
{
	for (int i = 0; i < MAX_SEED_OPTION_LIST; i++)
	{
		if (lpObj->m_PlayerData->m_SeedOptionList[i].m_SocketOptionIndex == btEffectType &&
			lpObj->m_PlayerData->m_SeedOptionList[i].m_SocketOptionValueType == btEffectValueType)
		{
			lpObj->m_PlayerData->m_SeedOptionList[i].m_SocketOptionValue += wEffectValue;
			lpObj->m_PlayerData->m_SeedOptionList[i].m_SocketOptionCount++;
			break;
		}

		if (lpObj->m_PlayerData->m_SeedOptionList[i].m_SocketOptionIndex == 0xFF)
		{
			lpObj->m_PlayerData->m_SeedOptionList[i].m_SocketOptionIndex = btEffectType;
			lpObj->m_PlayerData->m_SeedOptionList[i].m_SocketOptionValueType = btEffectValueType;
			lpObj->m_PlayerData->m_SeedOptionList[i].m_SocketOptionValue = wEffectValue;
			lpObj->m_PlayerData->m_SeedOptionList[i].m_SocketOptionCount = 1;
			break;
		}
	}
}

// dump 1404E5950
void CItemSocketOptionSystem::_SetFireEffect(LPOBJECTSTRUCT lpObj, BYTE btEffectType, BYTE btEffectValueType, WORD wEffectValue)
{
	int iCalcEffectValue = 0;

	switch (btEffectType)
	{
	case SEED_EFFECT_TYPE_ATTACK_POWER:
		{
			iCalcEffectValue = this->CalcEffectValue(lpObj->Level + lpObj->m_PlayerData->MasterLevel, wEffectValue, btEffectValueType);
			lpObj->m_AttackDamageMaxLeft += iCalcEffectValue;
			lpObj->m_AttackDamageMinLeft += iCalcEffectValue;
			lpObj->m_AttackDamageMaxRight += iCalcEffectValue;
			lpObj->m_AttackDamageMinRight += iCalcEffectValue;
			lpObj->m_MagicDamageMin += iCalcEffectValue;
			lpObj->m_MagicDamageMax += iCalcEffectValue;
		}
		break;
	case SEED_EFFECT_TYPE_ATTACK_SPEED:
		{
			lpObj->m_AttackSpeed += this->CalcEffectValue(lpObj->m_AttackSpeed, wEffectValue, btEffectValueType);
			lpObj->m_MagicSpeed += this->CalcEffectValue(lpObj->m_MagicSpeed, wEffectValue, btEffectValueType);
		}
		break;
	case SEED_EFFECT_TYPE_MAX_ATTACK_POWER:
		{
			lpObj->m_AttackDamageMaxLeft += this->CalcEffectValue(lpObj->m_AttackDamageMaxLeft, wEffectValue, btEffectValueType);
			lpObj->m_AttackDamageMaxRight += this->CalcEffectValue(lpObj->m_AttackDamageMaxRight, wEffectValue, btEffectValueType);
			lpObj->m_MagicDamageMax += this->CalcEffectValue(lpObj->m_MagicDamageMax, wEffectValue, btEffectValueType);
		}
		break;
	case SEED_EFFECT_TYPE_MIN_ATTACK_POWER:
		{
			lpObj->m_AttackDamageMinLeft += this->CalcEffectValue(lpObj->m_AttackDamageMinLeft, wEffectValue, btEffectValueType);
			lpObj->m_AttackDamageMinRight += this->CalcEffectValue(lpObj->m_AttackDamageMinRight, wEffectValue, btEffectValueType);
			lpObj->m_MagicDamageMin += this->CalcEffectValue(lpObj->m_MagicDamageMin, wEffectValue, btEffectValueType);
		}
		break;
	case SEED_EFFECT_TYPE_MIN_MAX_ATTACK_POWER:
		{
			lpObj->m_AttackDamageMaxLeft += this->CalcEffectValue(lpObj->m_AttackDamageMaxLeft, wEffectValue, btEffectValueType);
			lpObj->m_AttackDamageMinLeft += this->CalcEffectValue(lpObj->m_AttackDamageMinLeft, wEffectValue, btEffectValueType);
			lpObj->m_AttackDamageMaxRight += this->CalcEffectValue(lpObj->m_AttackDamageMaxRight, wEffectValue, btEffectValueType);
			lpObj->m_AttackDamageMinRight += this->CalcEffectValue(lpObj->m_AttackDamageMinRight, wEffectValue, btEffectValueType);
			lpObj->m_MagicDamageMin += this->CalcEffectValue(lpObj->m_MagicDamageMin, wEffectValue, btEffectValueType);
			lpObj->m_MagicDamageMax += this->CalcEffectValue(lpObj->m_MagicDamageMax, wEffectValue, btEffectValueType);
		}
		break;
	case SEED_EFFECT_TYPE_REDUCE_AG_RATE:
		{
			lpObj->m_PlayerData->m_btAGReduceRate += wEffectValue;

			if (lpObj->m_PlayerData->m_btAGReduceRate > 100)
			{
				lpObj->m_PlayerData->m_btAGReduceRate = 100;
			}
		}
		break;
	}
}

// dump 1404E5C00
void CItemSocketOptionSystem::_SetWaterEffect(LPOBJECTSTRUCT lpObj, BYTE btEffectType, BYTE btEffectValueType, WORD wEffectValue)
{
	switch (btEffectType)
	{
	case SEED_EFFECT_TYPE_SUCCESS_BLOCK:
		lpObj->m_SuccessfulBlocking += this->CalcEffectValue(lpObj->m_SuccessfulBlocking, wEffectValue, btEffectValueType);
		break;
	case SEED_EFFECT_TYPE_BLOCK_POWER:
		lpObj->m_Defense += this->CalcEffectValue(lpObj->m_Defense, wEffectValue, btEffectValueType);
		lpObj->m_MagicDefense += this->CalcEffectValue(lpObj->m_MagicDefense, wEffectValue, btEffectValueType);
		break;
	case SEED_EFFECT_TYPE_SHIELD_BLOCK_POWER:
		lpObj->m_PlayerData->SetOpImproveSheldDefence += wEffectValue;
		break;
	case SEED_EFFECT_TYPE_REDUCE_DAMAGE:
		lpObj->DamageMinus += wEffectValue;
		break;
	case SEED_EFFECT_TYPE_REFLECT_DAMAGE:
		lpObj->DamageReflect += wEffectValue;
		break;
	}
}

// dump 1404E5D00
void CItemSocketOptionSystem::_SetIceEffect(LPOBJECTSTRUCT lpObj, BYTE btEffectType, BYTE btEffectValueType, WORD wEffectValue)
{
	switch (btEffectType)
	{
	case SEED_EFFECT_TYPE_MONSTER_KILL_REFILL_HP:
		lpObj->m_PlayerData->m_wSocketOptionMonsterDieGetHp += this->CalcEffectValue(lpObj->MaxLife + lpObj->AddLife, wEffectValue, btEffectValueType);
		break;
	case SEED_EFFECT_TYPE_MONSTER_KILL_REFILL_MP:
		lpObj->m_PlayerData->m_wSocketOptionMonsterDieGetMana += this->CalcEffectValue(lpObj->MaxMana + lpObj->AddMana, wEffectValue, btEffectValueType);
		break;
	case SEED_EFFECT_TYPE_ATTACK_SKILL_POWER:
		lpObj->m_PlayerData->SetOpAddSkillAttack += this->CalcEffectValue(lpObj->m_PlayerData->SetOpAddSkillAttack + lpObj->m_PlayerData->m_wErrtelSetOption[ERRTEL_SET_ATTACK], wEffectValue, btEffectValueType);	// dump 1404E5D44
		break;
	case SEED_EFFECT_TYPE_ATTACK_ACCURACY:
		lpObj->m_AttackRating += wEffectValue;
		break;
	}
}

// dump 1404E5DE0
void CItemSocketOptionSystem::_SetWindEffect(LPOBJECTSTRUCT lpObj, BYTE btEffectType, BYTE btEffectValueType, WORD wEffectValue)
{
	switch (btEffectType)
	{
	case SEED_EFFECT_TYPE_REFILL_HP_INC:
		lpObj->m_PlayerData->m_btRefillHPSocketOption += this->CalcEffectValue(lpObj->MaxLife + lpObj->AddLife, wEffectValue, btEffectValueType);
		break;
	case SEED_EFFECT_TYPE_MAX_HP_INC:
		lpObj->AddLife += this->CalcEffectValue(lpObj->MaxLife, wEffectValue, btEffectValueType);
		GSProtocol.GCReFillSend(lpObj->m_Index,(lpObj->AddLife+lpObj->MaxLife),0xFE,0,(lpObj->iMaxShield+lpObj->iAddShield));
		GSProtocol.GCReFillSend(lpObj->m_Index,lpObj->Life,0xFF,0,lpObj->iShield);
		break;
	case SEED_EFFECT_TYPE_MAX_MP_INC:
		lpObj->AddMana += this->CalcEffectValue(lpObj->MaxMana, wEffectValue, btEffectValueType);
		GSProtocol.GCManaSend(lpObj->m_Index,(lpObj->AddMana+lpObj->MaxMana),0xFE,0,(lpObj->MaxBP+lpObj->AddBP));
		GSProtocol.GCManaSend(lpObj->m_Index,lpObj->Mana,0xFF,0,lpObj->BP);
		break;
	case SEED_EFFECT_TYPE_REFILL_MP_INC:
		lpObj->m_PlayerData->m_btRefillMPSocketOption += this->CalcEffectValue(lpObj->MaxMana + lpObj->AddMana, wEffectValue, btEffectValueType);
		break;
	case SEED_EFFECT_TYPE_MAX_AG_INC:
		lpObj->AddBP += this->CalcEffectValue(lpObj->MaxBP, wEffectValue, btEffectValueType);
		GSProtocol.GCManaSend(lpObj->m_Index,(lpObj->AddMana+lpObj->MaxMana),0xFE,0,(lpObj->MaxBP+lpObj->AddBP));
		GSProtocol.GCManaSend(lpObj->m_Index,lpObj->Mana,0xFF,0,lpObj->BP);
		break;
	case SEED_EFFECT_TYPE_REFILL_AG_INC:
		lpObj->m_PlayerData->SetOpIncAGValue += this->CalcEffectValue(lpObj->m_PlayerData->SetOpIncAGValue, wEffectValue, btEffectValueType);
		break;
	case SEED_EFFECT_TYPE_MONSTER_KILL_ZEN_INC:
		lpObj->MonsterDieGetMoney += wEffectValue;
		break;
	}
}

// dump 1404E5FE0
void CItemSocketOptionSystem::_SetThunderEffect(LPOBJECTSTRUCT lpObj, BYTE btEffectType, BYTE btEffectValueType, WORD wEffectValue)
{
	switch (btEffectType)
	{
	case SEED_EFFECT_TYPE_EXCELLENT_DAMAGE_INC:
		lpObj->m_PlayerData->SetOpAddExDamage += this->CalcEffectValue(lpObj->m_PlayerData->SetOpAddExDamage, wEffectValue, btEffectValueType);
		break;
	case SEED_EFFECT_TYPE_EXCELLENT_DAMAGE_RATE_INC:
		lpObj->m_ExcelentDamage += wEffectValue;
		break;
	case SEED_EFFECT_TYPE_CRITICAL_DAMAGE_INC:
		lpObj->m_PlayerData->SetOpAddCriticalDamage += this->CalcEffectValue(lpObj->m_PlayerData->SetOpAddCriticalDamage, wEffectValue, btEffectValueType);
		break;
	case SEED_EFFECT_TYPE_CRITICAL_DAMAGE_RATE_INC:
		lpObj->m_CriticalDamage += wEffectValue;
		break;
	}
}

// dump 1404E6080
void CItemSocketOptionSystem::_SetEarthEffect(LPOBJECTSTRUCT lpObj, BYTE btEffectType, BYTE btEffectValueType, WORD wEffectValue)
{
	if (lpObj->Type != OBJ_USER)
	{
		return;
	}

	switch (btEffectType)
	{
	case SEED_EFFECT_TYPE_STRENGTH_INC:
		lpObj->AddStrength += this->CalcEffectValue(lpObj->m_PlayerData->Strength + lpObj->AddStrength, wEffectValue, btEffectValueType);
		break;
	case SEED_EFFECT_TYPE_DEXTERITY_INC:
		{
			int iAddValue = this->CalcEffectValue(lpObj->m_PlayerData->Dexterity + lpObj->AddDexterity, wEffectValue, btEffectValueType);

			EnterCriticalSection(&lpObj->m_PlayerData->AgiCheckCriti);
			lpObj->m_PlayerData->AgilityCheckDelay = GetTickCount();
			lpObj->AddDexterity += iAddValue;
			LeaveCriticalSection(&lpObj->m_PlayerData->AgiCheckCriti);
		}
		break;
	case SEED_EFFECT_TYPE_VITALITY_INC:
		lpObj->AddVitality += this->CalcEffectValue(lpObj->m_PlayerData->Vitality + lpObj->AddVitality, wEffectValue, btEffectValueType);
		break;
	case SEED_EFFECT_TYPE_ENERGY_INC:
		lpObj->AddEnergy += this->CalcEffectValue(lpObj->m_PlayerData->Energy + lpObj->AddEnergy, wEffectValue, btEffectValueType);
		break;
	}
}

// dump 1404E61E0
void CItemSocketOptionSystem::_SetSetEffect(LPOBJECTSTRUCT lpObj, BYTE btEffectType, BYTE btEffectValueType, WORD wEffectValue)
{
	switch (btEffectType)
	{
	case SEED_EFFECT_TYPE_SET_DOUBLE_DAMAGE_RATE_INC:
		lpObj->m_PlayerData->SetOpDoubleDamage += wEffectValue;
		break;
	case SEED_EFFECT_TYPE_SET_IGNORE_ENERMY_DEFENSE:
		lpObj->m_PlayerData->SetOpIgnoreDefense += wEffectValue;
		break;
	}
}

// dump 1404E6220
int CItemSocketOptionSystem::CalcEffectValue(int iInputValue, WORD wEffectValue, BYTE btEffectValueType)
{
	if (wEffectValue == 0)	return 0;

	switch (btEffectValueType)
	{
		case SEED_OPTION_TYPE_VALUE:		return wEffectValue;
		case SEED_OPTION_TYPE_RATE:			return iInputValue * wEffectValue / 100;
		case SEED_OPTION_TYPE_PER_LEVEL:	return iInputValue / 20 / 10 + iInputValue / 20 + iInputValue / 200 * (wEffectValue - 10) - 3;
		case SEED_OPTION_TYPE_PER_HP:
		case SEED_OPTION_TYPE_PER_MP:		return iInputValue / wEffectValue;
	}

	return -1;
}

// dump 1404E62D0
void CItemSocketOptionSystem::SetRequireStatOption(CItem *lpItemdata)
{
	if (lpItemdata == NULL)	return;

	if (lpItemdata->IsItem() == FALSE ||
		!IsSocketItem(lpItemdata))	return;

	CSeedSphereItem SeedSphere;
	BYTE btSlotCount = this->GetSlotCount(lpItemdata->m_Type);

	lpItemdata->m_ImproveDurabilityRate = 0;

	for (int i = 0; i < btSlotCount; i++)
	{
		WORD wSeedSphereIndex = this->GetSeedSphereIndex(lpItemdata, i);

		if (wSeedSphereIndex == SEED_SPHERE_INDEX_NONE)
		{
			continue;
		}

		BYTE SeedIndex = wSeedSphereIndex % 50;

		if (!this->MakeSeedSphere(&SeedSphere, SeedIndex, wSeedSphereIndex / 50 + 1))	continue;

		if (SeedIndex == SEED_EFFECT_TYPE_REQUIRE_STRENGTH_DEC)
		{
			lpItemdata->m_HJOpStrength += this->CalcEffectValue(lpItemdata->m_HJOpStrength, SeedSphere.m_SeedOptionValue, SeedSphere.m_SeedOptionValueType);
		}
		else if (SeedIndex == SEED_EFFECT_TYPE_REQUIRE_DEXTERITY_DEC)
		{
			lpItemdata->m_HJOpDexterity += this->CalcEffectValue(lpItemdata->m_HJOpDexterity, SeedSphere.m_SeedOptionValue, SeedSphere.m_SeedOptionValueType);
		}
		else if (SeedIndex == SEED_EFFECT_TYPE_ITEM_DURABILITY_IMPROVE)
		{
			lpItemdata->m_ImproveDurabilityRate += SeedSphere.m_SeedOptionValue;
		}
	}
}

void CItemSocketOptionSystem::MakeSocketSlot(CItem *lpItemData, BYTE btSocketSlotCount)
{
	BYTE btSlotCount = this->GetSlotCount(lpItemData->m_Type);

	lpItemData->MakeSocketSlot((btSocketSlotCount > btSlotCount) ? btSlotCount : btSocketSlotCount);
}

// dump 1404E65C0
BYTE CItemSocketOptionSystem::GetMakeSocketSlotCount(int iItemCode)
{
	if (ItemAttribute[iItemCode].HaveItemInfo != 1)
	{
		return 0;
	}

	if (ItemAttribute[iItemCode].TwoHand == TRUE && (iItemCode < ITEMGET(4,0) || iItemCode >= ITEMGET(5,0)))	// not the bows
	{
		return this->m_TwoHandWeaponMakeSocketSlotCountPool.GetRandomValue(eRANDOMPOOL_BY_WEIGHT);
	}

	std::map<int, TRandomPoolMgr>::iterator It = this->m_mapSocketSlotCountPool.find(ITEM_GET_TYPE(iItemCode));

	if (It == this->m_mapSocketSlotCountPool.end())
	{
		return 0;
	}

	return It->second.GetRandomValue(eRANDOMPOOL_BY_WEIGHT);
}

// dump 1404E6670
void CItemSocketOptionSystem::ClearUserData(LPOBJECTSTRUCT lpObj)
{
	if (lpObj == NULL)	return;
	if (lpObj->Type != OBJ_USER)	return;

	for (int i = 0; i < MAX_SEED_OPTION_LIST; i++)	lpObj->m_PlayerData->m_SeedOptionList[i].Clear();
	for (int i = 0; i < 7; i++)	lpObj->m_PlayerData->m_BonusOptionList[i].Clear();
	for (int i = 0; i < 2; i++)	lpObj->m_PlayerData->m_SetOptionList[i].Clear();
}

// dump 1404E6CC0: slot 0..4 that is empty (raw 0xFE), then the bonus option by SocketBonusSettings UseLevelBasedSeedOption
// (1404E6D71: 1404E6DB0 when set, 1404E7440 when not)
bool CItemSocketOptionSystem::SetSocketSlot(CItem *lpTargetItem, WORD wSeedSphereIndex, BYTE btSocketSlotIndex)
{
	if (lpTargetItem == NULL)	return false;
	if (lpTargetItem->IsItem() == FALSE)	return false;
	if (IsEnableSocketItem(lpTargetItem) == false)	return false;
	if (btSocketSlotIndex >= 5)	return false;
	if (this->GetSocketSlot(lpTargetItem, btSocketSlotIndex) != SOCKET_SLOT_EMPTY)	return false;

	this->SetSocketSlotRaw(lpTargetItem, btSocketSlotIndex, (wSeedSphereIndex >= 254) ? (wSeedSphereIndex + 2) : wSeedSphereIndex);

	if (this->m_bUseLevelBasedSeedOption == true)
	{
		this->SetLevelBasedBonusSocketOption(lpTargetItem);
	}
	else
	{
		this->SetBonusSocketOption(lpTargetItem);
	}

	return true;
}

// dump 1404E6DB0 (SocketBonusSettings UseLevelBasedSeedOption): the bonus options BonusStartIndex..BonusEndIndex of the
// last tier (0..4) whose SeedMinLevel..SeedMaxLevel hold the seeds of the 3 first slots (option 0 alone when none does).
// First pass: per KindB of the option that is the item KindB, the match count restarts and every slot from the one that
// reaches the ElementType count rolls BonusRate; a failed roll clears the bonus option and ends unless one of the tiers
// 0..3 (not 4, 1404E70CF..1404E70F4) is complete. Second pass (1404E714D): the same with a match count that is never
// reset (dil). A slot whose low byte is 0xFE / 0xFF is skipped as the dump does (1404E6E6D).
bool CItemSocketOptionSystem::SetLevelBasedBonusSocketOption(CItem *lpItemData)
{
	if (lpItemData == NULL)	return false;
	if (lpItemData->IsItem() == FALSE || IsEnableSocketItem(lpItemData) == false)	return false;

	// the dump leaves the type of a skipped slot uninitialized (stack, 1404E6EB2 writes only the seed slots); kept at
	// SEED_TYPE_NONE here, which never matches
	BYTE SeedSphereType[5] = {0};
	int iTierCount[MAX_SOCKET_BONUS_TIER] = {0};

	for (int iSlotIndex = 0; iSlotIndex < 5; iSlotIndex++)
	{
		if (lpItemData->m_SocketOption[iSlotIndex] > 0xFD)
		{
			continue;
		}

		WORD wRaw = this->GetSocketSlot(lpItemData, iSlotIndex);
		WORD wSeedSphereIndex = (wRaw > 0xFF) ? (wRaw - 2) : wRaw;
		int iLevel = this->GetSeedSphereLevel(wSeedSphereIndex);

		SeedSphereType[iSlotIndex] = this->GetSocketType(wSeedSphereIndex);

		for (int iTier = 0; iTier < MAX_SOCKET_BONUS_TIER; iTier++)
		{
			if (iLevel >= this->m_SocketBonusTier[iTier].SeedMinLevel && iLevel <= this->m_SocketBonusTier[iTier].SeedMaxLevel && iSlotIndex < 3)
			{
				iTierCount[iTier]++;
			}
		}
	}

	int iItemKind = ItemAttribute[lpItemData->m_Type].ItemKindB;
	int iStartIndex = 0;
	int iEndIndex = 0;

	for (int iTier = 0; iTier < MAX_SOCKET_BONUS_TIER; iTier++)
	{
		if (iTierCount[iTier] == 3)
		{
			iStartIndex = this->m_SocketBonusTier[iTier].BonusStartIndex;
			iEndIndex = this->m_SocketBonusTier[iTier].BonusEndIndex;
		}
	}

	// the dump reads the options of any configured range; kept inside the 30 options here (an index out of it would read
	// outside m_BonusSocketOptionData)
	if (iStartIndex < 0)	iStartIndex = 0;
	if (iEndIndex >= MAX_BONUS_SOCKET_OPTION)	iEndIndex = MAX_BONUS_SOCKET_OPTION - 1;

	bool bTierComplete = iTierCount[0] == 3 || iTierCount[1] == 3 || iTierCount[2] == 3 || iTierCount[3] == 3;

	for (int iBonusIndex = iStartIndex; iBonusIndex <= iEndIndex; iBonusIndex++)
	{
		LPBONUS_SOCKET_OPTION lpBonus = &this->m_BonusSocketOptionData[iBonusIndex];

		for (int iKind = 0; iKind < MAX_BONUS_SOCKET_ITEM_KIND; iKind++)
		{
			if (lpBonus->ItemKind[iKind] != iItemKind)
			{
				continue;
			}

			BYTE btMatchCount = 0;

			for (int iSlotIndex = 0; iSlotIndex < 5; iSlotIndex++)
			{
				if (lpBonus->SocketSlotType[iSlotIndex] == SeedSphereType[iSlotIndex] && SeedSphereType[iSlotIndex] != SEED_TYPE_NONE)
				{
					btMatchCount++;
				}

				if (btMatchCount < lpBonus->SocketSlotCount)
				{
					continue;
				}

				if (rand() % 100 < lpBonus->ExtractRate)
				{
					lpItemData->m_BonusSocketOption = lpBonus->OptionIndex;
					g_Log.Add("[SocketItem] Set Bonus Socket Option Success - OptionIndex : %d, ItemCode : %d, SocketOption[%d,%d,%d,%d,%d]",
						lpItemData->m_BonusSocketOption, lpItemData->m_Type, this->GetSocketSlot(lpItemData, 0), this->GetSocketSlot(lpItemData, 1),
						this->GetSocketSlot(lpItemData, 2), this->GetSocketSlot(lpItemData, 3), this->GetSocketSlot(lpItemData, 4));
					return true;
				}

				lpItemData->m_BonusSocketOption = 0xFF;

				if (bTierComplete == false)
				{
					return false;
				}
			}
		}
	}

	BYTE btMatchCount = 0;

	for (int iBonusIndex = iStartIndex; iBonusIndex <= iEndIndex; iBonusIndex++)
	{
		LPBONUS_SOCKET_OPTION lpBonus = &this->m_BonusSocketOptionData[iBonusIndex];

		for (int iKind = 0; iKind < MAX_BONUS_SOCKET_ITEM_KIND; iKind++)
		{
			if (lpBonus->ItemKind[iKind] != iItemKind)
			{
				continue;
			}

			for (int iSlotIndex = 0; iSlotIndex < 5; iSlotIndex++)
			{
				if (lpBonus->SocketSlotType[iSlotIndex] == SeedSphereType[iSlotIndex] && SeedSphereType[iSlotIndex] != SEED_TYPE_NONE)
				{
					btMatchCount++;
				}

				if (btMatchCount >= lpBonus->SocketSlotCount && rand() % 100 < lpBonus->ExtractRate)
				{
					lpItemData->m_BonusSocketOption = lpBonus->OptionIndex;
					g_Log.Add("[SocketItem] Set Bonus SocketEx Option Success - OptionIndex : %d, ItemCode : %d, SocketOption[%d,%d,%d,%d,%d]",
						lpItemData->m_BonusSocketOption, lpItemData->m_Type, this->GetSocketSlot(lpItemData, 0), this->GetSocketSlot(lpItemData, 1),
						this->GetSocketSlot(lpItemData, 2), this->GetSocketSlot(lpItemData, 3), this->GetSocketSlot(lpItemData, 4));
					return true;
				}
			}
		}
	}

	lpItemData->m_BonusSocketOption = 0xFF;
	return false;
}

// dump 1404E7440: bonus option by the element pattern of the slots (ElementType1..5 at the same slot) and the item kind;
// options 0..5 for any seed level, 6..29 when the first 3 slots hold seeds of levels 4..7 / 8..10 / 11..15 / 16..20
bool CItemSocketOptionSystem::SetBonusSocketOption(CItem *lpItemData)
{
	if (lpItemData == NULL)	return false;
	if (lpItemData->IsItem() == FALSE || IsEnableSocketItem(lpItemData) == false)	return false;

	BYTE SeedSphereType[5] = {0};
	int iTierCount[4] = {0};

	for (int iSlotIndex = 0; iSlotIndex < 5; iSlotIndex++)
	{
		WORD wSeedSphereIndex = this->GetSeedSphereIndex(lpItemData, iSlotIndex);

		if (wSeedSphereIndex == SEED_SPHERE_INDEX_NONE)
		{
			continue;
		}

		SeedSphereType[iSlotIndex] = this->GetSocketType(wSeedSphereIndex);

		if (iSlotIndex < 3)
		{
			int iLevel = this->GetSeedSphereLevel(wSeedSphereIndex);

			if (iLevel >= 3 && iLevel <= 6)			iTierCount[0]++;
			else if (iLevel >= 7 && iLevel <= 9)	iTierCount[1]++;
			else if (iLevel >= 10 && iLevel <= 14)	iTierCount[2]++;
			else if (iLevel >= 15 && iLevel <= 19)	iTierCount[3]++;
		}
	}

	int iItemKind = ItemAttribute[lpItemData->m_Type].ItemKindB;
	int iTier = -1;

	for (int i = 0; i < 4; i++)
	{
		if (iTierCount[i] == 3)
		{
			iTier = i;
		}
	}

	for (int iBonusIndex = 0; iBonusIndex < 6; iBonusIndex++)
	{
		LPBONUS_SOCKET_OPTION lpBonus = &this->m_BonusSocketOptionData[iBonusIndex];

		if (this->IsBonusSocketMatched(lpBonus, iItemKind, SeedSphereType) == false)
		{
			continue;
		}

		if (rand() % 100 < lpBonus->ExtractRate)
		{
			lpItemData->m_BonusSocketOption = lpBonus->OptionIndex;
			g_Log.Add("[SocketItem] Set Bonus Socket Option Success - OptionIndex : %d, ItemCode : %d", lpItemData->m_BonusSocketOption, lpItemData->m_Type);
			return true;
		}

		break;
	}

	if (iTier != -1)
	{
		for (int iBonusIndex = (iTier + 1) * 6; iBonusIndex < (iTier + 2) * 6 && iBonusIndex < MAX_BONUS_SOCKET_OPTION; iBonusIndex++)
		{
			LPBONUS_SOCKET_OPTION lpBonus = &this->m_BonusSocketOptionData[iBonusIndex];

			if (this->IsBonusSocketMatched(lpBonus, iItemKind, SeedSphereType) == true && rand() % 100 < lpBonus->ExtractRate)
			{
				lpItemData->m_BonusSocketOption = lpBonus->OptionIndex;
				g_Log.Add("[SocketItem] Set Bonus SocketEx Option Success - OptionIndex : %d, ItemCode : %d", lpItemData->m_BonusSocketOption, lpItemData->m_Type);
				return true;
			}
		}
	}

	lpItemData->m_BonusSocketOption = 0xFF;
	return false;
}

bool CItemSocketOptionSystem::IsBonusSocketMatched(LPBONUS_SOCKET_OPTION lpBonus, int iItemKind, BYTE * btSeedType)
{
	bool bKind = false;

	for (int i = 0; i < MAX_BONUS_SOCKET_ITEM_KIND; i++)
	{
		if (lpBonus->ItemKind[i] == iItemKind)
		{
			bKind = true;
			break;
		}
	}

	if (bKind == false || lpBonus->SocketSlotCount == 0)
	{
		return false;
	}

	BYTE btSocketSlotCount = 0;

	for (int i = 0; i < 5; i++)
	{
		if (lpBonus->SocketSlotType[i] == btSeedType[i] && btSeedType[i] != SEED_TYPE_NONE)
		{
			btSocketSlotCount++;
		}
	}

	return btSocketSlotCount >= lpBonus->SocketSlotCount;
}

// dump 1404E7C00
bool CItemSocketOptionSystem::ClearSocketSlot(CItem* lpTargetItem, BYTE btSocketSlotIndex)
{
	if (lpTargetItem == NULL)	return false;
	if (IsEnableSocketItem(lpTargetItem) == false)	return false;
	if (btSocketSlotIndex >= 5)	return false;
	if (this->IsSeedSphereSlot(lpTargetItem, btSocketSlotIndex) == false)	return false;

	this->SetSocketSlotRaw(lpTargetItem, btSocketSlotIndex, SOCKET_SLOT_EMPTY);
	this->SetBonusSocketOption(lpTargetItem);
	return true;
}

// dump 140495AD0: 3 empty slots, no bonus option
void CItemSocketOptionSystem::DeleteSockets(CItem* lpItemData)
{
	for (int i = 0; i < 5; i++)
	{
		this->SetSocketSlotRaw(lpItemData, i, (i < 3) ? SOCKET_SLOT_EMPTY : SOCKET_SLOT_NONE);
	}

	lpItemData->m_BonusSocketOption = 0xFF;
}
