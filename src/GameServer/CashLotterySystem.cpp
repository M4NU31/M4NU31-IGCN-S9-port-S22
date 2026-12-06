//////////////////////////////////////////////////////////////////////
// CashLotterySystem.cpp
// CashItemPeriodSystem.cpp: implementation of the CCashLotterySystem class.
// GS-N	1.00.18	JPN	0x00593630	-	Completed
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "ItemOptionTypeMng.h"
#include "CashLotterySystem.h"
#include "LargeRand.h"
#include "user.h"
#include "TLog.h"
#include "configread.h"
#include "ItemDropControl.h"
#include "SetItemOption.h"
#include "ItemSocketOptionSystem.h"
#include "PentagramSystem.h"
#include "PentagramMixSystem.h"
#include "WingCoreSystem.h"

CChaosCardManager g_ChaosCardManager;


CCashLotterySystem::CCashLotterySystem()
{
	return;
}

CCashLotterySystem::~CCashLotterySystem()
{
	return;
}

void CCashLotterySystem::Initialize()
{
	for ( int i=0;i<MAX_LOTTERY_ITEM_CATEGORY;i++)
	{
		this->LotteryItemListCount[i] = 0;
		this->LotteryItemOptionRate[i].iSkillOptionRate = 0;
		this->LotteryItemOptionRate[i].iLuckOptionRate = 0;
		this->LotteryItemOptionRate[i].iAddOptionRate = 0;
		this->LotteryItemOptionRate[i].iExOptionRate =0 ;
	}

	for (int i=0;i<MAX_LOTTERY_ITEM_CATEGORY;i++)
	{
		for ( int j=0;j<MAX_LOTTERY_ITEM_COUNT;j++)
		{
			this->LotteryItemList[i][j].btItemType = -1;
			this->LotteryItemList[i][j].wItemIndex = -1;
			this->LotteryItemList[i][j].btItemLevelMin = -1;
			this->LotteryItemList[i][j].btItemLevelMax = -1;
			this->LotteryItemList[i][j].btSkillOption = -1;
			this->LotteryItemList[i][j].btLuckOption = -1;
			this->LotteryItemList[i][j].btAddOption = -1;
			this->LotteryItemList[i][j].btExOption = -1;
			this->LotteryItemList[i][j].wDurability = 0;
			this->LotteryItemList[i][j].btSetItem = 0;
			this->LotteryItemList[i][j].iSocketCount = 0;
			this->LotteryItemList[i][j].iElementalItem = 0;

			for (int n = 0; n < MAX_LOTTERY_ITEM_EXC; n++)
			{
				this->LotteryItemList[i][j].iExc[n] = -1;
			}
		}
	}

	this->CategoryRandomPool.InitPool();
	this->AddOptionRandomPool.InitPool();
	this->ExOptionRandomPool.InitPool();
	this->iItemMaxHeight = 0;
	this->iItemMaxWidth = 0;
}


