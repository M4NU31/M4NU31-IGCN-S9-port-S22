// JewelOfHarmonySystem.cpp: implementation of the CJewelOfHarmonySystem class.
//	GS-N	1.00.18	JPN	0x00571D60	-	Completed
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "HarmonyOptionRenewal.h"
#include "JewelOfHarmonySystem.h"
#include "Gamemain.h"
#include "TLog.h"
#include "CastleSiegeSync.h"
#include "winutil.h"
#include "DSProtocol.h"
#include "ChaosBox.h"
#include "configread.h"
#include "ItemSocketOptionSystem.h"
#include "LuckyItemManager.h"

CJewelOfHarmonySystem g_kJewelOfHarmonySystem;

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CJewelOfHarmonySystem::CJewelOfHarmonySystem()
{
	this->m_bEnable = TRUE;
	memset(this->m_itemOption, 0, sizeof(this->m_itemOption));
}

CJewelOfHarmonySystem::~CJewelOfHarmonySystem()
{
	return;
}


void CJewelOfHarmonySystem::_InitOption()
{
	this->JEWEL_OF_HARMONY_ITEMINDEX = ITEMGET(14,41);
	this->JEWEL_OF_HARMONY_PURITY_ITEMINDEX = ITEMGET(14,42);
	this->JEWEL_OF_HARMONY_SMELT_NOR_ITEMINDEX = ITEMGET(14,43);
	this->JEWEL_OF_HARMONY_SMELT_EXT_ITEMINDEX = ITEMGET(14,44);

	memset(this->m_itemOption, 0, sizeof(this->m_itemOption));
	CIniReader ReadHarmony(g_ConfigRead.GetPath("HarmonySystem.ini"));

	this->m_bSystemPrutiyJewel			= ReadHarmony.ReadInt("HarmonySystem", "HarmonyJewelMix", 0);
	this->m_bSystemMixSmeltingStone		= ReadHarmony.ReadInt("HarmonySystem", "RefiningStoneMix", 0);
	this->m_bSystemRestoreStrengthen	= ReadHarmony.ReadInt("HarmonySystem", "RestoreStrengthenItem", 0);
	this->m_bSystemStrengthenItem		= ReadHarmony.ReadInt("HarmonySystem", "StrengthenItem", 0);
	this->m_bSystemSmeltingItem			= ReadHarmony.ReadInt("HarmonySystem", "SmeltItem", 0);
	
	this->m_iRatePuritySuccess			= ReadHarmony.ReadInt("HarmonyMix", "JewelOfHarmonyMixSuccessRate", 0);
	this->m_iZenForPurity				= ReadHarmony.ReadInt("HarmonyMix", "JewelOfHarmonyMixReqMoney", 0);
	this->m_iRateMixSmeltingStoneNor	= ReadHarmony.ReadInt("HarmonyMix", "LowerRefiningStoneMixSuccessRate", 0);
	this->m_iRateMixSmeltingStoneExt	= ReadHarmony.ReadInt("HarmonyMix", "HigherRefiningStoneMixSuccessRate", 0);
	this->m_iZenForMixSmeltingStone		= ReadHarmony.ReadInt("HarmonyMix", "RefiningStoneMixReqMoney", 0);
	this->m_iRateStrengthenSuccess		= ReadHarmony.ReadInt("HarmonyMix", "StrengthenItemSuccessRate", 0);
	this->m_iRateSmeltingSuccessNor		= ReadHarmony.ReadInt("HarmonyMix", "SmeltingItemSuccessRate_Normal", 0);
	this->m_iRateSmeltingSuccessExt		= ReadHarmony.ReadInt("HarmonyMix", "SmeltingItemSuccessRate_Enhanced", 0);
}



BOOL CJewelOfHarmonySystem::LoadScript(LPSTR lpszFileName)
{
	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(lpszFileName);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("Error loading %s file (%s)", lpszFileName, res.description());
		return FALSE;
	}

	this->_InitOption();

	pugi::xml_node main = file.child("HarmonySystem");

	for (pugi::xml_node type = main.child("Type"); type; type = type.next_sibling())
	{
		int iType = type.attribute("ID").as_int();

		if (iType <= JEWELOFHARMONY_ITEM_TYPE_NULL || iType > JEWELOFHARMONY_ITEM_TYPE_DEFENSE)
		{
			g_Log.MsgBox("%s - wrong Type ID (%d)", lpszFileName, iType);
			continue;
		}

		for (pugi::xml_node option = type.child("Option"); option; option = option.next_sibling())
		{
			int iOptionIndex = option.attribute("Index").as_int();

			if (iOptionIndex < 0 || iOptionIndex >= MAX_JOH_ITEM_INDEX)
			{
				g_Log.MsgBox("%s (Type ID:%d) - wrong Option Index (%d)", lpszFileName, iType, iOptionIndex);
				continue;
			}

			JEWELOFHARMONY_ITEM_OPTION * p = &this->m_itemOption[iType][iOptionIndex];

			strcpy(p->szOptionName, option.attribute("Name").as_string());
			p->iRandomWeight = option.attribute("RandomWeight").as_int();
			p->iRequireLevel = option.attribute("ReqLevel").as_int();

			int iCount = 0;
			for (pugi::xml_node effect = option.child("Effect"); effect; effect = effect.next_sibling())
			{
				char szTemp[128];

				sprintf(szTemp, "Value%d", iCount);
				p->iItemEffectValue[iCount] = effect.attribute(szTemp).as_int();

				sprintf(szTemp, "ReqMoney%d", iCount);
				p->iZenForRestore[iCount] = effect.attribute(szTemp).as_int();

				iCount++;
			}

			p->bValid = TRUE;
		}
	}

	return TRUE;
}

BOOL CJewelOfHarmonySystem::LoadScriptOfSmelt(LPSTR lpszFileName)
{
	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(lpszFileName);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("Error loading %s file (%s)", lpszFileName, res.description());
		return FALSE;
	}

	this->m_mapEnableMixList.clear();

	pugi::xml_node main = file.child("HarmonySystem");

	for (pugi::xml_node section = main.child("Section"); section; section = section.next_sibling())
	{
		int iItemType = section.attribute("ID").as_int();

		for (pugi::xml_node item = section.child("Item"); item; item = item.next_sibling())
		{
			int iItemIndex = item.attribute("Index").as_int();
			int iReqLevel = item.attribute("ReqLevel").as_int();

			int iItemID = ItemGetNumberMake(iItemType, iItemIndex);

			if (iItemID == -1)
			{
				g_Log.MsgBox("ERROR - Wrong Item found (%d) in (%s)", ITEMGET(iItemType, iItemIndex), lpszFileName);
				continue;
			}

			this->m_mapEnableMixList[iItemID] = iReqLevel;
		}
	}

	return TRUE;
}


BOOL CJewelOfHarmonySystem::IsJewelOfHarmonyOriginal(short type)
{
	BOOL bRet = FALSE;

	if ( type == this->JEWEL_OF_HARMONY_ITEMINDEX )
		bRet = TRUE;

	return bRet;
}


BOOL CJewelOfHarmonySystem::IsJewelOfHarmonyPurity(short type)
{
	BOOL bRet = FALSE;

	if ( type == this->JEWEL_OF_HARMONY_PURITY_ITEMINDEX )
		bRet = TRUE;

	return bRet;
}



BOOL CJewelOfHarmonySystem::IsJewelOfHarmonySmeltingItems(short type)
{
	BOOL bRet = FALSE;

	if ( this->_IsJewelOfHarmonySmeltingItemNor(type) == TRUE || this->_IsJewelOfHarmonySmeltingItemExt(type) == TRUE )
		bRet = TRUE;

	return bRet;
}

BOOL CJewelOfHarmonySystem::_IsJewelOfHarmonySmeltingItemNor(short type)
{
	BOOL bRet = FALSE;

	if ( type == this->JEWEL_OF_HARMONY_SMELT_NOR_ITEMINDEX )
		bRet = TRUE;

	return bRet;
}


BOOL CJewelOfHarmonySystem::_IsJewelOfHarmonySmeltingItemExt(short type)
{
	BOOL bRet = FALSE;

	if ( type == this->JEWEL_OF_HARMONY_SMELT_EXT_ITEMINDEX )
		bRet = TRUE;

	return bRet;
}



BOOL CJewelOfHarmonySystem::IsEnableToUsePuritySystem()
{
	return this->m_bEnable;
}


