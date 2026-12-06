//////////////////////////////////////////////////////////////////////
// TraceIO.cpp
// Ours (2026-12-05): see TraceIO.h.
#include "stdafx.h"
#include "TraceIO.h"

namespace
{
	HANDLE g_hTraceFile = INVALID_HANDLE_VALUE;
	CRITICAL_SECTION g_csTrace;
	bool g_bTraceReady = false;

	const BYTE g_btHotPatch[5] = { 0x8B, 0xFF, 0x55, 0x8B, 0xEC };

	// Replaces the 5-byte prologue of lpTarget by a jump to lpDetour; returns the trampoline (prologue + jump back).
	void* HookHotPatch(const char* lpszModule, const char* lpszName, void* lpDetour)
	{
		HMODULE hModule = GetModuleHandleA(lpszModule);
		BYTE* lpTarget = (hModule != NULL) ? (BYTE*)GetProcAddress(hModule, lpszName) : NULL;

		if (lpTarget == NULL)
		{
			TraceIO::Log("[hook] %s!%s not found", lpszModule, lpszName);
			return NULL;
		}

		if (memcmp(lpTarget, g_btHotPatch, sizeof(g_btHotPatch)) != 0)
		{
			TraceIO::Log("[hook] %s!%s skipped (prologue %02X %02X %02X %02X %02X)", lpszModule, lpszName,
				lpTarget[0], lpTarget[1], lpTarget[2], lpTarget[3], lpTarget[4]);
			return NULL;
		}

		BYTE* lpTrampoline = (BYTE*)VirtualAlloc(NULL, 16, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);

		if (lpTrampoline == NULL)
		{
			return NULL;
		}

		memcpy(lpTrampoline, lpTarget, 5);
		lpTrampoline[5] = 0xE9;
		*(DWORD*)(lpTrampoline + 6) = (DWORD)((lpTarget + 5) - (lpTrampoline + 10));

		DWORD dwOld = 0;

		if (VirtualProtect(lpTarget, 5, PAGE_EXECUTE_READWRITE, &dwOld) == FALSE)
		{
			VirtualFree(lpTrampoline, 0, MEM_RELEASE);
			return NULL;
		}

		lpTarget[0] = 0xE9;
		*(DWORD*)(lpTarget + 1) = (DWORD)((BYTE*)lpDetour - (lpTarget + 5));
		VirtualProtect(lpTarget, 5, dwOld, &dwOld);
		FlushInstructionCache(GetCurrentProcess(), lpTarget, 5);

		TraceIO::Log("[hook] %s!%s installed", lpszModule, lpszName);
		return lpTrampoline;
	}

	std::string Narrow(const wchar_t* lpszText)
	{
		if (lpszText == NULL)
		{
			return "(null)";
		}

		if (IS_INTRESOURCE(lpszText))
		{
			char szAtom[16];
			wsprintfA(szAtom, "#%u", (UINT)(ULONG_PTR)lpszText);
			return szAtom;
		}

		char szText[512] = { 0 };
		WideCharToMultiByte(CP_UTF8, 0, lpszText, -1, szText, sizeof(szText) - 1, NULL, NULL);
		return szText;
	}

	std::string SafeA(const char* lpszText)
	{
		if (lpszText == NULL)
		{
			return "(null)";
		}

		if (IS_INTRESOURCE(lpszText))
		{
			char szAtom[16];
			wsprintfA(szAtom, "#%u", (UINT)(ULONG_PTR)lpszText);
			return szAtom;
		}

		return std::string(lpszText).substr(0, 400);
	}

	// Registry data as text: DWORD as number, strings as text, others as size.
	std::string RegData(DWORD dwType, const BYTE* lpData, DWORD dwSize, bool bWide)
	{
		char szText[600] = { 0 };

		if (lpData == NULL)
		{
			wsprintfA(szText, "type %u size %u (no buffer)", dwType, dwSize);
		}
		else if (dwType == REG_DWORD && dwSize >= 4)
		{
			wsprintfA(szText, "DWORD %u (0x%X)", *(DWORD*)lpData, *(DWORD*)lpData);
		}
		else if (dwType == REG_SZ || dwType == REG_EXPAND_SZ)
		{
			std::string strValue = bWide ? Narrow((const wchar_t*)lpData) : SafeA((const char*)lpData);
			_snprintf_s(szText, sizeof(szText), _TRUNCATE, "SZ \"%s\"", strValue.c_str());
		}
		else
		{
			wsprintfA(szText, "type %u size %u", dwType, dwSize);
		}

		return szText;
	}

