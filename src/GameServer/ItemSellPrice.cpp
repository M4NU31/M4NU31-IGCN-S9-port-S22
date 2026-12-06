//////////////////////////////////////////////////////////////////////
// ItemSellPrice.cpp
#include "stdafx.h"
#include "ItemSellPrice.h"
#include "user.h"
#include "TLog.h"
#include "winutil.h"
#include "GameMain.h"
#include "protocol.h"
#include "DSProtocol.h"
#include "GMMng.h"
#include "GensSystem.h"
#include "StaticOptionSystem.h"
#include "ItemSocketOptionSystem.h"

CItemSellPrice g_ItemSellPrice;

CItemSellPrice::CItemSellPrice()
{
	this->m_bSellEnable = false;
	this->m_bSellOptionSpec = false;
	this->m_bBuyEnable = false;
	this->m_bSellCommand = false;
}

CItemSellPrice::~CItemSellPrice()
{
}

// dump 140340EC0 (virtualized, keys read by emulating it): <ItemPriceSystem><ItemSell Enable SellOptionSpec><Item .../>,
// <ItemBuy Enable><Item .../>; every value defaults to 0. <Strings> is for the client (ItemPriceSystem.bmd)
void CItemSellPrice::Load(LPSTR szFile)
{
	this->m_vtSell.clear();	// dump 140340E60
	this->m_vtBuy.clear();
	this->m_bSellEnable = false;

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("Error loading %s file [%s]", szFile, res.description());
		return;
	}

	pugi::xml_node main = file.child("ItemPriceSystem");
	pugi::xml_node sell = main.child("ItemSell");

	this->m_bSellEnable = sell.attribute("Enable").as_bool(false);
	this->m_bSellOptionSpec = sell.attribute("SellOptionSpec").as_bool(false);

	if (this->m_bSellEnable == true)
	{
		for (pugi::xml_node item = sell.child("Item"); item; item = item.next_sibling())
		{
			ITEM_SELL_PRICE Data;

			Data.wItemType = ITEMGET(item.attribute("Cat").as_int(0), item.attribute("Index").as_int(0));
			Data.sLevel = item.attribute("Level").as_int(0);
			Data.btCoinType = item.attribute("CoinType").as_int(0);
			Data.iCoinValue = item.attribute("CoinValue").as_int(0);
			Data.bPriceMode = item.attribute("PriceMode").as_bool(false);
			Data.btExcOption = item.attribute("ExcOption").as_int(0);
			Data.btSetOption = item.attribute("SetOption").as_int(0);
			Data.strExcCode = item.attribute("ExcCode").as_string("");
			Data.btSetTier = item.attribute("SetTier").as_int(0);
			Data.btSocketCount = item.attribute("SocketCount").as_int(0);

			// the virtualized loader 140340EC0 calls 1404E4A00 / 1406BE200: the socket necklaces (20,39..42) have 3 sockets at most
			if (g_SocketOptionSystem.IsEnableSocketItem(Data.wItemType) == true && Data.wItemType >= ITEMGET(20,39) && Data.wItemType <= ITEMGET(20,42) &&
				Data.btSocketCount > 3)
			{
				Data.btSocketCount = 3;
			}

			this->m_vtSell.push_back(Data);
		}
	}

	pugi::xml_node buy = main.child("ItemBuy");

	this->m_bBuyEnable = buy.attribute("Enable").as_bool(false);

	if (this->m_bBuyEnable == true)
	{
		for (pugi::xml_node item = buy.child("Item"); item; item = item.next_sibling())
		{
			ITEM_BUY_PRICE Data;

			Data.wItemType = ITEMGET(item.attribute("Cat").as_int(0), item.attribute("Index").as_int(0));
			Data.wMinLevel = item.attribute("ItemMinLevel").as_int(0);
			Data.wMaxLevel = item.attribute("ItemMaxLevel").as_int(0);
			Data.btCoinType = item.attribute("CoinType").as_int(0);
			Data.iCoinValue = item.attribute("CoinValue").as_int(0);
			Data.bPriceMode = item.attribute("PriceMode").as_bool(false);

			this->m_vtBuy.push_back(Data);
		}
	}

	g_Log.Add("[ItemPriceSystem] %s loaded, Sell: %d (%d items), Buy: %d (%d items)", szFile, this->m_bSellEnable, this->m_vtSell.size(),
		this->m_bBuyEnable, this->m_vtBuy.size());
}

// dump 140342120
bool CItemSellPrice::IsBuyItem(WORD wItemType)
{
	if (this->m_bBuyEnable == false)
	{
		return false;
	}

	for (std::vector<ITEM_BUY_PRICE>::iterator It = this->m_vtBuy.begin(); It != this->m_vtBuy.end(); It++)
	{
		if (It->wItemType == wItemType)
		{
			return true;
		}
	}

	return false;
}

