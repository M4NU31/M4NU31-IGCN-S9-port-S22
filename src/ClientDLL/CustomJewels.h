//////////////////////////////////////////////////////////////////////
// CustomJewels.h
// S22 jewel application rules, dump IGC.dll 22.1.1.0 T4: RTTI CCustomJewels (vftable 10E85684), object 10EFDED4.
//
// Init (10D258C0): the calls 0x822416 / 0x81FB63 of the main (can the jewel be applied to the item) -> CanApply
// (10D259A0, cdecl jewel / target / mode), and the jmp 0x14B4BF4 -> 10D25970 (the custom jewels 0x29F2..0x2A00 and the
// items 0x34DB..0x34E6 / 0x31BB..0x320A count as jewels in that path).
// CanApply reads +0x04 / +0x08 / +0x0C / +0x0D of this object and CItemExt +0x48 / +0x4D (10FD9FD0 / 10FD9FD5), set by C1 FA:A1
// (10D7C430, VM, emulated with _port\tools\emu\t_fa_a1_map.py).
#ifndef CUSTOMJEWELS_H
#define CUSTOMJEWELS_H

#define MAIN_JEWEL_APPLY_CALL1		0x00822416	// call of the jewel check of the main (cdecl, 3 arguments)
#define MAIN_JEWEL_APPLY_CALL2		0x0081FB63
#define MAIN_JEWEL_TYPE_HOOK		0x014B4BF4	// jmp -> TypeHook (jewel type of [ebp - 0x40])
#define MAIN_ITEM_CHECK3			0x006C5743	// bool __thiscall (item, n)
#define MAIN_ITEM_CHECK4			0x00A3C5FC	// bool __thiscall (item, n)
#define MAIN_ITEM_CHECK5			0x00A3DBE1	// bool __thiscall (item)

class CCustomJewels
{
public:
	CCustomJewels();			// dump 10D25870
	virtual ~CCustomJewels();	// dump 10D25890

	void Init();				// dump 10D258C0
	void SetCustomJewelOnLucky(BYTE btValue) { this->m_btVmOption0C = btValue; }	// dump 10D7D0E0 (+0x0C)
	void SetBlessSoulOnItems(BYTE btValue) { this->m_btVmOption0D = btValue; }		// dump 10D7D210 (+0x0D)
	void SetDarkBlessMaxLevel(int iValue) { this->m_iMaxLevel29F4 = iValue; }		// dump 10D7D140 (+0x04)
	void SetDarkSoulMaxLevel(int iValue) { this->m_iMaxLevel29F5 = iValue; }		// dump 10D7D150 (+0x08)
	static bool __stdcall IsCustomJewel(int iType);				// dump 10D25900
	static BOOL __stdcall IsJewelType(int iType, int iMode);	// dump 10D25920
	static BOOL __cdecl CanApply(BYTE* lpJewel, BYTE* lpItem, int iMode);	// dump 10D259A0

private:
	int m_iMaxLevel29F4;		// +0x04 (5): highest item level of the jewel 0x29F4
	int m_iMaxLevel29F5;		// +0x08 (6): highest item level of the jewel 0x29F5
	BYTE m_btVmOption0C;		// +0x0C C1 FA:A1 btAllowCustomJewelOnLuckyItem
	BYTE m_btVmOption0D;		// +0x0D C1 FA:A1 btUseBlessSoulOnItems
};

extern CCustomJewels gCustomJewels;	// dump 10EFDED4
#endif