	// --- registry
	typedef LSTATUS (WINAPI* tRegOpenKeyExA)(HKEY, LPCSTR, DWORD, REGSAM, PHKEY);
	typedef LSTATUS (WINAPI* tRegOpenKeyExW)(HKEY, LPCWSTR, DWORD, REGSAM, PHKEY);
	typedef LSTATUS (WINAPI* tRegQueryValueExA)(HKEY, LPCSTR, LPDWORD, LPDWORD, LPBYTE, LPDWORD);
	typedef LSTATUS (WINAPI* tRegQueryValueExW)(HKEY, LPCWSTR, LPDWORD, LPDWORD, LPBYTE, LPDWORD);
	typedef LSTATUS (WINAPI* tRegGetValueA)(HKEY, LPCSTR, LPCSTR, DWORD, LPDWORD, PVOID, LPDWORD);
	typedef LSTATUS (WINAPI* tRegGetValueW)(HKEY, LPCWSTR, LPCWSTR, DWORD, LPDWORD, PVOID, LPDWORD);
	typedef LSTATUS (WINAPI* tRegSetValueExA)(HKEY, LPCSTR, DWORD, DWORD, const BYTE*, DWORD);
	typedef LSTATUS (WINAPI* tRegSetValueExW)(HKEY, LPCWSTR, DWORD, DWORD, const BYTE*, DWORD);

	tRegOpenKeyExA oRegOpenKeyExA_adv, oRegOpenKeyExA_k32, oRegOpenKeyExA_kb;
	tRegOpenKeyExW oRegOpenKeyExW_adv, oRegOpenKeyExW_k32, oRegOpenKeyExW_kb;
	tRegQueryValueExA oRegQueryValueExA_adv, oRegQueryValueExA_k32, oRegQueryValueExA_kb;
	tRegQueryValueExW oRegQueryValueExW_adv, oRegQueryValueExW_k32, oRegQueryValueExW_kb;
	typedef LSTATUS(WINAPI* tRegCreateKeyExA)(HKEY, LPCSTR, DWORD, LPSTR, DWORD, REGSAM, LPSECURITY_ATTRIBUTES, PHKEY, LPDWORD);
	tRegCreateKeyExA oRegCreateKeyExA_kb;
	tRegGetValueA oRegGetValueA_adv;
	tRegGetValueW oRegGetValueW_adv;
	tRegSetValueExA oRegSetValueExA_adv;
	tRegSetValueExW oRegSetValueExW_adv;

	LSTATUS LogOpenA(tRegOpenKeyExA fn, const char* lpszTag, HKEY hKey, LPCSTR lpSubKey, DWORD dwOptions, REGSAM samDesired, PHKEY phkResult)
	{
		LSTATUS lResult = fn(hKey, lpSubKey, dwOptions, samDesired, phkResult);
		TraceIO::Log("RegOpenKeyExA%s(%p, \"%s\") = %d -> %p", lpszTag, hKey, SafeA(lpSubKey).c_str(), lResult, (phkResult != NULL && lResult == 0) ? *phkResult : NULL);
		return lResult;
	}

	LSTATUS LogOpenW(tRegOpenKeyExW fn, const char* lpszTag, HKEY hKey, LPCWSTR lpSubKey, DWORD dwOptions, REGSAM samDesired, PHKEY phkResult)
	{
		LSTATUS lResult = fn(hKey, lpSubKey, dwOptions, samDesired, phkResult);
		TraceIO::Log("RegOpenKeyExW%s(%p, \"%s\") = %d -> %p", lpszTag, hKey, Narrow(lpSubKey).c_str(), lResult, (phkResult != NULL && lResult == 0) ? *phkResult : NULL);
		return lResult;
	}

