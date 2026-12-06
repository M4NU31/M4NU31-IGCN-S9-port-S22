//////////////////////////////////////////////////////////////////////
// FontWatch.cpp
#include "stdafx.h"
#include "FontWatch.h"
#include "DllConsole.h"
#include "Config.h"
#include "Language.h"
#include "WindowProc.h"
#include "..\Library\MinHook\include\MinHook.h"

CFontWatch gFontWatch;

// dump 10E8C698: CLanguage section 0, text 9 (face name)
static const wchar_t* g_lpszFontWatchMessage = L"Data\\Interface\\GFx\\fontconfig.txt names the font '%s', which the font library does not carry.\n\nMap $NormalFont to a font that fonts/fonts_all.swf holds, or add this font to the library.";

// dump 10E8C838: CLanguage section 0, text 10 (title)
static const wchar_t* g_lpszFontWatchTitle = L"Font configuration";

// dump 10D8A500
CFontWatch::CFontWatch()
{
	this->m_bStarted = false;
	this->m_lCalls = 0;
	this->m_lCapture = 0;

	memset(this->m_szFace, 0, sizeof(this->m_szFace));

	this->m_lpGetGlyphOutlineW = GetGlyphOutlineW;	// dump 10D15400: from the import table
	this->m_lpGetGlyphOutlineA = GetGlyphOutlineA;	// native saved pointer 10FE1C30
}

// dump 10D8A570: process-wide A/W interception; source-only MinHook backend.
void CFontWatch::Init()
{
	if (this->m_bStarted != false || g_Config.GetFontLibCheck() == false ||
		InterlockedCompareExchange(&this->m_lCapture, FONTWATCH_CAPTURE_ABORT, FONTWATCH_CAPTURE_ABORT) == FONTWATCH_CAPTURE_ABORT)
	{
		return;
	}

	InterlockedExchange(&this->m_lCapture, FONTWATCH_CAPTURE_STARTING);
	HANDLE hThread = CreateThread(NULL, 0, WatchThread, this, 0, NULL);

	if (hThread == NULL)
	{
		InterlockedExchange(&this->m_lCapture, FONTWATCH_CAPTURE_IDLE);
		gDllConsole.Log("[FontWatch] could not create watch thread");
		return;
	}

	if (this->InstallGlyphHooks() == false)
	{
		// The helper latches ABORT before rollback. This worker cannot enter Report.
		DWORD dwWait = WaitForSingleObject(hThread, INFINITE);
		CloseHandle(hThread);
		if (dwWait != WAIT_OBJECT_0)
		{
			gDllConsole.Log("[FontWatch] could not join aborted watch thread");
		}
		return;
	}

	this->m_bStarted = true;
	InterlockedExchange(&this->m_lCapture, FONTWATCH_CAPTURE_IDLE);
	CloseHandle(hThread);
}

