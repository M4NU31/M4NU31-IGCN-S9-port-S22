//////////////////////////////////////////////////////////////////////
// PersonalStoreDS.h
// S22: CPersonalStoreDS of the dump (object g_PersonalStoreDS 1402B1430, RTTI .?AVCPersonalStoreDS@@, 0x1D048 bytes,
// 14005D4A0..1400657BA). Personal store (market) of S22: the stores and their offers live in the ExDataServer
// (tables IGC_PersonalStore_Info / _Offer / _Items / _Log / _ChangeName), one store per character, up to 20 offers
// of 1..5 items. ExDataServer head 7C (C2, subheads 00..16; 0E is only sent).
#ifndef PERSONALSTOREDS_H
#define PERSONALSTOREDS_H

#pragma once

#define MAX_PSTORE_OFFER			20		// 0x14
#define MAX_PSTORE_OFFER_ITEM		5
#define MAX_PSTORE_ITEM_INFO		15		// Client item bytes; five rows are echoed by7C:0C.
#define MAX_PSTORE_TITLE			45		// 0x2D
#define MAX_PSTORE_LIST_PAGE		40		// 0x28 pages of 7C:04 / 7C:05
#define MAX_PSTORE_LIST_PAGE_ENTRY	100		// 0x64 entries per page
#define PSTORE_SEND_BUFFER_SIZE		0x2000

enum PSTORE_LOG_TYPE	// IGC_PersonalStore_Log first column (14005EC00)
{
	PSTORE_LOG_ADD_OFFER = 1,		// 7C:02 mode 0
	PSTORE_LOG_WITHDRAW = 2,		// 7C:0B
	PSTORE_LOG_SOLD = 3,			// 7C:0D (buyer account / name in the row)
	PSTORE_LOG_CHANGE_PRICE = 4,	// 7C:02 mode 1
};

#pragma pack(push, 1)
// ---- memory of the ExDataServer ----
struct PSTORE_ITEM	// 0x30 bytes (IGC_PersonalStore_Items)
{
	int iItemID;					// +0x00 id (-1 empty, -2 decoded from the 9.5 tables)
	BYTE btType;					// +0x04 item_type
	BYTE btPad05;					// +0x05
	WORD wIndex;					// +0x06 item_index
	BYTE btLevel;					// +0x08 item_level
	BYTE btDurability;				// +0x09 item_durability
	BYTE btSkill;					// +0x0A item_skill
	BYTE btLuck;					// +0x0B item_luck
	BYTE btOption;					// +0x0C item_option
	BYTE btExcOption;				// +0x0D item_exc_option
	BYTE btSetOption;				// +0x0E item_set_option
	BYTE btOptionEx;				// +0x0F item_option_ex
	BYTE btJoHOption;				// +0x10 item_joh_option
	BYTE btSocket[5];				// +0x11 item_socket_1..5
	BYTE btSocketBonus;				// +0x16 item_socket_bonus
	BYTE btOptSlot[3];				// +0x17 item_optslot_1..3
	BYTE btPad1A[6];				// +0x1A
	INT64 i64Serial;				// +0x20 item_serial
	INT64 i64MuunExpire;			// +0x28 item_muun_expire
};
static_assert(sizeof(PSTORE_ITEM) == 0x30, "PSTORE_ITEM size");

struct PSTORE_OFFER	// 0x108 bytes (IGC_PersonalStore_Offer)
{
	int iOfferID;					// +0x00 id (-1 empty)
	BYTE btOfferType;				// +0x04 offer_type
	BYTE btValid;					// +0x05 0 while a withdrawal / purchase is pending
	BYTE btPad06[2];				// +0x06
	int iPriceMoney;				// +0x08 price_money
	int iPriceBless;				// +0x0C price_bless
	int iPriceSoul;					// +0x10 price_soul
	BYTE btPad14[4];				// +0x14
	PSTORE_ITEM m_Item[MAX_PSTORE_OFFER_ITEM];	// +0x18
};
static_assert(sizeof(PSTORE_OFFER) == 0x108, "PSTORE_OFFER size");

