//////////////////////////////////////////////////////////////////////
// StaticOptionSystem.cpp
#include "stdafx.h"
#include "StaticOptionSystem.h"
#include "ExtendedOptionSystem.h"
#include "user.h"
#include "TLog.h"
#include "BuffEffectSlot.h"
#include "ItemSocketOptionSystem.h"
#include "LegendaryItem.h"

CStaticOptionSystem g_StaticOptionSystem;

CStaticOptionSystem::CStaticOptionSystem()
{
	this->Clear();
}

CStaticOptionSystem::~CStaticOptionSystem()
{
}

// dump 14033D9C0
void CStaticOptionSystem::Clear()
{
	this->m_bEnable = false;
	this->m_iReduceEffectDuration = 0;
	this->m_iReduceEffectMaxRate = 0;
	this->m_mapItem.clear();
	this->m_mapMuun.clear();
	this->m_mapSocket.clear();

	for (int i = 0; i < MAX_STATIC_OPTION_TEXT; i++)
	{
		this->m_OptionText[i].szTitle.clear();
		this->m_OptionText[i].btColorID = 0;
	}

	this->m_bPrintRequirementNotice = false;
	this->m_btNoticeColorID = 0;
	this->m_vtRequirementText.clear();
	this->m_vtNoticeString.clear();
	this->m_setImmuneMonster.clear();
}

// dump 14033DB90 (end): "650;651;" -> monster classes 650, 651 (stoi, negative values skipped)
void CStaticOptionSystem::ReadImmuneMonsters(const char * szValue)
{
	this->m_setImmuneMonster.clear();

	char szTemp[1024];
	strncpy_s(szTemp, szValue, _TRUNCATE);

	char * lpContext = NULL;
	char * lpToken = strtok_s(szTemp, ";", &lpContext);

	while (lpToken != NULL)
	{
		int iClass = atoi(lpToken);

		if (iClass >= 0)
		{
			this->m_setImmuneMonster.insert(iClass);
		}

		lpToken = strtok_s(NULL, ";", &lpContext);
	}
}