	LSTATUS LogQueryA(tRegQueryValueExA fn, const char* lpszTag, HKEY hKey, LPCSTR lpValueName, LPDWORD lpReserved, LPDWORD lpType, LPBYTE lpData, LPDWORD lpcbData)
	{
		DWORD dwType = 0;
		LSTATUS lResult = fn(hKey, lpValueName, lpReserved, (lpType != NULL) ? lpType : &dwType, lpData, lpcbData);
		DWORD dwRealType = (lpType != NULL) ? *lpType : dwType;
		TraceIO::Log("RegQueryValueExA%s(%p, \"%s\") = %d %s", lpszTag, hKey, SafeA(lpValueName).c_str(), lResult,
			(lResult == 0) ? RegData(dwRealType, lpData, (lpcbData != NULL) ? *lpcbData : 0, false).c_str() : "");
		return lResult;
	}

	LSTATUS LogQueryW(tRegQueryValueExW fn, const char* lpszTag, HKEY hKey, LPCWSTR lpValueName, LPDWORD lpReserved, LPDWORD lpType, LPBYTE lpData, LPDWORD lpcbData)
	{
		DWORD dwType = 0;
		LSTATUS lResult = fn(hKey, lpValueName, lpReserved, (lpType != NULL) ? lpType : &dwType, lpData, lpcbData);
		DWORD dwRealType = (lpType != NULL) ? *lpType : dwType;
		TraceIO::Log("RegQueryValueExW%s(%p, \"%s\") = %d %s", lpszTag, hKey, Narrow(lpValueName).c_str(), lResult,
			(lResult == 0) ? RegData(dwRealType, lpData, (lpcbData != NULL) ? *lpcbData : 0, true).c_str() : "");
		return lResult;
	}

	LSTATUS WINAPI hRegOpenKeyExA_adv(HKEY a, LPCSTR b, DWORD c, REGSAM d, PHKEY e) { return LogOpenA(oRegOpenKeyExA_adv, "", a, b, c, d, e); }
	LSTATUS WINAPI hRegOpenKeyExA_k32(HKEY a, LPCSTR b, DWORD c, REGSAM d, PHKEY e) { return LogOpenA(oRegOpenKeyExA_k32, "[k32]", a, b, c, d, e); }
	LSTATUS WINAPI hRegOpenKeyExW_adv(HKEY a, LPCWSTR b, DWORD c, REGSAM d, PHKEY e) { return LogOpenW(oRegOpenKeyExW_adv, "", a, b, c, d, e); }
	LSTATUS WINAPI hRegOpenKeyExW_k32(HKEY a, LPCWSTR b, DWORD c, REGSAM d, PHKEY e) { return LogOpenW(oRegOpenKeyExW_k32, "[k32]", a, b, c, d, e); }
	LSTATUS WINAPI hRegQueryValueExA_adv(HKEY a, LPCSTR b, LPDWORD c, LPDWORD d, LPBYTE e, LPDWORD f) { return LogQueryA(oRegQueryValueExA_adv, "", a, b, c, d, e, f); }
	LSTATUS WINAPI hRegQueryValueExA_k32(HKEY a, LPCSTR b, LPDWORD c, LPDWORD d, LPBYTE e, LPDWORD f) { return LogQueryA(oRegQueryValueExA_k32, "[k32]", a, b, c, d, e, f); }
	LSTATUS WINAPI hRegQueryValueExW_adv(HKEY a, LPCWSTR b, LPDWORD c, LPDWORD d, LPBYTE e, LPDWORD f) { return LogQueryW(oRegQueryValueExW_adv, "", a, b, c, d, e, f); }
	LSTATUS WINAPI hRegQueryValueExW_k32(HKEY a, LPCWSTR b, LPDWORD c, LPDWORD d, LPBYTE e, LPDWORD f) { return LogQueryW(oRegQueryValueExW_k32, "[k32]", a, b, c, d, e, f); }
	// advapi32's registry exports forward to kernelbase, so main.exe's import table points straight at these
	LSTATUS WINAPI hRegOpenKeyExA_kb(HKEY a, LPCSTR b, DWORD c, REGSAM d, PHKEY e) { return LogOpenA(oRegOpenKeyExA_kb, "[kb]", a, b, c, d, e); }
	LSTATUS WINAPI hRegOpenKeyExW_kb(HKEY a, LPCWSTR b, DWORD c, REGSAM d, PHKEY e) { return LogOpenW(oRegOpenKeyExW_kb, "[kb]", a, b, c, d, e); }
	LSTATUS WINAPI hRegQueryValueExA_kb(HKEY a, LPCSTR b, LPDWORD c, LPDWORD d, LPBYTE e, LPDWORD f) { return LogQueryA(oRegQueryValueExA_kb, "[kb]", a, b, c, d, e, f); }
	LSTATUS WINAPI hRegQueryValueExW_kb(HKEY a, LPCWSTR b, LPDWORD c, LPDWORD d, LPBYTE e, LPDWORD f) { return LogQueryW(oRegQueryValueExW_kb, "[kb]", a, b, c, d, e, f); }
	LSTATUS WINAPI hRegCreateKeyExA_kb(HKEY a, LPCSTR b, DWORD c, LPSTR d, DWORD e, REGSAM f, LPSECURITY_ATTRIBUTES g, PHKEY h, LPDWORD i)
	{
		LSTATUS lResult = oRegCreateKeyExA_kb(a, b, c, d, e, f, g, h, i);
		TraceIO::Log("[kb] RegCreateKeyExA(%08X, \"%s\") = %d -> %08X", (DWORD)(DWORD_PTR)a, (b != NULL) ? b : "(null)", lResult, (lResult == ERROR_SUCCESS && h != NULL) ? (DWORD)(DWORD_PTR)*h : 0);
		return lResult;
	}