struct PSTORE_INFO	// 0x14F8 bytes (IGC_PersonalStore_Info), map key: lower case name
{
	int iStoreID;					// +0x00 id
	char szAccountID[MAX_ACCOUNT_LEN+1];	// +0x04 account
	char szName[MAX_ACCOUNT_LEN+1];	// +0x0F name
	char szTitle[MAX_PSTORE_TITLE];	// +0x1A store_title
	BYTE btPad47;					// +0x47
	int iOpen;						// +0x48 7C:03 type 1 (0 closed)
	int iOpenParam4C;				// +0x4C 7C:03 +0x45 (BYTE)
	int iCoinType;					// +0x50 7C:03 +0x48 (1..3 = coin with a limit on the GameServer, see 7C:15)
	int iServerIndex;				// +0x54 ExDataServer index of the GameServer of the open store (-1)
	PSTORE_OFFER m_Offer[MAX_PSTORE_OFFER];	// +0x58
};
static_assert(sizeof(PSTORE_INFO) == 0x14F8, "PSTORE_INFO size");

// ---- packets ----
struct PSTORE_ITEM_DATA	// 0x28 bytes, item of an offer in the packets
{
	BYTE btType;					// +0x00
	BYTE btPad01;					// +0x01
	WORD wIndex;					// +0x02
	BYTE btLevel;					// +0x04
	BYTE btDurability;				// +0x05
	BYTE btSkill;					// +0x06
	BYTE btLuck;					// +0x07
	BYTE btOption;					// +0x08
	BYTE btExcOption;				// +0x09
	BYTE btSetOption;				// +0x0A
	BYTE btOptionEx;				// +0x0B
	BYTE btJoHOption;				// +0x0C
	BYTE btSocket[5];				// +0x0D
	BYTE btSocketBonus;				// +0x12
	BYTE btOptSlot[3];				// +0x13
	BYTE btPad16[2];				// +0x16
	INT64 i64Serial;				// +0x18
	INT64 i64MuunExpire;			// +0x20
};
static_assert(sizeof(PSTORE_ITEM_DATA) == 0x28, "PSTORE_ITEM_DATA size");

struct PSTORE_OFFER_DATA	// 0xD8 bytes, offer with its items (7C:01 / 7C:02 / 7C:07)
{
	BYTE btOfferIndex;				// +0x00 0..19
	BYTE btOfferType;				// +0x01
	BYTE btPad02[2];				// +0x02
	int iPriceMoney;				// +0x04
	int iPriceBless;				// +0x08
	int iPriceSoul;					// +0x0C
	PSTORE_ITEM_DATA m_Item[MAX_PSTORE_OFFER_ITEM];	// +0x10
};
static_assert(sizeof(PSTORE_OFFER_DATA) == 0xD8, "PSTORE_OFFER_DATA size");

struct PSTORE_LIST_DATA	// 0x38 bytes, open store (7C:04)
{
	char szName[MAX_ACCOUNT_LEN+1];	// +0x00
	char szTitle[MAX_PSTORE_TITLE];	// +0x0B
};
static_assert(sizeof(PSTORE_LIST_DATA) == 0x38, "PSTORE_LIST_DATA size");

struct PSTORE_OFFER_SUMMARY_DATA	// 0x34 bytes, offer of an open store with its first item (7C:05 / 7C:06)
{
	char szName[MAX_ACCOUNT_LEN+1];	// +0x00 seller
	BYTE btOfferIndex;				// +0x0B
	BYTE btOfferType;				// +0x0C
	BYTE btPad0D[3];				// +0x0D
	int iPriceMoney;				// +0x10
	int iPriceBless;				// +0x14
	int iPriceSoul;					// +0x18
	BYTE btType;					// +0x1C first item (bytes +0x04..+0x19 of PSTORE_ITEM)
	BYTE btPad1D;					// +0x1D
	WORD wIndex;					// +0x1E
	BYTE btLevel;					// +0x20
	BYTE btDurability;				// +0x21
	BYTE btSkill;					// +0x22
	BYTE btLuck;					// +0x23
	BYTE btOption;					// +0x24
	BYTE btExcOption;				// +0x25
	BYTE btSetOption;				// +0x26
	BYTE btOptionEx;				// +0x27
	BYTE btJoHOption;				// +0x28
	BYTE btSocket[5];				// +0x29
	BYTE btSocketBonus;				// +0x2E
	BYTE btOptSlot[3];				// +0x2F
	BYTE btPad32[2];				// +0x32
};
static_assert(sizeof(PSTORE_OFFER_SUMMARY_DATA) == 0x34, "PSTORE_OFFER_SUMMARY_DATA size");

