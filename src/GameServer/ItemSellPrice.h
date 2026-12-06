//////////////////////////////////////////////////////////////////////
// ItemSellPrice.h
// S22 Plugins\ItemPriceSystem.xml (dump CItemSellPrice xmmword_1412D89E0, loader 140340EC0 virtualized: keys read with the
// pugixml calls of the emulated loader): items sold to the NPC shops for a coin instead of zen (ItemSell), shop items bought
// for a coin (ItemBuy), and CustomSellCMD that sells every listed item of the inventory (CItemSellPrice::SellItemCommand)
#ifndef ITEMSELLPRICE_H
#define ITEMSELLPRICE_H

#include "zzzitem.h"

#include <vector>
#include <string>

enum ITEM_PRICE_COIN_TYPE	// CoinType of ItemPriceSystem.xml, the coin names are Strings.xml TransferCMD
{
	ITEM_PRICE_COIN_WCOIN = 0,
	ITEM_PRICE_COIN_GOBLINPOINT = 1,
	ITEM_PRICE_COIN_ZEN = 2,
	ITEM_PRICE_COIN_RUUD = 3,
	ITEM_PRICE_COIN_CONTRIBUTION = 4,	// Gens contribution (not in the file comments, handled by the dump)
};

struct ITEM_SELL_PRICE	// ItemSell::Item, 56 bytes in the dump
{
	WORD wItemType;	// +0 Cat, +2 Index
	short sLevel;	// +4, -1 = any
	BYTE btCoinType;	// +6
	int iCoinValue;	// +8
	bool bPriceMode;	// +12: 0 multiplies the price by the durability of the overlap items
	BYTE btExcOption;	// +13: minimum excellent options, or 1 = the ExcCode list with SellOptionSpec
	BYTE btSetOption;	// +14
	std::string strExcCode;	// +16: "0;1;2;" as built from the item (dump 1406BD910)
	BYTE btSetTier;	// +48
	BYTE btSocketCount;	// +49: minimum socket slots
};

struct ITEM_BUY_PRICE	// ItemBuy::Item, 20 bytes in the dump
{
	WORD wItemType;	// +0 Cat, +2 Index
	WORD wMinLevel;	// +4
	WORD wMaxLevel;	// +6
	BYTE btCoinType;	// +8
	int iCoinValue;	// +12
	bool bPriceMode;	// +16
};

class CItemSellPrice
{
public:
	CItemSellPrice();
	virtual ~CItemSellPrice();

	void Load(LPSTR szFile);	// dump 140340EC0
	bool IsSellCommand() { return this->m_bSellCommand; }	// dump 140405460 (+51)
	bool IsBuyEnable() { return this->m_bBuyEnable; }	// dump 1405CA7C0 (+50)
	bool IsBuyItem(WORD wItemType);	// dump 140342120: the shop buy goes on without enough zen
	bool SellItem(int aIndex, WORD wItemType, BYTE btLevel, int iDurability, CItem * lpItem);	// dump CItemSellPrice::SellItem 1403417D0
	int BuyItem(int aIndex, WORD wItemType, CItem * lpItem);	// dump CItemSellPrice::BuyItem 140341AC0: 0 not listed, 1 bought, 2 failed
	bool SellItemCommand(int aIndex);	// dump CItemSellPrice::SellItemCommand 140341F20 (CustomSellCMD)

private:
	bool m_bSellEnable;	// +48 ItemSell Enable
	bool m_bSellOptionSpec;	// +49 ItemSell SellOptionSpec
	bool m_bBuyEnable;	// +50 ItemBuy Enable
	bool m_bSellCommand;	// +51: CustomSellCMD on (the NPC sale ignores ItemSell then). No native code and not the loader set it
	std::vector<ITEM_SELL_PRICE> m_vtSell;	// +0
	std::vector<ITEM_BUY_PRICE> m_vtBuy;	// +24
};

extern CItemSellPrice g_ItemSellPrice;

#endif
