// DataServer.cpp : Defines the entry point for the application.
// S22: main window of the DataServer dump (WinMain 14002E180, MyRegisterClass 14002E890, InitInstance 14002E920,
// init 14002E350, status bar 14002E5C0, WndProc 14002EB50, dialogs 14002EFA0 / 14002EFE0 / 14002F0F0).

#include "stdafx.h"
#include "resource.h"
#include "DataServer.h"
#include "giocp.h"
#include "ServerEngine.h"
#include "Hooks.h"
#include "ItemSerial.h"
#include "TServerInfoDisplayer.h"

#define MAX_LOADSTRING 100

// Global Variables:
HINSTANCE hInst;							// 1400BBA70
HWND ghWnd;									// 1400BBA68
HWND ghStatusBar;							// 1400BB9F8
TCHAR szTitle[MAX_LOADSTRING];				// 1400BBA00 "IGC DataServer"
TCHAR szWindowClass[MAX_LOADSTRING];		// 1400BB990 "EDATASERVER"

ATOM				MyRegisterClass(HINSTANCE hInstance);
BOOL				InitInstance(HINSTANCE, int);
LRESULT CALLBACK	WndProc(HWND, UINT, WPARAM, LPARAM);
INT_PTR CALLBACK	About(HWND, UINT, WPARAM, LPARAM);
INT_PTR CALLBACK	JSDisconnect(HWND, UINT, WPARAM, LPARAM);
INT_PTR CALLBACK	SendMessageAll(HWND, UINT, WPARAM, LPARAM);

// 14002E180
int APIENTRY WinMain(HINSTANCE hInstance,
                     HINSTANCE hPrevInstance,
                     LPSTR     lpCmdLine,
                     int       nCmdShow)
{
	MSG msg;
	HACCEL hAccelTable;

	hInst = hInstance;

	LoadString(hInstance, IDS_APP_TITLE, szTitle, MAX_LOADSTRING);
	LoadString(hInstance, IDC_EDATASERVER, szWindowClass, MAX_LOADSTRING);
	MyRegisterClass(hInstance);
	InitCommonControls();

	// 14002E1FA..14002E241 (virtualized): IGC license check / activation dialog 130, not ported

	if ( InitInstance(hInstance, nCmdShow) == FALSE )
	{
		return FALSE;
	}

	ShowWindow(ghWnd, SW_SHOWNORMAL);
	hAccelTable = LoadAccelerators(hInstance, MAKEINTRESOURCE(IDC_EDATASERVER));

	IniteDataServer();

	SetTimer(ghWnd, WM_LOG_PAINT, 1000, NULL);
	SetTimer(ghWnd, WM_LOG_DATE_CHANGE, 300, NULL);
	SetTimer(ghWnd, WM_FIRST_PROC, 1000, NULL);
	SetTimer(ghWnd, WM_SECOND_PROC, 300000, NULL);

	while ( GetMessage(&msg, NULL, 0, 0) )
	{
		if ( !TranslateAccelerator(msg.hwnd, hAccelTable, &msg) )
		{
			TranslateMessage(&msg);
			DispatchMessage(&msg);
		}
	}

	return (int)msg.wParam;
}

// 14002E890: the class icon 107 is not in the resources of the dump (only the small icon 135)
ATOM MyRegisterClass(HINSTANCE hInstance)
{
	WNDCLASSEX wcex;

	wcex.cbSize			= sizeof(WNDCLASSEX);
	wcex.style			= CS_HREDRAW | CS_VREDRAW;
	wcex.lpfnWndProc	= WndProc;
	wcex.cbClsExtra		= 0;
	wcex.cbWndExtra		= 0;
	wcex.hInstance		= hInstance;
	wcex.hIcon			= LoadIcon(hInstance, MAKEINTRESOURCE(IDI_EDATASERVER));
	wcex.hCursor		= LoadCursor(NULL, IDC_ARROW);
	wcex.hbrBackground	= (HBRUSH)(COLOR_WINDOW + 1);
	wcex.lpszMenuName	= MAKEINTRESOURCE(IDC_EDATASERVER);
	wcex.lpszClassName	= szWindowClass;
	wcex.hIconSm		= LoadIcon(hInstance, MAKEINTRESOURCE(IDI_ICON1));

	return RegisterClassEx(&wcex);
}