// dump 14033DB90
bool CStaticOptionSystem::Load(LPSTR szFile)
{
	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("Error loading %s file (%s)", szFile, res.description());
		return false;
	}

	this->m_mapItem.clear();
	this->m_mapMuun.clear();
	this->m_mapSocket.clear();
	this->m_setImmuneMonster.clear();

	pugi::xml_node main = file.child("ItemOptionSystem");

	this->m_bEnable = main.attribute("Enabled").as_bool(false);
	this->m_iReduceEffectDuration = max(1, main.attribute("ReduceEffectDuration").as_int(5));
	this->m_iReduceEffectMaxRate = min(99, max(0, main.attribute("ReduceEffectMaxRate").as_int(50)));

	pugi::xml_node notices = main.child("Notices");

	this->m_bPrintRequirementNotice = notices.attribute("PrintRequirementNotice").as_bool(false);
	this->m_btNoticeColorID = notices.attribute("ColorID").as_int(0);
	this->m_vtNoticeString.clear();
	this->m_vtRequirementText.clear();

	for (pugi::xml_node str = notices.child("Strings").child("String"); str; str = str.next_sibling())
	{
		this->m_vtNoticeString.push_back(str.attribute("Text").as_string(""));
	}

	for (pugi::xml_node req = notices.child("Requirements").child("Req"); req; req = req.next_sibling())
	{
		this->m_vtRequirementText.push_back(req.attribute("Text").as_string(""));
	}

	int iItemCount = 0;

	for (pugi::xml_node item = main.child("Items").child("Item"); item; item = item.next_sibling())
	{
		STATIC_OPTION_ITEM Option;
		WORD wType = ITEMGET(item.attribute("Cat").as_int(0), item.attribute("Index").as_int(0));

		Option.iOptionIndex = item.attribute("OptionIndex").as_int(0);
		Option.dOptionValue = item.attribute("OptionValue").as_float(0.0f);
		Option.dOptionProbability = item.attribute("OptionProbability").as_float(0.0f);
		Option.sAncient = item.attribute("Ancient").as_int(0);
		Option.btExcellent = item.attribute("Excellent").as_int(0);
		Option.btMinLevel = item.attribute("MinLevel").as_int(0);
		Option.btSocketCount = item.attribute("SocketCount").as_int(0);
		Option.wBuffIndex = item.attribute("BuffIndex").as_int(0);
		Option.iBuffValue = item.attribute("BuffValue").as_int(0);
		Option.btBuffEffectType = item.attribute("BuffEffectType").as_int(0);
		Option.iBuffProbability = item.attribute("BuffProbability").as_int(0);
		Option.iBuffDuration = item.attribute("BuffDuration").as_int(0);
		Option.btSpecialOpt = item.attribute("SpecialOpt").as_int(0);
		Option.btLegendaryWeapon = item.attribute("LegendaryWeapon").as_int(0);

		this->m_mapItem[wType].push_back(Option);
		iItemCount++;
	}

	for (pugi::xml_node muun = main.child("Muun").child("Item"); muun; muun = muun.next_sibling())
	{
		STATIC_OPTION_MUUN Option;
		WORD wType = ITEMGET(muun.attribute("Cat1").as_int(0), muun.attribute("Index1").as_int(0));

		Option.iOptionIndex = muun.attribute("OptionIndex").as_int(0);
		Option.fOptionValue = muun.attribute("OptionValue").as_float(0.0f);
		Option.fOptionProbability = muun.attribute("OptionProbability").as_float(0.0f);
		Option.btMinLevel1 = muun.attribute("MinLevel1").as_int(0);
		Option.btMaxLevel1 = muun.attribute("MaxLevel1").as_int(0);
		Option.bIsGrouped = muun.attribute("IsGrouped").as_bool(false);
		Option.wType2 = ITEMGET(muun.attribute("Cat2").as_int(0), muun.attribute("Index2").as_int(0));
		Option.wType3 = ITEMGET(muun.attribute("Cat3").as_int(0), muun.attribute("Index3").as_int(0));
		Option.btMinLevel2 = muun.attribute("MinLevel2").as_int(0);
		Option.btMaxLevel2 = muun.attribute("MaxLevel2").as_int(0);
		Option.btMinLevel3 = muun.attribute("MinLevel3").as_int(0);
		Option.btMaxLevel3 = muun.attribute("MaxLevel3").as_int(0);

		this->m_mapMuun[wType].push_back(Option);
	}

	for (pugi::xml_node socket = main.child("Socket").child("Item"); socket; socket = socket.next_sibling())
	{
		STATIC_OPTION_SOCKET Option;
		WORD wType = ITEMGET(socket.attribute("Cat").as_int(0), socket.attribute("Index").as_int(0));

		memset(Option.btSeedCount, 0, sizeof(Option.btSeedCount));
		Option.iOptionIndex = socket.attribute("OptionIndex").as_int(0);
		Option.fOptionValue = socket.attribute("OptionValue").as_float(0.0f);
		Option.fOptionProbability = socket.attribute("OptionProbability").as_float(0.0f);
		Option.btMinLevel = socket.attribute("MinLevel").as_int(0);
		Option.btMaxLevel = socket.attribute("MaxLevel").as_int(0);
		Option.btSeedMinLevel = socket.attribute("SeedMinLevel").as_int(0);
		Option.btSeedMaxLevel = socket.attribute("SeedMaxLevel").as_int(0);
		Option.btSeedCount[SEED_TYPE_FIRE] = socket.attribute("SeedCountFire").as_int(0);
		Option.btSeedCount[SEED_TYPE_WATER] = socket.attribute("SeedCountWater").as_int(0);
		Option.btSeedCount[SEED_TYPE_ICE] = socket.attribute("SeedCountIce").as_int(0);
		Option.btSeedCount[SEED_TYPE_WIND] = socket.attribute("SeedCountWind").as_int(0);
		Option.btSeedCount[SEED_TYPE_LIGHTNING] = socket.attribute("SeedCountLight").as_int(0);
		Option.btSeedCount[SEED_TYPE_EARTH] = socket.attribute("SeedCountEarth").as_int(0);

		this->m_mapSocket[wType].push_back(Option);
	}

	// the dump writes OptionId unchecked into its 100 entries
	for (pugi::xml_node text = main.child("OptionText").child("Text"); text; text = text.next_sibling())
	{
		int iOptionId = text.attribute("OptionId").as_int(0);

		if (iOptionId < 0 || iOptionId >= MAX_STATIC_OPTION_TEXT)
		{
			continue;
		}

		this->m_OptionText[iOptionId].szTitle = text.attribute("Title").as_string("");
		this->m_OptionText[iOptionId].btColorID = text.attribute("ColorID").as_int(0);
	}

	this->ReadImmuneMonsters(main.child("OptionSettings").child("OneShotPVE").attribute("ImmuneMonsters").as_string(""));

	g_Log.Add("[ItemOptionSystem_Exc] %s loaded, Enabled: %d, items: %d, muun: %d, socket: %d, one-shot immune monsters: %d", szFile,
		this->m_bEnable, iItemCount, this->m_mapMuun.size(), this->m_mapSocket.size(), this->m_setImmuneMonster.size());
	return true;
}

