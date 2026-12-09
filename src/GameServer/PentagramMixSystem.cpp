//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG
//////////////////////////////////////////////////////////////////////

//////////////////////////////////////////////////////////////////////
// PentagramMixSystem.cpp
#include "StdAfx.h"
#include "PentagramMixSystem.h"
#include "AnniversaryEvent.h"
#include "EnchantItemMix.h"
#include "ItemRestriction.h"
#include "TLog.h"
#include "CastleSiegeSync.h"
#include "protocol.h"
#include "winutil.h"
#include "GameMain.h"
#include "DSProtocol.h"
#include "LargeRand.h"
#include "WingGradedOption.h"
#include "ObjCalCharacter.h"
#include "NoticeSystem.h"
#include "Lang.h"

CPentagramMixSystem g_PentagramMixSystem;

CPentagramMixSystem::CPentagramMixSystem(void)
{

}

CPentagramMixSystem::~CPentagramMixSystem(void)
{

}

void CPentagramMixSystem::Initialize_MixNeedSource()
{
	this->m_bAllowSameEnhancedOption = false;
	this->m_iMaxErrtelRankUp = 5;

	memset(this->m_RefineOptionData, 0, sizeof(this->m_RefineOptionData));
	memset(this->m_RefineSuccessOptionData, 0, sizeof(this->m_RefineSuccessOptionData));
	memset(this->m_JewelLevelUpgradeNeedItemData, 0, sizeof(this->m_JewelLevelUpgradeNeedItemData));
	memset(this->m_MasterJewelLevelUpgradeNeedItemData, 0, sizeof(this->m_MasterJewelLevelUpgradeNeedItemData));
	memset(this->m_JewelRankUpgradeNeedItemData, 0, sizeof(this->m_JewelRankUpgradeNeedItemData));
	memset(this->m_JewelRankUpgradeDetermineRate, 0, sizeof(this->m_JewelRankUpgradeDetermineRate));
	memset(&this->m_SpecialMode, 0, sizeof(this->m_SpecialMode));
	memset(&this->m_WingAddOption, 0, sizeof(this->m_WingAddOption));
	memset(this->m_WingOptionLevelUp, 0, sizeof(this->m_WingOptionLevelUp));
	memset(this->m_EarringLevelUp, 0, sizeof(this->m_EarringLevelUp));
	memset(this->m_EnhancedOptionLevelUp, 0, sizeof(this->m_EnhancedOptionLevelUp));
}

void CPentagramMixSystem::Initialize_JewelOption()
{
	for (int iClearIndex = 0; iClearIndex < 250; iClearIndex++)
	{
		this->m_JewelItemOptionData[iClearIndex].Clear();
	}
}

// ItemCat1..5 / ItemIndex1..5 / ItemCount1..5 of every PentagramMixNeedSource.xml row (-1 = not used)
static void ReadMixMaterials(pugi::xml_node node, PENTAGRAM_MIX_MATERIAL * lpMaterial)
{
	char szTemp[32];

	for (int i = 0; i < PENTAGRAM_MIX_MATERIAL_COUNT; i++)
	{
		sprintf(szTemp, "ItemCat%d", i + 1);
		lpMaterial[i].Type = node.attribute(szTemp).as_int(-1);

		sprintf(szTemp, "ItemIndex%d", i + 1);
		lpMaterial[i].Index = node.attribute(szTemp).as_int(-1);

		sprintf(szTemp, "ItemCount%d", i + 1);
		lpMaterial[i].Count = node.attribute(szTemp).as_int();
	}
}

static void ReadLevelMix(pugi::xml_node node, PENTAGRAM_LEVEL_MIX * lpMix)
{
	lpMix->ReqLevel = node.attribute("ReqLevel").as_int();
	lpMix->SuccessRate = node.attribute("SuccessRate").as_int();
	ReadMixMaterials(node, lpMix->Material);
	lpMix->NeedMoney = node.attribute("ReqMoney").as_int();
}

static void ReadLevelMixList(pugi::xml_node section, const char * szChild, PENTAGRAM_LEVEL_MIX * lpMix)
{
	int iCount = 0;

	for (pugi::xml_node mix = section.child(szChild); mix && iCount < PENTAGRAM_MIX_LEVEL_COUNT; mix = mix.next_sibling(szChild))
	{
		ReadLevelMix(mix, &lpMix[iCount++]);
	}
}

static void ReadErrtelLevelUp(pugi::xml_node section, JEWEL_LEVEL_UPGRADE_NEED_ITEM * lpData)
{
	int iCount = 0;

	for (pugi::xml_node errtel = section.child("Errtel"); errtel && iCount < 11; errtel = errtel.next_sibling("Errtel"))
	{
		JEWEL_LEVEL_UPGRADE_NEED_ITEM * lpItem = &lpData[iCount++];

		lpItem->TargetItemLevel = errtel.attribute("ExpectedLevel").as_int();
		lpItem->MainSourceItemLevel = errtel.attribute("InitialLevel").as_int();
		lpItem->MainSourceItemNum = errtel.attribute("Count").as_int();
		ReadMixMaterials(errtel, lpItem->Material);
		lpItem->NeedMoney = errtel.attribute("ReqMoney").as_int();
	}
}

bool CPentagramMixSystem::LoadMixNeedSourceScript(char* pchFileName)
{
	this->Initialize_MixNeedSource();

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(pchFileName);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("[PentagramMixSystem] PentagramSystem NeedSource Script file Load failed. (%s) (%s)", pchFileName, res.description());
		return false;
	}

	pugi::xml_node pentagramsystem = file.child("PentagramSystem");

	this->m_bAllowSameEnhancedOption = pentagramsystem.attribute("AllowSameEnhancedOption").as_int() != 0;

	int iValueCount = 0;

	for (pugi::xml_node combination = pentagramsystem.child("CombinationMaterials").child("Combination"); combination && iValueCount < 18; combination = combination.next_sibling("Combination"))
	{
		REFINE_OPTION * lpData = &this->m_RefineOptionData[iValueCount++];

		lpData->RefineIndex = combination.attribute("Index").as_int();
		lpData->RefineSuccessRate = combination.attribute("SuccessRate").as_int();
		ReadMixMaterials(combination, lpData->Material);
		lpData->NeedMoney = combination.attribute("ReqMoney").as_int();
	}

	iValueCount = 0;

	for (pugi::xml_node result = pentagramsystem.child("CombinationResult").child("Result"); result && iValueCount < 18; result = result.next_sibling("Result"))
	{
		REFINE_SUCCESS_OPTION * lpData = &this->m_RefineSuccessOptionData[iValueCount++];

		lpData->SuccessRefineIndex = result.attribute("Index").as_int();

		for (int i = 0; i < 5; i++)
		{
			char szTemp[32];

			sprintf(szTemp, "SuccessRate%d", i + 1);
			lpData->Success_AcquisitionRate[i] = result.attribute(szTemp).as_int();

			sprintf(szTemp, "ItemCat%d", i + 1);
			lpData->Success_AcquisitionItem_Type[i] = result.attribute(szTemp).as_int(-1);

			sprintf(szTemp, "ItemIndex%d", i + 1);
			lpData->Success_AcquisitionItem_Index[i] = result.attribute(szTemp).as_int(-1);

			sprintf(szTemp, "ItemCount%d", i + 1);
			lpData->Success_AcquisitionItem_Num[i] = result.attribute(szTemp).as_int();
		}
	}

	ReadErrtelLevelUp(pentagramsystem.child("RegularErrtelLevelUp"), this->m_JewelLevelUpgradeNeedItemData);
	ReadErrtelLevelUp(pentagramsystem.child("MasterErrtelLevelUp"), this->m_MasterJewelLevelUpgradeNeedItemData);

	pugi::xml_node rankupgrade = pentagramsystem.child("ErrtelsRankUpgrade");
	this->m_iMaxErrtelRankUp = rankupgrade.attribute("MaxErrtelRankUp").as_int(5);

	if (this->m_iMaxErrtelRankUp < 1 || this->m_iMaxErrtelRankUp > 5)
	{
		this->m_iMaxErrtelRankUp = 5;
	}

	iValueCount = 0;

	for (pugi::xml_node errtel = rankupgrade.child("Errtel"); errtel && iValueCount < 4; errtel = errtel.next_sibling("Errtel"))
	{
		JEWEL_RANK_UPGRADE_NEED_ITEM * lpData = &this->m_JewelRankUpgradeNeedItemData[iValueCount++];

		lpData->TargetItemRank = errtel.attribute("ExpectedRank").as_int();
		lpData->MainSourceItemRank = errtel.attribute("InitialRank").as_int();
		lpData->MainSourceItemNum = errtel.attribute("Count").as_int();
		ReadMixMaterials(errtel, lpData->Material);
		lpData->NeedMoney = errtel.attribute("ReqMoney").as_int();
	}

	iValueCount = 0;

	for (pugi::xml_node errtel = pentagramsystem.child("ErrtelsRankUpgradeSocketRate").child("Errtel"); errtel && iValueCount < 4; errtel = errtel.next_sibling("Errtel"))
	{
		JEWEL_RANK_UPGRADE_DETERMINE_RATE * lpData = &this->m_JewelRankUpgradeDetermineRate[iValueCount++];

		lpData->RankStep = errtel.attribute("Rank").as_int();

		for (int i = 0; i < 4; i++)
		{
			char szTemp[32];

			sprintf(szTemp, "Socket%dRate", i + 2);
			lpData->RankRate[i] = errtel.attribute(szTemp).as_int();

			sprintf(szTemp, "SuccessRateLv%d", i + 7);
			lpData->LevelSuccessRate[i] = errtel.attribute(szTemp).as_int();
		}
	}

	pugi::xml_node specialmode = pentagramsystem.child("LevelUpgradeSpecialMode").child("Upgrade");
	this->m_SpecialMode.OpenRate = specialmode.attribute("OpenRate").as_int();
	this->m_SpecialMode.OneOpAddRateLv5 = specialmode.attribute("OneOpAddRateLv5").as_int();
	this->m_SpecialMode.TwoOpAddRateLv10 = specialmode.attribute("TwoOpAddRateLv10").as_int();
	this->m_SpecialMode.ThreeOpSkip2Levels = specialmode.attribute("ThreeOpSkip2Levels").as_int();
	this->m_SpecialMode.FourOpSkip3Levels = specialmode.attribute("FourOpSkip3Levels").as_int();

	ReadLevelMix(pentagramsystem.child("WingAddOption").child("Mix"), &this->m_WingAddOption);
	ReadLevelMixList(pentagramsystem.child("WingOptionLevelUp"), "Mix", this->m_WingOptionLevelUp);
	ReadLevelMixList(pentagramsystem.child("EarringLevelUp"), "Mix", this->m_EarringLevelUp);
	ReadLevelMixList(pentagramsystem.child("EnhancedElementalOptionLevelUp"), "Option", this->m_EnhancedOptionLevelUp);

	return true;
}

bool CPentagramMixSystem::LoadJewelOptionScript(char *pchFileName)
{
	this->Initialize_JewelOption();

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(pchFileName);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("[PentagramMixSystem] PentagramSystem Jewel Upgrade Script file Load failed. (%s) (%s)", pchFileName, res.description());
		return false;
	}

	pugi::xml_node pentagramsystem = file.child("PentagramSystem");
	int iValueCount = 0;

	for (pugi::xml_node errtel = pentagramsystem.child("Errtel"); errtel && iValueCount < 250; errtel = errtel.next_sibling())
	{
		PENTAGRAM_JEWEL_ITEM_OPTION JewelItemOptionData;
		memset(&JewelItemOptionData, 0x00, sizeof(JewelItemOptionData));

		JewelItemOptionData.JewelIndex = errtel.attribute("Index").as_int();
		JewelItemOptionData.PentagramJewel_Type = errtel.attribute("ItemCat").as_int();
		JewelItemOptionData.PentagramJewel_Index = errtel.attribute("ItemIndex").as_int();
		JewelItemOptionData.ItemRank = errtel.attribute("Rank").as_int();
		JewelItemOptionData.RankOptionNum = errtel.attribute("OptionNum").as_int();
		JewelItemOptionData.RankOptionNumRate = errtel.attribute("OptionRate").as_int();
		JewelItemOptionData.RON = errtel.attribute("RON").as_int();

		for (int i = 0; i < 11; i++)
		{
			char szTemp[256];

			sprintf(szTemp, "OptionValue%d", i);
			JewelItemOptionData.LevelValue[i] = errtel.attribute(szTemp).as_int();

			sprintf(szTemp, "OptionRate%d", i);
			JewelItemOptionData.LevelUpgradeValue[i] = errtel.attribute(szTemp).as_int();
		}

		memcpy(&this->m_JewelItemOptionData[iValueCount], &JewelItemOptionData, sizeof(PENTAGRAM_JEWEL_ITEM_OPTION));
		iValueCount++;
	}

	return true;
}

PENTAGRAM_JEWEL_ITEM_OPTION * CPentagramMixSystem::GetJewelOption(int iItemType, int iRank, int iOptionNum)
{
	for (int i = 0; i < 250; i++)
	{
		PENTAGRAM_JEWEL_ITEM_OPTION * lpOption = &this->m_JewelItemOptionData[i];

		if ((lpOption->PentagramJewel_Type != 0 || lpOption->PentagramJewel_Index != 0) &&
			ITEMGET(lpOption->PentagramJewel_Type, lpOption->PentagramJewel_Index) == iItemType &&
			lpOption->ItemRank == iRank && lpOption->RankOptionNum == iOptionNum)
		{
			return lpOption;
		}
	}

	return NULL;
}

// dump 1405BA630: option of the rank picked by OptionRate (rank 1 falls back to option 1)
BYTE CPentagramMixSystem::GetRandomJewelOption(int iItemType, int iRank)
{
	int iRand = GetLargeRand() % 10000;
	int iRate = 0;

	for (int i = 0; i < 250; i++)
	{
		PENTAGRAM_JEWEL_ITEM_OPTION * lpOption = &this->m_JewelItemOptionData[i];

		if ((lpOption->PentagramJewel_Type == 0 && lpOption->PentagramJewel_Index == 0) ||
			ITEMGET(lpOption->PentagramJewel_Type, lpOption->PentagramJewel_Index) != iItemType || lpOption->ItemRank != iRank)
		{
			continue;
		}

		if (iRand >= iRate && iRand < iRate + lpOption->RankOptionNumRate)
		{
			return lpOption->RankOptionNum;
		}

		iRate += lpOption->RankOptionNumRate;
	}

	return (iRank == 1) ? 1 : 0;
}

// S22 IGC.GameServer_R_dump.exe sub_1405BA6F0: rank 1 option of an errtel dropped by the monster drop tables (AllMob, EachMob,
// LimitDrop, RealmDrop): rand() % 10000 over OptionRate, 0 (no option) when nothing rolls, unlike GetRandomJewelOption (1405BA630,
// mixes and bags) that falls back to option 1
BYTE CPentagramMixSystem::GetDropJewelOption(int iItemType)
{
	int iRand = rand() % 10000;
	int iRate = 0;

	for (int i = 0; i < 250; i++)
	{
		PENTAGRAM_JEWEL_ITEM_OPTION * lpOption = &this->m_JewelItemOptionData[i];

		if (ITEMGET(lpOption->PentagramJewel_Type, lpOption->PentagramJewel_Index) != iItemType || lpOption->ItemRank != 1)
		{
			continue;
		}

		if (iRand >= iRate && iRand < iRate + lpOption->RankOptionNumRate)
		{
			return lpOption->RankOptionNum;
		}

		iRate += lpOption->RankOptionNumRate;
	}

	return 0;
}

