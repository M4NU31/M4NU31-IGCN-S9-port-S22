//////////////////////////////////////////////////////////////////////
// MainPatch.cpp
#include "stdafx.h"
#include "ClientModelRegistry.h"
#include "MainPatch.h"
#include "HookManager.h"
#include "ServerInfo.h"
#include "Language.h"
#include "ReconnectSystem.h"
#include "CustomRank.h"
#include "UIItemRender.h"
#include "NewUIManager.h"

CMainPatch g_MainPatch;

// dump CMainPatch +0x04 / +0x08 / +0x0C (static data 10EDFA54..10EDFA5C)
static DWORD g_dwUploaderState = 0xFFFFFFFF;
static DWORD g_dwUploaderResult = 0xFFFFFFFF;
static DWORD g_dwUploaderExit = 0x00FAC980;	// epilogue of the main function that holds 0xFAC452

// dump 10D6D4F0: called from 0xFAC452 (webzen SFTP uploader of the main, CUploaderSftp), leaves the function at once
// with its SEH state -1 and result -1
static void __declspec(naked) UploaderSkip()
{
	__asm
	{
		MOV EDX, DWORD PTR DS:[g_dwUploaderState];
		MOV DWORD PTR SS:[EBP - 4], EDX;
		MOV EAX, DWORD PTR DS:[g_dwUploaderResult];
		JMP DWORD PTR DS:[g_dwUploaderExit];
	}
}

CMainPatch::CMainPatch()
{
}

CMainPatch::~CMainPatch()
{
}

static DWORD g_dwRenderCall = MAIN_RENDER_CALL;

// dump 10FB1A70: the interface is hidden (no DLL window, no UI pass of the main); F8 of Controller::KeyboardProc (10D1D162)
bool g_bHideInterface = false;

// part of 10D733C0 before the call of the main
static void __cdecl RenderUiLayer0()
{
	gNewUIManager.Render(0);	// dump 10D733D0
}

// part of 10D733C0 after the call of the main
static void __cdecl RenderUi()
{
	if (gNewUIManager.m_bMainUIFocus == false)
	{
		gNewUIManager.Render(1);	// dump 10D733EC (else inside the UI pass of the main, CNewUIManager RenderLayerHook)
	}

	gUIItemRender.FrameTick(gNewUIManager.m_bMainUIFocus == false);	// dump 10D73404
	gNewUIManager.RenderTopMost();	// dump 10D7340E
	gNewUIManager.Update();			// dump 10D73418
	gReconnectSystem.Render();		// dump 10D7E870
}

// part of 10D733C0 while the interface is hidden
static void __cdecl RenderUiHidden()
{
	gReconnectSystem.Render();	// dump 10D7E870
}

// dump 10D733C0: replaces the call of 0x16370CC in the render of the main (UI pass); the registers of the main are kept for
// its call (the dump calls it from its own body)
static void __declspec(naked) RenderHook()
{
	__asm
	{
		CMP BYTE PTR DS:[g_bHideInterface], 0;
		JNE HIDDEN;
		PUSHAD;
		CALL RenderUiLayer0;
		POPAD;
		CALL DWORD PTR DS:[g_dwRenderCall];
		JMP RenderUi;
	HIDDEN:
		JMP RenderUiHidden;
	}
}

struct INTERFACE_BITMAP_INFO	// dump 10E8B0B0: name, bitmap id
{
	const char* Name;
	int Bitmap;
};

static const INTERFACE_BITMAP_INFO g_InterfaceBitmap[MAX_INTERFACE_BITMAP] =
{
	{ "Custom\\Interface\\UI\\CommandWindowFrame.tga", 0x1871A },
	{ "Custom\\Interface\\UI\\Macros.tga", 0x1871B },
	{ "Custom\\Interface\\UI\\window-character-name.tga", 0x1871C },
	{ "Custom\\Interface\\UI\\cutoff-add-stat.tga", 0x1871D },
	{ "Custom\\Interface\\UI\\rank_uiv2.tga", 0x1871E },
	{ "Custom\\Interface\\UI\\utils.tga", 0x1871F },
	{ "Custom\\Interface\\UI\\cut-off-item-bank.tga", 0x18720 },
	{ "Custom\\Interface\\UI\\daily_reward.tga", 0x18721 },
	{ "Interface\\m_main.tga", 0x18722 },
};

