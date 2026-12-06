//////////////////////////////////////////////////////////////////////
// WindowProc.cpp
#include "stdafx.h"
#include "WindowProc.h"
#include "Engine.h"
#include "ShadowRenderer.h"
#include "MeshBuffer.h"
#include "HookManager.h"
#include "ReconnectSystem.h"
#include "ServerInfo.h"
#include "Config.h"
#include "Language.h"
#include "DiscordRPC.h"
#include "CharacterInfo.h"
#include "AntiHack.h"
#include "RankBar.h"
#include "MainPatch.h"
#include "NewUIManager.h"
#include "MapFog.h"
#include "MapEffects.h"
#include "Controller.h"
#include "CameraNew.h"
#include "LuaManager.h"
#include "LuaConsole.h"
#include <thread>
#include <chrono>

CWindowProc gWindowProc;

static DWORD g_dwFrameCall = MAIN_FRAME_CALL;

// S22 IGC_dump.dll sub_10DBBF80, post-main update order.
static void FrameTick()
{
	gCharacterInfo.FrameTick();	// dump 10D1B4D0
	gLuaManager.FrameTick(*(int*)MAIN_SCENE);	// S22 IGC_dump.dll sub_10DBBF80 -> sub_10D4A9B0
	gCameraNew.FrameTick();		// dump 10D194D0 (10EEB438, call 10DBBFAA)
	gRankBar.FrameTick();		// dump 10D718E0 (10FB1050)
	gReconnectSystem.Tick();	// dump 10D7ECA0
	gShadowRenderer.FrameTick();	// S22 IGC_dump.dll sub_10D81A00.
	gMeshBuffer.FrameTick();	// S22 IGC_dump.dll sub_10D855E0.
}

// S22 IGC_dump.dll sub_10DBBF80 -> sub_10D82430, before the main frame.
static void FramePrepare()
{
	gEngine.Initialize();
}

// dump 10DBBF80: replaces the call of 0x148B092 in the main loop; the main function keeps its register arguments
static void __declspec(naked) FrameHook()
{
	__asm
	{
		PUSHFD;
		PUSHAD;
		CALL FramePrepare;
		POPAD;
		POPFD;
		CALL DWORD PTR DS:[g_dwFrameCall];
		JMP FrameTick;
	}
}

// dump 10DBB940
CWindowProc::CWindowProc()
{
	this->m_lpMainWndProc = (WNDPROC)MAIN_WNDPROC;
	this->m_hInstance = NULL;
	this->m_hWnd = NULL;
	this->m_bExitConfirm = false;
	this->m_hLauncherWindow = NULL;
	this->m_bLauncherProxy = false;
	this->m_bLauncherProxyReady = false;
	this->m_hDashboardProcess = NULL;
	this->m_dwDashboardProcessId = (DWORD)-1;

	QueryPerformanceFrequency(&this->m_llFrequency);

	this->m_llFpsStart.QuadPart = 0;
	this->m_iFpsFrames = 0;
	this->m_llFpsLast.QuadPart = 0;
	this->m_llFpsMaxFrame.QuadPart = 0;
	this->m_dwEarthQuakeTime = 0;
	this->m_lpThread = NULL;
	this->m_bStop = 0;
}

// dump 10DBBA70: stops and joins the earthquake thread
CWindowProc::~CWindowProc()
{
	if (this->m_lpThread != NULL)
	{
		InterlockedExchange(&this->m_bStop, 1);

		std::thread* lpThread = (std::thread*)this->m_lpThread;

		lpThread->join();

		delete lpThread;

		this->m_lpThread = NULL;
	}
}

// dump 10DBBD10
void CWindowProc::Init()
{
	SetOp(MAIN_CREATE_WINDOW_HOOK, ASM_CALL, (DWORD)&CWindowProc::CreateMainWindow);
	ChangeAddress(MAIN_WNDPROC_IMM, (DWORD)&CWindowProc::WndProc);
	SetOp(MAIN_SCENE_HOOK, ASM_CALL, (DWORD)&CWindowProc::SceneHook);
	SetOp(MAIN_FRAME_HOOK, ASM_CALL, (DWORD)&FrameHook);

	InterlockedExchange(&this->m_bStop, 0);

	this->m_lpThread = new std::thread(&CWindowProc::ThreadProc, this);
}

