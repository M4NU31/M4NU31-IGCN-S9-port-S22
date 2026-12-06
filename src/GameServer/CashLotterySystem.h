//////////////////////////////////////////////////////////////////////
// CashLotterySystem.h
#ifndef CASHLOTTERYSYSTEM_H__
#define CASHLOTTERYSYSTEM_H__

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "TRandomPoolMgr.h"
#include "zzzitem.h"
#include <map>
#include <string>

#define MAX_LOTTERY_ITEM_CATEGORY	20
#define MAX_LOTTERY_ITEM_COUNT	130
#define MAX_LOTTERY_ITEM_EXC	9	// S22 Exc tokens (dump: 9 bytes at +0xB of the item record)

struct LOTTERY_ITEM_OPTION_RATE
{
	int iSkillOptionRate;	// 0
	int iLuckOptionRate;	// 4
	int iAddOptionRate;	// 8
	int iExOptionRate;	// C
};

struct LOTTERY_ITEMLIST
{
	WORD wItemIndex;	// 0
	BYTE btItemType;	// 2
	BYTE btItemLevelMin;	// 3
	BYTE btItemLevelMax;	// 4
	BYTE btSkillOption;	// 5
	BYTE btLuckOption;	// 6
	BYTE btAddOption;	// 7
	BYTE btExOption;	// 8 (first Exc token)
	// S22 ChaosCards\*.xml (dump item record of 0x20 bytes, CCashLotterySystem::InsertItem 14030F3D0)
	WORD wDurability;	// +6 Durability, 0 = ItemGetDurability
	int iExc[MAX_LOTTERY_ITEM_EXC];	// +0xB Exc tokens
	BYTE btSetItem;	// +0x14 SetItem
	int iSocketCount;	// +0x18 SocketCount
	int iElementalItem;	// +0x1C ElementalItem
};


class CCashLotterySystem
{

public:

	CCashLotterySystem();
	virtual ~CCashLotterySystem();

	void Initialize();
	void Load(LPSTR pchFilename);
	void SetitemDropRate(int iCategory, int iDropRate, int iSkillOptionRate, int iLuckOptionRate, int iAddOptionRate, int iExOptionRate);
	BOOL InsertItem(int iItemCategory, int iItemType, int iItemIndex,int iItemLevelMin, int iItemLevelMax, int iSkillOption, int iLuckOption, int iAddOption, int iExOption,
		int iDurability = 0, const int * lpExc = NULL, int iSetItem = 0, int iSocketCount = 0, int iElementalItem = 0);
	int GetItem(CItem* lpItem);

private:

	TRandomPoolMgr CategoryRandomPool;	// 4
	TRandomPoolMgr AddOptionRandomPool;	// 1C
	TRandomPoolMgr ExOptionRandomPool;	// 34
	int iItemMaxHeight;	// 4C
	int iItemMaxWidth;	// 50
	int LotteryItemListCount[MAX_LOTTERY_ITEM_CATEGORY];	// 54
	LOTTERY_ITEM_OPTION_RATE LotteryItemOptionRate[MAX_LOTTERY_ITEM_CATEGORY];	// A4
	LOTTERY_ITEMLIST LotteryItemList[MAX_LOTTERY_ITEM_CATEGORY][MAX_LOTTERY_ITEM_COUNT];	// 1E4
};

// Data\ChaosCardManager.xml: chaos card item -> lottery list of ChaosCards\<FileName> (dump 1402C70A0)
struct CHAOS_CARD_INFO
{
	std::string szName;
	CCashLotterySystem * lpLottery;
};

class CChaosCardManager
{
public:
	CChaosCardManager();
	virtual ~CChaosCardManager();

	void Load(LPSTR szFile);
	CHAOS_CARD_INFO * GetCard(int iItemCode);

private:
	void Clear();

	std::map<int, CHAOS_CARD_INFO> m_mapCard;
};

extern CChaosCardManager g_ChaosCardManager;

#endif

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

