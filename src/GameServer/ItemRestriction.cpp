//////////////////////////////////////////////////////////////////////
// ItemRestriction.cpp
#include "stdafx.h"
#include "ItemRestriction.h"
#include "IniReader.h"
#include "configread.h"
#include "user.h"
#include "TLog.h"
#include "Lang.h"
#include "GameMain.h"
#include "winutil.h"

CItemRestriction g_ItemRestriction;

CItemRestriction::CItemRestriction()
{
	this->m_bEnable = false;
	this->m_bAllowTrade = true;
	this->m_bAllowPersonalStore = true;
	this->m_bAllowSellToNPC = true;
	this->m_bAllowUseJewel = true;
	this->m_bAllowChaosMachine = true;
	this->m_bAllowPetTrainer = true;
	this->m_bAllowJewelOfHarmonyMix = true;
	this->m_bAllowMossMerchantExchange = true;
	this->m_bAllowPentagramMix = true;
	this->m_bAllowSenior = true;
	this->m_bAllowMapMoveNPC = true;
	this->m_bAllowPentagramOut = true;
	this->m_bAllowSocketMix = true;
	this->m_bAllowWingCoreOut = true;
	this->m_bAllowArtifactOut = true;
	this->m_bAllowUseCustomJewel = true;
}

CItemRestriction::~CItemRestriction()
{
}

// dump 140384570 (CConfigread): [General] Enable defaults to 0, every [Allow] key to 1, all read with GetBoolValue 1402DB0F0
void CItemRestriction::Load(char * szFile)
{
	CIniReader Ini(szFile);

	this->m_bEnable = IniReadBool(Ini, "General", "Enable", false);
	this->m_bAllowTrade = IniReadBool(Ini, "Allow", "Trade", true);
	this->m_bAllowPersonalStore = IniReadBool(Ini, "Allow", "PersonalStore", true);
	this->m_bAllowSellToNPC = IniReadBool(Ini, "Allow", "SellToNPC", true);
	this->m_bAllowUseJewel = IniReadBool(Ini, "Allow", "UseJewel", true);
	this->m_bAllowChaosMachine = IniReadBool(Ini, "Allow", "ChaosMachine", true);
	this->m_bAllowPetTrainer = IniReadBool(Ini, "Allow", "PetTrainer", true);
	this->m_bAllowJewelOfHarmonyMix = IniReadBool(Ini, "Allow", "JewelOfHarmonyMix", true);
	this->m_bAllowMossMerchantExchange = IniReadBool(Ini, "Allow", "MossMerchantExchange", true);
	this->m_bAllowSenior = IniReadBool(Ini, "Allow", "Senior", true);
	this->m_bAllowPentagramMix = IniReadBool(Ini, "Allow", "PentagramMix", true);
	this->m_bAllowMapMoveNPC = IniReadBool(Ini, "Allow", "MapMoveNPC", true);
	this->m_bAllowPentagramOut = IniReadBool(Ini, "Allow", "PentagramOut", true);
	this->m_bAllowSocketMix = IniReadBool(Ini, "Allow", "SocketMix", true);
	this->m_bAllowWingCoreOut = IniReadBool(Ini, "Allow", "WingCoreOut", true);
	this->m_bAllowArtifactOut = IniReadBool(Ini, "Allow", "ArtifactOut", true);
	this->m_bAllowUseCustomJewel = IniReadBool(Ini, "Allow", "UseCustomJewel", true);
}

// the dump checks inline at every site: item+315 == 1 && Enable == 1 && Allow<key> == 0 -> Lang 846
bool CItemRestriction::IsBlocked(LPOBJ lpObj, CItem * lpItem, bool bAllow, bool bMessage)
{
	if (lpItem == NULL || lpItem->m_bRestricted == false || this->m_bEnable == false || bAllow == true)
	{
		return false;
	}

	if (bMessage == true && lpObj != NULL)
	{
		MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID,846));
	}

	return true;
}

// dump CMapMoveNpc::UseMoveNPC 140352920: main inventory slots 0..238
bool CItemRestriction::HasRestrictedItemInInventory(LPOBJ lpObj)
{
	for (int i = 0; i < INVENTORY_SIZE; i++)
	{
		if (lpObj->pInventory[i].IsItem() == TRUE && lpObj->pInventory[i].m_bRestricted == true)
		{
			return true;
		}
	}

	return false;
}

