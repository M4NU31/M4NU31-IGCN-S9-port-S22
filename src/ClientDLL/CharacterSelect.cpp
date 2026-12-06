//////////////////////////////////////////////////////////////////////
// CharacterSelect.cpp
#include "stdafx.h"
#include "CharacterSelect.h"
#include "HookManager.h"

CCharacterSelect gCharacterSelect;

// dump 10D1BC20
CCharacterSelect::CCharacterSelect()
{
	memset(this->m_bClassEnable, 0, sizeof(this->m_bClassEnable));
}

// dump 10D1BBF0
CCharacterSelect::~CCharacterSelect()
{
}

// dump 10D1BC30
void CCharacterSelect::Init()
{
	SetJump(MAIN_CREATE_CLASS_JUMP, MAIN_CREATE_CLASS_CALL, 6);	// dump 10D775E0
	MemSet(MAIN_CREATE_CLASS_CALL, ASM_NOP, 5);					// dump 10D77360
	SetOp(MAIN_CLASS_BUTTONS_HOOK, ASM_CALL, (DWORD)&CCharacterSelect::SetClassButtons);	// dump 10D77510
}

// dump 10D1BC70: the level limit of the character delete in the main (two dwords)
void CCharacterSelect::SetDeleteMaxLevel(int iValue)
{
	SetMemory(0x006E36AA, &iValue, sizeof(iValue));
	SetMemory(0x00ABFB78, &iValue, sizeof(iValue));
}

// dump 10D1BD20
bool CCharacterSelect::GetClassEnable(BYTE btClass)
{
	if (btClass >= MAX_CREATE_CLASS)
	{
		return false;
	}

	return this->m_bClassEnable[btClass];
}

// dump 10D1BD50
void CCharacterSelect::SetClassEnable(BYTE btClass, bool bEnable)
{
	if (btClass >= MAX_CREATE_CLASS)
	{
		return;
	}

	this->m_bClassEnable[btClass] = bEnable;
}

// dump 10D7C0E0
void CCharacterSelect::GCEnableCreationRecv(PMSG_CHARLIST_ENABLE_CREATION* lpMsg)
{
	for (int i = 0; i < MAX_CREATE_CLASS; i++)
	{
		this->SetClassEnable(i, i < 3);
	}

	for (int i = 3; i < MAX_CREATE_CLASS; i++)
	{
		if ((lpMsg->EnableClass & (1 << (i - 3))) != 0)
		{
			this->SetClassEnable(i, true);
		}
	}
}

// dump 10D1BCA0 (through the jmp stub 10D1BD40): replaces 0x89E5A2 (its argument is not used). Every class enabled,
// then, unless the state check of the main is true, the classes not enabled by C1 FA:DE disabled; then SetClassInfo(1).
void __fastcall CCharacterSelect::SetClassButtons(void* lpScript, void* lpEdx, int iArgument)
{
	tMainLuaCall lpLuaCall = (tMainLuaCall)MAIN_LUA_CALL;

	for (int i = 0; i < MAX_CREATE_CLASS; i++)
	{
		lpLuaCall(lpScript, "SetClassDisable", "%d %d", i, 0);
	}

	void* lpState = ((tMainCreateStateObject)MAIN_CREATE_STATE_OBJECT)();

	if (((tMainCreateStateCheck)MAIN_CREATE_STATE_CHECK)(lpState) == FALSE)
	{
		for (int i = 0; i < MAX_CREATE_CLASS; i++)
		{
			if (gCharacterSelect.GetClassEnable(i) == false)
			{
				lpLuaCall(lpScript, "SetClassDisable", "%d %d", i, 1);
			}
		}
	}

	lpLuaCall(lpScript, "SetClassInfo", "%d", 1);
}
