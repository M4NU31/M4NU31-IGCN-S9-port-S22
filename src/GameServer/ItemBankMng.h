//////////////////////////////////////////////////////////////////////
// ItemBankMng.h
// S22 Plugins\ItemBank.xml (dump CItemBankMng 1400A9110..1400AC130, object 1410A4A80): banks bought per character
// that keep a count of one basic item (jewels...), stored and withdrawn by count. Client FA:2B buy / upgrade,
// FA:2C store, FA:2D withdraw, FA:2A list; the ExDataServer keeps IGC_ItemBank (FC/00 load, FC/01 save).
#ifndef ITEMBANKMNG_H
#define ITEMBANKMNG_H

#pragma once

#include "prodef.h"

#define MAX_ITEM_BANK	300	// dump: bank type and character slots < 0x12C

enum ITEM_BANK_COIN_TYPE
{
	ITEM_BANK_COIN_FREE = -1,
	ITEM_BANK_COIN_ZEN = 0,
	ITEM_BANK_COIN_WCOIN = 1,
	ITEM_BANK_COIN_GOBLINPOINT = 2,
	ITEM_BANK_COIN_RUUD = 3,
};

struct ITEM_BANK_UPGRADE
{
	int iLevel;
	int iMaxItemCount;	// +4
	BYTE btCoinType;	// +8, 0xFF free
	int iPrice;	// +12
};

struct ITEM_BANK_DATA	// dump map value (+44 item, +46 level, +48 base count, +52 buy coin, +60 commission coin)
{
	bool bEnable;
	std::string strName;
	WORD wItemType;	// +44
	BYTE btItemLevel;	// +46
	int iBaseMaxItemCount;	// +48
	BYTE btPurchaseCoinType;	// +52, 0xFF free
	int iPurchasePrice;	// +56
	BYTE btCommissionCoinType;	// +60, 0xFF free
	int iCommissionValue;	// +64
	std::map<int, ITEM_BANK_UPGRADE> mapUpgrade;	// +72, by level
};

struct ITEM_BANK_INFO	// dump CItemBankInfo, 24 bytes per slot (PlayerData+85328)
{
	bool bEnable;	// +8
	int iType;	// +12
	int iLevel;	// +16
	int iCount;	// +20

	// S22 IGC.GameServer_R_dump.exe sub_1400A90E0: +8 = 0, qword +0xC = -1 (iType and iLevel = -1), +0x14 = 0
	void Clear() { this->bEnable = false; this->iType = -1; this->iLevel = -1; this->iCount = 0; }
	void Set(int iType, int iLevel, int iCount) { this->bEnable = true; this->iType = iType; this->iLevel = iLevel; this->iCount = iCount; }
};

#pragma pack (1)
struct PMSG_REQ_ITEMBANK	// C1 FA:2B buy / upgrade (value = level, 0 new), FA:2C store and FA:2D withdraw (value = count)
{
	PBMSG_HEAD2 h;
	int iType;	// 4
	int iValue;	// 8
};

struct PMSG_ANS_ITEMBANK_RESULT	// C1 FA:2B / FA:2C / FA:2D, dump 1400AAC60 / 1400AB530 / 1400ABFE0
{
	PBMSG_HEAD2 h;
	int iType;	// 4
	int iValue;	// 8 - level (2B) or item count (2C / 2D)
	int iResult;	// C
};

struct PMSG_ITEMBANK_LIST	// C2 FA:2A, dump 1400AA360
{
	PWMSG_HEAD2 h;
	BYTE btPad[3];
	int iCount;	// 8
};

struct PMSG_ITEMBANK_ENTRY	// 12 bytes per bought bank, from 0C
{
	int iType;	// 0
	int iLevel;	// 4
	int iCount;	// 8
};

struct PMSG_REQ_ITEMBANK_LOAD	// C1 FC:00 to the ExDataServer (EDS dump 14003BC20, IGC_LoadItemBankInfo)
{
	PBMSG_HEAD2 h;
	int aIndex;	// 4
	int iCharacterId;	// 8
};