void CCashLotterySystem::Load(LPSTR pchFilename)
{
	this->Initialize();

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(pchFilename);

	if ( res.status != pugi::status_ok )
	{
		g_Log.MsgBox("[Loterry System] Lottery Item List load failed. [%s] [%s]", pchFilename, res.description());
		return;
	}

	int iCategory = 0;
	int iDropRate = 0;
	int iSkillOptionRate = 0;
	int iLuckOptionRate = 0;
	int iAddOptionRate = 0;
	int iExOptionRate = 0;
	int iItemAddOption = 0;
	int iItemAddOptionRate = 0;
	int iItemExOption = 0;
	int iItemExOptionRate = 0;
	int iItemType = 0;
	int iItemIndex = 0;
	int iItemLevelMin = 0;
	int iItemLevelMax = 0;
	int iSkillOption = 0;
	int iLuckOption = 0;
	int iAddOption = 0;
	int iExOption = 0;
	
	pugi::xml_node main = file.child("ChaosCard");
	pugi::xml_node general = main.child("GeneralRateSettings");

	for (pugi::xml_node section = general.child("Section"); section; section = section.next_sibling())
	{
		iCategory = section.attribute("ID").as_int();
		iDropRate = section.attribute("DropRate").as_int();
		iSkillOptionRate = section.attribute("SkillRate").as_int();
		iLuckOptionRate = section.attribute("LuckRate").as_int();
		iAddOptionRate = section.attribute("OptionRate").as_int();
		iExOptionRate = section.attribute("ExcRate").as_int();

		this->SetitemDropRate(iCategory, iDropRate, iSkillOptionRate, iLuckOptionRate, iAddOptionRate, iExOptionRate);
	}

	pugi::xml_node option_settings = main.child("OptionDrawSettings");

	for (pugi::xml_node option = option_settings.child("Option"); option; option = option.next_sibling())
	{
		iItemAddOption = option.attribute("Level").as_int();
		iItemAddOptionRate = option.attribute("SuccessRate").as_int();

		this->AddOptionRandomPool.AddValue(iItemAddOption, iItemAddOptionRate);
	}

	pugi::xml_node excoption_settings = main.child("ExcOptionDrawRate");

	for (pugi::xml_node option = excoption_settings.child("Option"); option; option = option.next_sibling())
	{
		iItemExOption = option.attribute("Type").as_int();
		iItemExOptionRate = option.attribute("SuccessRate").as_int();

		this->ExOptionRandomPool.AddValue(iItemExOption, iItemExOptionRate);
	}

	for (pugi::xml_node section = main.child("Section"); section; section = section.next_sibling())
	{
		iCategory = section.attribute("ID").as_int();

		for (pugi::xml_node item = section.child("Item"); item; item = item.next_sibling())
		{
			iItemType = item.attribute("Cat").as_int();
			iItemIndex = item.attribute("Index").as_int();
			iItemLevelMin = item.attribute("MinLevel").as_int();
			iItemLevelMax = item.attribute("MaxLevel").as_int();
			iSkillOption = item.attribute("Skill").as_int();
			iLuckOption = item.attribute("Luck").as_int();
			iAddOption = item.attribute("Option").as_int();
			// S22 (dump CCashLotterySystem::Load 14030ECE3..14030F2C3): Durability, Exc as up to 9 tokens split by ';',
			// SetItem, SocketCount, ElementalItem (all as_int(0))
			int iExc[MAX_LOTTERY_ITEM_EXC];
			char szExc[128] = { 0 };

			for (int n = 0; n < MAX_LOTTERY_ITEM_EXC; n++)
			{
				iExc[n] = -1;
			}

			strncpy(szExc, item.attribute("Exc").as_string("-1"), sizeof(szExc) - 1);

			int iTokenCount = 0;

			for (char * szToken = strtok(szExc, ";"); szToken != NULL && iTokenCount < MAX_LOTTERY_ITEM_EXC; szToken = strtok(NULL, ";"))
			{
				iExc[iTokenCount++] = (char)atoi(szToken);	// the dump keeps each token in a byte
			}

			iExOption = iExc[0];

			this->InsertItem(iCategory, iItemType, iItemIndex, iItemLevelMin, iItemLevelMax, iSkillOption, iLuckOption, iAddOption, iExOption,
				item.attribute("Durability").as_int(0), iExc, item.attribute("SetItem").as_int(0), item.attribute("SocketCount").as_int(0),
				item.attribute("ElementalItem").as_int(0));
		}
	}
}



void CCashLotterySystem::SetitemDropRate(int iCategory, int iDropRate, int iSkillOptionRate, int iLuckOptionRate, int iAddOptionRate, int iExOptionRate)
{
	this->CategoryRandomPool.AddValue(iCategory, iDropRate);

	this->LotteryItemOptionRate[iCategory].iSkillOptionRate = iSkillOptionRate;
	this->LotteryItemOptionRate[iCategory].iLuckOptionRate = iLuckOptionRate;
	this->LotteryItemOptionRate[iCategory].iAddOptionRate = iAddOptionRate;
	this->LotteryItemOptionRate[iCategory].iExOptionRate = iExOptionRate;
}