	LSTATUS WINAPI hRegGetValueA_adv(HKEY hKey, LPCSTR lpSubKey, LPCSTR lpValue, DWORD dwFlags, LPDWORD pdwType, PVOID pvData, LPDWORD pcbData)
	{
		DWORD dwType = 0;
		LSTATUS lResult = oRegGetValueA_adv(hKey, lpSubKey, lpValue, dwFlags, (pdwType != NULL) ? pdwType : &dwType, pvData, pcbData);
		TraceIO::Log("RegGetValueA(%p, \"%s\", \"%s\") = %d %s", hKey, SafeA(lpSubKey).c_str(), SafeA(lpValue).c_str(), lResult,
			(lResult == 0) ? RegData((pdwType != NULL) ? *pdwType : dwType, (const BYTE*)pvData, (pcbData != NULL) ? *pcbData : 0, false).c_str() : "");
		return lResult;
	}

	LSTATUS WINAPI hRegGetValueW_adv(HKEY hKey, LPCWSTR lpSubKey, LPCWSTR lpValue, DWORD dwFlags, LPDWORD pdwType, PVOID pvData, LPDWORD pcbData)
	{
		DWORD dwType = 0;
		LSTATUS lResult = oRegGetValueW_adv(hKey, lpSubKey, lpValue, dwFlags, (pdwType != NULL) ? pdwType : &dwType, pvData, pcbData);
		TraceIO::Log("RegGetValueW(%p, \"%s\", \"%s\") = %d %s", hKey, Narrow(lpSubKey).c_str(), Narrow(lpValue).c_str(), lResult,
			(lResult == 0) ? RegData((pdwType != NULL) ? *pdwType : dwType, (const BYTE*)pvData, (pcbData != NULL) ? *pcbData : 0, true).c_str() : "");
		return lResult;
	}

	LSTATUS WINAPI hRegSetValueExA_adv(HKEY hKey, LPCSTR lpValueName, DWORD dwReserved, DWORD dwType, const BYTE* lpData, DWORD cbData)
	{
		TraceIO::Log("RegSetValueExA(%p, \"%s\") %s", hKey, SafeA(lpValueName).c_str(), RegData(dwType, lpData, cbData, false).c_str());
		return oRegSetValueExA_adv(hKey, lpValueName, dwReserved, dwType, lpData, cbData);
	}

	LSTATUS WINAPI hRegSetValueExW_adv(HKEY hKey, LPCWSTR lpValueName, DWORD dwReserved, DWORD dwType, const BYTE* lpData, DWORD cbData)
	{
		TraceIO::Log("RegSetValueExW(%p, \"%s\") %s", hKey, Narrow(lpValueName).c_str(), RegData(dwType, lpData, cbData, true).c_str());
		return oRegSetValueExW_adv(hKey, lpValueName, dwReserved, dwType, lpData, cbData);
	}

	// --- files and ini
	typedef HANDLE (WINAPI* tCreateFileA)(LPCSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD, DWORD, HANDLE);
	typedef HANDLE (WINAPI* tCreateFileW)(LPCWSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD, DWORD, HANDLE);
	typedef UINT (WINAPI* tGetPrivateProfileIntA)(LPCSTR, LPCSTR, INT, LPCSTR);
	typedef DWORD (WINAPI* tGetPrivateProfileStringA)(LPCSTR, LPCSTR, LPCSTR, LPSTR, DWORD, LPCSTR);