// dump 10DBCB40: earthquake of FA:B1, -15 / +15 on the EarthQuake of the main every 50 ms
void CWindowProc::ThreadProc()
{
	while (InterlockedCompareExchange(&this->m_bStop, 0, 0) == 0)
	{
		while (InterlockedCompareExchange(&this->m_bStop, 0, 0) == 0 && InterlockedCompareExchange((volatile LONG*)&this->m_dwEarthQuakeTime, 0, 0) != 0)
		{
			SetFloat(MAIN_EARTH_QUAKE, -WINDOWPROC_EARTH_QUAKE);
			Sleep(50);

			if (InterlockedCompareExchange(&this->m_bStop, 0, 0) != 0)
			{
				break;
			}

			SetFloat(MAIN_EARTH_QUAKE, WINDOWPROC_EARTH_QUAKE);
			Sleep(50);

			DWORD dwRemaining = (DWORD)InterlockedCompareExchange((volatile LONG*)&this->m_dwEarthQuakeTime, 0, 0);
			DWORD dwNext = (dwRemaining > WINDOWPROC_EARTH_QUAKE_STEP) ? dwRemaining - WINDOWPROC_EARTH_QUAKE_STEP : 0;

			InterlockedCompareExchange((volatile LONG*)&this->m_dwEarthQuakeTime, (LONG)dwNext, (LONG)dwRemaining);
		}

		std::this_thread::sleep_for(std::chrono::milliseconds(1));
	}
}

// dump 10DB9CB0: argv of GetCommandLineA in one LocalAlloc block (pointers + strings, CP_ACP).
// The SDK checks the Win32 zero-failure result and releases every temporary; callers own the returned block.
char** CWindowProc::GetCommandLineArgs(int* lpArgc)
{
	*lpArgc = 0;

	const char* lpszCommandLine = GetCommandLineA();

	int iWideSize = MultiByteToWideChar(CP_ACP, MB_ERR_INVALID_CHARS, lpszCommandLine, -1, NULL, 0);

	if (iWideSize == 0)
	{
		return NULL;
	}

	wchar_t* lpszWide = (wchar_t*)malloc(iWideSize * sizeof(wchar_t));

	if (lpszWide == NULL)
	{
		return NULL;
	}

	if (MultiByteToWideChar(CP_ACP, MB_ERR_INVALID_CHARS, lpszCommandLine, -1, lpszWide, iWideSize) == 0)
	{
		free(lpszWide);
		return NULL;
	}

	int iArgc = 0;
	wchar_t** lpWideArgs = CommandLineToArgvW(lpszWide, &iArgc);

	free(lpszWide);

	if (lpWideArgs == NULL)
	{
		return NULL;
	}

	int iSize = iArgc * sizeof(char*);

	for (int n = 0; n < iArgc; n++)
	{
		int iArgSize = WideCharToMultiByte(CP_ACP, 0, lpWideArgs[n], -1, NULL, 0, NULL, NULL);

		if (iArgSize == 0)
		{
			LocalFree(lpWideArgs);
			return NULL;
		}

		iSize += iArgSize;
	}

	char** lpArgs = (char**)LocalAlloc(LMEM_FIXED, iSize);

	if (lpArgs == NULL)
	{
		LocalFree(lpWideArgs);
		return NULL;
	}

	char* lpszArg = (char*)(lpArgs + iArgc);
	int iLeft = iSize - iArgc * sizeof(char*);

	for (int n = 0; n < iArgc; n++)
	{
		int iArgSize = WideCharToMultiByte(CP_ACP, 0, lpWideArgs[n], -1, lpszArg, iLeft, NULL, NULL);

		if (iArgSize == 0)
		{
			LocalFree(lpArgs);
			LocalFree(lpWideArgs);
			return NULL;
		}

		lpArgs[n] = lpszArg;
		lpszArg += iArgSize;
		iLeft -= iArgSize;
	}

	LocalFree(lpWideArgs);

	*lpArgc = iArgc;
	return lpArgs;
}

