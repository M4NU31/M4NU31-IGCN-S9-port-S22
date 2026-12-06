// ConnectServer.cpp : Defines the entry point for the application.
//

#include "stdafx.h"
#include "ConnectServer.h"
#include "IOCP.h"
#include "TLog.h"
#include "Engine.h"
#include "wsUdp.h"
#include "protocol.h"
#include "ServerData.h"
#include "Config.h"
#include "mdump.h"
#include <commctrl.h>

#pragma comment(lib, "comctl32.lib")

#define MAX_LOADSTRING 100

// Global Variables:
HINSTANCE hInst;								// current instance
HWND hWnd;										// handle window
HWND g_hStatusBar;								// S22: status bar (dump 140332C38)
TCHAR szTitle[MAX_LOADSTRING];					// The title bar text
TCHAR szWindowClass[MAX_LOADSTRING];			// the main window class name
wsUdp g_UDPPort;
CIOCP IOCP;

// Forward declarations of functions included in this code module:
ATOM				MyRegisterClass(HINSTANCE hInstance);
BOOL				InitInstance(HINSTANCE, int);
LRESULT CALLBACK	WndProc(HWND, UINT, WPARAM, LPARAM);
INT_PTR CALLBACK	About(HWND, UINT, WPARAM, LPARAM);
void				StatusBarUpdate();

// S22: WinMain of the dump 14008D0D0. The part after the timers 0x101..0x103 is virtualized: 14008D311 only starts
// CAuthClient (1400822F0: timers 0x105 / 0x106 of the license), then the title; 14008D36C makes no call. The dump
// starts the listen socket (14008BB00) and the timer 0x104 only from the license path (not portable, see below);
// here both are started after the title: listen socket on [Common] ConnectServerPort.
int APIENTRY _tWinMain(HINSTANCE hInstance,
                     HINSTANCE hPrevInstance,
                     LPTSTR    lpCmdLine,
                     int       nCmdShow)
{
	UNREFERENCED_PARAMETER(hPrevInstance);
	UNREFERENCED_PARAMETER(lpCmdLine);

	MSG msg;
	HACCEL hAccelTable;

	// Initialize global strings
	LoadString(hInstance, IDS_APP_TITLE, szTitle, MAX_LOADSTRING);
	LoadString(hInstance, IDC_IGCCS, szWindowClass, MAX_LOADSTRING);
	MyRegisterClass(hInstance);
	InitCommonControls();

	// Perform application initialization:
	if (!InitInstance (hInstance, nCmdShow))
	{
		return FALSE;
	}

	static MiniDumper g_MiniDumper("IGC.ConnectServer");

	CreateDirectory("LOG", NULL);
	hAccelTable = LoadAccelerators(hInstance, MAKEINTRESOURCE(IDC_IGCCS));

	g_Log.LogInit();
	g_Log.AddC(TColor::Red, "Initializing...");

	g_Log.Add("Connect Server version: %s Compiled at: %s %s", CONNECTSERVER_VERSION, __DATE__, __TIME__);

	g_Config.ReadAll();
	g_ServerMng.LoadServerFile("ServerList.xml");

	if ( UDPInit() == false )
	{
		ExitProcess(0);
	}

	SetTimer(hWnd, WM_LOG_PAINT, 1000, NULL);
	SetTimer(hWnd, WM_LOG_DATE_CHANGE, 300, NULL);
	SetTimer(hWnd, WM_SERVER_CHECK, 1000, NULL);
	// Not portable: the interval of the timer 0x104 (CUserMng 1400911B0). SetTimer(0x104) and the IOCP start
	// 14008BB00 have no native caller; emulation of WinMain (_port/tools/emu/t_winmain.py), of CAuthClient::Start
	// 1400822F0 (only SetTimer 0x105 = 1000 ms and 0x106 = 100 ms) and of every virtualized function with the
	// CAuthClient state bytes 0x00 / 0x01 / 0xFF (_port/tools/emu/t_vmscan.py) never reaches them: they are on the
	// path of a license verified by the IGC auth server. 1400911B0 itself restarts the count only after 1000 ms, so
	// the timer only sets how late after that second the count restarts; 1000 ms as the other timers of 1 s.
	SetTimer(hWnd, WM_USER_CHECK, 1000, NULL);

	char szText[256];
	wsprintf(szText, "[%s] IGC.ConnectServer [CS-Port: %d][GS-Port: %d]", CONNECTSERVER_VERSION, g_Config.ConnectServerPort, g_Config.GameServerPort);
	SetWindowText(hWnd, szText);

	IOCP.CreateGIocp(g_Config.ConnectServerPort);

	// Main message loop:
	while (GetMessage(&msg, NULL, 0, 0))
	{
		if (!TranslateAccelerator(msg.hwnd, hAccelTable, &msg))
		{
			TranslateMessage(&msg);
			DispatchMessage(&msg);
		}
	}

	return (int) msg.wParam;
}

