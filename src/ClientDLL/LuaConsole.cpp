#include "stdafx.h"
#include "LuaConsole.h"
#include "CharacterInfo.h"
#include <cstdarg>

CLuaConsole gLuaConsole;

// Local ownership for native console10F98B50; no main UI objects are owned.
CLuaConsole::CLuaConsole()
{
	InitializeCriticalSection(&this->m_Lock);
	this->m_hThread = NULL;
	this->m_hReady = NULL;
	this->m_dwThread = 0;
	this->m_hWindow = NULL;
	this->m_hList = NULL;
	this->m_hFont = NULL;
}

// Local process teardown. Normal main WM_DESTROY calls Shutdown first;
// never join another thread from a DLL detach/static-destruction callback.
CLuaConsole::~CLuaConsole()
{
	if (this->m_hThread != NULL)
	{
		CloseHandle(this->m_hThread);
	}

	if (this->m_hReady != NULL)
	{
		CloseHandle(this->m_hReady);
	}

	DeleteCriticalSection(&this->m_Lock);
}

// S22 IGC_dump.dll sub_10D2FDA0: truncate formatted input to1023 bytes,
// prepend local HH:MM:SS and two spaces, queue at most200 before startup.
void CLuaConsole::Add(COLORREF Color, const char* lpszFormat, ...)
{
	char Text[LUA_CONSOLE_TEXT_BYTES]{};
	char Line[LUA_CONSOLE_TEXT_BYTES + 76]{};
	va_list lpArguments;

	va_start(lpArguments, lpszFormat);
	_vsnprintf_s(Text, sizeof(Text), _TRUNCATE, lpszFormat, lpArguments);
	va_end(lpArguments);

	SYSTEMTIME Time{};

	GetLocalTime(&Time);
	_snprintf_s(Line, sizeof(Line), _TRUNCATE, "%02d:%02d:%02d  %s", Time.wHour, Time.wMinute, Time.wSecond, Text);
	this->Write(Color, Line);
}

// S22 IGC_dump.dll sub_10D2FDA0 queue/dispatch. SDK locks only its own
// state and releases before cross-thread SendMessage, avoiding lock inversion
// if window destruction is processed while the game thread writes a line.
void CLuaConsole::Write(COLORREF Color, const char* lpszText)
{
	EnterCriticalSection(&this->m_Lock);

	HWND hWindow = this->m_hWindow;

	if (hWindow == NULL && this->m_Pending.size() < LUA_CONSOLE_PENDING_LINES)
	{
		LUA_CONSOLE_LINE Line{};

		Line.Color = Color;
		Line.Text = lpszText;
		this->m_Pending.push_back(Line);
	}

	LeaveCriticalSection(&this->m_Lock);

	if (hWindow != NULL)
	{
		char* lpszCopy = _strdup(lpszText);

		if (lpszCopy != NULL)
		{
			SendMessageA(hWindow, LUA_CONSOLE_APPEND_MESSAGE, Color, reinterpret_cast<LPARAM>(lpszCopy));
			free(lpszCopy);
		}

		FILE* lpFile = NULL;

		if (fopen_s(&lpFile, ".\\LuaConsole.log", "at") == 0 && lpFile != NULL)
		{
			fprintf(lpFile, "%s\n", lpszText);
			fclose(lpFile);
		}
	}
}

