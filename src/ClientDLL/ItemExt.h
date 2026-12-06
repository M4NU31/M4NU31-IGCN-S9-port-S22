//////////////////////////////////////////////////////////////////////
// ItemExt.h
// S22 item patches of the main, dump IGC.dll 22.1.1.0 T4: RTTI CItemExt (vftable 10E8B2D0), object 10FD9F88 (0x90 bytes).
//
// Init (10D74020): texts 1/3 and 1/4 of CLanguage for the items with the level 4 / 5 names, NOPs / short jumps / hooks in
// the item code of the main (level jump, item 0xE0 / 0xA0 cases, item 0x1A6A, level names, price rates, item checks),
// [Test] Key1 -> the slot decoration effects of the socket window (Lua SetSlotDecoEffect), and RelocateTables (10D749A0):
// four item tables of the main (0xB7E8BC8, 0xB7EB440, 0xB7EB3A0, 0xB7EB4E0) moved to the 80 entry tables of the DLL
// (every reference of the main code rewritten, the 17 inline clears of the main replaced by ClearTables 10D74370).
// C2 FA:A4 (10D7A360, GS GCSendRareItemPriceInfo) writes the jewel prices into the main and the price rates (+0x50).
// The item tooltip of the main (jmp 0xC92043 -> 10D74E50, jmp 0xC9120F -> 10D74E80) gets the option lines of
// CItemStaticOption and CExtendedOption (ApplyTooltipOptions 10D752F0); CItemStaticOption joins them into the text.
//
// C1 FA:A1 (10D7C430, VM, emulated with _port\tools\emu\t_fa_a1_map.py: one field of the GS PMSG_CLIENT_CONFIG per run)
// calls the setters of the client config: +0x48..+0x4D, the floats +0x70..+0x88 ([HPRecovery] OptionLevel1..7, read by
// CItemStaticOption::ApplyHPRecoveryRate 10D43C90), +0x8C and the main patches 10D73F20..10D754F0 (10D754F0 installs 10D75370 / 10D75400 / 10D753D0).
// SetItemText (10D755B0), GetExcellentCode (10D74650) and GetSetTier (10D74870) are used by CItemSellSystem.
#ifndef ITEMEXT_H
#define ITEMEXT_H

#include "protocol.h"

#define MAX_ITEMEXT_RELOCATE		17		// dump 10D73DF0: inline clears of the relocated tables
#define MAX_ITEMEXT_TABLE			80		// dump 10D755B5: entries of the relocated tables
#define ITEMEXT_TABLE_TEXT			255		// dump 10D755C2: bytes of one text entry
#define MAX_ITEMEXT_PRICE_RATE		8		// dump 10D7A410..10D7A46B
#define MAX_SLOT_DECO				41		// dump 10D75039: slots 0..40 of SetSlotDecoEffect

#define MAIN_SLOT_LEVEL_OBJECT		0x0209134C	// object of MAIN_SLOT_LEVEL (thiscall, returns the level of the hero)
#define MAIN_SLOT_LEVEL				0x007423A1
#define MAIN_SLOT_BASE_LEVEL		0x022362B4	// int: first level of the slot unlocks (+100 / +200 the next ones)
#define MAIN_ITEM_CHECK				0x0069C2E0	// bool __thiscall (item, n)
#define MAIN_ITEM_CHECK2			0x0069C323	// bool __thiscall (object, n)

