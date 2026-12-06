//////////////////////////////////////////////////////////////////////
// PersonalStore.h
// Personal store market (dump CPersonalStore 140465FD0..14046E6C0): the offers live in the ExDataServer
// (CPersonalStoreDS, IGC_PersonalStore_* tables), the client browses and buys through 7C, the items and the
// payment are delivered through the Gremory Case personal store storage
#ifndef PERSONALSTORE_H
#define PERSONALSTORE_H

#include "prodef.h"
#include <map>
#include <mutex>

class OBJECTSTRUCT;

#define MAX_PSTORE_OFFER			20
#define MAX_PSTORE_OFFER_ITEM		5
#define MAX_PSTORE_TITLE			45
#define MAX_PSTORE_SEARCH_NAME		65
#define MAX_PSTORE_SEARCH_ITEM		100
#define MAX_PSTORE_VIEWPORT			75
#define MAX_PSTORE_ITEM_INFO		15	// client item bytes (MAX_ITEM_INFO)
#define MAX_PSTORE_GREMORY_ITEMS	150	// Gremory Case personal store storage

enum PSTORE_COIN_TYPE	// DataServer config.ini [ExDataServer] PersonalStoreCoinType
{
	PSTORE_COIN_ZEN = 0,
	PSTORE_COIN_WCOIN = 1,
	PSTORE_COIN_GOBLINPOINT = 2,
	PSTORE_COIN_RUUD = 3,
};

enum PSTORE_STATE_TYPE
{
	PSTORE_STATE_CLOSE = 0,
	PSTORE_STATE_OPEN = 1,
	PSTORE_STATE_TITLE = 2,
};

enum PSTORE_PAY_TYPE	// Gremory Case RewardExpiryTime/PersonalShop Use Type
{
	PSTORE_PAY_BOUGHT_ITEM = 0,
	PSTORE_PAY_SELLER = 1,
	PSTORE_PAY_WITHDRAWN_ITEM = 2,
};

enum PSTORE_HARMONY_INFO_MODE	// 7C:10 (HarmonyOptionRenewal options of the offered items)
{
	PSTORE_HARMONY_OFFER = 0,	// client B1:39, first item of one offer -> 55:10
	PSTORE_HARMONY_ALL_OFFERS = 1,	// client B1:20, first item of every offer of the store -> 55:3A
	PSTORE_HARMONY_OFFER_ITEMS = 2,	// client B1:31, every item of one offer -> 55:03
};

enum PSTORE_BUY_RESULT
{
	PSTORE_BUY_FAIL = 0,
	PSTORE_BUY_SUCCESS = 1,
	PSTORE_BUY_NOT_ENOUGH_PRICE = 2,
	PSTORE_BUY_ITEM_MISMATCH = 3,
	PSTORE_BUY_GREMORY_FULL = 5,
	PSTORE_BUY_MINING = 26,
	PSTORE_BUY_CURRENCY_MISMATCH = 100,
	PSTORE_BUY_SELLER_CURRENCY_LIMIT = 101,
};

#pragma pack (1)
struct PSTORE_ITEM_BASE	// 24 bytes, IGC_PersonalStore_Items row
{
	BYTE btType;	// 0
	BYTE unk1;
	WORD wIndex;	// 2
	BYTE btLevel;	// 4
	BYTE btDurability;	// 5
	BYTE btSkill;	// 6
	BYTE btLuck;	// 7
	BYTE btOption;	// 8
	BYTE btExcOption;	// 9
	BYTE btSetOption;	// A
	BYTE btOptionEx;	// B
	BYTE btJewelOfHarmony;	// C
	BYTE btSocketOption[5];	// D
	BYTE btSocketBonus;	// 12
	BYTE btOptSlot[3];	// 13
	BYTE unk16[2];
};

struct PSTORE_ITEM : PSTORE_ITEM_BASE	// 40 bytes
{
	UINT64 i64Serial;	// 18
	INT64 i64MuunExpireDate;	// 20
};

struct PSTORE_OFFER	// 216 bytes
{
	BYTE btOfferIndex;	// 0
	BYTE btOfferType;	// 1 - 1 single item, 2 bundle
	BYTE unk2[2];
	int iPriceZen;	// 4
	int iPriceBless;	// 8
	int iPriceSoul;	// C
	PSTORE_ITEM Item[MAX_PSTORE_OFFER_ITEM];	// 10
};

// GameServer <-> ExDataServer (C2 7C)

struct SDHP_REQ_PSTORE_INFO	// 7C:00, 40 bytes (dump 14046A3B0, on character join)
{
	PWMSG_HEAD2 h;
	BYTE unk5[3];
	int aIndex;	// 8
	char szAccountID[MAX_ACCOUNT_LEN+1];	// C
	char szName[MAX_ACCOUNT_LEN+1];	// 17
	BYTE unk22[2];
	int iCharacterDbNumber;	// 24
};

struct SDHP_ANS_PSTORE_INFO	// 7C:00, 88 bytes (ExDataServer dump 1400626D0)
{
	PWMSG_HEAD2 h;
	BYTE unk5[3];
	int aIndex;	// 8
	char szAccountID[MAX_ACCOUNT_LEN+1];	// C
	char szName[MAX_ACCOUNT_LEN+1];	// 17
	BYTE btResult;	// 22
	char szTitle[MAX_PSTORE_TITLE];	// 23
	BYTE btOpen;	// 50
	BYTE unk51[3];
	int iOfferCount;	// 54
};