// dump 1405C30B0: options of a new errtel of the scripts (shops, StarterInventory): one option per rank by OptionRate, the last
// rank at btLevel and the lower ones at 7; the rank goes to the high nibble of the main attribute. False when it is not an errtel
// of the option table or its sockets already have options.
bool CPentagramMixSystem::MakeJewelOption(int iItemType, BYTE btMainAttribute, BYTE btLevel, LPBYTE lpSocketOption, BYTE & btBonusOption, int iRank)
{
	bool bFound = false;

	for (int i = 0; i < 250 && bFound == false; i++)
	{
		PENTAGRAM_JEWEL_ITEM_OPTION * lpOption = &this->m_JewelItemOptionData[i];

		bFound = (lpOption->PentagramJewel_Type != 0 && lpOption->PentagramJewel_Index != 0 &&
			ITEMGET(lpOption->PentagramJewel_Type, lpOption->PentagramJewel_Index) == iItemType);
	}

	if (bFound == false)
	{
		return false;
	}

	for (int i = 0; i < 5; i++)
	{
		if (lpSocketOption[i] >= 1 && lpSocketOption[i] <= 0xFD)
		{
			return false;
		}
	}

	iRank = max(1, min(iRank, MAX_ERRTEL_RANK));
	memset(lpSocketOption, 0xFF, 5);

	for (int i = 1; i <= iRank; i++)
	{
		BYTE btOption = this->GetRandomJewelOption(iItemType, i);
		BYTE btOptionLevel = (i < iRank) ? 7 : btLevel;

		lpSocketOption[i - 1] = ((btOption != 0) ? btOption : 1) | (btOptionLevel << 4);
	}

	btBonusOption = btMainAttribute | (iRank << 4);
	return true;
}

// common checks of the inventory mixes: not closing / moving, Adniel (Elemental Master) window open
bool CPentagramMixSystem::CheckMixState(LPOBJ lpObj, char *szFunc)
{
	if (lpObj->Type != OBJ_USER || lpObj->CloseType != -1 || lpObj->m_bMapSvrMoveReq == true || lpObj->m_State == 32 || lpObj->m_bMapSvrMoveQuit == true)
	{
		g_Log.Add("[%s][Fail][%s][%s] Can not mix now", szFunc, lpObj->AccountID, lpObj->Name);
		return false;
	}

	// the Adniel window (dump: interface 0x540 >> 6). Dump 1405B1458: index, account, name and IP to the log and to the
	// anti-hack file (1402A5D90)
	if (lpObj->m_IfState.use != 1 || lpObj->m_IfState.type != 21)
	{
		g_Log.AddC(TColor::Red, "[ANTI-HACK] (%d)[%s][%s][%s] Try to use %s without Using NPC", lpObj->m_Index, lpObj->AccountID, lpObj->Name, lpObj->m_PlayerData->Ip_addr, szFunc);
		AntiHackLog->Output("[ANTI-HACK] (%d)[%s][%s][%s] Try to use %s without Using NPC", lpObj->m_Index, lpObj->AccountID, lpObj->Name, lpObj->m_PlayerData->Ip_addr, szFunc);
		AntiHackEvent(lpObj, "NPC_BYPASS", "function=%s", szFunc);
		return false;
	}

	return true;
}

// inventory positions of one material (0xFF = empty): count of the material, -1 when a position holds something else
int CPentagramMixSystem::CheckMaterialGroup(LPOBJ lpObj, BYTE *lpGroup, int iItemType, int iCount, int iSize)
{
	int iTotal = 0;

	for (int i = 0; i < iSize; i++)
	{
		BYTE btPos = lpGroup[i];

		if (btPos == 0xFF)
		{
			continue;
		}

		if (btPos < INVETORY_WEAR_SIZE || btPos >= MAIN_INVENTORY_SIZE || lpObj->pInventory[btPos].IsItem() == FALSE ||
			lpObj->pInventory[btPos].m_Type != iItemType)
		{
			return -1;
		}

		for (int n = 0; n < i; n++)
		{
			if (lpGroup[n] == btPos)
			{
				return -1;
			}
		}

		iTotal += (ItemAttribute[iItemType].ItemOverlap > 0) ? (int)lpObj->pInventory[btPos].m_Durability : 1;
	}

	return (iTotal >= iCount) ? iTotal : -1;
}

void CPentagramMixSystem::DeleteMaterialGroup(LPOBJ lpObj, BYTE *lpGroup, int iItemType, int iCount, int iSize)
{
	for (int i = 0; i < iSize && iCount > 0; i++)
	{
		BYTE btPos = lpGroup[i];

		if (btPos < INVETORY_WEAR_SIZE || btPos >= MAIN_INVENTORY_SIZE || lpObj->pInventory[btPos].m_Type != iItemType)
		{
			continue;
		}

		CItem * lpItem = &lpObj->pInventory[btPos];

		if (ItemAttribute[iItemType].ItemOverlap > 0)
		{
			int iDur = (int)lpItem->m_Durability;

			if (iDur > iCount)
			{
				lpItem->m_Durability -= iCount;
				GSProtocol.GCItemDurSend(lpObj->m_Index, btPos, (BYTE)lpItem->m_Durability, 0);
				return;
			}

			iCount -= iDur;
		}
		else
		{
			iCount--;
		}

		this->DeleteInventoryItem(lpObj, btPos);
	}
}

bool CPentagramMixSystem::PayMixMoney(LPOBJ lpObj, int iMoney)
{
	int iTaxMoney = iMoney * g_CastleSiegeSync.GetTaxRateChaos(lpObj->m_Index) / 100;

	if (iTaxMoney < 0)
	{
		iTaxMoney = 0;
	}

	int iNeedMoney = iMoney + iTaxMoney;

	if (iNeedMoney < 0)
	{
		iNeedMoney = 0;
	}

	if (lpObj->m_PlayerData->Money < iNeedMoney)
	{
		return false;
	}

	lpObj->m_PlayerData->Money -= iNeedMoney;
	g_CastleSiegeSync.AddTributeMoney(iTaxMoney);
	GSProtocol.GCMoneySend(lpObj->m_Index, lpObj->m_PlayerData->Money);
	return true;
}

void CPentagramMixSystem::DeleteInventoryItem(LPOBJ lpObj, int iPos)
{
	g_Log.Add("[PentagramMix] [%s][%s] Item Delete - Pos:%d ItemType:%d", lpObj->AccountID, lpObj->Name, iPos, lpObj->pInventory[iPos].m_Type);
	gObjInventoryDeleteItem(lpObj->m_Index, iPos);
	GSProtocol.GCInventoryItemDeleteSend(lpObj->m_Index, iPos, 1);
}