#pragma pack(1)
struct PMSG_ITEM_PRICE_RECV	// C2 FA:A4 GS -> client (GS PMSG_RAREITEMPIRCESEND, 84 bytes)
{
	PWMSG_HEAD2 h;
	BYTE btItemSellPriceDivisor;	// +5 -> byte 0x146AE6F
	BYTE btPad[2];
	int iJewelOfBlessPrice;			// +0x08 -> 0x1468FDD
	int iJewelOfSoulPrice;			// +0x0C -> 0x1469002
	int iJewelOfChaosPrice;			// +0x10 -> 0x1469027
	int iJewelOfLifePrice;			// +0x14 -> 0x146904C
	int iJewelOfCreationPrice;		// +0x18 -> 0x1469071
	int iCrestOfMonarchPrice;		// +0x1C -> 0x1469180
	int iLochFeatherPrice;			// +0x20 -> 0x1469172
	int iJewelOfGuardianPrice;		// +0x24 -> 0x14699E4
	int iWereRabbitEggPrice;		// +0x28 -> 0x14692D8
	int iItem12_288BuyPrice;		// +0x2C -> 0x1469E49
	int iItem12_288SellPrice;		// +0x30 -> 0x146B732
	float fPriceRate[MAX_ITEMEXT_PRICE_RATE];	// +0x34 -> CItemExt +0x50 (the GS sends 0: keys read by virtualized code)
};
#pragma pack()

static_assert(sizeof(PMSG_ITEM_PRICE_RECV) == 84, "PMSG_ITEM_PRICE_RECV must be 84 bytes");

class CItemExt
{
public:
	CItemExt();				// dump 10D73DF0
	virtual ~CItemExt();	// dump 10D73E80

	void Init();			// dump 10D74020
	void GCItemPriceRecv(PMSG_ITEM_PRICE_RECV* lpMsg);	// dump 10D7A360
	__int64 ApplyPriceRate(BYTE btLevel, __int64 iPrice, BYTE btType);	// dump 10D748F0

	static void ClearTables();	// dump 10D74370
	static void ApplyTooltipOptions(BYTE* lpItem, int* lpLineCount1, int* lpLineCount2, BYTE btFlag);	// dump 10D752F0
	static int GetSlotKeyIndex(int iPos);	// dump 10D75420 (CExtendedOption keys)
	void SetItemText(int iIndex, const char* lpszText, int iValue1, int iValue2);	// dump 10D755B0
	static std::string GetExcellentCode(BYTE btExcellent, BYTE* lpData);	// dump 10D74650 (item +0x3A, item + 0x73)
	static int GetSetTier(int iBits);		// dump 10D74870
	static int GetOptionBits(BYTE btValue);	// dump 10D75290: bits 4..5 when set, else bits 0..1
	// item helpers of the unit (CItemStaticOption requirements); names describe the checks of the main they combine,
	// the game meaning of those checks is not identified
	static bool IsItemFlag2(BYTE* lpItem);				// dump 10D752B0: 0x69C2E0(item, 2)
	static bool IsItemFlag2Range(BYTE* lpItem);			// dump 10D75120: flag 2 and type 0x2827..0x282A
	static bool IsItemCheck19And2B(BYTE* lpItem);		// dump 10D751D0
	static bool IsItemType12Group(BYTE* lpItem);			// dump 10D75200
	static bool IsItemCheckCOwner(BYTE* lpItem);			// dump 10D751A0
	static bool IsItemCheckCAnd0(BYTE* lpItem);			// dump 10D752C0
	static bool IsItemCheck1C(BYTE* lpItem);				// dump 10D75050
	static bool IsItemCheck2D(BYTE* lpItem);				// dump 10D75150
	static bool HasExtraOptions(BYTE* lpItem);			// dump 10D75060
	static int CountExtraOptions(BYTE* lpItem);			// dump 10D74780
	static int CountSlotBits(BYTE* lpData);				// dump 10D74830 (item + 0x73)
	static int CountSocketOptions(BYTE* lpData, BYTE btValue3B, BYTE btValue3A);	// dump 10D748B0 (item + 0x73)
	static WORD GetSocketOption(int iSlot, BYTE btValue, BYTE btValue3B, BYTE btValue3A);	// dump 10D74510
	BYTE GetVmOption48() { return this->m_btVmOption[0]; }	// +0x48 (10FD9FD0), read by CCustomJewels
	BYTE GetVmOption4D() { return this->m_btVmOption4D; }	// +0x4D (10FD9FD5), read by CCustomJewels
	float GetHPRecoveryLevel(int iIndex) { return this->m_fHPRecoveryLevel[iIndex]; }	// +0x70 + 4 * index