// dump 1406BD840
int GetItemExcellentOptionCount(CItem * lpItem)
{
	if (lpItem->IsExtItem() == FALSE)	// 1406BA490
	{
		return 0;
	}

	int iCount = 0;

	for (int i = 0; i < 6; i++)
	{
		if ((lpItem->m_NewOption >> i) & 1)
		{
			iCount++;
		}
	}

	// 1406BE1D0: the socket necklaces keep seed spheres in the first slot and excellent options in the next two
	if (g_SocketOptionSystem.IsEnableSocketItem(lpItem->m_Type) == true && lpItem->m_Type >= ITEMGET(20,39) && lpItem->m_Type <= ITEMGET(20,42))
	{
		if (lpItem->m_SocketOption[0] != 0xFF && lpItem->m_SocketOption[0] != 0xFE)
		{
			iCount++;
		}

		for (int i = 1; i < 3; i++)
		{
			if (lpItem->m_SocketOption[i] <= 0xFD)
			{
				iCount++;
			}
		}
	}
	else
	{
		for (int i = 0; i < 3; i++)
		{
			if (lpItem->m_SocketOption[i] != 0xFF)
			{
				iCount++;
			}
		}
	}

	return iCount;
}

// dump 1406BD7B0
int GetItemSocketSlotCount(CItem * lpItem)
{
	int iCount = 0;

	for (int i = 0; i < 5; i++)
	{
		if (g_SocketOptionSystem.GetSocketSlot(lpItem, i) != SOCKET_SLOT_NONE)	// 1404E6AC0
		{
			iCount++;
		}
	}

	return iCount;
}

