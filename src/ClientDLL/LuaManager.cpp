#include "stdafx.h"
#include "LuaManager.h"
#include "RankBar.h"
#include "WindowProc.h"
#include "Config.h"
#include "UIRender.h"
#include "LuaConsole.h"
#include <algorithm>
#include <cctype>

LuaManager gLuaManager;

// Local lifecycle integration for the original LuaManager owner 10F9B2E8.
// No DLL binary layout is exposed: ownership stays in this source project.
LuaManager::LuaManager()
{
	this->m_iScene = -1;
	this->m_bInGame = false;
	this->m_bExpLoaded = false;
	this->m_bExpRequested = false;
	this->m_bUIBaseReady = false;
	this->m_bUIConfigKnown = false;
	this->m_bUIRequested = false;
	this->m_bUIDevMode = false;

	memset(this->m_UIScriptKey, 0, sizeof(this->m_UIScriptKey));

	InitializeCriticalSection(&this->m_Lock);
}

// Local lifecycle integration: release the state before the owner's lock.
LuaManager::~LuaManager()
{
	this->m_Input.Reset();
	this->m_UI.Reset(false);
	this->m_Event.Reset();
	this->m_Net.Reset();
	this->m_Lua.Close();

	DeleteCriticalSection(&this->m_Lock);
}

// Local initialization of the native sub_10D323E0 -> sub_10D4A060 EXP
// consumer. Native path 10E8764C is .\Data\Custom\Scripts\ExpToolTip;
// its existing .lsc uses the common key. This entry runs when the server
// enables ExpToolTipMod, without pretending UI/Game bindings are complete.
bool LuaManager::InitializeExp()
{
	EnterCriticalSection(&this->m_Lock);

	this->m_bExpRequested = true;

	if (this->m_bExpLoaded == false && this->m_Lua.Initialize())
	{
		this->m_bExpLoaded = this->m_Lua.LoadFile(".\\Data\\Custom\\Scripts\\ExpToolTip.lsc");
	}

	bool bResult = this->m_bExpLoaded;

	LeaveCriticalSection(&this->m_Lock);
	return bResult;
}

// S22 IGC_dump.dll sub_10D4A060: forward the caller's signature and va_list
// to the owned state (native MULua sub_10D6D880), false when unavailable.
// The local lock serializes this SDK state with the config-time load.
bool LuaManager::Generic_Call(const char* lpszFunction, const char* lpszSignature, ...)
{
	va_list lpArgs;

	va_start(lpArgs, lpszSignature);
	EnterCriticalSection(&this->m_Lock);

	bool bResult = this->m_Lua.Generic_CallV(lpszFunction, lpszSignature, lpArgs);

	LeaveCriticalSection(&this->m_Lock);
	va_end(lpArgs);
	return bResult;
}

