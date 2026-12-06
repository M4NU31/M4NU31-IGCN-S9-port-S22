//////////////////////////////////////////////////////////////////////
// GensExt.cpp
#include "stdafx.h"
#include "GensExt.h"
#include "HookManager.h"
#include "MapAttrExt.h"

CGensExt gGensExt;

static DWORD g_dwWarpMenuNext = 0x00938350;			// dump 10EDFB58
static DWORD g_dwBattleZoneYes = 0x0091AF11;		// dump 10EDFB5C
static DWORD g_dwBattleZoneNo = 0x0091AEB3;			// dump 10EDFB60
static DWORD g_dwIsCurrentBattleZoneMap = (DWORD)&CGensExt::IsCurrentBattleZoneMap;
static int g_iWarpIndex = 0;								// dump 10FB1A68
static int* g_lpWarpCount = &gGensExt.m_iWarpCount;			// dump 10FB1A64
static DWORD* g_lpWarpList = gGensExt.m_dwWarpList;			// dump 10FB1884

// dump 10D723E0 (jmp at 0x91AEAA)
static void __declspec(naked) BattleZoneMapHook()
{
	__asm
	{
		CALL DWORD PTR DS:[g_dwIsCurrentBattleZoneMap];
		TEST EAX, EAX;
		JE NO;
		JMP DWORD PTR DS:[g_dwBattleZoneYes];
	NO:
		JMP DWORD PTR DS:[g_dwBattleZoneNo];
	}
}

// dump 10D724D0 (jmp at 0x938290, 9.5 GensWarpMenuFix): ebx / edi of the main stay as they are for 0x87D861;
// 0xEDBE15 removes one argument and 0xAB1FE7 the other two, as in the dump
static void __declspec(naked) WarpMenuHook()
{
	__asm
	{
		MOV g_iWarpIndex, 0;
		JMP CHECK;
	NEXT:
		MOV EAX, g_iWarpIndex;
		ADD EAX, 1;
		MOV g_iWarpIndex, EAX;
	CHECK:
		MOV ECX, g_iWarpIndex;
		MOV EDX, g_lpWarpCount;
		CMP ECX, DWORD PTR DS:[EDX];
		JGE DONE;
		PUSH 1;
		MOV EDX, g_lpWarpList;
		MOV EAX, DWORD PTR DS:[EDX + ECX * 4];
		PUSH EAX;
		MOV ECX, 0x0732ECC0;
		MOV EDX, 0x00EDBE15;
		CALL EDX;
		PUSH DWORD PTR DS:[EAX];
		MOV EDX, 0x0087D861;
		CALL EDX;
		MOV ECX, EAX;
		MOV EDX, 0x00AB1FE7;
		CALL EDX;
		JMP NEXT;
	DONE:
		JMP DWORD PTR DS:[g_dwWarpMenuNext];
	}
}

// dump 10D72340
CGensExt::CGensExt()
{
	memset(this->m_wMapList, 0xFF, sizeof(this->m_wMapList));
	memset(this->m_dwWarpList, 0xFF, sizeof(this->m_dwWarpList));

	this->m_iWarpCount = 0;
}

CGensExt::~CGensExt()
{
}

// dump 10D72380
void CGensExt::Init()
{
	SetOp(0x014971BD, ASM_JMP, (DWORD)&CGensExt::IsBattleZoneMap);
	SetOp(0x00938290, ASM_JMP, (DWORD)&WarpMenuHook);
	SetOp(0x0091AEAA, ASM_JMP, (DWORD)&BattleZoneMapHook);
}

// dump 10D72430
void CGensExt::SetBattleZoneData(WORD* lpMapList, DWORD* lpWarpList)
{
	memcpy(this->m_wMapList, lpMapList, sizeof(this->m_wMapList));
	memcpy(this->m_dwWarpList, lpWarpList, sizeof(this->m_dwWarpList));

	this->m_iWarpCount = 0;

	for (int i = 0; i < MAX_BATTLEZONE_WARP; i++)
	{
		if (this->m_dwWarpList[i] != BATTLEZONE_WARP_NONE)
		{
			this->m_iWarpCount++;
		}
	}
}

// dump 10D7C410 (GameProtocol, C2 FA:F8)
void CGensExt::GCBattleZoneDataRecv(PMSG_GENS_BATTLEZONE_DATA_RECV* lpMsg)
{
	this->SetBattleZoneData(lpMsg->wMapList, lpMsg->dwWarpList);
}

// dump 10D723C0; local correction rejects maps outside the existing array before indexing.
bool __cdecl CGensExt::IsBattleZoneMap(int iMap)
{
	return (unsigned int)iMap < MAX_BATTLEZONE_MAP && gGensExt.m_wMapList[iMap] == iMap;
}

// local condition of 10D723E0
int __cdecl CGensExt::IsCurrentBattleZoneMap()
{
	int iMap = *(int*)MAIN_MAP_NUMBER;

	if (iMap < 0 || iMap >= MAX_BATTLEZONE_MAP)
	{
		return 0;
	}

	return gGensExt.m_wMapList[iMap] == iMap;
}
