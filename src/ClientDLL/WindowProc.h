//////////////////////////////////////////////////////////////////////
// WindowProc.h
// S22 window / main loop hooks of the client, dump IGC.dll 22.1.1.0 T4: RTTI CWindowProc (vftable 10E8F164), object 10FE4D58.
//
// Init (10DBBD10) hooks four places of the main and starts the earthquake thread:
//  - call 0xFB890F (WinMain -> create window 0xFBBD12) -> CreateMainWindow 10DBD920: Launcher / Runner command line checks,
//    dashboard start, then the main window (HWND kept at +0x10).
//  - WNDCLASS lpfnWndProc imm32 at 0xFBBD81 (main WndProc 0xFBA544, kept at +0x08) -> WndProc 10DBD110.
//  - call 0x162FCE8 (scene, 0x1067C3E) -> SceneHook 10DBBFE0: FPS in the title and the per scene ticks of other systems.
//  - call 0xCA69CD (main loop, 0x148B092) -> FrameHook 10DBBF80: the ticks of the ported systems.
// Launcher proxy: the launcher window sends 0x500 (wParam = its HWND) and answers 0x502 with 0x501 (proxy ready); the
// reconnection posts 0x502 before connecting (CReconnectSystem::Connect 10D7E0D0).
// WndProc (10DBD110) routes the mouse and the keyboard to the windows of CNewUIManager (10FE3870): a click goes to the
// windows of the DLL unless the UI of the main has the focus (CNewUIManager::m_bMainUIFocus); the main gets the clicks
// the windows do not take, with its capture flag (m_bMainCapture) and 120 ms after its release; Escape closes the front
// window; the keys go to the windows and are kept from the main while a field takes the keyboard.
// Dashboard (ServerInfo Dashboard Run = 1): CreateMainWindow starts <current directory>\<Path>\<ExeName> (10DBC0A0) unless
// a process with that name already runs (10DBBE20).
#ifndef WINDOWPROC_H
#define WINDOWPROC_H

#define MAIN_FRAME_HOOK			0x00CA69CD	// call 0x148B092 (SEASON3B::CNewUINameWindow) in the main loop
#define MAIN_FRAME_CALL			0x0148B092
#define MAIN_CREATE_WINDOW_HOOK	0x00FB890F	// call 0xFBBD12 in WinMain
#define MAIN_CREATE_WINDOW		0x00FBBD12	// HWND __cdecl (HINSTANCE): registers the class and creates the window
#define MAIN_WNDPROC_IMM		0x00FBBD81	// imm32 of wc.lpfnWndProc in 0xFBBD12
#define MAIN_WNDPROC			0x00FBA544	// WndProc of the main (constructor 10DBB940: initial value of +0x08)
#define MAIN_SCENE_HOOK			0x0162FCE8	// call 0x1067C3E in the scene render
#define MAIN_SCENE_CALL			0x01067C3E
#define MAIN_SCREEN_SCALE_X		0x07330200	// float: window width / 640
#define MAIN_SCREEN_SCALE_Y		0x07330204	// float: window height / 480
#define MAIN_EARTH_QUAKE		0x0C128D90	// float EarthQuake of the main (S5 ZzzEffect, rand() % 3 - 3 ...)
#define MAIN_MOUSE_X			0x0C138FE0	// int mouse of the main (640 x 480), written by its WM_MOUSEMOVE
#define MAIN_MOUSE_Y			0x0C138FE4
#define MAIN_LBUTTON_STATE1		0x0C138EA0	// BYTE left button state of the main (cleared with MAIN_LBUTTON_STATE2 when a
#define MAIN_LBUTTON_STATE2		0x0C138E85	// click forwarded to the main goes to a DLL window, dump 10DBD51D)
#define MAIN_INPUT_OBJECT		0x0080C1A5	// object of the main that keeps the mouse position (its WndProc uses it too)
#define MAIN_INPUT_SET_MOUSE	0x00FBDE7E	// thiscall (x, y) 640 x 480 -> +0x2E0 / +0x2E4
#define MAIN_INPUT_SET_MOUSE_RAW	0x00FBDE17	// thiscall (x, y) window pixels -> +0x2E8 / +0x2EC

#define WINDOWPROC_EARTH_QUAKE		15.0f	// dump 10DBCB81 / 10DBCB9A: -15 / +15 every 50 ms
#define WINDOWPROC_EARTH_QUAKE_STEP	100		// dump 10DBCBB2: ms of one -15 / +15 cycle

