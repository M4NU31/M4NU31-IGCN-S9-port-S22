#include "stdafx.h"
#include "WalkSpeedFix.h"
#include "HookManager.h"
#include <stdio.h>

CWalkSpeedFix gWalkSpeedFix;

#define WALKSPEED_BUFF_CHECK_CALL	0x011526EF	// call 0x0104DC41 in the move speed function 0x011520C3 (buff 395)
#define WALKSPEED_BUFF_CHECK_FUNC	0x0104DC41	// thiscall(list), one stack argument (buff index), ret 4
#define WALKSPEED_HERO_PTR			0x0A710A54	// CHARACTER* of the hero (CameraNew.h)
#define WALKSPEED_HERO_BUFF_LIST	0x35B4		// hero + 0x35B4: the buff list that the check reads
#define WALKSPEED_HERO_SAFE_FLAG	0x10		// hero + 0x10: 1 on a safe-zone tile (setter 0x010564A4), logged only
#define WALKSPEED_HERO_X			0x188		// hero + 0x188 / 0x18C: the tile X / Y (tile update 0x0072CE7B)
#define WALKSPEED_HERO_Y			0x18C
#define WALKSPEED_ATTR_TABLE		0x0BA374E8	// WORD per tile, index y*256+x, bit 0 = safe zone (0x0072CE7B)
#define WALKSPEED_DEX_BOOSTER		395

CWalkSpeedFix::CWalkSpeedFix()
{
	this->m_bInitialized = false;
}

static DWORD g_dwWalkBuffList = 0;	// ecx of the buff check (the list), kept across the call to WalkSpeedBlock
static int g_iWalkLogLines = 0;
static int g_iWalkLastBlock = -1;

// the decision: true = the Dex Booster does not count for the walk speed now
static bool WalkSpeedBlock(int iBuff)
{
	if (iBuff != WALKSPEED_DEX_BOOSTER)
	{
		return false;
	}

	BYTE* lpHero = *(BYTE**)WALKSPEED_HERO_PTR;

	if (lpHero == NULL || g_dwWalkBuffList != (DWORD)(lpHero + WALKSPEED_HERO_BUFF_LIST))
	{
		return false;
	}

	int iX = *(int*)(lpHero + WALKSPEED_HERO_X);
	int iY = *(int*)(lpHero + WALKSPEED_HERO_Y);
	int iIndex = ((iY & 0xFF) << 8) + (iX & 0xFF);	// the tile index of 0x014ACEB5
	WORD wAttr = *(WORD*)(WALKSPEED_ATTR_TABLE + iIndex * 2);
	bool bSafe = (wAttr & 1) != 0;
	BYTE btFlag = lpHero[WALKSPEED_HERO_SAFE_FLAG];

	if (g_iWalkLogLines < 300 && (g_iWalkLastBlock != (int)bSafe || g_iWalkLogLines == 0))
	{
		FILE* f = fopen("WalkSpeedFix.log", "a");

		if (f != NULL)
		{
			fprintf(f, "hero tile x=%d y=%d attr=0x%04X safe=%d flag=%d -> dex booster %s\n", iX, iY, wAttr, bSafe ? 1 : 0, btFlag, bSafe ? "blocked" : "applied");
			fclose(f);
		}

		g_iWalkLogLines++;
		g_iWalkLastBlock = bSafe ? 1 : 0;
	}

	return bSafe;
}

// thiscall: ecx = buff list, [esp+4] = buff index. Blocks the bonus when WalkSpeedBlock says so, otherwise jumps to
// the original with the same stack, so the original cleans up its argument (ret 4) and gets its ecx back.
__declspec(naked) static void WalkBuffCheckHook()
{
	__asm
	{
		mov dword ptr [g_dwWalkBuffList], ecx
		push dword ptr [esp + 4]
		call WalkSpeedBlock
		add esp, 4
		mov ecx, dword ptr [g_dwWalkBuffList]
		test al, al
		jnz Blocked
		mov eax, WALKSPEED_BUFF_CHECK_FUNC
		jmp eax

	Blocked:
		xor eax, eax
		ret 4
	}
}

void CWalkSpeedFix::Initialize()
{
	if (this->m_bInitialized == true)
	{
		return;
	}

	SetOp(WALKSPEED_BUFF_CHECK_CALL, ASM_CALL, (DWORD)&WalkBuffCheckHook);
	this->m_bInitialized = true;
}
