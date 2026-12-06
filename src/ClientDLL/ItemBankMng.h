//////////////////////////////////////////////////////////////////////
// ItemBankMng.h
// S22 item bank data, dump IGC.dll 22.1.1.0 T4: RTTI CItemBankMng (vftable 10E8688C, object 10F9A608) with the banks of
// ItemBank.bmd, and RTTI CItemBankInfo (vftable 10E866AC): the 300 banks of the character (array 10F98E98, 20 bytes each)
// sent by the GS (C2 FA:2A list, C1 FA:2B purchase / upgrade, FA:2C deposit, FA:2D withdraw).
//
// Init 10D37770 (virtualized) reads .\Data\Local\ItemBank.bmd. Its loader is rebuilt here from the evidence outside the VM:
// the strings it uses (10E866B4..10E86840, in this order: path, "ItemBank.bmd file not found", "ItemBank.bmd file
// corrupted", ItemBank, BankList, Bank, Enable, Name, Type, ItemCat, ItemIndex, ItemLevel, BaseMaxItemCount,
// PurchaseCoinType, PurchasePrice, TextColor, default "255;255;255", Withdraw, CommissionCoinType, CommissionValue,
// UpgradeList, Upgrade, Level, MaxItemCount, CoinType, Price, TextColor, "255;255;255", then the stoi errors), the boost
// tokenizer kept in the object (10D36D40 / 10D39530 / 10D395A0: the "R;G;B" colors) and the readers of the bank map
// (10D376B0 / 10D37700 / 10D37680, UIItemBank). The root Enable / Password (ServerInfo editor) are not read: no string.
// The handling of a missing / corrupted file follows the native XML loaders (message and exit); it is not verified
// against the VM.
#ifndef ITEMBANKMNG_H
#define ITEMBANKMNG_H

#include <map>

#define ITEM_BANK_FILE				".\\Data\\Local\\ItemBank.bmd"	// dump 10E866B4
#define MAX_ITEM_BANK_INFO			300			// dump 10F98E98..10F9A608 (20 bytes each)
#define ITEM_BANK_TEXT_COLOR		"255;255;255"	// dump 10E867B4 / 10E86840
#define ITEM_BANK_COIN_FREE			0xFF		// dump 10D37540: coin type -1 of the file

// dump 10D37620: the coin of a price (byte of the file, -1 free)
enum eItemBankCoin
{
	ITEM_BANK_COIN_ZEN = 0,
	ITEM_BANK_COIN_WCOIN = 1,
	ITEM_BANK_COIN_GOBLIN_POINT = 2,
	ITEM_BANK_COIN_RUUD = 3,
};

// dump 10D37620 / UIItemBank: CustomText texts of the section ItemBank (LANGUAGE_ITEM_BANK)
enum eItemBankText
{
	ITEM_BANK_TEXT_TITLE = 0,
	ITEM_BANK_TEXT_OPTIONS = 1,
	ITEM_BANK_TEXT_CONFIRM = 2,
	ITEM_BANK_TEXT_DEPOSIT_TO = 3,
	ITEM_BANK_TEXT_WITHDRAW_FROM = 4,
	ITEM_BANK_TEXT_SUBTITLE = 5,
	ITEM_BANK_TEXT_ITEM_NAME = 6,
	ITEM_BANK_TEXT_AMOUNT = 7,
	ITEM_BANK_TEXT_WITHDRAW_DEPOSIT = 8,
	ITEM_BANK_TEXT_LEVEL = 9,
	ITEM_BANK_TEXT_NAME = 10,
	ITEM_BANK_TEXT_SLOTS = 11,
	ITEM_BANK_TEXT_PRICE = 12,
	ITEM_BANK_TEXT_SLASH = 13,
	ITEM_BANK_TEXT_NEW = 14,
	ITEM_BANK_TEXT_ARROW = 15,
	ITEM_BANK_TEXT_ZEN = 16,			// 16..19: eItemBankCoin + 16
	ITEM_BANK_TEXT_FREE = 20,
	ITEM_BANK_TEXT_INVALID_COIN = 21,
	ITEM_BANK_TEXT_BUY = 22,
	ITEM_BANK_TEXT_PURCHASE_ERROR = 23,	// 23..29: S2C FA:2B results -1..-7
	ITEM_BANK_TEXT_DEPOSIT_ERROR = 30,	// 30..33: S2C FA:2C results -1..-4
	ITEM_BANK_TEXT_WITHDRAW_ERROR = 34,	// 34..36: S2C FA:2D results -1..-3
	ITEM_BANK_TEXT_LACKING = 37,		// S2C FA:2D result -4, "%s" = commission
	ITEM_BANK_TEXT_PURCHASE = 38,
	ITEM_BANK_TEXT_MESSAGE = 39,
	ITEM_BANK_TEXT_WITHDRAWAL = 40,
	ITEM_BANK_TEXT_COMMISSION = 41,		// "%s" = commission
	ITEM_BANK_TEXT_NO_COMMISSION = 42,
	ITEM_BANK_TEXT_FREE_BANK = 43,
	ITEM_BANK_TEXT_WITHDRAW_FEE = 44,	// "%s" = commission
};

