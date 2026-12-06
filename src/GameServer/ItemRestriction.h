// ItemRestriction.h: S22 Data\ItemRestriction.ini (dump: read by CConfigread 140384570 into g_ConfigRead+13104..13120).
// The DataServer keeps a list of restricted items by account (table IGC_RestrictedItemInfo, serial + item code): after the
// inventory / warehouse load the GameServer asks for it (C3:A0, dump 1403CFD00) and the answer marks those items
// (CItem::m_bRestricted, dump CItem+315, dump 1403CFD90). With [General] Enable a restricted item can not be used for
// what its [Allow] key forbids (lang 846). Items made from a restricted one (seed sphere / wing core / errtel put in an item)
// pass the mark to the result and register it in the DataServer (C3:A1, dump 1403CFF10).
#ifndef ITEMRESTRICTION_H
#define ITEMRESTRICTION_H

#pragma once

#include "prodef.h"

class OBJECTSTRUCT;
typedef OBJECTSTRUCT * LPOBJ;
class CItem;

#define MAX_RESTRICTED_ITEM_LIST	500	// DataServer answer limit (DS dump 140028850)

enum EN_ITEM_RESTRICTION_STORAGE	// C3:A0 type
{
	ITEM_RESTRICTION_INVENTORY = 0,
	ITEM_RESTRICTION_WAREHOUSE = 1,
};

#pragma pack(push, 1)
struct SDHP_REQ_RESTRICTED_ITEM_LIST	// C1 C3:A0 GS -> DS (dump 1403CFD00)
{
	PBMSG_HEAD2 h;	// 0
	char AccountID[MAX_ACCOUNT_LEN + 1];	// 4
	BYTE btPad;	// 15
	int aIndex;	// 16
	int iType;	// 20 EN_ITEM_RESTRICTION_STORAGE
};
static_assert(sizeof(SDHP_REQ_RESTRICTED_ITEM_LIST) == 24, "SDHP_REQ_RESTRICTED_ITEM_LIST");

struct SDHP_RESTRICTED_ITEM	// 16 bytes
{
	UINT64 Serial;	// 0
	int iItemCode;	// 8
	int iPad;	// 12
};
static_assert(sizeof(SDHP_RESTRICTED_ITEM) == 16, "SDHP_RESTRICTED_ITEM");

struct SDHP_ANS_RESTRICTED_ITEM_LIST	// C2 C3:A0 DS -> GS (dump 1403CFD90, DS dump 140028850) + iCount SDHP_RESTRICTED_ITEM
{
	PWMSG_HEAD2 h;	// 0
	char AccountID[MAX_ACCOUNT_LEN + 1];	// 5
	int aIndex;	// 16
	int iType;	// 20
	int iCount;	// 24
};
static_assert(sizeof(SDHP_ANS_RESTRICTED_ITEM_LIST) == 28, "SDHP_ANS_RESTRICTED_ITEM_LIST");

struct SDHP_REQ_RESTRICTED_ITEM_ADD	// C1 C3:A1 GS -> DS (dump 1403CFF10, DS dump 140028A00)
{
	PBMSG_HEAD2 h;	// 0
	char AccountID[MAX_ACCOUNT_LEN + 1];	// 4
	BYTE btPad;	// 15
	UINT64 Serial;	// 16
	int iItemCode;	// 24
	char szItemName[96];	// 28
	int iPad;	// 124
};
static_assert(sizeof(SDHP_REQ_RESTRICTED_ITEM_ADD) == 128, "SDHP_REQ_RESTRICTED_ITEM_ADD");
#pragma pack(pop)

class CItemRestriction
{
public:
	CItemRestriction();
	virtual ~CItemRestriction();

	void Load(char * szFile);	// dump 140384570

	bool IsEnable() { return this->m_bEnable; }

	// true when the item is restricted and the use is not allowed (ItemRestriction.ini [Allow] key); bMessage sends lang 846
	bool IsBlocked(LPOBJ lpObj, CItem * lpItem, bool bAllow, bool bMessage = true);
	// any restricted item in the main inventory (dump CMapMoveNpc::UseMoveNPC 140352920)
	bool HasRestrictedItemInInventory(LPOBJ lpObj);
	// the result of a mix with a restricted source becomes restricted (dump 140493A20 / 1404B93D0 / 1405C11B0)
	void InheritRestriction(LPOBJ lpObj, CItem * lpSource, CItem * lpTarget);

	void GDReqRestrictedItemList(int aIndex, int iType);	// dump 1403CFD00
	void DGAnsRestrictedItemList(LPBYTE aRecv);	// dump 1403CFD90
	void GDReqAddRestrictedItem(int aIndex, CItem * lpItem);	// dump 1403CFF10

public:
	bool m_bEnable;	// [General] Enable, g_ConfigRead+13104
	bool m_bAllowTrade;	// +13105
	bool m_bAllowPersonalStore;	// +13106
	bool m_bAllowSellToNPC;	// +13107
	bool m_bAllowUseJewel;	// +13108
	bool m_bAllowChaosMachine;	// +13109
	bool m_bAllowPetTrainer;	// +13110
	bool m_bAllowJewelOfHarmonyMix;	// +13111
	bool m_bAllowMossMerchantExchange;	// +13112
	bool m_bAllowPentagramMix;	// +13113
	bool m_bAllowSenior;	// +13114 (read, no use in the dump)
	bool m_bAllowMapMoveNPC;	// +13115
	bool m_bAllowPentagramOut;	// +13116
	bool m_bAllowSocketMix;	// +13117
	bool m_bAllowWingCoreOut;	// +13118
	bool m_bAllowArtifactOut;	// +13119
	bool m_bAllowUseCustomJewel;	// +13120
};

extern CItemRestriction g_ItemRestriction;

#endif
