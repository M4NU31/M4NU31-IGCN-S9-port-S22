//////////////////////////////////////////////////////////////////////
// HookManager.cpp
#include "stdafx.h"
#include "HookManager.h"

// dump 10D77560
void ChangeAddress(DWORD Addr, DWORD AddrNew)
{

	DWORD OldProtect;
	if (VirtualProtect((LPVOID)Addr, 4, PAGE_EXECUTE_READWRITE, &OldProtect) == FALSE)
	{
		return;
	}
	__asm
	{
		MOV EAX, Addr;
		MOV EDX, AddrNew;
		MOV DWORD PTR DS:[EAX], EDX;
	}
	VirtualProtect((LPVOID)Addr, 4, OldProtect, &OldProtect);
}

// dump 10D77360
void MemSet(DWORD Addr, int mem, int size)
{
	DWORD OldProtect;
	if (VirtualProtect((LPVOID)Addr, size, PAGE_EXECUTE_READWRITE, &OldProtect) == FALSE)
	{
		return;
	}
	
	memset((void*)Addr, mem, size);

	VirtualProtect((LPVOID)Addr, size, OldProtect, &OldProtect);
}

// dump 10D77320
void SetMemory(DWORD Addr, void* mem, int size)
{

	DWORD OldProtect;
	if (VirtualProtect((LPVOID)Addr, size, PAGE_EXECUTE_READWRITE, &OldProtect) == FALSE)
	{
		return;
	}
	
	memcpy((void*)Addr, mem, size);

	VirtualProtect((LPVOID)Addr, size, OldProtect, &OldProtect);

}

// dump 10D77510
void SetOp(DWORD Addr, BYTE Op, DWORD Dest)
{
	DWORD OldProtect;
	if (VirtualProtect((LPVOID)Addr, 5, PAGE_EXECUTE_READWRITE, &OldProtect) == FALSE)
	{
		return;
	}

	if (Op != ASM_KEEP)
	{
		*(BYTE*)(Addr) = Op;
	}

	*(DWORD*)(Addr + 1) = Dest - Addr - 5;

	VirtualProtect((LPVOID)Addr, 5, OldProtect, &OldProtect);
}

// dump 10D776A0
void SetWord(DWORD Addr, WORD Value)
{
	DWORD OldProtect;
	if (VirtualProtect((LPVOID)Addr, 2, PAGE_EXECUTE_READWRITE, &OldProtect) == FALSE)
	{
		return;
	}

	*(WORD*)(Addr) = Value;

	VirtualProtect((LPVOID)Addr, 2, OldProtect, &OldProtect);
}

// dump 10D773A0
void SetByte(DWORD Addr, BYTE Value)
{
	DWORD OldProtect;
	if (VirtualProtect((LPVOID)Addr, 1, PAGE_EXECUTE_READWRITE, &OldProtect) == FALSE)
	{
		return;
	}

	*(BYTE*)(Addr) = Value;

	VirtualProtect((LPVOID)Addr, 1, OldProtect, &OldProtect);
}

// dump 10D773E0
void SetCode(DWORD Addr, const BYTE* lpCode, int Size, int TotalSize)
{
	std::vector<BYTE> vtCode(lpCode, lpCode + Size);

	if ((int)vtCode.size() < TotalSize)
	{
		vtCode.resize(TotalSize, ASM_NOP);
	}

	if (vtCode.empty())
	{
		return;
	}

	SetMemory(Addr, &vtCode[0], vtCode.size());
}

// dump 10D775E0
void SetJump(DWORD Addr, DWORD Dest, int TotalSize)
{
	int iShort = (int)(Dest - Addr - 2);

	if (iShort < -128 || iShort > 127)
	{
		BYTE btCode[5];

		btCode[0] = ASM_JMP;
		*(DWORD*)(&btCode[1]) = Dest - Addr - 5;

		SetCode(Addr, btCode, sizeof(btCode), TotalSize);
	}
	else
	{
		BYTE btCode[2];

		btCode[0] = ASM_JMPS;
		btCode[1] = (BYTE)iShort;

		SetCode(Addr, btCode, sizeof(btCode), TotalSize);
	}
}

// dump 10D772C0
bool ForceJump(DWORD Addr)
{
	BYTE btOp = *(BYTE*)(Addr);

	if (btOp == ASM_JMPS || btOp == ASM_JMP)
	{
		return true;
	}

	if ((BYTE)(btOp - 0x70) <= 0x0F)	// Jcc rel8
	{
		SetJump(Addr, Addr + *(char*)(Addr + 1) + 2, 2);
		return true;
	}

	if (btOp != 0x0F || (BYTE)(*(BYTE*)(Addr + 1) + 0x80) > 0x0F)	// 0F 8x: Jcc rel32
	{
		return false;
	}

	SetJump(Addr, Addr + *(DWORD*)(Addr + 2) + 6, 6);
	return true;
}

// dump 10D775A0
void SetFloat(DWORD Addr, float Value)
{
	DWORD dwProtect;

	if (VirtualProtect((LPVOID)Addr, 4, PAGE_EXECUTE_READWRITE, &dwProtect) == FALSE)
	{
		return;
	}

	*(float*)(Addr) = Value;

	VirtualProtect((LPVOID)Addr, 4, dwProtect, &dwProtect);
}


//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