// SDK-local backend for the two native Detours targets. All trampolines are
// published before either entry point is enabled. Installation is Setup-only.
bool CFontWatch::InstallGlyphHooks()
{
	LPVOID lpTargetW = reinterpret_cast<LPVOID>(GetGlyphOutlineW);
	LPVOID lpTargetA = reinterpret_cast<LPVOID>(GetGlyphOutlineA);
	LPVOID lpOriginalW = NULL;
	LPVOID lpOriginalA = NULL;
	bool bOwnW = false;
	bool bOwnA = false;
	const char* lpszStage = "initialize hook engine";
	MH_STATUS Status = MH_Initialize();

	if (Status != MH_OK && Status != MH_ERROR_ALREADY_INITIALIZED)
	{
		goto ABORT_INSTALL;
	}

	lpszStage = "create GetGlyphOutlineW hook";
	Status = MH_CreateHook(lpTargetW, reinterpret_cast<LPVOID>(&CFontWatch::GetGlyphOutlineWHook), &lpOriginalW);
	if (Status != MH_OK)
	{
		goto ABORT_INSTALL;
	}
	bOwnW = true;
	this->m_lpGetGlyphOutlineW = reinterpret_cast<GETGLYPHOUTLINEW>(lpOriginalW);

	lpszStage = "create GetGlyphOutlineA hook";
	Status = MH_CreateHook(lpTargetA, reinterpret_cast<LPVOID>(&CFontWatch::GetGlyphOutlineAHook), &lpOriginalA);
	if (Status != MH_OK)
	{
		goto ABORT_INSTALL;
	}
	bOwnA = true;
	this->m_lpGetGlyphOutlineA = reinterpret_cast<GETGLYPHOUTLINEA>(lpOriginalA);

	lpszStage = "enable GetGlyphOutlineW hook";
	Status = MH_EnableHook(lpTargetW);
	if (Status != MH_OK)
	{
		goto ABORT_INSTALL;
	}

	lpszStage = "enable GetGlyphOutlineA hook";
	Status = MH_EnableHook(lpTargetA);
	if (Status != MH_OK)
	{
		goto ABORT_INSTALL;
	}
	return true;

ABORT_INSTALL:
	InterlockedExchange(&this->m_lCapture, FONTWATCH_CAPTURE_ABORT);
	if (bOwnA != false)
	{
		MH_STATUS Rollback = MH_DisableHook(lpTargetA);
		if (Rollback != MH_OK && Rollback != MH_ERROR_DISABLED)
		{
			gDllConsole.Log("[FontWatch] could not disable A hook after failure (%d)", static_cast<int>(Rollback));
		}
	}
	if (bOwnW != false)
	{
		MH_STATUS Rollback = MH_DisableHook(lpTargetW);
		if (Rollback != MH_OK && Rollback != MH_ERROR_DISABLED)
		{
			gDllConsole.Log("[FontWatch] could not disable W hook after failure (%d)", static_cast<int>(Rollback));
		}
	}
	// Never free a trampoline: a suspended/resumed thread or an in-flight hook
	// can still use it even after a failed enable. ABORT prevents another Init.
	// The library records, original pointers and DLL must live for the process.
	gDllConsole.Log("[FontWatch] could not %s (%d)", lpszStage, static_cast<int>(Status));
	return false;
}

// dump 10D8A530: ANSI uses the same HDC capture and forwards its own arguments.
DWORD WINAPI CFontWatch::GetGlyphOutlineAHook(HDC hDC, UINT uChar, UINT uFormat, LPGLYPHMETRICS lpgm, DWORD cbBuffer, LPVOID lpvBuffer, const MAT2* lpmat2)
{
	gFontWatch.OnGlyph(hDC);
	return gFontWatch.m_lpGetGlyphOutlineA(hDC, uChar, uFormat, lpgm, cbBuffer, lpvBuffer, lpmat2);
}

// dump 10D8A550: counts the call, then the original function
DWORD WINAPI CFontWatch::GetGlyphOutlineWHook(HDC hDC, UINT uChar, UINT uFormat, LPGLYPHMETRICS lpgm, DWORD cbBuffer, LPVOID lpvBuffer, const MAT2* lpmat2)
{
	gFontWatch.OnGlyph(hDC);
	return gFontWatch.m_lpGetGlyphOutlineW(hDC, uChar, uFormat, lpgm, cbBuffer, lpvBuffer, lpmat2);
}

// dump 10D8A890
DWORD WINAPI CFontWatch::WatchThread(LPVOID lpParam)
{
	((CFontWatch*)lpParam)->Watch();
	return 0;
}

