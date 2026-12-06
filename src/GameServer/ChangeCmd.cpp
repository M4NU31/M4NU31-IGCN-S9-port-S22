//////////////////////////////////////////////////////////////////////
// ChangeCmd.cpp
#include "stdafx.h"
#include "ChangeCmd.h"
#include "zzzitem.h"
#include "TLog.h"
#include "user.h"
#include "GameMain.h"
#include "protocol.h"
#include "GMMng.h"
#include "VipSys.h"
#include "ItemSocketOptionSystem.h"
#include "StaticOptionSystem.h"

CChangeCmd g_ChangeCmd;

CChangeCmd::CChangeCmd()
{
	this->m_bSystemEnable = false;
	this->m_fVipLevelMultiply = 1.0f;
}

CChangeCmd::~CChangeCmd()
{
}

// dump 14032DBE0: <JoinMu Enable><Change ItemCat ItemIndex CoinType CoinValue/>, CoinType 0 Zen, 1 WCoin, 2 Goblin Point
void CChangeCmd::LoadFile(char * szFile)
{
	this->m_mapChangeData.clear();

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		this->m_bSystemEnable = false;
		return;
	}

	pugi::xml_node main = file.child("JoinMu");

	this->m_bSystemEnable = main.attribute("Enable").as_bool();

	CHANGE_ITEM_DATA m_ChangeData;

	for (pugi::xml_node change = main.child("Change"); change; change = change.next_sibling())
	{
		BYTE ItemCat = change.attribute("ItemCat").as_int();
		WORD ItemIndex = change.attribute("ItemIndex").as_int();

		m_ChangeData.ItemID = ITEMGET(ItemCat, ItemIndex);

		if (m_ChangeData.ItemID == (WORD)-1)
		{
			g_Log.MsgBox("Change Item Cmd - Wrong item found (System disabled) (%d/%d)", ItemCat, ItemIndex);
			this->m_bSystemEnable = false;
			return;
		}

		m_ChangeData.CoinType = change.attribute("CoinType").as_int();

		if (m_ChangeData.CoinType > 2)
		{
			g_Log.MsgBox("Change Item Cmd - Wrong Coin Type (System disabled) (%d/%d) (%d)", ItemCat, ItemIndex, m_ChangeData.CoinType);
			this->m_bSystemEnable = false;
			return;
		}

		m_ChangeData.CoinValue = change.attribute("CoinValue").as_int();

		if (this->m_mapChangeData.find(m_ChangeData.ItemID) != this->m_mapChangeData.end())
		{
			g_Log.MsgBox("Change Item Cmd - Already Exist item (System disabled) (%d/%d)", ItemCat, ItemIndex);
			this->m_bSystemEnable = false;
			return;
		}

		this->m_mapChangeData.insert(std::pair<int, CHANGE_ITEM_DATA>(m_ChangeData.ItemID, m_ChangeData));
	}
}

// dump 14032DF60: <ExchangeSystem Enable VipLevelMultiply><Change ItemCat ItemIndex CoinType CoinValue MinItemLevel MaxItemLevel ItemExc
// SocketCount SetItem/>, CoinType 0 Zen, 1..3 the CoinMng coin CoinType - 1; the socket necklaces have at most 3 sockets (1406BE200)
void CChangeCmd::LoadZiZiFile(char * szFile)
{
	this->m_vtZiZiData.clear();

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		this->m_bSystemEnable = false;
		return;
	}

	pugi::xml_node main = file.child("ExchangeSystem");

	this->m_bSystemEnable = main.attribute("Enable").as_bool(false);
	this->m_fVipLevelMultiply = main.attribute("VipLevelMultiply").as_float(1.0f);

	for (pugi::xml_node change = main.child("Change"); change; change = change.next_sibling())
	{
		ZIZI_CHANGE_DATA Data;
		int iCat = change.attribute("ItemCat").as_int(0);
		int iIndex = change.attribute("ItemIndex").as_int(0);

		Data.wItemID = ITEMGET(iCat, iIndex);

		if (Data.wItemID == (WORD)-1)
		{
			g_Log.MsgBox("Change Item Cmd - Wrong item found (System disabled) (%d/%d)", iCat, iIndex);
			this->m_bSystemEnable = false;
			return;
		}

		Data.btCoinType = change.attribute("CoinType").as_int(0);

		if (Data.btCoinType > 3)
		{
			g_Log.MsgBox("Change Item Cmd - Wrong Coin Type (System disabled) (%d/%d) (%d)", iCat, iIndex, Data.btCoinType);
			this->m_bSystemEnable = false;
			return;
		}

		Data.iCoinValue = change.attribute("CoinValue").as_int(0);
		Data.btMinLevel = change.attribute("MinItemLevel").as_int(0);
		Data.btMaxLevel = change.attribute("MaxItemLevel").as_int(0);
		Data.btItemExc = change.attribute("ItemExc").as_int(0);
		Data.btSocketCount = change.attribute("SocketCount").as_int(0);

		if (g_SocketOptionSystem.IsEnableSocketItem(Data.wItemID) == true && Data.wItemID >= ITEMGET(20,39) && Data.wItemID <= ITEMGET(20,42) &&
			Data.btSocketCount > 3)
		{
			Data.btSocketCount = 3;
		}

		Data.bSetItem = change.attribute("SetItem").as_bool(false);

		if (Data.btMinLevel > 15 || Data.btMaxLevel > 15)
		{
			g_Log.MsgBox("Change Item Cmd - Wrong Level (System disabled) (%d/%d) ", iCat, iIndex);
			this->m_bSystemEnable = false;
			return;
		}

		this->m_vtZiZiData.push_back(Data);
	}
}

