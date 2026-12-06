//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG
//////////////////////////////////////////////////////////////////////

//////////////////////////////////////////////////////////////////////
// ConnectServer.h
#pragma once

#include "resource.h"
#include "wsUdp.h"
#include "IOCP.h"
#include "Config.h"

extern HWND hWnd;
extern HWND g_hStatusBar;
extern CIOCP IOCP;
extern wsUdp g_UDPPort;

// S22: timers of the main window (dump 14008D2C0 and WM_TIMER of 14008D6D0)
#define	WM_LOG_PAINT		(0x101)	// 1000 ms: log, status bar
#define WM_LOG_DATE_CHANGE	(0x102)	// 300 ms
#define WM_SERVER_CHECK		(0x103)	// 1000 ms: GameServer timeout (CServerMng 14008F510)
#define WM_USER_CHECK		(0x104)	// packets per second of the users (CUserMng 1400911B0)

#define STATUSBAR_ID		150


//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG
//////////////////////////////////////////////////////////////////////