// dump 10DBC830: main.exe <code> [account password server]; code = wYear * wMonth * wDay ^ 0x22894375 of today
bool CWindowProc::CheckLauncher()
{
	SYSTEMTIME SystemTime;

	GetLocalTime(&SystemTime);

	int iCode = (SystemTime.wYear * SystemTime.wMonth * SystemTime.wDay) ^ LAUNCHER_CODE_XOR;

	int iArgc = 0;
	char** lpArgs = this->GetCommandLineArgs(&iArgc);

	if (iArgc < 2)
	{
		LocalFree(lpArgs);
		WinExec(g_ServerInfo.GetLauncherFile().c_str(), SW_SHOW);
		return true;
	}

	bool bNumber = true;
	int iLength = strlen(lpArgs[1]);

	for (int n = 0; n < iLength; n++)
	{
		if (lpArgs[1][n] < '0' || lpArgs[1][n] > '9')
		{
			bNumber = false;
		}
	}

	int iValue = (bNumber != false) ? atoi(lpArgs[1]) : 0;

	if (iCode != iValue)
	{
		LocalFree(lpArgs);
		WinExec(g_ServerInfo.GetLauncherFile().c_str(), SW_SHOW);
		return true;
	}

	if (iArgc == 5)
	{
		gReconnectSystem.SetAutoLogin(lpArgs[2], lpArgs[3], atoi(lpArgs[4]));	// dump 10DBC9B2..10DBC9F4
	}

	LocalFree(lpArgs);
	return false;
}

// dump 10DBCA20: main.exe mnrn3r [account password server]
bool CWindowProc::CheckRunner()
{
	int iArgc = 0;
	char** lpArgs = this->GetCommandLineArgs(&iArgc);

	if (iArgc < 2 || strcmp(lpArgs[1], RUNNER_CODE) != 0)
	{
		LocalFree(lpArgs);
		WinExec(g_ServerInfo.GetRunnerFile().c_str(), SW_SHOW);
		return true;
	}

	if (iArgc == 5)
	{
		gReconnectSystem.SetAutoLogin(lpArgs[2], lpArgs[3], atoi(lpArgs[4]));	// dump 10DBCA73..10DBCAB1
	}

	LocalFree(lpArgs);
	return false;
}

// dump 10DBBE20: a process whose image name (K32GetProcessImageFileNameA, device path) contains the dashboard ExeName
bool CWindowProc::IsDashboardRunning()
{
	DWORD dwProcesses[1024];
	DWORD dwSize = 0;

	if (K32EnumProcesses(dwProcesses, sizeof(dwProcesses), &dwSize) == FALSE)
	{
		return false;
	}

	std::string strExeName = g_ServerInfo.GetDashboardExeName();

	for (DWORD n = 0; n < dwSize / sizeof(DWORD); n++)
	{
		if (dwProcesses[n] == 0)
		{
			continue;
		}

		HANDLE hProcess = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, dwProcesses[n]);

		if (hProcess == NULL)
		{
			continue;
		}

		char szImageName[MAX_PATH];

		memset(szImageName, 0, sizeof(szImageName));

		if (K32GetProcessImageFileNameA(hProcess, szImageName, MAX_PATH) != 0 && strExeName.empty() == false && strstr(szImageName, strExeName.c_str()) != NULL)
		{
			CloseHandle(hProcess);
			return true;
		}

		CloseHandle(hProcess);
	}

	return false;
}

// dump 10DBC0A0: CreateProcessA of <current directory>\<Path>\<ExeName>, doubled backslashes collapsed by std::regex_replace
// (pattern 10E8F09C "\\\\", replacement 10E8F098 "\"). The current directory is std::filesystem::current_path() in the dump
// (__std_fs_get_current_path 10DBFC41 = GetCurrentDirectoryW) converted with the ANSI code page (10D47D40); the project
// builds as C++14, so the same calls are made directly. The regex_replace is done with the equivalent left to right
// non-overlapping replace (<regex> here would break the test build of the unit). The SDK supplies the required cb size.
void CWindowProc::StartDashboard()
{
	if (this->IsDashboardRunning() == true)
	{
		return;
	}

	STARTUPINFOA si;
	PROCESS_INFORMATION pi;

	memset(&si, 0, sizeof(si));
	memset(&pi, 0, sizeof(pi));
	si.cb = sizeof(si);

	std::wstring strWideDirectory(MAX_PATH, L'\0');

	DWORD dwLength = GetCurrentDirectoryW((DWORD)strWideDirectory.size(), &strWideDirectory[0]);

	if (dwLength > strWideDirectory.size())
	{
		strWideDirectory.resize(dwLength);

		dwLength = GetCurrentDirectoryW((DWORD)strWideDirectory.size(), &strWideDirectory[0]);
	}

	strWideDirectory.resize(dwLength);

	std::string strDirectory;

	int iSize = WideCharToMultiByte(CP_ACP, 0, strWideDirectory.c_str(), (int)strWideDirectory.size(), NULL, 0, NULL, NULL);

	if (iSize > 0)
	{
		strDirectory.resize(iSize);

		WideCharToMultiByte(CP_ACP, 0, strWideDirectory.c_str(), (int)strWideDirectory.size(), &strDirectory[0], iSize, NULL, NULL);
	}

	std::string strPath = strDirectory + "\\" + g_ServerInfo.GetDashboardPath() + "\\" + g_ServerInfo.GetDashboardExeName();

	for (size_t iPos = strPath.find("\\\\"); iPos != std::string::npos; iPos = strPath.find("\\\\", iPos + 1))
	{
		strPath.replace(iPos, 2, "\\");
	}

	if (CreateProcessA(strPath.c_str(), NULL, NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi) != FALSE)
	{
		this->m_hDashboardProcess = pi.hProcess;
		this->m_dwDashboardProcessId = pi.dwProcessId;

		CloseHandle(pi.hProcess);
		CloseHandle(pi.hThread);
	}
}