#define WM_LAUNCHER_PROXY_WINDOW	0x500	// launcher -> client: wParam = HWND of the launcher
#define WM_LAUNCHER_PROXY_READY		0x501	// launcher -> client: the proxy listens
#define WM_LAUNCHER_PROXY_START		0x502	// client -> launcher (SendMessageA, CReconnectSystem::Connect)

#define LAUNCHER_CODE_XOR			0x22894375	// dump 10DBC867: wYear * wMonth * wDay ^ code = argv[1] of the launcher
#define RUNNER_CODE					"mnrn3r"	// dump 10E8F088: argv[1] of the runner
#define WINDOWPROC_TITLE_SIZE		256		// dump 10DBCE1F: title with the character (wchar_t)
#define WINDOWPROC_FPS_TITLE_SIZE	300		// dump 10DBCD85: title with the FPS (wchar_t)

class CWindowProc
{
public:
	CWindowProc();			// dump 10DBB940
	virtual ~CWindowProc();	// dump 10DBBA70

	void Init();			// dump 10DBBD10
	void UpdateTitle(int iLevel, int iMasterLevel, int iReset, int iUnused, bool bCharacter);	// dump 10DBCDC0
	void UpdateFps();		// dump 10DBCBE0

	HWND GetWindow() { return this->m_hWnd; }
	void SetExitConfirm(bool bExitConfirm) { this->m_bExitConfirm = bExitConfirm; }	// dump 10D80200 (ServerInfo loader: ExitWindowEnable), 10D79D50 / 10D7A340 (= false)
	void SetEarthQuakeTime(DWORD dwTime) { InterlockedExchange((volatile LONG*)&this->m_dwEarthQuakeTime, dwTime); }	// dump 10D7A560 (FA:B1)
	bool IsLauncherProxy() { return this->m_bLauncherProxy; }
	HWND GetLauncherWindow() { return this->m_hLauncherWindow; }
	bool IsLauncherProxyReady() { return this->m_bLauncherProxyReady; }

	static HWND __cdecl CreateMainWindow(HINSTANCE hInstance);								// dump 10DBD920
	static LRESULT WINAPI WndProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam);		// dump 10DBD110
	static void __cdecl SceneHook();														// dump 10DBBFE0

private:
	bool CheckLauncher();	// dump 10DBC830: true = start the launcher and exit
	bool CheckRunner();		// dump 10DBCA20: true = start the runner and exit
	bool IsDashboardRunning();	// dump 10DBBE20
	void StartDashboard();		// dump 10DBC0A0
	void ThreadProc();		// dump 10DBCB40

	static char** GetCommandLineArgs(int* lpArgc);	// dump 10DB9CB0 (CommandLineToArgvW converted to ANSI)

	WNDPROC m_lpMainWndProc;			// +0x08 (10FE4D60) WndProc of the main
	HINSTANCE m_hInstance;				// +0x0C (10FE4D64)
	HWND m_hWnd;						// +0x10 (10FE4D68) window of the main (the main keeps it at 0x733D180 too)
	bool m_bExitConfirm;				// +0x14 (10FE4D6C) WM_CLOSE asks "Are you sure you want to Exit the game?"
	HWND m_hLauncherWindow;				// +0x18 (10FE4D70) launcher window of WM_LAUNCHER_PROXY_WINDOW
	volatile bool m_bLauncherProxy;		// +0x1C (10FE4D74) the launcher proxy window is known
	volatile bool m_bLauncherProxyReady;	// +0x1D (10FE4D75) WM_LAUNCHER_PROXY_READY received (never cleared)
	HANDLE m_hDashboardProcess;			// +0x20 (0) process of the dashboard started by 10DBC0A0 (closed right after, as the dump)
	DWORD m_dwDashboardProcessId;		// +0x24 (-1) its process id; no other use identified
	std::wstring m_strTitle;			// +0x28 last title (window name or name / level of the character)
	LARGE_INTEGER m_llFrequency;		// +0x40 QueryPerformanceFrequency
	LARGE_INTEGER m_llFpsStart;			// +0x48 start of the FPS period
	int m_iFpsFrames;					// +0x50 frames of the period
	LARGE_INTEGER m_llFpsLast;			// +0x58 counter of the last frame, 0 before the first
	LARGE_INTEGER m_llFpsMaxFrame;		// +0x60 longest frame of the period
	volatile DWORD m_dwEarthQuakeTime;	// +0x68 (10FE4DC0) ms of earthquake left, set by FA:B1
	void* m_lpThread;					// +0x6C std::thread of ThreadProc
	volatile LONG m_bStop;				// +0x70 stops the thread (dump: std::atomic<bool>)
};

extern CWindowProc gWindowProc;	// dump 10FE4D58

#endif