static bool g_bInterfaceBitmapFailed[MAX_INTERFACE_BITMAP];	// dump 10FD4CF8: not loaded by LoadInterfaceBitmaps
static int g_iInterfaceBitmapCheck = 0;						// dump 10FD4D04: next bitmap of CheckInterfaceBitmaps

// dump 10D73140
void CMainPatch::LoadInterfaceBitmaps()
{
	for (int i = 0; i < MAX_INTERFACE_BITMAP; i++)
	{
		((tMainLoadBitmap)MAIN_LOAD_BITMAP)(g_InterfaceBitmap[i].Name, g_InterfaceBitmap[i].Bitmap, GL_LINEAR, GL_CLAMP, 1, 0);

		g_bInterfaceBitmapFailed[i] = IsBitmapLoaded(g_InterfaceBitmap[i].Bitmap) == false;
	}
}

// dump 10D72590: one bitmap a frame; a loaded bitmap that the main released is loaded again (a bitmap that failed at
// the start is not retried)
void CMainPatch::CheckInterfaceBitmaps()
{
	int i = ((unsigned int)g_iInterfaceBitmapCheck < MAX_INTERFACE_BITMAP) ? g_iInterfaceBitmapCheck : 0;

	g_iInterfaceBitmapCheck = i + 1;

	if (g_bInterfaceBitmapFailed[i] != false || IsBitmapLoaded(g_InterfaceBitmap[i].Bitmap) != false)
	{
		return;
	}

	((tMainLoadBitmap)MAIN_LOAD_BITMAP)(g_InterfaceBitmap[i].Name, g_InterfaceBitmap[i].Bitmap, GL_LINEAR, GL_CLAMP, 1, 0);

	g_bInterfaceBitmapFailed[i] = IsBitmapLoaded(g_InterfaceBitmap[i].Bitmap) == false;
}

// dump 10D73100: texture with a width and a height
bool CMainPatch::IsBitmapLoaded(int iBitmap)
{
	BYTE* lpTexture = ((tMainGetTexture)MAIN_GET_TEXTURE)((void*)MAIN_BITMAP_MANAGER, iBitmap);

	if (lpTexture == NULL)
	{
		return false;
	}

	return *(float*)&lpTexture[0x204] > 0.0f && *(float*)&lpTexture[0x208] > 0.0f;
}

// dump 10D6D140: every dword equal to dwOld in the code of the main (byte by byte) becomes dwNew
void CMainPatch::ReplaceAddress(DWORD dwOld, DWORD dwNew)
{
	for (DWORD dwAddr = 0x00401000; dwAddr < 0x01D1BFFD; dwAddr++)
	{
		if (*(DWORD*)dwAddr == dwOld)
		{
			SetMemory(dwAddr, &dwNew, sizeof(dwNew));
		}
	}
}

static const char* g_lpszInGameText[3];	// dump 10FB0F68 / 10FB0F6C / 10FB0F70: CLanguage In-game 0 / 1 / 2
static bool g_bMapCallHandled = false;		// dump 10FB0F74

static DWORD g_dwMainTextNext = MAIN_TEXT_HOOK_NEXT;			// dump 10EDFA60
static DWORD g_dwMainClearNext = MAIN_CLEAR_HOOK_NEXT;			// dump 10EDFA64
static DWORD g_dwMainArgNext = MAIN_ARG_HOOK_NEXT;				// dump 10EDFA68
static DWORD g_dwMainMapNext = MAIN_MAP_CALL_HOOK_NEXT;		// dump 10EDFA6C
static DWORD g_dwMainMapHandled = MAIN_MAP_CALL_HANDLED;		// dump 10EDFA70
static DWORD g_dwMainText1Next = MAIN_TEXT1_HOOK_NEXT;			// dump 10EDFA74
static DWORD g_dwMainText2Next = MAIN_TEXT2_HOOK_NEXT;			// dump 10EDFA78

// dump 10D6D1A0 (jmp at 0xC85A2F): the text In-game 0 instead of the string of 0x6228E0
static void __declspec(naked) MainTextHook()
{
	__asm
	{
		PUSH DWORD PTR DS:[g_lpszInGameText + 0];
		LEA EAX, SS:[EBP - 0x104];
		PUSH EAX;
		JMP DWORD PTR DS:[g_dwMainTextNext];
	}
}

// dump 10D6D180 (jmp at the start of 0x93C23C): clears ecx +0x84, then the prologue of the main
static void __declspec(naked) MainClearHook()
{
	__asm
	{
		AND DWORD PTR DS:[ECX + 0x84], 0;
		PUSH EBP;
		MOV EBP, ESP;
		PUSH -1;
		JMP DWORD PTR DS:[g_dwMainClearNext];
	}
}

