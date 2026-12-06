//////////////////////////////////////////////////////////////////////
// RuudStore.h
// Ruud store (NPC 725): RuudShop.xml items per class, paid with Ruud.
// Dump: CRuudStore (off_141E7CBC8), loader 14053FD10, item convert 140541290, NpcTalk 140540660, CGReqBuyItem 140540930 (D0:F0),
// item create answer (DS map 217) in DataServerProtocolCore.
#ifndef RUUDSTORE_H
#define RUUDSTORE_H

#pragma once

#include <map>
#include "prodef.h"
#include "zzzitem.h"

#define RUUDSTORE_NPC				725
#define RUUDSTORE_MAX_EXC			9
#define RUUDSTORE_ITEM_CREATE_MAP	217	// ItemSerialCreateSend map number of the bought item
#define RUUDSTORE_SHOP_TYPE			23	// C2 31 btType
#define RUUDSTORE_TALK_RESULT		0x35

struct PMSG_RUUDSTORE_TALK	// C3 30, 13 bytes: the NPC opens the Ruud shop
{
	PBMSG_HEAD h;
	BYTE btResult;	// 3: RUUDSTORE_TALK_RESULT
	BYTE btReserved[9];	// 4
};

struct PMSG_REQ_RUUDSTORE_BUY	// C1 D0:F0
{
	PBMSG_HEAD2 h;
	BYTE btIndex;	// 4 - RuudShop.xml item order
};

struct PMSG_RUUDSTORE_BUY	// C1 D0:F0, 21 bytes
{
	PBMSG_HEAD2 h;
	BYTE btResult;	// 4 - 0 ok, FF fail, FE time out, FD no item, FC no ruud, FB no space, FA bad price, F8 muun
	BYTE btPos;	// 5
	BYTE ItemInfo[MAX_ITEM_INFO];	// 6
};

struct RUUDSTORE_ITEM	// 36 bytes in the dump
{
	BYTE btClass;	// 0xFF any
	int iItemNum;
	BYTE btLevel;
	char btSkill;	// -1 random
	char btLuck;	// -1 random
	char btOption;	// -1 random
	BYTE btDurability;
	int iExc[RUUDSTORE_MAX_EXC];
	BYTE btSetItem;
	BYTE btSocketCount;
	BYTE btElement;
	int iDuration;	// minutes
	int iPrice;
};

struct OBJECTSTRUCT;

class CRuudStore
{
public:
	CRuudStore();
	virtual ~CRuudStore();

	void Load(LPSTR szFile);
	bool NpcTalk(OBJECTSTRUCT * lpNpc, OBJECTSTRUCT * lpObj);
	void CGReqBuyItem(PMSG_REQ_RUUDSTORE_BUY * lpMsg, int aIndex);
	// DataServer item create answer (map RUUDSTORE_ITEM_CREATE_MAP)
	void ItemCreateResult(int aIndex, CItem * lpItem, time_t lDuration);

	bool IsEnable() { return this->m_bEnable; }

private:
	void MakeItem(RUUDSTORE_ITEM * lpData, CItem * lpItem);
	void SendResult(int aIndex, BYTE btResult, BYTE btPos, CItem * lpItem);

	bool m_bEnable;
	int m_iShopTime;
	std::map<int, RUUDSTORE_ITEM> m_mapItem;
	std::map<int, int> m_mapPendingPrice;	// aIndex -> Ruud paid for the item the DataServer is creating
};

extern CRuudStore g_RuudStore;

#endif
