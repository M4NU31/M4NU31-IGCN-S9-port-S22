//////////////////////////////////////////////////////////////////////
// CustomJewels.cpp
#include "stdafx.h"
#include "CustomJewels.h"
#include "HookManager.h"
#include "ItemExt.h"

CCustomJewels gCustomJewels;

typedef bool (__thiscall* tItemCheck)(void* lpItem, int iType);
typedef bool (__thiscall* tItemCall)(void* lpItem);

static DWORD g_dwJewelTypeAccept = 0x014B4C2A;	// dump 10D25991
static DWORD g_dwJewelTypeNext = 0x014B4BFD;	// dump 10D2598A

// dump 10D25870
CCustomJewels::CCustomJewels()
{
	this->m_iMaxLevel29F4 = 5;
	this->m_iMaxLevel29F5 = 6;
	this->m_btVmOption0C = 0;
	this->m_btVmOption0D = 0;
}

// dump 10D25890
CCustomJewels::~CCustomJewels()
{
}

// dump 10D25970 (jmp at 0x14B4BF4): [ebp - 0x40] 0x1C0D or a custom jewel type -> 0x14B4C2A, else 0x14B4BFD
static void __declspec(naked) JewelTypeHook()
{
	__asm
	{
		CMP DWORD PTR SS:[EBP - 0x40], 0x1C0D;
		JE ACCEPT;
		PUSH 0;
		PUSH DWORD PTR SS:[EBP - 0x40];
		CALL CCustomJewels::IsJewelType;
		CMP EAX, 1;
		JE ACCEPT;
		MOV EDX, g_dwJewelTypeNext;
		JMP EDX;
	ACCEPT:
		MOV EDX, g_dwJewelTypeAccept;
		JMP EDX;
	}
}

// dump 10D258C0
void CCustomJewels::Init()
{
	SetOp(MAIN_JEWEL_APPLY_CALL1, ASM_CALL, (DWORD)&CCustomJewels::CanApply);
	SetOp(MAIN_JEWEL_APPLY_CALL2, ASM_CALL, (DWORD)&CCustomJewels::CanApply);
	SetOp(MAIN_JEWEL_TYPE_HOOK, ASM_JMP, (DWORD)&JewelTypeHook);
}

// dump 10D25900: 0x29F2..0x2A00
bool __stdcall CCustomJewels::IsCustomJewel(int iType)
{
	return (static_cast<unsigned int>(iType) - 0x29F2u) <= 0xE;
}

// dump 10D25920: mode 0 the custom jewels, mode 1 the items 0x34DB..0x34E6 and 0x31BB..0x320A
BOOL __stdcall CCustomJewels::IsJewelType(int iType, int iMode)
{
	if (iMode == 0)
	{
		return IsCustomJewel(iType) != false;
	}

	if (iMode == 1)
	{
		return (static_cast<unsigned int>(iType) - 0x34DBu) <= 0xB || (static_cast<unsigned int>(iType) - 0x31BBu) <= 0x4F;
	}

	return FALSE;
}

