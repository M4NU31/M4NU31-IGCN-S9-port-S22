//////////////////////////////////////////////////////////////////////
// Controller.cpp
#include "stdafx.h"
#include "Controller.h"
#include "NewUIManager.h"
#include "MainPatch.h"
#include "MapAttrExt.h"
#include "Language.h"
#include "GameProtocol.h"
#include "CharacterInfo.h"
#include "HookManager.h"
#include "CameraNew.h"
#include "WindowProc.h"
#include "ShadowRenderer.h"
#include "DecalRenderer.h"

Controller gController;
CAntiLag gAntiLag;

static DWORD g_dwAntiLagSkipNext = MAIN_ANTILAG_SKIP_NEXT;

// dump 10D1CF90
Controller::Controller()
{
	this->m_hInstance = NULL;
	this->m_hKeyboardHook = NULL;
	this->m_dwKeyTime = 0;
	this->m_btUnused14 = 0;
	this->m_hMouseHook = NULL;
}

// dump 10D1CFC0
Controller::~Controller()
{
	this->SetKeyboardHook(false);
	this->SetMouseHook(false);
}

// dump 10D1D010
bool Controller::Init(HINSTANCE hInstance)
{
	this->m_hInstance = hInstance;

	this->SetKeyboardHook(true);
	return this->SetMouseHook(true);
}

// dump 10D1D3B0: the SDK releases a successfully removed hook handle so it can be installed again.
bool Controller::SetKeyboardHook(bool bInstall)
{
	if (bInstall == false)
	{
		if (UnhookWindowsHookEx(this->m_hKeyboardHook) == FALSE)
		{
			return false;
		}

		this->m_hKeyboardHook = NULL;
		return true;
	}

	if (this->m_hKeyboardHook != NULL)
	{
		return true;
	}

	this->m_hKeyboardHook = SetWindowsHookExA(WH_KEYBOARD, &Controller::KeyboardProc, this->m_hInstance, GetCurrentThreadId());

	return this->m_hKeyboardHook != NULL;
}

// dump 10D1D400
bool Controller::SetMouseHook(bool bInstall)
{
	if (bInstall == false)
	{
		if (UnhookWindowsHookEx(this->m_hMouseHook) == FALSE)
		{
			return false;
		}

		this->m_hMouseHook = NULL;
		return true;
	}

	if (this->m_hMouseHook != NULL)
	{
		return true;
	}

	this->m_hMouseHook = SetWindowsHookExA(WH_MOUSE, &Controller::MouseProc, this->m_hInstance, GetCurrentThreadId());

	return this->m_hMouseHook != NULL;
}

// dump 10D1D030
bool __stdcall Controller::IsKeyDown(char cKey)
{
	return (GetAsyncKeyState(cKey) & 0x8000) != 0;
}

// dump 10D1D050
LRESULT CALLBACK Controller::KeyboardProc(int nCode, WPARAM wParam, LPARAM lParam)
{
	if (GetTickCount() - gController.m_dwKeyTime >= CONTROLLER_KEY_DELAY && (lParam & CONTROLLER_KEY_PREVIOUS) != 0 && nCode == HC_ACTION)
	{
		bool bShift = Controller::IsKeyDown(VK_SHIFT);

		switch (wParam)
		{
			case VK_INSERT:
				gCameraNew.SetKeepPosition(gCameraNew.IsKeepPosition() == false);	// dump 10D1D1C6 / 10D1D1D8
				break;

			case '0':
			case '1':
			case '2':
			case '3':
			case '4':
			case '5':
			case '6':
			case '7':
			case '8':
			case '9':
				if (bShift != false)
				{
					// dump 10D1D237..10D1D285: '1'..'4' 0..3, '5' 6, '6' 8, '7' 4, '8' 5, '9' 7, '0' 9
					static const int iSwitch[10] = { 9, 0, 1, 2, 3, 6, 8, 4, 5, 7 };

					gAntiLag.Switch(iSwitch[wParam - '0']);
				}
				break;

			case VK_F1:
				gNewUIManager.ToggleWindow(NEWUI_WINDOW_COMMAND);	// dump 10D1D0D2 (inlined: same steps)
				break;

			case VK_F6:
				gController.m_dwKeyTime = GetTickCount();	// dump 10D1D111
				gCameraNew.SetFreeCamera(gCameraNew.IsFreeCamera() == false);	// 10D19D20(10D184B0() == 0)
				break;

			case VK_F7:
				gCameraNew.ResetView();	// dump 10D1D13F
				break;

			case VK_F8:
				if (*(int*)(MAIN_SCENE) == 6)
				{
					g_bHideInterface = (g_bHideInterface == false);	// dump 10D1D162

					gGameProtocol.PostNotice(gLanguage.GetText(LANGUAGE_CAMERA_3D, (g_bHideInterface != false) ? 2 : 3).c_str());
				}
				break;

			case VK_F10:
				gController.m_dwKeyTime = GetTickCount();	// dump 10D1D149
				break;

			case VK_F12:
				if (gMapAttrExt.IsSwitchEnabled() != false)
				{
					gMapAttrExt.SetSwitch(gMapAttrExt.IsSwitchOn() == false);	// dump 10D1D1EF

					gGameProtocol.PostNotice(gLanguage.GetText(LANGUAGE_IN_GAME_GENERAL, (gMapAttrExt.IsSwitchOn() != false) ? 5 : 6).c_str());
				}
				break;
		}
	}

	return CallNextHookEx(gController.m_hKeyboardHook, nCode, wParam, lParam);
}