BOOL CCashLotterySystem::InsertItem(int iItemCategory, int iItemType, int iItemIndex, int iItemLevelMin, int iItemLevelMax, int iSkillOption, int iLuckOption, int iAddOption, int iExOption,
	int iDurability, const int * lpExc, int iSetItem, int iSocketCount, int iElementalItem)
{
	if (iItemCategory < 0 || iItemCategory > MAX_LOTTERY_ITEM_CATEGORY)
	{
		g_Log.MsgBox("Error - Max Category limit (20) reached");
		return FALSE;
	}

	int iItemCount = this->LotteryItemListCount[iItemCategory];

	if ( iItemCount < 0 || iItemCount >= MAX_LOTTERY_ITEM_COUNT )
	{
		g_Log.MsgBox("Error - Max Item limit (130) per category reached (Category: %d)", iItemCategory);
		return FALSE;
	}

	this->LotteryItemList[iItemCategory][iItemCount].btItemType = iItemType;
	this->LotteryItemList[iItemCategory][iItemCount].wItemIndex = iItemIndex;
	this->LotteryItemList[iItemCategory][iItemCount].btItemLevelMin = iItemLevelMin;
	this->LotteryItemList[iItemCategory][iItemCount].btItemLevelMax = iItemLevelMax;
	this->LotteryItemList[iItemCategory][iItemCount].btSkillOption = iSkillOption;
	this->LotteryItemList[iItemCategory][iItemCount].btLuckOption = iLuckOption;
	this->LotteryItemList[iItemCategory][iItemCount].btAddOption = iAddOption;
	this->LotteryItemList[iItemCategory][iItemCount].btExOption = iExOption;
	this->LotteryItemList[iItemCategory][iItemCount].wDurability = iDurability;
	this->LotteryItemList[iItemCategory][iItemCount].btSetItem = iSetItem;
	this->LotteryItemList[iItemCategory][iItemCount].iSocketCount = iSocketCount;
	this->LotteryItemList[iItemCategory][iItemCount].iElementalItem = iElementalItem;

	for (int n = 0; n < MAX_LOTTERY_ITEM_EXC; n++)
	{
		this->LotteryItemList[iItemCategory][iItemCount].iExc[n] = (lpExc != NULL) ? lpExc[n] : ((n == 0) ? iExOption : -1);
	}

	int iItemCode = 0;
	int iItemHeight = 0;
	int iItemWidth = 0;

	iItemCode = ITEMGET(iItemType, iItemIndex);
	iItemHeight = ItemAttribute[iItemCode].Height;
	iItemWidth = ItemAttribute[iItemCode].Width;

	if ( iItemWidth > this->iItemMaxWidth )
		this->iItemMaxWidth = iItemWidth;

	if ( iItemHeight > this->iItemMaxHeight )
		this->iItemMaxHeight = iItemHeight;

	this->LotteryItemListCount[iItemCategory]++;

	return TRUE;
}