// dump 10D259A0: replaces the jewel check of the main (calls 0x822416 / 0x81FB63). The checks of the main are the same
// calls in the same order as the dump; the labels keep its addresses.
BOOL __cdecl CCustomJewels::CanApply(BYTE* lpJewel, BYTE* lpItem, int iMode)
{
	if (lpJewel == NULL || lpItem == NULL)
	{
		return FALSE;
	}

	tItemCheck A = (tItemCheck)MAIN_ITEM_CHECK;		// 0x69C2E0
	tItemCheck B = (tItemCheck)MAIN_ITEM_CHECK3;	// 0x6C5743
	tItemCheck C = (tItemCheck)MAIN_ITEM_CHECK2;	// 0x69C323
	tItemCheck F = (tItemCheck)MAIN_ITEM_CHECK4;	// 0xA3C5FC
	tItemCall G = (tItemCall)MAIN_ITEM_CHECK5;		// 0xA3DBE1

	if (lpItem != NULL && *(BYTE**)lpItem != NULL && (*(BYTE**)lpItem)[0x252] == 5)
	{
		return FALSE;
	}

	DWORD dwExtLevel = ((lpItem[0x3A] >> 4) & 4) + (*(int*)(lpItem + 0x14) & 3);
	DWORD dwLevel = (*(int*)(lpItem + 0x14) >> 3) & 0xF;
	int iJewel = *(int*)(lpJewel + 0x10);
	int iItem;

	if (iJewel == 0x1C0D)
	{
		if (dwLevel > 5)
		{
			return FALSE;
		}

		iItem = *(int*)(lpItem + 0x10);

		if (iMode == 1 && gCustomJewels.m_btVmOption0D == 0 && iItem != 0x29 && iItem != 0x1B0C && C(lpItem, 0x14) == false)
		{
			return FALSE;
		}

		if (C(lpItem, 1) || C(lpItem, 3) || C(lpItem, 6) || C(lpItem, 0x19))
		{
			goto L_25AE6;
		}

		iItem = *(int*)(lpItem + 0x10);

		if (iItem == 0x29 || (iItem == 0x1B0C && lpItem[0x38] != 0 && lpItem[0x38] < 0xFF))
		{
			goto L_25AE6;
		}

		if (C(lpItem, 0xF) || C(lpItem, 0xE) || C(lpItem, 0x12) || C(lpItem, 0x1B) || C(lpItem, 0x21) || C(lpItem, 0x37))
		{
			goto L_25AE6;
		}

		if (A(lpItem, 4) == false || gItemExt.GetVmOption48() != 1 || B(lpItem, 0xA) || B(lpItem, 0xB))
		{
			goto L_25B24;
		}

	L_25AE6:
		if (F(lpItem, 2) || C(lpItem, 0x1A) || B(lpItem, 0x2C) || C(lpItem, 0x22) || G(lpItem))
		{
			goto L_25B24;
		}

		return TRUE;

	L_25B24:
		iItem = *(int*)(lpItem + 0x10);

		return (iItem == 0x1A04 || iItem == 0x1A05) && lpItem[0x38] < 0xFF;
	}

	if (iJewel == 0x1C0E)
	{
		if (dwLevel > 8 || (iMode == 1 && gCustomJewels.m_btVmOption0D == 0))
		{
			return FALSE;
		}

		if (C(lpItem, 1) || C(lpItem, 3) || C(lpItem, 6) || C(lpItem, 0x19) || C(lpItem, 0xF) || C(lpItem, 0xE) || C(lpItem, 0x12) || C(lpItem, 0x1B) || C(lpItem, 0x21) || C(lpItem, 0x37))
		{
			goto L_25EC6;
		}

		if (A(lpItem, 4) == false || gItemExt.GetVmOption48() != 1)
		{
			return FALSE;
		}

		goto L_25EAA;
	}

	if (iJewel == 0x1C10)
	{
		if (dwExtLevel >= gItemExt.GetVmOption4D())
		{
			return FALSE;
		}

		if (C(lpItem, 1) || C(lpItem, 3) || C(lpItem, 0xF) || C(lpItem, 0xE) || C(lpItem, 6) || C(lpItem, 0x12) || C(lpItem, 0x1B) || C(lpItem, 0x21) || C(lpItem, 0x37))
		{
			goto L_26058;
		}

		if (A(lpItem, 4) == false || gItemExt.GetVmOption48() != 1)
		{
			return FALSE;
		}

		if (B(lpItem, 0xA) || B(lpItem, 0xB) || F(lpItem, 2) || C(lpItem, 0x1A) || C(lpItem, 0x19) || B(lpItem, 0x2C) || A(lpItem, 5) || C(lpItem, 0x22) || G(lpItem))
		{
			return FALSE;
		}

		goto L_26058;
	}

	if (iJewel == 0x29F4)
	{
		if ((int)dwLevel > gCustomJewels.m_iMaxLevel29F4)
		{
			return FALSE;
		}

		if (C(lpItem, 1) || C(lpItem, 3) || C(lpItem, 6) || C(lpItem, 0x19))
		{
			goto L_25EC6;
		}

		iItem = *(int*)(lpItem + 0x10);

		if (iItem == 0x29 || (iItem == 0x1B0C && lpItem[0x38] != 0 && lpItem[0x38] < 0xFF))
		{
			goto L_25EC6;
		}

		goto L_25E4E;
	}

	if ((static_cast<unsigned int>(iJewel) - 0x26D2u) <= 0x4F || (static_cast<unsigned int>(iJewel) - 0x29F2u) <= 1)
	{
		return TRUE;
	}

	if (iJewel == 0x29F5)
	{
		if ((int)dwLevel > gCustomJewels.m_iMaxLevel29F5)
		{
			return FALSE;
		}

		if (C(lpItem, 1) || C(lpItem, 3) || C(lpItem, 6) || C(lpItem, 0x19))
		{
			goto L_25EC6;
		}

		goto L_25E4E;
	}

	if (iJewel == 0x29F6)
	{
		if (dwExtLevel >= gItemExt.GetVmOption4D())
		{
			return FALSE;
		}

		if (C(lpItem, 1) || C(lpItem, 3) || C(lpItem, 0xF) || C(lpItem, 0xE) || C(lpItem, 6) || C(lpItem, 0x12) || C(lpItem, 0x1B) || C(lpItem, 0x21) || C(lpItem, 0x37))
		{
			goto L_26058;
		}

		if (A(lpItem, 4) == false || gCustomJewels.m_btVmOption0C != 1)
		{
			return FALSE;
		}

		if (B(lpItem, 0xA) || B(lpItem, 0xB) || F(lpItem, 2) || C(lpItem, 0x1A) || C(lpItem, 0x19) || B(lpItem, 0x2C) || C(lpItem, 0x22) || A(lpItem, 5) || G(lpItem))
		{
			return FALSE;
		}

		goto L_26058;
	}

	if (iJewel == 0x29F7 || iJewel == 0x29F8)
	{
		if (C(lpItem, 1) || C(lpItem, 3) || C(lpItem, 6) || C(lpItem, 0xE) || C(lpItem, 0xF) || C(lpItem, 0x12) || C(lpItem, 0x1B) || C(lpItem, 0x21) || C(lpItem, 0x37) || G(lpItem))
		{
			goto L_26147;
		}

		goto L_26110;
	}

	if (iJewel == 0x29FB || iJewel == 0x29FD)
	{
		if (C(lpItem, 1) || C(lpItem, 3) || C(lpItem, 6) || C(lpItem, 0xE) || C(lpItem, 0xF) || C(lpItem, 0x12) || C(lpItem, 0x1B) || C(lpItem, 0x21) || C(lpItem, 0x37) || G(lpItem))
		{
			goto L_263A9;
		}

		if (A(lpItem, 4) == false || gCustomJewels.m_btVmOption0C != 1 || B(lpItem, 0xA) || B(lpItem, 0xB))
		{
			return FALSE;
		}

	L_263A9:
		return !(F(lpItem, 2) || C(lpItem, 0x1A) || B(lpItem, 0x2C) || C(lpItem, 0x22) || A(lpItem, 5));
	}

	if (iJewel == 0x29F9)
	{
		iItem = *(int*)(lpItem + 0x10);

		if ((unsigned int)(iItem / 512) > 0xB)
		{
			return FALSE;
		}

		if (A(lpItem, 4) != false && gCustomJewels.m_btVmOption0C == 0)
		{
			return FALSE;
		}

		goto L_262CA;
	}

	if (iJewel == 0x29FA)
	{
		if (C(lpItem, 1) || C(lpItem, 3) || C(lpItem, 6) || C(lpItem, 0xE) || C(lpItem, 0xF) || C(lpItem, 0x12) || C(lpItem, 0x19) || C(lpItem, 0x1B) || C(lpItem, 0x21) || C(lpItem, 0x37))
		{
			goto L_26147;
		}

		if (G(lpItem) == false || CItemExt::GetOptionBits(lpItem[0x3B]) != 0)
		{
			goto L_26110;
		}

		goto L_26147;
	}

	if (iJewel == 0x29FC)
	{
		if (A(lpItem, 2) == false)
		{
			return FALSE;
		}

		goto L_262CA;
	}

	return FALSE;

L_25E4E:
	if (C(lpItem, 0xF) || C(lpItem, 0xE) || C(lpItem, 0x12) || C(lpItem, 0x1B) || C(lpItem, 0x21) || C(lpItem, 0x37))
	{
		goto L_25EC6;
	}

	if (A(lpItem, 4) == false || gCustomJewels.m_btVmOption0C != 1)
	{
		return FALSE;
	}

L_25EAA:
	if (B(lpItem, 0xA) || B(lpItem, 0xB))
	{
		return FALSE;
	}

L_25EC6:
	return !(F(lpItem, 2) || C(lpItem, 0x1A) || B(lpItem, 0x2C) || C(lpItem, 0x22) || G(lpItem));

L_26058:
	return lpItem[0x92] == 0;

L_26110:
	if (A(lpItem, 4) == false || gCustomJewels.m_btVmOption0C != 1 || B(lpItem, 0xA) || B(lpItem, 0xB))
	{
		return FALSE;
	}

L_26147:
	return !(F(lpItem, 2) || C(lpItem, 0x1A) || B(lpItem, 0x2C) || C(lpItem, 0x22) || A(lpItem, 5));

L_262CA:
	if (B(lpItem, 0xA) || B(lpItem, 0xB) || F(lpItem, 2))
	{
		return FALSE;
	}

	return !(C(lpItem, 0x1A) || B(lpItem, 0x2C) || C(lpItem, 0x22) || A(lpItem, 5));	// dump 10D262FE -> 10D2615C
}