struct SDHP_REQ_PSTORE_LIST	// 7C:01 own offers, 7C:04 open stores, 7C:05 offers of all stores, 24 bytes
{
	PWMSG_HEAD2 h;
	BYTE unk5[3];
	int aIndex;	// 8
	char szName[MAX_ACCOUNT_LEN+1];	// C
	BYTE unk17;
};

struct SDHP_ANS_PSTORE_OFFER_LIST	// 7C:01, 28 + count * 216 (ExDataServer dump 140061990)
{
	PWMSG_HEAD2 h;
	BYTE unk5[3];
	int aIndex;	// 8
	char szName[MAX_ACCOUNT_LEN+1];	// C
	BYTE btResult;	// 17
	int iCount;	// 18
};

struct SDHP_REQ_PSTORE_ADD_OFFER	// 7C:02, 264 bytes (dump 14046CA00)
{
	PWMSG_HEAD2 h;
	BYTE unk5[3];
	int aIndex;	// 8
	char szName[MAX_ACCOUNT_LEN+1];	// C
	BYTE btOfferIndex;	// 17
	BYTE btOfferType;	// 18
	BYTE btMode;	// 19 - 0 new offer, 1 price change
	BYTE unk1A[2];
	int iItemPos[MAX_PSTORE_OFFER_ITEM];	// 1C - 0x10000 = muun inventory
	int iPriceZen;	// 30
	int iPriceBless;	// 34
	int iPriceSoul;	// 38
	BYTE btItemCount;	// 3C
	BYTE unk3D[3];
	PSTORE_ITEM Item[MAX_PSTORE_OFFER_ITEM];	// 40
};

struct SDHP_ANS_PSTORE_ADD_OFFER	// 7C:02, 272 bytes (ExDataServer dump 140061EA0)
{
	PWMSG_HEAD2 h;
	BYTE unk5[3];
	int aIndex;	// 8
	char szName[MAX_ACCOUNT_LEN+1];	// C
	BYTE btResult;	// 17
	BYTE btMode;	// 18
	BYTE unk19[3];
	int iItemPos[MAX_PSTORE_OFFER_ITEM];	// 1C
	BYTE btItemCount;	// 30
	BYTE unk31[7];
	BYTE btOfferIndex;	// 38
	BYTE btOfferType;	// 39
	BYTE unk3A[2];
	int iPriceZen;	// 3C
	int iPriceBless;	// 40
	int iPriceSoul;	// 44
	PSTORE_ITEM Item[MAX_PSTORE_OFFER_ITEM];	// 48
};

struct SDHP_ANS_PSTORE_STATE	// 7C:03, 76 bytes (ExDataServer dump 1400625A0)
{
	PWMSG_HEAD2 h;
	BYTE unk5[3];
	int aIndex;	// 8
	char szName[MAX_ACCOUNT_LEN+1];	// C
	BYTE btResult;	// 17
	BYTE btType;	// 18 - PSTORE_STATE_TYPE
	char szTitle[MAX_PSTORE_TITLE];	// 19
	BYTE btOffTrade;	// 46
	BYTE unk47;
	int iCoinType;	// 48
};

struct SDHP_REQ_PSTORE_STATE	// 7C:03, 76 bytes (dump 140469C10)
{
	PWMSG_HEAD2 h;
	BYTE unk5[3];
	int aIndex;	// 8
	char szName[MAX_ACCOUNT_LEN+1];	// C
	BYTE btType;	// 17
	char szTitle[MAX_PSTORE_TITLE];	// 18
	BYTE btOffTrade;	// 45
	BYTE unk46[2];
	int iCoinType;	// 48
};

struct SDHP_ANS_PSTORE_LIST	// 7C:04 / 7C:05, 32 + count * entry (ExDataServer dump 140060100 / 1400603B0)
{
	PWMSG_HEAD2 h;
	BYTE unk5[3];
	int aIndex;	// 8
	char szName[MAX_ACCOUNT_LEN+1];	// C
	BYTE unk17;
	int iCount;	// 18
	BYTE btPage;	// 1C
	BYTE btMore;	// 1D
	BYTE unk1E[2];
};

struct PSTORE_STORE_ENTRY	// 56 bytes
{
	char szName[MAX_ACCOUNT_LEN+1];
	char szTitle[MAX_PSTORE_TITLE];
};

struct PSTORE_SALE_ENTRY	// 52 bytes, first item of an offer
{
	char szName[MAX_ACCOUNT_LEN+1];	// 0
	BYTE btOfferIndex;	// B
	BYTE btOfferType;	// C
	BYTE unkD[3];
	int iPriceZen;	// 10
	int iPriceBless;	// 14
	int iPriceSoul;	// 18
	PSTORE_ITEM_BASE Item;	// 1C
};

struct SDHP_REQ_PSTORE_SEARCH	// 7C:06, 92 + count * 2 (dump 140466720), answered with 7C:05
{
	PWMSG_HEAD2 h;
	BYTE unk5[3];
	int aIndex;	// 8
	char szName[MAX_ACCOUNT_LEN+1];	// C
	char szSearch[MAX_PSTORE_SEARCH_NAME];	// 17
	int iCount;	// 58
	WORD wItemCode[MAX_PSTORE_SEARCH_ITEM];	// 5C
};

