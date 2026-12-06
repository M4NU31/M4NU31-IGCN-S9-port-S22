//////////////////////////////////////////////////////////////////////
// MiracleBoxShop.h
// Moss Merchant (NPC 492): MiracleBoxShop.xml sections paid with zen or items, a weighted reward per section.
// Dump: CMiracleBoxShop (vftable at off_141E7B380), loader 14052DC20, NPC talk 14052EA90, CGReqGetItem 14052ED70,
// item create answer (DS map 213) in DataServerProtocolCore.
#ifndef MIRACLEBOXSHOP_H
#define MIRACLEBOXSHOP_H

#pragma once

#include <map>
#include <string>
#include <vector>
#include "prodef.h"
#include "zzzitem.h"

#define MIRACLEBOX_MAX_SECTION		25
#define MIRACLEBOX_MAX_INPUT		3
#define MIRACLEBOX_MAX_EXC			9
#define MIRACLEBOX_NPC				492
#define MIRACLEBOX_ITEM_CREATE_MAP	213	// ItemSerialCreateSend map number of the reward
#define MIRACLEBOX_IFSTATE_TYPE		12
#define MIRACLEBOX_USE_DELAY		500	// ms between two draws

struct PMSG_MIRACLEBOX_LIST	// 0x70/0x11, also the failure answer of a draw (btCount 0)
{
	PBMSG_HEAD2 h;
	BYTE btCount;
	BYTE btActive[MIRACLEBOX_MAX_SECTION];
};

struct PMSG_REQ_MIRACLEBOX_GET	// 0x70/0x10
{
	PBMSG_HEAD2 h;
	BYTE btSection;
};

struct PMSG_MIRACLEBOX_ITEM	// 0x70/0x12, the reward put in the inventory
{
	PBMSG_HEAD2 h;
	BYTE ItemInfo[MAX_ITEM_INFO];
};

struct MIRACLEBOX_RATE
{
	int iSkillRate;	// n/1000000
	int iLuckRate;
	int iOptionRate;
	int iExcRate;
};

struct MIRACLEBOX_REWARD
{
	int iItemNum;
	BYTE btMinLevel;
	BYTE btMaxLevel;
	BYTE btDurability;
	BYTE btSkill;
	BYTE btLuck;
	BYTE btOption;
	int iExc[MIRACLEBOX_MAX_EXC];	// Exc="..." tokens, -1 unused
	BYTE btSetItem;
	BYTE btSocketCount;
	char btElement;	// 0 none, 1..5, -1 random
	int iRate;
};

struct MIRACLEBOX_SECTION
{
	MIRACLEBOX_SECTION() { this->Clear(); }

	void Clear()
	{
		this->iID = -1;
		this->bActive = false;
		this->strName.clear();

		for (int i = 0; i < MIRACLEBOX_MAX_INPUT; i++)
		{
			this->iItemCat[i] = -1;
			this->iItemIndex[i] = -1;
			this->iCost[i] = 0;
			this->iWCoinCost[i] = 0;
			this->iGoblinPointCost[i] = 0;
		}

		this->vtReward.clear();
	}

	int iID;
	bool bActive;
	std::string strName;
	int iItemCat[MIRACLEBOX_MAX_INPUT];	// -1: the Cost is zen
	int iItemIndex[MIRACLEBOX_MAX_INPUT];
	int iCost[MIRACLEBOX_MAX_INPUT];	// zen or item count
	int iWCoinCost[MIRACLEBOX_MAX_INPUT];
	int iGoblinPointCost[MIRACLEBOX_MAX_INPUT];
	std::vector<MIRACLEBOX_REWARD> vtReward;
};

#pragma pack (1)
struct SDHP_REQ_MOSSLOTTERY_LOG	// C1 C1 to the DataServer, 48 bytes (dump 14052FCE0, DataServer 140029550 IGC_MossLottery_Log)
{
	PBMSG_HEAD h;
	BYTE btPad;
	int iCharacterId;	// 4
	int iSection;	// 8
	BYTE btItemType;	// 12
	BYTE btPad2;
	WORD wItemIndex;	// 14
	BYTE btDurability;	// 16
	BYTE btSkill;	// 17
	BYTE btLuck;	// 18
	BYTE btOption;	// 19
	BYTE btExcOption[20];	// 20 - 1 per excellent option (ItemIsBufExOption)
	BYTE btSetOption;	// 40
	BYTE btSocketOption[5];	// 41
	BYTE btMainAttribute;	// 46
	BYTE btPad3;
};
#pragma pack ()

class CMiracleBoxShop
{
public:
	CMiracleBoxShop();
	virtual ~CMiracleBoxShop();

	void Load(const char * lpszFileName);
	bool IsEnabled() { return this->m_bEnable; }

	// NPC talk: section list, interface state
	void NpcTalk(int aIndex, int iNpcIndex);
	// 0x70/0x10
	void CGReqGetItem(PMSG_REQ_MIRACLEBOX_GET * lpMsg, int aIndex);
	// DataServer item create answer (map MIRACLEBOX_ITEM_CREATE_MAP, dump ItemSerialCreateRecv 1403BD900)
	void ItemCreateResult(int aIndex, CItem & Item, time_t lDuration, int iSection);
	void GDReqItemLog(int aIndex, int iSection, CItem * lpItem);	// dump 14052FCE0

private:
	void SendFail(int aIndex);
	bool PayCost(int aIndex, MIRACLEBOX_SECTION & Section);
	const MIRACLEBOX_REWARD * DrawReward(MIRACLEBOX_SECTION & Section);

	bool m_bEnable;
	MIRACLEBOX_RATE m_Rate[MIRACLEBOX_MAX_SECTION];
	MIRACLEBOX_SECTION m_Section[MIRACLEBOX_MAX_SECTION];
	std::map<int, std::string> m_mapNotifyItem;	// RewardNotificationItems
	std::map<int, DWORD> m_mapLastUse;	// aIndex -> last draw tick
};

extern CMiracleBoxShop g_MiracleBoxShop;

#endif