struct PSTORE_PET_DATA	// 0x20 bytes (7C:0F)
{
	WORD wItemCode;					// +0x00 type * 512 + index
	BYTE btItemPos;					// +0x02 0..4
	BYTE btPad03[5];				// +0x03
	INT64 i64Serial;				// +0x08
	BYTE btPetLevel;				// +0x10 Pet_Level
	BYTE btDurability;				// +0x11
	BYTE btPad12[6];				// +0x12
	INT64 i64PetExp;				// +0x18 Pet_Exp
};
static_assert(sizeof(PSTORE_PET_DATA) == 0x20, "PSTORE_PET_DATA size");

struct PSTORE_HARMONY_DATA	// 0x20 bytes (7C:10)
{
	BYTE btPos;						// +0x00 offer index (type 1) / item index (type 2)
	BYTE btPad01[7];				// +0x01
	INT64 i64Serial;				// +0x08
	BYTE btOpt1;					// +0x10 Opt1
	BYTE btPad11;					// +0x11
	WORD wOpt1Value;				// +0x12
	BYTE btOpt2;					// +0x14
	BYTE btPad15;					// +0x15
	WORD wOpt2Value;				// +0x16
	BYTE btOpt3;					// +0x18
	BYTE btPad19;					// +0x19
	WORD wOpt3Value;				// +0x1A
	BYTE btPad1C[4];				// +0x1C
};
static_assert(sizeof(PSTORE_HARMONY_DATA) == 0x20, "PSTORE_HARMONY_DATA size");

struct PSTORE_PENTAGRAM_DATA	// 0x12 bytes (7C:11 / 7C:12)
{
	BYTE btPad00;					// +0x00
	BYTE btJewelIndex;				// +0x01
	BYTE btMainAttribute;			// +0x02
	BYTE btItemType;				// +0x03
	WORD wItemIndex;				// +0x04
	BYTE btJewelLevel;				// +0x06
	BYTE btRank[5][2];				// +0x07 RankN, RankNLevel
	BYTE btSetOption;				// +0x11
};
static_assert(sizeof(PSTORE_PENTAGRAM_DATA) == 0x12, "PSTORE_PENTAGRAM_DATA size");

struct PSTORE_WINGCORE_DATA	// 7 bytes (7C:13 / 7C:14)
{
	BYTE btPad00;					// +0x00
	BYTE btCoreIndex;				// +0x01
	WORD wItemType;					// +0x02
	BYTE btCoreLevel;				// +0x04
	BYTE btOption1;					// +0x05
	BYTE btOption2;					// +0x06
};
static_assert(sizeof(PSTORE_WINGCORE_DATA) == 7, "PSTORE_WINGCORE_DATA size");

struct SDHP_REQ_PSTORE_HEAD	// common part of the GS -> ExDataServer requests 7C:00..0C, 0F..11, 13
{
	PWMSG_HEAD2 h;					// +0x00
	BYTE btPad05[3];				// +0x05
	int iUserIndex;					// +0x08
	char szName[MAX_ACCOUNT_LEN+1];	// +0x0C (7C:00 account)
};