struct SDHP_REQ_PSTORE_SELLER	// 7C:07 offers of a store, 7C:08 / 7C:09 offer detail, 36 bytes
{
	PWMSG_HEAD2 h;
	BYTE unk5[3];
	int aIndex;	// 8
	char szName[MAX_ACCOUNT_LEN+1];	// C
	char szSeller[MAX_ACCOUNT_LEN+1];	// 17
	BYTE btOfferIndex;	// 22
	BYTE unk23;
};

struct SDHP_ANS_PSTORE_SELLER_OFFERS	// 7C:07, 84 + count * 216 (ExDataServer dump 140060BB0)
{
	PWMSG_HEAD2 h;
	BYTE unk5[3];
	int aIndex;	// 8
	char szName[MAX_ACCOUNT_LEN+1];	// C
	char szSeller[MAX_ACCOUNT_LEN+1];	// 17
	BYTE btResult;	// 22
	char szTitle[MAX_PSTORE_TITLE];	// 23
	int iCount;	// 50
};

struct SDHP_ANS_PSTORE_OFFER	// 7C:08 / 7C:09, 256 bytes (ExDataServer dump 140060EC0 / 140061C50)
{
	PWMSG_HEAD2 h;
	BYTE unk5[3];
	int aIndex;	// 8
	char szName[MAX_ACCOUNT_LEN+1];	// C
	char szSeller[MAX_ACCOUNT_LEN+1];	// 17
	BYTE btResult;	// 22
	BYTE btOfferIndex;	// 23
	int iPriceZen;	// 24
	int iPriceBless;	// 28
	int iPriceSoul;	// 2C
	BYTE btItemCount;	// 30
	BYTE unk31[7];
	PSTORE_ITEM Item[MAX_PSTORE_OFFER_ITEM];	// 38
};

struct SDHP_REQ_PSTORE_WITHDRAW	// 7C:0A, 116 bytes (dump 1404695F0)
{
	PWMSG_HEAD2 h;
	BYTE unk5[3];
	int aIndex;	// 8
	char szName[MAX_ACCOUNT_LEN+1];	// C
	BYTE btOfferIndex;	// 17
	int iItemCount;	// 18
	BYTE btItemInfo[MAX_PSTORE_OFFER_ITEM][MAX_PSTORE_ITEM_INFO];	// 1C
	BYTE unk67;
	int iPriceZen;	// 68
	int iPriceBless;	// 6C
	int iPriceSoul;	// 70
};

struct SDHP_ANS_PSTORE_WITHDRAW	// 7C:0A, 320 bytes (ExDataServer dump 140062270)
{
	PWMSG_HEAD2 h;
	BYTE unk5[3];
	int aIndex;	// 8
	char szName[MAX_ACCOUNT_LEN+1];	// C
	BYTE btOfferIndex;	// 17
	BYTE unk18[4];
	BYTE btItemInfo[MAX_PSTORE_OFFER_ITEM][MAX_PSTORE_ITEM_INFO];	// 1C
	BYTE unk67;
	int iPriceZen;	// 68
	int iPriceBless;	// 6C
	int iPriceSoul;	// 70
	BYTE btResult;	// 74
	BYTE btItemCount;	// 75
	BYTE unk76[2];
	PSTORE_ITEM Item[MAX_PSTORE_OFFER_ITEM];	// 78
};

struct SDHP_PSTORE_WITHDRAW_CONFIRM	// 7C:0B, 28 bytes (dump 140469AD0) - 0 delete the offer, 1 rollback
{
	PWMSG_HEAD2 h;
	BYTE unk5[3];
	int aIndex;	// 8
	char szName[MAX_ACCOUNT_LEN+1];	// C
	BYTE btOfferIndex;	// 17
	BYTE btRollback;	// 18
	BYTE unk19[3];
};

struct SDHP_REQ_PSTORE_BUY	// 7C:0C, 140 bytes (dump 1404672B0)
{
	PWMSG_HEAD2 h;
	BYTE unk5[3];
	int aIndex;	// 8
	char szName[MAX_ACCOUNT_LEN+1];	// C
	char szSeller[MAX_ACCOUNT_LEN+1];	// 17
	BYTE btOfferIndex;	// 22
	BYTE unk23;
	int iItemCount;	// 24
	BYTE btItemInfo[MAX_PSTORE_OFFER_ITEM][MAX_PSTORE_ITEM_INFO];	// 28
	BYTE unk73;
	int iPriceZen;	// 74
	int iPriceBless;	// 78
	int iPriceSoul;	// 7C
	int iSellerNeedSlots;	// 80 - Gremory Case slots for the payment
	int iCoinType;	// 84
	int iSellerZen;	// 88 - after tax
};

struct SDHP_ANS_PSTORE_BUY	// 7C:0C, 344 bytes (ExDataServer dump 140061110)
{
	PWMSG_HEAD2 h;
	BYTE unk5[3];
	int aIndex;	// 8
	char szName[MAX_ACCOUNT_LEN+1];	// C
	char szSeller[MAX_ACCOUNT_LEN+1];	// 17
	BYTE btOfferIndex;	// 22
	BYTE unk23;
	int iItemCount;	// 24
	BYTE btItemInfo[MAX_PSTORE_OFFER_ITEM][MAX_PSTORE_ITEM_INFO];	// 28
	BYTE unk73;
	int iPriceZen;	// 74
	int iPriceBless;	// 78
	int iPriceSoul;	// 7C
	int iCoinType;	// 80
	int iChannel;	// 84 - result 100: channel of the GameServer of the store (DataServer ServerCode % 20 + 1, Lang 807)
	BYTE btResult;	// 88 - PSTORE_BUY_RESULT
	BYTE btItemCount;	// 89
	BYTE unk8A[6];
	PSTORE_ITEM Item[MAX_PSTORE_OFFER_ITEM];	// 90
};