	tCreateFileA oCreateFileA;
	tCreateFileW oCreateFileW;
	tGetPrivateProfileIntA oGetPrivateProfileIntA;
	tGetPrivateProfileStringA oGetPrivateProfileStringA;

	HANDLE WINAPI hCreateFileA(LPCSTR a, DWORD b, DWORD c, LPSECURITY_ATTRIBUTES d, DWORD e, DWORD f, HANDLE g)
	{
		HANDLE hResult = oCreateFileA(a, b, c, d, e, f, g);
		TraceIO::Log("CreateFileA(\"%s\", access 0x%X, disp %u) = %s", SafeA(a).c_str(), b, e, (hResult == INVALID_HANDLE_VALUE) ? "FAIL" : "ok");
		return hResult;
	}

	HANDLE WINAPI hCreateFileW(LPCWSTR a, DWORD b, DWORD c, LPSECURITY_ATTRIBUTES d, DWORD e, DWORD f, HANDLE g)
	{
		HANDLE hResult = oCreateFileW(a, b, c, d, e, f, g);
		TraceIO::Log("CreateFileW(\"%s\", access 0x%X, disp %u) = %s", Narrow(a).c_str(), b, e, (hResult == INVALID_HANDLE_VALUE) ? "FAIL" : "ok");
		return hResult;
	}

	UINT WINAPI hGetPrivateProfileIntA(LPCSTR a, LPCSTR b, INT c, LPCSTR d)
	{
		UINT uResult = oGetPrivateProfileIntA(a, b, c, d);
		TraceIO::Log("GetPrivateProfileIntA([%s] %s, default %d, \"%s\") = %u", SafeA(a).c_str(), SafeA(b).c_str(), c, SafeA(d).c_str(), uResult);
		return uResult;
	}

	DWORD WINAPI hGetPrivateProfileStringA(LPCSTR a, LPCSTR b, LPCSTR c, LPSTR d, DWORD e, LPCSTR f)
	{
		DWORD dwResult = oGetPrivateProfileStringA(a, b, c, d, e, f);
		TraceIO::Log("GetPrivateProfileStringA([%s] %s, \"%s\") = \"%s\"", SafeA(a).c_str(), SafeA(b).c_str(), SafeA(f).c_str(), (d != NULL) ? SafeA(d).c_str() : "");
		return dwResult;
	}

	// --- display and window
	typedef BOOL (WINAPI* tEnumDisplaySettingsA)(LPCSTR, DWORD, DEVMODEA*);
	typedef BOOL (WINAPI* tEnumDisplaySettingsW)(LPCWSTR, DWORD, DEVMODEW*);
	typedef BOOL (WINAPI* tEnumDisplaySettingsExA)(LPCSTR, DWORD, DEVMODEA*, DWORD);
	typedef BOOL (WINAPI* tEnumDisplaySettingsExW)(LPCWSTR, DWORD, DEVMODEW*, DWORD);
	typedef LONG (WINAPI* tChangeDisplaySettingsA)(DEVMODEA*, DWORD);
	typedef LONG (WINAPI* tChangeDisplaySettingsExA)(LPCSTR, DEVMODEA*, HWND, DWORD, LPVOID);
	typedef HWND (WINAPI* tCreateWindowExA)(DWORD, LPCSTR, LPCSTR, DWORD, int, int, int, int, HWND, HMENU, HINSTANCE, LPVOID);
	typedef HWND (WINAPI* tCreateWindowExW)(DWORD, LPCWSTR, LPCWSTR, DWORD, int, int, int, int, HWND, HMENU, HINSTANCE, LPVOID);
	typedef BOOL (WINAPI* tAdjustWindowRect)(LPRECT, DWORD, BOOL);
	typedef BOOL (WINAPI* tAdjustWindowRectEx)(LPRECT, DWORD, BOOL, DWORD);