void CJewelOfHarmonySystem::PurityJewelOfHarmony(LPOBJ lpObj)
{
	if (this->m_bSystemPrutiyJewel != TRUE)
	{
		GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID, 279), lpObj->m_Index, 1);
		return;
	}

	if (this->IsEnableToUsePuritySystem() == FALSE)
	{
		GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID, 279), lpObj->m_Index, 1);
		g_Log.Add("[JewelOfHarmony][%s][%s] Not Purity Time ", lpObj->AccountID, lpObj->Name);
		return;
	}

	lpObj->ChaosLock = TRUE;
	// Chaos Lock was Enabled
	int iJewelOfHarmonyItemCount = 0;
	int iInvalidItemCount = 0;
	int iChaosMixPrice = 0;
	PMSG_CHAOSMIXRESULT pMsg;
	PHeadSetB((LPBYTE)&pMsg, S2C_CHAOS_MIX_RESULT, sizeof(PMSG_CHAOSMIXRESULT));

	pMsg.Result = CB_ERROR;

	for (int n = 0; n < CHAOS_BOX_SIZE; n++)
	{
		if (lpObj->pChaosBox[n].IsItem() == TRUE)
		{
			if (lpObj->pChaosBox[n].m_Type == this->JEWEL_OF_HARMONY_ITEMINDEX)
			{
				iJewelOfHarmonyItemCount++;
			}
			else
			{
				iInvalidItemCount++;
			}
		}
	}

	if (iInvalidItemCount > 0 || iJewelOfHarmonyItemCount != 1)
	{
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;
		return;
	}

	iChaosMixPrice = this->m_iZenForPurity;
	int iChaosTaxMoney = iChaosMixPrice * g_CastleSiegeSync.GetTaxRateChaos(lpObj->m_Index) / 100;

	if (iChaosTaxMoney < 0)
		iChaosTaxMoney = 0;

	iChaosMixPrice += iChaosTaxMoney;

	if (iChaosMixPrice < 0)
		iChaosMixPrice = 0;

	if (lpObj->m_PlayerData->Money < iChaosMixPrice)
	{
		pMsg.Result = CB_NOT_ENOUGH_ZEN;
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;
		return;
	}

	lpObj->m_PlayerData->Money -= iChaosMixPrice;
	g_CastleSiegeSync.AddTributeMoney(iChaosTaxMoney);
	GSProtocol.GCMoneySend(lpObj->m_Index, lpObj->m_PlayerData->Money);
	g_MixSystem.LogChaosItem(lpObj, "JewelOfHarmony][Purity");

	g_Log.Add("[JewelOfHarmony][Purity] - Mix Start");

	int iRate = rand() % 100;

	if (iRate < this->m_iRatePuritySuccess)
	{
		int iItemType = this->JEWEL_OF_HARMONY_PURITY_ITEMINDEX;
		ItemSerialCreateSend(lpObj->m_Index, -1, 0, 0, iItemType, 0, 1, 0, 0, 0, lpObj->m_Index, 0, 0, 0, 0, 0);
		gObjInventoryCommit(lpObj->m_Index);

		g_Log.Add("[JewelOfHarmony][Purity] Purity Success [%s][%s] Rate %d/%d",
			lpObj->AccountID, lpObj->Name, iRate, this->m_iRatePuritySuccess);
	}
	else
	{
		g_MixSystem.ChaosBoxInit(lpObj);
		GSProtocol.GCUserChaosBoxSend(lpObj, 0);
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);

		g_Log.Add("[JewelOfHarmony][Purity] Purity Fail [%s][%s] Rate %d/%d",
			lpObj->AccountID, lpObj->Name, iRate, this->m_iRatePuritySuccess);
	}
	// Chaos Lock was Disabled
	lpObj->ChaosLock = FALSE;
}


void CJewelOfHarmonySystem::PurityJewelOfHarmony_MultiMix(OBJECTSTRUCT * lpObj, int iMixCount)
{
	if (this->m_bSystemPrutiyJewel != TRUE)
	{
		GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID, 279), lpObj->m_Index, 1);
		return;
	}

	if (this->IsEnableToUsePuritySystem() == FALSE)
	{
		GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID, 279), lpObj->m_Index, 1);
		g_Log.Add("[JewelOfHarmony][%s][%s] Not Purity Time ", lpObj->AccountID, lpObj->Name);
		return;
	}

	lpObj->ChaosLock = TRUE;
	// Chaos Lock was Enabled
	int iJewelOfHarmonyItemCount = 0;
	int iInvalidItemCount = 0;
	int iChaosMixPrice = 0;
	PMSG_CHAOSMIXRESULT pMsg;
	PHeadSetB((LPBYTE)&pMsg, S2C_CHAOS_MIX_RESULT, sizeof(PMSG_CHAOSMIXRESULT));

	pMsg.Result = CB_ERROR;

	for (int n = 0; n < CHAOS_BOX_SIZE; n++)
	{
		if (lpObj->pChaosBox[n].IsItem() == TRUE)
		{
			if (lpObj->pChaosBox[n].m_Type == this->JEWEL_OF_HARMONY_ITEMINDEX)
			{
				iJewelOfHarmonyItemCount = (int)((float)iJewelOfHarmonyItemCount + lpObj->pChaosBox[n].m_Durability);	// dump 1404EE100: stacks
			}
			else
			{
				iInvalidItemCount++;
			}
		}
	}

	if (iInvalidItemCount > 0 || iJewelOfHarmonyItemCount != iMixCount || iJewelOfHarmonyItemCount > MAX_MASS_MIX_COUNT)
	{
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;
		return;
	}

	iChaosMixPrice = this->m_iZenForPurity * iMixCount;
	int iChaosTaxMoney = iChaosMixPrice * g_CastleSiegeSync.GetTaxRateChaos(lpObj->m_Index) / 100;

	if (iChaosTaxMoney < 0)
		iChaosTaxMoney = 0;

	iChaosMixPrice += iChaosTaxMoney;

	if (iChaosMixPrice < 0)
		iChaosMixPrice = 0;

	if (lpObj->m_PlayerData->Money < iChaosMixPrice)
	{
		pMsg.Result = CB_NOT_ENOUGH_ZEN;
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;
		return;
	}

	lpObj->m_PlayerData->Money -= iChaosMixPrice;
	g_CastleSiegeSync.AddTributeMoney(iChaosTaxMoney);
	GSProtocol.GCMoneySend(lpObj->m_Index, lpObj->m_PlayerData->Money);
	g_MixSystem.LogChaosItem(lpObj, "JewelOfHarmony][Purity");

	MASS_MIX_RESULT Result;
	BYTE btSuccess[MAX_ITEM_INFO] = { 0 };

	g_Log.Add("[JewelOfHarmony][Purity] - Mix Start");

	for (int i = 0; i < iMixCount; i++)
	{
		int iRate = rand() % 100;

		if (iRate < this->m_iRatePuritySuccess)
		{
			Result.Add(this->JEWEL_OF_HARMONY_PURITY_ITEMINDEX, 0, 1);
			btSuccess[i / 8] |= 1 << (i % 8);

			g_Log.Add("[JewelOfHarmony][Purity] Purity Success (MassID:%d) [%s][%s] Rate %d/%d",
				i, lpObj->AccountID, lpObj->Name, iRate, this->m_iRatePuritySuccess);
		}

		else
		{
			g_Log.Add("[JewelOfHarmony][Purity] Purity Fail (MassID:%d) [%s][%s] Rate %d/%d",
				i, lpObj->AccountID, lpObj->Name, iRate, this->m_iRatePuritySuccess);
		}
	}

	g_MixSystem.MassMixResultSend(lpObj, iMixCount, btSuccess);

	if (Result.btCount == 0)
	{
		g_MixSystem.ChaosBoxInit(lpObj);
		GSProtocol.GCUserChaosBoxSend(lpObj, 0);
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
	}
	else
	{
		g_MixSystem.MassMixItemCreate(lpObj, Result);	// dump 1404EE100
		gObjInventoryCommit(lpObj->m_Index);
	}

	lpObj->ChaosLock = FALSE;
}

BYTE CJewelOfHarmonySystem::GetItemStrengthenOption(CItem *pItem)
{
	return ( pItem->m_JewelOfHarmonyOption & 0xF0 ) >> 4;
}