struct PMSG_ANS_ITEMBANK_LOAD	// C2 FC:00 from the ExDataServer, entries of PMSG_ITEMBANK_ENTRY from 14
{
	PWMSG_HEAD2 h;
	BYTE btPad[3];
	int aIndex;	// 8
	int iCharacterId;	// C
	int iCount;	// 10
};

struct PMSG_REQ_ITEMBANK_SAVE	// C1 FC:01 to the ExDataServer (EDS dump 14003BD30, IGC_SaveItemBankInfo), one bank
{
	PBMSG_HEAD2 h;
	int iCharacterId;	// 4
	int iType;	// 8
	int iLevel;	// C
	int iCount;	// 10
};
#pragma pack ()

static_assert(sizeof(PMSG_REQ_ITEMBANK) == 12, "PMSG_REQ_ITEMBANK must be 12 bytes");
static_assert(sizeof(PMSG_ANS_ITEMBANK_RESULT) == 16, "PMSG_ANS_ITEMBANK_RESULT must be 16 bytes");
static_assert(sizeof(PMSG_ITEMBANK_LIST) == 12, "PMSG_ITEMBANK_LIST must be 12 bytes");
static_assert(sizeof(PMSG_ITEMBANK_ENTRY) == 12, "PMSG_ITEMBANK_ENTRY must be 12 bytes");
static_assert(sizeof(PMSG_REQ_ITEMBANK_LOAD) == 12, "PMSG_REQ_ITEMBANK_LOAD must be 12 bytes");
static_assert(sizeof(PMSG_ANS_ITEMBANK_LOAD) == 20, "PMSG_ANS_ITEMBANK_LOAD must be 20 bytes");
static_assert(sizeof(PMSG_REQ_ITEMBANK_SAVE) == 20, "PMSG_REQ_ITEMBANK_SAVE must be 20 bytes");

struct OBJECTSTRUCT;

class CItemBankMng
{
public:
	CItemBankMng();
	virtual ~CItemBankMng();

	void Load(LPSTR szFile);
	bool IsEnable() { return this->m_bEnable; }

	void GDReqLoad(int aIndex);	// dump 1400A9970, end of JGGetCharacterInfo
	void DGAnsLoad(PMSG_ANS_ITEMBANK_LOAD* lpMsg, int iSize);	// dump 1400A9B40
	void GCSendList(int aIndex);	// dump 1400AA360
	// iSize is the full reconstructed C1 frame length, including its header.
	void CGReqBuy(PMSG_REQ_ITEMBANK* lpMsg, int aIndex, int iSize);	// dump 1400AA470
	void CGReqStoreItem(PMSG_REQ_ITEMBANK* lpMsg, int aIndex, int iSize);	// dump 1400AACD0
	void CGReqWithdrawItem(PMSG_REQ_ITEMBANK* lpMsg, int aIndex, int iSize);	// dump 1400AB5A0

private:
	ITEM_BANK_DATA * GetBank(int iType);	// dump 1400AC050
	ITEM_BANK_UPGRADE * GetUpgrade(int iType, int iLevel);	// dump 1400AC0A0
	int GetMaxItemCount(ITEM_BANK_DATA * lpBank, int iType, int iLevel);
	ITEM_BANK_INFO * GetUserBank(OBJECTSTRUCT * lpObj, int iType);
	bool CheckUser(OBJECTSTRUCT * lpObj, int iType, ITEM_BANK_DATA ** lpBank, ITEM_BANK_INFO ** lpInfo, BYTE btSubCode);
	bool CheckInterface(OBJECTSTRUCT * lpObj, const char * szFunc);
	bool HasCurrency(OBJECTSTRUCT * lpObj, BYTE btCoinType, int iPrice);	// dump 1400AC130
	void ChargeUser(OBJECTSTRUCT * lpObj, BYTE btCoinType, int iPrice);	// dump CItemBankMng::ChargeUser
	void GDReqSave(OBJECTSTRUCT * lpObj, ITEM_BANK_INFO * lpInfo);
	void GCSendResult(int aIndex, BYTE btSubCode, int iType, int iValue, int iResult);

	bool m_bEnable;	// +8
	std::map<int, ITEM_BANK_DATA> m_mapBank;	// +16, by bank type
};

extern CItemBankMng g_ItemBankMng;

#endif