	tEnumDisplaySettingsA oEnumDisplaySettingsA;
	tEnumDisplaySettingsW oEnumDisplaySettingsW;
	tEnumDisplaySettingsExA oEnumDisplaySettingsExA;
	tEnumDisplaySettingsExW oEnumDisplaySettingsExW;
	tChangeDisplaySettingsA oChangeDisplaySettingsA;
	tChangeDisplaySettingsExA oChangeDisplaySettingsExA;
	tCreateWindowExA oCreateWindowExA;
	tCreateWindowExW oCreateWindowExW;
	tAdjustWindowRect oAdjustWindowRect;
	tAdjustWindowRectEx oAdjustWindowRectEx;

	// EnumDisplaySettings is called hundreds of times while a list is built: log the first 400 calls only.
	volatile LONG g_lEnumCount = 0;

	BOOL WINAPI hEnumDisplaySettingsA(LPCSTR a, DWORD b, DEVMODEA* c)
	{
		BOOL bResult = oEnumDisplaySettingsA(a, b, c);
		if (InterlockedIncrement(&g_lEnumCount) <= 400)
			TraceIO::Log("EnumDisplaySettingsA(%s, %d) = %d %ux%u %ubpp %uHz", SafeA(a).c_str(), (int)b, bResult, bResult ? c->dmPelsWidth : 0, bResult ? c->dmPelsHeight : 0, bResult ? c->dmBitsPerPel : 0, bResult ? c->dmDisplayFrequency : 0);
		return bResult;
	}

	BOOL WINAPI hEnumDisplaySettingsW(LPCWSTR a, DWORD b, DEVMODEW* c)
	{
		BOOL bResult = oEnumDisplaySettingsW(a, b, c);
		if (InterlockedIncrement(&g_lEnumCount) <= 400)
			TraceIO::Log("EnumDisplaySettingsW(%s, %d) = %d %ux%u %ubpp %uHz", Narrow(a).c_str(), (int)b, bResult, bResult ? c->dmPelsWidth : 0, bResult ? c->dmPelsHeight : 0, bResult ? c->dmBitsPerPel : 0, bResult ? c->dmDisplayFrequency : 0);
		return bResult;
	}

	BOOL WINAPI hEnumDisplaySettingsExA(LPCSTR a, DWORD b, DEVMODEA* c, DWORD d)
	{
		BOOL bResult = oEnumDisplaySettingsExA(a, b, c, d);
		if (InterlockedIncrement(&g_lEnumCount) <= 400)
			TraceIO::Log("EnumDisplaySettingsExA(%s, %d) = %d %ux%u %ubpp %uHz", SafeA(a).c_str(), (int)b, bResult, bResult ? c->dmPelsWidth : 0, bResult ? c->dmPelsHeight : 0, bResult ? c->dmBitsPerPel : 0, bResult ? c->dmDisplayFrequency : 0);
		return bResult;
	}

	BOOL WINAPI hEnumDisplaySettingsExW(LPCWSTR a, DWORD b, DEVMODEW* c, DWORD d)
	{
		BOOL bResult = oEnumDisplaySettingsExW(a, b, c, d);
		if (InterlockedIncrement(&g_lEnumCount) <= 400)
			TraceIO::Log("EnumDisplaySettingsExW(%s, %d) = %d %ux%u %ubpp %uHz", Narrow(a).c_str(), (int)b, bResult, bResult ? c->dmPelsWidth : 0, bResult ? c->dmPelsHeight : 0, bResult ? c->dmBitsPerPel : 0, bResult ? c->dmDisplayFrequency : 0);
		return bResult;
	}

	LONG WINAPI hChangeDisplaySettingsA(DEVMODEA* a, DWORD b)
	{
		TraceIO::Log("ChangeDisplaySettingsA(%ux%u, flags 0x%X)", a ? a->dmPelsWidth : 0, a ? a->dmPelsHeight : 0, b);
		return oChangeDisplaySettingsA(a, b);
	}

	LONG WINAPI hChangeDisplaySettingsExA(LPCSTR a, DEVMODEA* b, HWND c, DWORD d, LPVOID e)
	{
		TraceIO::Log("ChangeDisplaySettingsExA(%s, %ux%u, flags 0x%X)", SafeA(a).c_str(), b ? b->dmPelsWidth : 0, b ? b->dmPelsHeight : 0, d);
		return oChangeDisplaySettingsExA(a, b, c, d, e);
	}