// dump 14033F8E0: the conditions of an <Items> row for the equipped item at iPos
bool CStaticOptionSystem::CheckItem(OBJECTSTRUCT * lpObj, int iPos, STATIC_OPTION_ITEM * lpOption)
{
	CItem * lpItem = &lpObj->pInventory[iPos];

	// LegendaryWeapon replaces every other condition
	if (lpOption->btLegendaryWeapon != 0)
	{
		return g_LegendaryItem.IsLegendaryWeapon(lpItem->m_Type) == true &&	// 1406BDFE0
			g_LegendaryItem.GetWeaponOptionMatchCount(lpItem) >= lpOption->btLegendaryWeapon;	// 1400B3050
	}

	if (lpOption->btExcellent != 0 && lpItem->IsExtItem() == FALSE)
	{
		return false;
	}

	if (lpOption->btExcellent > GetItemExcellentOptionCount(lpItem))
	{
		return false;
	}

	if (lpOption->btSocketCount != 0 && g_SocketOptionSystem.IsEnableSocketItem(lpItem->m_Type) == true &&	// 1404E4A00
		lpOption->btSocketCount > GetItemSocketSlotCount(lpItem))
	{
		return false;
	}

	if (lpOption->sAncient > 0 && lpItem->IsSetItem() == FALSE)
	{
		return false;
	}

	if (lpOption->sAncient == 0 && lpItem->IsSetItem() == TRUE)
	{
		return false;
	}

	if (lpOption->btMinLevel != 0 && lpItem->m_Level < lpOption->btMinLevel)
	{
		return false;
	}

	if (lpOption->btSpecialOpt == 0)
	{
		return true;
	}

	return (lpOption->btSpecialOpt & lpItem->m_NewOption) == lpOption->btSpecialOpt;	// Fenrir type
}

// dump 14033FA20 (socket part): every required seed type has enough seed spheres of a level in SeedMinLevel..SeedMaxLevel
bool CStaticOptionSystem::CheckSocket(CItem * lpItem, STATIC_OPTION_SOCKET * lpOption)
{
	if (lpItem->m_Level < lpOption->btMinLevel || lpItem->m_Level > lpOption->btMaxLevel)
	{
		return false;
	}

	BYTE btCount[SEED_TYPE_MAX] = { 0 };

	for (int i = 0; i < 5; i++)
	{
		WORD wSeedSphereIndex = g_SocketOptionSystem.GetSeedSphereIndex(lpItem, i);	// 1404E6AC0

		if (wSeedSphereIndex == SEED_SPHERE_INDEX_NONE)
		{
			continue;
		}

		BYTE btSphereLevel = wSeedSphereIndex / MAX_SEED_OPTION + 1;	// 1404E50A0
		CSeedSphereItem SeedSphere;	// 1404E3270

		if (g_SocketOptionSystem.MakeSeedSphere(&SeedSphere, wSeedSphereIndex % MAX_SEED_OPTION, btSphereLevel) == false)	// 1404E6C90 / 1404E4FD0
		{
			continue;
		}

		if (btSphereLevel >= lpOption->btSeedMinLevel && btSphereLevel <= lpOption->btSeedMaxLevel && SeedSphere.m_SeedType < SEED_TYPE_MAX)
		{
			btCount[SeedSphere.m_SeedType]++;
		}
	}

	for (int i = 0; i < SEED_TYPE_MAX; i++)
	{
		if (lpOption->btSeedCount[i] != 0 && btCount[i] < lpOption->btSeedCount[i])
		{
			return false;
		}
	}

	return true;
}

// dump 14033FA20 (muun part): a grouped row counts for the muun of slot 0 when the other two slots hold Type2 / Type3
bool CStaticOptionSystem::CheckMuun(OBJECTSTRUCT * lpObj, int iSlot, STATIC_OPTION_MUUN * lpOption)
{
	CItem * lpMuun = lpObj->pMuunInventory;

	if (lpMuun[iSlot].m_Level < lpOption->btMinLevel1 || lpMuun[iSlot].m_Level > lpOption->btMaxLevel1)
	{
		return false;
	}

	if (iSlot != 0 || lpOption->bIsGrouped == false)
	{
		return true;
	}

	bool bSlot2 = lpOption->wType2 != 0 && lpMuun[1].IsItem() == TRUE && lpMuun[1].m_Type == lpOption->wType2 &&
		lpMuun[1].m_Level >= lpOption->btMinLevel2 && lpMuun[1].m_Level <= lpOption->btMaxLevel2;
	bool bSlot3 = lpOption->wType3 != 0 && lpMuun[2].IsItem() == TRUE && lpMuun[2].m_Type == lpOption->wType3 &&
		lpMuun[2].m_Level >= lpOption->btMinLevel3 && lpMuun[2].m_Level <= lpOption->btMaxLevel3;

	return bSlot2 == true && bSlot3 == true;
}