// S22 IGC_dump.dll sub_10D4A140/10D4AA90 initializes the VM and base paths;
// sub_10D4A0B0 installs the UI key, loads Windows and dispatches "load".
// Local config locking serializes that lifecycle. Dev reload10D4AD40 resets
// images before detaching UI/unrefing callbacks and closing the previous VM.
bool LuaManager::InitializeUIBase(bool bEnabled, const BYTE* lpKey, bool bDevMode, bool bReload)
{
	if (bEnabled && bDevMode)
	{
		gLuaConsole.Start();	// sub_10D4A140 -> sub_10D30680.
	}

	EnterCriticalSection(&this->m_Lock);

	if (bReload == false && this->m_bUIConfigKnown && this->m_bUIRequested == bEnabled && this->m_bUIDevMode == bDevMode && (bEnabled == false || memcmp(this->m_UIScriptKey, lpKey, sizeof(this->m_UIScriptKey)) == 0) && (bEnabled == false || this->m_bUIBaseReady))
	{
		bool bResult = bEnabled == false || this->m_bUIBaseReady;

		LeaveCriticalSection(&this->m_Lock);
		return bResult;
	}

	if (bReload && bDevMode)
	{
		CUIRender::ResetLuaImages();
		CUIRender::ResetWorldImages();
	}

	this->m_Input.Reset();
	this->m_UI.Reset();
	this->m_Event.Reset();
	this->m_Net.Reset();
	this->m_Lua.Close();
	this->m_iScene = -1;
	this->m_bInGame = false;
	this->m_Lua.SetScriptKey(NULL, NULL);
	this->m_Lua.SetDevMode(false);
	this->m_bExpLoaded = false;
	this->m_bUIBaseReady = false;
	this->m_bUIConfigKnown = true;
	this->m_bUIRequested = bEnabled;
	this->m_bUIDevMode = bDevMode;

	if (bEnabled)
	{
		if (lpKey != this->m_UIScriptKey)
		{
			memcpy(this->m_UIScriptKey, lpKey, sizeof(this->m_UIScriptKey));
		}
	}
	else
	{
		memset(this->m_UIScriptKey, 0, sizeof(this->m_UIScriptKey));
	}

	if ((bEnabled || this->m_bExpRequested) && this->m_Lua.Initialize())
	{
		this->m_Lua.SetDevMode(bDevMode);

		if (bEnabled || this->m_bExpRequested)
		{
			this->m_bExpLoaded = this->m_Lua.LoadScript(".\\Data\\Custom\\Scripts\\ExpToolTip", false) == MULUA_MODULE_LOADED;
		}

		if (bEnabled)
		{
			this->m_Lua.AddSearchPath(".\\Data\\Custom\\Scripts");
			this->m_Lua.AddSearchPath(".\\Data\\Custom\\Scripts\\UI");
			this->m_Lua.SetScriptKey(lpKey, "usc");
			this->m_Lua.SetDevMode(bDevMode);
			this->m_Net.Initialize(this->m_Lua.GetLua());
			this->m_Event.Initialize(this->m_Lua.GetLua());
			this->m_Input.SetKeyboardCaptureQuery([this]()
			{
				return this->m_UI.IsKeyboardCaptured();
			});
			this->m_Input.Initialize(this->m_Lua.GetLua());
			this->m_UI.Initialize(this->m_Lua.GetLua());
			this->m_bUIBaseReady = true;
			this->LoadWindows();
			this->m_Event.Dispatch("load");
		}
	}

	bool bResult = bEnabled == false || this->m_bUIBaseReady;

	LeaveCriticalSection(&this->m_Lock);
	return bResult;
}