BYTE CJewelOfHarmonySystem::GetItemOptionLevel(CItem *pItem)
{
	return this->_GetItemOptionLevel(pItem);
}

BYTE CJewelOfHarmonySystem::_GetItemOptionLevel(CItem *pItem)
{
	return ( pItem->m_JewelOfHarmonyOption & 0x0F ) ;
}

BOOL CJewelOfHarmonySystem::IsStrengthenByJewelOfHarmony(CItem *pItem)
{
	if ( g_SocketOptionSystem.IsSocketItem(pItem) == true )
		return FALSE;

	if ( this->GetItemStrengthenOption(pItem) > 0  )
		return TRUE;

	return FALSE;
}

BOOL CJewelOfHarmonySystem::IsActive(CItem *pItem)
{
	if ( this->IsStrengthenByJewelOfHarmony(pItem) == FALSE )
		return FALSE;

	int iOptionLevel = this->_GetItemOptionLevel(pItem);

	if ( pItem->m_Level < iOptionLevel )
		return FALSE;

	return TRUE;
}



// S22 IGC.GameServer_R_dump.exe sub_1404EC850: classified by ItemList KindB, each later test overrides the previous one:
// KindB 1..9, 75, 81 -> weapon; 12..14, 78, 84, 89, 90, 114, 115 -> staff (mask 0x3000001841 over KindB - 78); 15..20 -> defense
int CJewelOfHarmonySystem::_GetItemType(CItem *pItem)
{
	int iItemType = JEWELOFHARMONY_ITEM_TYPE_NULL;
	int iKindB = GetItemKindB(pItem->m_Type);

	if ( (iKindB >= 1 && iKindB <= 9) || iKindB == 75 || iKindB == 81 )
	{
		iItemType = JEWELOFHARMONY_ITEM_TYPE_WEAPON;
	}

	if ( (iKindB >= 12 && iKindB <= 14) || iKindB == 78 || iKindB == 84 || iKindB == 89 || iKindB == 90 || iKindB == 114 || iKindB == 115 )
	{
		iItemType = JEWELOFHARMONY_ITEM_TYPE_STAFF;
	}

	if ( iKindB >= 15 && iKindB <= 20 )
	{
		iItemType = JEWELOFHARMONY_ITEM_TYPE_DEFENSE;
	}

	return iItemType;
}



int CJewelOfHarmonySystem::_GetSelectRandomOption(CItem * pItem, int iItemType)
{
	if ( iItemType == 0 )
		return iItemType;

	int iItemOption = AT_JEWELOFHARMONY_NOT_STRENGTHEN_ITEM;
	this->m_kRandomPool.InitPool();

	for ( int idx =1;idx<MAX_JOH_ITEM_INDEX;idx++)
	{
		if ( this->m_itemOption[iItemType][idx].bValid == FALSE )
			continue;

		if ( pItem->m_Level < this->m_itemOption[iItemType][idx].iRequireLevel )
			continue;

		if ( iItemOption == AT_JEWELOFHARMONY_STAFF_DECREASE_REQUIRE_STR || iItemOption == AT_JEWELOFHARMONY_WEAPON_DECREASE_REQUIRE_STR)
		{
			if ( pItem->m_RequireStrength == 0 )
				continue;
		}

		if ( iItemOption == AT_JEWELOFHARMONY_STAFF_DECREASE_REQUIRE_DEX || iItemOption == AT_JEWELOFHARMONY_WEAPON_DECREASE_REQUIRE_DEX)
		{
			if ( pItem->m_RequireDexterity == 0 )
				continue;
		}

		this->m_kRandomPool.AddValue(idx, this->m_itemOption[iItemType][idx].iRandomWeight);
	}

	iItemOption = this->m_kRandomPool.GetRandomValue(eRANDOMPOOL_BY_WEIGHT);
	return iItemOption;
}

BOOL CJewelOfHarmonySystem::StrengthenItemByJewelOfRise(LPOBJ lpObj, int source, int target)
{
	if ( this->m_bSystemStrengthenItem == FALSE )
	{
		GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID,281), lpObj->m_Index, 1);
		return FALSE;
	}

	if ( source < 0 || source > MAIN_INVENTORY_SIZE-1 )
		return FALSE;

	if ( target < 0 || target > MAIN_INVENTORY_SIZE-1 )
		return FALSE;

	if ( lpObj->pInventory[source].IsItem() == FALSE )
		return FALSE;

	if ( lpObj->pInventory[target].IsItem() == FALSE )
		return FALSE;

	CItem * pSource = &lpObj->pInventory[source];
	CItem * pTarget = &lpObj->pInventory[target];

	if (!g_LuckyItemManager.IsLuckyItemEquipment(pTarget->m_Type))
	{
		return false;
	}

	if ( this->IsStrengthenByJewelOfHarmony(pTarget) == TRUE || (g_HarmonyOptionRenewal.IsRenewalItem(pTarget) == true && g_HarmonyOptionRenewal.HasOptions(pTarget) == true) )	// dump 140343420
	{
		g_Log.Add("[LuckyItem][Strengthen Item] Already Strengthened [%s][%s]",
			lpObj->AccountID, lpObj->Name);

		return FALSE;
	}

	int iItemType = this->_GetItemType(pTarget);

	if ( iItemType == JEWELOFHARMONY_ITEM_TYPE_NULL )
	{
		g_Log.Add("[LuckyItem][Strengthen Item] Strengthen Fail [%s][%s] Name[%s] Type[%d] Serial[%I64d] Invalid ItemType[%d]",
			lpObj->AccountID, lpObj->Name, pTarget->GetName(), pTarget->m_Type,
			pTarget->m_Number, iItemType);
		
		return FALSE;
	}

	int iItemOption = this->_GetSelectRandomOption(pTarget, iItemType);

	if ( iItemOption == AT_JEWELOFHARMONY_NOT_STRENGTHEN_ITEM )
	{
		g_Log.Add("[LuckyItem][Strengthen Item] Strengthen Fail - NOT OPTION [%s][%s] Name[%s] Type[%d] Serial[%I64d] ItemType[%d]",
			lpObj->AccountID, lpObj->Name, pTarget->GetName(), pTarget->m_Type,
			pTarget->m_Number, iItemType);
		
		return FALSE;
	}

	int iItemOptionLevel = this->m_itemOption[iItemType][iItemOption].iRequireLevel;
	int iSuccessRate = rand() % 100;

	if ( iSuccessRate >= this->m_iRateStrengthenSuccess )
	{
		g_Log.Add("[LuckyItem][Strengthen Item] Strengthen Fail [%s][%s] Name[%s] Type[%d] Serial[%I64d]  Rate (%d/%d)",
			lpObj->AccountID, lpObj->Name, pTarget->GetName(), pTarget->m_Type,
			pTarget->m_Number, iSuccessRate, this->m_iRateStrengthenSuccess);
		GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID,274), lpObj->m_Index, 1);
		return TRUE;
	}

	this->_MakeOption(pTarget, iItemOption, iItemOptionLevel);

	g_Log.Add("[LuckyItem][Strengthen Item] Strengthen Success [%s][%s] Name[%s] Type[%d] Serial[%I64d] Rate (%d/%d) Option %d OptionLevel %d",
		lpObj->AccountID, lpObj->Name, pTarget->GetName(), pTarget->m_Type,
		pTarget->m_Number, iSuccessRate, this->m_iRateStrengthenSuccess,
		iItemOption, iItemOptionLevel);

	GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID,275), lpObj->m_Index, 1);

	gObjMakePreviewCharSet(lpObj->m_Index);

	float levelitemdur = ItemGetDurability(lpObj->pInventory[target].m_Type,
		lpObj->pInventory[target].m_Level, lpObj->pInventory[target].IsExtItem(),
		lpObj->pInventory[target].IsSetItem());

	lpObj->pInventory[target].m_Durability = levelitemdur * lpObj->pInventory[target].m_Durability / lpObj->pInventory[target].m_BaseDurability;

	lpObj->pInventory[target].Convert(lpObj->pInventory[target].m_Type,
		lpObj->pInventory[target].m_Option1, lpObj->pInventory[target].m_Option2,
		lpObj->pInventory[target].m_Option3, lpObj->pInventory[target].m_NewOption,
		lpObj->pInventory[target].m_SetOption, lpObj->pInventory[target].m_ItemOptionEx,
		0, -1, 0, CURRENT_DB_VERSION);

	return TRUE;
}

