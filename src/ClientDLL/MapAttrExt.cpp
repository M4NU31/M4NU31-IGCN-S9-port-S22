//////////////////////////////////////////////////////////////////////
// MapAttrExt.cpp
#include "stdafx.h"
#include "MapAttrExt.h"
#include "HookManager.h"

CMapAttrExt gMapAttrExt;

static DWORD g_dwMapAttr1Next = 0x01474A98;		// dump 10EDFA7C
static DWORD g_dwMapAttr1Skip = 0x01474AAC;		// dump 10EDFA80
static DWORD g_dwMapAttr2Next = 0x014751EF;		// dump 10EDFA84
static DWORD g_dwMapAttr2Skip = 0x01475203;		// dump 10EDFA88
static DWORD g_dwMapAttrCall = MAIN_MAP_ATTR_CALL;
static DWORD g_dwIsSkipped = (DWORD)&CMapAttrExt::IsSkipped;

// dump 10D6D5D0 (jmp at 0x1474A91)
static void __declspec(naked) MapAttrHook1()
{
	__asm
	{
		CALL DWORD PTR DS:[g_dwIsSkipped];
		TEST EAX, EAX;
		JE NEXT;
		JMP DWORD PTR DS:[g_dwMapAttr1Skip];
	NEXT:
		PUSH 0x11;
		MOV EDX, g_dwMapAttrCall;
		CALL EDX;
		JMP DWORD PTR DS:[g_dwMapAttr1Next];
	}
}

// dump 10D6D630 (jmp at 0x14751E8)
static void __declspec(naked) MapAttrHook2()
{
	__asm
	{
		CALL DWORD PTR DS:[g_dwIsSkipped];
		TEST EAX, EAX;
		JE NEXT;
		JMP DWORD PTR DS:[g_dwMapAttr2Skip];
	NEXT:
		PUSH 0x11;
		MOV EDX, g_dwMapAttrCall;
		CALL EDX;
		JMP DWORD PTR DS:[g_dwMapAttr2Next];
	}
}

// dump 10D6D510
CMapAttrExt::CMapAttrExt()
{
	memset(this->m_btAttr, 0, sizeof(this->m_btAttr));

	this->m_bVmSwitchEnable = false;
	this->m_bSwitch = false;
}

// dump 10D6D520
CMapAttrExt::~CMapAttrExt()
{
}

// dump 10D6D690
void CMapAttrExt::Init()
{
	memset(this->m_btAttr, 0, sizeof(this->m_btAttr));

	this->m_bSwitch = false;

	SetOp(0x01474A91, ASM_JMP, (DWORD)&MapAttrHook1);
	SetOp(0x014751E8, ASM_JMP, (DWORD)&MapAttrHook2);
}

// dump 10D6D560
void CMapAttrExt::GCMapAttrRecv(PMSG_MAP_ATTR_EXT_RECV* lpMsg)
{
	for (int i = 0; i < MAX_MAP_ATTR_EXT; i++)
	{
		this->SetMapAttr(i, lpMsg->btAttr[i]);
	}
}

// dump 10D6D6E0
void CMapAttrExt::SetMapAttr(int iMap, BYTE btValue)
{
	if ((DWORD)iMap >= MAX_MAP_ATTR_EXT)
	{
		return;
	}

	this->m_btAttr[iMap] = btValue;
}

// dump 10D6D5B0
BYTE CMapAttrExt::GetMapAttr(int iMap)
{
	if ((DWORD)iMap >= MAX_MAP_ATTR_EXT)
	{
		return 0;
	}

	return this->m_btAttr[iMap];
}

// local condition of 10D6D5D0 / 10D6D630: switch on (+0xCC and +0xCD), or the byte of the current map is 1
int __cdecl CMapAttrExt::IsSkipped()
{
	if (gMapAttrExt.IsSwitchEnabled() == true && gMapAttrExt.IsSwitchOn() == true)
	{
		return 1;
	}

	return gMapAttrExt.GetMapAttr(*(int*)MAIN_MAP_NUMBER) == 1;
}
