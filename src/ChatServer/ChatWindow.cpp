// ChatWindow.cpp: main window of the ChatServer. Same layout and colors as the DataServer window:
// title with the ports, menu, state band (green "Active" / grey "Standby"), colored log view, status bar.
// The log lines and the status values are set from the network thread; the window reads them under a lock.
#include "ChatWindow.h"
#include "resource.h"

#include <commctrl.h>
#include <cstdio>
#include <cstring>
#include <deque>
#include <mutex>
#include <string>
#include <vector>

#pragma comment(lib, "comctl32.lib")

namespace
{
	const char* const WINDOW_CLASS = "IGC_CHATSERVER_WINDOW";
	const UINT_PTR TIMER_REFRESH = 1;
	const UINT REFRESH_MS = 500;
	const int STATUS_ID = 1000;

	const int IDM_EXIT = 2001;
	const int IDM_CLEAR_LOG = 2002;
	const int IDM_ABOUT = 2003;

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
	int g_iUsers = 0;
	int g_iRooms = 0;
	int g_iMembers = 0;
	bool g_bActive = false;
	std::string g_strExDB = "Disconnected";

	HWND g_hWnd = NULL;
	HWND g_hStatus = NULL;
	int g_iStatusHeight = 0;
	HFONT g_hBandFont = NULL;
	HBRUSH g_hBackBrush = NULL;
	HBRUSH g_hActiveBrush = NULL;
	HBRUSH g_hStandbyBrush = NULL;

	// Status bar text, set on the window thread only
	void UpdateStatusBar()
	{
		int iUsers, iRooms, iMembers;
		std::string strExDB;
		{
			std::lock_guard<std::mutex> lock(g_Mutex);
			iUsers = g_iUsers;
			iRooms = g_iRooms;
			iMembers = g_iMembers;
			strExDB = g_strExDB;
		}

		char szText[96];

		_snprintf_s(szText, sizeof(szText), _TRUNCATE, "Connected Users: %d", iUsers);
		SendMessage(g_hStatus, SB_SETTEXT, 0, (LPARAM)szText);

		_snprintf_s(szText, sizeof(szText), _TRUNCATE, "Rooms: %d", iRooms);
		SendMessage(g_hStatus, SB_SETTEXT, 1, (LPARAM)szText);

		_snprintf_s(szText, sizeof(szText), _TRUNCATE, "Room Members: %d", iMembers);
		SendMessage(g_hStatus, SB_SETTEXT, 2, (LPARAM)szText);

		_snprintf_s(szText, sizeof(szText), _TRUNCATE, "ExDB: %s", strExDB.c_str());
		SendMessage(g_hStatus, SB_SETTEXT, 3, (LPARAM)szText);
	}

	void Paint(HWND hWnd)
	{
		PAINTSTRUCT ps;
		HDC hDC = BeginPaint(hWnd, &ps);

		RECT rect;
		GetClientRect(hWnd, &rect);
		FillRect(hDC, &rect, g_hBackBrush);

		std::vector<LogLine> vLines;
		bool bActive;
		{
			std::lock_guard<std::mutex> lock(g_Mutex);
			vLines.assign(g_Lines.begin(), g_Lines.end());
			bActive = g_bActive;
		}

		// state band
		RECT band = { 0, BAND_TOP, rect.right, BAND_BOTTOM };
		FillRect(hDC, &band, bActive ? g_hActiveBrush : g_hStandbyBrush);

		const char* szState = bActive ? "[-  Active  -]" : "[-  Standby  -]";
		HFONT hOldFont = (HFONT)SelectObject(hDC, g_hBandFont);
		int iOldBkMode = SetBkMode(hDC, TRANSPARENT);
		SetTextColor(hDC, RGB(0xFA, 0xFA, 0xFA));
		TextOut(hDC, 250, BAND_TOP, szState, (int)strlen(szState));
		SetBkMode(hDC, iOldBkMode);
		SelectObject(hDC, hOldFont);

		// log lines: the newest one at the bottom, above the status bar
		int iY = rect.bottom - g_iStatusHeight;
		for (auto it = vLines.rbegin(); it != vLines.rend(); ++it)
		{
			iY -= LINE_HEIGHT;
			if (iY < BAND_BOTTOM)
			{
				break;
			}

			SetBkMode(hDC, TRANSPARENT);
			SetTextColor(hDC, it->Color);
			TextOut(hDC, 5, iY, it->Text.c_str(), (int)it->Text.size());
		}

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

					int iParts[4] = { 180, 360, 540, -1 };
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

					case IDM_ABOUT:
						MessageBoxA(hWnd, "IGC ChatServer\nFriend chat rooms for the Season 22 server suite.", "About", MB_OK | MB_ICONINFORMATION);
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

bool ChatWindowCreate(HINSTANCE hInstance, const std::string& strTitle)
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
	wc.hIcon = (HICON)LoadImage(hInstance, MAKEINTRESOURCE(IDI_CHATSERVER), IMAGE_ICON, 0, 0, LR_DEFAULTSIZE);
	wc.hIconSm = (HICON)LoadImage(hInstance, MAKEINTRESOURCE(IDI_CHATSERVER), IMAGE_ICON, 16, 16, 0);
	wc.lpszClassName = WINDOW_CLASS;
	if (!RegisterClassEx(&wc))
	{
		return false;
	}

	HMENU hMenu = CreateMenu();
	HMENU hFile = CreatePopupMenu();
	HMENU hOptions = CreatePopupMenu();
	HMENU hHelp = CreatePopupMenu();
	AppendMenuA(hFile, MF_STRING, IDM_EXIT, "E&xit");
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

int ChatWindowRun()
{
	MSG msg = {};
	while (GetMessage(&msg, NULL, 0, 0) > 0)
	{
		TranslateMessage(&msg);
		DispatchMessage(&msg);
	}

	return (int)msg.wParam;
}

void ChatWindowAddLine(COLORREF Color, const std::string& strText)
{
	std::lock_guard<std::mutex> lock(g_Mutex);

	g_Lines.push_back({ Color, strText });
	while (g_Lines.size() > MAX_LINES)
	{
		g_Lines.pop_front();
	}
}

void ChatWindowSetStatus(int iUsers, int iRooms, int iMembers, const std::string& strExDB, bool bActive)
{
	std::lock_guard<std::mutex> lock(g_Mutex);

	g_iUsers = iUsers;
	g_iRooms = iRooms;
	g_iMembers = iMembers;
	g_strExDB = strExDB;
	g_bActive = bActive;
}