BOOL CJewelOfHarmonySystem::StrengthenItemByJewelOfHarmony(LPOBJ lpObj, int source, int target)
{
	if ( this->m_bSystemStrengthenItem == FALSE )
	{
		GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID,281), lpObj->m_Index, 1);
		return FALSE;
	}

	if ( source < 0 || source > MAIN_INVENTORY_SIZE-1 )
		return FALSE;

	if ( target < 0 || target > MAIN_INVENTORY_SIZE-1 )
		return FALSE;

	if ( lpObj->pInventory[source].IsItem() == FALSE )
		return FALSE;

	if ( lpObj->pInventory[target].IsItem() == FALSE )
		return FALSE;

	CItem * pSource = &lpObj->pInventory[source];
	CItem * pTarget = &lpObj->pInventory[target];

	if ( this->IsStrengthenByJewelOfHarmony(pTarget) == TRUE || (g_HarmonyOptionRenewal.IsRenewalItem(pTarget) == true && g_HarmonyOptionRenewal.HasOptions(pTarget) == true) )	// dump 140343420
	{
		g_Log.Add("[JewelOfHarmony][Strengthen Item] Already Strengthened [%s][%s]",
			lpObj->AccountID, lpObj->Name);

		return FALSE;
	}

	if (pTarget->IsSetItem() != false && g_ConfigRead.data.common.AncHarmonyLimit == false )
	{
		GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID,273), lpObj->m_Index, 1);
		g_Log.Add("[JewelOfHarmony][Strengthen Item] SetItem not enable to Strengthened [%s][%s]",
			lpObj->AccountID, lpObj->Name);

		return FALSE;
	}

	if (g_SocketOptionSystem.IsSocketItem(pTarget) )
	{
		GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID,273), lpObj->m_Index, 1);
		g_Log.Add("[JewelOfHarmony][Strengthen Item] SocketItem not enable to Strengthened [%s][%s]",
			lpObj->AccountID, lpObj->Name);

		return FALSE;
	}

	int iItemType = this->_GetItemType(pTarget);

	if ( iItemType == JEWELOFHARMONY_ITEM_TYPE_NULL )
	{
		g_Log.Add("[JewelOfHarmony][Strengthen Item] Strengthen Fail [%s][%s] Name[%s] Type[%d] Serial[%I64d] Invalid ItemType[%d]",
			lpObj->AccountID, lpObj->Name, pTarget->GetName(), pTarget->m_Type,
			pTarget->m_Number, iItemType);
		
		return FALSE;
	}

	int iItemOption = this->_GetSelectRandomOption(pTarget, iItemType);

	if ( iItemOption == AT_JEWELOFHARMONY_NOT_STRENGTHEN_ITEM )
	{
		g_Log.Add("[JewelOfHarmony][Strengthen Item] Strengthen Fail - NOT OPTION [%s][%s] Name[%s] Type[%d] Serial[%I64d] ItemType[%d]",
			lpObj->AccountID, lpObj->Name, pTarget->GetName(), pTarget->m_Type,
			pTarget->m_Number, iItemType);
		
		return FALSE;
	}

	int iItemOptionLevel = this->m_itemOption[iItemType][iItemOption].iRequireLevel;
	int iSuccessRate = rand() % 100;

	if ( iSuccessRate >= this->m_iRateStrengthenSuccess )
	{
		g_Log.Add("[JewelOfHarmony][Strengthen Item] Strengthen Fail [%s][%s] Name[%s] Type[%d] Serial[%I64d]  Rate (%d/%d)",
			lpObj->AccountID, lpObj->Name, pTarget->GetName(), pTarget->m_Type,
			pTarget->m_Number, iSuccessRate, this->m_iRateStrengthenSuccess);
		GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID,274), lpObj->m_Index, 1);
		return TRUE;
	}

	this->_MakeOption(pTarget, iItemOption, iItemOptionLevel);

	g_Log.Add("[JewelOfHarmony][Strengthen Item] Strengthen Success [%s][%s] Name[%s] Type[%d] Serial[%I64d] Rate (%d/%d) Option %d OptionLevel %d",
		lpObj->AccountID, lpObj->Name, pTarget->GetName(), pTarget->m_Type,
		pTarget->m_Number, iSuccessRate, this->m_iRateStrengthenSuccess,
		iItemOption, iItemOptionLevel);

	GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID,275), lpObj->m_Index, 1);

	gObjMakePreviewCharSet(lpObj->m_Index);

	float levelitemdur = ItemGetDurability(lpObj->pInventory[target].m_Type,
		lpObj->pInventory[target].m_Level, lpObj->pInventory[target].IsExtItem(),
		lpObj->pInventory[target].IsSetItem());

	lpObj->pInventory[target].m_Durability = levelitemdur * lpObj->pInventory[target].m_Durability / lpObj->pInventory[target].m_BaseDurability;

	lpObj->pInventory[target].Convert(lpObj->pInventory[target].m_Type,
		lpObj->pInventory[target].m_Option1, lpObj->pInventory[target].m_Option2,
		lpObj->pInventory[target].m_Option3, lpObj->pInventory[target].m_NewOption,
		lpObj->pInventory[target].m_SetOption, lpObj->pInventory[target].m_ItemOptionEx,
		0, -1, 0, CURRENT_DB_VERSION);

	return TRUE;
}


BOOL CJewelOfHarmonySystem::_MakeOption(CItem *pItem, BYTE btOptionType, BYTE btOptionLevel)
{
	pItem->m_JewelOfHarmonyOption = AT_JEWELOFHARMONY_NOT_STRENGTHEN_ITEM;
	pItem->m_JewelOfHarmonyOption |= btOptionType << 4;
	pItem->m_JewelOfHarmonyOption |= btOptionLevel & 0x0F;

	return TRUE;
}


#pragma warning ( disable : 4101 )
#pragma warning ( default : 4101 )

BYTE CJewelOfHarmonySystem::ShowStrengthenOption(CItem *pItem)
{
	BYTE bResult = -1;

	if ( this->IsStrengthenByJewelOfHarmony(pItem) == FALSE )
		return bResult;

	int type = this->_GetItemType(pItem);
	bResult = this->GetItemStrengthenOption(pItem);
	int iItemOptionLevel = this->_GetItemOptionLevel(pItem);
	return bResult;
}


void CJewelOfHarmonySystem::SetApplyStrengthenItem(LPOBJ lpObj)
{
	JEWELOFHARMONY_ITEM_EFFECT * pItemEffect = &lpObj->m_PlayerData->m_JewelOfHarmonyEffect;

	this->InitEffectValue(pItemEffect);

	int iItemIndex = 0;

	for ( iItemIndex =0;iItemIndex <INVETORY_WEAR_SIZE ; iItemIndex++)
	{
		if ( lpObj->pInventory[iItemIndex].IsItem() != FALSE )
		{
			// dump 1404ED353: an item with HarmonyOptionRenewal options does not apply the old harmony option
			if ( lpObj->pInventory[iItemIndex].m_IsValidItem !=  false && g_HarmonyOptionRenewal.HasOptions(&lpObj->pInventory[iItemIndex]) == false )
			{
				BOOL bResult = this->_CalcItemEffectValue(&lpObj->pInventory[iItemIndex], pItemEffect);
			}
		}
	}

	lpObj->m_AttackDamageMinLeft += pItemEffect->HJOpAddMinAttackDamage;
	lpObj->m_AttackDamageMinLeft += pItemEffect->HJOpAddAttackDamage;
	lpObj->m_AttackDamageMinRight += pItemEffect->HJOpAddMinAttackDamage;
	lpObj->m_AttackDamageMinRight += pItemEffect->HJOpAddAttackDamage;

	lpObj->m_AttackDamageMaxLeft += pItemEffect->HJOpAddMaxAttackDamage;
	lpObj->m_AttackDamageMaxLeft += pItemEffect->HJOpAddAttackDamage;
	lpObj->m_AttackDamageMaxRight += pItemEffect->HJOpAddMaxAttackDamage;
	lpObj->m_AttackDamageMaxRight += pItemEffect->HJOpAddAttackDamage;

	lpObj->m_MagicDamageMin += pItemEffect->HJOpAddMagicPower;
	lpObj->m_MagicDamageMax += pItemEffect->HJOpAddMagicPower;

	lpObj->m_Defense += pItemEffect->HJOpAddDefense * 10 / 20;

	lpObj->AddBP += pItemEffect->HJOpAddMaxAG;
	
	lpObj->AddLife += pItemEffect->HJOpAddMaxHP;

	lpObj->DamageMinus += pItemEffect->HJOpAddDamageDecrease;
}



