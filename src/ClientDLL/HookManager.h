//////////////////////////////////////////////////////////////////////
// HookManager.h
#ifndef HOOK_MANAGER_H
#define HOOK_MANAGER_H

// S22 patch helpers, dump IGC.dll 22.1.1.0 T4 (base 0x10D10000). Every write restores the previous page protection.
void ChangeAddress(DWORD Addr, DWORD AddrNew);			// dump 10D77560: writes a dword
void MemSet(DWORD Addr, int mem, int size);				// dump 10D77360
void SetMemory(DWORD Addr, void* mem, int size);		// dump 10D77320
#define ASM_CALL	0xE8
#define ASM_JMP		0xE9
#define ASM_JMPS	0xEB
#define ASM_NOP		0x90
#define ASM_RETN	0xC3
#define ASM_KEEP	0xFF	// SetOp: keep the opcode byte, only write the rel32

void SetOp(DWORD Addr, BYTE Op, DWORD Dest);			// dump 10D77510
void SetWord(DWORD Addr, WORD Value);					// dump 10D776A0
void SetByte(DWORD Addr, BYTE Value);					// dump 10D773A0
void SetCode(DWORD Addr, const BYTE* lpCode, int Size, int TotalSize);	// dump 10D773E0: copies Size bytes, NOP pads up to TotalSize
void SetJump(DWORD Addr, DWORD Dest, int TotalSize);	// dump 10D775E0: jmp short when it fits, else jmp rel32, NOP padded
bool ForceJump(DWORD Addr);								// dump 10D772C0: Jcc short / Jcc near at Addr -> jmp (true if Addr is a jump)
void SetFloat(DWORD Addr, float Value);				// dump 10D775A0
#endif

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