struct SDHP_REQ_PSTORE_INFO	// C2 7C:00 (14003B340)
{
	PWMSG_HEAD2 h;					// +0x00
	BYTE btPad05[3];				// +0x05
	int iUserIndex;					// +0x08
	char szAccountID[MAX_ACCOUNT_LEN+1];	// +0x0C
	char szName[MAX_ACCOUNT_LEN+1];	// +0x17
	BYTE btPad22[2];				// +0x22
	int iCharacterID;				// +0x24
};

struct SDHP_REQ_PSTORE_SELLER	// C2 7C:07 / 7C:08 / 7C:09 (14003AEA0 / 14003AF00 / 14003B100)
{
	PWMSG_HEAD2 h;					// +0x00
	BYTE btPad05[3];				// +0x05
	int iUserIndex;					// +0x08
	char szName[MAX_ACCOUNT_LEN+1];	// +0x0C
	char szSellerName[MAX_ACCOUNT_LEN+1];	// +0x17
	BYTE btOfferIndex;				// +0x22 (7C:08 / 7C:09)
};

struct SDHP_REQ_PSTORE_ADD_OFFER	// C2 7C:02 (14003B170)
{
	PWMSG_HEAD2 h;					// +0x00
	BYTE btPad05[3];				// +0x05
	int iUserIndex;					// +0x08
	char szName[MAX_ACCOUNT_LEN+1];	// +0x0C
	BYTE btOfferIndex;				// +0x17
	BYTE btOfferType;				// +0x18
	BYTE btMode;					// +0x19 0 add, 1 change price
	BYTE btPad1A[2];				// +0x1A
	BYTE btData1C[20];				// +0x1C echoed in the answer
	int iPriceMoney;				// +0x30
	int iPriceBless;				// +0x34
	int iPriceSoul;					// +0x38
	BYTE btItemCount;				// +0x3C
	BYTE btPad3D[3];				// +0x3D
	PSTORE_ITEM_DATA m_Item[MAX_PSTORE_OFFER_ITEM];	// +0x40
};

struct SDHP_REQ_PSTORE_STATE	// C2 7C:03 (14003B2E0)
{
	PWMSG_HEAD2 h;					// +0x00
	BYTE btPad05[3];				// +0x05
	int iUserIndex;					// +0x08
	char szName[MAX_ACCOUNT_LEN+1];	// +0x0C
	BYTE btType;					// +0x17 0 close, 1 open, 2 title
	char szTitle[MAX_PSTORE_TITLE];	// +0x18
	BYTE btOpenParam;				// +0x45
	BYTE btPad46[2];				// +0x46
	int iCoinType;					// +0x48
};

struct SDHP_REQ_PSTORE_SEARCH	// C2 7C:06 (14003AE30)
{
	PWMSG_HEAD2 h;					// +0x00
	BYTE btPad05[3];				// +0x05
	int iUserIndex;					// +0x08
	char szName[MAX_ACCOUNT_LEN+1];	// +0x0C
	BYTE btPad17[0x41];				// +0x17
	int iCount;						// +0x58
	WORD wItemCode[1];				// +0x5C (iCount entries, type * 512 + index)
};

struct SDHP_REQ_PSTORE_WITHDRAW	// C2 7C:0A (14003B220)
{
	PWMSG_HEAD2 h;					// +0x00
	BYTE btPad05[3];				// +0x05
	int iUserIndex;					// +0x08
	char szName[MAX_ACCOUNT_LEN+1];	// +0x0C
	BYTE btOfferIndex;				// +0x17
	int iItemCount;					// +0x18
	BYTE btData1C[0x4B];			// +0x1C echoed in the answer
	BYTE btPad67;					// +0x67
	int iPriceMoney;				// +0x68
	int iPriceBless;				// +0x6C
	int iPriceSoul;					// +0x70
};

struct SDHP_REQ_PSTORE_WITHDRAW_RESULT	// C2 7C:0B (14003B290)
{
	PWMSG_HEAD2 h;					// +0x00
	BYTE btPad05[3];				// +0x05
	int iUserIndex;					// +0x08
	char szName[MAX_ACCOUNT_LEN+1];	// +0x0C
	BYTE btOfferIndex;				// +0x17
	BYTE btRestore;					// +0x18 1: withdrawal failed, offer valid again
};