	HWND WINAPI hCreateWindowExA(DWORD a, LPCSTR b, LPCSTR c, DWORD d, int x, int y, int w, int h, HWND i, HMENU j, HINSTANCE k, LPVOID l)
	{
		HWND hResult = oCreateWindowExA(a, b, c, d, x, y, w, h, i, j, k, l);
		TraceIO::Log("CreateWindowExA(class \"%s\", title \"%s\", style 0x%X, %d,%d %dx%d) = %p", SafeA(b).c_str(), SafeA(c).c_str(), d, x, y, w, h, hResult);
		return hResult;
	}

	HWND WINAPI hCreateWindowExW(DWORD a, LPCWSTR b, LPCWSTR c, DWORD d, int x, int y, int w, int h, HWND i, HMENU j, HINSTANCE k, LPVOID l)
	{
		HWND hResult = oCreateWindowExW(a, b, c, d, x, y, w, h, i, j, k, l);
		TraceIO::Log("CreateWindowExW(class \"%s\", title \"%s\", style 0x%X, %d,%d %dx%d) = %p", Narrow(b).c_str(), Narrow(c).c_str(), d, x, y, w, h, hResult);
		return hResult;
	}

	BOOL WINAPI hAdjustWindowRect(LPRECT a, DWORD b, BOOL c)
	{
		int iW = a ? a->right - a->left : 0, iH = a ? a->bottom - a->top : 0;
		BOOL bResult = oAdjustWindowRect(a, b, c);
		TraceIO::Log("AdjustWindowRect(client %dx%d, style 0x%X)", iW, iH, b);
		return bResult;
	}

	BOOL WINAPI hAdjustWindowRectEx(LPRECT a, DWORD b, BOOL c, DWORD d)
	{
		int iW = a ? a->right - a->left : 0, iH = a ? a->bottom - a->top : 0;
		BOOL bResult = oAdjustWindowRectEx(a, b, c, d);
		TraceIO::Log("AdjustWindowRectEx(client %dx%d, style 0x%X)", iW, iH, b);
		return bResult;
	}

	template <typename T>
	void Hook(const char* lpszModule, const char* lpszName, T lpDetour, T* lpOriginal)
	{
		*lpOriginal = (T)HookHotPatch(lpszModule, lpszName, (void*)lpDetour);
	}
}

void* TraceIO::HotPatch(const char* lpszModule, const char* lpszName, void* lpDetour)
{
	return HookHotPatch(lpszModule, lpszName, lpDetour);
}

void TraceIO::Log(const char* lpszFormat, ...)
{
	if (g_bTraceReady == false)
	{
		return;
	}

	DWORD dwLastError = GetLastError();	// the hooks must not change the caller's last error
	char szText[1024];
	SYSTEMTIME Time;
	GetLocalTime(&Time);
	int iLength = wsprintfA(szText, "%02d:%02d:%02d.%03d [%5u] ", Time.wHour, Time.wMinute, Time.wSecond, Time.wMilliseconds, GetCurrentThreadId());

	va_list lpArgs;
	va_start(lpArgs, lpszFormat);
	iLength += _vsnprintf_s(szText + iLength, sizeof(szText) - iLength - 2, _TRUNCATE, lpszFormat, lpArgs);
	va_end(lpArgs);

	if (iLength < 0 || iLength > (int)sizeof(szText) - 3)
	{
		iLength = (int)strlen(szText);
	}

	szText[iLength++] = '\r';
	szText[iLength++] = '\n';

	EnterCriticalSection(&g_csTrace);
	DWORD dwWritten = 0;
	WriteFile(g_hTraceFile, szText, iLength, &dwWritten, NULL);
	LeaveCriticalSection(&g_csTrace);

	SetLastError(dwLastError);
}

