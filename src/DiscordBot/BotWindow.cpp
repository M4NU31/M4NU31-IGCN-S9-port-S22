// BotWindow.cpp: main window of the DiscordBot. Same layout and colors as the DataServer and ChatServer windows:
// title, menu (File / Options / Help), state band (green "Active" / grey "Standby"), colored log view, status bar.
// The log lines and the status values are set from the worker thread; the window reads them under a lock.
#include "BotWindow.h"
#include "resource.h"

#include <commctrl.h>
#include <shellapi.h>

#include <cstdio>
#include <cstring>
#include <deque>
#include <mutex>
#include <string>
#include <vector>

#pragma comment(lib, "comctl32.lib")

namespace
{
	const char* const WINDOW_CLASS = "IGC_DISCORDBOT_WINDOW";
	const UINT_PTR TIMER_REFRESH = 1;
	const UINT REFRESH_MS = 500;
	const int STATUS_ID = 1000;

	const int IDM_EXIT = 2001;
	const int IDM_CLEAR_LOG = 2002;
	const int IDM_ABOUT = 2003;
	const int IDM_RELOAD = 2004;
	const int IDM_RECONNECT = 2005;
	const int IDM_OPEN_LOG = 2006;
	const int IDM_OPEN_FOLDER = 2007;

	const int BAND_TOP = 20;		// state band, same place as in the DataServer window
	const int BAND_BOTTOM = 100;
	const int LINE_HEIGHT = 15;
	const size_t MAX_LINES = 90;

	struct LogLine
	{
		COLORREF Color;
		std::string Text;
	};

	std::mutex g_Mutex;
	std::deque<LogLine> g_Lines;	// oldest first
	std::string g_strDiscord = "Disconnected";
	std::string g_strDatabase = "Disconnected";
	int g_iOnline = 0;
	int g_iLinked = 0;
	bool g_bActive = false;

	void (*g_pfnClose)() = NULL;
	void (*g_pfnReload)() = NULL;
	void (*g_pfnReconnect)() = NULL;

	HWND g_hWnd = NULL;
	HWND g_hStatus = NULL;
	int g_iStatusHeight = 0;
	HFONT g_hBandFont = NULL;
	HBRUSH g_hBackBrush = NULL;
	HBRUSH g_hActiveBrush = NULL;
	HBRUSH g_hStandbyBrush = NULL;

	std::string ExeDir()
	{
		char szExe[MAX_PATH] = {};
		GetModuleFileNameA(NULL, szExe, MAX_PATH);
		std::string s(szExe);
		size_t i = s.find_last_of("\\/");
		return i == std::string::npos ? std::string() : s.substr(0, i + 1);
	}

	void UpdateStatusBar()
	{
		std::string strDiscord, strDatabase;
		int iOnline, iLinked;
		{
			std::lock_guard<std::mutex> lock(g_Mutex);
			strDiscord = g_strDiscord;
			strDatabase = g_strDatabase;
			iOnline = g_iOnline;
			iLinked = g_iLinked;
		}

		char szText[128];

		_snprintf_s(szText, sizeof(szText), _TRUNCATE, "Discord: %s", strDiscord.c_str());
		SendMessage(g_hStatus, SB_SETTEXT, 0, (LPARAM)szText);

		_snprintf_s(szText, sizeof(szText), _TRUNCATE, "Online Players: %d", iOnline);
		SendMessage(g_hStatus, SB_SETTEXT, 1, (LPARAM)szText);

		_snprintf_s(szText, sizeof(szText), _TRUNCATE, "Database: %s", strDatabase.c_str());
		SendMessage(g_hStatus, SB_SETTEXT, 2, (LPARAM)szText);

		_snprintf_s(szText, sizeof(szText), _TRUNCATE, "Linked Accounts: %d", iLinked);
		SendMessage(g_hStatus, SB_SETTEXT, 3, (LPARAM)szText);
	}