struct SDHP_REQ_PSTORE_BUY	// C2 7C:0C (14003AF70), also +0x0C of 7C:15 and +0x10 of 7C:16
{
	PWMSG_HEAD2 h;					// +0x00
	BYTE btPad05[3];				// +0x05
	int iUserIndex;					// +0x08
	char szName[MAX_ACCOUNT_LEN+1];	// +0x0C buyer
	char szSellerName[MAX_ACCOUNT_LEN+1];	// +0x17
	BYTE btOfferIndex;				// +0x22
	BYTE btPad23;					// +0x23
	int iItemCount;					// +0x24
	BYTE btData28[0x4B];			// +0x28 echoed in the answer
	BYTE btPad73;					// +0x73
	int iPriceMoney;				// +0x74
	int iPriceBless;				// +0x78
	int iPriceSoul;					// +0x7C
	int iGremorySpace;				// +0x80 Gremory Case slots needed by the seller
	int iCoinType;					// +0x84
	int iCoinAmount;				// +0x88
};
static_assert(sizeof(SDHP_REQ_PSTORE_BUY) == 0x8C, "SDHP_REQ_PSTORE_BUY size");

struct SDHP_REQ_PSTORE_BUY_RESULT	// C2 7C:0D (14003B040)
{
	PWMSG_HEAD2 h;					// +0x00
	char szName[MAX_ACCOUNT_LEN+1];	// +0x05 buyer
	char szSellerName[MAX_ACCOUNT_LEN+1];	// +0x10
	BYTE btPad1B;					// +0x1B
	int iPriceMoney;				// +0x1C
	int iPriceBless;				// +0x20
	int iPriceSoul;					// +0x24
	BYTE btOfferIndex;				// +0x28
	BYTE btCancel;					// +0x29 1: purchase failed, offer valid again
	BYTE btPad2A[2];				// +0x2A original GS sends44 bytes, including this zero tail
};

struct SDHP_REQ_PSTORE_PET_INFO	// C2 7C:0F (14003B3D0)
{
	PWMSG_HEAD2 h;					// +0x00
	BYTE btPad05[3];				// +0x05
	int iUserIndex;					// +0x08
	char szName[MAX_ACCOUNT_LEN+1];	// +0x0C
	BYTE btPad17;					// +0x17
	int iParam;						// +0x18
	BYTE btOfferIndex;				// +0x1C
};

struct SDHP_REQ_PSTORE_HARMONY_INFO	// C2 7C:10 (14003B420)
{
	PWMSG_HEAD2 h;					// +0x00
	BYTE btPad05[3];				// +0x05
	int iUserIndex;					// +0x08
	BYTE btType;					// +0x0C 0 first item of an offer, 1 first items of the store, 2 items of an offer
	char szName[MAX_ACCOUNT_LEN+1];	// +0x0D
	BYTE btOfferIndex;				// +0x18
};

struct SDHP_REQ_PSTORE_SOCKET_INFO	// C2 7C:11 pentagram / 7C:13 wing core (14003B490 / 14003B570)
{
	PWMSG_HEAD2 h;					// +0x00
	BYTE btPad05[3];				// +0x05
	int iUserIndex;					// +0x08
	char szName[MAX_ACCOUNT_LEN+1];	// +0x0C seller
	BYTE btPad17;					// +0x17
	int iCount;						// +0x18
	BYTE btIndex[1];				// +0x1C (iCount entries)
};

struct SDHP_REQ_PSTORE_SOCKET_MOVE	// C2 7C:12 pentagram / 7C:14 wing core (14003B4E0 / 14003B5C0)
{
	PWMSG_HEAD2 h;					// +0x00
	char szName[MAX_ACCOUNT_LEN+1];	// +0x05 buyer
	char szSellerName[MAX_ACCOUNT_LEN+1];	// +0x10
	BYTE btPad1B[5];				// +0x1B
	BYTE btOldIndex[5];				// +0x20 indexes of the seller (0xFE / 0xFF none)
	BYTE btNewIndex[5];				// +0x25 indexes of the buyer
};