// dump 14030F530: S22 lottery item. Category by DropRate weight, any item of it, level MinLevel..MaxLevel; Skill / Luck / Option
// with the rates of the category (n / 1000000, Option level from OptionDrawSettings, at most 7 with Common.ini Is28Option,
// 4 otherwise - 1404EBA30); earrings, graded wings, guardians, artifacts and legendary weapons take their options from the
// Exc tokens, the other items the excellent options (-4 / -5 = -2 / -3 after a roll on the ExcRate of the category);
// ancient set when SetItem, socket items SocketCount slots (-2: SocketSystem rates), pentagrams / errtels the element of
// ElementalItem (else random), Durability 0 = the item default
int CCashLotterySystem::GetItem(CItem *lpItem)
{
	if ( lpItem == NULL )
		return -1;

	int iItemCategory = this->CategoryRandomPool.GetRandomValue(eRANDOMPOOL_BY_WEIGHT);

	if ( iItemCategory < 0 || iItemCategory > MAX_LOTTERY_ITEM_CATEGORY )
		return -1;

	int iMaxItemCountInCategory = this->LotteryItemListCount[iItemCategory];

	if ( iMaxItemCountInCategory <= 0 || iMaxItemCountInCategory >= MAX_LOTTERY_ITEM_COUNT )
		return -1;

	int iItemSelectNumber = rand() % iMaxItemCountInCategory;
	LOTTERY_ITEMLIST * lpData = &this->LotteryItemList[iItemCategory][iItemSelectNumber];
	LOTTERY_ITEM_OPTION_RATE * lpRate = &this->LotteryItemOptionRate[iItemCategory];

	int iItemType = lpData->btItemType;
	int iItemIndex = lpData->wItemIndex;
	int iItemNumber = ItemGetNumberMake(iItemType, iItemIndex);
	int iItemLevel = lpData->btItemLevelMin + rand() % (lpData->btItemLevelMax - lpData->btItemLevelMin + 1);

	if ( iItemLevel > lpData->btItemLevelMax || iItemLevel < lpData->btItemLevelMin )
		iItemLevel = lpData->btItemLevelMin;

	int Option1 = 0;
	int Option2 = 0;
	BYTE btAddOption = 0;

	if ( lpData->btSkillOption == 1 && (int)(GetLargeRand() % 1000000) < lpRate->iSkillOptionRate )
		Option1 = 1;

	if ( lpData->btLuckOption == 1 && (int)(GetLargeRand() % 1000000) < lpRate->iLuckOptionRate )
		Option2 = 1;

	if ( lpData->btAddOption == 1 && (int)(GetLargeRand() % 1000000) < lpRate->iAddOptionRate )
		btAddOption = this->AddOptionRandomPool.GetRandomValue(eRANDOMPOOL_BY_WEIGHT);

	BYTE btNewOption = 0;
	BYTE btSetOption = 0;
	BYTE btSocketOption[MAX_SOCKET_OPTION];
	BYTE btMainAttribute = 0;
	BYTE btExtOption[MAX_ITEM_EXTOPTION];

	memset(btSocketOption, 0xFF, sizeof(btSocketOption));
	memset(btExtOption, 0xFF, sizeof(btExtOption));

	// 14030F7C9: earrings (1403D4770), graded wings (1404BD740), guardians (1404E29D0), artifacts (1402A29B0), legendary weapons (1400B37E0)
	if ( g_ItemDropControl.MakeBagSpecialOption(lpData->iExc, MAX_LOTTERY_ITEM_EXC, iItemNumber, btSocketOption, btExtOption, &btMainAttribute) == false )
	{
		int iExc[MAX_LOTTERY_ITEM_EXC];
		memcpy(iExc, lpData->iExc, sizeof(iExc));

		bool bMake = true;

		if ( iExc[0] == -4 || iExc[0] == -5 )	// 14030F8FD: the ExcRate of the category first, then as -2 / -3 (1404E1890)
		{
			bMake = (int)(GetLargeRand() % 1000000) < lpRate->iExOptionRate;
			iExc[0] = (iExc[0] == -4) ? -2 : -3;
		}

		if ( bMake == true )
		{
			btNewOption = g_ItemDropControl.MakeBagExcOption(iExc, MAX_LOTTERY_ITEM_EXC, iItemNumber, Option1, Option2, btSocketOption);
		}
	}

	BYTE btMaxAddOption = (g_ConfigRead.data.common.Is28Opt == true) ? 7 : 4;	// 1404EBA30

	if ( btAddOption > btMaxAddOption )
		btAddOption = btMaxAddOption;

	if ( lpData->btSetItem != 0 && gSetItemOption.IsSetItem(iItemNumber) != FALSE )	// 14030F818
	{
		btSetOption = gSetItemOption.GenSetOption(iItemNumber);
	}

	int iElement = (lpData->iElementalItem >= 1 && lpData->iElementalItem <= 5) ? lpData->iElementalItem : rand() % 5 + 1;
	int iIndex = iItemNumber % MAX_SUBTYPE_ITEMS;

	if ( g_SocketOptionSystem.IsEnableSocketItem(iItemNumber) == true )	// 14030FA01 (1404E4A00)
	{
		int iSocketCount = lpData->iSocketCount;

		if ( iSocketCount == -2 )
		{
			iSocketCount = g_SocketOptionSystem.GetMakeSocketSlotCount(iItemNumber);	// 1404E65C0
		}

		for ( int i = 0; i < iSocketCount && i < MAX_SOCKET_OPTION; i++ )	// 1..5: that many empty slots
		{
			btSocketOption[i] = 0xFE;
		}

		btMainAttribute = 0xFF;
	}
	else if ( g_PentagramSystem.IsKindPentagram(iItemNumber) == true )	// 14030FC14 (1405BC520): the slots by the PentagramOption rates
	{
		BYTE btEnableSlot[MAX_SOCKET_OPTION] = { 0, 0, 0, 0, 0 };

		g_PentagramSystem.GetMakePentagramSlotCountNKind(btEnableSlot, iItemNumber);	// 1405BE340

		for ( int i = 0; i < MAX_SOCKET_OPTION; i++ )
		{
			btSocketOption[i] = (btEnableSlot[i] == TRUE) ? 0xFE : 0xFF;
		}

		btMainAttribute = iElement | 0x10;
	}
	else if ( g_PentagramSystem.IsPentagramJewel(iItemNumber) == true )	// 14030FC97 (1405BC610): rank 1 option (1405BA630) with the item level
	{
		memset(btSocketOption, 0xFF, sizeof(btSocketOption));
		btSocketOption[0] = g_PentagramMixSystem.GetRandomJewelOption(iItemNumber, 1) | (iItemLevel << 4);
		btMainAttribute = iElement | 0x10;
	}
	else if ( iItemNumber >= ITEMGET(12,0) && iItemNumber < ITEMGET(13,0) && (iIndex == 144 || iIndex == 145 || iIndex == 148) )	// 14030FAE6 (1405BC740)
	{
		btMainAttribute = iElement | 0x10;
	}

	if ( g_WingCoreSystem.IsWingCoreItem(iItemNumber) == true && btExtOption[0] == 0xFF && btExtOption[1] == 0xFF )	// 14030FBC8 (1404BBA60)
	{
		g_WingCoreSystem.RollCoreOptions(btExtOption);
	}

	lpItem->Convert(iItemNumber, Option1, Option2, btAddOption, btNewOption, btSetOption, 0, btSocketOption, btMainAttribute, 0, CURRENT_DB_VERSION);
	lpItem->m_Level = iItemLevel;
	memcpy(lpItem->m_ExtOption, btExtOption, sizeof(lpItem->m_ExtOption));
	lpItem->m_Durability = (lpData->wDurability != 0) ? lpData->wDurability : ItemGetDurability(iItemNumber, lpItem->m_Level, btNewOption, lpItem->IsSetItem());	// 14030FD1B

	if ( !lpItem->IsItem() )
		return -1;

	BYTE ExOption[MAX_EXOPTION_SIZE];

	ItemIsBufExOption(ExOption, lpItem);

	g_Log.Add("[LotteryItem] Get Item Category:%d,Index:%d (Name:%s,Type:%d,Index:%d,Level:%d) Skill:%d,Luck:%d,AddOption:%d,ExOption(%d,%d,%d,%d,%d,%d) Set:%d Socket:(%d,%d,%d,%d,%d) Bonus:%d",
		iItemCategory, iItemSelectNumber, ItemAttribute[iItemNumber].Name, iItemType,
		iItemIndex, iItemLevel, Option1, Option2, btAddOption,
		ExOption[0], ExOption[1], ExOption[2], ExOption[3], ExOption[4], ExOption[5], btSetOption,
		btSocketOption[0], btSocketOption[1], btSocketOption[2], btSocketOption[3], btSocketOption[4], btMainAttribute);

	return iItemCategory;
}



