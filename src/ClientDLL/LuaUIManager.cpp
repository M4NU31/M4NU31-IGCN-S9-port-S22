#include "stdafx.h"
#include "LuaUIManager.h"
#include "NewUIManager.h"
#include "ModelView.h"
#include "Config.h"
#include "LuaConsole.h"

// Local owner of the native map/queues10FA3278/10FA3280/10FA328C.
CLuaUIManager::CLuaUIManager()
{
	this->m_lpLua = NULL;
	this->m_lpGameWindow = NULL;
}

// Local lifecycle integration for the original LuaManager UI initialization.
// Register window/control factories and the shared drawing/utility bindings.
void CLuaUIManager::Initialize(lua_State* lpLua)
{
	this->Reset();
	this->m_lpLua = lpLua;
	this->RegisterBindings();
}

// S22 IGC_dump.dll sub_10D53BD0: discard pending adds, detach map windows,
// then pending removals, releasing Lua refs while the VM is alive.
// During global C++ destruction the host may already be destroyed. The owner
// passes false then; its disposed windows release refs without touching host.
void CLuaUIManager::Reset(bool bDetachFromInterface)
{
	if (bDetachFromInterface == false)
	{
		gModelView.Reset(false);
	}

	this->ResetGameWindows();
	this->ResetItems(bDetachFromInterface);
	this->m_PendingAdd.clear();

	for (std::map<int, std::shared_ptr<LuaUIWindow>>::iterator it = this->m_Windows.begin(); it != this->m_Windows.end(); it++)
	{
		LuaUIWindow* lpWindow = it->second.get();

		lpWindow->m_bDisposed = true;
		lpWindow->ClearInputFocus(NULL, bDetachFromInterface);

		if (bDetachFromInterface)
		{
			gNewUIManager.RemoveWindow(it->second);
		}

		lpWindow->ReleaseLuaRefs();
	}

	this->m_Windows.clear();

	for (size_t i = 0; i < this->m_PendingRemove.size(); i++)
	{
		this->m_PendingRemove[i]->ClearInputFocus(NULL, bDetachFromInterface);

		if (bDetachFromInterface)
		{
			gNewUIManager.RemoveWindow(this->m_PendingRemove[i]);
		}

		this->m_PendingRemove[i]->ReleaseLuaRefs();
	}

	this->m_PendingRemove.clear();
	this->m_lpLua = NULL;
}

// S22 IGC_dump.dll sub_10D543C0: integer map identity, shared ownership.
std::shared_ptr<LuaUIWindow> CLuaUIManager::GetWindow(int iId) const
{
	std::map<int, std::shared_ptr<LuaUIWindow>>::const_iterator it = this->m_Windows.find(iId);

	return (it != this->m_Windows.end()) ? it->second : std::shared_ptr<LuaUIWindow>();
}

// S22 IGC_dump.dll sub_10D53D90: an existing ID retains its geometry;
// a new window enters the map immediately and the host on the next prepass.
std::shared_ptr<LuaUIWindow> CLuaUIManager::Create(int iId, float fX, float fY, float fWidth, float fHeight)
{
	std::shared_ptr<LuaUIWindow> Window = this->GetWindow(iId);

	if (Window != NULL)
	{
		if (g_Config.GetOption6A())
		{
			gLuaConsole.Add(RGB(230, 190, 60), "[UI] window id %d is already in use - reusing the existing window. Give this one its own id (see Registry.lua).", iId);
		}
		return Window;
	}

	if (this->m_lpLua == NULL)
	{
		return Window;
	}

	Window = std::make_shared<LuaUIWindow>(this->m_lpLua, iId, fX, fY, fWidth, fHeight);
	Window->m_lpUIManager = this;
	this->m_Windows[iId] = Window;
	this->m_PendingAdd.push_back(Window);
	return Window;
}

// S22 IGC_dump.dll sub_10D541E0: dispose/hide immediately, erase map ID,
// retain ownership until the host-removal/ref-cleanup prepass.
void CLuaUIManager::DeleteWindow(int iId)
{
	std::map<int, std::shared_ptr<LuaUIWindow>>::iterator it = this->m_Windows.find(iId);

	if (it == this->m_Windows.end())
	{
		return;
	}

	std::shared_ptr<LuaUIWindow> Window = it->second;
	this->m_PendingRemove.push_back(Window);
	this->m_Windows.erase(it);
	Window->m_bDisposed = true;
	Window->Close();
}

// S22 IGC_dump.dll sub_10D54A60: adds before removals, disposed adds skip.
void CLuaUIManager::ProcessPending()
{
	for (size_t i = 0; i < this->m_PendingAdd.size(); i++)
	{
		if (this->m_PendingAdd[i]->m_bDisposed == false)
		{
			gNewUIManager.AddWindow(this->m_PendingAdd[i]);
		}
	}

	this->m_PendingAdd.clear();

	for (size_t i = 0; i < this->m_PendingRemove.size(); i++)
	{
		gNewUIManager.RemoveWindow(this->m_PendingRemove[i]);
		this->m_PendingRemove[i]->ReleaseLuaRefs();
	}

	this->m_PendingRemove.clear();
}

// S22 IGC_dump.dll sub_10D794F0 ->10D543C0/10D53D10. C1FA31 is an open
// verdict, distinct from the C2FA31 queued payload handled by CLuaNet.
void CLuaUIManager::ApplyOpenResult(const PMSG_LUA_WINDOW_OPEN_RECV* lpMsg)
{
	std::shared_ptr<LuaUIWindow> Window = this->GetWindow(lpMsg->wWindowId);

	if (Window != NULL)
	{
		Window->ApplyOpenResult(lpMsg->btResult == 0, lpMsg->dwParam);
	}
}

// S22 IGC_dump.dll sub_10D54960: visible map members and their active input.
bool CLuaUIManager::IsKeyboardCaptured() const
{
	for (std::map<int, std::shared_ptr<LuaUIWindow>>::const_iterator it = this->m_Windows.begin(); it != this->m_Windows.end(); it++)
	{
		if (it->second->IsVisible() && it->second->IsInputActive())
		{
			return true;
		}
	}

	return false;
}

// Local correction of native sub_10D55F80/sub_10D586E0: mouse and keyboard
// traversal have different orders, so the UI owner enforces one focused field
// across its windows. Snapshot owners survive synchronous Win32 notifications.
void CLuaUIManager::FocusInput(LuaUITextInput* lpInput)
{
	std::vector<std::shared_ptr<LuaUIWindow>> Windows;

	for (std::map<int, std::shared_ptr<LuaUIWindow>>::const_iterator it = this->m_Windows.begin(); it != this->m_Windows.end(); it++)
	{
		Windows.push_back(it->second);
	}

	for (size_t i = 0; i < Windows.size(); i++)
	{
		Windows[i]->ClearInputFocus(lpInput);
	}
}