struct SDHP_REQ_PSTORE_DELETE	// C2 7C:15 GS -> ExDataServer (14003B650), character deleted
{
	PWMSG_HEAD2 h;					// +0x00
	char szName[MAX_ACCOUNT_LEN+1];	// +0x05
};

struct SDHP_PSTORE_COIN_CHECK	// C2 7C:15 ExDataServer -> GS of the seller, 0x98 bytes (140061110)
{
	PWMSG_HEAD2 h;					// +0x00
	BYTE btPad05[3];				// +0x05
	int iServerIndex;				// +0x08 original buyer backend; SDK opaque check ID, echoed unchanged by GS
	BYTE btBuy[0x8C];				// +0x0C SDHP_REQ_PSTORE_BUY
};
static_assert(sizeof(SDHP_PSTORE_COIN_CHECK) == 0x98, "SDHP_PSTORE_COIN_CHECK size");

struct SDHP_PSTORE_COIN_CHECK_RESULT	// C2 7C:16 GS of the seller -> ExDataServer (140061630)
{
	PWMSG_HEAD2 h;					// +0x00
	BYTE btPad05[3];				// +0x05
	int iServerIndex;				// +0x08
	BYTE btResult;					// +0x0C 1: the seller can receive the coins
	BYTE btPad0D[3];				// +0x0D
	SDHP_REQ_PSTORE_BUY Buy;		// +0x10
};

// C2:7C:0C ExDataServer -> buyer GameServer, 344 bytes (S22 sub_140061110 / sub_140061630).
// Prices are signed32 currency/jewel units; btItemCount is0..5 and each transmitted item occupies40 bytes.
struct PSTORE_ANS_BUY
{
	PWMSG_HEAD2 h;					// C2:7C:0C, +0x00
	BYTE btPad05[3];				// +0x05
	int iUserIndex;					// +0x08
	char szName[MAX_ACCOUNT_LEN+1];	// +0x0C buyer
	char szSellerName[MAX_ACCOUNT_LEN+1];	// +0x17
	BYTE btOfferIndex;				// +0x22
	BYTE btPad23[5];				// +0x23
	BYTE btItemInfo[MAX_PSTORE_OFFER_ITEM][MAX_PSTORE_ITEM_INFO];			// +0x28
	BYTE btPad73;					// +0x73
	int iPriceMoney;				// +0x74
	int iPriceBless;				// +0x78
	int iPriceSoul;					// +0x7C
	int iCoinType;					// +0x80 result 100 / 101: coin type of the store
	int iChannel;					// +0x84 result 100: ServerCode % 20 + 1 of the GameServer of the store
	BYTE btResult;					// +0x88 1 ok, 0 data changed, 3 store closed, 6 Gremory Case of the seller full, 100 other channel, 101 coin limit
	BYTE btItemCount;				// +0x89
	BYTE btPad8A[6];				// +0x8A
	PSTORE_ITEM_DATA m_Item[MAX_PSTORE_OFFER_ITEM];	// +0x90
};

#pragma pack(pop)

// Local RAM-only pre-payment context. GS sub_1404687A0 echoes the full
// 32-bit outer value and Buy bytes without interpreting that value as an index.
// SDK uses it as a non-reused positive check ID (>MAX_SERVER), not a new field.
// No offer/payment is reserved here. Down erases contexts before slot reuse.
struct PSTORE_PENDING_COIN_CHECK
{
	int iBuyerServerIndex;
	int iSellerServerIndex;
	SDHP_REQ_PSTORE_BUY Buy;
};