// 61:31 (dump 1405AFA00): source item at btSourcePos is material 1, materials 2..4 come from the 3 groups of positions.
// Type 3 changes the element of a pentagram without errtels or of an errtel. The created items are inserted by the
// DataServer answer (map 230) into the inventory.
BYTE CPentagramMixSystem::PentagramRefineInventory(int aIndex, int iRefineType, BYTE btSourcePos, BYTE *lpGroup1, BYTE *lpGroup2, BYTE *lpGroup3, BYTE btElement)
{
	if (ObjectMaxRange(aIndex) == false || gObjIsConnected(aIndex) == FALSE)
	{
		return PENTAGRAM_MIX_FAIL;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (this->CheckMixState(lpObj, "PentagramRefineInventory") == false)
	{
		return PENTAGRAM_MIX_FAIL;
	}

	if (lpObj->m_PlayerData->m_PentagramMixLock == TRUE)
	{
		g_Log.Add("[PentagramRefineInventory] [%s][%s] Inventory PentagramMixLock ON!", lpObj->AccountID, lpObj->Name);
		return PENTAGRAM_MIX_LOCKED;
	}

	if (lpObj->m_PlayerData->m_bPStoreOpen == true)
	{
		g_Log.Add("[PentagramRefineInventory] [%s][%s] is Already Opening PShop, Pentagram Refine(Mix) Failed", lpObj->AccountID, lpObj->Name);
		return PENTAGRAM_MIX_PSHOP_OPEN;
	}

	REFINE_OPTION * lpRefine = NULL;

	for (int i = 0; i < 18 && iRefineType > 0; i++)
	{
		if (this->m_RefineOptionData[i].RefineIndex == iRefineType)
		{
			lpRefine = &this->m_RefineOptionData[i];
			break;
		}
	}

	if (lpRefine == NULL)
	{
		g_Log.Add("[PentagramRefineInventory] [%s][%s] Refine(Mix) Type Not Exist! Request Refine Type:%d", lpObj->AccountID, lpObj->Name, iRefineType);
		return PENTAGRAM_MIX_NOTFOUND;
	}

	REFINE_SUCCESS_OPTION * lpSuccess = NULL;

	if (iRefineType != 3)
	{
		for (int i = 0; i < 18; i++)
		{
			if (this->m_RefineSuccessOptionData[i].SuccessRefineIndex == iRefineType)
			{
				lpSuccess = &this->m_RefineSuccessOptionData[i];
				break;
			}
		}

		if (lpSuccess == NULL)
		{
			g_Log.Add("[PentagramRefineInventory] [%s][%s] Success Refine(Mix) Type Not Exist!", lpObj->AccountID, lpObj->Name);
			return PENTAGRAM_MIX_RESULT_NOTFOUND;
		}
	}

	if (btSourcePos < INVETORY_WEAR_SIZE || btSourcePos >= MAIN_INVENTORY_SIZE || lpObj->pInventory[btSourcePos].IsItem() == FALSE)
	{
		return PENTAGRAM_MIX_SOURCE_MISMATCH;
	}

	CItem * lpSource = &lpObj->pInventory[btSourcePos];

	if (g_ItemRestriction.IsBlocked(lpObj, lpSource, g_ItemRestriction.m_bAllowPentagramMix) == true)	// dump 1405AFD06
	{
		g_Log.Add("[PentagramRefineInventory] [%s][%s] Refine(Mix) Source Item Restricted!", lpObj->AccountID, lpObj->Name);
		return PENTAGRAM_MIX_SOURCE_MISMATCH;
	}

	bool bPentagram = g_PentagramSystem.IsPentagramItem(lpSource);

	if (iRefineType == 3)
	{
		bool bMatch = (btElement >= 1 && btElement <= 5);

		// dump 1405AFD7A / 1405AFEAB: a pentagram by ItemKind (1405BC520) or an errtel, the mastery errtels 12,505..508 included (1405BC610)
		if (g_PentagramSystem.IsKindPentagram(lpSource->m_Type) == true)
		{
			for (int i = 0; i < 5; i++)
			{
				if (lpSource->m_SocketOption[i] < 0xFE)
				{
					bMatch = false;
				}
			}

			// dump 1405AFDA8: a mastery pentagram keeps its element while it has a mastery option (+0xDA or the 3 ext options),
			// red notice (Lang 514, with the leading space of the dump) to the player
			if (bMatch == true && lpSource->IsPeriodItemExpire() != TRUE && g_PentagramSystem.IsMasteryPentagram(lpSource->m_Type) == true)
			{
				bool bOption = lpSource->m_SetOption < 0xFE;

				for (int i = 0; i < 3; i++)
				{
					if (lpSource->m_ExtOption[i] < 0xFE)
					{
						bOption = true;
					}
				}

				if (bOption == true)
				{
					char szMsg[100];
					BYTE btRGB[3] = { 0xFF, 0x00, 0x00 };

					szMsg[0] = ' ';
					strncpy(&szMsg[1], Lang.GetText(lpObj->m_iLangID, 514), sizeof(szMsg) - 2);
					szMsg[sizeof(szMsg) - 1] = 0;

					g_NoticeSystem.SendColorNotice(aIndex, szMsg, btRGB);
					bMatch = false;
				}
			}
		}
		else if (g_PentagramSystem.IsErrtel(lpSource->m_Type) == false)
		{
			bMatch = false;
		}

		if (bMatch == false)
		{
			g_Log.Add("[PentagramRefineInventory] [%s][%s] Refine(Mix) Source Item Not Match!", lpObj->AccountID, lpObj->Name);
			return PENTAGRAM_MIX_SOURCE_MISMATCH;
		}
	}
	else if (lpSource->m_Type != ITEMGET(lpRefine->Material[0].Type, lpRefine->Material[0].Index))
	{
		g_Log.Add("[PentagramRefineInventory] [%s][%s] Refine(Mix) Source Item Not Match!", lpObj->AccountID, lpObj->Name);
		return PENTAGRAM_MIX_SOURCE_MISMATCH;
	}

	BYTE * lpGroup[3] = { lpGroup1, lpGroup2, lpGroup3 };

	for (int i = 0; i < 3; i++)
	{
		PENTAGRAM_MIX_MATERIAL * lpMaterial = &lpRefine->Material[i + 1];

		if (lpMaterial->Type < 0 || lpMaterial->Count <= 0)
		{
			continue;
		}

		if (this->CheckMaterialGroup(lpObj, lpGroup[i], ITEMGET(lpMaterial->Type, lpMaterial->Index), lpMaterial->Count) < 0)
		{
			g_Log.Add("[PentagramRefineInventory] [%s][%s] Refine(Mix) Sub Item Not Match!", lpObj->AccountID, lpObj->Name);
			return PENTAGRAM_MIX_MATERIAL_MISMATCH;
		}
	}

	lpObj->m_PlayerData->m_PentagramMixLock = TRUE;

	if (this->PayMixMoney(lpObj, lpRefine->NeedMoney) == false)
	{
		lpObj->m_PlayerData->m_PentagramMixLock = FALSE;
		g_Log.Add("[PentagramRefineInventory] [%s][%s] Upgrade Money Not Enough!", lpObj->AccountID, lpObj->Name);
		return PENTAGRAM_MIX_NOT_ENOUGH_ZEN;
	}

	BYTE btMainAttribute = lpSource->m_BonusSocketOption & 0x0F;
	BYTE btResult = PENTAGRAM_MIX_FAIL;

	if ((int)(GetLargeRand() % 10000) >= lpRefine->RefineSuccessRate)
	{
		if (bPentagram == true)
		{
			for (int i = 0; i < 5; i++)
			{
				if (lpSource->m_SocketOption[i] < 0xFE)
				{
					g_PentagramSystem.DelPentagramJewelInfo(aIndex, 0, lpSource->m_SocketOption[i]);
				}
			}
		}

		this->DeleteInventoryItem(lpObj, btSourcePos);

		for (int i = 0; i < 3; i++)
		{
			PENTAGRAM_MIX_MATERIAL * lpMaterial = &lpRefine->Material[i + 1];

			if (lpMaterial->Type >= 0 && lpMaterial->Count > 0)
			{
				this->DeleteMaterialGroup(lpObj, lpGroup[i], ITEMGET(lpMaterial->Type, lpMaterial->Index), lpMaterial->Count);
			}
		}

		g_Log.Add("[PentagramRefineInventory] [%s][%s] Refine(Mix) Fail!!!", lpObj->AccountID, lpObj->Name);
	}
	else if (iRefineType == 3)
	{
		for (int i = 0; i < 3; i++)
		{
			PENTAGRAM_MIX_MATERIAL * lpMaterial = &lpRefine->Material[i + 1];

			if (lpMaterial->Type >= 0 && lpMaterial->Count > 0)
			{
				this->DeleteMaterialGroup(lpObj, lpGroup[i], ITEMGET(lpMaterial->Type, lpMaterial->Index), lpMaterial->Count);
			}
		}

		// dump 1405B0B10 (sub_1405BC6C0: 12,505..12,508): these items also keep the element in the low nibble of the second socket byte
		if (g_PentagramSystem.IsMasteryErrtel(lpSource->m_Type) == true && lpSource->m_SocketOption[1] != 0xFF)
		{
			lpSource->m_SocketOption[1] = (lpSource->m_SocketOption[1] & 0xF0) | (btElement & 0x0F);
		}

		lpSource->m_BonusSocketOption = (lpSource->m_BonusSocketOption & 0xF0) | (btElement & 0x0F);
		GSProtocol.GCInventoryItemOneSend(aIndex, btSourcePos);
		btResult = PENTAGRAM_MIX_SUCCESS;

		g_Log.Add("[PentagramRefineInventory] [%s][%s] Element Change: ItemType:%d Element:%d -> %d",
			lpObj->AccountID, lpObj->Name, lpSource->m_Type, btMainAttribute, btElement);
	}
	else
	{
		int iKind = -1;

		if (lpSuccess->SuccessRefineIndex == 19)	// result by the main attribute of the source
		{
			if (btMainAttribute >= 1 && btMainAttribute <= 5)
			{
				iKind = btMainAttribute - 1;
			}
		}
		else
		{
			int iRand = GetLargeRand() % 10000;
			int iRate = 0;

			for (int i = 0; i < 5; i++)
			{
				if (lpSuccess->Success_AcquisitionItem_Num[i] <= 0)
				{
					continue;
				}

				iRate += lpSuccess->Success_AcquisitionRate[i];

				if (iRand < iRate)
				{
					iKind = i;
					break;
				}
			}
		}

		if (iKind == -1 || lpSuccess->Success_AcquisitionItem_Type[iKind] < 0)
		{
			g_Log.Add("[PentagramRefineInventory] [%s][%s] Refine(Mix) Fail!!! - Result Not Exist!", lpObj->AccountID, lpObj->Name);
		}
		else
		{
			int iResultType = ITEMGET(lpSuccess->Success_AcquisitionItem_Type[iKind], lpSuccess->Success_AcquisitionItem_Index[iKind]);
			int iResultCount = lpSuccess->Success_AcquisitionItem_Num[iKind];

			if (bPentagram == true)
			{
				for (int i = 0; i < 5; i++)
				{
					if (lpSource->m_SocketOption[i] < 0xFE)
					{
						g_PentagramSystem.DelPentagramJewelInfo(aIndex, 0, lpSource->m_SocketOption[i]);
					}
				}
			}

			this->DeleteInventoryItem(lpObj, btSourcePos);

			for (int i = 0; i < 3; i++)
			{
				PENTAGRAM_MIX_MATERIAL * lpMaterial = &lpRefine->Material[i + 1];

				if (lpMaterial->Type >= 0 && lpMaterial->Count > 0)
				{
					this->DeleteMaterialGroup(lpObj, lpGroup[i], ITEMGET(lpMaterial->Type, lpMaterial->Index), lpMaterial->Count);
				}
			}

			BYTE SocketOption[5];
			BYTE btBonusSocketOption = btMainAttribute;

			memset(SocketOption, 0xFF, sizeof(SocketOption));

			if (lpSuccess->SuccessRefineIndex == 1)	// errtel creation: rank 1 option
			{
				SocketOption[0] = this->GetRandomJewelOption(iResultType, 1);
				btBonusSocketOption = btMainAttribute | 0x10;
			}
			else if (g_PentagramSystem.IsKindPentagram(iResultType) == true)
			{
				BYTE btEnableSlot[5];
				g_PentagramSystem.GetMakePentagramSlotCountNKind(btEnableSlot, iResultType);

				for (int n = 0; n < 5; n++)
				{
					SocketOption[n] = (btEnableSlot[n] == TRUE) ? 0xFE : 0xFF;
				}
			}

			int iDurability = ItemGetDurability(iResultType, 0, 0, 0);

			for (int n = 0; n < iResultCount; n++)
			{
				ItemSerialCreateSend(aIndex, 230, 0, 0, iResultType, 0, iDurability, 0, 0, 0, 0, 0, 0, 0, SocketOption, btBonusSocketOption);
			}

			btResult = PENTAGRAM_MIX_SUCCESS;
		}
	}

	lpObj->m_PlayerData->m_PentagramMixLock = FALSE;
	gObjInventoryCommit(aIndex);

	g_Log.Add("[PentagramJewelRefineInventory] [%s][%s] Pentagram Refine did : RefineType:%d Result:%d", lpObj->AccountID, lpObj->Name, iRefineType, btResult);
	return btResult;
}

// 61:61 (dump 1405B1520): type 0 levels up the errtel option of a rank slot, type 1 adds a rank to the errtel using another
// errtel of the same kind and rank (all options at level 7+)
BYTE CPentagramMixSystem::PentagramJewel_UpgradeInInventory(int aIndex, int iUpgradeType, int iTargetLevel, int iRankSlot, BYTE btSpecialMode, BYTE btLuckyCharmPos,
	BYTE btChaosCharmPos, BYTE btJewelPos, BYTE *lpGroup1, BYTE *lpGroup2, BYTE *lpGroup3, BYTE *lpGroup4)
{
	if (ObjectMaxRange(aIndex) == false || gObjIsConnected(aIndex) == FALSE)
	{
		return PENTAGRAM_MIX_FAIL;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (this->CheckMixState(lpObj, "PentagramJewel_UpgradeInInventory") == false)
	{
		return PENTAGRAM_MIX_FAIL;
	}

	if (lpObj->m_PlayerData->m_PentagramMixLock == TRUE)
	{
		g_Log.Add("[PentagramJewel_UpgradeInInventory] [%s][%s] Inventory PentagramMixLock ON!", lpObj->AccountID, lpObj->Name);
		return PENTAGRAM_MIX_LOCKED;
	}

	if (lpObj->m_PlayerData->m_bPStoreOpen == true)
	{
		g_Log.Add("[PentagramJewel_UpgradeInInventory] [%s][%s] is Already Opening PShop, Pentagram Refine(Mix) Failed", lpObj->AccountID, lpObj->Name);
		return PENTAGRAM_MIX_PSHOP_OPEN;
	}

	if (btJewelPos < INVETORY_WEAR_SIZE || btJewelPos >= MAIN_INVENTORY_SIZE || lpObj->pInventory[btJewelPos].IsItem() == FALSE ||
		g_PentagramSystem.IsPentagramJewel(&lpObj->pInventory[btJewelPos]) == false)
	{
		g_Log.Add("[PentagramJewel_UpgradeInInventory] [%s][%s] Source Item Not Match!", lpObj->AccountID, lpObj->Name);
		return PENTAGRAM_MIX_SOURCE_MISMATCH;
	}

	switch (lpObj->pInventory[btJewelPos].m_Type)
	{
		case ITEMGET(12,222):	// beginner errtels can not be upgraded
		case ITEMGET(12,232):
		case ITEMGET(12,242):
		case ITEMGET(12,252):
			g_Log.Add("[PentagramJewel_UpgradeInInventory] [%s][%s] Beginner PentagramJewel(Ertel) Upgrade Failed", lpObj->AccountID, lpObj->Name);
			return PENTAGRAM_MIX_PSHOP_OPEN;
	}

	if (g_ItemRestriction.IsBlocked(lpObj, &lpObj->pInventory[btJewelPos], g_ItemRestriction.m_bAllowPentagramMix) == true)	// dump 1405B171C
	{
		g_Log.Add("[PentagramJewel_UpgradeInInventory] [%s][%s] Restricted PentagramJewel(Ertel) Upgrade Failed", lpObj->AccountID, lpObj->Name);
		return PENTAGRAM_MIX_PSHOP_OPEN;
	}

	lpObj->m_PlayerData->m_PentagramMixLock = TRUE;

	BYTE btResult = PENTAGRAM_MIX_FAIL;

	if (iUpgradeType == 0)
	{
		BYTE * lpGroup[4] = { lpGroup1, lpGroup2, lpGroup3, lpGroup4 };
		btResult = this->JewelLevelUpgrade(lpObj, iTargetLevel, iRankSlot, btSpecialMode, btLuckyCharmPos, btChaosCharmPos, btJewelPos, lpGroup);
	}
	else if (iUpgradeType == 1)
	{
		btResult = this->JewelRankUpgrade(lpObj, btJewelPos, lpGroup1[0]);
	}

	lpObj->m_PlayerData->m_PentagramMixLock = FALSE;
	gObjInventoryCommit(aIndex);

	g_Log.Add("[PentagramJewelUpgradeInventory] [%s][%s] Pentagram Jewel Upgrade did : UpgradeType:%d Result:%d", lpObj->AccountID, lpObj->Name, iUpgradeType, btResult);
	return btResult;
}

BYTE CPentagramMixSystem::JewelLevelUpgrade(LPOBJ lpObj, int iTargetLevel, int iRankSlot, BYTE btSpecialMode, BYTE btLuckyCharmPos, BYTE btChaosCharmPos, BYTE btJewelPos, BYTE **lpGroup)
{
	CItem * lpJewel = &lpObj->pInventory[btJewelPos];

	if (iRankSlot < 1 || iRankSlot > 5 || lpJewel->m_SocketOption[iRankSlot - 1] >= 0xFE)
	{
		g_Log.Add("[PentagramJewel_UpgradeInInventory_LevelUpgrade] [%s][%s] LevelUpgrade Source Item Not Match!", lpObj->AccountID, lpObj->Name);
		return PENTAGRAM_MIX_SOURCE_MISMATCH;
	}

	BYTE btSocket = lpJewel->m_SocketOption[iRankSlot - 1];
	int iLevel = (btSocket >> 4) + 1;

	if (iLevel != iTargetLevel || iLevel > 10)
	{
		g_Log.Add("[PentagramJewel_UpgradeInInventory_LevelUpgrade] [%s][%s] LevelUpgrade Protocol Value Is Not Match!", lpObj->AccountID, lpObj->Name);
		return PENTAGRAM_MIX_NOTFOUND;
	}

	JEWEL_LEVEL_UPGRADE_NEED_ITEM * lpNeed = NULL;

	for (int i = 0; i < 11; i++)
	{
		if (this->m_JewelLevelUpgradeNeedItemData[i].TargetItemLevel == iLevel)
		{
			lpNeed = &this->m_JewelLevelUpgradeNeedItemData[i];
			break;
		}
	}

	if (lpNeed == NULL)
	{
		return PENTAGRAM_MIX_NOTFOUND;
	}

	int iNeedCount[4];

	for (int i = 0; i < 4; i++)
	{
		PENTAGRAM_MIX_MATERIAL * lpMaterial = &lpNeed->Material[i];

		// the main errtel material grows with the rank slot
		iNeedCount[i] = (lpMaterial->Type < 0) ? 0 : lpMaterial->Count + ((i == 0) ? 2 * (iRankSlot - 1) : 0);

		if (iNeedCount[i] > 0 && this->CheckMaterialGroup(lpObj, lpGroup[i], ITEMGET(lpMaterial->Type, lpMaterial->Index), iNeedCount[i]) < 0)
		{
			g_Log.Add("[PentagramJewel_UpgradeInInventory_LevelUpgrade] [%s][%s] LevelUpgrade Sub Item Not Match!", lpObj->AccountID, lpObj->Name);
			return PENTAGRAM_MIX_MATERIAL_MISMATCH;
		}
	}

	bool bLuckyCharm = (btLuckyCharmPos >= INVETORY_WEAR_SIZE && btLuckyCharmPos < MAIN_INVENTORY_SIZE && lpObj->pInventory[btLuckyCharmPos].m_Type == ITEMGET(14,189));
	bool bChaosCharm = (btChaosCharmPos >= INVETORY_WEAR_SIZE && btChaosCharmPos < MAIN_INVENTORY_SIZE && lpObj->pInventory[btChaosCharmPos].m_Type == ITEMGET(14,190));

	if (bLuckyCharm == true && bChaosCharm == true)
	{
		g_Log.Add("[PentagramJewel_UpgradeInInventory_LevelUpgrade] [%s][%s] LevelUpgrade Source Item Is Not Match!, PentagramJewelUpgrade Failed", lpObj->AccountID, lpObj->Name);
		return PENTAGRAM_MIX_MATERIAL_MISMATCH;
	}

	if (this->PayMixMoney(lpObj, lpNeed->NeedMoney) == false)
	{
		g_Log.Add("[PentagramJewel_UpgradeInInventory_LevelUpgrade] [%s][%s] LevelUpgrade Money Not Enough!", lpObj->AccountID, lpObj->Name);
		return PENTAGRAM_MIX_NOT_ENOUGH_ZEN;
	}

	PENTAGRAM_JEWEL_ITEM_OPTION * lpOption = this->GetJewelOption(lpJewel->m_Type, iRankSlot, btSocket & 0x0F);
	int iSuccessRate = (lpOption != NULL) ? lpOption->LevelUpgradeValue[iLevel] : 0;

	if (bLuckyCharm == true)
	{
		iSuccessRate += ItemAttribute[ITEMGET(14,189)].Level * 100;
	}

	// the special mode rolled by the previous success is only accepted once
	if (btSpecialMode != 0 && btSpecialMode == lpObj->m_PlayerData->m_btPentagramSpecialMode)
	{
		switch (btSpecialMode)
		{
			case PENTAGRAM_SPECIAL_ADD_RATE_5:
				iSuccessRate += 500;
				break;
			case PENTAGRAM_SPECIAL_ADD_RATE_10:
				iSuccessRate += 1000;
				break;
			case PENTAGRAM_SPECIAL_SKIP_2_LEVELS:
				iLevel += 1;
				break;
			case PENTAGRAM_SPECIAL_SKIP_3_LEVELS:
				iLevel += 2;
				break;
		}

		g_Log.Add("[PentagramJewel_UpgradeInInventory_LevelUpgrade] [%s][%s] SpecialMode:%d", lpObj->AccountID, lpObj->Name, btSpecialMode);
	}

	lpObj->m_PlayerData->m_btPentagramSpecialMode = 0;

	if (iSuccessRate > 10000)
	{
		iSuccessRate = 10000;
	}

	if (iLevel > 10)
	{
		iLevel = 10;
	}

	BYTE btNewSpecialMode = 0;

	if ((int)(GetLargeRand() % 10000 + 1) <= this->m_SpecialMode.OpenRate)
	{
		int iRand = GetLargeRand() % 10000 + 1;

		if (iRand < this->m_SpecialMode.OneOpAddRateLv5)
		{
			btNewSpecialMode = PENTAGRAM_SPECIAL_ADD_RATE_5;
		}
		else if (iRand < this->m_SpecialMode.OneOpAddRateLv5 + this->m_SpecialMode.TwoOpAddRateLv10)
		{
			btNewSpecialMode = PENTAGRAM_SPECIAL_ADD_RATE_10;
		}
		else if (iRand < this->m_SpecialMode.OneOpAddRateLv5 + this->m_SpecialMode.TwoOpAddRateLv10 + this->m_SpecialMode.ThreeOpSkip2Levels)
		{
			btNewSpecialMode = PENTAGRAM_SPECIAL_SKIP_2_LEVELS;
		}
		else
		{
			btNewSpecialMode = PENTAGRAM_SPECIAL_SKIP_3_LEVELS;
		}
	}

	for (int i = 0; i < 4; i++)
	{
		if (iNeedCount[i] > 0)
		{
			this->DeleteMaterialGroup(lpObj, lpGroup[i], ITEMGET(lpNeed->Material[i].Type, lpNeed->Material[i].Index), iNeedCount[i]);
		}
	}

	if (bLuckyCharm == true)
	{
		this->DeleteInventoryItem(lpObj, btLuckyCharmPos);
	}

	if (bChaosCharm == true)
	{
		this->DeleteInventoryItem(lpObj, btChaosCharmPos);
	}

	if ((int)(GetLargeRand() % 10000 + 1) <= iSuccessRate)
	{
		lpJewel->m_SocketOption[iRankSlot - 1] = (iLevel << 4) | (btSocket & 0x0F);
		lpJewel->m_Level = iLevel;
		GSProtocol.GCInventoryItemOneSend(lpObj->m_Index, btJewelPos);

		g_Log.Add("[PentagramJewel_UpgradeInInventory_LevelUpgrade] [%s][%s] LevelUpgrade Success - TargetRank:%d, SuccessLevel:%d",
			lpObj->AccountID, lpObj->Name, iRankSlot, iLevel);
		g_AnniversaryEvent.AddProgress(lpObj->m_Index, -1, ANNIVERSARY_OBJ_PENTAGRAM, -1);	// dump 1405B29FB

		if (btNewSpecialMode != 0)
		{
			lpObj->m_PlayerData->m_btPentagramSpecialMode = btNewSpecialMode;
			return btNewSpecialMode;
		}

		return PENTAGRAM_MIX_SUCCESS;
	}

	if (bChaosCharm == true)
	{
		lpJewel->m_SocketOption[iRankSlot - 1] = btSocket & 0x0F;
		lpJewel->m_Level = 0;
		GSProtocol.GCInventoryItemOneSend(lpObj->m_Index, btJewelPos);

		g_Log.Add("[PentagramJewel_UpgradeInInventory_LevelUpgrade][%s][%s] Pentagram Level Upgrade Fail with PentagramChaosCharm - ItemType : %d --> 0",
			lpObj->AccountID, lpObj->Name, lpJewel->m_Type);
	}
	else
	{
		this->DeleteInventoryItem(lpObj, btJewelPos);
		g_Log.Add("[PentagramJewel_UpgradeInInventory_LevelUpgrade][%s][%s] Pentagram Level Upgrade Fail!!!", lpObj->AccountID, lpObj->Name);
	}

	return PENTAGRAM_MIX_FAIL;
}

BYTE CPentagramMixSystem::JewelRankUpgrade(LPOBJ lpObj, BYTE btJewelPos, BYTE btSubJewelPos)
{
	CItem * lpJewel = &lpObj->pInventory[btJewelPos];

	if (btSubJewelPos == btJewelPos || btSubJewelPos < INVETORY_WEAR_SIZE || btSubJewelPos >= MAIN_INVENTORY_SIZE ||
		lpObj->pInventory[btSubJewelPos].IsItem() == FALSE || lpObj->pInventory[btSubJewelPos].m_Type != lpJewel->m_Type)
	{
		g_Log.Add("[PentagramJewel_UpgradeInInventory_RankUpgrade] [%s][%s] RankUpgrade Sub Item Not Match!", lpObj->AccountID, lpObj->Name);
		return PENTAGRAM_MIX_SOURCE_MISMATCH;
	}

	CItem * lpSub = &lpObj->pInventory[btSubJewelPos];

	if ((lpJewel->m_BonusSocketOption >> 4) >= this->m_iMaxErrtelRankUp)
	{
		g_Log.Add("[PentagramJewel_UpgradeInInventory_RankUpgrade] [%s][%s] Source Item Max Rank Reached [%d >= %d]",
			lpObj->AccountID, lpObj->Name, lpJewel->m_BonusSocketOption >> 4, this->m_iMaxErrtelRankUp);
		return PENTAGRAM_MIX_NOTFOUND;
	}

	int iJewelRank = 0;
	int iSubRank = 0;

	for (int i = 0; i < 5; i++)
	{
		if (lpJewel->m_SocketOption[i] < 0xFE)
		{
			if ((lpJewel->m_SocketOption[i] >> 4) < 7)
			{
				g_Log.Add("[PentagramJewel_UpgradeInInventory_RankUpgrade] [%s][%s] RankUpgrade Source Item Level Error!", lpObj->AccountID, lpObj->Name);
				return PENTAGRAM_MIX_MATERIAL_MISMATCH;
			}

			iJewelRank++;
		}

		if (lpSub->m_SocketOption[i] < 0xFE)
		{
			if ((lpSub->m_SocketOption[i] >> 4) < 7)
			{
				g_Log.Add("[PentagramJewel_UpgradeInInventory_RankUpgrade] [%s][%s] RankUpgrade Sub Item Level Error!", lpObj->AccountID, lpObj->Name);
				return PENTAGRAM_MIX_MATERIAL_MISMATCH;
			}

			iSubRank++;
		}
	}

	int iTargetRank = iJewelRank + 1;

	if (iJewelRank == 0 || iJewelRank != iSubRank || iTargetRank > 5)
	{
		g_Log.Add("[PentagramJewel_UpgradeInInventory_RankUpgrade] [%s][%s] RankUpgrade Sub Item Not Match!", lpObj->AccountID, lpObj->Name);
		return PENTAGRAM_MIX_SOURCE_MISMATCH;
	}

	JEWEL_RANK_UPGRADE_DETERMINE_RATE * lpRate = NULL;
	int iNeedMoney = 0;

	for (int i = 0; i < 4; i++)
	{
		if (this->m_JewelRankUpgradeDetermineRate[i].RankStep == iTargetRank)
		{
			lpRate = &this->m_JewelRankUpgradeDetermineRate[i];
		}

		if (this->m_JewelRankUpgradeNeedItemData[i].TargetItemRank == iTargetRank)
		{
			iNeedMoney = this->m_JewelRankUpgradeNeedItemData[i].NeedMoney;
		}
	}

	bool bEmptySlot = false;

	for (int i = 1; i < 5; i++)
	{
		if (lpJewel->m_SocketOption[i] >= 0xFE)
		{
			bEmptySlot = true;
		}
	}

	if (lpRate == NULL || bEmptySlot == false)
	{
		return PENTAGRAM_MIX_NOTFOUND;
	}

	if (this->PayMixMoney(lpObj, iNeedMoney) == false)
	{
		g_Log.Add("[PentagramJewel_UpgradeInInventory_RankUpgrade] [%s][%s] Upgrade Money Not Enough!", lpObj->AccountID, lpObj->Name);
		return PENTAGRAM_MIX_NOT_ENOUGH_ZEN;
	}

	// the new rank goes to the socket picked by Socket2Rate..Socket5Rate
	int iSlot = -1;

	for (int iTry = 0; iTry < 250 && iSlot == -1; iTry++)
	{
		int iRand = GetLargeRand() % 10000;
		int iRateSum = 0;

		for (int k = 0; k < 4; k++)
		{
			iRateSum += lpRate->RankRate[k];

			if (iRand < iRateSum)
			{
				if (lpJewel->m_SocketOption[k + 1] >= 0xFE)
				{
					iSlot = k + 1;
				}

				break;
			}
		}
	}

	for (int k = 1; k < 5 && iSlot == -1; k++)
	{
		if (lpJewel->m_SocketOption[k] >= 0xFE)
		{
			iSlot = k;
		}
	}

	this->DeleteInventoryItem(lpObj, btSubJewelPos);

	lpJewel->m_SocketOption[iSlot] = this->GetRandomJewelOption(lpJewel->m_Type, iSlot + 1);
	lpJewel->m_Level = 0;
	lpJewel->m_BonusSocketOption = ((iSlot + 1) << 4) | (lpJewel->m_BonusSocketOption & 0x0F);
	GSProtocol.GCInventoryItemOneSend(lpObj->m_Index, btJewelPos);

	g_Log.Add("[PentagramJewel_UpgradeInInventory_RankUpgrade] [%s][%s] RankUpgrade success. Rank:%d Option:%d Socket[%d,%d,%d,%d,%d]",
		lpObj->AccountID, lpObj->Name, iSlot + 1, lpJewel->m_SocketOption[iSlot], lpJewel->m_SocketOption[0], lpJewel->m_SocketOption[1],
		lpJewel->m_SocketOption[2], lpJewel->m_SocketOption[3], lpJewel->m_SocketOption[4]);

	return PENTAGRAM_MIX_SUCCESS;
}

// 61:73 (dump 1405B9520): earring (KindB 77) level +1 with the EarringLevelUp row of its level, material 1 from 28 positions.
// The dump answers 0 on success and 1 on failure; a failure takes one level (levels 7+ drop to 0)
BYTE CPentagramMixSystem::EarringItem_UpgradeInInventory(int aIndex, BYTE btEarringPos, BYTE *lpMaterials)
{
	if (ObjectMaxRange(aIndex) == false || gObjIsConnected(aIndex) == FALSE)
	{
		return 1;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER || lpObj->CloseType != -1 || lpObj->m_bMapSvrMoveReq == true || lpObj->m_State == 32 || lpObj->m_bMapSvrMoveQuit == true)
	{
		return 1;
	}

	if (lpObj->m_PlayerData->m_PentagramMixLock == TRUE || lpObj->m_PlayerData->m_bPStoreOpen == true)
	{
		g_Log.Add("[EarringItem_UpgradeInInventory] [%s][%s] Inventory PentagramMixLock ON or PShop open", lpObj->AccountID, lpObj->Name);
		return 1;
	}

	// dump 1405B964B: the earring upgrade belongs to the Chaos Machine enchant window (0x5C0 >> 6 = 23), not to the Adniel
	// window (21); index, account, name and IP to the log and to the anti-hack file (1402A5D90)
	if (lpObj->m_IfState.use == 1 && lpObj->m_IfState.type != ENCHANT_MIX_IFSTATE)
	{
		g_Log.AddC(TColor::Red, "[ANTI-HACK] (%d)[%s][%s][%s] Try to use %s without Using NPC", lpObj->m_Index, lpObj->AccountID, lpObj->Name, lpObj->m_PlayerData->Ip_addr, "CPentagramMixSystem::EarringItem_UpgradeInInventory");
		AntiHackLog->Output("[ANTI-HACK] (%d)[%s][%s][%s] Try to use %s without Using NPC", lpObj->m_Index, lpObj->AccountID, lpObj->Name, lpObj->m_PlayerData->Ip_addr, "CPentagramMixSystem::EarringItem_UpgradeInInventory");
		AntiHackEvent(lpObj, "NPC_BYPASS", "function=EarringItem_UpgradeInInventory");
		return 1;
	}

	if (btEarringPos < INVETORY_WEAR_SIZE || btEarringPos >= MAIN_INVENTORY_SIZE || lpObj->pInventory[btEarringPos].IsItem() == FALSE ||
		GetItemKindB(lpObj->pInventory[btEarringPos].m_Type) != ITEM_KIND_B_EARRING)
	{
		g_Log.Add("[EarringItem_UpgradeInInventory] [%s][%s] LevelUpgrade Source Item Not Match!", lpObj->AccountID, lpObj->Name);
		return 1;
	}

	CItem * lpEarring = &lpObj->pInventory[btEarringPos];
	PENTAGRAM_LEVEL_MIX * lpMix = NULL;

	for (int i = 0; i < PENTAGRAM_MIX_LEVEL_COUNT; i++)
	{
		if (this->m_EarringLevelUp[i].ReqLevel == lpEarring->m_Level && this->m_EarringLevelUp[i].Material[0].Type >= 0)
		{
			lpMix = &this->m_EarringLevelUp[i];
			break;
		}
	}

	if (lpMix == NULL)
	{
		g_Log.Add("[EarringItem_UpgradeInInventory] [%s][%s] No EarringLevelUp for level %d", lpObj->AccountID, lpObj->Name, lpEarring->m_Level);
		return 1;
	}

	int iMaterialType = ITEMGET(lpMix->Material[0].Type, lpMix->Material[0].Index);

	if (this->CheckMaterialGroup(lpObj, lpMaterials, iMaterialType, lpMix->Material[0].Count, EARRING_MIX_MATERIAL_SLOTS) < 0)
	{
		g_Log.Add("[EarringItem_UpgradeInInventory] [%s][%s] LevelUpgrade Sub Item Not Match!", lpObj->AccountID, lpObj->Name);
		return PENTAGRAM_MIX_SOURCE_MISMATCH;
	}

	lpObj->m_PlayerData->m_PentagramMixLock = TRUE;

	if (this->PayMixMoney(lpObj, lpMix->NeedMoney) == false)
	{
		lpObj->m_PlayerData->m_PentagramMixLock = FALSE;
		g_Log.Add("[EarringItem_UpgradeInInventory] [%s][%s] LevelUpgrade Money Not Enough!", lpObj->AccountID, lpObj->Name);
		return PENTAGRAM_MIX_NOT_ENOUGH_ZEN;
	}

	int iSuccessRate = min(lpMix->SuccessRate, 1000000);
	BYTE btResult;

	this->DeleteMaterialGroup(lpObj, lpMaterials, iMaterialType, lpMix->Material[0].Count, EARRING_MIX_MATERIAL_SLOTS);

	if ((int)(GetLargeRand() % 1000000 + 1) > iSuccessRate)
	{
		if (lpEarring->m_Level >= 7)
		{
			lpEarring->m_Level = 0;
		}
		else if (lpEarring->m_Level >= 1)
		{
			lpEarring->m_Level--;
		}

		btResult = 1;
		g_Log.Add("[EarringItem_UpgradeInInventory] [%s][%s] LevelUpgrade Fail!!! Level:%d", lpObj->AccountID, lpObj->Name, lpEarring->m_Level);
	}
	else
	{
		lpEarring->m_Level++;
		btResult = 0;
		g_Log.Add("[EarringItem_UpgradeInInventory] [%s][%s] LevelUpgrade Success - SuccessLevel:%d", lpObj->AccountID, lpObj->Name, lpEarring->m_Level);
		g_AnniversaryEvent.AddProgress(aIndex, -1, ANNIVERSARY_OBJ_EARRING, -1);	// dump 1405B9F4D
	}

	GSProtocol.GCInventoryItemOneSend(aIndex, btEarringPos);
	gObjCalCharacter.CalcCharacter(aIndex);

	lpObj->m_PlayerData->m_PentagramMixLock = FALSE;
	gObjInventoryCommit(aIndex);
	return btResult;
}

bool CPentagramMixSystem::LoadWingAttributeScript(char *pchFileName)
{
	memset(this->m_iWingErrtelAddRate, 0, sizeof(this->m_iWingErrtelAddRate));
	memset(this->m_iWingMainOptionValue, 0, sizeof(this->m_iWingMainOptionValue));
	memset(this->m_WingAddOptionData, 0, sizeof(this->m_WingAddOptionData));
	this->m_iWingAddOptionApplyRate = 750;

	for (int i = 0; i < PENTAGRAM_WING_ADD_OPTION_COUNT; i++)
	{
		this->m_WingAddOptionData[i].Index = -1;
	}

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(pchFileName);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("[PentagramMixSystem] PentagramSystem Wing Option Script file Load failed. (%s) (%s)", pchFileName, res.description());
		return false;
	}

	pugi::xml_node pentagramsystem = file.child("PentagramSystem");
	pugi::xml_node addrate = pentagramsystem.child("ErrtelAddSucessRate");
	pugi::xml_node mainoption = pentagramsystem.child("MainOption");
	pugi::xml_node addoptions = pentagramsystem.child("AdditionalOptions");
	char szTemp[32];

	for (int i = 0; i < 11; i++)
	{
		sprintf(szTemp, "Level%d", i);
		this->m_iWingErrtelAddRate[i] = addrate.attribute(szTemp).as_int();
	}

	for (int i = 0; i < PENTAGRAM_WING_OPTION_LEVELS; i++)
	{
		sprintf(szTemp, "Value%d", i);
		this->m_iWingMainOptionValue[i] = mainoption.attribute(szTemp).as_int();
	}

	this->m_iWingAddOptionApplyRate = addoptions.attribute("ApplyChanceRate").as_int(750);

	int iCount = 0;

	for (pugi::xml_node option = addoptions.child("Option"); option && iCount < PENTAGRAM_WING_ADD_OPTION_COUNT; option = option.next_sibling("Option"))
	{
		PENTAGRAM_WING_ADD_OPTION * lpOption = &this->m_WingAddOptionData[iCount++];

		lpOption->Index = option.attribute("Index").as_int();
		lpOption->Rate = option.attribute("Rate").as_int();

		for (int i = 0; i < PENTAGRAM_WING_OPTION_LEVELS; i++)
		{
			sprintf(szTemp, "Value%d", i);
			lpOption->Value[i] = option.attribute(szTemp).as_int();
		}
	}

	return true;
}

// 4th wing (ItemKindB 76) at btPos (7 = equipped) that can take an elemental option
CItem * CPentagramMixSystem::GetPentagramWing(LPOBJ lpObj, BYTE btPos)
{
	if (btPos >= MAIN_INVENTORY_SIZE || lpObj->pInventory[btPos].IsItem() == FALSE ||
		GetItemKindB(lpObj->pInventory[btPos].m_Type) != WING_GRADED_KINDB_4TH || lpObj->pInventory[btPos].IsPeriodItem() == TRUE)
	{
		return NULL;
	}

	return &lpObj->pInventory[btPos];
}

int CPentagramMixSystem::GetWingOptionValue(LPOBJ lpObj, int iOptionType)
{
	if (lpObj->Type != OBJ_USER)
	{
		return 0;
	}

	CItem * lpWing = this->GetPentagramWing(lpObj, 7);

	if (lpWing == NULL || lpWing->m_IsValidItem == false)
	{
		return 0;
	}

	if (iOptionType == PENTAGRAM_WING_OPT_MAIN)
	{
		return (lpWing->m_BonusSocketOption != 0xFF) ? this->m_iWingMainOptionValue[lpWing->m_BonusSocketOption & 0x0F] : 0;
	}

	BYTE btOption = lpWing->m_SocketOption[4];

	if (btOption == 0xFF || (btOption >> 4) != iOptionType)
	{
		return 0;
	}

	for (int i = 0; i < PENTAGRAM_WING_ADD_OPTION_COUNT; i++)
	{
		if (this->m_WingAddOptionData[i].Index == iOptionType)
		{
			return this->m_WingAddOptionData[i].Value[btOption & 0x0F];
		}
	}

	return 0;
}

// 61:00 (dump 1405B7EE0). Success by ErrtelAddSucessRate of the errtel level: main option at level 0 and, by
// ApplyChanceRate, an additional option by Rate. 1 success, 2 failure.
BYTE CPentagramMixSystem::PentagramWingAddOption(int aIndex, PMSG_REQ_PENTAGRAM_WING_ADD_OPTION *lpMsg)
{
	if (ObjectMaxRange(aIndex) == false || gObjIsConnected(aIndex) == FALSE || gObj[aIndex].Type != OBJ_USER)
	{
		return PENTAGRAM_MIX_FAIL;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->m_PlayerData->m_PentagramMixLock == TRUE)
	{
		return PENTAGRAM_MIX_LOCKED;
	}

	if (lpObj->m_PlayerData->m_bPStoreOpen == true)
	{
		return PENTAGRAM_MIX_PSHOP_OPEN;
	}

	PENTAGRAM_LEVEL_MIX * lpMix = &this->m_WingAddOption;
	CItem * lpWing = this->GetPentagramWing(lpObj, lpMsg->btWingPos);
	BYTE btErrtelPos = lpMsg->btErrtelPos;
	BYTE btCharmPos = lpMsg->btCharmPos;

	if (lpWing == NULL || lpMsg->btWingPos < INVETORY_WEAR_SIZE || btErrtelPos < INVETORY_WEAR_SIZE || btErrtelPos >= MAIN_INVENTORY_SIZE ||
		g_PentagramSystem.IsPentagramJewel(&lpObj->pInventory[btErrtelPos]) == false)
	{
		g_Log.Add("[PentagramWingAddOption] [%s][%s] WingAddOption(Mix) Source Item Not Match!", lpObj->AccountID, lpObj->Name);
		return PENTAGRAM_MIX_MATERIAL_MISMATCH;
	}

	int iErrtelLevel = lpObj->pInventory[btErrtelPos].m_Level;

	if (iErrtelLevel < 0 || iErrtelLevel > 10)
	{
		g_Log.Add("[PentagramWingAddOption] [%s][%s] WingAddOption(Mix) Source Item Not Match! (Errtel Level)", lpObj->AccountID, lpObj->Name);
		return PENTAGRAM_MIX_MATERIAL_MISMATCH;
	}

	// material 1 / 2 of the row are the wing and the errtel
	if ((lpMix->Material[2].Type >= 0 && lpMix->Material[2].Count > 0 &&
		this->CheckMaterialGroup(lpObj, lpMsg->btMaterial3Pos, ITEMGET(lpMix->Material[2].Type, lpMix->Material[2].Index), lpMix->Material[2].Count, 9) < 0) ||
		(lpMix->Material[3].Type >= 0 && lpMix->Material[3].Count > 0 &&
		this->CheckMaterialGroup(lpObj, lpMsg->btMaterial4Pos, ITEMGET(lpMix->Material[3].Type, lpMix->Material[3].Index), lpMix->Material[3].Count, 3) < 0))
	{
		g_Log.Add("[PentagramWingAddOption] [%s][%s] WingAddOption(Mix) Source Item Not Match!", lpObj->AccountID, lpObj->Name);
		return PENTAGRAM_MIX_MATERIAL_MISMATCH;
	}

	// dump 1405B7EE0: the +10 rate needs a Pentagram Lucky Charm in the slot (0..238)
	bool bLuckyCharm = (btCharmPos < INVENTORY_SIZE && lpObj->pInventory[btCharmPos].IsItem() == TRUE && lpObj->pInventory[btCharmPos].m_Type == ITEMGET(14,189));

	lpObj->m_PlayerData->m_PentagramMixLock = TRUE;

	if (this->PayMixMoney(lpObj, lpMix->NeedMoney) == false)
	{
		lpObj->m_PlayerData->m_PentagramMixLock = FALSE;
		g_Log.Add("[PentagramWingAddOption] [%s][%s] Upgrade Money Not Enough!", lpObj->AccountID, lpObj->Name);
		return PENTAGRAM_MIX_NOT_ENOUGH_ZEN;
	}

	int iSuccessRate = this->m_iWingErrtelAddRate[iErrtelLevel] + (bLuckyCharm ? 10 : 0);

	if (iSuccessRate > 100)
	{
		iSuccessRate = 100;
	}

	// dump 1405B8EC0: any charm position but 0xFF takes one Pentagram Lucky Charm from the inventory (by code), then the errtel and the
	// materials go
	if (btCharmPos != 0xFF)
	{
		gObjDeleteItemCount(lpObj, ITEMGET(14,189), 1, "PentagramWingAddOption");
	}

	this->DeleteInventoryItem(lpObj, btErrtelPos);

	if (lpMix->Material[2].Type >= 0 && lpMix->Material[2].Count > 0)
	{
		this->DeleteMaterialGroup(lpObj, lpMsg->btMaterial3Pos, ITEMGET(lpMix->Material[2].Type, lpMix->Material[2].Index), lpMix->Material[2].Count, 9);
	}

	if (lpMix->Material[3].Type >= 0 && lpMix->Material[3].Count > 0)
	{
		this->DeleteMaterialGroup(lpObj, lpMsg->btMaterial4Pos, ITEMGET(lpMix->Material[3].Type, lpMix->Material[3].Index), lpMix->Material[3].Count, 3);
	}

	BYTE btResult = 2;

	if ((int)(GetLargeRand() % 100) < iSuccessRate - 1)
	{
		lpWing->m_BonusSocketOption = 0;

		if ((int)(GetLargeRand() % 10000) < this->m_iWingAddOptionApplyRate)
		{
			int iRateSum = 0;

			for (int i = 0; i < PENTAGRAM_WING_ADD_OPTION_COUNT; i++)
			{
				if (this->m_WingAddOptionData[i].Index >= 0)
				{
					iRateSum += this->m_WingAddOptionData[i].Rate;
				}
			}

			// dump 1405B7EE0: a draw of 1..sum over the cumulated rates; past the last one the option is -1 (0xF0)
			int iRand = (iRateSum > 0) ? (int)(GetLargeRand() % iRateSum) + 1 : 0;
			int iOption = -1;

			for (int i = 0; i < PENTAGRAM_WING_ADD_OPTION_COUNT && iRateSum > 0; i++)
			{
				if (this->m_WingAddOptionData[i].Index < 0)
				{
					continue;
				}

				if (iRand < this->m_WingAddOptionData[i].Rate)
				{
					iOption = this->m_WingAddOptionData[i].Index;
					break;
				}

				iRand -= this->m_WingAddOptionData[i].Rate;
			}

			lpWing->m_SocketOption[4] = (BYTE)(iOption << 4);
		}

		// dump 1405B7EE0: the wing is converted again with its new options
		lpWing->Convert(lpWing->m_Type, lpWing->m_Option1, lpWing->m_Option2, lpWing->m_Option3, lpWing->m_NewOption, lpWing->m_SetOption,
			lpWing->m_ItemOptionEx, lpWing->m_SocketOption, lpWing->m_BonusSocketOption, 0, CURRENT_DB_VERSION);
		GSProtocol.GCInventoryItemOneSend(aIndex, lpMsg->btWingPos);
		btResult = PENTAGRAM_MIX_SUCCESS;

		g_Log.Add("[PentagramWingAddOption] [%s][%s] WingAddOption(Mix) Success - Wing:%d MainOption:%d AddOption:%d",
			lpObj->AccountID, lpObj->Name, lpWing->m_Type, lpWing->m_BonusSocketOption, lpWing->m_SocketOption[4]);
	}
	else
	{
		g_Log.Add("[PentagramWingAddOption] [%s][%s] WingAddOption(Mix) Fail!!! (%d)", lpObj->AccountID, lpObj->Name, iSuccessRate);
	}

	lpObj->m_PlayerData->m_PentagramMixLock = FALSE;
	gObjInventoryCommit(aIndex);
	return btResult;
}

// 61:50 (dump 1405B8640). Both options of the wing go
// up one level on success and down one on failure. Row of WingOptionLevelUp by the main option level (the additional one
// once the main is at 15). 1 success, 2 failure.
BYTE CPentagramMixSystem::PentagramWingOptionLevelUp(int aIndex, PMSG_REQ_PENTAGRAM_WING_OPTION_LEVELUP *lpMsg)
{
	if (ObjectMaxRange(aIndex) == false || gObjIsConnected(aIndex) == FALSE || gObj[aIndex].Type != OBJ_USER)
	{
		return PENTAGRAM_MIX_FAIL;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->m_PlayerData->m_PentagramMixLock == TRUE)
	{
		return PENTAGRAM_MIX_LOCKED;
	}

	if (lpObj->m_PlayerData->m_bPStoreOpen == true)
	{
		return PENTAGRAM_MIX_PSHOP_OPEN;
	}

	CItem * lpWing = this->GetPentagramWing(lpObj, lpMsg->btWingPos);
	BYTE btCharmPos = lpMsg->btCharmPos;

	if (lpWing == NULL || lpMsg->btWingPos < INVETORY_WEAR_SIZE || (lpWing->m_BonusSocketOption == 0xFF && lpWing->m_SocketOption[4] == 0xFF))
	{
		g_Log.Add("[PentagramWingOptionLevelUp] [%s][%s] WingOptionLevelUp(Mix) Source Item Not Match! (WingPos)", lpObj->AccountID, lpObj->Name);
		return PENTAGRAM_MIX_MATERIAL_MISMATCH;
	}

	int iLevel = (lpWing->m_BonusSocketOption == 0xFF) ? 15 : (lpWing->m_BonusSocketOption & 0x0F);

	if (iLevel >= 15)
	{
		iLevel = (lpWing->m_SocketOption[4] == 0xFF) ? 15 : (lpWing->m_SocketOption[4] & 0x0F);

		if (iLevel >= 15)
		{
			g_Log.Add("[PentagramWingOptionLevelUp] [%s][%s] WingOptionLevelUp(Mix) Source Item Not Match! (Option has MaxLevel)", lpObj->AccountID, lpObj->Name);
			return PENTAGRAM_MIX_MATERIAL_MISMATCH;
		}
	}

	if (g_ItemRestriction.IsBlocked(lpObj, lpWing, g_ItemRestriction.m_bAllowPentagramMix) == true)	// dump 1405B87DA
	{
		g_Log.Add("[PentagramWingOptionLevelUp] [%s][%s] WingOptionLevelUp(Mix) Source Item Not Match! (Restricted Item)", lpObj->AccountID, lpObj->Name);
		return PENTAGRAM_MIX_MATERIAL_MISMATCH;
	}

	PENTAGRAM_LEVEL_MIX * lpMix = NULL;

	for (int i = 0; i < PENTAGRAM_MIX_LEVEL_COUNT; i++)
	{
		if (this->m_WingOptionLevelUp[i].ReqLevel == iLevel && this->m_WingOptionLevelUp[i].Material[0].Type >= 0)
		{
			lpMix = &this->m_WingOptionLevelUp[i];
			break;
		}
	}

	if (lpMix == NULL)
	{
		g_Log.Add("[PentagramWingOptionLevelUp] [%s][%s] WingOptionLevelUp(Mix) Not Found!!!", lpObj->AccountID, lpObj->Name);
		return PENTAGRAM_MIX_MATERIAL_MISMATCH;
	}

	bool bMaterial = (lpMix->Material[1].Type >= 0 && lpMix->Material[1].Count > 0);

	if (bMaterial == true && this->CheckMaterialGroup(lpObj, lpMsg->btMaterial2Pos, ITEMGET(lpMix->Material[1].Type, lpMix->Material[1].Index), lpMix->Material[1].Count, 9) < 0)
	{
		g_Log.Add("[PentagramWingOptionLevelUp] [%s][%s] WingOptionLevelUp(Mix) Source Item Not Match!", lpObj->AccountID, lpObj->Name);
		return PENTAGRAM_MIX_MATERIAL_MISMATCH;
	}

	// dump 1405B8640: the +100000 rate needs a Pentagram Lucky Charm in the slot (0..238)
	bool bLuckyCharm = (btCharmPos < INVENTORY_SIZE && lpObj->pInventory[btCharmPos].IsItem() == TRUE && lpObj->pInventory[btCharmPos].m_Type == ITEMGET(14,189));

	lpObj->m_PlayerData->m_PentagramMixLock = TRUE;

	if (this->PayMixMoney(lpObj, lpMix->NeedMoney) == false)
	{
		lpObj->m_PlayerData->m_PentagramMixLock = FALSE;
		g_Log.Add("[PentagramWingOptionLevelUp] [%s][%s] Upgrade Money Not Enough!", lpObj->AccountID, lpObj->Name);
		return PENTAGRAM_MIX_NOT_ENOUGH_ZEN;
	}

	int iSuccessRate = lpMix->SuccessRate + (bLuckyCharm ? 100000 : 0);

	if (bMaterial == true)
	{
		this->DeleteMaterialGroup(lpObj, lpMsg->btMaterial2Pos, ITEMGET(lpMix->Material[1].Type, lpMix->Material[1].Index), lpMix->Material[1].Count, 9);
	}

	// dump 1405B9310: one unit of the item in the charm slot is used, whatever it is (a stack loses 1 durability)
	if (btCharmPos < INVENTORY_SIZE && lpObj->pInventory[btCharmPos].IsItem() == TRUE)
	{
		CItem * lpCharm = &lpObj->pInventory[btCharmPos];

		if (IsOverlapItem(lpCharm->m_Type) == 0 || (int)lpCharm->m_Durability == 1)
		{
			gObjInventoryDeleteItem(aIndex, btCharmPos);
			GSProtocol.GCInventoryItemDeleteSend(aIndex, btCharmPos, 0);
		}
		else
		{
			lpCharm->m_Durability -= 1.0f;
			GSProtocol.GCItemDurSend(aIndex, btCharmPos, (BYTE)lpCharm->m_Durability, 0);
		}
	}

	bool bSuccess = (int)(GetLargeRand() % 1000000 + 1) < iSuccessRate;
	BYTE * lpOption[2] = { &lpWing->m_BonusSocketOption, &lpWing->m_SocketOption[4] };

	for (int i = 0; i < 2; i++)
	{
		if (*lpOption[i] == 0xFF)
		{
			continue;
		}

		int iOptionLevel = *lpOption[i] & 0x0F;

		if (bSuccess == true)
		{
			iOptionLevel = min(iOptionLevel + 1, 15);
		}
		else
		{
			iOptionLevel = max(iOptionLevel - 1, 0);
		}

		*lpOption[i] = (*lpOption[i] & 0xF0) | iOptionLevel;
	}

	// dump 1405B8640: the wing is converted again with its new option levels
	lpWing->Convert(lpWing->m_Type, lpWing->m_Option1, lpWing->m_Option2, lpWing->m_Option3, lpWing->m_NewOption, lpWing->m_SetOption,
		lpWing->m_ItemOptionEx, lpWing->m_SocketOption, lpWing->m_BonusSocketOption, 0, CURRENT_DB_VERSION);
	GSProtocol.GCInventoryItemOneSend(aIndex, lpMsg->btWingPos);

	g_Log.Add("[PentagramWingOptionLevelUp] [%s][%s] WingOptionLevelUp(Mix) %s - MainOption:%d AddOption:%d", lpObj->AccountID, lpObj->Name,
		bSuccess ? "Success" : "Fail", lpWing->m_BonusSocketOption, lpWing->m_SocketOption[4]);

	lpObj->m_PlayerData->m_PentagramMixLock = FALSE;
	gObjInventoryCommit(aIndex);
	return bSuccess ? PENTAGRAM_MIX_SUCCESS : 2;
}

static void ReadMasteryUpgrade(pugi::xml_node section, const char * szItem, int iLevels, bool bRank, std::vector<MASTERY_UPGRADE_RATE> & vtRate,
	std::vector<MASTERY_UPGRADE_ITEM> & vtItem)
{
	char szTemp[32];

	for (pugi::xml_node rate = section.child("Rate"); rate; rate = rate.next_sibling("Rate"))
	{
		MASTERY_UPGRADE_RATE Rate;
		memset(&Rate, 0, sizeof(Rate));

		Rate.Mastery = rate.attribute("Mastery").as_int();
		Rate.Rank = bRank ? rate.attribute("Rank").as_int(-1) : -1;

		for (int i = 0; i < iLevels; i++)
		{
			sprintf(szTemp, "SuccessRateLv%d", i);
			Rate.SuccessRate[i] = rate.attribute(szTemp).as_int();
		}

		vtRate.push_back(Rate);
	}

	for (pugi::xml_node item = section.child(szItem); item; item = item.next_sibling(szItem))
	{
		MASTERY_UPGRADE_ITEM Item;
		PENTAGRAM_MIX_MATERIAL Material[PENTAGRAM_MIX_MATERIAL_COUNT];

		ReadMixMaterials(item, Material);
		memcpy(Item.Material, Material, sizeof(Item.Material));
		Item.ItemCode = ITEMGET(item.attribute("Cat").as_int(), item.attribute("Index").as_int());
		Item.ResultCode = ITEMGET(item.attribute("ResultCat").as_int(), item.attribute("ResultIndex").as_int());
		vtItem.push_back(Item);
	}
}

bool CPentagramMixSystem::LoadElementalUpgradeScript(char *pchFileName)
{
	this->m_iMasteryPentagramUpgradeMoney = 0;
	this->m_iMasteryErrtelUpgradeMoney = 0;
	this->m_vtMasteryPentagramRate.clear();
	this->m_vtMasteryPentagramItem.clear();
	this->m_vtMasteryErrtelRate.clear();
	this->m_vtMasteryErrtelItem.clear();

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(pchFileName);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("[PentagramMixSystem] PentagramSystem Elemental Upgrade Script file Load failed. (%s) (%s)", pchFileName, res.description());
		return false;
	}

	pugi::xml_node upgrade = file.child("ElementalUpgrade");
	pugi::xml_node pentagram = upgrade.child("MasteryPentagramUpgrade");
	pugi::xml_node errtel = upgrade.child("MasteryErrtelUpgrade");

	this->m_iMasteryPentagramUpgradeMoney = pentagram.attribute("ReqMoney").as_int();
	this->m_iMasteryErrtelUpgradeMoney = errtel.attribute("ReqMoney").as_int();

	ReadMasteryUpgrade(pentagram, "Pentagram", 16, false, this->m_vtMasteryPentagramRate, this->m_vtMasteryPentagramItem);
	ReadMasteryUpgrade(errtel, "Errtel", 11, true, this->m_vtMasteryErrtelRate, this->m_vtMasteryErrtelItem);
	return true;
}