// dump 10D6D1C0 (jmp at 0x113AA31): the call 0x7E2C75 gets [ebp + 0x18] instead of 0 as its first argument
static void __declspec(naked) MainArgHook()
{
	__asm
	{
		PUSH DWORD PTR SS:[EBP + 0x18];
		PUSH DWORD PTR SS:[EBP + 0x14];
		PUSH DWORD PTR SS:[EBP + 0x10];
		PUSH DWORD PTR SS:[EBP + 0xC];
		PUSH DWORD PTR SS:[EBP + 8];
		JMP DWORD PTR DS:[g_dwMainArgNext];
	}
}

// dump 10D6D220: the values 113, 114 and 196..204 of [ebp + 8] do the calls of 0xFC9FC2 without the check of 0xFC9755
// (meaning of the values not identified). The dump pushes the two values once: 0x163A7BD is cdecl and leaves them,
// 0x1052535 (thiscall, ret 8) takes them as its arguments.
static bool __cdecl MainMapCall(int iValue, int iArg)
{
	switch (iValue)
	{
		case 113:
		case 114:
		case 198:
		case 199:
		case 201:
		case 202:
		case 203:
		case 204:
			((tMainMapCall2)MAIN_MAP_CALL2)(((tMainMapCall1)MAIN_MAP_CALL1)(iValue, iArg), iValue, iArg);
			return true;

		case 196:
		case 197:
		case 200:
			((tMainMapCall2)MAIN_MAP_CALL2)(((tMainMapCall1)MAIN_MAP_CALL1)(iValue, iArg), iValue, iArg);
			((tMainMapCall3)MAIN_MAP_CALL3)(*(void**)MAIN_MAP_CALL3_OBJECT);
			return true;
	}

	return false;
}

// dump 10D6D1E0 (jmp at 0xFC975B)
static void __declspec(naked) MainMapCallHook()
{
	__asm
	{
		PUSHAD;
		PUSHFD;
		MOV EAX, DWORD PTR SS:[EBP + 0x10];
		PUSH EAX;
		MOV EAX, DWORD PTR SS:[EBP + 8];
		PUSH EAX;
		CALL MainMapCall;
		ADD ESP, 8;
		MOV BYTE PTR DS:[g_bMapCallHandled], AL;
		POPFD;
		POPAD;
		CMP BYTE PTR DS:[g_bMapCallHandled], 0;
		JE ORIGINAL;
		JMP DWORD PTR DS:[g_dwMainMapHandled];
	ORIGINAL:
		MOV EAX, DWORD PTR SS:[EBP + 8];
		MOV DWORD PTR SS:[EBP - 0x1C0], EAX;
		JMP DWORD PTR DS:[g_dwMainMapNext];
	}
}

// dump 10D6D310 (jmp at 0xFCE07F): the text In-game 1 instead of the string 0x1D69EC4
static void __declspec(naked) MainText1Hook()
{
	__asm
	{
		PUSH DWORD PTR DS:[g_lpszInGameText + 4];
		JMP DWORD PTR DS:[g_dwMainText1Next];
	}
}

// dump 10D6D320 (jmp at 0xFCE0B3): the text In-game 2 instead of the string 0x1D69ED8
static void __declspec(naked) MainText2Hook()
{
	__asm
	{
		PUSH DWORD PTR DS:[g_lpszInGameText + 8];
		JMP DWORD PTR DS:[g_dwMainText2Next];
	}
}

// dump 10D6D2F0: C1 FA:A1 btLiftPKPartyRestriction
void CMainPatch::PatchLiftPKPartyRestriction()
{
	SetJump(0x0147D881, 0x0147D901, 0);
}