// Local ownership of an actual reserved offer. No wire field or timeout.
// An unconfirmed buyer disconnect clears only its route; the offer stays closed
// because a previously accepted reply might already have debited/delivered.
// Confirmed sales can finish when the seller requests its store again. A TRUE
// payout send is not an ACK; the ambiguous post-send/crash cases are not retried.
struct PSTORE_PENDING_BUY
{
	int iBuyerServerIndex;
	int iOfferID;
	int iPriceMoney;
	int iPriceBless;
	int iPriceSoul;
	char szBuyerName[MAX_ACCOUNT_LEN + 1];
	char szSellerName[MAX_ACCOUNT_LEN + 1];
	char szSellerAccountID[MAX_ACCOUNT_LEN + 1];
	BYTE btOfferIndex;
	bool bBuyerConfirmed;
	bool bDatabaseCommitted;
};

class CPersonalStoreDS
{
public:
	CPersonalStoreDS();					// 14005D4A0
	virtual ~CPersonalStoreDS();		// 14005D530 / 14005D5D0

	void Init();						// 14005D660
	void LoadAllStores();				// 14005D760
	void ConvertOldData();				// 14005E100 (9.5 IGC_PStore_*_old tables)
	BOOL InsertLog(int iType, char * szName, char * szBuyerName, BYTE btOfferIndex);	// 14005EC00
	void ServerDown(int aIndex);		// 14005F010
	void ChangeName(int iCharacterID);	// 14005F0D0
	PSTORE_INFO * GetStore(char * szName);	// 14005F7E0
	PSTORE_OFFER * GetOffer(char * szName, BYTE btOfferIndex);	// 14005F990
	PSTORE_INFO * AddStore(char * szAccountID, char * szName);	// 14005FA10
	void DeleteStore(char * szName);	// 14005FD00 (7C:15)
	BYTE AddOffer(char * szName, BYTE btOfferIndex, BYTE btOfferType, int iPriceMoney, int iPriceBless, int iPriceSoul, int iItemCount, PSTORE_ITEM_DATA * lpItem);	// 140064370
	BYTE DeleteOffer(char * szName, BYTE btOfferIndex);	// 140064890
	BYTE SetOfferPrice(char * szName, BYTE btOfferIndex, int iPriceMoney, int iPriceBless, int iPriceSoul);	// 1400649E0
	BYTE SetOfferValid(char * szName, BYTE btOfferIndex, BYTE btValid);	// 140064AB0
	BYTE SetStoreState(char * szName, BYTE btType, int aIndex, int iCoinType, char * szTitle, int iOpenParam);	// 140064B50
	int GetStoreOpen(char * szName);	// 140064C70
	int GetStoreServerIndex(char * szName);	// 140064CE0
	BOOL IsServerConnected(int aIndex);	// 140064D50
	int GetOfferCount(char * szName);	// 140064DA0
	int GetGremoryCaseSpace(char * szAccountID, char * szName);	// 140064F20

