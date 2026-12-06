//////////////////////////////////////////////////////////////////////
// Controller.h
// S22 keyboard / mouse hooks of the main thread, dump IGC.dll 22.1.1.0 T4: RTTI Controller (vftable 10E841E4), object
// 10EFB6F0 (0x18 bytes, constructor 10D1CF90 in the static init).
//
// CWindowProc::CreateMainWindow (10DBD98F) calls Init with the instance of the main after the window is created: a
// WH_KEYBOARD hook (KeyboardProc 10D1D050) and a WH_MOUSE hook (MouseProc 10D1D360) on the current thread. The keys act
// once per press (previous key state set, HC_ACTION) and not within 300 ms of F6 / F10:
//  - F1: shows / hides the command window of CNewUIManager.
//  - F8 (game scene): hides / shows the interface (CMainPatch 10FB1A70) with a notice (Camera3D texts 2 / 3).
//  - F12 (CMapAttrExt +0xCC set): switches CMapAttrExt +0xCD with a notice (In-game texts 5 / 6).
//  - F10: only the time of the last key.
//  - Shift + 0..9: the ten anti-lag switches of CAntiLag (10EEB420, 10D16800), on once the server sends C3 FA:AA with
//    HelperCmd.xml active.
//  - Insert (10D19C10 with 10D18490), F6 (10D19D20 with 10D184B0), F7 (10D19460) and the mouse (10D18930, main window
//    in front): CCameraNew 10EEB438.
//
// CAntiLag (object 10EEB420, 11 bytes, no RTTI; name of its CustomText section AntiLag and of the GS plugin HelperCmd.xml):
// C3 FA:AA (10D7C810, VM, emulated with _port\tools\emu\t_fa_aa.py) gives it the AntiLag byte of the server (10D7D160) and
// with 1 calls Init (10D16A90: on, switches off, call 0x117F63A -> 10D16A70 and 0x772501 -> 10D16A60). Each switch patches
// the main (C3 = ret / 55 = push ebp at the entry of a function of the main, or NOP / call) and posts its AntiLag text.
#ifndef CONTROLLER_H
#define CONTROLLER_H

#define CONTROLLER_KEY_DELAY		300			// dump 10D1D087: ms after F6 / F10 without keys
#define CONTROLLER_KEY_PREVIOUS		0x40000000	// dump 10D1D092: lParam bit 30, previous key state

#define ANTILAG_MAX_SWITCH			10
#define MAIN_CHAT_INPUT				0x0083A966	// bool __thiscall (0x2096090): 1 = no switch (dump 10D16820)
#define MAIN_CHAT_INPUT_OBJECT		0x02096090
#define MAIN_ANTILAG_SKIP_CALL		0x0117F63A	// call -> 10D16A70 (original 0x117F66C)
#define MAIN_ANTILAG_SKIP_NEXT		0x0117F66C
#define MAIN_ANTILAG_RANGE_CALL		0x00772501	// call -> 10D16A60

class Controller
{
public:
	Controller();			// dump 10D1CF90
	virtual ~Controller();	// dump 10D1CFC0 (scalar deleting 10D1CFD0)

	bool Init(HINSTANCE hInstance);			// dump 10D1D010
	bool SetKeyboardHook(bool bInstall);	// dump 10D1D3B0
	bool SetMouseHook(bool bInstall);		// dump 10D1D400

	static bool __stdcall IsKeyDown(char cKey);	// dump 10D1D030
	static LRESULT CALLBACK KeyboardProc(int nCode, WPARAM wParam, LPARAM lParam);	// dump 10D1D050
	static LRESULT CALLBACK MouseProc(int nCode, WPARAM wParam, LPARAM lParam);		// dump 10D1D360

private:
	HINSTANCE m_hInstance;		// +0x04 instance of the main (hook module)
	HHOOK m_hKeyboardHook;		// +0x08 (10EFB6F8)
	HHOOK m_hMouseHook;			// +0x0C (10EFB6FC)
	DWORD m_dwKeyTime;			// +0x10 (10EFB700) GetTickCount of the last F6 / F10
	BYTE m_btUnused14;			// +0x14 cleared by the constructor, no other access found
};

extern Controller gController;	// dump 10EFB6F0

class CAntiLag
{
public:
	CAntiLag();

	void SetEnable(bool bEnable);	// dump 10D7D160
	void Init();					// dump 10D16A90
	void Switch(int iIndex);		// dump 10D16800
	void UpdateEngine();			// dump 10D16DF0

	static BOOL __cdecl IsInRange(int iValue);	// dump 10D16A60

public:
	bool m_bEnable;							// +0x00
	bool m_bSwitch[ANTILAG_MAX_SWITCH];		// +0x01..+0x0A (+0x02 read by 10D16A70)
};

extern CAntiLag gAntiLag;	// dump 10EEB420
#endif