	void Paint(HWND hWnd)
	{
		PAINTSTRUCT ps;
		HDC hDC = BeginPaint(hWnd, &ps);

		RECT rect;
		GetClientRect(hWnd, &rect);

		// double buffer: the log is repainted twice a second
		HDC hMem = CreateCompatibleDC(hDC);
		HBITMAP hBitmap = CreateCompatibleBitmap(hDC, rect.right, rect.bottom);
		HBITMAP hOldBitmap = (HBITMAP)SelectObject(hMem, hBitmap);

		FillRect(hMem, &rect, g_hBackBrush);

		std::vector<LogLine> vLines;
		bool bActive;
		{
			std::lock_guard<std::mutex> lock(g_Mutex);
			vLines.assign(g_Lines.begin(), g_Lines.end());
			bActive = g_bActive;
		}

		// state band
		RECT band = { 0, BAND_TOP, rect.right, BAND_BOTTOM };
		FillRect(hMem, &band, bActive ? g_hActiveBrush : g_hStandbyBrush);

		const char* szState = bActive ? "[-  Active  -]" : "[-  Standby  -]";
		HFONT hOldFont = (HFONT)SelectObject(hMem, g_hBandFont);
		int iOldBkMode = SetBkMode(hMem, TRANSPARENT);
		SetTextColor(hMem, RGB(0xFA, 0xFA, 0xFA));
		TextOut(hMem, 250, BAND_TOP, szState, (int)strlen(szState));
		SelectObject(hMem, hOldFont);

		// log lines: the newest one at the bottom, above the status bar
		int iY = rect.bottom - g_iStatusHeight;
		for (std::vector<LogLine>::reverse_iterator it = vLines.rbegin(); it != vLines.rend(); ++it)
		{
			iY -= LINE_HEIGHT;
			if (iY < BAND_BOTTOM)
			{
				break;
			}

			SetTextColor(hMem, it->Color);
			TextOut(hMem, 5, iY, it->Text.c_str(), (int)it->Text.size());
		}

		SetBkMode(hMem, iOldBkMode);
		BitBlt(hDC, 0, 0, rect.right, rect.bottom, hMem, 0, 0, SRCCOPY);
		SelectObject(hMem, hOldBitmap);
		DeleteObject(hBitmap);
		DeleteDC(hMem);

		EndPaint(hWnd, &ps);
	}

	LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
	{
		switch (message)
		{
			case WM_CREATE:
				{
					INITCOMMONCONTROLSEX icc = { sizeof(icc), ICC_BAR_CLASSES };
					InitCommonControlsEx(&icc);

					g_hStatus = CreateWindowEx(0, STATUSCLASSNAME, NULL, WS_CHILD | WS_VISIBLE, 0, 0, 0, 0, hWnd,
						(HMENU)(INT_PTR)STATUS_ID, ((LPCREATESTRUCT)lParam)->hInstance, NULL);

					int iParts[4] = { 250, 450, 650, -1 };
					SendMessage(g_hStatus, SB_SETPARTS, 4, (LPARAM)iParts);

					SetTimer(hWnd, TIMER_REFRESH, REFRESH_MS, NULL);
				}
				break;

			case WM_SIZE:
				{
					SendMessage(g_hStatus, WM_SIZE, 0, 0);

					RECT rc;
					GetWindowRect(g_hStatus, &rc);
					g_iStatusHeight = rc.bottom - rc.top;

					InvalidateRect(hWnd, NULL, TRUE);
				}
				break;

			case WM_ERASEBKGND:
				return 1;	// Paint fills the whole client area

			case WM_PAINT:
				Paint(hWnd);
				break;

			case WM_TIMER:
				if (wParam == TIMER_REFRESH)
				{
					UpdateStatusBar();
					InvalidateRect(hWnd, NULL, FALSE);
				}
				break;

			case WM_COMMAND:
				switch (LOWORD(wParam))
				{
					case IDM_EXIT:
						PostMessage(hWnd, WM_CLOSE, 0, 0);
						break;

					case IDM_CLEAR_LOG:
						{
							std::lock_guard<std::mutex> lock(g_Mutex);
							g_Lines.clear();
						}
						InvalidateRect(hWnd, NULL, TRUE);
						break;

					case IDM_RELOAD:
						if (g_pfnReload) g_pfnReload();
						break;

					case IDM_RECONNECT:
						if (g_pfnReconnect) g_pfnReconnect();
						break;

					case IDM_OPEN_LOG:
						ShellExecuteA(hWnd, "open", (ExeDir() + "LOG").c_str(), NULL, NULL, SW_SHOWNORMAL);
						break;

					case IDM_OPEN_FOLDER:
						ShellExecuteA(hWnd, "open", ExeDir().c_str(), NULL, NULL, SW_SHOWNORMAL);
						break;

					case IDM_ABOUT:
						MessageBoxA(hWnd, "IGC DiscordBot " DISCORDBOT_VERSION "\nDiscord bot for the Season 22 server suite.\n\n"
							"Reads the game database (players online, rankings, characters, account links) and the event schedules,\n"
							"and posts them to your Discord server. Configure it in DiscordBot.ini.", "About", MB_OK | MB_ICONINFORMATION);
						break;

					default:
						return DefWindowProc(hWnd, message, wParam, lParam);
				}
				break;

			case WM_CLOSE:
				if (MessageBoxA(hWnd, "Are you sure to Close?", "Confirmation", MB_YESNO | MB_ICONQUESTION) == IDYES)
				{
					DestroyWindow(hWnd);
				}
				return 0;

			case WM_DESTROY:
				KillTimer(hWnd, TIMER_REFRESH);
				if (g_pfnClose) g_pfnClose();
				DeleteObject(g_hBandFont);
				DeleteObject(g_hBackBrush);
				DeleteObject(g_hActiveBrush);
				DeleteObject(g_hStandbyBrush);
				g_hWnd = NULL;
				g_hStatus = NULL;
				PostQuitMessage(0);
				break;

			default:
				return DefWindowProc(hWnd, message, wParam, lParam);
		}

		return 0;
	}
}