//
//  FUNCTION: MyRegisterClass()
//
//  PURPOSE: Registers the window class.
//
ATOM MyRegisterClass(HINSTANCE hInstance)
{
	WNDCLASSEX wcex;

	wcex.cbSize = sizeof(WNDCLASSEX);

	wcex.style			= CS_HREDRAW | CS_VREDRAW;
	wcex.lpfnWndProc	= WndProc;
	wcex.cbClsExtra		= 0;
	wcex.cbWndExtra		= 0;
	wcex.hInstance		= hInstance;
	wcex.hIcon			= LoadIcon(hInstance, MAKEINTRESOURCE(IDI_IGCCS));
	wcex.hCursor		= LoadCursor(NULL, IDC_ARROW);
	wcex.hbrBackground	= (HBRUSH)(COLOR_WINDOW+1);
	wcex.lpszMenuName	= MAKEINTRESOURCE(IDC_IGCCS);
	wcex.lpszClassName	= szWindowClass;
	wcex.hIconSm		= LoadIcon(wcex.hInstance, MAKEINTRESOURCE(IDI_SMALL));

	return RegisterClassEx(&wcex);
}

//
//   FUNCTION: InitInstance(HINSTANCE, int)
//
//   S22: dump 14008D570. Main window + status bar with two parts (users / servers).
//
BOOL InitInstance(HINSTANCE hInstance, int nCmdShow)
{
   HWND hWnd;

   hInst = hInstance; // Store instance handle in our global variable

   hWnd = CreateWindowEx(WS_EX_OVERLAPPEDWINDOW, szWindowClass, szTitle, WS_OVERLAPPEDWINDOW,
      CW_USEDEFAULT, 0, CW_USEDEFAULT, 0, NULL, NULL, hInstance, NULL);

   if (!hWnd)
   {
      return FALSE;
   }

   ::hWnd = hWnd;

   INITCOMMONCONTROLSEX icc;
   icc.dwSize = sizeof(icc);
   icc.dwICC = ICC_BAR_CLASSES;
   InitCommonControlsEx(&icc);

   g_hStatusBar = CreateWindowEx(0, STATUSCLASSNAME, NULL, WS_CHILD | WS_VISIBLE, 0, 0, 0, 0,
      hWnd, (HMENU)STATUSBAR_ID, hInstance, NULL);

   int iParts[3] = { 150, 300, -1 };
   SendMessage(g_hStatusBar, SB_SETPARTS, 2, (LPARAM)iParts);

   ShowWindow(hWnd, SW_SHOWNORMAL);
   UpdateWindow(hWnd);

   return TRUE;
}