// S22 IGC_dump.dll sub_10D6D330: initialization owner; its tail is split into SetMainPatches.
// Local correction of main_dump.exe sub_1023D1D at 1024319/102431E restores the W-level mask and shift.
void CMainPatch::Init()
{
	this->SetConnectionInfo();
	this->SetClientPatches();
	this->SetMainPatches();

	// Local correction of S22 main_dump.exe sub_1023D1D, 1024319/102431E:
	// W uses bits16..23; sub_160D2C3 and GS sub_1405D28F0 preserve four levels.
	SetByte(0x0102431C, 0xFF);
	SetByte(0x0102431D, 0x00);
	SetByte(0x01024320, 0x10);

	// Up to 4 inventory expansions (GameServer Common.ini MaxInventoryExpansion). The game object init 0x80D071 builds the
	// CGFxExtensionBagFrame grids with CreateGrids 0x7FEF0F(type 2, 8 columns, 4 rows, count 2): 'push 2' at 0x80E44C -> 4.
	// With 2 grids a 3rd/4th expansion crashed at login (null grid in 0x822AC6). Only patched if the bytes match.
	if (*(BYTE*)0x0080E44C == 0x6A && *(BYTE*)0x0080E44D == 0x02 && *(BYTE*)0x0080E44E == 0x6A && *(BYTE*)0x0080E44F == 0x04)
	{
		SetByte(0x0080E44D, 0x04);
	}
}

// dump 10D6CF80 (the tail of 10D6D330); the purpose of the single values is not identified, each one is written as the
// dump writes it
void CMainPatch::SetMainPatches()
{
	g_lpszInGameText[0] = gLanguage.GetTextPtr(LANGUAGE_IN_GAME_GENERAL, 0);
	g_lpszInGameText[1] = gLanguage.GetTextPtr(LANGUAGE_IN_GAME_GENERAL, 1);
	g_lpszInGameText[2] = gLanguage.GetTextPtr(LANGUAGE_IN_GAME_GENERAL, 2);

	SetWord(0x00A7F485, 3000);			// 2500 (0x9C4) -> 3000
	MemSet(0x009C6AAB, 0x3C, 1);		// 0x21 -> 0x3C
	ChangeAddress(0x0087DED3, (DWORD)g_ServerInfo.GetMainFileName());		// push "mu.exe" -> the file name of the main
	ChangeAddress(0x01630012, (DWORD)g_ServerInfo.GetScreenShotFormat());	// push "Screen(...).jpg" -> ".\<Path>\Screen(...).jpg"

	SetOp(MAIN_TEXT_HOOK, ASM_JMP, (DWORD)&MainTextHook);
	SetOp(MAIN_CLEAR_HOOK, ASM_JMP, (DWORD)&MainClearHook);
	SetOp(MAIN_ARG_HOOK, ASM_JMP, (DWORD)&MainArgHook);

	MemSet(0x007E49A0, 1, 1);			// cmp [ebp + 0x18], 0 -> cmp [ebp + 0x18], 1
	SetByte(0x007E4D61, 0xFE);			// and [eax + 0x32C4], 0 -> and [eax + 0x32C4], 0xFFFFFFFE
	SetByte(0x007E4ED7, 0xFE);			// same
	SetByte(0x00FCC1B6, 0xFE);			// and [eax + 0x68], 0 -> and [eax + 0x68], 0xFFFFFFFE
	SetByte(0x00FCC285, 0xFE);			// same

	SetOp(MAIN_MAP_CALL_HOOK, ASM_JMP, (DWORD)&MainMapCallHook);
	SetOp(MAIN_TEXT1_HOOK, ASM_JMP, (DWORD)&MainText1Hook);
	SetOp(MAIN_TEXT2_HOOK, ASM_JMP, (DWORD)&MainText2Hook);

	BYTE btMovzxWord[4] = { 0x0F, 0xB7, 0x40, 0x08 };	// dump 10D6D0C5: movzx eax, byte [eax + 9] -> movzx eax, word [eax + 8]
	SetCode(0x01005B95, btMovzxWord, sizeof(btMovzxWord), 0);

	ChangeAddress(0x011839EB, 0xAAAAA);	// 0xFA -> 0xAAAAA
	ForceJump(0x00FD568D);				// jne -> jmp
	MemSet(0x01003270, ASM_JMPS, 1);	// jne -> jmp short
	SetWord(0x00C2EA11, 0x7FFE);		// cmp [ebp + 8], 0x3AF9 (bitmap index) -> 0x7FFE

	gClientModelRegistry.Init();	// S22 sub_10D2D7C0: model-name lookup for Game scripts.

	ChangeAddress(0x00A00F52, 100000);	// cmp [ebp - 8], 0x7FFFFFFF -> 100000

	SetOp(MAIN_RENDER_HOOK, ASM_CALL, (DWORD)&RenderHook);	// dump 10D6D128: 10D77510(E8, 0x16381BE, 10D733C0)
}