bool CPentagramMixSystem::CheckBusy(LPOBJ lpObj)
{
	if (lpObj->m_PlayerData->m_PentagramMixLock == TRUE)
	{
		g_Log.Add("[PentagramMix] [%s][%s] Pentagram mix is already working", lpObj->AccountID, lpObj->Name);
		return true;
	}

	if (lpObj->m_PlayerData->m_bPStoreOpen == true)
	{
		g_Log.Add("[PentagramMix] [%s][%s] is Already Opening PShop, Pentagram mix Failed", lpObj->AccountID, lpObj->Name);
		return true;
	}

	return false;
}

CItem * CPentagramMixSystem::GetInventoryItem(LPOBJ lpObj, BYTE btPos)
{
	if (btPos < INVETORY_WEAR_SIZE || btPos >= MAIN_INVENTORY_SIZE || lpObj->pInventory[btPos].IsItem() == FALSE)
	{
		return NULL;
	}

	return &lpObj->pInventory[btPos];
}

int CPentagramMixSystem::GetMasteryUpgradeRate(std::vector<MASTERY_UPGRADE_RATE> & vtRate, int iMastery, int iRank, int iLevel)
{
	if (iLevel < 0 || iLevel > 15)
	{
		return 0;
	}

	for (std::vector<MASTERY_UPGRADE_RATE>::iterator it = vtRate.begin(); it != vtRate.end(); it++)
	{
		if (it->Mastery == iMastery && (it->Rank == -1 || iRank == -1 || it->Rank == iRank))
		{
			return it->SuccessRate[iLevel];
		}
	}

	return 0;
}