int CJewelOfHarmonySystem::GetItemEffectValue(CItem * pItem, int iOptionType)
{
	int iItemType = this->_GetItemType(pItem);

	if ( iItemType == JEWELOFHARMONY_ITEM_TYPE_NULL )
		return 0;

	int iItemOptionType = AT_JEWELOFHARMONY_NOT_STRENGTHEN_ITEM;

	iItemOptionType = this->GetItemStrengthenOption(pItem);

	if ( iItemOptionType == AT_JEWELOFHARMONY_NOT_STRENGTHEN_ITEM ||iItemOptionType != iOptionType )
		return 0;

	int iItemOptionLevel = this->_GetItemOptionLevel(pItem);

	if ( iItemOptionLevel >= MAX_JOH_ITEM_OPTION )
		return 0;

	int iItemEffectValue = this->m_itemOption[iItemType][iItemOptionType].iItemEffectValue[iItemOptionLevel];
	return iItemEffectValue;
}


BOOL CJewelOfHarmonySystem::_CalcItemEffectValue(CItem *pItem, JEWELOFHARMONY_ITEM_EFFECT * pItemEffect)
{
	int iItemType = this->_GetItemType(pItem);

	if ( iItemType == JEWELOFHARMONY_ITEM_TYPE_NULL )
		return 0;

	int iItemOptionType = AT_JEWELOFHARMONY_NOT_STRENGTHEN_ITEM;

	iItemOptionType = this->GetItemStrengthenOption(pItem);

	if ( iItemOptionType == AT_JEWELOFHARMONY_NOT_STRENGTHEN_ITEM )
		return 0;

	int iItemOptionLevel = this->_GetItemOptionLevel(pItem);

	if ( iItemOptionLevel >= MAX_JOH_ITEM_OPTION )
		return 0;

	if ( this->IsActive(pItem) == FALSE )
		return FALSE;

	int iItemEffectValue = this->m_itemOption[iItemType][iItemOptionType].iItemEffectValue[iItemOptionLevel];

	BOOL bResult = TRUE;
//#pragma message("Add the LAcking Effects CJewelOfHarmonySystem::_CalcItemEffectValue")
	switch ( iItemType )
	{
		case JEWELOFHARMONY_ITEM_TYPE_WEAPON:
			switch (iItemOptionType)
			{
				case AT_JEWELOFHARMONY_WEAPON_IMPROVE_MINATTACKDAMAGE:
					pItemEffect->HJOpAddMinAttackDamage += iItemEffectValue;
					break;
				case AT_JEWELOFHARMONY_WEAPON_IMPROVE_MAXATTACKDAMAGE:
					pItemEffect->HJOpAddMaxAttackDamage += iItemEffectValue;
					break;
				case AT_JEWELOFHARMONY_WEAPON_DECREASE_REQUIRE_STR:
					break;
				case AT_JEWELOFHARMONY_WEAPON_DECREASE_REQUIRE_DEX:
					break;
				case AT_JEWELOFHARMONY_WEAPON_IMPROVE_ATTACKDAMAGE_BOTH:
					pItemEffect->HJOpAddMinAttackDamage += iItemEffectValue;
					pItemEffect->HJOpAddMaxAttackDamage += iItemEffectValue;
					break;
				case AT_JEWELOFHARMONY_WEAPON_IMPROVE_CRITICALDAMAGE:
					pItemEffect->HJOpAddCriticalDamage += iItemEffectValue;
					break;
				case AT_JEWELOFHARMONY_WEAPON_IMPROVE_SKILLDAMAGE:
					pItemEffect->HJOpAddSkillAttack += iItemEffectValue;
					break;
				case AT_JEWELOFHARMONY_WEAPON_IMPROVE_ATTACKSUCCESRATE_PVP:
					pItemEffect->HJOpAddAttackSuccessRatePVP += iItemEffectValue;
					break;
				case AT_JEWELOFHARMONY_WEAPON_DECREASE_SD_RATE:
					pItemEffect->HJOpDecreaseSDRate += iItemEffectValue;
					break;
				case AT_JEWELOFHARMONY_WEAPON_IMPROVE_IGNORE_SD_RATE:
					pItemEffect->HJOpAddIgnoreSDRate += iItemEffectValue;
					break;
				default:
					bResult = FALSE;
			}
			break;

		case JEWELOFHARMONY_ITEM_TYPE_STAFF:
			switch (iItemOptionType)
			{
				case AT_JEWELOFHARMONY_STAFF_IMPROVE_MAGICDAMAGE:
					pItemEffect->HJOpAddMagicPower += iItemEffectValue;
					break;
				case AT_JEWELOFHARMONY_STAFF_DECREASE_REQUIRE_STR:
					break;
				case AT_JEWELOFHARMONY_STAFF_DECREASE_REQUIRE_DEX:
					break;
				case AT_JEWELOFHARMONY_STAFF_IMPROVE_SKILLDAMAGE:
					pItemEffect->HJOpAddSkillAttack += iItemEffectValue;
					break;
				case AT_JEWELOFHARMONY_STAFF_IMPROVE_CRITICALDAMAGE:
					pItemEffect->HJOpAddCriticalDamage += iItemEffectValue;
					break;
				case AT_JEWELOFHARMONY_STAFF_DECREASE_SD_RATE:
					pItemEffect->HJOpDecreaseSDRate += iItemEffectValue;
					break;
				case AT_JEWELOFHARMONY_STAFF_IMPROVE_ATTACKSUCCESRATE_PVP:
					pItemEffect->HJOpAddAttackSuccessRatePVP += iItemEffectValue;
					break;
				case AT_JEWELOFHARMONY_STAFF_IMPROVE_IGNORE_SD_RATE:
					pItemEffect->HJOpAddIgnoreSDRate += iItemEffectValue;
					break;
				default:
					bResult = FALSE;
			}
			break;

		case JEWELOFHARMONY_ITEM_TYPE_DEFENSE:
			switch (iItemOptionType)
			{
				case AT_JEWELOFHARMONY_DEFENSE_IMPROVE_DEFENSE:
					pItemEffect->HJOpAddDefense += iItemEffectValue;
					break;
				case AT_JEWELOFHARMONY_DEFENSE_IMPROVE_MAX_AG:
					pItemEffect->HJOpAddMaxAG += iItemEffectValue;
					break;
				case AT_JEWELOFHARMONY_DEFENSE_IMPROVE_MAX_HP:
					pItemEffect->HJOpAddMaxHP += iItemEffectValue;
					break;
				case AT_JEWELOFHARMONY_DEFENSE_IMPROVE_AUTO_REFILL_HP:
					pItemEffect->HJOpAddRefillHP += iItemEffectValue;
					break;
				case AT_JEWELOFHARMONY_DEFENSE_IMPROVE_AUTO_REFILL_MP:
					pItemEffect->HJOpAddRefillMP += iItemEffectValue;
					break;
				case AT_JEWELOFHARMONY_DEFENSE_IMPROVE_BLOCKSUCCESRATE_PVP:
					pItemEffect->HJOpAddDefenseSuccessRatePvP += iItemEffectValue;
					break;
				case AT_JEWELOFHARMONY_DEFENSE_IMPROVE_DAMAGE_DECREASE:
					pItemEffect->HJOpAddDamageDecrease += iItemEffectValue;
					break;
				case AT_JEWELOFHARMONY_DEFENSE_IMPROVE_SD_RATE:
					pItemEffect->HJOpAddSDRate += iItemEffectValue;
					break;
				default:
					bResult = FALSE;
			}
			break;

		default:
			bResult = FALSE;
	}

	return bResult;
}