// dump 14032E2E0 (ChangeItemCMD): -1 system off, else the count of exchanged items; CoinType 0 adds zen (Lang 637 at the zen limit),
// else the CoinMng coin CoinType - 1; Lang 638 with the coin name 645 + CoinType
int CChangeCmd::DoChange(int aIndex)
{
	if (this->m_bSystemEnable == false)
	{
		return -1;
	}

	if (!ObjectMaxRange(aIndex))
	{
		return -1;
	}

	if (gObj[aIndex].Type != OBJ_USER)
	{
		return -1;
	}

	LPOBJ lpObj = &gObj[aIndex];
	lpObj->ChaosLock = TRUE; // Lock Inventory

	int iItemChangeCnt = 0;

	for (int i = INVETORY_WEAR_SIZE; i < INVENTORY_SIZE - 1; i++)
	{
		if (lpObj->pInventory[i].IsItem() == false)
		{
			continue;
		}

		std::map<int, CHANGE_ITEM_DATA>::iterator It = this->m_mapChangeData.find(lpObj->pInventory[i].m_Type);

		if (It == this->m_mapChangeData.end())
		{
			continue;
		}

		if (It->second.CoinType != 0)
		{
			cManager.CoinAdd(aIndex, It->second.CoinType - 1, It->second.CoinValue, "CChangeCmd::DoChange", 0);
		}

		else
		{
			if ((unsigned int)lpObj->m_PlayerData->Money + It->second.CoinValue > 2000000000)
			{
				MsgOutput(aIndex, Lang.GetText(gObj[aIndex].m_iLangID,637));
				break;
			}

			lpObj->m_PlayerData->Money += It->second.CoinValue;
			GSProtocol.GCMoneySend(aIndex, lpObj->m_PlayerData->Money);
		}

		MsgOutput(aIndex, Lang.GetText(gObj[aIndex].m_iLangID,638), lpObj->pInventory[i].GetName(), It->second.CoinValue, Lang.GetText(gObj[aIndex].m_iLangID,645 + It->second.CoinType));

		gObjInventoryDeleteItem(aIndex, i);
		GSProtocol.GCInventoryItemDeleteSend(aIndex, i, 1);

		iItemChangeCnt++;
	}

	lpObj->ChaosLock = FALSE;
	return iItemChangeCnt;
}

// dump 14032E520 (ZiziChangeCMD): every inventory item matching an entry (type, level range, excellent option or 0xFF for any excellent,
// set item or not, exact socket count) is exchanged; the coins of a VIP are multiplied by (VipType + 1) * VipLevelMultiply; Lang 638
// with the coin name of Strings.xml (CoinType - 1) or Lang 645 for the zen; -1 system off, else the count of exchanged items
int CChangeCmd::DoChangeZiZi(int aIndex)
{
	if (this->m_bSystemEnable == false)
	{
		return -1;
	}

	if (!ObjectMaxRange(aIndex))
	{
		return -1;
	}

	if (gObj[aIndex].Type != OBJ_USER)
	{
		return -1;
	}

	LPOBJ lpObj = &gObj[aIndex];
	lpObj->ChaosLock = TRUE;

	int iItemChangeCnt = 0;

	for (int i = INVETORY_WEAR_SIZE; i < INVENTORY_SIZE - 1; i++)
	{
		CItem * lpItem = &lpObj->pInventory[i];

		if (lpItem->IsItem() == FALSE)
		{
			continue;
		}

		for (std::vector<ZIZI_CHANGE_DATA>::iterator It = this->m_vtZiZiData.begin(); It != this->m_vtZiZiData.end(); It++)
		{
			if (It->wItemID != lpItem->m_Type || It->btMinLevel > lpItem->m_Level || It->btMaxLevel < lpItem->m_Level)
			{
				continue;
			}

			if (It->btItemExc != lpItem->m_NewOption && (It->btItemExc != 0xFF || lpItem->m_NewOption == 0))
			{
				continue;
			}

			if ((It->bSetItem == true) != (lpItem->IsSetItem() != 0))
			{
				continue;
			}

			if (It->btSocketCount != GetItemSocketSlotCount(lpItem))
			{
				continue;
			}

			if (It->btCoinType != 0)
			{
				int iValue = It->iCoinValue;

				if (g_VipSystem.IsVipUser(lpObj) == true && this->m_fVipLevelMultiply != 0.0f)	// dump 14032E6DE: IsVipUser, the type of 1404B65F0
				{
					iValue = (int)((float)((lpObj->m_PlayerData->VipType + 1) * It->iCoinValue) * this->m_fVipLevelMultiply);
				}

				cManager.CoinAdd(aIndex, It->btCoinType - 1, iValue, "CChangeCmd::DoChangeZiZi", 0);
			}

			else
			{
				if ((unsigned int)lpObj->m_PlayerData->Money + It->iCoinValue > 2000000000)
				{
					MsgOutput(aIndex, Lang.GetText(gObj[aIndex].m_iLangID,637));
					lpObj->ChaosLock = FALSE;
					return iItemChangeCnt;
				}

				lpObj->m_PlayerData->Money += It->iCoinValue;
				GSProtocol.GCMoneySend(aIndex, lpObj->m_PlayerData->Money);
			}

			MsgOutput(aIndex, Lang.GetText(gObj[aIndex].m_iLangID,638), lpItem->GetName(), It->iCoinValue,
				(It->btCoinType != 0) ? cManager.GetCoinName(It->btCoinType - 1) : Lang.GetText(gObj[aIndex].m_iLangID,645));

			gObjInventoryDeleteItem(aIndex, i);
			GSProtocol.GCInventoryItemDeleteSend(aIndex, i, 1);
			iItemChangeCnt++;
		}
	}

	lpObj->ChaosLock = FALSE;
	return iItemChangeCnt;
}
