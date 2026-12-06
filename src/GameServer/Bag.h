//////////////////////////////////////////////////////////////////////
// Bag.h
#ifndef BAG_H
#define BAG_H

#pragma once

#include "zzzitem.h"

#define MAX_BAG_ITEM_EXC		9
#define MAX_BAG_ITEM_SOCKET		5
#define MAX_BAG_ITEM_OPTSLOT	3
#define BAG_MAX_RESET			0x7FFFFFFF

// S22 DropSection UseMode
enum BAG_SECTION_USE_MODE
{
	BAG_SECTION_USE_ALL = -1,
	BAG_SECTION_USE_SOLO = 0,
	BAG_SECTION_USE_PARTY = 1,
};

// S22 Drop Type
enum BAG_DROP_TYPE
{
	BAG_DROP_TYPE_RANDOM = 0,	// Count random items
	BAG_DROP_TYPE_ALL = 1,		// every item of the section
};

struct BAG_ITEM
{
	BYTE btItemType;
	WORD wItemIndex;
	BYTE btItemMinLevel;
	BYTE btItemMaxLevel;
	BYTE btItemDur;
	char btIsSkill;
	char btIsLuck;
	char btIsOption;
	char btIsExItem;
	char btIsSetItem;
	char btIsSocketItem;
	char btIsElementalItem;
	BYTE btMuunEvolutionItemType;
	WORD wMuunEvolutionItemIndex;
	DWORD dwDuration;
	int iExc[MAX_BAG_ITEM_EXC];	// S22 Exc="a;b;c..." tokens (BagItem:GetExc), -1 unused
	int iSocketOption[MAX_BAG_ITEM_SOCKET];	// S22 BagItem:GetSocket, -1 unused
	int iOptSlot[MAX_BAG_ITEM_OPTSLOT];	// S22 OptSlotInfo="min;max" (mastery pentagrams)
	int iErrtelRank;	// S22 ErrtelRank, 1..5
	int iMinMoney;	// S22 MinMoney / MaxMoney of the item 14,15: that Zen goes to the player
	int iMaxMoney;
};

struct BAG_SECTION_ITEMS
{
	BYTE btSectionID;	
	BYTE btItemDropCount;
	BYTE btDropType;	// S22 BAG_DROP_TYPE
	int iNextItem;	// BAG_DROP_TYPE_ALL position (the section is copied per use)
	DWORD dwSectionUseRate;
	std::vector<BAG_ITEM> m_vtItems;
};

struct BAG_SECTION_DROP
{
	WORD wUseSectionMinLevel;
	WORD wUseSectionMaxLevel;
	int iUseSectionMinReset;	// S22 PlayerMinReset
	int iUseSectionMaxReset;	// S22 PlayerMaxReset, MAX = ResetSystem.xml MaxResets
	int iUseMode;	// S22 DropSection UseMode (BAG_SECTION_USE_MODE)
	int iDropSection;	// S22 DropSection number
	BYTE btUseSectionAllowedClass[MAX_TYPE_PLAYER];
	BYTE btUseSectionAllowedMapNum;
	DWORD dwDropAllowRate;	// dump DropAllow +0x24 (entry 0x38 bytes), the weight CBag::GetDropSection 1402ECE18 draws it by: the sum of
							// the Drop Rates divided by the Drop count (ItemBags description; the loader is virtualized)
	std::map<int, BAG_SECTION_ITEMS> m_mapSectionItems;
};

struct BAG_DATA
{
	bool m_bLoadBag;
	char szBagName[255];
	DWORD dwItemDropRate;
	DWORD dwRandomSetItemDropRate;
	DWORD dwDropMoney;
	int iBagUseEffect;
	DWORD dwBagUseRate;
	bool bAddCoinEnable;
	BYTE btAddCoinType;
	DWORD dwAddCoinValue;
	bool bSummonBookEnable;
	DWORD dwSummonBookDropRate;
	BYTE btSummonBookItemType;
	WORD wSummonBookItemIndex;
	// S22 BagConfig
	DWORD dwSetItemCount;
	bool bMasterySetItemInclude;	// dump +292
	bool bPentagramForBeginnersDrop;	// dump 1402EDB30
	DWORD dwPartyDropRate;	// n/10000, CBagManager::SearchAndUseBag
	bool bPartyOneDropOnly;
	BYTE btPartyShareType;
	int iBagUseType;	// 0 ground, 1 inventory, 2 Gremory Case (BAG_EVENT only)
	int iGCStorageType;
	int iGCRewardType;
	// S22 AddCoin / Ruud ranges
	int iAddCoinMinLevel;
	int iAddCoinMaxLevel;
	int iAddCoinMinReset;
	int iAddCoinMaxReset;
	DWORD dwRuudGainRate;	// n/10000
	DWORD dwRuudMinValue;
	DWORD dwRuudMaxValue;
	int iRuudMinLevel;
	int iRuudMaxLevel;
	int iRuudMinReset;
	int iRuudMaxReset;
	int iDropSectionCount;	// S22 DropSection count, every section drops on its own
	// S22 <VipOtherDrop> (dump bag +392..+404, loader 1402EA860 virtualized: emulated), used by CCommonBag::UseBag 140373720
	bool bVipOtherDropEnable;	// +392 Enable
	short sVipOtherDropMinVipLevel;	// +394 PlayerMinVipLevel through CVipSystem::GetVipLevel (-1 any player)
	BYTE btVipOtherDropCoinType;	// +396 CoinType (CoinMng: 0 WCoin, 1 Goblin Point)
	int iVipOtherDropCoinValue;	// +400 CoinValue, added after a drop
	BYTE btVipOtherDropItemCount;	// +404 ItemCount, more items in every section
	std::vector<BAG_SECTION_DROP> m_vtSectionDrop;
};