// S22 IGC.GameServer_R_dump.exe sub_1404ED6C0
void CJewelOfHarmonySystem::InitEffectValue(JEWELOFHARMONY_ITEM_EFFECT * pItemEffect)
{
	pItemEffect->HJOpAddMinAttackDamage = 0;
	pItemEffect->HJOpAddMaxAttackDamage = 0;
	pItemEffect->HJOpRequireStr = 0;
	pItemEffect->HJOpRequireDex = 0;
	pItemEffect->HJOpAddAttackDamage = 0;
	pItemEffect->HJOpAddCriticalDamage = 0;
	pItemEffect->HJOpAddSkillAttack = 0;
	pItemEffect->HJOpAddAttackSuccessRatePVP = 0;
	pItemEffect->HJOpDecreaseSDRate = 0;
	pItemEffect->HJOpAddIgnoreSDRate = 0;
	pItemEffect->HJOpAddMagicPower = 0;
	pItemEffect->HJOpAddDefense = 0;
	pItemEffect->HJOpAddMaxAG = 0;
	pItemEffect->HJOpAddMaxHP = 0;
	pItemEffect->HJOpAddRefillHP = 0;
	pItemEffect->HJOpAddRefillMP = 0;
	pItemEffect->HJOpAddDefenseSuccessRatePvP = 0;
	pItemEffect->HJOpAddDamageDecrease = 0;
	pItemEffect->HJOpAddSDRate = 0;
}



BOOL CJewelOfHarmonySystem::IsEnableToMakeSmeltingStoneItem(CItem * pItem)
{
	if ( this->_GetItemType(pItem) == JEWELOFHARMONY_ITEM_TYPE_NULL )
		return FALSE;

	if ( this->IsStrengthenByJewelOfHarmony(pItem) == TRUE )
		return FALSE;

	if ( pItem->IsSetItem() == TRUE && g_ConfigRead.data.common.AncHarmonyLimit == false )
		return FALSE;

	std::map<int,int>::iterator iter = this->m_mapEnableMixList.find(pItem->m_Type);

	if ( iter != this->m_mapEnableMixList.end() )
	{
		int reqLevel = iter->second;

		if ( pItem->m_Level < reqLevel )
			return FALSE;

	}

	return TRUE;
}

// dump 1404EE510 (CJewelOfHarmonySystem::LQMakeSmeltingStoneItem): one item that can be smelted per mix and nothing else; every item
// rolls on its own: an excellent one at the excellent rate into a Higher Refine Stone, a normal one at the normal rate into a Lower
// Refine Stone (normal and excellent items can be mixed together). Nothing made: result 0 after the empty box
BOOL CJewelOfHarmonySystem::MakeSmeltingStoneItem_MultiMix(OBJECTSTRUCT * lpObj, int iMixCount)
{
	if (this->m_bSystemMixSmeltingStone != TRUE)
	{
		GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID, 282), lpObj->m_Index, 1);
		return TRUE;
	}

	lpObj->ChaosLock = TRUE;
	int iValidItemCount = 0;
	int iInvalidItemCount = 0;
	int iValidPos[CHAOS_BOX_SIZE];
	int iMakeSmeltingStoneMixPrice = 0;

	PMSG_CHAOSMIXRESULT pMsg;

	PHeadSetB((LPBYTE)&pMsg, S2C_CHAOS_MIX_RESULT, sizeof(pMsg));
	pMsg.Result = CB_ERROR;

	for (int n = 0; n < CHAOS_BOX_SIZE; n++)
	{
		if (lpObj->pChaosBox[n].IsItem() == TRUE)
		{
			if (this->IsEnableToMakeSmeltingStoneItem(&lpObj->pChaosBox[n]) == TRUE)
			{
				iValidPos[iValidItemCount++] = n;
			}
			else
			{
				iInvalidItemCount++;
			}
		}
	}

	if (iValidItemCount != iMixCount || iInvalidItemCount != 0)
	{
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;

		return FALSE;
	}

	iMakeSmeltingStoneMixPrice = this->m_iZenForMixSmeltingStone * iMixCount;
	int iChaosTaxMoney = iMakeSmeltingStoneMixPrice * g_CastleSiegeSync.GetTaxRateChaos(lpObj->m_Index) / 100;

	if (iChaosTaxMoney < 0)
		iChaosTaxMoney = 0;

	iMakeSmeltingStoneMixPrice += iChaosTaxMoney;

	if (iMakeSmeltingStoneMixPrice < 0)
		iMakeSmeltingStoneMixPrice = 0;

	if (lpObj->m_PlayerData->Money < iMakeSmeltingStoneMixPrice)
	{
		pMsg.Result = CB_NOT_ENOUGH_ZEN;
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;

		return FALSE;
	}

	lpObj->m_PlayerData->Money -= iMakeSmeltingStoneMixPrice;
	g_CastleSiegeSync.AddTributeMoney(iChaosTaxMoney);
	GSProtocol.GCMoneySend(lpObj->m_Index, lpObj->m_PlayerData->Money);
	g_MixSystem.LogChaosItem(lpObj, "[LQMix] JewelOfHarmony Smelt");
	g_Log.Add("[LQMix][JewelOfHarmony][Smelt Item Mix] Chaos Mix Start [%s][%s] Cnt:[%d]", lpObj->AccountID, lpObj->Name, iMixCount);

	MASS_MIX_RESULT Result;
	BYTE btSuccess[MAX_ITEM_INFO] = { 0 };

	for (int i = 0; i < iMixCount; i++)
	{
		BOOL bIsItemNormal = (lpObj->pChaosBox[iValidPos[i]].IsExtItem() == FALSE) ? TRUE : FALSE;
		int iMixRate = (bIsItemNormal == TRUE) ? this->m_iRateMixSmeltingStoneNor : this->m_iRateMixSmeltingStoneExt;
		int iRate = rand() % 100;

		if (iRate < iMixRate)
		{
			Result.Add((bIsItemNormal == TRUE) ? this->JEWEL_OF_HARMONY_SMELT_NOR_ITEMINDEX : this->JEWEL_OF_HARMONY_SMELT_EXT_ITEMINDEX, 0, 1);
			btSuccess[i / 8] |= 1 << (i % 8);

			g_Log.Add("[LQMix][JewelOfHarmony][Smelt Item Mix] [%s][%s] CBMix Success, Smelting Stone Normal[%d] TotalMoney : %d-%d Rate(%d/%d) Try:%d",
				lpObj->AccountID, lpObj->Name, bIsItemNormal, lpObj->m_PlayerData->Money, iMakeSmeltingStoneMixPrice, iRate, iMixRate, i);
		}
		else
		{
			g_Log.Add("[LQMix][JewelOfHarmony][Smelt Item Mix] [%s][%s] CBMix Fail, Smelting Stone Normal[%d] TotalMoney : %d-%d Rate(%d/%d) Try:%d",
				lpObj->AccountID, lpObj->Name, bIsItemNormal, lpObj->m_PlayerData->Money, iMakeSmeltingStoneMixPrice, iRate, iMixRate, i);
		}
	}

	g_MixSystem.MassMixResultSend(lpObj, iMixCount, btSuccess);

	if (Result.btCount == 0)
	{
		g_MixSystem.ChaosBoxInit(lpObj);
		GSProtocol.GCUserChaosBoxSend(lpObj, 0);
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;
		return FALSE;
	}

	g_MixSystem.MassMixItemCreate(lpObj, Result);
	gObjInventoryCommit(lpObj->m_Index);
	lpObj->ChaosLock = FALSE;
	return TRUE;
}