// dump 10D6CDB0
void CMainPatch::SetConnectionInfo()
{
	DWORD dwHost = (DWORD)g_ServerInfo.GetIp();
	char* lpszVersion = g_ServerInfo.GetVersion();
	DWORD dwPassword = (DWORD)g_ServerInfo.GetLangMPRPassword();

	SetMemory(MAIN_CS_HOST, &dwHost, 4);
	SetWord(MAIN_CS_PORT, g_ServerInfo.GetPort());

	SetByte(MAIN_CLIENT_VERSION + 0, lpszVersion[0] + 1);
	SetByte(MAIN_CLIENT_VERSION + 1, lpszVersion[1] + 2);
	SetByte(MAIN_CLIENT_VERSION + 2, lpszVersion[2] + 3);
	SetByte(MAIN_CLIENT_VERSION + 3, lpszVersion[3] + 4);
	SetByte(MAIN_CLIENT_VERSION + 4, lpszVersion[4] + 5);
	SetMemory(MAIN_CLIENT_SERIAL, g_ServerInfo.GetSerial(), 16);

	MemSet(0x00FB86DB, ASM_NOP, 353);	// purpose not identified (startup code of the main, after 0x6BCF0F)
	SetJump(0x00FB80F5, 0x00FB8221, 0);	// the main jumps into its protector here: go on with the "MuClient" mutex code
	MemSet(0x00FB804B, ASM_NOP, 2);		// jne before the "MuShareMem" shared memory
	MemSet(0x01605426, ASM_JMPS, 1);	// je -> jmp: "> ResourceGuard Error!!" check
	ForceJump(0x00FFFCFA);				// "> ResourceGuard Error!!" check
	MemSet(0x01605596, ASM_JMPS, 1);	// je -> jmp: "> ResourceGuard Error!!" check
	MemSet(0x0163957E, ASM_JMPS, 1);	// purpose not identified

	BYTE btRetn[3] = { 0xC2, 0x0C, 0x00 };	// dump 10D77670: retn 12
	SetCode(0x0163CE80, btRetn, sizeof(btRetn), 0);

	MemSet(0x00ACA2B3, ASM_RETN, 1);	// purpose not identified (function of the network code of the main)
	MemSet(0x00AC9D54, ASM_RETN, 1);	// purpose not identified (function before the SendPacket 0xAC9E55)
	MemSet(0x0162FFD4, ASM_NOP, 10);	// mov ecx, 0xC139408 / call 0xA00F21
	MemSet(0x00FA97CB, ASM_NOP, 6);		// call [0x1D1C1F4]
	MemSet(0x00FA98FD, ASM_NOP, 6);		// call [0x1D1C1F4]
	SetOp(0x00FAC452, ASM_CALL, (DWORD)&UploaderSkip);
	SetMemory(MAIN_LANGMPR_PASSWORD, &dwPassword, 4);
	MemSet(0x00FAD2C0, ASM_NOP, 5);		// call 0xFAEDAE
}

// dump 10D6D350: purpose of the single patches not identified yet (je -> jmp and NOPs)
void CMainPatch::SetClientPatches()
{
	MemSet(0x016343DC, ASM_NOP, 148);
	MemSet(0x009DAA1E, ASM_RETN, 1);
	SetJump(0x00FCE850, 0x00FCEA60, 0);
	MemSet(0x00938A61, ASM_NOP, 7);
	MemSet(0x00908923, ASM_NOP, 7);
	MemSet(0x0068E939, ASM_JMPS, 1);
	MemSet(0x007FEDBF, ASM_JMPS, 1);
	MemSet(0x009A8603, ASM_JMPS, 1);
	MemSet(0x00C91014, ASM_JMPS, 1);
	MemSet(0x00C9473D, ASM_JMPS, 1);
	MemSet(0x01031669, ASM_JMPS, 1);
	MemSet(0x01067DEF, ASM_JMPS, 1);
	MemSet(0x01134F70, ASM_JMPS, 1);
	MemSet(0x014842E1, ASM_JMPS, 1);
	MemSet(0x01484CC3, ASM_JMPS, 1);
	MemSet(0x01484E6E, ASM_JMPS, 1);
	MemSet(0x014B211C, ASM_JMPS, 1);
	MemSet(0x01630188, ASM_JMPS, 1);
	MemSet(0x01634939, ASM_JMPS, 1);
	MemSet(0x01634D67, ASM_JMPS, 1);
	MemSet(0x01638306, ASM_JMPS, 1);
	MemSet(0x01639420, ASM_JMPS, 1);
	MemSet(0x0165852C, ASM_JMPS, 1);
}