// dump 10D37700 (value of the upgrade map, 0x14 bytes)
struct ITEM_BANK_UPGRADE
{
	int iLevel;				// +0x00 Level
	int iMaxItemCount;		// +0x04 MaxItemCount
	BYTE btCoinType;		// +0x08 CoinType (eItemBankCoin, 0xFF free)
	int iPrice;				// +0x0C Price
	BYTE btTextColor[3];	// +0x10 TextColor R, G, B
};

// dump 10D376B0 (value of the bank map, 0x44 bytes)
struct ITEM_BANK_DATA
{
	bool bEnable;					// +0x00 Enable (the options tab lists only the enabled banks)
	std::string strName;			// +0x04 Name
	int iType;						// +0x1C Type
	WORD wItem;						// +0x20 ItemCat * 512 + ItemIndex
	BYTE btItemLevel;				// +0x22 ItemLevel
	int iBaseMaxItemCount;			// +0x24 BaseMaxItemCount
	BYTE btPurchaseCoinType;		// +0x28 PurchaseCoinType
	int iPurchasePrice;				// +0x2C PurchasePrice
	BYTE btCommissionCoinType;		// +0x30 Withdraw CommissionCoinType
	int iCommissionValue;			// +0x34 Withdraw CommissionValue
	BYTE btTextColor[3];			// +0x38 TextColor R, G, B
	std::map<int, ITEM_BANK_UPGRADE> Upgrade;	// +0x3C UpgradeList by Level
};

// A bank of the character (dump 10D36CB0 constructor, 10D36D00 Clear, 10D36D20 Set)
class CItemBankInfo
{
public:
	CItemBankInfo();										// dump 10D36CB0
	virtual ~CItemBankInfo();								// dump 10D36CD0 / 10D36CE0

	void Clear();											// dump 10D36D00
	void Set(int iType, int iLevel, int iCount);			// dump 10D36D20

	bool m_bUsed;				// +0x04
	int m_iType;				// +0x08 Type of the bank (-1)
	int m_iLevel;				// +0x0C upgrade level, 0 base (-1)
	int m_iCount;				// +0x10 items stored
};

class CItemBankMng
{
public:
	CItemBankMng();											// dump 10D372D0
	virtual ~CItemBankMng();								// dump 10D37490 / 10D37520

	void Init();											// dump 10D37770 (virtualized, rebuilt loader)
	ITEM_BANK_DATA* GetBank(int iType);						// dump 10D376B0
	ITEM_BANK_UPGRADE* GetUpgrade(int iType, int iLevel);	// dump 10D37700
	bool GetCommission(int iType, BYTE* lpCoinType, int* lpValue);	// dump 10D37680
	std::string GetPriceText(int iValue, BYTE btCoinType);	// dump 10D37540
	static std::string GetCoinText(BYTE btCoinType);		// dump 10D37620
	void UpdateWindow();									// dump 10D38B70

	static CItemBankInfo* FindInfo(int iType);				// inlined loops of GameProtocol 10D78DE0 / 10D79030 / 10D791F0
	static void ReadColor(const char* lpszText, BYTE* lpColor);	// local part of 10D37770 (boost tokenizer 10D36D40)

	std::map<int, ITEM_BANK_DATA> m_Bank;					// +0x04 banks of ItemBank.bmd by Type
	// +0x0C: boost::char_separator of the color parser (10D36D40), no other reader
};

extern CItemBankInfo gItemBankInfo[MAX_ITEM_BANK_INFO];	// dump 10F98E98
extern CItemBankMng gItemBankMng;						// dump 10F9A608

#endif