// main bytes of the switches: C3 (ret) when on, 55 (push ebp) when off
static void SetEntry(DWORD dwAddress, bool bOn)
{
	SetByte(dwAddress, (bOn != false) ? 0xC3 : 0x55);
}

// dump 10D16DB0: on -> retn N at the entry, off -> the prologue push ebp / mov ebp, esp back
static void SetEntryRetn(DWORD dwAddress, bool bOn, WORD wSize)
{
	if (bOn != false)
	{
		BYTE btCode[3] = { 0xC2, (BYTE)wSize, (BYTE)(wSize >> 8) };	// dump 10D77670
		SetCode(dwAddress, btCode, sizeof(btCode), sizeof(btCode));
	}
	else
	{
		BYTE btCode[3] = { 0x55, 0x8B, 0xEC };
		SetMemory(dwAddress, btCode, sizeof(btCode));
	}
}

// dump 10D16A70 (call at 0x117F63A): with switch +0x02 on the call returns 0, else the original 0x117F66C
static void __declspec(naked) AntiLagSkipHook()
{
	__asm
	{
		CMP BYTE PTR gAntiLag[2], 0;
		JNE SKIP;
		MOV EAX, DWORD PTR DS:[g_dwAntiLagSkipNext];
		JMP EAX;
	SKIP:
		XOR EAX, EAX;
		RET;
	}
}

CAntiLag::CAntiLag()
{
	this->m_bEnable = false;
	memset(this->m_bSwitch, 0, sizeof(this->m_bSwitch));
}

// dump 10D7D160: C3 FA:AA AntiLag
void CAntiLag::SetEnable(bool bEnable)
{
	this->m_bEnable = bEnable;
}

// dump 10D16A90
void CAntiLag::Init()
{
	this->m_bEnable = true;
	memset(this->m_bSwitch, 0, sizeof(this->m_bSwitch));

	SetOp(MAIN_ANTILAG_SKIP_CALL, ASM_CALL, (DWORD)&AntiLagSkipHook);
	SetOp(MAIN_ANTILAG_RANGE_CALL, ASM_CALL, (DWORD)&CAntiLag::IsInRange);
}

// dump 10D16A60 (call at 0x772501)
BOOL __cdecl CAntiLag::IsInRange(int iValue)
{
	return (DWORD)iValue <= 0x96;
}

