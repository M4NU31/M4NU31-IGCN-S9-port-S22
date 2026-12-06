//////////////////////////////////////////////////////////////////////
// DataServer.h
// S22: main window of the dump (WinMain 14002E180, WndProc 14002EB50). The settings that 9.5 kept in
// globals read from IGCDS.ini are now members of g_Config (Config.h).
#if !defined(AFX_EDATASERVER_H__A7C14824_5DD7_49C9_BDFB_C8D813D08CB9__INCLUDED_)
#define AFX_EDATASERVER_H__A7C14824_5DD7_49C9_BDFB_C8D813D08CB9__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "resource.h"

#define SET_NUMBERH(x) ( (BYTE)((DWORD)(x)>>(DWORD)8) )
#define SET_NUMBERL(x) ( (BYTE)((DWORD)(x) & 0xFF) )
#define SET_NUMBERHW(x) ( (WORD)((DWORD)(x)>>(DWORD)16) )
#define SET_NUMBERLW(x) ( (WORD)((DWORD)(x) & 0xFFFF) )

// S22: timers of the main window (WinMain 14002E180, WM_TIMER of WndProc 14002EB50)
#define	WM_LOG_PAINT		(0x101)		// 1000 ms: log view, server info, status bar
#define WM_LOG_DATE_CHANGE	(0x102)		// 300 ms: log files of the new day, daily reset of CharacterItemDrop
#define WM_FIRST_PROC		(0x3E8)		// 1000 ms: per second jobs (JoinServer, ExDataServer modules)
#define WM_SECOND_PROC		(0x3E9)		// 300000 ms: party matching

#define STATUSBAR_ID		130

extern HINSTANCE hInst;
extern HWND ghWnd;
extern HWND ghStatusBar;

void UpdateStatusBar();				// 14002E5C0
bool IniteDataServer();				// 14002E350 (virtualized in the dump)
void eDataServerClose();			// 14002E590 (virtualized in the dump)

#endif // !defined(AFX_EDATASERVER_H__A7C14824_5DD7_49C9_BDFB_C8D813D08CB9__INCLUDED_)