// dump 10DBD920: replaces the call of the window creation 0xFBBD12 in WinMain
HWND __cdecl CWindowProc::CreateMainWindow(HINSTANCE hInstance)
{
	gWindowProc.m_hInstance = hInstance;

	if ((g_ServerInfo.GetLauncher() == true && gWindowProc.CheckLauncher() == true) || (g_ServerInfo.GetRunner() == true && gWindowProc.CheckRunner() == true))
	{
		ExitProcess(0);	// the import of the dump is resolved (11027EA5, the same as 10E832C4)
	}

	if (g_ServerInfo.GetDashboardRun() == true)
	{
		gWindowProc.StartDashboard();	// dump 10DBD96F
	}

	gWindowProc.m_hWnd = ((HWND(__cdecl*)(HINSTANCE))MAIN_CREATE_WINDOW)(hInstance);

	gController.Init(gWindowProc.m_hInstance);	// dump 10DBD98F (10EFB6F0)

	return gWindowProc.m_hWnd;
}

// dump 10DBC030: mouse of the click given to the input object of the main (640 x 480 and window pixels)
static void SetMainMousePos(LPARAM lParam)
{
	int iX = (short)LOWORD(lParam);
	int iY = (short)HIWORD(lParam);

	int iMainX = (int)((float)iX / *(float*)(MAIN_SCREEN_SCALE_X));
	int iMainY = (int)((float)iY / *(float*)(MAIN_SCREEN_SCALE_Y));

	void* lpInput = ((void* (__cdecl*)())MAIN_INPUT_OBJECT)();

	if (lpInput != NULL)
	{
		((void(__thiscall*)(void*, int, int))MAIN_INPUT_SET_MOUSE)(lpInput, iMainX, iMainY);
		((void(__thiscall*)(void*, int, int))MAIN_INPUT_SET_MOUSE_RAW)(lpInput, iX, iY);
	}
}

// local part of 10DBD110: the main has released the mouse button (capture of the main ended)
static void EndMainCapture()
{
	if (gNewUIManager.m_bMainCapture == true)
	{
		gNewUIManager.m_ullReleaseTime = GetTickCount64();
	}

	gNewUIManager.m_bMainCapture = false;
}