struct SDHP_PSTORE_BUY_RESULT	// 7C:0D, 44 bytes (dump 140468600 / 1404686F0) - 0 sale done, 1 rollback
{
	PWMSG_HEAD2 h;
	char szName[MAX_ACCOUNT_LEN+1];	// 5
	char szSeller[MAX_ACCOUNT_LEN+1];	// 10
	BYTE unk1B;
	int iPriceZen;	// 1C
	int iPriceBless;	// 20
	int iPriceSoul;	// 24
	BYTE btOfferIndex;	// 28
	BYTE btRollback;	// 29
	BYTE unk2A[2];
};

struct SDHP_PSTORE_NOTIFY_SELLER	// 7C:0E, 48 bytes (dump DGAnsPersonalStoreBuyConfirmNotifySeller 140467EE0)
{
	PWMSG_HEAD2 h;
	char szBuyer[MAX_ACCOUNT_LEN+1];	// 5
	char szSeller[MAX_ACCOUNT_LEN+1];	// 10
	BYTE btResult;	// 1B
	BYTE btOfferIndex;	// 1C
	BYTE unk1D[3];
	int iPriceZen;	// 20
	int iPriceBless;	// 24
	int iPriceSoul;	// 28
	int iRemainOffers;	// 2C
};

struct SDHP_PSTORE_CURRENCY_CHECK
{
	PWMSG_HEAD2 h;	// C2:7C:15, ExDataServer -> seller GameServer, 152 bytes.
	BYTE Padding[3];	// Original zero bytes before the backend index.
	int iServerIndex;	// +8: opaque DS correlation echo; original carries the buyer backend index. SDK GS never interprets it.
	SDHP_REQ_PSTORE_BUY Buy;	// +12: complete 140-byte purchase request, including buyer/seller names, player index, item data and signed32 prices.
};

struct SDHP_PSTORE_CURRENCY_CHECK_RESULT
{
	PWMSG_HEAD2 h;	// C2:7C:16, seller GameServer -> ExDataServer, 156 bytes.
	BYTE Padding[3];
	int iServerIndex;	// +8: opaque DS correlation echo; original carries the buyer backend index. SDK GS never interprets it.
	BYTE btResult;	// +12: 1 can receive payment, 0 cannot; does not overwrite Buy.
	BYTE ResultPadding[3];
	SDHP_REQ_PSTORE_BUY Buy;	// +16: exact original Buy payload. Request152 and reply156 deliberately differ by four bytes.
};

struct SDHP_REQ_PSTORE_PET_INFO	// 7C:0F, 32 bytes (dump 14046A7F0) - dark horse / dark raven of an offer
{
	PWMSG_HEAD2 h;
	BYTE unk5[3];
	int aIndex;	// 8
	char szSeller[MAX_ACCOUNT_LEN+1];	// C
	BYTE unk17;
	int iInvenType;	// 18 - client inventory type of the store items (5)
	BYTE btOfferIndex;	// 1C
	BYTE unk1D[3];
};

struct SDHP_ANS_PSTORE_PET_INFO	// 7C:0F, 32 + count * 32 (ExDataServer dump 140062830)
{
	PWMSG_HEAD2 h;
	BYTE unk5[3];
	int aIndex;	// 8
	char szSeller[MAX_ACCOUNT_LEN+1];	// C
	BYTE btOfferIndex;	// 17
	int iInvenType;	// 18
	int iCount;	// 1C
};

struct PSTORE_PET_INFO	// 32 bytes, IGC pet table row of an offer item
{
	WORD wItemCode;	// 0
	BYTE btPos;	// 2 - item of the offer
	BYTE unk3[5];
	UINT64 i64Serial;	// 8
	BYTE btLevel;	// 10
	BYTE btDurability;	// 11
	BYTE unk12[6];
	INT64 i64Exp;	// 18
};

struct SDHP_REQ_PSTORE_PENTAGRAM_INFO	// 7C:11, 56 bytes (dump 14046AE70) - errtels of the pentagrams of an offer
{
	PWMSG_HEAD2 h;
	BYTE unk5[3];
	int aIndex;	// 8
	char szSeller[MAX_ACCOUNT_LEN+1];	// C
	BYTE unk17;
	int iCount;	// 18
	BYTE btJewelIndex[MAX_PSTORE_OFFER_ITEM*5];	// 1C
	BYTE unk35[3];
};

struct PSTORE_PENTAGRAM_JEWEL	// 18 bytes (S22 PENTAGRAMJEWEL_INFO, IGC_PentagramInfo row)
{
	BYTE btJewelPos;	// 0
	BYTE btJewelIndex;	// 1
	BYTE btMainAttribute;	// 2
	BYTE btItemType;	// 3
	WORD wItemIndex;	// 4
	BYTE btLevel;	// 6
	BYTE btRankOption[10];	// 7 - rank 1..5 option / level
	BYTE btSetOption;	// 11
};

struct SDHP_ANS_PSTORE_PENTAGRAM_INFO	// 7C:11, 12 + count * 18 (ExDataServer dump 140063390)
{
	PWMSG_HEAD2 h;
	BYTE btCount;	// 5
	BYTE unk6[2];
	int aIndex;	// 8
};

