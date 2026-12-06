//////////////////////////////////////////////////////////////////////
// WindowSize.cpp
// Ours (2026-12-05): see WindowSize.h.
#include "stdafx.h"
#include "WindowSize.h"
#include "Config.h"
#include "TraceIO.h"

#define WINDOWSIZE_MAIN_WIDTH		0x0205E604	// int WindowWidth of the main
#define WINDOWSIZE_MAIN_HEIGHT		0x0205E608	// int WindowHeight of the main

namespace
{
	typedef BOOL(WINAPI* tAdjustWindowRect)(LPRECT, DWORD, BOOL);
	tAdjustWindowRect oAdjustWindowRect = NULL;
	int g_iWidth = 0;
	int g_iHeight = 0;
	bool g_bApplied = false;
	typedef LSTATUS(WINAPI* tRegSetValueExA)(HKEY, LPCSTR, DWORD, DWORD, const BYTE*, DWORD);
	tRegSetValueExA oRegSetValueExA = NULL;

	void Apply(const char* lpszWhere)
	{
		TraceIO::Log("[WindowSize] %s: main %dx%d -> %dx%d", lpszWhere, *(int*)WINDOWSIZE_MAIN_WIDTH, *(int*)WINDOWSIZE_MAIN_HEIGHT, g_iWidth, g_iHeight);
		*(int*)WINDOWSIZE_MAIN_WIDTH = g_iWidth;
		*(int*)WINDOWSIZE_MAIN_HEIGHT = g_iHeight;
	}

	// The main copies its size from its display-mode object (found 2026-12-05 with a hardware write watch):
	//   00FBC1E7  8B 85 C4 FC FF FF   mov eax, [ebp-33C]
	//   00FBC1ED  8B 40 6C            mov eax, [eax+6C]
	//   00FBC1F0  A3 04 E6 05 02      mov [0205E604], eax     WindowWidth
	//   00FBC1F5  same with +70 -> [0205E608]                 WindowHeight
	// Each 14-byte group becomes mov dword [addr], size + 4 nops, so the main lays out everything with our size.
	const DWORD WINDOWSIZE_CODE_WIDTH = 0x00FBC1E7;
	const DWORD WINDOWSIZE_CODE_HEIGHT = 0x00FBC1F5;

	bool PatchStore(DWORD dwCode, BYTE btField, DWORD dwTarget, int iValue)
	{
		BYTE btExpected[14] = { 0x8B, 0x85, 0xC4, 0xFC, 0xFF, 0xFF, 0x8B, 0x40, btField, 0xA3, 0, 0, 0, 0 };
		memcpy(&btExpected[10], &dwTarget, 4);

		if (memcmp((const void*)dwCode, btExpected, sizeof(btExpected)) != 0)
		{
			const BYTE* lpCode = (const BYTE*)dwCode;
			TraceIO::Log("[WindowSize] code at %08X differs (%02X %02X %02X %02X ...), not patched", dwCode, lpCode[0], lpCode[1], lpCode[2], lpCode[3]);
			return false;
		}

		BYTE btPatch[14] = { 0xC7, 0x05, 0, 0, 0, 0, 0, 0, 0, 0, 0x90, 0x90, 0x90, 0x90 };
		memcpy(&btPatch[2], &dwTarget, 4);
		memcpy(&btPatch[6], &iValue, 4);

		DWORD dwOld = 0;
		VirtualProtect((void*)dwCode, sizeof(btPatch), PAGE_EXECUTE_READWRITE, &dwOld);
		memcpy((void*)dwCode, btPatch, sizeof(btPatch));
		VirtualProtect((void*)dwCode, sizeof(btPatch), dwOld, &dwOld);
		FlushInstructionCache(GetCurrentProcess(), (void*)dwCode, sizeof(btPatch));
		return true;
	}

	void PatchSizeCode()
	{
		bool bWidth = PatchStore(WINDOWSIZE_CODE_WIDTH, 0x6C, WINDOWSIZE_MAIN_WIDTH, g_iWidth);
		bool bHeight = PatchStore(WINDOWSIZE_CODE_HEIGHT, 0x70, WINDOWSIZE_MAIN_HEIGHT, g_iHeight);
		TraceIO::Log("[WindowSize] size code patched: width %d, height %d", bWidth, bHeight);
	}

	// The main stores the LauncherOption.if values in HKCU\Software\Webzen\Mu\Config right after reading the file
	// (DisplayDeviceModeIndex, FullScreenMode, then Exe): earliest known point after it picked its size, well before it
	// lays out the UI. Writing the size only at AdjustWindowRect left the login UI placed for 800x600.
	LSTATUS WINAPI hRegSetValueExA(HKEY hKey, LPCSTR lpValueName, DWORD dwReserved, DWORD dwType, const BYTE* lpData, DWORD cbData)
	{
		LSTATUS lResult = oRegSetValueExA(hKey, lpValueName, dwReserved, dwType, lpData, cbData);

		if (g_bApplied == false && lpValueName != NULL && lstrcmpiA(lpValueName, "Exe") == 0)
		{
			g_bApplied = true;
			Apply("after LauncherOption.if");
			PatchSizeCode();
		}

		return lResult;
	}

	BOOL WINAPI hAdjustWindowRect(LPRECT lpRect, DWORD dwStyle, BOOL bMenu)
	{
		// the game window, just before CreateWindowEx: logs whether the main kept the early size, forces it otherwise
		static bool s_bWindow = false;

		if (s_bWindow == false && lpRect != NULL && lpRect->left == 0 && lpRect->top == 0
			&& lpRect->right == *(int*)WINDOWSIZE_MAIN_WIDTH && lpRect->bottom == *(int*)WINDOWSIZE_MAIN_HEIGHT)
		{
			s_bWindow = true;

			if (lpRect->right != g_iWidth || lpRect->bottom != g_iHeight)
			{
				Apply("AdjustWindowRect (early size lost)");
				lpRect->right = g_iWidth;
				lpRect->bottom = g_iHeight;
			}
			else
			{
				TraceIO::Log("[WindowSize] AdjustWindowRect: main kept %dx%d", g_iWidth, g_iHeight);
			}
		}

		return oAdjustWindowRect(lpRect, dwStyle, bMenu);
	}
}

void WindowSize::Init()
{
	g_iWidth = g_Config.GetWindowWidth();
	g_iHeight = g_Config.GetWindowHeight();

	if (g_iWidth < 640 || g_iHeight < 480 || g_iWidth > 7680 || g_iHeight > 4320)
	{
		return;
	}

	LoadLibraryA("user32.dll");
	LoadLibraryA("advapi32.dll");
	oRegSetValueExA = (tRegSetValueExA)TraceIO::HotPatch("advapi32.dll", "RegSetValueExA", (void*)hRegSetValueExA);
	oAdjustWindowRect = (tAdjustWindowRect)TraceIO::HotPatch("user32.dll", "AdjustWindowRect", (void*)hAdjustWindowRect);
}