void TraceIO::Init()
{
	if (g_bTraceReady == true)
	{
		return;
	}

	InitializeCriticalSection(&g_csTrace);
	char szFile[MAX_PATH];
	wsprintfA(szFile, TRACEIO_FILE, GetCurrentProcessId());	// one file per run: a second client must not be locked out
	g_hTraceFile = CreateFileA(szFile, GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL | FILE_FLAG_WRITE_THROUGH, NULL);

	if (g_hTraceFile == INVALID_HANDLE_VALUE)
	{
		return;
	}

	g_bTraceReady = true;
	TraceIO::Log("TraceIO start (pid %u)", GetCurrentProcessId());

	LoadLibraryA("advapi32.dll");
	LoadLibraryA("user32.dll");

	Hook("advapi32.dll", "RegOpenKeyExA", hRegOpenKeyExA_adv, &oRegOpenKeyExA_adv);
	Hook("advapi32.dll", "RegOpenKeyExW", hRegOpenKeyExW_adv, &oRegOpenKeyExW_adv);
	Hook("advapi32.dll", "RegQueryValueExA", hRegQueryValueExA_adv, &oRegQueryValueExA_adv);
	Hook("advapi32.dll", "RegQueryValueExW", hRegQueryValueExW_adv, &oRegQueryValueExW_adv);
	Hook("advapi32.dll", "RegGetValueA", hRegGetValueA_adv, &oRegGetValueA_adv);
	Hook("advapi32.dll", "RegGetValueW", hRegGetValueW_adv, &oRegGetValueW_adv);
	Hook("advapi32.dll", "RegSetValueExA", hRegSetValueExA_adv, &oRegSetValueExA_adv);
	Hook("advapi32.dll", "RegSetValueExW", hRegSetValueExW_adv, &oRegSetValueExW_adv);
	Hook("kernel32.dll", "RegOpenKeyExA", hRegOpenKeyExA_k32, &oRegOpenKeyExA_k32);
	Hook("kernel32.dll", "RegOpenKeyExW", hRegOpenKeyExW_k32, &oRegOpenKeyExW_k32);
	Hook("kernel32.dll", "RegQueryValueExA", hRegQueryValueExA_k32, &oRegQueryValueExA_k32);
	Hook("kernel32.dll", "RegQueryValueExW", hRegQueryValueExW_k32, &oRegQueryValueExW_k32);
	Hook("kernelbase.dll", "RegOpenKeyExA", hRegOpenKeyExA_kb, &oRegOpenKeyExA_kb);
	Hook("kernelbase.dll", "RegOpenKeyExW", hRegOpenKeyExW_kb, &oRegOpenKeyExW_kb);
	Hook("kernelbase.dll", "RegQueryValueExA", hRegQueryValueExA_kb, &oRegQueryValueExA_kb);
	Hook("kernelbase.dll", "RegQueryValueExW", hRegQueryValueExW_kb, &oRegQueryValueExW_kb);
	Hook("kernelbase.dll", "RegCreateKeyExA", hRegCreateKeyExA_kb, &oRegCreateKeyExA_kb);
	Hook("kernelbase.dll", "CreateFileA", hCreateFileA, &oCreateFileA);
	Hook("kernelbase.dll", "CreateFileW", hCreateFileW, &oCreateFileW);
	Hook("kernel32.dll", "GetPrivateProfileIntA", hGetPrivateProfileIntA, &oGetPrivateProfileIntA);
	Hook("kernel32.dll", "GetPrivateProfileStringA", hGetPrivateProfileStringA, &oGetPrivateProfileStringA);
	Hook("user32.dll", "EnumDisplaySettingsA", hEnumDisplaySettingsA, &oEnumDisplaySettingsA);
	Hook("user32.dll", "EnumDisplaySettingsW", hEnumDisplaySettingsW, &oEnumDisplaySettingsW);
	Hook("user32.dll", "EnumDisplaySettingsExA", hEnumDisplaySettingsExA, &oEnumDisplaySettingsExA);
	Hook("user32.dll", "EnumDisplaySettingsExW", hEnumDisplaySettingsExW, &oEnumDisplaySettingsExW);
	Hook("user32.dll", "ChangeDisplaySettingsA", hChangeDisplaySettingsA, &oChangeDisplaySettingsA);
	Hook("user32.dll", "ChangeDisplaySettingsExA", hChangeDisplaySettingsExA, &oChangeDisplaySettingsExA);
	Hook("user32.dll", "CreateWindowExA", hCreateWindowExA, &oCreateWindowExA);
	Hook("user32.dll", "CreateWindowExW", hCreateWindowExW, &oCreateWindowExW);
	Hook("user32.dll", "AdjustWindowRect", hAdjustWindowRect, &oAdjustWindowRect);
	Hook("user32.dll", "AdjustWindowRectEx", hAdjustWindowRectEx, &oAdjustWindowRectEx);

	TraceIO::Log("TraceIO hooks done");
}