// S22 IGC_dump.dll sub_10D30680: dedicated window thread, ready event,
// bounded2-second startup, session marker and replay of the200 queued lines.
void CLuaConsole::Start()
{
	EnterCriticalSection(&this->m_Lock);

	if (this->m_hThread != NULL && WaitForSingleObject(this->m_hThread, 0) == WAIT_OBJECT_0)
	{
		CloseHandle(this->m_hThread);
		CloseHandle(this->m_hReady);
		this->m_hThread = NULL;
		this->m_hReady = NULL;
	}

	if (this->m_hThread != NULL)
	{
		LeaveCriticalSection(&this->m_Lock);
		return;
	}

	this->m_hReady = CreateEventW(NULL, TRUE, FALSE, NULL);

	if (this->m_hReady == NULL)
	{
		LeaveCriticalSection(&this->m_Lock);
		return;
	}

	this->m_hThread = CreateThread(NULL, 0, &CLuaConsole::ThreadProc, this, 0, &this->m_dwThread);

	if (this->m_hThread == NULL)
	{
		CloseHandle(this->m_hReady);
		this->m_hReady = NULL;
		this->m_dwThread = 0;
		LeaveCriticalSection(&this->m_Lock);
		return;
	}

	HANDLE hReady = this->m_hReady;

	LeaveCriticalSection(&this->m_Lock);

	if (hReady != NULL)
	{
		WaitForSingleObject(hReady, 2000);
	}

	EnterCriticalSection(&this->m_Lock);

	bool bReady = this->m_hWindow != NULL;
	std::vector<LUA_CONSOLE_LINE> Pending;

	if (bReady)
	{
		Pending.swap(this->m_Pending);
	}

	LeaveCriticalSection(&this->m_Lock);

	if (bReady == false)
	{
		return;
	}

	FILE* lpFile = NULL;

	if (fopen_s(&lpFile, ".\\LuaConsole.log", "at") == 0 && lpFile != NULL)
	{
		SYSTEMTIME Time{};

		GetLocalTime(&Time);
		fprintf(lpFile, "\n---- session %04d-%02d-%02d %02d:%02d:%02d ----\n", Time.wYear, Time.wMonth, Time.wDay, Time.wHour, Time.wMinute, Time.wSecond);
		fclose(lpFile);
	}

	for (const LUA_CONSOLE_LINE& Line : Pending)
	{
		this->Write(Line.Color, Line.Text.c_str());
	}
}

// Local lifecycle completion for native307C0's thread. Called from main
// WM_DESTROY, outside loader lock, and never while holding a Lua-state lock.
void CLuaConsole::Shutdown()
{
	EnterCriticalSection(&this->m_Lock);

	HWND hWindow = this->m_hWindow;
	HANDLE hThread = this->m_hThread;
	DWORD dwThread = this->m_dwThread;
	HANDLE hReady = this->m_hReady;

	LeaveCriticalSection(&this->m_Lock);

	if (hThread != NULL && hWindow == NULL && hReady != NULL && GetCurrentThreadId() != dwThread)
	{
		WaitForSingleObject(hReady, INFINITE);
		EnterCriticalSection(&this->m_Lock);
		hWindow = this->m_hWindow;
		dwThread = this->m_dwThread;
		LeaveCriticalSection(&this->m_Lock);
	}

	if (hWindow != NULL)
	{
		PostMessageW(hWindow, WM_CLOSE, 0, 0);
	}
	else if (dwThread != 0)
	{
		PostThreadMessageW(dwThread, WM_QUIT, 0, 0);
	}

	if (hThread != NULL && GetCurrentThreadId() != dwThread)
	{
		WaitForSingleObject(hThread, INFINITE);
	}
}