	// C1 FA:A1 setters
	void SetEnchantLuckyItem(BYTE btValue) { this->m_btVmOption[0] = btValue; }		// dump 10D7D0F0 (+0x48)
	void SetExcellentOnSocket(BYTE btValue) { this->m_btVmOption[1] = btValue; }	// dump 10D7D110 (+0x49)
	void SetExcellentOnLucky(BYTE btValue) { this->m_btVmOption[2] = btValue; }		// dump 10D7D100 (+0x4A)
	void SetMaxItemOption(BYTE btValue) { this->m_btVmOption4D = btValue; }			// dump 10D7D1A0 (+0x4D)
	void SetHPRecoveryLevel(int iIndex, float fValue) { this->m_fHPRecoveryLevel[iIndex] = fValue; }	// dump 10D7D1D0
	void SetLuckyCoinExchangeCount(int iValue) { this->m_iLuckyCoinExchangeCount = iValue; }	// dump 10D7D190 (+0x8C)
	int GetLuckyCoinExchangeCount() const { return this->m_iLuckyCoinExchangeCount; }	// Local read of the same field consumed by BF:0D10D7A530
	void SetPersonalStoreMuunItems(BYTE btValue);			// dump 10D754F0 (+0x4B, hooks once +0x4C)
	static void PatchMaxItemOption(BYTE btValue);			// dump 10D74000
	static void PatchWeaponSocketLimit(BYTE btValue);		// dump 10D742A0
	static void PatchErrtelRankUp();						// dump 10D754B0 (the argument is not used)
	static void PatchRepairLuckyItem();						// dump 10D73F20
	static void PatchSpellStoneMixAll();					// dump 10D73F50
	static void PatchSpellStone(BYTE btCount0, BYTE btCount1, BYTE btCount2, BYTE btCount3, BYTE btMinLevel, BYTE btMinOption);	// dump 10D742C0
	static void PatchTOCAWithTOL();							// dump 10D73FB0
	static void PatchETOCAWithETOL();						// dump 10D73F70
	static void PatchSameEnhancedOption();					// dump 10D73FA0
	static void PatchExpPotionAnyChangeUp();				// dump 10D73FE0
	static int __fastcall GetMuunSellValue(BYTE* lpThis);	// dump 10D75370
	static bool __stdcall IsMuunStoreItem(BYTE* lpItem);	// dump 10D73EC0
	static bool IsMuunStoreSlot();							// dump 10D75250

private:
	void RelocateTables();		// dump 10D749A0
	static bool __fastcall IsExtendedItem(void* lpItem);		// dump 10D743C0 (replaces 0xA3D2A2)
	static bool __fastcall UpdateSlotDecoEffect(BYTE* lpScript);	// dump 10D74ED0 (replaces 0x995A44, [Test] Key1)
	static BYTE* GetSlot(BYTE* lpScript, int iSlot);			// dump 10D74890
	static void SetSlotDisable(BYTE* lpScript, int iSlot, bool bDisable);	// dump 10D75590
	static bool UpdateSlotGroup(BYTE* lpScript, int iFrom, int iTo, int iSlot);	// dump 10D75450

	DWORD m_dwRelocate[MAX_ITEMEXT_RELOCATE];		// +0x04 main addresses of the inline clears
	BYTE m_btVmOption[4];							// +0x48..+0x4B C1 FA:A1 (EnchantLuckyItemByJewels, ExcellentOnSocket, ExcellentOnLucky, PersonalStoreAllowMuunItems)
	bool m_bVmHooks;								// +0x4C hooks of 10D754F0 installed
	BYTE m_btVmOption4D;							// +0x4D C1 FA:A1 btMaxItemOption
	float m_fPriceRate[MAX_ITEMEXT_PRICE_RATE];		// +0x50 C2 FA:A4 +0x34
	float m_fHPRecoveryLevel[7];					// +0x70 C1 FA:A1 [HPRecovery] OptionLevel1..7
	int m_iLuckyCoinExchangeCount;					// +0x8C C1 FA:A1 [LuckyCoin] ExchangeCount
};

extern CItemExt gItemExt;	// dump 10FD9F88
#endif