MASTERY_UPGRADE_ITEM * CPentagramMixSystem::GetMasteryUpgradeItem(std::vector<MASTERY_UPGRADE_ITEM> & vtItem, int iItemCode)
{
	for (std::vector<MASTERY_UPGRADE_ITEM>::iterator it = vtItem.begin(); it != vtItem.end(); it++)
	{
		if (it->ItemCode == iItemCode)
		{
			return &(*it);
		}
	}

	return NULL;
}

// dump 1405B5020: the emblem is material 1, materials 2..4 come from the first three groups
bool CPentagramMixSystem::CheckMasteryMaterials(LPOBJ lpObj, MASTERY_UPGRADE_ITEM * lpUpgrade, PMSG_REQ_PENTAGRAM_MASTERY_MIX *lpMsg)
{
	for (int i = 0; i < 4; i++)
	{
		PENTAGRAM_MIX_MATERIAL * lpMaterial = &lpUpgrade->Material[i];

		if (lpMaterial->Type < 0 || lpMaterial->Count <= 0)
		{
			continue;
		}

		if (this->CheckMaterialGroup(lpObj, (i == 0) ? &lpMsg->btEmblemPos : lpMsg->btMaterialPos[i - 1], ITEMGET(lpMaterial->Type, lpMaterial->Index),
			lpMaterial->Count, (i == 0) ? 1 : 9) < 0)
		{
			return false;
		}
	}

	return true;
}