// S22 IGC_dump.dll sub_10D307C0:700x420 overlapped Lua Console window,
// SW_SHOWNA, owner-drawn multi-select list and Ctrl+C/Ctrl+A/right-click copy.
DWORD WINAPI CLuaConsole::ThreadProc(LPVOID lpParameter)
{
	CLuaConsole* lpOwner = static_cast<CLuaConsole*>(lpParameter);
	HINSTANCE hInstance = GetModuleHandleW(NULL);
	WNDCLASSA Class{};

	Class.lpfnWndProc = &CLuaConsole::WindowProc;
	Class.hInstance = hInstance;
	Class.hCursor = LoadCursorW(NULL, MAKEINTRESOURCEW(32512));
	Class.hbrBackground = GetSysColorBrush(COLOR_MENU);
	Class.lpszClassName = "IGCLuaConsole";
	RegisterClassA(&Class);

	HWND hWindow = CreateWindowExA(0, Class.lpszClassName, "Lua Console", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 700, 420, NULL, NULL, hInstance, lpOwner);

	EnterCriticalSection(&lpOwner->m_Lock);
	lpOwner->m_hWindow = hWindow;

	if (hWindow == NULL)
	{
		lpOwner->m_dwThread = 0;
	}

	LeaveCriticalSection(&lpOwner->m_Lock);

	if (hWindow != NULL)
	{
		typedef HRESULT(WINAPI* tDwmSetWindowAttribute)(HWND, DWORD, LPCVOID, DWORD);
		HMODULE hDwm = LoadLibraryA("dwmapi.dll");

		if (hDwm != NULL)
		{
			tDwmSetWindowAttribute lpSetWindowAttribute = reinterpret_cast<tDwmSetWindowAttribute>(GetProcAddress(hDwm, "DwmSetWindowAttribute"));

			if (lpSetWindowAttribute != NULL)
			{
				BOOL bDarkMode = TRUE;

				if (lpSetWindowAttribute(hWindow, 20, &bDarkMode, sizeof(bDarkMode)) < 0)
				{
					lpSetWindowAttribute(hWindow, 19, &bDarkMode, sizeof(bDarkMode));
				}
			}

			FreeLibrary(hDwm);
		}

		ShowWindow(hWindow, SW_SHOWNA);
	}

	if (lpOwner->m_hReady != NULL)
	{
		SetEvent(lpOwner->m_hReady);
	}

	if (hWindow == NULL)
	{
		return 0;
	}

	MSG Message{};

	while (GetMessageW(&Message, NULL, 0, 0) > 0)
	{
		if (Message.hwnd == lpOwner->m_hList)
		{
			if (Message.message == WM_RBUTTONUP && SendMessageA(lpOwner->m_hList, LB_GETSELCOUNT, 0, 0) > 0)
			{
				lpOwner->CopySelection();
				SendMessageA(lpOwner->m_hList, LB_SETSEL, FALSE, -1);
				continue;
			}

			if (Message.message == WM_KEYDOWN && Message.wParam == 'C' && (GetKeyState(VK_CONTROL) & 0x8000) != 0)
			{
				lpOwner->CopySelection();
				continue;
			}

			if (Message.message == WM_KEYDOWN && Message.wParam == 'A' && (GetKeyState(VK_CONTROL) & 0x8000) != 0)
			{
				SendMessageA(lpOwner->m_hList, LB_SETSEL, TRUE, -1);
				continue;
			}
		}

		TranslateMessage(&Message);
		DispatchMessageW(&Message);
	}

	EnterCriticalSection(&lpOwner->m_Lock);
	lpOwner->m_hWindow = NULL;
	lpOwner->m_hList = NULL;
	lpOwner->m_dwThread = 0;
	LeaveCriticalSection(&lpOwner->m_Lock);
	return 0;
}

// S22 IGC_dump.dll sub_10D309C0 WM_APP+1: append with per-row color,
// trim to1000, follow only when already at the bottom, preserve scroll position.
void CLuaConsole::AppendLine(COLORREF Color, const char* lpszText)
{
	int iCount = static_cast<int>(SendMessageA(this->m_hList, LB_GETCOUNT, 0, 0));
	int iTop = static_cast<int>(SendMessageA(this->m_hList, LB_GETTOPINDEX, 0, 0));
	int iHeight = static_cast<int>(SendMessageA(this->m_hList, LB_GETITEMHEIGHT, 0, 0));
	RECT Rect{};

	GetClientRect(this->m_hList, &Rect);
	bool bAtEnd = iCount == 0 || iTop + (iHeight > 0 ? Rect.bottom / iHeight : 0) >= iCount;
	LRESULT iRow = SendMessageA(this->m_hList, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(lpszText));

	if (iRow >= 0)
	{
		SendMessageA(this->m_hList, LB_SETITEMDATA, iRow, Color);
	}

	int iRemoved = 0;

	while (SendMessageA(this->m_hList, LB_GETCOUNT, 0, 0) > LUA_CONSOLE_VISIBLE_LINES)
	{
		SendMessageA(this->m_hList, LB_DELETESTRING, 0, 0);
		iRemoved++;
	}

	if (bAtEnd)
	{
		SendMessageA(this->m_hList, LB_SETTOPINDEX, SendMessageA(this->m_hList, LB_GETCOUNT, 0, 0) - 1, 0);
	}
	else if (iRemoved > 0)
	{
		SendMessageA(this->m_hList, LB_SETTOPINDEX, iTop > iRemoved ? iTop - iRemoved : 0, 0);
	}
}