// 14002E920 (virtualized in the dump; recovered by emulation): main window and status bar.
// The dump sets 9 parts, so the 10th text ("Item Count", part 9) is not shown, as in the original.
BOOL InitInstance(HINSTANCE hInstance, int nCmdShow)
{
	HWND hWnd = CreateWindowEx(WS_EX_OVERLAPPEDWINDOW, szWindowClass, szTitle, WS_OVERLAPPEDWINDOW,
		CW_USEDEFAULT, 0, CW_USEDEFAULT, 0, NULL, NULL, hInstance, NULL);

	if ( hWnd == NULL )
	{
		return FALSE;
	}

	ghWnd = hWnd;

	INITCOMMONCONTROLSEX icc;
	icc.dwSize = sizeof(icc);
	icc.dwICC = ICC_BAR_CLASSES;
	InitCommonControlsEx(&icc);

	ghStatusBar = CreateWindowEx(0, STATUSCLASSNAME, NULL, WS_CHILD | WS_VISIBLE, 0, 0, 0, 0, hWnd, (HMENU)STATUSBAR_ID, hInstance, NULL);

	int iParts[10] = { 150, 260, 370, 480, 590, 700, 810, 920, 1030, 1300 };
	SendMessage(ghStatusBar, SB_SETPARTS, 9, (LPARAM)iParts);

	ShowWindow(hWnd, nCmdShow);
	UpdateWindow(hWnd);
	return TRUE;
}

// 14002E350 (virtualized in the dump; order recovered by emulation): LogInit, "Initializing...", version, ReadAll,
// title, IocpServerStart, license information (14002F290, not ported), paint timer and SetWindowText.
// The module inits (JS 140068B40 / DS 14000FE10 / ExDB 14002F700, all native and fully ported) have no native caller:
// emulation shows that neither this function, nor ReadCommon / ReadSQL, nor the license print call them, and the rest
// of WinMain is native. The only code that could not be followed is the virtualized license check of WinMain, so the
// call is there or in something it starts. Here they run right after ReadAll (they need the [SQL] settings) and
// before IocpServerStart, so no server can connect before the databases are ready.
bool IniteDataServer()
{
	char szVersion[16];
	char szText[0x190];

	g_Log.LogInit();
	g_Log.AddC(LOG_MAIN, RGB(0x90, 0xEE, 0x90), "Initializing...");
	_snprintf_s(szVersion, sizeof(szVersion), _TRUNCATE, "%s %s", DATASERVER_VERSION, "T2");
	g_Log.AddC(LOG_MAIN, RGB(0xFF, 0xA5, 0x00), "eDataServer version: %s Compiled at: %s %s", szVersion, __DATE__, __TIME__);

	g_Config.ReadAll();

	if ( g_Config.UseJoinServer == true )
	{
		JSInit();
	}

	if ( g_Config.UseDataServer == true )
	{
		DSInit();
	}

	if ( g_Config.UseExDataServer == true )
	{
		ExDBInit();
	}

	_snprintf_s(szText, sizeof(szText), _TRUNCATE, "[%s] IGC.DataServer [DS: %d] [ExDS: %d] [JS: %d] [CharacterDB: %s] [AccountDB: %s] [EventDB: %s] [RankingDB: %s]",
		szVersion, g_Config.DataServerPort, g_Config.ExDataServerPort, g_Config.JoinServerPort,
		g_Config.CharacterDB.c_str(), g_Config.AccountDB.c_str(), g_Config.EventDB.c_str(), g_Config.RankingDB.c_str());

	IocpServerStart();

	SendMessage(ghWnd, WM_TIMER, WM_LOG_PAINT, 0);
	SetWindowText(ghWnd, szText);

	return true;
}

// S22 IGC.DataServer_dump.exe sub_14002E590 (protected call order previously
// recovered). Local correction drains accepted main/secondary work before
// stopping EX workers; network locks outlive every dispatch/cleanup caller.
void eDataServerClose()
{
	DestroyGIocp();
	ExDBClose();
	g_ServerMng.ReleaseNetworkLocks();
}