struct SDHP_REQ_PSTORE_PENTAGRAM_TRANS	// 7C:12, 44 bytes (dump 14046B1D0) - the errtels of a sold pentagram change owner
{
	PWMSG_HEAD2 h;
	char szName[MAX_ACCOUNT_LEN+1];	// 5 - buyer
	char szSeller[MAX_ACCOUNT_LEN+1];	// 10
	BYTE unk1B;
	int iCount;	// 1C
	BYTE btOldIndex[5];	// 20 - seller jewel index
	BYTE btNewIndex[5];	// 25 - buyer jewel index
	BYTE unk2A[2];
};

struct SDHP_ANS_PSTORE_PENTAGRAM_TRANS	// 7C:12, 28 + count * 18 (ExDataServer dump 140063720), sent for the buyer and for the seller
{
	PWMSG_HEAD2 h;
	char szName[MAX_ACCOUNT_LEN+1];	// 5
	BYTE btCount;	// 10
	BYTE btMode;	// 11 - 0 buyer gets the errtels, 1 seller loses them
	BYTE btOldIndex[5];	// 12
	BYTE btNewIndex[5];	// 17
};

struct SDHP_ANS_PSTORE_WINGCORE_INFO	// 7C:13, 12 + count * 7 (ExDataServer dump 140063B10), asked with SDHP_REQ_PSTORE_PENTAGRAM_INFO
{
	PWMSG_HEAD2 h;
	BYTE btCount;	// 5
	BYTE unk6[2];
	int aIndex;	// 8
};

struct SDHP_REQ_PSTORE_HARMONY_INFO	// 7C:10, 28 bytes (dump 14046AA00)
{
	PWMSG_HEAD2 h;
	BYTE unk5[3];
	int aIndex;	// 8
	BYTE btMode;	// C - PSTORE_HARMONY_INFO_MODE
	char szSeller[MAX_ACCOUNT_LEN+1];	// D
	BYTE btOfferIndex;	// 18 - 0xFF with PSTORE_HARMONY_ALL_OFFERS
	BYTE unk19[3];
};

struct SDHP_ANS_PSTORE_HARMONY_INFO	// 7C:10, 32 + count * 32 (ExDataServer dump 140062BF0)
{
	PWMSG_HEAD2 h;
	BYTE unk5[3];
	int aIndex;	// 8
	BYTE btMode;	// C
	char szSeller[MAX_ACCOUNT_LEN+1];	// D
	BYTE btOfferIndex;	// 18
	BYTE unk19[3];
	int iCount;	// 1C
};

struct PSTORE_HARMONY_INFO	// 32 bytes, IGC_HarmonyItemData row of an offered item
{
	BYTE btIndex;	// 0 - offer (PSTORE_HARMONY_ALL_OFFERS) / item of the offer (PSTORE_HARMONY_OFFER_ITEMS)
	BYTE unk1[7];
	UINT64 Serial;	// 8
	BYTE btOption1;	// 10
	BYTE unk11;
	WORD wValue1;	// 12
	BYTE btOption2;	// 14
	BYTE unk15;
	WORD wValue2;	// 16
	BYTE btOption3;	// 18
	BYTE unk19;
	WORD wValue3;	// 1A
	BYTE unk1C[4];
};

struct SDHP_REQ_PSTORE_DELETE	// 7C:15, 16 bytes (dump 14046BF90, character delete)
{
	PWMSG_HEAD2 h;
	char szName[MAX_ACCOUNT_LEN+1];	// 5
};

// client -> GameServer (7C, the sub is at [3] for C1 and [4] for C2)

struct PMSG_REQ_PSTORE_SELLER	// 02 offers of a store / 04 offer detail
{
	BYTE h[9];
	char szSeller[MAX_ACCOUNT_LEN+1];	// 9
	BYTE btOfferIndex;	// 14
};

struct PMSG_REQ_PSTORE_SEARCH	// 03
{
	BYTE h[5];
	char szSearch[MAX_PSTORE_SEARCH_NAME];	// 5
	int iCount;	// 46
	WORD wItemCode[MAX_PSTORE_SEARCH_ITEM];	// 4A
};

struct PMSG_REQ_PSTORE_BUY	// 05
{
	BYTE h[9];
	char szSeller[MAX_ACCOUNT_LEN+1];	// 9
	BYTE btOfferIndex;	// 14
	BYTE unk15[11];
	int iItemCount;	// 20
	BYTE btItemInfo[MAX_PSTORE_OFFER_ITEM][MAX_PSTORE_ITEM_INFO];	// 24
	int iPriceZen;	// 6F
	int iPriceBless;	// 73
	int iPriceSoul;	// 77
};

struct PMSG_REQ_PSTORE_OWN_OFFER	// 07
{
	BYTE h[20];
	BYTE btOfferIndex;	// 14
};

struct PMSG_REQ_PSTORE_ADD_OFFER	// 08
{
	BYTE h[5];
	BYTE btOfferIndex;	// 5
	BYTE btMode;	// 6
	int iPriceZen;	// 7
	int iPriceBless;	// B
	int iPriceSoul;	// F
	int iItemPos[MAX_PSTORE_OFFER_ITEM];	// 13
};