//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////


CChaosCardManager::CChaosCardManager()
{
}

CChaosCardManager::~CChaosCardManager()
{
	this->Clear();
}

void CChaosCardManager::Clear()
{
	for (std::map<int, CHAOS_CARD_INFO>::iterator it = this->m_mapCard.begin(); it != this->m_mapCard.end(); it++)
	{
		delete it->second.lpLottery;
	}

	this->m_mapCard.clear();
}

void CChaosCardManager::Load(LPSTR szFile)
{
	this->Clear();

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("[ChaosCardManager] Chaos Card List load failed. [%s] [%s]", szFile, res.description());
		return;
	}

	for (pugi::xml_node card = file.child("ChaosCardManager").child("ChaosCard"); card; card = card.next_sibling())
	{
		int iItemCode = ITEMGET(card.attribute("ItemType").as_int(0), card.attribute("ItemIndex").as_int(0));

		if (this->m_mapCard.find(iItemCode) != this->m_mapCard.end())
		{
			g_Log.MsgBox("[ChaosCardManager] Chaos Card List Duplicate Entry Found [%s][%d]", szFile, iItemCode);
			continue;
		}

		char szCardFile[256];
		sprintf_s(szCardFile, sizeof(szCardFile), "\\ChaosCards\\%s", card.attribute("FileName").as_string(""));

		CHAOS_CARD_INFO Info;
		Info.szName = card.attribute("Name").as_string("");
		Info.lpLottery = new CCashLotterySystem;
		Info.lpLottery->Load(g_ConfigRead.GetPath(szCardFile));

		this->m_mapCard[iItemCode] = Info;
	}
}

CHAOS_CARD_INFO * CChaosCardManager::GetCard(int iItemCode)
{
	std::map<int, CHAOS_CARD_INFO>::iterator it = this->m_mapCard.find(iItemCode);
	return it == this->m_mapCard.end() ? NULL : &it->second;
}