// dump 10DBD110
LRESULT WINAPI CWindowProc::WndProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
	switch (uMsg)
	{
		case WM_CREATE:
		{
			SendMessageW(hWnd, WM_SETTEXT, 0, (LPARAM)g_ServerInfo.GetGameWindowTitle());
		}
		break;

		case WM_DESTROY:
		{
			gLuaConsole.Shutdown();	// Local lifecycle outside DLL loader lock.
		}
		break;

		case WM_CLOSE:
		{
			if (gWindowProc.m_bExitConfirm == true)
			{
				std::wstring strText = gLanguage.GetTextW(LANGUAGE_GAME_WINDOW, 4, L"Are you sure you want to Exit the game?");
				std::wstring strCaption = gLanguage.GetTextW(LANGUAGE_GAME_WINDOW, 5, L"Mu Client");

				if (MessageBoxW(hWnd, strText.c_str(), strCaption.c_str(), MB_OKCANCEL) == IDOK)
				{
					ExitProcess(0);
				}

				return 0;
			}
		}
		break;

		case WM_LBUTTONDOWN:
		case WM_LBUTTONDBLCLK:
		{
			// dump 10DBD461: the clicks are dropped while the reconnection runs
			if (gReconnectSystem.IsReconnecting() == true)
			{
				return 1;
			}

			// a top most window first, then the UI of the main when it has the focus, else the windows of the DLL
			if (gNewUIManager.IsMouseInTopMost() == true && gNewUIManager.UpdateMouseEvent(WM_LBUTTONDOWN, wParam, lParam) == true)
			{
				EndMainCapture();
				SetCapture(hWnd);
				return 1;
			}

			if (gNewUIManager.m_bMainUIFocus == true)
			{
				g_bMainUIForward = gNewUIManager.IsMouseInWindow();

				*(BYTE*)MAIN_UI_MOUSE_FLAG = 0;

				SetMainMousePos(lParam);

				LRESULT lResult = gWindowProc.m_lpMainWndProc(hWnd, uMsg, wParam, lParam);

				g_bMainUIForward = false;
				gNewUIManager.m_bMainCapture = true;

				if (*(BYTE*)MAIN_UI_MOUSE_FLAG == 0 && gNewUIManager.IsMouseInWindow() == true)
				{
					EndMainCapture();

					*(BYTE*)MAIN_LBUTTON_STATE1 = 0;
					*(BYTE*)MAIN_LBUTTON_STATE2 = 0;

					gNewUIManager.m_bMainUIFocus = false;

					if (gNewUIManager.UpdateMouseEvent(WM_LBUTTONDOWN, wParam, lParam) == true)
					{
						SetCapture(hWnd);
						return lResult;
					}

					gNewUIManager.m_bMouseDown = true;
				}

				return lResult;
			}

			if (gNewUIManager.UpdateMouseEvent(WM_LBUTTONDOWN, wParam, lParam) == true)
			{
				EndMainCapture();
				SetCapture(hWnd);
				return 1;
			}

			gNewUIManager.m_bMainCapture = true;

			*(BYTE*)MAIN_UI_MOUSE_FLAG = 0;

			SetMainMousePos(lParam);

			LRESULT lResult = gWindowProc.m_lpMainWndProc(hWnd, uMsg, wParam, lParam);

			if (*(BYTE*)MAIN_UI_MOUSE_FLAG != 0 || CNewUIManager::IsMainMouseUsed() == true)
			{
				gNewUIManager.m_bMainUIFocus = true;
			}

			return lResult;
		}

		case WM_LAUNCHER_PROXY_WINDOW:
		{
			gWindowProc.m_bLauncherProxy = true;
			gWindowProc.m_hLauncherWindow = (HWND)wParam;
		}
		break;

		case WM_MOUSEMOVE:
		{
			// dump 10DBD22E: mouse of the main 640 x 480 scale (0x7330200 / 0x7330204) in CCharacterInfo
			int iX = (int)((float)(short)LOWORD(lParam) / *(float*)(MAIN_SCREEN_SCALE_X));
			int iY = (int)((float)(short)HIWORD(lParam) / *(float*)(MAIN_SCREEN_SCALE_Y));

			gCharacterInfo.m_iMouseX = (iX < 0) ? 0 : ((iX > 640) ? 640 : iX);
			gCharacterInfo.m_iMouseY = (iY < 0) ? 0 : ((iY > 480) ? 480 : iY);

			if (gNewUIManager.UpdateMouseEvent(WM_MOUSEMOVE, wParam, lParam) == true && gNewUIManager.m_bMainCapture == false && gNewUIManager.IsReleaseDelay() == false)
			{
				return 1;
			}

			if (gNewUIManager.IsMouseInTopMost() == true && gNewUIManager.m_bMainCapture == false && gNewUIManager.IsReleaseDelay() == false)
			{
				*(int*)MAIN_MOUSE_X = gCharacterInfo.m_iMouseX;
				*(int*)MAIN_MOUSE_Y = gCharacterInfo.m_iMouseY;
				return 1;
			}

			if (gNewUIManager.IsMouseInWindow() == false || gNewUIManager.m_bMainCapture == true || gNewUIManager.IsReleaseDelay() == true)
			{
				break;
			}

			if (gNewUIManager.m_bMainUIFocus == true)
			{
				// the UI of the main gets the move far away (MainUIProcHook)
				g_bMainUIForward = true;

				LRESULT lResult = gWindowProc.m_lpMainWndProc(hWnd, WM_MOUSEMOVE, wParam, lParam);

				g_bMainUIForward = false;
				return lResult;
			}

			*(int*)MAIN_MOUSE_X = gCharacterInfo.m_iMouseX;
			*(int*)MAIN_MOUSE_Y = gCharacterInfo.m_iMouseY;
			return 1;
		}

		case WM_LBUTTONUP:
		case WM_MOUSEWHEEL:
		{
			if (uMsg == WM_MOUSEWHEEL)
			{
				gLuaManager.AddMouseWheel(wParam);	// dump 10D593A0
			}

			if (gNewUIManager.UpdateMouseEvent(uMsg, wParam, lParam) == true)
			{
				if (uMsg == WM_LBUTTONUP)
				{
					EndMainCapture();

					if (GetCapture() == hWnd)
					{
						ReleaseCapture();
					}
				}

				return 1;
			}

			if (uMsg == WM_LBUTTONUP)
			{
				if (gNewUIManager.m_bMainCapture == false && gNewUIManager.IsReleaseDelay() == false)
				{
					break;
				}

				LRESULT lResult = gWindowProc.m_lpMainWndProc(hWnd, WM_LBUTTONUP, wParam, lParam);

				EndMainCapture();
				return lResult;
			}

			if (gNewUIManager.IsMouseInTopMost() == true)
			{
				return 1;
			}

			if (gNewUIManager.m_bMainUIFocus == false && gNewUIManager.IsMouseInWindow() == true)
			{
				return 1;
			}
		}
		break;

		case WM_RBUTTONDOWN:
		case WM_RBUTTONUP:
		case WM_RBUTTONDBLCLK:
		case WM_MBUTTONDOWN:
		case WM_MBUTTONUP:
		{
			// dump 10DBD777
			if (gNewUIManager.IsMouseInTopMost() == true)
			{
				return 1;
			}

			if (gNewUIManager.m_bMainUIFocus == false && gNewUIManager.IsMouseInWindow() == true)
			{
				return 1;
			}
		}
		break;

		case WM_KEYDOWN:
		case WM_KEYUP:
		case WM_CHAR:
		case WM_SYSKEYDOWN:
		case WM_SYSKEYUP:
		case WM_IME_CHAR:
		{
			// dump 10DBD7A4: a field of a window takes the keyboard; Escape closes the front window
			bool bInput = gNewUIManager.IsKeyInputActive();

			if (uMsg == WM_CHAR || uMsg == WM_KEYDOWN || uMsg == WM_IME_CHAR)
			{
				gNewUIManager.UpdateKeyEvent(uMsg, wParam, lParam);
			}

			if (bInput == true)
			{
				return 1;
			}

			if (uMsg == WM_KEYDOWN && wParam == VK_ESCAPE && gNewUIManager.m_bMainUIFocus == false && gNewUIManager.CloseTopWindow() == true)
			{
				return 1;
			}
		}
		break;

		default:
		{
			if (uMsg > WM_LAUNCHER_PROXY_WINDOW)
			{
				// dump 10DBD82B: every message above 0x500 keeps the flag, 0x501 sets it
				gWindowProc.m_bLauncherProxyReady = (uMsg == WM_LAUNCHER_PROXY_READY) ? true : gWindowProc.m_bLauncherProxyReady;
			}
		}
		break;
	}

	return gWindowProc.m_lpMainWndProc(hWnd, uMsg, wParam, lParam);
}