// dump 14033FA20 (CalcCharacter, after 14009F180 resets the effect table and before the ExtendedOptionSystem items)
void CStaticOptionSystem::CalcCharacter(OBJECTSTRUCT * lpObj)
{
	if (this->m_bEnable == false || lpObj == NULL || lpObj->Type != OBJ_USER)
	{
		return;
	}

	std::vector<BYTE> vtPos;
	g_ExtendedOptionSystem.GetEquippedItems(lpObj, vtPos);	// 14009F700

	for (std::vector<BYTE>::iterator It = vtPos.begin(); It != vtPos.end(); It++)
	{
		if (g_ExtendedOptionSystem.IsActiveItem(lpObj, *It) == false)	// 14009F6A0
		{
			continue;
		}

		CItem * lpItem = &lpObj->pInventory[*It];
		std::map<WORD, std::vector<STATIC_OPTION_ITEM> >::iterator ItItem = this->m_mapItem.find(lpItem->m_Type);

		if (ItItem != this->m_mapItem.end())
		{
			for (std::vector<STATIC_OPTION_ITEM>::iterator ItOption = ItItem->second.begin(); ItOption != ItItem->second.end(); ItOption++)
			{
				if (this->CheckItem(lpObj, *It, &(*ItOption)) == false)
				{
					continue;
				}

				g_ExtendedOptionSystem.AddEffect(lpObj, ItOption->iOptionIndex, (float)ItOption->dOptionValue, (float)ItOption->dOptionProbability,
					ItOption->wBuffIndex, ItOption->iBuffValue, ItOption->btBuffEffectType, ItOption->iBuffProbability, ItOption->iBuffDuration);
			}
		}

		std::map<WORD, std::vector<STATIC_OPTION_SOCKET> >::iterator ItSocket = this->m_mapSocket.find(lpItem->m_Type);

		if (ItSocket != this->m_mapSocket.end())
		{
			for (std::vector<STATIC_OPTION_SOCKET>::iterator ItOption = ItSocket->second.begin(); ItOption != ItSocket->second.end(); ItOption++)
			{
				if (this->CheckSocket(lpItem, &(*ItOption)) == true)
				{
					g_ExtendedOptionSystem.AddEffect(lpObj, ItOption->iOptionIndex, ItOption->fOptionValue, ItOption->fOptionProbability, 0, 0, 0, 0, 0);
				}
			}
		}
	}

	for (int iSlot = 0; iSlot < MAX_STATIC_OPTION_MUUN_SLOT; iSlot++)
	{
		CItem * lpMuun = &lpObj->pMuunInventory[iSlot];

		if (lpMuun->IsItem() == FALSE || lpMuun->m_Durability == 0.0f)
		{
			continue;
		}

		std::map<WORD, std::vector<STATIC_OPTION_MUUN> >::iterator ItMuun = this->m_mapMuun.find(lpMuun->m_Type);

		if (ItMuun == this->m_mapMuun.end())
		{
			continue;
		}

		for (std::vector<STATIC_OPTION_MUUN>::iterator ItOption = ItMuun->second.begin(); ItOption != ItMuun->second.end(); ItOption++)
		{
			if (this->CheckMuun(lpObj, iSlot, &(*ItOption)) == true)
			{
				g_ExtendedOptionSystem.AddEffect(lpObj, ItOption->iOptionIndex, ItOption->fOptionValue, ItOption->fOptionProbability, 0, 0, 0, 0, 0);
			}
		}
	}
}