	// ---- 7C handlers ----
	void GDReqStoreInfo(int aIndex, char * szAccountID, char * szName, int iUserIndex, int iCharacterID);	// 7C:00 1400626D0
	void GDReqStoreOffers(int aIndex, char * szName, int iUserIndex);	// 7C:01 140061990
	void GDReqAddOffer(int aIndex, char * szName, int iUserIndex, BYTE btOfferIndex, BYTE btOfferType, BYTE btMode, BYTE * lpData1C,
		int iPriceMoney, int iPriceBless, int iPriceSoul, BYTE btItemCount, PSTORE_ITEM_DATA * lpItem);	// 7C:02 140061EA0
	void GDReqStoreState(int aIndex, char * szName, int iUserIndex, BYTE btType, BYTE btOpenParam, int iCoinType, char * szTitle);	// 7C:03 1400625A0
	void GDReqStoreList(int aIndex, char * szName, int iUserIndex);	// 7C:04 140060100
	void GDReqOfferList(int aIndex, char * szName, int iUserIndex);	// 7C:05 1400603B0
	void GDReqOfferSearch(int aIndex, char * szName, int iUserIndex, int iCount, WORD * lpItemCode);	// 7C:06 140060780
	void GDReqSellerOffers(int aIndex, char * szName, int iUserIndex, char * szSellerName);	// 7C:07 140060BB0
	void GDReqOfferDetail(int aIndex, char * szName, int iUserIndex, char * szSellerName, BYTE btOfferIndex);	// 7C:08 140060EC0
	void GDReqMyOfferDetail(int aIndex, char * szName, int iUserIndex, char * szSellerName, BYTE btOfferIndex);	// 7C:09 140061C50
	void GDReqWithdraw(int aIndex, char * szName, int iUserIndex, BYTE btOfferIndex, BYTE * lpData1C, int iItemCount,
		int iPriceMoney, int iPriceBless, int iPriceSoul);	// 7C:0A 140062270
	void GDReqWithdrawResult(char * szName, BYTE btOfferIndex, BYTE btRestore);	// 7C:0B 140062530
	void GDReqBuy(int aIndex, char * szName, int iUserIndex, char * szSellerName, BYTE btOfferIndex, BYTE * lpItemInfo, int iCoinType,
		int iItemCount, int iPriceMoney, int iPriceBless, int iPriceSoul, int iGremorySpace, int iCoinAmount, SDHP_REQ_PSTORE_BUY * lpRequest, int bCoinChecked);	// 7C:0C 140061110
	void GDReqBuyResult(int iBuyerServerIndex, char * szName, char * szSellerName, BYTE btOfferIndex, int iPriceMoney, int iPriceBless, int iPriceSoul, BYTE btCancel);	// 7C:0D 140061850
	void GDReqPetInfo(int aIndex, int iUserIndex, char * szName, int iParam, BYTE btOfferIndex);	// 7C:0F 140062830
	void GDReqHarmonyInfo(int aIndex, int iUserIndex, char * szName, BYTE btType, BYTE btOfferIndex);	// 7C:10 140062BF0
	void GDReqPentagramInfo(int aIndex, int iUserIndex, char * szName, int iCount, BYTE * lpIndex);	// 7C:11 140063390
	void GDReqPentagramMove(int aIndex, char * szName, char * szSellerName, BYTE * lpOldIndex, BYTE * lpNewIndex);	// 7C:12 140063720
	void GDReqWingCoreInfo(int aIndex, int iUserIndex, char * szName, int iCount, BYTE * lpIndex);	// 7C:13 140063B10
	void GDReqWingCoreMove(int aIndex, char * szName, char * szSellerName, BYTE * lpOldIndex, BYTE * lpNewIndex);	// 7C:14 140063D40
	void GDAnsCoinCheck(int iSellerServerIndex, SDHP_PSTORE_COIN_CHECK_RESULT * lpMsg, int iSize);	// 7C:16 140061630

	// Local settlement helpers. EX entry owns m_UserDataLock; each helper
	// additionally owns/re-enters m_cs. SQL uses the existing store connection.
	BOOL DeleteOfferRows(PSTORE_OFFER* lpOffer);
	BOOL CompletePendingBuy(PSTORE_PENDING_BUY* lpBuy);
	void RetryPendingSales(char* szSellerName);

	// Local response for an abandoned pre-payment check; requires m_cs.
	void SendCoinCheckFailure(const PSTORE_PENDING_COIN_CHECK* lpCheck);

	bool m_bLoaded;						// +0x00008 (never set by the dump)
	std::map<std::string, PSTORE_INFO> m_mapStore;	// +0x00010
	CRITICAL_SECTION m_cs;				// +0x00020
	CQuery m_DBQuery[4];				// +0x00048 (0: stores / log, 1: offers, 2: items, 3: not used)

	// Monotonic IDs never wrap or recycle in this DS lifetime. Exhaustion
	// rejects the check without reserving an offer; no wire size changes.
	int m_iNextCoinCheck;
	std::map<int, PSTORE_PENDING_COIN_CHECK> m_PendingCoinChecks;
	std::map<std::pair<std::string, BYTE>, PSTORE_PENDING_BUY> m_PendingBuys;
};

extern CPersonalStoreDS g_PersonalStoreDS;

bool GDPersonalStoreProtocol(int aIndex, LPBYTE aRecv, int iSize);	// C2 7C dispatch of 14002F950

#endif