struct PMSG_REQ_PSTORE_WITHDRAW	// 09
{
	BYTE h[20];
	BYTE btOfferIndex;	// 14
	int iItemCount;	// 15
	BYTE btItemInfo[MAX_PSTORE_OFFER_ITEM][MAX_PSTORE_ITEM_INFO];	// 19
	int iPriceZen;	// 64
	int iPriceBless;	// 68
	int iPriceSoul;	// 6C
};

struct PMSG_REQ_PSTORE_STATE	// 0A
{
	BYTE h[9];
	BYTE btType;	// 9
	BYTE unkA[11];
	char szTitle[MAX_PSTORE_TITLE];	// 15
};

// GameServer -> client (7C)

struct PMSG_PSTORE_LIST	// C2 7C:00 stores (56 bytes entries) / 7C:01 offers (40 bytes entries)
{
	PWMSG_HEAD2 h;
	int unk5;
	int iCount;	// 9
	BYTE btPage;	// D
	BYTE btMore;	// E
};

struct PMSG_PSTORE_SALE_ENTRY	// 40 bytes
{
	char szName[MAX_ACCOUNT_LEN+1];	// 0
	BYTE btOfferIndex;	// B
	BYTE btOfferType;	// C
	BYTE btItemInfo[MAX_PSTORE_ITEM_INFO];	// D
	int iPriceZen;	// 1C
	int iPriceBless;	// 20
	int iPriceSoul;	// 24
};

struct PMSG_PSTORE_OFFER_ENTRY	// 29 bytes
{
	BYTE btOfferIndex;	// 0
	BYTE btOfferType;	// 1
	BYTE btItemInfo[MAX_PSTORE_ITEM_INFO];	// 2
	int iPriceZen;	// 11
	int iPriceBless;	// 15
	int iPriceSoul;	// 19
};

struct PMSG_PSTORE_SELLER_OFFERS	// C4 7C:02, 70 + count * 29
{
	PWMSG_HEAD2 h;
	int aIndex;	// 5
	char szSeller[MAX_ACCOUNT_LEN+1];	// 9
	char szTitle[MAX_PSTORE_TITLE];	// 14
	BYTE btResult;	// 41
	int iCount;	// 42
};

struct PMSG_PSTORE_OFFER	// C4 7C:04, 113 bytes
{
	PWMSG_HEAD2 h;
	int unk5;
	char szSeller[MAX_ACCOUNT_LEN+1];	// 9
	BYTE btResult;	// 14
	BYTE btOfferIndex;	// 15
	int iPriceZen;	// 16
	int iPriceBless;	// 1A
	int iPriceSoul;	// 1E
	int iCount;	// 22
	BYTE btItemInfo[MAX_PSTORE_OFFER_ITEM][MAX_PSTORE_ITEM_INFO];	// 26
};

struct PMSG_PSTORE_BUY_RESULT	// C4 7C:05, 22 bytes
{
	PWMSG_HEAD2 h;
	int unk5;
	BYTE btResult;	// 9
	char szSeller[MAX_ACCOUNT_LEN+1];	// A
	BYTE btOfferIndex;	// 15
};

struct PMSG_PSTORE_OWN_OFFERS	// C4 7C:06, 60 + count * 29
{
	PWMSG_HEAD2 h;
	int unk5;
	BYTE btResult;	// 9
	char szTitle[MAX_PSTORE_TITLE];	// A
	BYTE btOpen;	// 37
	int iCount;	// 38
};

struct PMSG_PSTORE_OWN_OFFER	// C4 7C:07, 98 bytes
{
	PWMSG_HEAD2 h;
	BYTE btResult;	// 5
	BYTE btOfferIndex;	// 6
	int iPriceZen;	// 7
	int iPriceBless;	// B
	int iPriceSoul;	// F
	int iCount;	// 13
	BYTE btItemInfo[MAX_PSTORE_OFFER_ITEM][MAX_PSTORE_ITEM_INFO];	// 17
};

struct PMSG_PSTORE_ADD_OFFER_RESULT	// C4 7C:08, 36 bytes
{
	PWMSG_HEAD2 h;
	BYTE btResult;	// 5
	BYTE btMode;	// 6
	BYTE btOfferIndex;	// 7
	BYTE btOfferType;	// 8
	BYTE btItemInfo[MAX_PSTORE_ITEM_INFO];	// 9
	int iPriceZen;	// 18
	int iPriceBless;	// 1C
	int iPriceSoul;	// 20
};

struct PMSG_PSTORE_RESULT	// C4 7C:09 withdraw (btValue = offer) / 7C:0A store state (btValue = open), 11 bytes
{
	PWMSG_HEAD2 h;
	int unk5;
	BYTE btResult;	// 9
	BYTE btValue;	// A
};

struct PMSG_PSTORE_SOLD	// C4 7C:0C, 34 bytes (to the seller)
{
	PWMSG_HEAD2 h;
	int unk5;
	char szSeller[MAX_ACCOUNT_LEN+1];	// 9
	BYTE btResult;	// 14
	BYTE btOfferIndex;	// 15
	BYTE btUnk16;
	char szBuyer[MAX_ACCOUNT_LEN+1];	// 17
};

struct PMSG_REQ_PSTORE_HARMONY_INFO	// C1 B1:20 / B1:31 / B1:39, 16 bytes (dump 14061F6D0 / 14061F7D0 / 14061F750)
{
	PBMSG_HEAD2 h;
	char szSeller[MAX_ACCOUNT_LEN];	// 4
	BYTE btUnk14;
	BYTE btOfferIndex;	// 15
};