BOOL CJewelOfHarmonySystem::MakeSmeltingStoneItem(LPOBJ lpObj)
{
	if ( this->m_bSystemMixSmeltingStone != TRUE )
	{
		GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID,282), lpObj->m_Index, 1);
		return TRUE;
	}

	lpObj->ChaosLock = TRUE;
	int iValidItemCount = 0;
	int iInvalidItemCount = 0;
	int iMakeSmeltingStoneMixPrice = 0;

	PMSG_CHAOSMIXRESULT pMsg;

	PHeadSetB((LPBYTE)&pMsg, S2C_CHAOS_MIX_RESULT, sizeof(pMsg));
	pMsg.Result = 0;
	int iItemPos = -1;

	for ( int n=0;n<CHAOS_BOX_SIZE;n++)
	{
		if ( lpObj->pChaosBox[n].IsItem() == TRUE )
		{
			if ( this->IsEnableToMakeSmeltingStoneItem(&lpObj->pChaosBox[n]) == TRUE )
			{
				iValidItemCount++;
				iItemPos = n;
			}
			else
			{
				iInvalidItemCount++;
			}
		}
	}

	if ( iValidItemCount != 1 ||
		 iInvalidItemCount ||
		 iItemPos == -1 )
	{
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;

		return FALSE;
	}

	int JEWEL_OF_HARMONY_MAKE_SMELTINGSTONE_RATE;
	BOOL bIsItemNormal = TRUE;

	if ( lpObj->pChaosBox[iItemPos].IsExtItem() == TRUE )
	{
		bIsItemNormal = FALSE;
		JEWEL_OF_HARMONY_MAKE_SMELTINGSTONE_RATE = this->m_iRateMixSmeltingStoneExt;
	}
	else
	{
		bIsItemNormal = TRUE;
		JEWEL_OF_HARMONY_MAKE_SMELTINGSTONE_RATE = this->m_iRateMixSmeltingStoneNor;
	}

	iMakeSmeltingStoneMixPrice = this->m_iZenForMixSmeltingStone;
	int iChaosTaxMoney = iMakeSmeltingStoneMixPrice * g_CastleSiegeSync.GetTaxRateChaos(lpObj->m_Index) / 100;

	if ( iChaosTaxMoney < 0 )
		iChaosTaxMoney = 0;

	iMakeSmeltingStoneMixPrice += iChaosTaxMoney;

	if ( iMakeSmeltingStoneMixPrice < 0 )
		iMakeSmeltingStoneMixPrice = 0;

	if ( lpObj->m_PlayerData->Money < iMakeSmeltingStoneMixPrice )
	{
		pMsg.Result = 2;
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;

		return FALSE;
	}

	lpObj->m_PlayerData->Money -= iMakeSmeltingStoneMixPrice;
	g_CastleSiegeSync.AddTributeMoney(iChaosTaxMoney);
	GSProtocol.GCMoneySend(lpObj->m_Index, lpObj->m_PlayerData->Money);
	g_MixSystem.LogChaosItem(lpObj, "JewelOfHarmony][Smelt Item Mix");
	g_Log.Add("[JewelOfHarmony][Smelt Item Mix] - Mix Start");

	int iRate = rand() % 100;

	if ( iRate < JEWEL_OF_HARMONY_MAKE_SMELTINGSTONE_RATE )
	{
		int iItemType;

		if ( bIsItemNormal == TRUE )
			iItemType = this->JEWEL_OF_HARMONY_SMELT_NOR_ITEMINDEX;
		else
			iItemType = this->JEWEL_OF_HARMONY_SMELT_EXT_ITEMINDEX;

		ItemSerialCreateSend(lpObj->m_Index, 255, 0, 0, iItemType, 0,
							1, 0, 0, 0, lpObj->m_Index, 0, 0, 0, 0, 0);
		gObjInventoryCommit(lpObj->m_Index);

		g_Log.Add("[JewelOfHarmony][Smelt Item Mix] Smelting Stone Normal[%d] Mix Success [%s][%s], Money(%d-%d) Rate(%d/%d)",
			bIsItemNormal, lpObj->AccountID, lpObj->Name,
			lpObj->m_PlayerData->Money, iMakeSmeltingStoneMixPrice, iRate,
			JEWEL_OF_HARMONY_MAKE_SMELTINGSTONE_RATE);
	}
	else
	{
		g_MixSystem.ChaosBoxInit(lpObj);
		GSProtocol.GCUserChaosBoxSend(lpObj, 0);
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);

		g_Log.Add("[JewelOfHarmony][Smelt Item Mix] Smelting Stone Normal[%d] Mix Fail [%s][%s], Money : %d-%d Rate(%d/%d)",
			bIsItemNormal, lpObj->AccountID, lpObj->Name,
			lpObj->m_PlayerData->Money, iMakeSmeltingStoneMixPrice, iRate,
			JEWEL_OF_HARMONY_MAKE_SMELTINGSTONE_RATE);
	}

	lpObj->ChaosLock = FALSE;
	return TRUE;
}




int CJewelOfHarmonySystem::_GetZenForRestoreItem(CItem * pItem)
{
	int iItemType = this->_GetItemType(pItem);

	if ( iItemType == JEWELOFHARMONY_ITEM_TYPE_NULL )
		return -1;

	int iItemOptionType = AT_JEWELOFHARMONY_NOT_STRENGTHEN_ITEM;
	iItemOptionType = this->GetItemStrengthenOption(pItem);

	if ( iItemOptionType == AT_JEWELOFHARMONY_NOT_STRENGTHEN_ITEM )
		return -1;

	int iItemOptionLevel = this->_GetItemOptionLevel(pItem);

	if ( iItemOptionLevel >= MAX_JOH_ITEM_OPTION )
		return -1;

	int iZenForRestore = this->m_itemOption[iItemType][iItemOptionType].iZenForRestore[iItemOptionLevel];
	return iZenForRestore;
}

BOOL CJewelOfHarmonySystem::RestoreStrengthenItem(LPOBJ lpObj)
{
	if ( this->m_bSystemRestoreStrengthen != TRUE )
	{
		GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID,283), lpObj->m_Index, 1);
		return TRUE;
	}

	lpObj->ChaosLock = TRUE;

	PMSG_CHAOSMIXRESULT pMsg;

	PHeadSetB((LPBYTE)&pMsg, S2C_CHAOS_MIX_RESULT, sizeof(pMsg));
	pMsg.Result = 0;
	int iStrengtenItemCount = 0;
	int iInvalidItemCount = 0;
	CItem * pItem = NULL;

	for ( int n=0;n<CHAOS_BOX_SIZE;n++)
	{
		if ( lpObj->pChaosBox[n].IsItem() == TRUE )
		{
			if ( this->IsStrengthenByJewelOfHarmony(&lpObj->pChaosBox[n]) == TRUE )
			{
				iStrengtenItemCount++;
				pItem = &lpObj->pChaosBox[n];
			}
		}
	}

	if ( iStrengtenItemCount != 1 )
	{
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;

		return FALSE;
	}
	
	int iItemOption = this->GetItemStrengthenOption(pItem);
	int iItemOptionLevel = this->_GetItemOptionLevel(pItem);
	int JEWEL_OF_HARMONY_RETORE_NEEDZEN = this->_GetZenForRestoreItem(pItem);

	if ( JEWEL_OF_HARMONY_RETORE_NEEDZEN < 0 ) 
	{
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;

		return FALSE;
	}

	int iChaosTaxMoney = JEWEL_OF_HARMONY_RETORE_NEEDZEN * g_CastleSiegeSync.GetTaxRateChaos(lpObj->m_Index) / 100;

	if ( iChaosTaxMoney < 0 )
		iChaosTaxMoney = 0;

	JEWEL_OF_HARMONY_RETORE_NEEDZEN += iChaosTaxMoney;

	if ( JEWEL_OF_HARMONY_RETORE_NEEDZEN < 0 )
		JEWEL_OF_HARMONY_RETORE_NEEDZEN = 0;

	if ( lpObj->m_PlayerData->Money < JEWEL_OF_HARMONY_RETORE_NEEDZEN )
	{
		pMsg.Result = 2;
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;

		return FALSE;
	}

	lpObj->m_PlayerData->Money -= JEWEL_OF_HARMONY_RETORE_NEEDZEN;
	g_CastleSiegeSync.AddTributeMoney(iChaosTaxMoney);
	GSProtocol.GCMoneySend(lpObj->m_Index, lpObj->m_PlayerData->Money);
	g_MixSystem.LogChaosItem(lpObj, "JewelOfHarmony][Restore Item");
	g_Log.Add("[JewelOfHarmony][Restore Item] - Restore Start");

	g_Log.Add("[JewelOfHarmony][Restore Item] Restore Strengtened Item [%s][%s] Name[%s] ItemType[%d] Serial[%I64d] OptionType[%d] OptionLevel [%d] Money %d-%d",
		lpObj->AccountID, lpObj->Name, pItem->GetName(), pItem->m_Type,
		pItem->m_Number, iItemOption, iItemOptionLevel, 
		lpObj->m_PlayerData->Money, JEWEL_OF_HARMONY_RETORE_NEEDZEN);

	pItem->m_JewelOfHarmonyOption = 0;
	GSProtocol.GCUserChaosBoxSend(lpObj, 0);
	this->ShowStrengthenOption(pItem);
	lpObj->ChaosLock = FALSE;

	return TRUE;
}