// S22 IGC_dump.dll sub_10D30070: selected rows, or all rows without a
// selection, CRLF-separated CF_TEXT. Clipboard owns a successful allocation.
void CLuaConsole::CopySelection()
{
	int iCount = static_cast<int>(SendMessageA(this->m_hList, LB_GETCOUNT, 0, 0));
	int iSelected = static_cast<int>(SendMessageA(this->m_hList, LB_GETSELCOUNT, 0, 0));
	std::vector<int> Rows;

	if (iSelected > 0)
	{
		Rows.resize(iSelected);
		SendMessageA(this->m_hList, LB_GETSELITEMS, iSelected, reinterpret_cast<LPARAM>(Rows.data()));
	}
	else
	{
		for (int i = 0; i < iCount; i++)
		{
			Rows.push_back(i);
		}
	}

	std::string Text;

	for (int iRow : Rows)
	{
		LRESULT iLength = SendMessageA(this->m_hList, LB_GETTEXTLEN, iRow, 0);

		if (iLength < 0)
		{
			continue;
		}

		std::vector<char> Line(iLength + 1, 0);

		SendMessageA(this->m_hList, LB_GETTEXT, iRow, reinterpret_cast<LPARAM>(Line.data()));
		Text.append(Line.data());
		Text.append("\r\n");
	}

	if (Text.empty() || OpenClipboard(this->m_hWindow) == FALSE)
	{
		return;
	}

	EmptyClipboard();
	HGLOBAL hText = GlobalAlloc(GMEM_MOVEABLE, Text.size() + 1);

	if (hText != NULL)
	{
		void* lpText = GlobalLock(hText);

		if (lpText != NULL)
		{
			memcpy(lpText, Text.c_str(), Text.size() + 1);
			GlobalUnlock(hText);

			if (SetClipboardData(CF_TEXT, hText) == NULL)
			{
				GlobalFree(hText);
			}
		}
		else
		{
			GlobalFree(hText);
		}
	}

	CloseClipboard();
}

