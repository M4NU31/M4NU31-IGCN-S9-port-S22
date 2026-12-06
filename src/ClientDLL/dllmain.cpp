// dllmain.cpp : Defines the entry point for the DLL application.
// S22 start of IGC.dll 22.1.1.0 T4 (dump base 0x10D10000): DllMain (10D71D80) runs Init at load, before the main is unpacked.
// The 9.5 DllMain hooks (S9 main addresses) are gone; the S22 systems are started by Setup in the order of the dump.
#include "stdafx.h"
#include "Config.h"
#include "Language.h"
#include "ServerInfo.h"
#include "MainPatch.h"
#include "TraceIO.h"
#include "WindowSize.h"
#include "ProtocolParse.h"
#include "WindowProc.h"
#include "DiscordRPC.h"
#include "ReconnectSystem.h"
#include "CharacterInfo.h"
#include "AntiHack.h"
#include "FontRenderer.h"
#include "FontWatch.h"
#include "CustomRank.h"
#include "RankBar.h"
#include "CharacterSelect.h"
#include "ItemExt.h"
#include "CustomJewels.h"
#include "ItemStaticOption.h"
#include "ExtendedOption.h"
#include "ItemSellSystem.h"
#include "FlagSystem.h"
#include "MapAttrExt.h"
#include "EventManagerEx.h"
#include "ServerListDisplay.h"
#include "GensExt.h"
#include "SpecialShop.h"
#include "ModelView.h"
#include "DailyReward.h"
#include "ItemBankMng.h"
#include "CustomMonster.h"
#include "CustomMap.h"
#include "LangExtension.h"
#include "DllConsole.h"
#include "CameraNew.h"
#include "IGCDashboard.h"

#define MAIN_INIT_CHECK		0x0205DFEC	// first version byte of the main: '1' + 1 once the protector unpacked the main data
#define MAIN_INIT_VALUE		0x32

static BYTE GetMainInitByte()
{
	BYTE btValue = 0;

	ReadProcessMemory(GetCurrentProcess(), (LPCVOID)MAIN_INIT_CHECK, &btValue, 1, NULL);

	return btValue;
}

// dump 10D71BD0
static void Setup()
{
	if (g_Config.GetDebugConsole() == true)	// ours: config.ini [Debug] Console = 1
	{
		gDllConsole.Init(DLLCONSOLE_TITLE);	// dump 10D2EE60 (10F95F20)
	}
	g_ServerInfo.Load(SERVERINFO_FILE);	// dump 10D7F610 (10FDAF68)
	gLangExtension.Init();				// dump 10D77080 (10FDA4B8, virtualized: its native part 10D77010)
	g_MainPatch.Init();					// dump 10D6D330 (10EDFA50)
	gWindowProc.Init();					// dump 10DBBD10 (10FE4D58)
	gDiscordRPC.Init();				// Discord Rich Presence, ServerInfo.xml <Discord> (not in the dump)
	gFontRenderer.Init(g_Config.GetFontSize());	// dump 10DB6390 (10FE3908, [InstallFont] Size 10EFB6BC)
	gProtocolParse.Init();				// dump 10D7D720 (10FDAE98)
	gAntiHack.Init();					// dump 10D165E0 (10EEB3F0)
	gFontWatch.Init();					// dump 10D8A570 (10FE1BE0)
	gCameraNew.Init();					// dump 10D185D0 (10EEB438, virtualized: by emulation)
	gCustomRank.Init();					// dump 10D2E3B0 (10F93B08)
	gRankBar.Clear();					// dump 10D71880 (10FB1050)
	gCharacterInfo.Init();				// dump 10D1B090 (10EEB5D0)
	gCharacterSelect.Init();			// dump 10D1BC30 (10EFB658)
	gItemExt.Init();					// dump 10D74020 (10FD9F88)
	gCustomJewels.Init();				// dump 10D258C0 (10EFDED4)
	gItemStaticOption.Init();			// dump 10D3DDD0 (10F9A720)
	gExtendedOption.Init();				// dump 10D31A90 (10F98B70)
	gItemSellSystem.Init();				// dump 10D3A1F0 (10F9A618)
	gFlagSystem.Init();					// dump 10D345B0 (10F98C08)
	gMapAttrExt.Init();					// dump 10D6D690 (10FB0F78)
	gEventManagerEx.Init();				// dump 10D721F0 (10FB16CC)
	gServerListDisplay.Init();			// dump 10D80990 (10FDB46C)
	gGensExt.Init();					// dump 10D72380 (10FB16F0)
	gReconnectSystem.Init();			// dump 10D7E260 (10FDAEDC)
	gIGCDashboard.Init();				// S22 IGC_dump.dll sub_10D366D0 (10F98E74).
	gItemBankMng.Init();				// dump 10D37770 (10F9A608, virtualized: rebuilt loader)
	gDailyReward.Init();				// dump 10D2E9D0 (10F95DD8, virtualized: rebuilt loader)
	gSpecialShop.Init();				// dump 10D34AC0 (10F98C38)
	gCustomMap.Init();	// S22 IGC_dump.dll sub_10D28340; resources keep main owners.
	gCustomMonster.Init();				// dump 10D2B430 (10EC6068): level hook, CustomMonster.xdc and the custom-monster/Game hooks
	gModelView.Init();					// dump 10D68A40 (10FA34C0)
}

// dump 10D71D20
static DWORD WINAPI InitThread(LPVOID lpParam)
{
	while (GetMainInitByte() != MAIN_INIT_VALUE)
	{
		Sleep(1);
	}

	Setup();
	return 0;
}

// dump 10D71B70 (export ?Init@@YAHXZ)
__declspec(dllexport) int Init()
{
	g_Config.Load();	// dump 10D1C590 (10EFB670)

	WindowSize::Init();	// ours: config.ini [Display] Width/Height, before TraceIO so it owns the AdjustWindowRect hook

	if (g_Config.GetTraceIO() == true)	// ours: config.ini [Debug] TraceIO = 1
	{
		TraceIO::Init();
	}
	gLanguage.Init();	// dump 10D45A10 (10F9B270)
	gFontLoader.CheckFont();	// dump 10DB3CF0 (10FE38F8)

	if (GetMainInitByte() != MAIN_INIT_VALUE)
	{
		CreateThread(NULL, 0, InitThread, NULL, 0, NULL);
	}

	return 1;
}

// dump 10D71D80 (called by dllmain_dispatch 10E4294B after the CRT init): Init at DLL_PROCESS_ATTACH, so that the setup thread
// waits for the unpacked main and patches it before its WinMain checks run (the main never calls the export itself)
BOOL APIENTRY DllMain (HMODULE hModule, DWORD ul_reason_for_call, LPVOID lpReserved)
{
	if (ul_reason_for_call == DLL_PROCESS_ATTACH)
	{
		Init();
	}

	return TRUE;
}

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG
//////////////////////////////////////////////////////////////////////