// S22 IGC.GameServer_R_dump.exe sub_1405B51D0 (with DeleteInventoryItem of the source item): the 4 material groups.
// Port deviation: the dump walks the groups with the sizes 1, 10, 10, 10 (constant 140A74C20), one more than the 9 positions of
// each group of the packet, so it reads the first position of the next group (and a byte past the last one) and may consume a
// second stack of the same material from it; the 9 position groups are kept
void CPentagramMixSystem::DeleteMasteryMaterials(LPOBJ lpObj, MASTERY_UPGRADE_ITEM * lpUpgrade, PMSG_REQ_PENTAGRAM_MASTERY_MIX *lpMsg)
{
	for (int i = 0; i < 4; i++)
	{
		PENTAGRAM_MIX_MATERIAL * lpMaterial = &lpUpgrade->Material[i];

		if (lpMaterial->Type >= 0 && lpMaterial->Count > 0)
		{
			this->DeleteMaterialGroup(lpObj, (i == 0) ? &lpMsg->btEmblemPos : lpMsg->btMaterialPos[i - 1], ITEMGET(lpMaterial->Type, lpMaterial->Index),
				lpMaterial->Count, (i == 0) ? 1 : 9);
		}
	}
}

// the mastery results come back from the DataServer (map 207 errtel, 208 pentagram) into the inventory
// S22 IGC.GameServer_R_dump.exe sub_1405B43F0 (1405B4926..1405B49AB) / sub_1405B4A50 (1405B4EF2..1405B4F58): ItemCreateInit, then
// ItemCreateEx with map, type, loot index, set option, sockets, main attribute and option slots; level 0 and durability 0, so
// ItemCreateEx computes the durability (ItemGetDurability with the set option)
void CPentagramMixSystem::CreateMasteryItem(LPOBJ lpObj, BYTE btMapNumber, int iItemCode, BYTE btSetOption, LPBYTE lpSocketOption, BYTE btMainAttribute, LPBYTE lpOptSlot)
{
	ItemCreateEx(lpObj->m_Index, btMapNumber, 0, 0, iItemCode, 0, 0, 0, 0, 0, lpObj->m_Index, 0, btSetOption, 0, lpSocketOption, btMainAttribute, lpOptSlot);
}