// dump 10DBBFE0: replaces the call of 0x1067C3E in the scene render
void __cdecl CWindowProc::SceneHook()
{
	((void(__cdecl*)())MAIN_SCENE_CALL)();

	gWindowProc.UpdateFps();	// dump 10DBCBE0

	if (*(int*)(MAIN_SCENE) != 6)
	{
		gMapFog.Update();	// dump 10DBBFFF (10F95F28)
	}

	CMainPatch::CheckInterfaceBitmaps();	// dump 10D72590

	if (g_Config.GetOption6B())
	{
		gMapEffects.UpdateSounds();	// sub_10DBBFE0 -> sub_10D29F40.
	}

	gAntiHack.MainProc();	// dump 10D16750
}

// dump 10DBCBE0: [Performance] TitleFps: "<title> - <n> FPS | <avg> ms (max <max> ms)" every 500 ms
void CWindowProc::UpdateFps()
{
	if (g_Config.GetTitleFps() == false || this->m_hWnd == NULL || this->m_strTitle.empty() != false)
	{
		return;
	}

	LARGE_INTEGER llNow;

	QueryPerformanceCounter(&llNow);

	if (this->m_llFpsLast.QuadPart != 0)
	{
		LONGLONG llFrame = llNow.QuadPart - this->m_llFpsLast.QuadPart;

		if (llFrame > this->m_llFpsMaxFrame.QuadPart)
		{
			this->m_llFpsMaxFrame.QuadPart = llFrame;
		}

		this->m_iFpsFrames++;
	}
	else
	{
		this->m_llFpsStart = llNow;
	}

	this->m_llFpsLast = llNow;

	LONGLONG llElapsed = llNow.QuadPart - this->m_llFpsStart.QuadPart;

	if (this->m_iFpsFrames == 0 || llElapsed < (this->m_llFrequency.QuadPart * 500) / 1000)
	{
		return;
	}

	double dFrequency = (double)this->m_llFrequency.QuadPart;
	double dAverage = ((double)llElapsed * 1000.0) / dFrequency / (double)this->m_iFpsFrames;
	double dMax = ((double)this->m_llFpsMaxFrame.QuadPart * 1000.0) / dFrequency;

	this->m_llFpsStart = llNow;
	this->m_llFpsMaxFrame.QuadPart = 0;
	this->m_iFpsFrames = 0;

	wchar_t szTitle[WINDOWPROC_FPS_TITLE_SIZE];

	memset(szTitle, 0, sizeof(szTitle));

	_snwprintf_s(szTitle, WINDOWPROC_FPS_TITLE_SIZE, _TRUNCATE, L"%s - %d FPS | %.1f ms (max %.1f ms)", this->m_strTitle.c_str(), (int)(1000.0 / dAverage + 0.5), dAverage, dMax);

	SendMessageW(this->m_hWnd, WM_SETTEXT, 0, (LPARAM)szTitle);
}