// dump 10D16800: toggles one switch (off while the chat input of the main is active) and posts its AntiLag text with the
// new state
void CAntiLag::Switch(int iIndex)
{
	if (this->m_bEnable == false || ((BYTE(__thiscall*)(void*))MAIN_CHAT_INPUT)((void*)MAIN_CHAT_INPUT_OBJECT) == 1)
	{
		return;
	}

	char szText[0x200] = { 0 };
	int iText = -1;
	bool bOn = false;

	switch (iIndex)
	{
		case 0:	// dump 10D16D80
			bOn = (this->m_bSwitch[0] == false);
			SetEntry(0x0115A4A6, bOn);
			this->m_bSwitch[0] = bOn;
			iText = 0;
			break;

		case 1:	// dump 10D16B80
			bOn = (this->m_bSwitch[1] == false);
			SetEntry(0x01361BC8, bOn);
			SetWord(0x01467EAE, (bOn != false) ? 0 : 0x3E8);
			SetEntry(0x014AEE84, bOn);
			SetEntry(0x015D1D1E, bOn);
			SetEntry(0x014B5453, bOn);
			SetEntry(0x014B8A91, bOn);
			SetEntry(0x00ABAFC9, bOn);
			SetEntryRetn(0x00956D33, bOn, 0x18);
			SetEntry(0x0135A185, bOn);
			SetEntry(0x014B5FB0, bOn);
			SetEntry(0x013076A5, bOn);
			SetEntry(0x0135DDA2, bOn);
			SetEntry(0x015DAA5D, bOn);
			this->m_bSwitch[1] = bOn;
			iText = 1;
			break;

		case 2:	// dump 10D16B30 / 10D16B60: the byte value is the state
			bOn = (this->m_bSwitch[2] == false);
			SetByte(0x015C4EE7, bOn);
			SetByte(0x015C4E56, bOn);
			SetByte(0x015C476E, bOn);
			this->m_bSwitch[2] = bOn;
			iText = 2;
			break;

		case 3:	// dump 10D16CC0
			bOn = (this->m_bSwitch[3] == false);

			if (bOn != false)
			{
				MemSet(0x01637D2F, ASM_NOP, 5);
				MemSet(0x01637D51, ASM_NOP, 5);
			}
			else
			{
				SetOp(0x01637D2F, ASM_CALL, 0x00A0768F);
				SetOp(0x01637D51, ASM_CALL, 0x0071A809);
			}

			this->m_bSwitch[3] = bOn;
			iText = 3;
			break;

		case 4:	// dump 10D16C50
			bOn = (this->m_bSwitch[4] == false);
			SetEntry(0x015D2C57, bOn);
			this->m_bSwitch[4] = bOn;
			iText = 6;
			break;

		case 5:	// dump 10D16AD0
			bOn = (this->m_bSwitch[5] == false);
			SetEntry(0x015C902A, bOn);
			this->m_bSwitch[5] = bOn;
			iText = 7;
			break;

		case 6:	// dump 10D16C80
			bOn = (this->m_bSwitch[6] == false);

			if (bOn != false)
			{
				MemSet(0x00DC8A2F, ASM_NOP, 5);
			}
			else
			{
				SetOp(0x00DC8A2F, ASM_CALL, 0x015C902A);
			}

			this->m_bSwitch[6] = bOn;
			iText = 4;
			break;

		case 7:	// dump 10D16D50
			bOn = (this->m_bSwitch[7] == false);
			SetEntry(0x014AEB00, bOn);
			SetEntry(0x014B029C, bOn);
			this->m_bSwitch[7] = bOn;
			iText = 8;
			break;

		case 8:	// dump 10D16B00
			bOn = (this->m_bSwitch[8] == false);
			SetEntry(0x015C104C, bOn);
			this->m_bSwitch[8] = bOn;
			iText = 5;
			break;

		case 9:	// dump 10D16D20
			bOn = (this->m_bSwitch[9] == false);
			this->m_bSwitch[9] = bOn;
			gShadowRenderer.SetDisabled(bOn);	// S22 IGC_dump.dll sub_10D16D20 -> sub_10D81E50.
			iText = 9;
			break;
	}

	if (iText >= 0)
	{
		sprintf_s(szText, gLanguage.GetText(LANGUAGE_ANTI_LAG, iText).c_str(), (int)bOn);	// dump 10D169F0 (10D16E30)
	}

	this->UpdateEngine();

	gGameProtocol.PostNotice(szText);	// dump 10D16A14
}

// dump 10D16DF0: (switch +2 and +5 and +7) or switch +6
void CAntiLag::UpdateEngine()
{
	bool bOn = (this->m_bSwitch[1] != false && this->m_bSwitch[4] != false && this->m_bSwitch[6] != false) || this->m_bSwitch[5] != false;

	gDecalRenderer.SetReduced(bOn);	// S22 IGC_dump.dll sub_10D82590 -> sub_10D81FA0.
}

// dump 10D1D360
LRESULT CALLBACK Controller::MouseProc(int nCode, WPARAM wParam, LPARAM lParam)
{
	if (nCode < 0)
	{
		return CallNextHookEx(gController.m_hMouseHook, nCode, wParam, lParam);
	}

	if (GetForegroundWindow() == gWindowProc.GetWindow() && gCameraNew.MouseProc((POINT*)lParam, wParam) == true)	// dump 10D1D37B
	{
		return 1;
	}

	return CallNextHookEx(gController.m_hMouseHook, nCode, wParam, lParam);
}