// dump 140493A20 (SetSeedSphere) / 1404B93D0 (wing core in) / CPentagramSystem::PentagramJewel_IN 1405C11B0:
// source restricted and target not -> the target becomes restricted and is registered in the DataServer
void CItemRestriction::InheritRestriction(LPOBJ lpObj, CItem * lpSource, CItem * lpTarget)
{
	if (lpSource->m_bRestricted == true && lpTarget->m_bRestricted == false)
	{
		lpTarget->m_bRestricted = true;
		this->GDReqAddRestrictedItem(lpObj->m_Index, lpTarget);
	}
}

// DataServer C3:A0 (dump 1403CFD00): sent after the inventory (0, end of DbItemSetInByte) and the warehouse (1, DGGetWarehouseList) load
void CItemRestriction::GDReqRestrictedItemList(int aIndex, int iType)
{
	if (this->m_bEnable == false)
	{
		return;
	}

	SDHP_REQ_RESTRICTED_ITEM_LIST pMsg;
	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xC3, 0xA0, sizeof(pMsg));
	memcpy(pMsg.AccountID, gObj[aIndex].AccountID, MAX_ACCOUNT_LEN);
	pMsg.AccountID[MAX_ACCOUNT_LEN] = 0;
	pMsg.aIndex = aIndex;
	pMsg.iType = iType;
	wsDataCli.DataSend((char *)&pMsg, sizeof(pMsg));
}

// DataServer C3:A0 answer (dump 1403CFD90): every item of the storage with a listed serial + item code gets the mark
void CItemRestriction::DGAnsRestrictedItemList(LPBYTE aRecv)
{
	SDHP_ANS_RESTRICTED_ITEM_LIST * lpMsg = (SDHP_ANS_RESTRICTED_ITEM_LIST *)aRecv;
	SDHP_RESTRICTED_ITEM * lpEntry = (SDHP_RESTRICTED_ITEM *)(aRecv + sizeof(SDHP_ANS_RESTRICTED_ITEM_LIST));

	if (this->m_bEnable == false || ObjectMaxRange(lpMsg->aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[lpMsg->aIndex];

	if (lpObj->Type != OBJ_USER)
	{
		return;
	}

	CItem * lpItems = NULL;
	int iMax = 0;

	if (lpMsg->iType == ITEM_RESTRICTION_INVENTORY)
	{
		lpItems = lpObj->pInventory;
		iMax = INVENTORY_SIZE;
	}
	else if (lpMsg->iType == ITEM_RESTRICTION_WAREHOUSE)
	{
		lpItems = lpObj->pWarehouse;
		iMax = WAREHOUSE_SIZE;
	}

	if (lpItems == NULL)
	{
		return;
	}

	for (int i = 0; i < iMax; i++)
	{
		if (lpItems[i].IsItem() == FALSE)
		{
			continue;
		}

		for (int n = 0; n < lpMsg->iCount; n++)
		{
			if (lpItems[i].m_Type == lpEntry[n].iItemCode && lpItems[i].m_Number == lpEntry[n].Serial)
			{
				lpItems[i].m_bRestricted = true;
				lpItems[i].m_btDropFlag = 1;
				break;
			}
		}
	}
}

// DataServer C3:A1 (dump 1403CFF10): inserts the serial if it is not in IGC_RestrictedItemInfo yet (DS dump 140028A00)
void CItemRestriction::GDReqAddRestrictedItem(int aIndex, CItem * lpItem)
{
	if (this->m_bEnable == false)
	{
		return;
	}

	SDHP_REQ_RESTRICTED_ITEM_ADD pMsg;
	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xC3, 0xA1, sizeof(pMsg));
	memcpy(pMsg.AccountID, gObj[aIndex].AccountID, MAX_ACCOUNT_LEN);
	pMsg.AccountID[MAX_ACCOUNT_LEN] = 0;
	pMsg.Serial = lpItem->m_Number;
	pMsg.iItemCode = lpItem->m_Type;
	memcpy(pMsg.szItemName, ItemAttribute[lpItem->m_Type].Name, sizeof(pMsg.szItemName));
	wsDataCli.DataSend((char *)&pMsg, sizeof(pMsg));
}