// dump 1406BD910: the excellent options of the item as the ExcCode of the file ("0;1;5;" from m_NewOption bit 0x20 = 0 ..
// 0x01 = 5, then the extra options of the socket bytes 0..2)
static std::string GetItemExcCode(CItem * lpItem)
{
	std::string strCode;
	char szBuf[16];

	for (int i = 0; i < 6; i++)
	{
		if ((lpItem->m_NewOption & (0x20 >> i)) != 0)
		{
			sprintf(szBuf, "%d;", i);
			strCode += szBuf;
		}
	}

	for (int i = 0; i < 3; i++)
	{
		if (lpItem->m_SocketOption[i] != 0xFF)
		{
			sprintf(szBuf, "%d;", lpItem->m_SocketOption[i]);
			strCode += szBuf;
		}
	}

	return strCode;
}

// dump 140636EA0: tier of the set option (1, 2, 16 = III, 32 = IV), -1 for a non set item
static int GetItemSetTier(CItem * lpItem)
{
	switch (lpItem->IsSetItem())
	{
		case 1:		return 1;
		case 2:		return 2;
		case 16:	return 3;
		case 32:	return 4;
	}

	return -1;
}

// dump 1403417D0 (CGSellRequestRecv without CustomSellCMD): the first matching ItemSell item gives its coin instead of the zen of the
// sale; with SellOptionSpec the excellent options must be the ExcCode list (ExcOption 1) and the set item the SetTier, else ExcOption
// is the minimum count of options and SetOption asks for a set item
bool CItemSellPrice::SellItem(int aIndex, WORD wItemType, BYTE btLevel, int iDurability, CItem * lpItem)
{
	if (this->m_bSellEnable == false)
	{
		return false;
	}

	LPOBJ lpObj = &gObj[aIndex];

	for (std::vector<ITEM_SELL_PRICE>::iterator It = this->m_vtSell.begin(); It != this->m_vtSell.end(); It++)
	{
		if (It->wItemType != wItemType || (It->sLevel != btLevel && It->sLevel != -1))
		{
			continue;
		}

		if (this->m_bSellOptionSpec == true)
		{
			if (It->btExcOption == 1 && It->strExcCode != GetItemExcCode(lpItem))
			{
				continue;
			}

			if (It->btSetOption != 0 && It->btSetTier != GetItemSetTier(lpItem))
			{
				continue;
			}
		}

		else if ((It->btExcOption != 0 && It->btExcOption > GetItemExcellentOptionCount(lpItem)) || (It->btSetOption != 0 && lpItem->IsSetItem() == 0))
		{
			continue;
		}

		if (It->btSocketCount != 0 && GetItemSocketSlotCount(lpItem) < It->btSocketCount)
		{
			continue;
		}

		int iPrice = It->iCoinValue;

		if (IsOverlapItem(wItemType) != 0 && It->bPriceMode == false)
		{
			iPrice *= iDurability;
		}

		switch (It->btCoinType)
		{
			case ITEM_PRICE_COIN_WCOIN:
			case ITEM_PRICE_COIN_GOBLINPOINT:
				cManager.CoinAdd(aIndex, It->btCoinType, iPrice, "CItemSellPrice::SellItem", 0);
				break;

			case ITEM_PRICE_COIN_ZEN:
				lpObj->m_PlayerData->Money = ((__int64)lpObj->m_PlayerData->Money + iPrice < 2000000000) ? lpObj->m_PlayerData->Money + iPrice : 2000000000;
				GSProtocol.GCMoneySend(aIndex, lpObj->m_PlayerData->Money);
				break;

			case ITEM_PRICE_COIN_RUUD:
				lpObj->m_PlayerData->Ruud = ((__int64)lpObj->m_PlayerData->Ruud + iPrice <= 2000000000) ? lpObj->m_PlayerData->Ruud + iPrice : 2000000000;
				GSProtocol.GCSendRuud(aIndex, lpObj->m_PlayerData->Ruud, iPrice, true);
				break;

			case ITEM_PRICE_COIN_CONTRIBUTION:
				lpObj->m_PlayerData->m_ContributePoint += iPrice;
				g_GensSystem.GDReqSaveContributePoint(lpObj);
				break;

			default:	// the dump goes on with the next item
				continue;
		}

		MsgOutput(aIndex, Lang.GetText(gObj[aIndex].m_iLangID,792), iPrice, cManager.GetCoinName(It->btCoinType));
		return true;
	}

	return false;
}