// 14002E5C0: 10 parts, refreshed by the timer 0x101
void UpdateStatusBar()
{
	char szText[0x50];

	wsprintf(szText, "Connected Users: %d", JSGetConnectedUserCount());
	SendMessage(ghStatusBar, SB_SETTEXT, 0, (LPARAM)szText);

	wsprintf(szText, "DS Queue (1): %d", m_DSQueue1.GetCount_NoLock());
	SendMessage(ghStatusBar, SB_SETTEXT, 1, (LPARAM)szText);

	wsprintf(szText, "DS Queue (2): %d", m_DSQueue2.GetCount_NoLock());
	SendMessage(ghStatusBar, SB_SETTEXT, 2, (LPARAM)szText);

	wsprintf(szText, "DS Queue (3): %d", m_DSQueue3.GetCount_NoLock());
	SendMessage(ghStatusBar, SB_SETTEXT, 3, (LPARAM)szText);

	wsprintf(szText, "DS Queue (4): %d", m_DSQueue4.GetCount_NoLock());
	SendMessage(ghStatusBar, SB_SETTEXT, 4, (LPARAM)szText);

	wsprintf(szText, "DS Queue (5): %d", m_DSQueue5.GetCount_NoLock());
	SendMessage(ghStatusBar, SB_SETTEXT, 5, (LPARAM)szText);

	wsprintf(szText, "JS Queue: %d", m_JSQueue.GetCount_NoLock());
	SendMessage(ghStatusBar, SB_SETTEXT, 6, (LPARAM)szText);

	wsprintf(szText, "ExDS Queue (1): %d", m_EXDSQueue1.GetCount_NoLock());
	SendMessage(ghStatusBar, SB_SETTEXT, 7, (LPARAM)szText);

	wsprintf(szText, "ExDS Queue (2): %d", m_EXDSQueue2.GetCount_NoLock());
	SendMessage(ghStatusBar, SB_SETTEXT, 8, (LPARAM)szText);

	wsprintf(szText, "Item Count: %I64d", g_ItemSerial.GetSerialCount());
	SendMessage(ghStatusBar, SB_SETTEXT, 9, (LPARAM)szText);
}

// 14002EB50
LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
	switch ( message )
	{
		case WM_COMMAND:
			switch ( LOWORD(wParam) )
			{
				case IDM_ABOUT:
					DialogBox(hInst, MAKEINTRESOURCE(IDD_ABOUTBOX), hWnd, About);
					break;

				case IDM_EXIT:
					DestroyWindow(hWnd);
					break;

				case ID_JSDC_MENU:
					if ( g_Config.UseJoinServer == true )
						DialogBox(hInst, MAKEINTRESOURCE(IDD_JSDC_DIALOG), hWnd, JSDisconnect);
					else
						g_Log.AddC(LOG_MAIN, RGB(0xFF, 0x00, 0x00), "Option available only with enabled Join Server");
					break;

				case ID_GENS_REFRESHRANKING:
					ExDBGensRefreshRankingManual();
					break;

				case ID_OPTIONS_RESETERROR:
					g_ServerInfoDisplayer.ResetSQLError();
					g_Log.AddC(LOG_MAIN, RGB(0xFF, 0xFF, 0x00), "Error Status Display cleared");
					break;

				case ID_OPTIONS_JSRELOAD:
					g_Config.ReadJoinServer();
					break;

				case ID_OPTIONS_EXDSRELOAD:
					g_Config.ReadExDataServer();
					break;

				case ID_OPTIONS_SENDMESSAGE:
					if ( g_Config.UseJoinServer == true )
						DialogBox(hInst, MAKEINTRESOURCE(IDD_SENDMESSAGE_GS), hWnd, SendMessageAll);
					else
						g_Log.AddC(LOG_MAIN, RGB(0xFF, 0x00, 0x00), "Option available only with enabled Join Server");
					break;

				case ID_OPTIONS_DSRELOAD:
					g_Config.ReadDataServer();
					break;

				case ID_OPTIONS_RELOADEXTERNAL:
					g_Config.ReadExternalFiles();
					break;

				case ID_OPTIONS_FIXQUESTMONSTERKILL:
					if ( g_Config.UseDataServer == true )
						DSFixQuestMonsterKill();
					else
						g_Log.AddC(LOG_MAIN, RGB(0xFF, 0x00, 0x00), "Option available only with enabled Data Server");
					break;

				case ID_OPTIONS_EVENTMAPLIMITRESET:
					if ( JSGetConnectedUserCount() != 0 )
					{
						g_Log.MsgBox("Connected user count must be 0! If you can't resolve it, restart dataserver and run function again");
						g_Log.AddC(LOG_MAIN, RGB(0xFF, 0x00, 0x00), "Connected user count must be 0! If you can't resolve it, restart dataserver and run function again");
						break;
					}

					ExDBEventMapEnterLimitReset();
					g_Log.AddC(LOG_MAIN, RGB(0x90, 0xEE, 0x90), "[EventMapEnterLimit] IGC_EventMapEnterLimit table reset completed");
					break;

				case ID_OPTIONS_REALMITEMDROPRESET:
					ExDBRealmItemDropReset();
					g_Log.AddC(LOG_MAIN, RGB(0x90, 0xEE, 0x90), "[RealmItemDrop] IGC_RealmItemDrop tables reset completed");
					break;

				case ID_OPTIONS_FIXGIANTQUEST:
					if ( g_Config.UseDataServer == true )
						DSFixGiantQuest();
					else
						g_Log.AddC(LOG_MAIN, RGB(0xFF, 0x00, 0x00), "Option available only with enabled Data Server");
					break;

				default:
					return DefWindowProc(hWnd, message, wParam, lParam);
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
						g_ServerInfoDisplayer.Run(hWnd);
						UpdateStatusBar();
					}
					break;

				case WM_LOG_DATE_CHANGE:
					if ( g_Log.LogDateChange() == true )
					{
						ExDBSubsystemsDailyProc();
					}
					break;

				case WM_FIRST_PROC:
					// 14002EBD0: JoinServer, DataServer, then the ExDB jobs (MonsterSoul, Gens, Realm, MuHelperPlus, Top100)
					JSSecondProc();
					DSSecondProc();
					ExDBSubsystemsSecondProc();
					break;

				case WM_SECOND_PROC:
					ExDBPartyMatchingProc();
					break;
			}
			break;

		case WM_SIZE:
			SendMessage(ghStatusBar, WM_SIZE, 0, 0);
			break;

		case WM_CLOSE:
			if ( MessageBox(NULL, "Are you sure to Close?", "Confirmation", MB_YESNO | MB_ICONQUESTION) == IDYES )
			{
				DestroyWindow(hWnd);
			}
			break;

		case WM_DESTROY:
			eDataServerClose();
			PostQuitMessage(0);
			break;

		default:
			return DefWindowProc(hWnd, message, wParam, lParam);
	}

	return 0;
}