// dump 10DBCDC0: window title, with the character (name of the last B7:15) when bCharacter is set
void CWindowProc::UpdateTitle(int iLevel, int iMasterLevel, int iReset, int iUnused, bool bCharacter)
{
	if (bCharacter == false)
	{
		gDiscordRPC.SetMenu();

		this->m_strTitle = g_ServerInfo.GetGameWindowTitle();

		SendMessageW(this->m_hWnd, WM_SETTEXT, 0, (LPARAM)this->m_strTitle.c_str());
		return;
	}

	wchar_t szTitle[WINDOWPROC_TITLE_SIZE];
	char szName[11];
	wchar_t szWideName[11];

	memset(szTitle, 0, sizeof(szTitle));
	memset(szName, 0, sizeof(szName));
	memset(szWideName, 0, sizeof(szWideName));

	memcpy(szName, gReconnectSystem.GetCharacterName(), 10);

	MultiByteToWideChar(g_Config.GetCodePage(), 0, szName, -1, szWideName, 11);

	gDiscordRPC.SetCharacter(szWideName, iLevel, iMasterLevel, iReset);

	if (iReset > 0)
	{
		std::wstring strFormat = gLanguage.GetTextW(LANGUAGE_GAME_WINDOW, 2);	// "%s - Name: [%s] Level: [%d] Master Level: [%d] Resets: [%d]"

		_snwprintf_s(szTitle, WINDOWPROC_TITLE_SIZE, _TRUNCATE, strFormat.c_str(), g_ServerInfo.GetGameWindowTitle(), szWideName, iLevel, iMasterLevel, iReset);
	}
	else
	{
		std::wstring strFormat = gLanguage.GetTextW(LANGUAGE_GAME_WINDOW, 3);	// "%s - Name: [%s] Level: [%d] Master Level: [%d]"

		_snwprintf_s(szTitle, WINDOWPROC_TITLE_SIZE, _TRUNCATE, strFormat.c_str(), g_ServerInfo.GetGameWindowTitle(), szWideName, iLevel, iMasterLevel);
	}

	this->m_strTitle = szTitle;

	SendMessageW(this->m_hWnd, WM_SETTEXT, 0, (LPARAM)szTitle);
}