// 61:08 (dump 1405B43F0): pentagram without errtels, emblem and three material groups. The pentagram becomes the
// ElementalUpgrade result with as many option slots as it has errtel slots (m_SetOption, m_ExtOption[0..2] = 0xFE). The
// pentagram and the materials are spent on failure too. 2 = failure, 1 = sent to the DataServer (map 208)
BYTE CPentagramMixSystem::MasteryPentagramRefine(int aIndex, PMSG_REQ_PENTAGRAM_MASTERY_MIX *lpMsg)
{
	if (gObjIsConnected(aIndex) == FALSE || gObj[aIndex].Type != OBJ_USER)
	{
		return PENTAGRAM_MIX_FAIL;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (this->CheckBusy(lpObj) == true)
	{
		return (lpObj->m_PlayerData->m_PentagramMixLock == TRUE) ? PENTAGRAM_MIX_LOCKED : PENTAGRAM_MIX_PSHOP_OPEN;	// dump 1405B447C: the lock first
	}

	BYTE btPos = lpMsg->btItemPos;
	CItem * lpPentagram = this->GetInventoryItem(lpObj, btPos);

	// dump 1405B4538: any ItemList KindB 43 pentagram (also 12,306..308 and the mastery ones), not only 12,200..220
	if (lpPentagram == NULL || GetItemKindB(lpPentagram->m_Type) != ITEM_KIND_B_PENTAGRAM_ITEM)
	{
		g_Log.Add("[MasteryPentagramRefine] [%s][%s] MasteryRefine(Mix) Source Item Not Match!", lpObj->AccountID, lpObj->Name);
		return PENTAGRAM_MIX_MATERIAL_MISMATCH;
	}

	for (int i = 0; i < 5; i++)
	{
		if (lpPentagram->m_SocketOption[i] < 0xFE)
		{
			g_Log.Add("[MasteryPentagramRefine] [%s][%s] MasteryRefine(Mix) Source Item Not Match! (Already insert Errtel in Pentagram)", lpObj->AccountID, lpObj->Name);
			return PENTAGRAM_MIX_MATERIAL_MISMATCH;
		}
	}

	if (g_ItemRestriction.IsBlocked(lpObj, lpPentagram, g_ItemRestriction.m_bAllowPentagramMix) == true)	// dump 1405B4572
	{
		g_Log.Add("[MasteryPentagramRefine] [%s][%s] MasteryRefine(Mix) Source Item Not Match! (Restricted Item)", lpObj->AccountID, lpObj->Name);
		return PENTAGRAM_MIX_MATERIAL_MISMATCH;
	}

	MASTERY_UPGRADE_ITEM * lpUpgrade = this->GetMasteryUpgradeItem(this->m_vtMasteryPentagramItem, lpPentagram->m_Type);
	int iSuccessRate = this->GetMasteryUpgradeRate(this->m_vtMasteryPentagramRate, ItemAttribute[lpPentagram->m_Type].MasteryPentagram, -1, lpPentagram->m_Level);

	// dump 1405B4604 / 1405B464F / 1405B46C2: one log for each of the three refusals
	if (lpUpgrade == NULL)
	{
		g_Log.Add("[MasteryPentagramRefine] [%s][%s] MasteryRefine(Mix) Source Item Not Match! (Not Upgradeable to Mastery Pentagram)", lpObj->AccountID, lpObj->Name);
		return PENTAGRAM_MIX_MATERIAL_MISMATCH;
	}

	if (iSuccessRate <= 0)
	{
		g_Log.Add("[MasteryPentagramRefine] [%s][%s] MasteryRefine(Mix) Source Item Not Match!", lpObj->AccountID, lpObj->Name);
		return PENTAGRAM_MIX_MATERIAL_MISMATCH;
	}

	if (IsItem(lpUpgrade->ResultCode) == FALSE)
	{
		g_Log.Add("[MasteryPentagramRefine] [%s][%s] MasteryRefine(Mix) Source Item Not Match! (Not found Mastery Pentagram result)", lpObj->AccountID, lpObj->Name);
		return PENTAGRAM_MIX_MATERIAL_MISMATCH;
	}

	if (this->CheckMasteryMaterials(lpObj, lpUpgrade, lpMsg) == false)
	{
		g_Log.Add("[MasteryPentagramRefine] [%s][%s] MasteryRefine(Mix) Source Item Not Match!", lpObj->AccountID, lpObj->Name);
		return PENTAGRAM_MIX_MATERIAL_MISMATCH;
	}

	lpObj->m_PlayerData->m_PentagramMixLock = TRUE;

	if (this->PayMixMoney(lpObj, this->m_iMasteryPentagramUpgradeMoney) == false)
	{
		lpObj->m_PlayerData->m_PentagramMixLock = FALSE;
		g_Log.Add("[MasteryPentagramRefine] [%s][%s] MasteryRefine(Mix) Source Item Not Match!", lpObj->AccountID, lpObj->Name);	// dump 1405B47C3
		return PENTAGRAM_MIX_NOT_ENOUGH_ZEN;
	}

	BYTE SocketOption[5];
	BYTE btSlot[4] = { 0xFF, 0xFF, 0xFF, 0xFF };
	BYTE btMainAttribute = lpPentagram->m_BonusSocketOption & 0x0F;
	int iSlotCount = 0;

	memcpy(SocketOption, lpPentagram->m_SocketOption, sizeof(SocketOption));

	for (int i = 0; i < 4; i++)
	{
		if (SocketOption[i] != 0xFF)
		{
			btSlot[iSlotCount++] = 0xFE;
		}
	}

	bool bSuccess = (int)(GetLargeRand() % 100) < min(iSuccessRate, 100);

	this->DeleteInventoryItem(lpObj, btPos);
	this->DeleteMasteryMaterials(lpObj, lpUpgrade, lpMsg);
	gObjInventoryCommit(aIndex);

	if (bSuccess == false)
	{
		lpObj->m_PlayerData->m_PentagramMixLock = FALSE;
		g_Log.Add("[MasteryPentagramRefine] [%s][%s] MasteryRefine(Mix) Fail!!! (%d)", lpObj->AccountID, lpObj->Name, iSuccessRate);
		return 2;
	}

	this->CreateMasteryItem(lpObj, ITEMCREATE_PENTAGRAM_MASTERY, lpUpgrade->ResultCode, btSlot[0], SocketOption, btMainAttribute, &btSlot[1]);
	g_Log.Add("[MasteryPentagramRefine] [%s][%s] MasteryRefine(Mix) Success - Result:%d Slots:%d", lpObj->AccountID, lpObj->Name, lpUpgrade->ResultCode, iSlotCount);
	return PENTAGRAM_MIX_SUCCESS;
}

// 61:57 (dump 1405B4A50): [4] errtel, [5] emblem, [6] [15] [24] material groups. The result keeps the options of the errtel at
// level 0 and gets a set (ErrtelSetOption.xml, UpgradeSetOptionRate). 2 = failure, 1 = sent to the DataServer (map 207)
BYTE CPentagramMixSystem::MasteryErrtelRefine(int aIndex, PMSG_REQ_PENTAGRAM_MASTERY_MIX *lpMsg)
{
	if (gObjIsConnected(aIndex) == FALSE || gObj[aIndex].Type != OBJ_USER)
	{
		return PENTAGRAM_MIX_FAIL;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (this->CheckBusy(lpObj) == true)
	{
		return (lpObj->m_PlayerData->m_PentagramMixLock == TRUE) ? PENTAGRAM_MIX_LOCKED : PENTAGRAM_MIX_PSHOP_OPEN;	// dump 1405B4ADE: the lock first
	}

	BYTE btPos = lpMsg->btItemPos;
	CItem * lpErrtel = this->GetInventoryItem(lpObj, btPos);

	// dump 1405B4BA1: any ItemList KindA 26 errtel
	if (lpErrtel == NULL || GetItemKindA(lpErrtel->m_Type) != ITEM_KIND_A_ERRTEL_MASTERY)
	{
		g_Log.Add("[MasteryErrtelRefine] [%s][%s] MasteryRefine(Mix) Source Item Not Match!", lpObj->AccountID, lpObj->Name);
		return PENTAGRAM_MIX_MATERIAL_MISMATCH;
	}

	int iRank = lpErrtel->m_BonusSocketOption >> 4;
	MASTERY_UPGRADE_ITEM * lpUpgrade = this->GetMasteryUpgradeItem(this->m_vtMasteryErrtelItem, lpErrtel->m_Type);
	int iSuccessRate = (iRank != 0 && lpErrtel->m_Level <= 10) ? this->GetMasteryUpgradeRate(this->m_vtMasteryErrtelRate, ItemAttribute[lpErrtel->m_Type].MasteryPentagram, iRank, lpErrtel->m_Level) : 0;

	// dump 1405B4C61 / 1405B4C8D: no upgrade row or rate is the plain refusal, only an invalid result has its own log
	if (lpUpgrade == NULL || iSuccessRate <= 0)
	{
		g_Log.Add("[MasteryErrtelRefine] [%s][%s] MasteryRefine(Mix) Source Item Not Match!", lpObj->AccountID, lpObj->Name);
		return PENTAGRAM_MIX_MATERIAL_MISMATCH;
	}

	if (IsItem(lpUpgrade->ResultCode) == FALSE)
	{
		g_Log.Add("[MasteryErrtelRefine] [%s][%s] MasteryRefine(Mix) Source Item Not Match! (Not found Mastery Errtel result)", lpObj->AccountID, lpObj->Name);
		return PENTAGRAM_MIX_MATERIAL_MISMATCH;
	}

	if (this->CheckMasteryMaterials(lpObj, lpUpgrade, lpMsg) == false)
	{
		g_Log.Add("[MasteryErrtelRefine] [%s][%s] MasteryRefine(Mix) Source Item Not Match!", lpObj->AccountID, lpObj->Name);
		return PENTAGRAM_MIX_MATERIAL_MISMATCH;
	}

	lpObj->m_PlayerData->m_PentagramMixLock = TRUE;

	if (this->PayMixMoney(lpObj, this->m_iMasteryErrtelUpgradeMoney) == false)
	{
		lpObj->m_PlayerData->m_PentagramMixLock = FALSE;
		g_Log.Add("[MasteryErrtelRefine] [%s][%s] Refine Money Not Enough!", lpObj->AccountID, lpObj->Name);
		return PENTAGRAM_MIX_NOT_ENOUGH_ZEN;
	}

	BYTE SocketOption[5];
	BYTE btMainAttribute = lpErrtel->m_BonusSocketOption & 0x0F;	// dump 1405B4E12 / 1405B4F50: only the element, without the rank nibble

	// dump 1405B4E3E..1405B4EB6: each used option keeps its index at level 0. Port deviation: the dump writes the element
	// (m_BonusSocketOption & 0x0F) into option 2 whatever its index (1405B4E65..1405B4E76) and turns an empty 0xFE slot into 0x0E;
	// the option index of every slot is kept and 0xFE stays empty
	for (int i = 0; i < 5; i++)
	{
		SocketOption[i] = (lpErrtel->m_SocketOption[i] >= 0xFE) ? 0xFF : (lpErrtel->m_SocketOption[i] & 0x0F);
	}

	bool bSuccess = (int)(GetLargeRand() % 100) < min(iSuccessRate, 100);

	this->DeleteInventoryItem(lpObj, btPos);
	this->DeleteMasteryMaterials(lpObj, lpUpgrade, lpMsg);
	gObjInventoryCommit(aIndex);

	if (bSuccess == false)
	{
		lpObj->m_PlayerData->m_PentagramMixLock = FALSE;
		g_Log.Add("[MasteryErrtelRefine] [%s][%s] MasteryRefine(Mix) Fail!!! (%d)", lpObj->AccountID, lpObj->Name, iSuccessRate);
		return 2;
	}

	BYTE btSetOption = 0xFF;

	if ((int)(GetLargeRand() % 10000 + 1) <= g_PentagramSystem.GetUpgradeSetOptionRate())
	{
		btSetOption = g_PentagramSystem.GetRandomErrtelSetOption(lpUpgrade->ResultCode);
	}

	this->CreateMasteryItem(lpObj, ITEMCREATE_ERRTEL_MASTERY, lpUpgrade->ResultCode, btSetOption, SocketOption, btMainAttribute, NULL);
	g_Log.Add("[MasteryErrtelRefine] [%s][%s] MasteryRefine(Mix) Success - Result:%d Set:%d", lpObj->AccountID, lpObj->Name, lpUpgrade->ResultCode, btSetOption);
	return PENTAGRAM_MIX_SUCCESS;
}

// 61:54: [4] mastery errtel (12,505..508, level < 10), [5] lucky charm, material groups [6] [15] [24] [33] (MasterErrtelLevelUp
// row of the next level). All the options of the errtel share its level: success +1, failure -1. 1 success, 2 failure
BYTE CPentagramMixSystem::MasteryErrtelLevelUpgrade(int aIndex, PMSG_REQ_PENTAGRAM_MASTERY_MIX *lpMsg)
{
	if (gObjIsConnected(aIndex) == FALSE || gObj[aIndex].Type != OBJ_USER)
	{
		return 2;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (this->CheckMixState(lpObj, "MasteryErrtelLevelUpgrade_Inventory") == false)
	{
		return 2;
	}

	if (this->CheckBusy(lpObj) == true)
	{
		return lpObj->m_PlayerData->m_bPStoreOpen ? PENTAGRAM_MIX_PSHOP_OPEN : PENTAGRAM_MIX_LOCKED;
	}

	BYTE btPos = lpMsg->btItemPos;
	BYTE btCharmPos = lpMsg->btCharmPos;
	CItem * lpErrtel = this->GetInventoryItem(lpObj, btPos);

	if (lpErrtel == NULL || g_PentagramSystem.IsMasteryErrtel(lpErrtel->m_Type) == false || lpErrtel->m_Level >= 10)
	{
		g_Log.Add("[MasteryErrtelLevelUpgrade_Inventory] [%s][%s] LevelUpgrade Source Item Not Match!", lpObj->AccountID, lpObj->Name);
		return PENTAGRAM_MIX_SOURCE_MISMATCH;
	}

	if (g_ItemRestriction.IsBlocked(lpObj, lpErrtel, g_ItemRestriction.m_bAllowPentagramMix) == true)	// dump 1405B5667
	{
		g_Log.Add("[MasteryErrtelLevelUpgrade_Inventory] [%s][%s] LevelUpgrade Source Item Not Match! (Restricted Item)", lpObj->AccountID, lpObj->Name);
		return PENTAGRAM_MIX_SOURCE_MISMATCH;
	}

	int iLevel = lpErrtel->m_Level + 1;
	JEWEL_LEVEL_UPGRADE_NEED_ITEM * lpNeed = NULL;

	for (int i = 0; i < 11; i++)
	{
		if (this->m_MasterJewelLevelUpgradeNeedItemData[i].TargetItemLevel == iLevel)
		{
			lpNeed = &this->m_MasterJewelLevelUpgradeNeedItemData[i];
			break;
		}
	}

	if (lpNeed == NULL)
	{
		return PENTAGRAM_MIX_SOURCE_MISMATCH;
	}

	for (int i = 0; i < 4; i++)
	{
		if (lpNeed->Material[i].Type >= 0 && lpNeed->Material[i].Count > 0 &&
			this->CheckMaterialGroup(lpObj, lpMsg->btMaterialPos[i], ITEMGET(lpNeed->Material[i].Type, lpNeed->Material[i].Index), lpNeed->Material[i].Count, 9) < 0)
		{
			g_Log.Add("[MasteryErrtelLevelUpgrade_Inventory] [%s][%s] LevelUpgrade Source Item Not Match!", lpObj->AccountID, lpObj->Name);
			return PENTAGRAM_MIX_MATERIAL_MISMATCH;
		}
	}

	bool bLuckyCharm = (btCharmPos >= INVETORY_WEAR_SIZE && btCharmPos < MAIN_INVENTORY_SIZE && lpObj->pInventory[btCharmPos].m_Type == ITEMGET(14,189));
	int iSuccessRate = 0;

	for (int i = 0; i < 250; i++)
	{
		PENTAGRAM_JEWEL_ITEM_OPTION * lpOption = &this->m_JewelItemOptionData[i];

		if ((lpOption->PentagramJewel_Type != 0 || lpOption->PentagramJewel_Index != 0) &&
			ITEMGET(lpOption->PentagramJewel_Type, lpOption->PentagramJewel_Index) == lpErrtel->m_Type)
		{
			iSuccessRate = lpOption->LevelUpgradeValue[iLevel];
			break;
		}
	}

	if (bLuckyCharm == true)
	{
		iSuccessRate += ItemAttribute[ITEMGET(14,189)].Level * 100;
	}

	lpObj->m_PlayerData->m_PentagramMixLock = TRUE;

	if (this->PayMixMoney(lpObj, lpNeed->NeedMoney) == false)
	{
		lpObj->m_PlayerData->m_PentagramMixLock = FALSE;
		g_Log.Add("[MasteryErrtelLevelUpgrade_Inventory] [%s][%s] LevelUpgrade Money Not Enough!", lpObj->AccountID, lpObj->Name);
		return PENTAGRAM_MIX_NOT_ENOUGH_ZEN;
	}

	for (int i = 0; i < 4; i++)
	{
		if (lpNeed->Material[i].Type >= 0 && lpNeed->Material[i].Count > 0)
		{
			this->DeleteMaterialGroup(lpObj, lpMsg->btMaterialPos[i], ITEMGET(lpNeed->Material[i].Type, lpNeed->Material[i].Index), lpNeed->Material[i].Count, 9);
		}
	}

	if (bLuckyCharm == true)
	{
		gObjDeleteItemCount(lpObj, ITEMGET(14,189), 1, "MasteryErrtelLevelUpgrade_Inventory");	// dump 1405B53F0: one charm by code
	}

	bool bSuccess = (int)(GetLargeRand() % 10000) < min(iSuccessRate, 10000);
	int iNewLevel = bSuccess ? iLevel : max(lpErrtel->m_Level - 1, 0);

	for (int i = 0; i < 5; i++)
	{
		if (lpErrtel->m_SocketOption[i] < 0xFE)
		{
			lpErrtel->m_SocketOption[i] = (iNewLevel << 4) | (lpErrtel->m_SocketOption[i] & 0x0F);
		}
	}

	lpErrtel->m_Level = iNewLevel;

	if (bSuccess == true)
	{
		g_AnniversaryEvent.AddProgress(aIndex, -1, ANNIVERSARY_OBJ_PENTAGRAM, -1);	// dump 1405B5F51
	}

	GSProtocol.GCInventoryItemOneSend(aIndex, btPos);

	lpObj->m_PlayerData->m_PentagramMixLock = FALSE;
	gObjInventoryCommit(aIndex);

	g_Log.Add("[MasteryErrtelLevelUpgrade_Inventory] [%s][%s] LevelUpgrade %s - Level:%d", lpObj->AccountID, lpObj->Name, bSuccess ? "Success" : "Fail", iNewLevel);
	return bSuccess ? PENTAGRAM_MIX_SUCCESS : 2;
}

// 61:02: [4] mastery pentagram, [5] mastery errtel, [6..14] Jewel of Creation positions (10). The first empty option slot gets
// (errtel element << 5) | (defense errtel << 4); the element the pentagram is weak to is refused, a repeated option needs
// AllowSameEnhancedOption. 10.000.000 zen. 1 success
BYTE CPentagramMixSystem::MasteryPentagramOptionAdd(int aIndex, PMSG_REQ_PENTAGRAM_MASTERY_MIX *lpMsg)
{
	if (ObjectMaxRange(aIndex) == false || gObjIsConnected(aIndex) == FALSE || gObj[aIndex].Type != OBJ_USER)
	{
		return 2;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (this->CheckMixState(lpObj, "MasteryPentagramOptionAdd_Inventory") == false)
	{
		return 2;
	}

	if (this->CheckBusy(lpObj) == true)
	{
		return lpObj->m_PlayerData->m_bPStoreOpen ? PENTAGRAM_MIX_PSHOP_OPEN : PENTAGRAM_MIX_LOCKED;
	}

	CItem * lpPentagram = this->GetInventoryItem(lpObj, lpMsg->btItemPos);
	CItem * lpErrtel = this->GetInventoryItem(lpObj, lpMsg->btErrtelPos);

	if (lpPentagram == NULL || g_PentagramSystem.IsMasteryPentagram(lpPentagram->m_Type) == false)
	{
		g_Log.Add("[MasteryPentagramOptionAdd_Inventory] [%s][%s] Option Add Source Item Not Match! (Not Mastery Pentagram)", lpObj->AccountID, lpObj->Name);
		return PENTAGRAM_MIX_SOURCE_MISMATCH;
	}

	if (g_ItemRestriction.IsBlocked(lpObj, lpPentagram, g_ItemRestriction.m_bAllowPentagramMix) == true)	// dump 1405B6769
	{
		g_Log.Add("[MasteryPentagramOptionAdd_Inventory] [%s][%s] Option Add Source Item Not Match! (Restricted Pentagram)", lpObj->AccountID, lpObj->Name);
		return PENTAGRAM_MIX_SOURCE_MISMATCH;
	}

	BYTE * lpSlot[4] = { &lpPentagram->m_SetOption, &lpPentagram->m_ExtOption[0], &lpPentagram->m_ExtOption[1], &lpPentagram->m_ExtOption[2] };
	int iSlot = -1;

	for (int i = 0; i < 4; i++)
	{
		if (*lpSlot[i] == 0xFE)
		{
			iSlot = i;
			break;
		}
	}

	if (iSlot == -1)
	{
		g_Log.Add("[MasteryPentagramOptionAdd_Inventory] [%s][%s] Option Add Source Item Not Match! (No Empty Option Slot)", lpObj->AccountID, lpObj->Name);
		return PENTAGRAM_MIX_SOURCE_MISMATCH;
	}

	if (lpErrtel == NULL || g_PentagramSystem.IsMasteryErrtel(lpErrtel->m_Type) == false)
	{
		g_Log.Add("[MasteryPentagramOptionAdd_Inventory] [%s][%s] Option Add Source Item Not Match! (Not Mastery Errtel)", lpObj->AccountID, lpObj->Name);
		return PENTAGRAM_MIX_SOURCE_MISMATCH;
	}

	int iPentagramElement = lpPentagram->m_BonusSocketOption & 0x0F;
	int iErrtelElement = lpErrtel->m_BonusSocketOption & 0x0F;
	static const int s_iWeakElement[6] = { 0, 5, 1, 2, 3, 4 };	// element that beats the pentagram element

	if (iPentagramElement >= 1 && iPentagramElement <= 5 && s_iWeakElement[iPentagramElement] == iErrtelElement)
	{
		g_Log.Add("[MasteryPentagramOptionAdd_Inventory] [%s][%s] Option Add Source Item Not Match! (Wrong MainAttribute)", lpObj->AccountID, lpObj->Name);
		return PENTAGRAM_MIX_SOURCE_MISMATCH;
	}

	bool bDefense = (lpErrtel->m_Type == ITEMGET(12,506) || lpErrtel->m_Type == ITEMGET(12,508));
	BYTE btOption = (iErrtelElement << 5) | (bDefense ? 0x10 : 0x00);

	if (this->m_bAllowSameEnhancedOption == false)
	{
		for (int i = 0; i < 4; i++)
		{
			if (*lpSlot[i] < 0xFE && (*lpSlot[i] & 0xF0) == btOption)
			{
				g_Log.Add("[MasteryPentagramOptionAdd_Inventory] [%s][%s] Option Add Source Item Not Match! (Same Option already exists)", lpObj->AccountID, lpObj->Name);
				return PENTAGRAM_MIX_SOURCE_MISMATCH;
			}
		}
	}

	if (this->CheckMaterialGroup(lpObj, lpMsg->btMaterialPos[0], ITEMGET(14,22), 10, 9) < 0)
	{
		g_Log.Add("[MasteryPentagramOptionAdd_Inventory] [%s][%s] OptionAdd(Mix) Source Item Not Match!", lpObj->AccountID, lpObj->Name);
		return PENTAGRAM_MIX_MATERIAL_MISMATCH;
	}

	lpObj->m_PlayerData->m_PentagramMixLock = TRUE;

	if (this->PayMixMoney(lpObj, 10000000) == false)
	{
		lpObj->m_PlayerData->m_PentagramMixLock = FALSE;
		g_Log.Add("[MasteryPentagramOptionAdd_Inventory] [%s][%s] OptionAdd Money Not Enough!", lpObj->AccountID, lpObj->Name);
		return PENTAGRAM_MIX_NOT_ENOUGH_ZEN;
	}

	*lpSlot[iSlot] = btOption;
	this->DeleteInventoryItem(lpObj, lpMsg->btErrtelPos);
	this->DeleteMaterialGroup(lpObj, lpMsg->btMaterialPos[0], ITEMGET(14,22), 10, 9);
	GSProtocol.GCInventoryItemOneSend(aIndex, lpMsg->btItemPos);

	lpObj->m_PlayerData->m_PentagramMixLock = FALSE;
	gObjInventoryCommit(aIndex);

	g_Log.Add("[MasteryPentagramOptionAdd_Inventory] [%s][%s] OptionAdd Success - Option Index:%d Slot:%d", lpObj->AccountID, lpObj->Name, btOption, iSlot);
	return PENTAGRAM_MIX_SUCCESS;
}

// 61:01: [4] mastery pentagram, [5] option slot (0 = m_SetOption, 1..3 = m_ExtOption), material groups [6] [15] [24] (materials 2..4 of
// the EnhancedElementalOptionLevelUp row of the option level). Success +1, failure -1. 1 success, 2 failure
BYTE CPentagramMixSystem::MasteryPentagramOptionLevelUpgrade(int aIndex, PMSG_REQ_PENTAGRAM_MASTERY_MIX *lpMsg)
{
	if (ObjectMaxRange(aIndex) == false || gObjIsConnected(aIndex) == FALSE || gObj[aIndex].Type != OBJ_USER)
	{
		return 2;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (this->CheckMixState(lpObj, "MasteryPentagramOptionLevelUpgrade_Inventory") == false)
	{
		return 2;
	}

	if (this->CheckBusy(lpObj) == true)
	{
		return lpObj->m_PlayerData->m_bPStoreOpen ? PENTAGRAM_MIX_PSHOP_OPEN : PENTAGRAM_MIX_LOCKED;
	}

	CItem * lpPentagram = this->GetInventoryItem(lpObj, lpMsg->btItemPos);
	BYTE btSlot = lpMsg->btOptionSlot;

	if (lpPentagram == NULL || g_PentagramSystem.IsMasteryPentagram(lpPentagram->m_Type) == false || btSlot >= 4)
	{
		g_Log.Add("[MasteryPentagramOptionLevelUpgrade_Inventory] [%s][%s] Option Level Upgrade Source Item Not Match!", lpObj->AccountID, lpObj->Name);
		return PENTAGRAM_MIX_SOURCE_MISMATCH;
	}

	if (g_ItemRestriction.IsBlocked(lpObj, lpPentagram, g_ItemRestriction.m_bAllowPentagramMix) == true)	// dump 1405B6FB8
	{
		g_Log.Add("[MasteryPentagramOptionLevelUpgrade_Inventory] [%s][%s] Option Level Upgrade Source Item Not Match! (Restricted Pentagram)", lpObj->AccountID, lpObj->Name);
		return PENTAGRAM_MIX_SOURCE_MISMATCH;
	}

	BYTE * lpOption = (btSlot == 0) ? &lpPentagram->m_SetOption : &lpPentagram->m_ExtOption[btSlot - 1];

	if (*lpOption >= 0xFE)
	{
		g_Log.Add("[MasteryPentagramOptionLevelUpgrade_Inventory] [%s][%s] Option Level Upgrade Source Item Not Match! (Option Not Set)", lpObj->AccountID, lpObj->Name);
		return PENTAGRAM_MIX_SOURCE_MISMATCH;
	}

	int iLevel = *lpOption & 0x0F;

	if (iLevel >= ((btSlot == 0) ? 15 : 10))
	{
		g_Log.Add("[MasteryPentagramOptionLevelUpgrade_Inventory] [%s][%s] Option Level Upgrade Source Item Not Match! (Option Max Level)", lpObj->AccountID, lpObj->Name);
		return PENTAGRAM_MIX_SOURCE_MISMATCH;
	}

	PENTAGRAM_LEVEL_MIX * lpMix = NULL;

	for (int i = 0; i < PENTAGRAM_MIX_LEVEL_COUNT; i++)
	{
		if (this->m_EnhancedOptionLevelUp[i].ReqLevel == iLevel && this->m_EnhancedOptionLevelUp[i].Material[0].Type >= 0)
		{
			lpMix = &this->m_EnhancedOptionLevelUp[i];
			break;
		}
	}

	if (lpMix == NULL)
	{
		return PENTAGRAM_MIX_SOURCE_MISMATCH;
	}

	for (int i = 1; i < 4; i++)
	{
		int iItemCode = ITEMGET(lpMix->Material[i].Type, lpMix->Material[i].Index);

		if (lpMix->Material[i].Type >= 0 && lpMix->Material[i].Count > 0 &&
			this->CheckMaterialGroup(lpObj, lpMsg->btMaterialPos[i - 1], iItemCode, lpMix->Material[i].Count, 9) < 0)
		{
			// dump 1405B70F0..1405B7217: walking the 9 positions, an empty one (0xFF) before the count is reached answers -6
			// (0xFA), a wrong position or another item -5 (0xFB)
			BYTE btResult = PENTAGRAM_MIX_MATERIAL_MISMATCH;
			int iTotal = 0;

			for (int n = 0; n < 9; n++)
			{
				BYTE btPos = lpMsg->btMaterialPos[i - 1][n];

				if (btPos == 0xFF)
				{
					if (iTotal < lpMix->Material[i].Count)
					{
						break;
					}

					continue;
				}

				if (btPos >= MAIN_INVENTORY_SIZE || lpObj->pInventory[btPos].IsItem() == FALSE || lpObj->pInventory[btPos].m_Type != iItemCode)
				{
					btResult = PENTAGRAM_MIX_SOURCE_MISMATCH;
					break;
				}

				iTotal += (ItemAttribute[iItemCode].ItemOverlap > 0) ? (int)lpObj->pInventory[btPos].m_Durability : 1;
			}

			g_Log.Add("[MasteryPentagramOptionLevelUpgrade_Inventory] [%s][%s] Option Level Upgrade Source Item Not Match!", lpObj->AccountID, lpObj->Name);
			return btResult;
		}
	}

	lpObj->m_PlayerData->m_PentagramMixLock = TRUE;

	if (this->PayMixMoney(lpObj, lpMix->NeedMoney) == false)
	{
		lpObj->m_PlayerData->m_PentagramMixLock = FALSE;
		g_Log.Add("[MasteryPentagramOptionLevelUpgrade_Inventory] [%s][%s] Option Level Upgrade Money Not Enough!", lpObj->AccountID, lpObj->Name);
		return PENTAGRAM_MIX_NOT_ENOUGH_ZEN;
	}

	for (int i = 1; i < 4; i++)
	{
		if (lpMix->Material[i].Type >= 0 && lpMix->Material[i].Count > 0)
		{
			this->DeleteMaterialGroup(lpObj, lpMsg->btMaterialPos[i - 1], ITEMGET(lpMix->Material[i].Type, lpMix->Material[i].Index), lpMix->Material[i].Count, 9);
		}
	}

	bool bSuccess = (int)(GetLargeRand() % 1000000 + 1) <= min(lpMix->SuccessRate, 1000000);
	int iNewLevel = bSuccess ? min(iLevel + 1, 15) : max(iLevel - 1, 0);

	*lpOption = (*lpOption & 0xF0) | iNewLevel;
	GSProtocol.GCInventoryItemOneSend(aIndex, lpMsg->btItemPos);

	lpObj->m_PlayerData->m_PentagramMixLock = FALSE;
	gObjInventoryCommit(aIndex);

	g_Log.Add("[MasteryPentagramOptionLevelUpgrade_Inventory] [%s][%s] Option Level Upgrade %s - Level:%d SelectedSlot:%d", lpObj->AccountID, lpObj->Name,
		bSuccess ? "Success" : "Fail", iNewLevel, btSlot);
	return bSuccess ? PENTAGRAM_MIX_SUCCESS : 2;
}

// 61:27: [4] mastery pentagram, [5] option slot; the slot becomes empty (0xFE) for 1.000.000 zen
BYTE CPentagramMixSystem::MasteryPentagramOptionRemove(int aIndex, PMSG_REQ_PENTAGRAM_MASTERY_MIX *lpMsg)
{
	if (ObjectMaxRange(aIndex) == false || gObjIsConnected(aIndex) == FALSE || gObj[aIndex].Type != OBJ_USER)
	{
		return 2;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (this->CheckMixState(lpObj, "MasteryPentagramOptionRemove_Inventory") == false)
	{
		return 2;
	}

	if (this->CheckBusy(lpObj) == true)
	{
		return lpObj->m_PlayerData->m_bPStoreOpen ? PENTAGRAM_MIX_PSHOP_OPEN : PENTAGRAM_MIX_LOCKED;
	}

	CItem * lpPentagram = this->GetInventoryItem(lpObj, lpMsg->btItemPos);
	BYTE btSlot = lpMsg->btOptionSlot;

	if (lpPentagram == NULL || g_PentagramSystem.IsMasteryPentagram(lpPentagram->m_Type) == false || btSlot >= 4)
	{
		g_Log.Add("[MasteryPentagramOptionRemove_Inventory] [%s][%s] Option Remove Source Item Not Match!", lpObj->AccountID, lpObj->Name);
		return PENTAGRAM_MIX_SOURCE_MISMATCH;
	}

	if (g_ItemRestriction.IsBlocked(lpObj, lpPentagram, g_ItemRestriction.m_bAllowPentagramMix) == true)	// dump 1405B7C55
	{
		g_Log.Add("[MasteryPentagramOptionRemove_Inventory] [%s][%s] Option Remove Source Item Not Match! (Restricted Pentagram)", lpObj->AccountID, lpObj->Name);
		return PENTAGRAM_MIX_SOURCE_MISMATCH;
	}

	BYTE * lpOption = (btSlot == 0) ? &lpPentagram->m_SetOption : &lpPentagram->m_ExtOption[btSlot - 1];

	if (*lpOption >= 0xFE)
	{
		g_Log.Add("[MasteryPentagramOptionRemove_Inventory] [%s][%s] Option Remove Source Item Not Match! (Option Not Set)", lpObj->AccountID, lpObj->Name);
		return PENTAGRAM_MIX_SOURCE_MISMATCH;
	}

	lpObj->m_PlayerData->m_PentagramMixLock = TRUE;

	if (this->PayMixMoney(lpObj, 1000000) == false)
	{
		lpObj->m_PlayerData->m_PentagramMixLock = FALSE;
		g_Log.Add("[MasteryPentagramOptionRemove_Inventory] [%s][%s] Option Remove Money Not Enough!", lpObj->AccountID, lpObj->Name);
		return PENTAGRAM_MIX_NOT_ENOUGH_ZEN;
	}

	*lpOption = 0xFE;
	GSProtocol.GCInventoryItemOneSend(aIndex, lpMsg->btItemPos);

	lpObj->m_PlayerData->m_PentagramMixLock = FALSE;
	gObjInventoryCommit(aIndex);

	g_Log.Add("[MasteryPentagramOptionRemove_Inventory] [%s][%s] Option Remove Success!!! Slot:%d", lpObj->AccountID, lpObj->Name, btSlot);
	return PENTAGRAM_MIX_SUCCESS;
}

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG
//////////////////////////////////////////////////////////////////////