// 14002EFA0
INT_PTR CALLBACK About(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
{
	switch ( message )
	{
		case WM_INITDIALOG:
			return TRUE;

		case WM_COMMAND:
			if ( LOWORD(wParam) == IDOK || LOWORD(wParam) == IDCANCEL )
			{
				EndDialog(hDlg, LOWORD(wParam));
				return TRUE;
			}
			break;
	}

	return FALSE;
}

// 14002EFE0: "JoinServer Disconnect" (account up to 10 characters)
INT_PTR CALLBACK JSDisconnect(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
{
	switch ( message )
	{
		case WM_CLOSE:
			EndDialog(hDlg, 0);
			return TRUE;

		case WM_COMMAND:
			if ( LOWORD(wParam) == IDC_JSDC_BUTTON )
			{
				if ( g_Config.UseJoinServer == false )
				{
					g_Log.AddC(LOG_MAIN, RGB(0xFF, 0x00, 0x00), "[JoinServer] - not used");
				}
				else
				{
					char szAccountID[11];
					int iLen = GetDlgItemText(hDlg, IDC_JSDC_ACCOUNT, szAccountID, sizeof(szAccountID));
					szAccountID[10] = 0;

					if ( iLen <= 0 || iLen > 10 )
					{
						g_Log.AddC(LOG_MAIN, RGB(0xFF, 0x00, 0x00), "[JoinServer] could not read account name");
					}
					else if ( JSDisconnectAccount(szAccountID) == 1 )
					{
						g_Log.AddC(LOG_MAIN, RGB(0xFF, 0xA5, 0x00), "[JoinServer] Account(%s) disconnected", szAccountID);
					}
					else
					{
						g_Log.AddC(LOG_MAIN, RGB(0xFF, 0x00, 0x00), "[JoinServer] Account(%s) not found online", szAccountID);
					}
				}

				EndDialog(hDlg, 0);
			}
			return TRUE;
	}

	return FALSE;
}

// 14002F0F0: "Send Message to All GameServers" (up to 62 characters)
INT_PTR CALLBACK SendMessageAll(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
{
	switch ( message )
	{
		case WM_CLOSE:
			EndDialog(hDlg, 0);
			return TRUE;

		case WM_COMMAND:
			if ( LOWORD(wParam) == IDC_SENDMSG_BUTTON )
			{
				if ( g_Config.UseJoinServer == false )
				{
					g_Log.AddC(LOG_MAIN, RGB(0xFF, 0x00, 0x00), "[JoinServer] - not used");
				}
				else
				{
					char szMessage[64];
					int iLen = GetDlgItemText(hDlg, IDC_SENDMSG_EDIT, szMessage, 63);
					szMessage[62] = 0;

					if ( iLen <= 0 || iLen > 63 )
					{
						g_Log.AddC(LOG_MAIN, RGB(0xFF, 0x00, 0x00), "[JoinServer] Wrong Message");
					}
					else if ( JSSendNoticeAll(szMessage) == 1 )
					{
						g_Log.AddC(LOG_MAIN, RGB(0xAD, 0xD8, 0xE6), "[JoinServer] Message sent");
					}
					else
					{
						g_Log.AddC(LOG_MAIN, RGB(0xAD, 0xD8, 0xE6), "[JoinServer] Failed to send Message");
					}
				}

				EndDialog(hDlg, 0);
			}
			return TRUE;
	}

	return FALSE;
}