struct PMSG_PSTORE_HARMONY_LIST	// C2 55:3A every offer / 55:03 items of an offer, 17 + count * 11 (dump 14046AAF0)
{
	PWMSG_HEAD2 h;
	char szSeller[MAX_ACCOUNT_LEN+1];	// 5
	BYTE btCount;	// 16
};

struct PMSG_PSTORE_HARMONY_ENTRY	// 11 bytes
{
	BYTE btOfferIndex;	// 0
	BYTE btItemIndex;	// 1 - 55:03 only
	BYTE btOption1;	// 2
	WORD wValue1;	// 3
	BYTE btOption2;	// 5
	WORD wValue2;	// 6
	BYTE btOption3;	// 8
	WORD wValue3;	// 9
};

struct PMSG_PSTORE_HARMONY_OFFER	// C2 55:10, 26 bytes (dump 14046AAF0) - first item of an offer
{
	PWMSG_HEAD2 h;
	char szSeller[MAX_ACCOUNT_LEN+1];	// 5
	BYTE btOfferIndex;	// 16
	BYTE btOption1;	// 17
	WORD wValue1;	// 18
	BYTE btOption2;	// 20
	WORD wValue2;	// 21
	BYTE btOption3;	// 23
	WORD wValue3;	// 24
};

struct PMSG_PSTORE_PENTAGRAM_INFO	// C2 EE:01, 8 + count * 18 (dump 14046AF50) - errtels of a store item
{
	PWMSG_HEAD2 h;
	BYTE btResult;	// 5
	BYTE btCount;	// 6
	BYTE btJewelPos;	// 7 - 3 personal store
};

// GameServer -> client (4A): store titles above the sellers
struct PMSG_PSTORE_VIEWPORT	// C2 4A:10, 6 + count * 47
{
	PWMSG_HEAD2 h;
	BYTE btCount;	// 5
};

struct PMSG_PSTORE_VIEWPORT_ENTRY	// 47 bytes
{
	BYTE btIndexH;
	BYTE btIndexL;
	char szTitle[MAX_PSTORE_TITLE];
};

struct PMSG_PSTORE_VIEWPORT_CLOSE	// C1 4A:12, 7 bytes
{
	PBMSG_HEAD2 h;
	BYTE btResult;	// 4
	BYTE btIndexH;	// 5
	BYTE btIndexL;	// 6
};

struct PMSG_PSTORE_VIEWPORT_OPEN	// C1 4A:14, 61 bytes
{
	PBMSG_HEAD2 h;
	BYTE btIndexH;	// 4
	BYTE btIndexL;	// 5
	char szTitle[MAX_PSTORE_TITLE];	// 6
	char szName[MAX_ACCOUNT_LEN];	// 33
};
#pragma pack ()

class CItem;

// Local ownership of a 7C:0C request, never transmitted. The existing join
// key distinguishes recycled client slots; names/account and the echoed request
// bind a reply to the operation that actually reserved this transaction flag.
// It is not a durable payment journal or a nonce carried by the original wire.
struct PSTORE_BUY_REQUEST_CONTEXT
{
	DWORD dwJoinKey;
	char szAccountID[MAX_ACCOUNT_LEN + 1];
	SDHP_REQ_PSTORE_BUY Request;
};

class CPersonalStore
{
public:
	void CGReqState(PMSG_REQ_PSTORE_STATE * lpMsg, int aIndex, BYTE btOffTrade);
	CPersonalStore();
	virtual ~CPersonalStore();

	void LoadConfig(LPSTR szFile);
	void SetCoinType(BYTE btCoinType);
	BYTE GetCoinType() { return this->m_btCoinType; }
	bool IsEnabled() { return this->m_bEnable; }
	bool IsTransaction(OBJECTSTRUCT * lpObj);	// dump 14046DA90: a DataServer transaction of the store is pending
	bool IsAllowMuunItems() { return this->m_bAllowMuunItems; }	// [PersonalStore] AllowMuunItems, sent in FA:A1

	void CGReqPersonalStore(LPBYTE aRecv, int aIndex);
	void DGPersonalStoreProtocol(LPBYTE aRecv, int iSize);

	void GDReqStoreInfo(int aIndex, int iCharacterDbNumber);
	void GDReqDeleteStore(char * szName);
	void GDReqStoreState(int aIndex, BYTE btType, char * szTitle, BYTE btOffTrade);
	void CloseStore(int aIndex);
	void ReqOffTrade(int aIndex);
	void ReopenStores();
	void ClearBuyRequest(int aIndex);
	void SendViewportStores(int aIndex);
	void CGReqHarmonyInfo(PMSG_REQ_PSTORE_HARMONY_INFO * lpMsg, int aIndex, BYTE btMode);
	bool CheckOffTradeZone(int aIndex, BYTE btOffTrade);

private:
	void CGReqStoreList(int aIndex);
	void CGReqSaleList(int aIndex);
	void CGReqSellerOffers(PMSG_REQ_PSTORE_SELLER * lpMsg, int aIndex);
	void CGReqSearch(PMSG_REQ_PSTORE_SEARCH * lpMsg, int aIndex);
	void CGReqOffer(PMSG_REQ_PSTORE_SELLER * lpMsg, int aIndex);
	void CGReqBuy(PMSG_REQ_PSTORE_BUY * lpMsg, int aIndex);
	void CGReqOwnOffers(int aIndex);
	void CGReqOwnOffer(PMSG_REQ_PSTORE_OWN_OFFER * lpMsg, int aIndex);
	void CGReqAddOffer(PMSG_REQ_PSTORE_ADD_OFFER * lpMsg, int aIndex);
	void CGReqWithdraw(PMSG_REQ_PSTORE_WITHDRAW * lpMsg, int aIndex);