// S22: dump 14008D410
void StatusBarUpdate()
{
	if ( g_hStatusBar == NULL )
	{
		return;
	}

	char szText[64];

	wsprintf(szText, "Connected Users: %d", g_UserMng.GetConnectedCount());
	SendMessage(g_hStatusBar, SB_SETTEXT, 0, (LPARAM)szText);

	wsprintf(szText, "Connected Servers: %d", g_ServerMng.GetConnectedServerCount());
	SendMessage(g_hStatusBar, SB_SETTEXT, 1, (LPARAM)szText);
}

//
//  FUNCTION: WndProc(HWND, UINT, WPARAM, LPARAM)
//
//  S22: dump 14008D6D0
//
LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
	int wmId, wmEvent;
	PAINTSTRUCT ps;
	HDC hdc;

	switch (message)
	{
	case WM_COMMAND:
		wmId    = LOWORD(wParam);
		wmEvent = HIWORD(wParam);
		// Parse the menu selections:
		switch (wmId)
		{
		case IDM_ABOUT:
			DialogBox(hInst, MAKEINTRESOURCE(IDD_ABOUTBOX), hWnd, About);
			break;
		case IDM_EXIT:
			DestroyWindow(hWnd);
			break;
		case ID_RELOAD_SERVERS:
			g_ServerMng.LoadServerFile("ServerList.xml");
			break;
		case ID_RELOAD_AUTOUPDATE:
			g_Config.ReadAutoUpdate();
			break;
		case ID_RELOAD_ANTIFLOODOPTIONS:
			g_Config.ReadAntiFlood();
			break;
		// Not portable: 0x8009 (14008D832, sent by CAuthClient when the license fails) and 0x800A (14008D814) are
		// virtualized and open the dialogs of the IGC license (129 "Auth Error" / 130 "Activation"). The dump does not
		// handle 0x8004 (News) nor 0x8008 (Launcher License).
		default:
			return DefWindowProc(hWnd, message, wParam, lParam);
		}
		break;
	case WM_PAINT:
		hdc = BeginPaint(hWnd, &ps);
		EndPaint(hWnd, &ps);
		break;
	case WM_SIZE:
		if ( g_hStatusBar != NULL )
		{
			SendMessage(g_hStatusBar, WM_SIZE, 0, 0);
		}
		break;
	case WM_TIMER:
		switch ( wParam )
		{
			case WM_LOG_PAINT:
				{
					RECT rect;
					HDC hdc = GetDC(hWnd);
					GetClientRect(hWnd, &rect);
					FillRect(hdc, &rect, (HBRUSH)GetStockObject(WHITE_BRUSH));
					ReleaseDC(hWnd, hdc);

					g_Log.LogTextPaint(hWnd);
					StatusBarUpdate();
				}
				break;
			case WM_LOG_DATE_CHANGE:
				g_Log.LogDateChange();
				break;

			case WM_SERVER_CHECK:
				g_ServerMng.Run();
				break;

			case WM_USER_CHECK:
				g_UserMng.Run();
				break;
		}
		break;
	case WM_DESTROY:
		IOCP.DestroyGIocp();	// dump 14008D75C -> 14008BB70
		PostQuitMessage(0);
		break;
	case WM_CLOSE:
			if ( MessageBox(NULL, "Are you sure to Close?", "Confirmation", MB_YESNO|MB_ICONQUESTION) == IDYES )
				DestroyWindow(hWnd);
			break;
	default:
		return DefWindowProc(hWnd, message, wParam, lParam);
	}
	return 0;
}

// Message handler for about box.
INT_PTR CALLBACK About(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
{
	UNREFERENCED_PARAMETER(lParam);
	switch (message)
	{
	case WM_INITDIALOG:
		return (INT_PTR)TRUE;

	case WM_COMMAND:
		if (LOWORD(wParam) == IDOK || LOWORD(wParam) == IDCANCEL)
		{
			EndDialog(hDlg, LOWORD(wParam));
			return (INT_PTR)TRUE;
		}
		break;
	}
	return (INT_PTR)FALSE;
}



//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG
//////////////////////////////////////////////////////////////////////