// dump 140341AC0 (CGBuyRequestRecv): the shop item is bought for the coin of ItemBuy, at a random level between ItemMinLevel and
// ItemMaxLevel, created by the DataServer straight to the inventory (ItemSerialCreateRecv 222)
int CItemSellPrice::BuyItem(int aIndex, WORD wItemType, CItem * lpItem)
{
	if (this->m_bBuyEnable == false)
	{
		return 0;
	}

	LPOBJ lpObj = &gObj[aIndex];
	std::vector<ITEM_BUY_PRICE>::iterator It;

	for (It = this->m_vtBuy.begin(); It != this->m_vtBuy.end(); It++)
	{
		if (It->wItemType == wItemType)
		{
			break;
		}
	}

	if (It == this->m_vtBuy.end())
	{
		return 0;
	}

	int iPrice = It->iCoinValue;

	if (IsOverlapItem(wItemType) != 0 && It->bPriceMode == false)
	{
		iPrice = (int)((float)iPrice * lpItem->m_Durability);
	}

	bool bEnough = true;

	switch (It->btCoinType)
	{
		case ITEM_PRICE_COIN_WCOIN:
		case ITEM_PRICE_COIN_GOBLINPOINT:
			bEnough = cManager.CoinCheck(aIndex, It->btCoinType, iPrice, false);
			break;
		case ITEM_PRICE_COIN_ZEN:			bEnough = lpObj->m_PlayerData->Money >= iPrice;	break;
		case ITEM_PRICE_COIN_RUUD:			bEnough = lpObj->m_PlayerData->Ruud >= iPrice;	break;
		case ITEM_PRICE_COIN_CONTRIBUTION:	bEnough = lpObj->m_PlayerData->m_ContributePoint >= iPrice;	break;
		default:
			return 0;
	}

	if (bEnough == false)
	{
		MsgOutput(aIndex, Lang.GetText(gObj[aIndex].m_iLangID,701), iPrice, cManager.GetCoinName(It->btCoinType));
		return 2;
	}

	int iLevel = (It->wMaxLevel > It->wMinLevel) ? It->wMinLevel + rand() % (It->wMaxLevel - It->wMinLevel + 1) : It->wMinLevel;
	LPITEM_ATTRIBUTE lpAttr = GetItemAttr(wItemType);

	if (lpAttr == NULL)
	{
		return 2;
	}

	if (CheckInventoryEmptySpace(lpObj, lpAttr->Height, lpAttr->Width) == FALSE)
	{
		return 2;
	}

	ItemCreate(aIndex, 222, 0, 0, wItemType, iLevel, (BYTE)lpItem->m_Durability, lpItem->m_Option1, lpItem->m_Option2, lpItem->m_Option3, aIndex,
		lpItem->m_NewOption, lpItem->m_SetOption, 0, lpItem->m_SocketOption, lpItem->m_BonusSocketOption);

	switch (It->btCoinType)
	{
		case ITEM_PRICE_COIN_WCOIN:
		case ITEM_PRICE_COIN_GOBLINPOINT:
			cManager.CoinCharge(aIndex, It->btCoinType, iPrice, "CItemSellPrice::BuyItem", 0);
			break;

		case ITEM_PRICE_COIN_ZEN:
			lpObj->m_PlayerData->Money -= iPrice;
			GSProtocol.GCMoneySend(aIndex, lpObj->m_PlayerData->Money);
			break;

		case ITEM_PRICE_COIN_RUUD:
			lpObj->m_PlayerData->Ruud -= iPrice;
			GSProtocol.GCSendRuud(aIndex, lpObj->m_PlayerData->Ruud, 0, false);
			break;

		default:
			lpObj->m_PlayerData->m_ContributePoint -= iPrice;
			g_GensSystem.GDReqSaveContributePoint(lpObj);
			break;
	}

	g_Log.Add("[%s][%s] Shop buy", lpObj->AccountID, lpObj->Name);
	return 1;
}

// dump 140341F20 (CustomSellCMD, ManagementProc 538): every inventory item of the ItemSell list (type and level only) is sold for its
// coin (the CoinMng add takes WCoin / Goblin Point only), Lang 638 with the coin name 646 + CoinType
bool CItemSellPrice::SellItemCommand(int aIndex)
{
	if (this->m_bSellEnable == false)
	{
		return false;
	}

	LPOBJ lpObj = &gObj[aIndex];
	lpObj->ChaosLock = TRUE;

	for (int i = INVETORY_WEAR_SIZE; i < INVENTORY_SIZE - 1; i++)
	{
		CItem * lpItem = &lpObj->pInventory[i];

		for (std::vector<ITEM_SELL_PRICE>::iterator It = this->m_vtSell.begin(); It != this->m_vtSell.end(); It++)
		{
			if (It->wItemType != lpItem->m_Type || (It->sLevel != lpItem->m_Level && It->sLevel != -1))
			{
				continue;
			}

			int iPrice = It->iCoinValue;

			if (IsOverlapItem(It->wItemType) != 0 && It->bPriceMode == false)
			{
				iPrice = (int)((float)iPrice * lpItem->m_Durability);
			}

			cManager.CoinAdd(aIndex, It->btCoinType, iPrice, "CItemSellPrice::SellItemCommand", 0);
			MsgOutput(aIndex, Lang.GetText(gObj[aIndex].m_iLangID,638), lpItem->GetName(), iPrice, Lang.GetText(gObj[aIndex].m_iLangID,646 + It->btCoinType));
			gObjInventoryDeleteItem(aIndex, i);
			GSProtocol.GCInventoryItemDeleteSend(aIndex, i, 1);
			break;
		}
	}

	lpObj->ChaosLock = FALSE;
	return true;
}