// dump 140340220 (CalcCharacter, before the ExtendedOptionSystem 1400A7510): option 33 adds Value to every stat
void CStaticOptionSystem::CalcStatOption(OBJECTSTRUCT * lpObj)
{
	if (this->m_bEnable == false || lpObj == NULL || lpObj->Type != OBJ_USER)
	{
		return;
	}

	std::vector<BYTE> vtPos;
	g_ExtendedOptionSystem.GetEquippedItems(lpObj, vtPos);

	for (std::vector<BYTE>::iterator It = vtPos.begin(); It != vtPos.end(); It++)
	{
		if (g_ExtendedOptionSystem.IsActiveItem(lpObj, *It) == false)
		{
			continue;
		}

		std::map<WORD, std::vector<STATIC_OPTION_ITEM> >::iterator ItItem = this->m_mapItem.find(lpObj->pInventory[*It].m_Type);

		if (ItItem == this->m_mapItem.end())
		{
			continue;
		}

		for (std::vector<STATIC_OPTION_ITEM>::iterator ItOption = ItItem->second.begin(); ItOption != ItItem->second.end(); ItOption++)
		{
			if (this->CheckItem(lpObj, *It, &(*ItOption)) == false || ItOption->iOptionIndex != EXTOPT_ALL_STATS)
			{
				continue;
			}

			double dValue = ItOption->dOptionValue;

			lpObj->AddStrength = (int)((double)lpObj->AddStrength + dValue);	// PlayerData+128
			lpObj->AddDexterity = (int)((double)lpObj->AddDexterity + dValue);	// +132
			lpObj->AddVitality = (int)((double)lpObj->AddVitality + dValue);	// +136
			lpObj->AddEnergy = (int)((double)lpObj->AddEnergy + dValue);	// +140

			if (lpObj->Class == CLASS_DARKLORD)
			{
				lpObj->AddLeadership = (int)((double)lpObj->AddLeadership + dValue);	// +144
			}
		}
	}
}

// dump 140340450 (after CalcCharacter in gObjMakePreviewCharSet / CGInventoryEquipment / the muun inventory move): the positive
// buffs of the item options with BuffProbability 10000 stay while the item is worn
void CStaticOptionSystem::ApplyItemBuffs(OBJECTSTRUCT * lpObj)
{
	if (this->m_bEnable == false || lpObj == NULL || lpObj->Type != OBJ_USER)
	{
		return;
	}

	std::vector<BYTE> vtPos;
	g_ExtendedOptionSystem.GetEquippedItems(lpObj, vtPos);

	for (std::vector<BYTE>::iterator It = vtPos.begin(); It != vtPos.end(); It++)
	{
		if (g_ExtendedOptionSystem.IsActiveItem(lpObj, *It) == false)
		{
			continue;
		}

		CItem * lpItem = &lpObj->pInventory[*It];
		std::map<WORD, std::vector<STATIC_OPTION_ITEM> >::iterator ItItem = this->m_mapItem.find(lpItem->m_Type);

		if (ItItem == this->m_mapItem.end())
		{
			continue;
		}

		for (std::vector<STATIC_OPTION_ITEM>::iterator ItOption = ItItem->second.begin(); ItOption != ItItem->second.end(); ItOption++)
		{
			if (this->CheckItem(lpObj, *It, &(*ItOption)) == false || ItOption->wBuffIndex == 0)
			{
				continue;
			}

			LPBUFF_EFFECT_DATE lpBuffData = g_BuffEffectSlot.GetEffectData(ItOption->wBuffIndex);	// 140308900

			if (lpBuffData == NULL || lpBuffData->BuffType != BUFFEFFECT_TYPE_POSITIVE || ItOption->iBuffProbability != 10000)
			{
				continue;
			}

			lpItem->m_wExtendedOptionBuff = ItOption->wBuffIndex;	// CItem+312
			gObjAddBuffEffect(lpObj, ItOption->wBuffIndex, ItOption->btBuffEffectType, ItOption->iBuffValue, 0, 0, -10);
		}
	}
}

// dump 140340640 (CGBeattackRecv, extended option 11): monsters the one-shot option cannot kill
bool CStaticOptionSystem::IsOneShotImmune(int iMonsterClass)
{
	return this->m_setImmuneMonster.find(iMonsterClass) != this->m_setImmuneMonster.end();
}