// S22 IGC_dump.dll sub_10D309C0: original listbox, font, colors, sizing,
// copy-capable thread loop and mouse-coordinate title. SDK clears handles on
// destroy so a later development reload can reopen a closed console safely.
LRESULT CALLBACK CLuaConsole::WindowProc(HWND hWnd, UINT uMessage, WPARAM wParam, LPARAM lParam)
{
	CLuaConsole* lpOwner = reinterpret_cast<CLuaConsole*>(GetWindowLongPtrW(hWnd, GWLP_USERDATA));

	if (uMessage == WM_CREATE)
	{
		CREATESTRUCTA* lpCreate = reinterpret_cast<CREATESTRUCTA*>(lParam);

		lpOwner = static_cast<CLuaConsole*>(lpCreate->lpCreateParams);
		SetWindowLongPtrW(hWnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(lpOwner));
		lpOwner->m_hList = CreateWindowExA(0, "LISTBOX", "", 0x50301950, 0, 0, 0, 0, hWnd, NULL, GetModuleHandleW(NULL), NULL);
		CONSOLE_FONT_INFOEX FontInfo{};
		wchar_t Face[LF_FACESIZE] = L"Consolas";
		int iHeight = 16;
		int iWeight = FW_NORMAL;

		FontInfo.cbSize = sizeof(FontInfo);
		HANDLE hOutput = GetStdHandle(STD_OUTPUT_HANDLE);

		if (hOutput != INVALID_HANDLE_VALUE && GetCurrentConsoleFontEx(hOutput, FALSE, &FontInfo))
		{
			if (FontInfo.dwFontSize.Y > 0)
			{
				iHeight = FontInfo.dwFontSize.Y;
			}

			if (FontInfo.FontWeight != 0)
			{
				iWeight = FontInfo.FontWeight;
			}

			if (FontInfo.FaceName[0] != 0)
			{
				wcsncpy_s(Face, FontInfo.FaceName, _TRUNCATE);
			}
		}

		lpOwner->m_hFont = CreateFontW(iHeight, 0, 0, 0, iWeight, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, FIXED_PITCH | FF_MODERN, Face);
		SendMessageW(lpOwner->m_hList, WM_SETFONT, reinterpret_cast<WPARAM>(lpOwner->m_hFont), TRUE);
		SendMessageW(lpOwner->m_hList, LB_SETHORIZONTALEXTENT, 2000, 0);

		HDC hDC = GetDC(lpOwner->m_hList);

		if (hDC != NULL)
		{
			HGDIOBJ hOldFont = SelectObject(hDC, lpOwner->m_hFont);
			TEXTMETRICA Metrics{};

			if (GetTextMetricsA(hDC, &Metrics) != FALSE)
			{
				SendMessageA(lpOwner->m_hList, LB_SETITEMHEIGHT, 0, Metrics.tmHeight);
			}

			SelectObject(hDC, hOldFont);
			ReleaseDC(lpOwner->m_hList, hDC);
		}

		typedef HRESULT(WINAPI* tSetWindowTheme)(HWND, LPCWSTR, LPCWSTR);
		HMODULE hTheme = LoadLibraryA("uxtheme.dll");

		if (hTheme != NULL)
		{
			tSetWindowTheme lpSetWindowTheme = reinterpret_cast<tSetWindowTheme>(GetProcAddress(hTheme, "SetWindowTheme"));

			if (lpSetWindowTheme != NULL)
			{
				lpSetWindowTheme(lpOwner->m_hList, L"DarkMode_Explorer", NULL);
			}

			FreeLibrary(hTheme);
		}

		SetTimer(hWnd, 1, 100, NULL);
		return 0;
	}

	if (lpOwner == NULL)
	{
		return DefWindowProcA(hWnd, uMessage, wParam, lParam);
	}

	switch (uMessage)
	{
		case WM_SIZE:
		{
			MoveWindow(lpOwner->m_hList, 0, 0, LOWORD(lParam), HIWORD(lParam), TRUE);
			return 0;
		}

		case WM_MEASUREITEM:
		{
			MEASUREITEMSTRUCT* lpMeasure = reinterpret_cast<MEASUREITEMSTRUCT*>(lParam);

			lpMeasure->itemHeight = 15;
			return TRUE;
		}

		case WM_DRAWITEM:
		{
			DRAWITEMSTRUCT* lpDraw = reinterpret_cast<DRAWITEMSTRUCT*>(lParam);

			if (lpDraw->itemID == static_cast<UINT>(-1))
			{
				return TRUE;
			}

			HBRUSH hBrush = CreateSolidBrush((lpDraw->itemState & ODS_SELECTED) != 0 ? 0x603E26 : 0x101010);

			FillRect(lpDraw->hDC, &lpDraw->rcItem, hBrush);
			DeleteObject(hBrush);

			LRESULT iLength = SendMessageA(lpOwner->m_hList, LB_GETTEXTLEN, lpDraw->itemID, 0);

			if (iLength >= 0)
			{
				std::vector<char> Text(iLength + 1, 0);

				LRESULT iCopied = SendMessageA(lpOwner->m_hList, LB_GETTEXT, lpDraw->itemID, reinterpret_cast<LPARAM>(Text.data()));
				SelectObject(lpDraw->hDC, lpOwner->m_hFont);
				SetBkMode(lpDraw->hDC, TRANSPARENT);
				SetTextColor(lpDraw->hDC, static_cast<COLORREF>(lpDraw->itemData));
				TextOutA(lpDraw->hDC, lpDraw->rcItem.left + 3, lpDraw->rcItem.top, Text.data(), static_cast<int>(iCopied > 0 ? iCopied : 0));
			}

			return TRUE;
		}

		case LUA_CONSOLE_APPEND_MESSAGE:
		{
			lpOwner->AppendLine(static_cast<COLORREF>(wParam), reinterpret_cast<const char*>(lParam));
			return 0;
		}

		case WM_CTLCOLORLISTBOX:
		{
			SetBkColor(reinterpret_cast<HDC>(wParam), 0x101010);
			return reinterpret_cast<LRESULT>(GetSysColorBrush(COLOR_MENU));
		}

		case WM_TIMER:
		{
			char Title[96]{};

			_snprintf_s(Title, sizeof(Title), _TRUNCATE, "Lua Console   [MouseX: %d MouseY: %d]", gCharacterInfo.m_iMouseX, gCharacterInfo.m_iMouseY);
			SetWindowTextA(hWnd, Title);
			return 0;
		}

		case WM_DESTROY:
		{
			KillTimer(hWnd, 1);

			if (lpOwner->m_hFont != NULL)
			{
				DeleteObject(lpOwner->m_hFont);
				lpOwner->m_hFont = NULL;
			}

			PostQuitMessage(0);
			return 0;
		}
	}

	return DefWindowProcA(hWnd, uMessage, wParam, lParam);
}