bool BotWindowCreate(HINSTANCE hInstance, const std::string& strTitle)
{
	g_hBackBrush = CreateSolidBrush(RGB(0x2C, 0x2F, 0x38));
	g_hActiveBrush = CreateSolidBrush(RGB(0x7E, 0x9E, 0x64));
	g_hStandbyBrush = CreateSolidBrush(RGB(0x69, 0x69, 0x69));
	g_hBandFont = CreateFont(80, 0, 0, 0, FW_THIN, FALSE, FALSE, FALSE, ANSI_CHARSET, OUT_DEFAULT_PRECIS,
		CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, DEFAULT_PITCH | FF_DONTCARE, "Calibri");

	WNDCLASSEX wc = {};
	wc.cbSize = sizeof(wc);
	wc.style = CS_HREDRAW | CS_VREDRAW;
	wc.lpfnWndProc = WndProc;
	wc.hInstance = hInstance;
	wc.hCursor = LoadCursor(NULL, IDC_ARROW);
	wc.hIcon = (HICON)LoadImage(hInstance, MAKEINTRESOURCE(IDI_DISCORDBOT), IMAGE_ICON, 0, 0, LR_DEFAULTSIZE);
	wc.hIconSm = (HICON)LoadImage(hInstance, MAKEINTRESOURCE(IDI_DISCORDBOT), IMAGE_ICON, 16, 16, 0);
	wc.lpszClassName = WINDOW_CLASS;
	if (!RegisterClassEx(&wc))
	{
		return false;
	}

	HMENU hMenu = CreateMenu();
	HMENU hFile = CreatePopupMenu();
	HMENU hOptions = CreatePopupMenu();
	HMENU hHelp = CreatePopupMenu();
	AppendMenuA(hFile, MF_STRING, IDM_OPEN_LOG, "Open &log folder");
	AppendMenuA(hFile, MF_STRING, IDM_OPEN_FOLDER, "Open &bot folder");
	AppendMenuA(hFile, MF_SEPARATOR, 0, NULL);
	AppendMenuA(hFile, MF_STRING, IDM_EXIT, "E&xit");
	AppendMenuA(hOptions, MF_STRING, IDM_RELOAD, "&Reload configuration");
	AppendMenuA(hOptions, MF_STRING, IDM_RECONNECT, "&Reconnect to Discord");
	AppendMenuA(hOptions, MF_SEPARATOR, 0, NULL);
	AppendMenuA(hOptions, MF_STRING, IDM_CLEAR_LOG, "&Clear log view");
	AppendMenuA(hHelp, MF_STRING, IDM_ABOUT, "&About");
	AppendMenuA(hMenu, MF_POPUP, (UINT_PTR)hFile, "&File");
	AppendMenuA(hMenu, MF_POPUP, (UINT_PTR)hOptions, "&Options");
	AppendMenuA(hMenu, MF_POPUP, (UINT_PTR)hHelp, "&Help");

	g_hWnd = CreateWindowExA(0, WINDOW_CLASS, strTitle.c_str(), WS_OVERLAPPEDWINDOW,
		CW_USEDEFAULT, 0, 1000, 600, NULL, hMenu, hInstance, NULL);
	if (g_hWnd == NULL)
	{
		DestroyMenu(hMenu);
		return false;
	}

	ShowWindow(g_hWnd, SW_SHOWNORMAL);
	UpdateWindow(g_hWnd);
	return true;
}

int BotWindowRun()
{
	MSG msg = {};
	while (GetMessage(&msg, NULL, 0, 0) > 0)
	{
		TranslateMessage(&msg);
		DispatchMessage(&msg);
	}

	return (int)msg.wParam;
}

void BotWindowSetCloseHandler(void (*pfnClose)()) { g_pfnClose = pfnClose; }
void BotWindowSetReloadHandler(void (*pfnReload)()) { g_pfnReload = pfnReload; }
void BotWindowSetReconnectHandler(void (*pfnReconnect)()) { g_pfnReconnect = pfnReconnect; }

void BotWindowAddLine(COLORREF Color, const std::string& strText)
{
	std::lock_guard<std::mutex> lock(g_Mutex);

	g_Lines.push_back({ Color, strText });
	while (g_Lines.size() > MAX_LINES)
	{
		g_Lines.pop_front();
	}
}

void BotWindowSetStatus(const std::string& strDiscord, int iOnline, const std::string& strDatabase, int iLinked, bool bActive)
{
	std::lock_guard<std::mutex> lock(g_Mutex);

	g_strDiscord = strDiscord;
	g_iOnline = iOnline;
	g_strDatabase = strDatabase;
	g_iLinked = iLinked;
	g_bActive = bActive;
}