// S22 IGC_dump.dll sub_10D4A350: immediate regular files of UI\Windows,
// lowercase extension .usc or dev .lua; deduplicate base paths, sort and
// execute each through keyed sub_10D6EE00. Modules in child directories are
// loaded by those scripts' require calls. Win32 enumeration replaces the
// original filesystem iterator without a new resource root or C++ ABI layout.
void LuaManager::LoadWindows()
{
	WIN32_FIND_DATAW Info{};
	HANDLE hFind = FindFirstFileW(L".\\Data\\Custom\\Scripts\\UI\\Windows\\*", &Info);

	if (hFind == INVALID_HANDLE_VALUE)
	{
		return;
	}

	std::vector<std::string> vtPaths;

	do
	{
		if ((Info.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0)
		{
			continue;
		}

		int iSize = WideCharToMultiByte(g_Config.GetCodePage(), 0, Info.cFileName, -1, NULL, 0, NULL, NULL);

		if (iSize <= 0)
		{
			continue;
		}

		std::vector<char> vtName(iSize);

		if (WideCharToMultiByte(g_Config.GetCodePage(), 0, Info.cFileName, -1, vtName.data(), iSize, NULL, NULL) <= 0)
		{
			continue;
		}

		std::string strName = vtName.data();
		size_t iDot = strName.rfind('.');

		if (iDot == std::string::npos || iDot == 0)
		{
			continue;
		}

		std::string strExtension = strName.substr(iDot);

		for (size_t i = 0; i < strExtension.size(); i++)
		{
			strExtension[i] = static_cast<char>(std::tolower(static_cast<unsigned char>(strExtension[i])));
		}

		if (strExtension != ".usc" && (this->m_bUIDevMode == false || strExtension != ".lua"))
		{
			continue;
		}

		std::string strBase = ".\\Data\\Custom\\Scripts\\UI\\Windows\\" + strName.substr(0, iDot);

		if (std::find(vtPaths.begin(), vtPaths.end(), strBase) == vtPaths.end())
		{
			vtPaths.push_back(strBase);
		}
	}
	while (FindNextFileW(hFind, &Info));

	FindClose(hFind);
	std::sort(vtPaths.begin(), vtPaths.end());

	for (size_t i = 0; i < vtPaths.size(); i++)
	{
		this->m_Lua.LoadScript(vtPaths[i], true);
	}
}

// S22 IGC_dump.dll sub_10D6B060 / sub_10D6B1B0 via protocol pre-core.
// The receive thread does not enter Lua or hold its owner lock.
void LuaManager::QueueNetPacket(const BYTE* lpMsg, int iSize)
{
	this->m_Net.QueuePacket(lpMsg, iSize);
}

// S22 IGC_dump.dll sub_10D4A9B0, normal update branch: Net, scene change,
// ingame-on-entry, update, then GCSTEP. Initial scene -1/ingame0 is native
// sub_10D49010. Poll input before Net/events, as in the original.
// Window add/remove prepass precedes input. Dev F9 reload replaces the normal
// Net/events/GC portion of this frame, as the original tailcall10D4AA0D.
void LuaManager::FrameTick(int iScene)
{
	EnterCriticalSection(&this->m_Lock);

	if (this->m_bUIBaseReady)
	{
		this->m_UI.ProcessPending();
		this->m_Input.FrameTick(gWindowProc.GetWindow());
		this->m_UI.ProcessGameWindowHooks();

		if (this->m_bUIDevMode && this->m_Input.IsKeyPressed(VK_F9))
		{
			this->InitializeUIBase(this->m_bUIRequested, this->m_UIScriptKey, this->m_bUIDevMode, true);

			LeaveCriticalSection(&this->m_Lock);
			return;
		}

		this->m_Net.Process();

		iScene = *(int*)MAIN_SCENE;

		if (this->m_iScene != iScene)
		{
			this->m_Event.DispatchScene(this->m_iScene, iScene);

			if (iScene == MAIN_SCENE_MAIN)
			{
				if (this->m_bInGame == false)
				{
					this->m_bInGame = true;
					this->m_Event.Dispatch("ingame");
				}
			}
			else
			{
				this->m_bInGame = false;
			}

			this->m_iScene = iScene;
		}

		this->m_Event.Dispatch("update");
		lua_gc(this->m_Lua.GetLua(), LUA_GCSTEP, 0);
	}

	LeaveCriticalSection(&this->m_Lock);
}

// S22 IGC_dump.dll sub_10D593A0 via WndProc WM_MOUSEWHEEL.
// GUI message and frame processing use the existing main-thread input owner.
void LuaManager::AddMouseWheel(WPARAM wParam)
{
	this->m_Input.AddMouseWheel(wParam);
}

// Local owner access to native input snapshot sub_10D5A660.
int LuaManager::GetInputWheel() const
{
	return this->m_Input.GetWheelDelta();
}

// Local owner access to native wheel consumption sub_10D59030.
void LuaManager::ConsumeInputWheel()
{
	this->m_Input.ConsumeWheel();
}

// S22 IGC_dump.dll sub_10D794F0: immediate C1FA31 open verdict on the
// existing protocol/UI thread, distinct from Net C2FA31 payload dispatch.
void LuaManager::WindowOpenRecv(const BYTE* lpMsg, int iSize)
{
	if (iSize < static_cast<int>(sizeof(PMSG_LUA_WINDOW_OPEN_RECV)))
	{
		return;
	}

	EnterCriticalSection(&this->m_Lock);

	this->m_UI.ApplyOpenResult(reinterpret_cast<const PMSG_LUA_WINDOW_OPEN_RECV*>(lpMsg));

	LeaveCriticalSection(&this->m_Lock);
}

// S22 IGC_dump.dll sub_10D592A0 via the existing CUIItemRender hook. Local
// serialization shares the UI VM/config lock; rendering stays on the UI thread.
void LuaManager::GameWindowRender(BYTE* lpWindow, bool bRendered)
{
	EnterCriticalSection(&this->m_Lock);

	this->m_UI.RenderGameWindow(lpWindow, bRendered);

	LeaveCriticalSection(&this->m_Lock);
}