// dump 1404EE990 (mass mix of RestoreStrengthenItem): one strengthened item per mix (the count must be the mix count); the price is
// the restore zen of all the items + tax, times the mix count (as the dump); every item loses its option
void CJewelOfHarmonySystem::RestoreStrengthenItem_MultiMix(LPOBJ lpObj, int iMixCount)
{
	if ( this->m_bSystemRestoreStrengthen != TRUE )
	{
		GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID,283), lpObj->m_Index, 1);
		return;
	}

	lpObj->ChaosLock = TRUE;

	PMSG_CHAOSMIXRESULT pMsg;

	PHeadSetB((LPBYTE)&pMsg, S2C_CHAOS_MIX_RESULT, sizeof(pMsg));
	pMsg.Result = 0;

	CItem * pItem[CHAOS_BOX_SIZE] = { NULL };
	int iStrengtenItemCount = 0;
	int iNeedZen = 0;

	for ( int n=0;n<CHAOS_BOX_SIZE;n++)
	{
		if ( lpObj->pChaosBox[n].IsItem() == TRUE && this->IsStrengthenByJewelOfHarmony(&lpObj->pChaosBox[n]) == TRUE )
		{
			pItem[iStrengtenItemCount] = &lpObj->pChaosBox[n];
			iNeedZen += this->_GetZenForRestoreItem(&lpObj->pChaosBox[n]);
			iStrengtenItemCount++;
		}
	}

	if ( iStrengtenItemCount != iMixCount || iNeedZen < 0 )
	{
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;
		return;
	}

	int iChaosTaxMoney = iNeedZen * g_CastleSiegeSync.GetTaxRateChaos(lpObj->m_Index) / 100;

	if ( iChaosTaxMoney < 0 )
		iChaosTaxMoney = 0;

	int JEWEL_OF_HARMONY_RETORE_NEEDZEN = iMixCount * (iNeedZen + iChaosTaxMoney);

	if ( JEWEL_OF_HARMONY_RETORE_NEEDZEN < 0 )
		JEWEL_OF_HARMONY_RETORE_NEEDZEN = 0;

	if ( lpObj->m_PlayerData->Money < JEWEL_OF_HARMONY_RETORE_NEEDZEN )
	{
		pMsg.Result = 2;
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
		lpObj->ChaosLock = FALSE;
		return;
	}

	lpObj->m_PlayerData->Money -= JEWEL_OF_HARMONY_RETORE_NEEDZEN;
	g_CastleSiegeSync.AddTributeMoney(iChaosTaxMoney);
	GSProtocol.GCMoneySend(lpObj->m_Index, lpObj->m_PlayerData->Money);
	g_MixSystem.LogChaosItem(lpObj, "[LQMIX] JewelOfHarmony Restore");
	g_Log.Add("[LQMix][JewelOfHarmony][Restore Item] Chaos Mix Start [%s][%s] Cnt:[%d]", lpObj->AccountID, lpObj->Name, iMixCount);

	PMSG_CHAOSMIXRESULT pResult;

	PHeadSetB((LPBYTE)&pResult, S2C_CHAOS_MIX_RESULT, sizeof(pResult));
	pResult.Result = CB_MULTIMIX_RESULT;
	pResult.Pos = iMixCount;
	memset(pResult.ItemInfo, 0x00, sizeof(pResult.ItemInfo));

	for ( int i = 0; i < iMixCount; i++ )
	{
		if ( pItem[i] == NULL )
		{
			continue;
		}

		g_Log.Add("[LQMix][JewelOfHarmony][Restore Item] Restore Strengtened Item [%s][%s] Name[%s] ItemType[%d] Serial[%I64d] OptionType[%d] OptionLevel [%d] Money %d-%d Try:%d",
			lpObj->AccountID, lpObj->Name, pItem[i]->GetName(), pItem[i]->m_Type, pItem[i]->m_Number, this->GetItemStrengthenOption(pItem[i]),
			this->_GetItemOptionLevel(pItem[i]), lpObj->m_PlayerData->Money, JEWEL_OF_HARMONY_RETORE_NEEDZEN, i);

		pItem[i]->m_JewelOfHarmonyOption = 0;
		pResult.ItemInfo[i / 8] |= 1 << (i % 8);
	}

	IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pResult, pResult.h.size);	// dump 1403606B0
	GSProtocol.GCUserChaosBoxSend(lpObj, 0);
	lpObj->ChaosLock = FALSE;
}

BOOL CJewelOfHarmonySystem::NpcJewelOfHarmony(LPOBJ lpNpc, LPOBJ lpObj)
{
	if ( lpObj->m_IfState.use > 0 )
		return TRUE;

	PMSG_TALKRESULT pResult;

	pResult.h.c = 0xC3;
	pResult.h.headcode = S2C_NPC_TALK;
	pResult.h.size = sizeof(pResult);
	
	if ( lpNpc->Class == 368 )
	{
		pResult.result = 17;
		pResult.level1 = this->m_iRatePuritySuccess;

		if ( this->m_bSystemPrutiyJewel != TRUE )
		{
			GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID,279), lpObj->m_Index, 1);
			return TRUE;
		}

		if ( !this->IsEnableToUsePuritySystem() )
		{
			GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID,279), lpObj->m_Index, 1);
			g_Log.Add("[JewelOfHarmony][%s][%s] Not Purity Time ",
				lpObj->AccountID, lpObj->Name);

			return TRUE;
		}
	}
	else  if ( lpNpc->Class == 369 )
	{
		pResult.result = 18;
		pResult.level1 = this->m_iRateMixSmeltingStoneNor;
		pResult.level2 = this->m_iRateMixSmeltingStoneExt;

		if ( this->m_bSystemMixSmeltingStone != TRUE )
		{
			GSProtocol.ChatTargetSend(lpNpc, Lang.GetText(lpObj->m_iLangID,282), lpObj->m_Index);
			return TRUE;
		}
	}
	else if ( lpNpc->Class == 370 )
	{
		pResult.result = 19;

		if ( this->m_bSystemRestoreStrengthen != TRUE )
		{
			GSProtocol.ChatTargetSend(lpNpc, Lang.GetText(lpObj->m_iLangID,283), lpObj->m_Index);
			return TRUE;
		}
	}
	else
	{
		g_Log.Add("[JewelOfHarmony][%s][%s] Open Chaos Box Failed NpcType [%d]",
			lpObj->AccountID, lpObj->Name, lpNpc->Class);

		return TRUE;
	}

	if ( bCanChaosBox == TRUE )
	{
		if ( lpObj->m_PlayerData->m_bPStoreOpen == true )
		{
			g_Log.Add("[JewelOfHarmony][%s][%s] is Already Opening PShop, ChaosBox Failed",
				lpObj->AccountID, lpObj->Name);

			GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID,112), lpObj->m_Index, 1);
			return TRUE;
		}

		lpObj->m_IfState.type = HARMONY_RENEWAL_INTERFACE;	// S22 harmony window (dump NpcJewelOfHarmony)
		lpObj->m_IfState.state = 0;
		lpObj->m_IfState.use = 1;
		lpObj->bIsChaosMixCompleted = false;

		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pResult, pResult.h.size);
		gObjInventoryTrans(lpObj->m_Index);

		g_Log.Add("[JewelOfHarmony][%s][%s] Open Chaos Box",
			lpObj->AccountID, lpObj->Name);

		gObjItemTextSave(lpObj);
		gObjWarehouseTextSave(lpObj);
		GSProtocol.GCAnsCsMapSvrTaxInfo(lpObj->m_Index, 1, g_CastleSiegeSync.GetTaxRateChaos(lpObj->m_Index));
	}

	return TRUE;
}


// S22 IGC.GameServer_R_dump.exe sub_1404EE090: TRUE while the flag 14135D280 is set, otherwise FALSE for a harmony item in the trade box
BOOL CJewelOfHarmonySystem::IsEnableToTrade(OBJECTSTRUCT * lpObj)
{
	BOOL bRet = TRUE;

	if(g_ConfigRead.data.common.TradeHarmonyBlock == TRUE)
		return TRUE;

	for ( int n=0;n<TRADE_BOX_SIZE;n++)
	{
		if ( lpObj->Trade[n].IsItem() == TRUE )
		{
			if ( this->IsStrengthenByJewelOfHarmony(&lpObj->Trade[n]) == TRUE )
			{
				bRet = FALSE;
			}
		}
	}

	return bRet;
}



//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

