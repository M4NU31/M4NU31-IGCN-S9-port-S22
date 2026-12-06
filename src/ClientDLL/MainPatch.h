//////////////////////////////////////////////////////////////////////
// MainPatch.h
// S22 patches of the main, dump IGC.dll 22.1.1.0 T4: RTTI CMainPatch (vftable 10E89D2C), global object 10EDFA50.
// The main is the IGC main.exe (timestamp 6AA8BAF3); its unpacked image is 08_Main_Season22\main_dump_SCY.exe.
//
// Init (10D6D330) = SetConnectionInfo (10D6CDB0) + SetClientPatches (10D6D350) + SetMainPatches (10D6CF80: values of the
// main, the file name of the main and the screenshot format of ServerInfo, the In-game texts 0..2 of CLanguage in three
// places, the stubs 10D6D1A0 / 10D6D180 / 10D6D1C0 / 10D6D1E0 / 10D6D310 / 10D6D320 and the render hook 0x16381BE ->
// 10D733C0: windows of CNewUIManager around the UI pass of the main, CUIItemRender and the reconnect window; the hide flag
// 10FB1A70 is switched by F8 of Controller).
// Native2D7C0 model-name registry hook is installed by SetMainPatches.
#ifndef MAINPATCH_H
#define MAINPATCH_H

// main.exe addresses used by the connection (verified in main_dump_SCY.exe.c)
#define MAIN_CS_HOST			0x0205E664	// char* off_205E664 = "connect.muonline.co.kr", passed to the connect sub_FC72B1
#define MAIN_CS_PORT			0x0205E668	// WORD word_205E668 = 44405
#define MAIN_CLIENT_VERSION		0x0205DFEC	// BYTE[5] client version, each digit + 1..5 (read back by the login F3:03)
#define MAIN_CLIENT_SERIAL		0x0205DFF4	// BYTE[16] client serial
#define MAIN_LANGMPR_PASSWORD	0x00D832D2	// imm32 of the push of the Lang.mpr password
#define MAIN_RENDER_HOOK		0x016381BE	// call 0x16370CC in the render of the main
#define MAIN_RENDER_CALL		0x016370CC
#define MAIN_LOAD_BITMAP			0x0163A47B	// LoadBitmap(name, id, filter, wrap, ?, ?) (cdecl)
#define MAIN_BITMAP_MANAGER		0x0C139408	// bitmap manager of the main (ecx of MAIN_GET_TEXTURE)
#define MAIN_GET_TEXTURE		0x00C40B17	// texture of a bitmap id (__thiscall, NULL when not loaded); float width +0x204,
										// height +0x208

#define MAIN_TEXT_HOOK			0x00C85A2F	// push eax (string of 0x6228E0) / lea / push -> 10D6D1A0
#define MAIN_TEXT_HOOK_NEXT		0x00C85A37
#define MAIN_CLEAR_HOOK			0x0093C23C	// prologue push ebp / mov ebp, esp / push -1 -> 10D6D180
#define MAIN_CLEAR_HOOK_NEXT	0x0093C241
#define MAIN_ARG_HOOK			0x0113AA31	// push 0 / 4 pushes before the call 0x7E2C75 -> 10D6D1C0
#define MAIN_ARG_HOOK_NEXT		0x0113AA3F
#define MAIN_MAP_CALL_HOOK		0x00FC975B	// mov eax, [ebp + 8] / mov [ebp - 0x1C0], eax -> 10D6D1E0
#define MAIN_MAP_CALL_HOOK_NEXT	0x00FC9764
#define MAIN_MAP_CALL_HANDLED	0x00FC9FD5	// after the calls of 0xFC9FC2
#define MAIN_MAP_CALL1			0x0163A7BD	// void* __cdecl (value, arg): leaves its two arguments to MAIN_MAP_CALL2
#define MAIN_MAP_CALL2			0x01052535	// thiscall (value, arg), ret 8
#define MAIN_MAP_CALL3			0x00743043	// thiscall ()
#define MAIN_MAP_CALL3_OBJECT	0x02091348
#define MAIN_TEXT1_HOOK			0x00FCE07F	// push 0x1D69EC4 -> 10D6D310
#define MAIN_TEXT1_HOOK_NEXT	0x00FCE084
#define MAIN_TEXT2_HOOK			0x00FCE0B3	// push 0x1D69ED8 -> 10D6D320
#define MAIN_TEXT2_HOOK_NEXT	0x00FCE0B8

#define MAX_INTERFACE_BITMAP	9		// dump 10E8B0B0: custom UI bitmaps loaded with the rank images

typedef void (__cdecl* tMainLoadBitmap)(const char* lpszName, int iBitmap, int iFilter, int iWrap, int iCheck, int iArg);
typedef BYTE* (__thiscall* tMainGetTexture)(void* lpManager, int iBitmap);
typedef void* (__cdecl* tMainMapCall1)(int iValue, int iArg);
typedef void (__thiscall* tMainMapCall2)(void* lpThis, int iValue, int iArg);
typedef void (__thiscall* tMainMapCall3)(void* lpThis);

class CMainPatch
{
public:
	CMainPatch();
	virtual ~CMainPatch();

	void Init();				// dump 10D6D330 (without 10D2D7C0, see the header)
	static void PatchLiftPKPartyRestriction();	// dump 10D6D2F0: C1 FA:A1 btLiftPKPartyRestriction

	static void LoadInterfaceBitmaps();		// dump 10D73140 (from CCustomRank::LoadBitmaps)
	static void CheckInterfaceBitmaps();	// dump 10D72590 (scene hook of CWindowProc, one bitmap a frame)
	static bool IsBitmapLoaded(int iBitmap);	// dump 10D73100
	static void ReplaceAddress(DWORD dwOld, DWORD dwNew);	// dump 10D6D140: every dword dwOld of 0x401000..0x1D1BFFD

private:
	void SetConnectionInfo();	// dump 10D6CDB0
	void SetClientPatches();	// dump 10D6D350
	void SetMainPatches();		// dump 10D6CF80
};

extern CMainPatch g_MainPatch;	// dump 10EDFA50
extern bool g_bHideInterface;	// dump 10FB1A70
#endif