	void DGAnsStoreInfo(SDHP_ANS_PSTORE_INFO * lpMsg);
	void DGAnsOwnOffers(SDHP_ANS_PSTORE_OFFER_LIST * lpMsg);
	void DGAnsAddOffer(SDHP_ANS_PSTORE_ADD_OFFER * lpMsg);
	void DGAnsStoreState(SDHP_ANS_PSTORE_STATE * lpMsg);
	void DGAnsStoreList(SDHP_ANS_PSTORE_LIST * lpMsg);
	void DGAnsSaleList(SDHP_ANS_PSTORE_LIST * lpMsg);
	void DGAnsSellerOffers(SDHP_ANS_PSTORE_SELLER_OFFERS * lpMsg);
	void DGAnsOffer(SDHP_ANS_PSTORE_OFFER * lpMsg);
	void DGAnsOwnOffer(SDHP_ANS_PSTORE_OFFER * lpMsg);
	void DGAnsWithdraw(SDHP_ANS_PSTORE_WITHDRAW * lpMsg);
	void DGAnsBuy(SDHP_ANS_PSTORE_BUY * lpMsg, int iSize);
	bool ProcessBuy(SDHP_ANS_PSTORE_BUY* lpMsg, OBJECTSTRUCT* lpObj);
	void DGAnsNotifySeller(SDHP_PSTORE_NOTIFY_SELLER * lpMsg, int iSize);
	void DGReqCurrencyCheck(SDHP_PSTORE_CURRENCY_CHECK * lpMsg, int iSize);
	void DGAnsPetInfo(SDHP_ANS_PSTORE_PET_INFO * lpMsg);
	void DGAnsPentagramInfo(SDHP_ANS_PSTORE_PENTAGRAM_INFO * lpMsg);
	void DGAnsPentagramTrans(SDHP_ANS_PSTORE_PENTAGRAM_TRANS * lpMsg);
	void DGAnsWingCoreInfo(SDHP_ANS_PSTORE_WINGCORE_INFO * lpMsg);
	void DGAnsWingCoreTrans(SDHP_ANS_PSTORE_PENTAGRAM_TRANS * lpMsg);
	void DGAnsHarmonyInfo(SDHP_ANS_PSTORE_HARMONY_INFO * lpMsg);
	void GDReqOfferExtraInfo(int aIndex, char * szSeller, BYTE btOfferIndex, int iItemCount, PSTORE_ITEM * lpItem);
	bool RemapPentagramJewels(int aIndex, PSTORE_ITEM & Item, BYTE * lpOldIndex, BYTE * lpNewIndex, BYTE * lpUsedIndex, int & iCount);

	void GDReqList(int aIndex, BYTE btSubCode);
	void GDReqSeller(int aIndex, BYTE btSubCode, char * szSeller, BYTE btOfferIndex);
	void GDReqWithdrawConfirm(int aIndex, char * szName, BYTE btOfferIndex, BYTE btRollback);
	void GDReqBuyResult(char * szName, char * szSeller, BYTE btOfferIndex, int iZen, int iBless, int iSoul, BYTE btRollback);

	void GCSendStoreState(int aIndex, BYTE btResult);
	void GCSendResult(int aIndex, BYTE btSubCode, BYTE btResult, BYTE btValue);
	void GCSendViewportOpen(int aIndex);
	void GCSendViewportClose(int aIndex);

	bool CheckUser(int aIndex, bool bCheckTransaction);
	void SetTransaction(int aIndex, bool bState);
	bool CheckBuyerPrice(int aIndex, int iZen, int iBless, int iSoul);
	int GetTaxedPrice(int iPrice, int iType);
	int GetStackSlots(int iItemCode, int iCount);
	int GetItemStackCount(int aIndex, int iItemCode);
	void GiveStackToGremory(int aIndex, int iItemCode, int iCount);
	void GiveItemToGremory(int aIndex, BYTE btPayType, PSTORE_ITEM & Item);
	void RollbackOfferItems(int aIndex, int iCount, PSTORE_ITEM * lpItem, int * lpItemPos);
	bool AddCurrency(int aIndex, BYTE btCoinType, int iAmount, bool bCheckOnly);

	void ItemToStoreItem(CItem & Item, PSTORE_ITEM & StoreItem);
	void StoreItemToItem(PSTORE_ITEM_BASE & StoreItem, CItem & Item);
	void StoreItemToByte(PSTORE_ITEM_BASE & StoreItem, LPBYTE lpBuf);

	bool m_bEnable;
	BYTE m_btCoinType;
	float m_fTaxRate[3];	// zen, bless, soul
	int m_iMaxTaxValue[3];
	bool m_bOnlineNonSafeZoneTrading;
	bool m_bOffTradeNonSafeZoneTrading;
	bool m_bAllowMuunItems;
	std::mutex m_BuyRequestLock;
	std::map<int, PSTORE_BUY_REQUEST_CONTEXT> m_BuyRequests;
};

extern CPersonalStore g_PersonalStore;

#endif