// dump 10D8A600
void CFontWatch::OnGlyph(HDC hDC)
{
	LONG lCapture = InterlockedCompareExchange(&this->m_lCapture, FONTWATCH_CAPTURE_IDLE, FONTWATCH_CAPTURE_IDLE);
	if (lCapture == FONTWATCH_CAPTURE_STARTING || lCapture == FONTWATCH_CAPTURE_ABORT)
	{
		return;
	}
	InterlockedIncrement(&this->m_lCalls);

	if (InterlockedCompareExchange(&this->m_lCapture, FONTWATCH_CAPTURE_WRITING, FONTWATCH_CAPTURE_REQUESTED) != FONTWATCH_CAPTURE_REQUESTED)
	{
		return;
	}

	LOGFONTW LogFont;

	memset(&LogFont, 0, sizeof(LogFont));

	if (GetObjectW(GetCurrentObject(hDC, OBJ_FONT), sizeof(LogFont), &LogFont) != 0 && LogFont.lfFaceName[0] != 0)
	{
		wcscpy_s(this->m_szFace, FONTWATCH_NAME_SIZE, LogFont.lfFaceName);
		// Release the completed immutable face only after the copy, never before it.
		InterlockedExchange(&this->m_lCapture, FONTWATCH_CAPTURE_READY);
	}
	else
	{
		InterlockedExchange(&this->m_lCapture, FONTWATCH_CAPTURE_IDLE);
	}
}

// dump 10D8A840: every second the calls of the last second; at FONTWATCH_MIN_CALLS the next call takes the face name,
// and one second later the warning (once; the thread ends)
void CFontWatch::Watch()
{
	// Init creates the worker before publishing a successfully installed hook.
	while (InterlockedCompareExchange(&this->m_lCapture, FONTWATCH_CAPTURE_STARTING, FONTWATCH_CAPTURE_STARTING) == FONTWATCH_CAPTURE_STARTING)
	{
		Sleep(1);
	}

	if (InterlockedCompareExchange(&this->m_lCapture, FONTWATCH_CAPTURE_ABORT, FONTWATCH_CAPTURE_ABORT) == FONTWATCH_CAPTURE_ABORT)
	{
		return;
	}

	while (true)
	{
		Sleep(FONTWATCH_INTERVAL);

		DWORD dwCalls = (DWORD)InterlockedExchange(&this->m_lCalls, 0);

		if (dwCalls < FONTWATCH_MIN_CALLS)
		{
			continue;
		}

		// Do not overwrite a writer in flight or an already published face.
		InterlockedCompareExchange(&this->m_lCapture, FONTWATCH_CAPTURE_REQUESTED, FONTWATCH_CAPTURE_IDLE);
		Sleep(FONTWATCH_INTERVAL);

		if (InterlockedCompareExchange(&this->m_lCapture, FONTWATCH_CAPTURE_READY, FONTWATCH_CAPTURE_READY) != FONTWATCH_CAPTURE_READY || this->m_szFace[0] == 0)
		{
			continue;
		}

		this->Report(dwCalls);
		return;
	}
}

// dump 10D8A690
void CFontWatch::Report(DWORD dwCalls)
{
	wchar_t szMessage[FONTWATCH_MESSAGE_SIZE];

	memset(szMessage, 0, sizeof(szMessage));

	std::wstring strFormat = gLanguage.GetTextW(LANGUAGE_GAME_WINDOW, 9, g_lpszFontWatchMessage);

	swprintf_s(szMessage, FONTWATCH_MESSAGE_SIZE, strFormat.c_str(), this->m_szFace);

	char szFace[0x60];

	memset(szFace, 0, sizeof(szFace));

	WideCharToMultiByte(CP_ACP, 0, this->m_szFace, -1, szFace, sizeof(szFace), NULL, NULL);

	gDllConsole.Log(FONTWATCH_LOG_TEXT, dwCalls, szFace);	// dump 10D8A75C

	std::wstring strTitle = gLanguage.GetTextW(LANGUAGE_GAME_WINDOW, 10, g_lpszFontWatchTitle);

	MessageBoxW(gWindowProc.GetWindow(), szMessage, strTitle.c_str(), MB_ICONWARNING | MB_SETFOREGROUND);
}