struct BAG_GREMORY_INFO	// BagUseType 2: the reward goes to the Gremory Case
{
	BYTE btStorageType;
	BYTE btRewardSource;
	int iExpireDays;
};

extern const char * szFileClassName[];
void BagReadTokens(const char * szValue, int * lpValues, int iCount);	// "a;b;c" -> values, -1 unused

class CBag
{
public:
	CBag();
	virtual ~CBag();

	void InitBag();

	bool LoadBag(const char* lpFileName);
	virtual bool IsBag(int aIndex, int iParam1, int iParam2) = 0;
	virtual bool UseBag(int aIndex, int iParam, int iPartyCount = 0) = 0;	// iPartyCount: members of a party drop (0 alone)
	virtual bool UseBag_GremoryCase(int aIndex, int iParam, BYTE btStorageType, BYTE btRewardSource, int iExpireDays) = 0;
	virtual bool CheckCondition(int aIndex, int iParam1, int iParam2) = 0;
	virtual void SetBagInfo(int iParam1, int iParam2) = 0;

	int GetDropSection(int aIndex, int iSection, int iPartyCount, BAG_SECTION_DROP &pRetDrop);	// iSection -1: any
	int DropBagPreItems(int aIndex, BYTE btX, BYTE btY, int iPartyCount, BAG_GREMORY_INFO * lpGremory);	// 1 set item, 2 Zen
	int DropBagSections(int aIndex, int iMonsterIndex, int iPartyCount, BAG_GREMORY_INFO * lpGremory, bool bVipOtherDrop = false, bool bCommonBag = false);	// bCommonBag: Lang 539 per section, UseMode, stop on a failed create
	bool IsDropSectionUseMode(int iSection, int iPartyCount);	// UseMode of the DropSection against a party drop
	bool IsVipOtherDrop(int aIndex);	// <VipOtherDrop> enabled and the VIP level of the player reaches PlayerMinVipLevel	// items dropped
	bool DropBagItem(int aIndex, int iMonsterIndex, BAG_ITEM & Item, BYTE btX, BYTE btY, bool bMulti, BAG_GREMORY_INFO * lpGremory);
	int GetPartyShare(int iPartyCount, int iValue);
	int GetItemsSection(BAG_SECTION_DROP & pDropSec, BAG_SECTION_ITEMS &pRetItems);
	int GetItem(BAG_SECTION_ITEMS &pItemsSec, BAG_ITEM & pRetItem);
	int GetReadyItemToUse(int aIndex, bool bZenAllowed, CItem & pItem, time_t & DurationItem);	// dump 1402ED240: 0 nothing, 1 pItem, 2 the Zen went to the player
	static int GetItemLevel(int MinLevel, int MaxLevel);
	void MakeBagEffectUse(int aIndex, int MonsterIndex);
	void AddCoin(int aIndex, int iPartyCount = 0);
	void AddRuud(int aIndex, int iPartyCount = 0);
	void DropSummonItem(int aIndex);

	int IsBagUseEffect() { return this->m_BagData.iBagUseEffect; }
	void SetInventoryBag(bool bInventoryBag) { this->m_bInventoryBag = bInventoryBag; }
	bool IsInventoryBag() { return this->m_bInventoryBag; }
	DWORD GetPartyDropRate() { return this->m_BagData.dwPartyDropRate; }
	bool IsPartyOneDropOnly() { return this->m_BagData.bPartyOneDropOnly; }

protected:
	BAG_DATA m_BagData;
	bool m_bDropUnderUser;	// set by CMonsterBag::UseBag with Common.ini [Custom] DropMonsterBagUnderChar
	bool m_bInventoryBag;	// S22 BAG_INVENTORY: reward goes to the inventory (Lua InventoryBagItemCreate)
};

#endif

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

