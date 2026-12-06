//////////////////////////////////////////////////////////////////////
// NewUIManager.cpp
#include "stdafx.h"
#include "NewUIManager.h"
#include "UIElement.h"
#include "UIRender.h"
#include "UICommandWindow.h"
#include "UIRankingPanelV2.h"
#include "UIAddStats.h"
#include "UIDailyReward.h"
#include "UIItemBank.h"
#include "ItemBankMng.h"
#include "CharacterInfo.h"
#include "HookManager.h"
#include "Language.h"
#include <algorithm>

CNewUIManager gNewUIManager;

bool g_bMainUIForward = false;

static bool g_bTabInput = false;		// dump 10FE38E8 (10DA5AD0)
static ULONGLONG g_ullTabTime = 0;		// dump 10FE38F0

static DWORD g_dwTabNext = MAIN_TAB_NEXT;
static DWORD g_dwTabSkip = MAIN_TAB_SKIP;
static DWORD g_dwIsPress = MAIN_IS_PRESS;
static DWORD g_dwLayerCall = MAIN_LAYER_CALL;
static DWORD g_dwUIProc = MAIN_UI_PROC;

// the mouse of CCharacterInfo in the box of a window (inlined in 10DA5500 / 10DA55B0)
static bool IsMouseInBox(CNewUIObj* lpWindow)
{
	float fX = (float)gCharacterInfo.m_iMouseX;
	float fY = (float)gCharacterInfo.m_iMouseY;

	return fX >= lpWindow->m_fX && lpWindow->m_fScale * lpWindow->m_fWidth + lpWindow->m_fX >= fX && fY >= lpWindow->m_fY && lpWindow->m_fScale * lpWindow->m_fHeight + lpWindow->m_fY >= fY;
}

// inlined by the window constructors (10D8FB00 ...)
CNewUIObj::CNewUIObj()
{
	this->m_bVisible = true;
	this->m_bEnabled = true;
	this->m_bDragging = false;
	this->m_fDragX = 0.0f;
	this->m_fDragY = 0.0f;
	this->m_fTitleHeight = 0.0f;
	this->m_fX = 0.0f;
	this->m_fY = 0.0f;
	this->m_fWidth = 0.0f;
	this->m_fHeight = 0.0f;
	this->m_fScale = 0.0f;
	this->m_iZOrder = 0;
	this->m_bFront = false;
	this->m_iLayer = 1;
	this->m_bTopMost = false;
	this->m_bNoMouse = false;
}

// dump 10D544E0
float CNewUIObj::GetKeyEventOrder()
{
	return NEWUI_KEY_EVENT_ORDER;
}

// dump 10D549F0
bool CNewUIObj::IsVisible()
{
	return this->m_bVisible;
}

// dump 10D54950
bool CNewUIObj::IsEnabled()
{
	return this->m_bEnabled;
}

// dump 10D54940
bool CNewUIObj::IsDragging()
{
	return this->m_bDragging;
}

// dump 10D8EB40
void CNewUIObj::Close()
{
	this->m_bDragging = false;
	this->m_bVisible = false;

	this->UpdatePosition();
}

// dump 10D8F250
bool CNewUIObj::IsMouseInTitle()
{
	float fX = (float)gCharacterInfo.m_iMouseX;
	float fY = (float)gCharacterInfo.m_iMouseY;

	return fX >= this->m_fX && this->m_fScale * this->m_fWidth + this->m_fX >= fX && fY >= this->m_fY && this->m_fScale * this->m_fTitleHeight + this->m_fY >= fY;
}

// dump 10DA3E70
CNewUIManager::CNewUIManager()
{
	memset(this->m_btEnable, 0, sizeof(this->m_btEnable));

	this->m_iZOrder = NEWUI_ZORDER_START;
	this->m_bSort = false;
	this->m_ullFrontTime = 0;
	this->m_bMouseDown = false;
	this->m_bMainUIFocus = false;
	this->m_bMainCapture = false;
	this->m_ullReleaseTime = 0;
}

// dump 10DA3F40
CNewUIManager::~CNewUIManager()
{
}

static bool __cdecl IsTabBlocked()
{
	return CNewUIManager::IsTabBlocked();
}

static void __cdecl RenderLayerMain()
{
	CNewUIManager::RenderLayerMain();
}

// dump 10DA48B0 (jmp at 0xC802E5): IsPress(VK_TAB) of the main is not read while a field takes the keyboard (the function
// of the main returns 0)
static void __declspec(naked) TabHook()
{
	__asm
	{
		CALL IsTabBlocked;
		MOVZX EAX, AL;
		CMP EAX, 1;
		JNE ORIGINAL;
		XOR AL, AL;
		JMP DWORD PTR DS:[g_dwTabSkip];
	ORIGINAL:
		PUSH 9;
		CALL DWORD PTR DS:[g_dwIsPress];
		POP ECX;
		JMP DWORD PTR DS:[g_dwTabNext];
	}
}

// dump 10DA48A0 (call at 0x16370F3): the layer 1 windows before the call of the main (the registers of the main kept)
static void __declspec(naked) RenderLayerHook()
{
	__asm
	{
		PUSHAD;
		CALL RenderLayerMain;
		POPAD;
		JMP DWORD PTR DS:[g_dwLayerCall];
	}
}

// dump 10DA48E0 (call at 0xFBA9C4, thiscall with 4 arguments): while g_bMainUIForward, WM_MOUSEMOVE gets a position far
// away and the other messages return 0 without the main
static void __declspec(naked) MainUIProcHook()
{
	__asm
	{
		MOV AL, BYTE PTR DS:[g_bMainUIForward];
		TEST AL, AL;
		JE ORIGINAL;
		MOV EAX, DWORD PTR SS:[ESP + 8];
		CMP EAX, WM_MOUSEMOVE;
		JNE SKIP;
		MOV DWORD PTR SS:[ESP + 0x10], MAIN_UI_PROC_FAR_MOUSE;
		JMP ORIGINAL;
	SKIP:
		XOR AL, AL;
		MOV ECX, DWORD PTR SS:[ESP];
		ADD ESP, 0x14;
		JMP ECX;
	ORIGINAL:
		JMP DWORD PTR DS:[g_dwUIProc];
	}
}

// dump 10DA4510
void CNewUIManager::SetHooks()
{
	SetOp(MAIN_MOUSE_USE_HOOK1, ASM_CALL, (DWORD)&CNewUIManager::IsMouseUsedHook);
	SetOp(MAIN_MOUSE_USE_HOOK2, ASM_CALL, (DWORD)&CNewUIManager::IsMouseUsedHook);
	SetOp(MAIN_MOUSE_USE_HOOK3, ASM_CALL, (DWORD)&CNewUIManager::IsMouseUsedHook);
	SetOp(MAIN_MOUSE_USE_HOOK4, ASM_CALL, (DWORD)&CNewUIManager::IsMouseUsedHook);
	SetOp(MAIN_MOUSE_USE_HOOK5, ASM_CALL, (DWORD)&CNewUIManager::IsMouseUsedHook);
	SetOp(MAIN_TAB_HOOK, ASM_JMP, (DWORD)&TabHook);
	SetOp(MAIN_LAYER_HOOK, ASM_CALL, (DWORD)&RenderLayerHook);
	SetOp(MAIN_UI_PROC_HOOK, ASM_CALL, (DWORD)&MainUIProcHook);
}

// dump 10DA4910 (through 10D7ACD0, the first 14 bytes of C1 FA:20 by value)
void CNewUIManager::GCSettingsRecv(PMSG_UI_SETTINGS_RECV* lpMsg)
{
	const PMSG_UI_SETTINGS_RECV Settings = *lpMsg;

	this->SetHooks();

	// Retiring a popup must release its callback before removing old windows.
	// ConfirmReset otherwise retains Window -> MsgBox -> callback -> Window.
	for (std::vector<std::shared_ptr<UIElement>>::iterator it = this->m_Popups.begin(); it != this->m_Popups.end(); it++)
	{
		UIMsgBox* lpMsgBox = dynamic_cast<UIMsgBox*>(it->get());

		if (lpMsgBox != NULL)
		{
			lpMsgBox->SetCallback(std::function<void(bool)>());
		}
	}

	if (this->m_RankingPanel != NULL)
	{
		for (std::vector<std::shared_ptr<UIElement>>::iterator it = this->m_RankingPanel->m_Buttons.begin(); it != this->m_RankingPanel->m_Buttons.end(); it++)
		{
			UIButton* lpButton = dynamic_cast<UIButton*>(it->get());

			if (lpButton != NULL)
			{
				lpButton->SetCallback(std::function<void()>());
			}
		}
	}

	if (this->m_ItemBank != NULL)
	{
		for (std::vector<std::shared_ptr<UIElement>>::iterator it = this->m_ItemBank->m_Buttons.begin(); it != this->m_ItemBank->m_Buttons.end(); it++)
		{
			UIButton* lpButton = dynamic_cast<UIButton*>(it->get());

			if (lpButton != NULL)
			{
				lpButton->SetCallback(std::function<void()>());
			}
		}

		if (this->m_ItemBank->m_Popup != NULL)
		{
			this->m_ItemBank->m_Popup->SetCallback(std::function<void(int*)>());
		}

		if (this->m_ItemBank->m_MsgBox != NULL)
		{
			this->m_ItemBank->m_MsgBox->SetCallback(std::function<void(bool)>());
		}
	}

	this->m_Popups.clear();	// dump 10DA5D90

	memcpy(this->m_btEnable, Settings.btEnable, sizeof(this->m_btEnable));

	if (this->m_CommandWindow != NULL)
	{
		this->RemoveWindow(this->m_CommandWindow);
		this->m_CommandWindow.reset();
	}

	if (this->m_RankingPanel != NULL)
	{
		this->RemoveWindow(this->m_RankingPanel);
		this->m_RankingPanel.reset();
	}

	if (this->m_AddStats != NULL)
	{
		this->RemoveWindow(this->m_AddStats);
		this->m_AddStats.reset();
	}

	if (this->m_ItemBank != NULL)
	{
		this->RemoveWindow(this->m_ItemBank);
		this->m_ItemBank.reset();
	}

	if (this->m_DailyReward != NULL)
	{
		this->RemoveWindow(this->m_DailyReward);
		this->m_DailyReward.reset();
	}

	if (this->m_btEnable[NEWUI_ENABLE_COMMAND_WINDOW] != 0)
	{
		std::string strTitle = gLanguage.GetText(LANGUAGE_COMMAND_WINDOW, 0);

		this->m_CommandWindow = std::make_shared<UICommandWindow>(0.0f, 0.0f, CUIRender::GetUIScale(), strTitle);	// dump 10D8FB00

		this->m_CommandWindow->m_bDragging = false;
		this->m_CommandWindow->m_bVisible = false;
		this->m_CommandWindow->UpdatePosition();

		this->AddWindow(this->m_CommandWindow);
	}

	if (this->m_btEnable[NEWUI_ENABLE_RANKING_PANEL] != 0)
	{
		std::string strTitle = gLanguage.GetText(LANGUAGE_RANKING_PANEL, RANKING_TEXT_TITLE);

		this->m_RankingPanel = std::make_shared<UIRankingPanelV2>(0.0f, 0.0f, CUIRender::GetUIScale(), strTitle);	// dump 10DA72A0

		this->m_RankingPanel->m_bDragging = false;
		this->m_RankingPanel->m_bVisible = false;
		this->m_RankingPanel->UpdatePosition();

		this->AddWindow(this->m_RankingPanel);
	}

	if (this->m_btEnable[NEWUI_ENABLE_ADD_STATS] != 0)
	{
		std::string strTitle = gLanguage.GetText(LANGUAGE_ADD_STATS, ADD_STATS_TEXT_TITLE);

		this->m_AddStats = std::make_shared<UIAddStats>(0.0f, 0.0f, CUIRender::GetUIScale(), strTitle);	// dump 10D8B110

		this->m_AddStats->m_bDragging = false;
		this->m_AddStats->m_bVisible = false;
		this->m_AddStats->UpdatePosition();

		this->AddWindow(this->m_AddStats);
	}

	if (this->m_btEnable[NEWUI_ENABLE_ITEM_BANK] != 0)
	{
		std::string strTitle = gLanguage.GetText(LANGUAGE_ITEM_BANK, ITEM_BANK_TEXT_TITLE);

		this->m_ItemBank = std::make_shared<UIItemBank>(0.0f, 0.0f, CUIRender::GetUIScale(), strTitle);	// dump 10D9A5C0

		this->m_ItemBank->m_bDragging = false;
		this->m_ItemBank->m_bVisible = false;
		this->m_ItemBank->UpdatePosition();

		this->AddWindow(this->m_ItemBank);
	}

	if (this->m_btEnable[NEWUI_ENABLE_DAILY_REWARD] != 0)
	{
		std::string strTitle = gLanguage.GetText(LANGUAGE_DAILY_REWARD, DAILY_REWARD_TEXT_TITLE);

		this->m_DailyReward = std::make_shared<UIDailyReward>(0.0f, 0.0f, CUIRender::GetUIScale(), strTitle);	// dump 10D92AE0

		this->m_DailyReward->m_bDragging = false;
		this->m_DailyReward->m_bVisible = false;
		this->m_DailyReward->UpdatePosition();

		this->AddWindow(this->m_DailyReward);
	}
}

// dump 10DA4170
void CNewUIManager::AddWindow(std::shared_ptr<CNewUIObj> Window)
{
	if (Window != NULL)
	{
		this->m_Windows.push_back(Window);
	}
}

// dump 10DA5750
void CNewUIManager::RemoveWindow(std::shared_ptr<CNewUIObj> Window)
{
	this->m_Windows.erase(std::remove(this->m_Windows.begin(), this->m_Windows.end(), Window), this->m_Windows.end());
}

// dump 10DA4220: a window of a layer goes to the front, at most every 500 ms, unless another window has the focus
void CNewUIManager::BringToFront(std::shared_ptr<CNewUIObj> Window)
{
	if (Window == NULL || Window->m_iLayer == 0)
	{
		return;
	}

	if (GetTickCount64() - this->m_ullFrontTime < NEWUI_FRONT_DELAY)
	{
		return;
	}

	std::shared_ptr<CNewUIObj> Focus = this->GetFocusWindow();

	if (Focus == NULL || Focus == Window)
	{
		Window->m_iZOrder = ++this->m_iZOrder;
		Window->m_bFront = true;

		this->m_bSort = true;
		this->m_ullFrontTime = GetTickCount64();
	}
}

// dump 10DA45C0
std::shared_ptr<CNewUIObj> CNewUIManager::GetFocusWindow()
{
	std::shared_ptr<CNewUIObj> Focus = this->m_FocusWindow.lock();

	if (Focus != NULL && Focus->IsVisible() != false && Focus->IsEnabled() != false)
	{
		return Focus;
	}

	return std::shared_ptr<CNewUIObj>();
}

// dump 10DA5950
void CNewUIManager::SetFocusWindow(std::shared_ptr<CNewUIObj> Window)
{
	this->m_FocusWindow = Window;

	if (Window != NULL && Window->m_iLayer != 0)
	{
		Window->m_iZOrder = ++this->m_iZOrder;
		Window->m_bFront = true;

		this->m_bSort = true;
	}
}

// dump 10DA4690
std::shared_ptr<CNewUIObj> CNewUIManager::GetWindow(int iWindow)
{
	if (this->m_btEnable[NEWUI_ENABLE_COMMAND_WINDOW] == 0)
	{
		return std::shared_ptr<CNewUIObj>();
	}

	switch (iWindow)
	{
		case NEWUI_WINDOW_COMMAND:
			return this->m_CommandWindow;

		case NEWUI_WINDOW_RANKING_PANEL:
			return (this->m_btEnable[NEWUI_ENABLE_RANKING_PANEL] != 0) ? this->m_RankingPanel : std::shared_ptr<CNewUIObj>();

		case NEWUI_WINDOW_ADD_STATS:
			return (this->m_btEnable[NEWUI_ENABLE_ADD_STATS] != 0) ? this->m_AddStats : std::shared_ptr<CNewUIObj>();

		case NEWUI_WINDOW_ITEM_BANK:
			return (this->m_btEnable[NEWUI_ENABLE_ITEM_BANK] != 0) ? this->m_ItemBank : std::shared_ptr<CNewUIObj>();

		case NEWUI_WINDOW_DAILY_REWARD:
			return (this->m_btEnable[NEWUI_ENABLE_DAILY_REWARD] != 0) ? this->m_DailyReward : std::shared_ptr<CNewUIObj>();
	}

	return std::shared_ptr<CNewUIObj>();
}

// dump 10DA5670
bool CNewUIManager::HasWindow(int iWindow)
{
	return this->GetWindow(iWindow) != NULL;
}

// dump 10DA56D0
bool CNewUIManager::IsWindowVisible(int iWindow)
{
	std::shared_ptr<CNewUIObj> Window = this->GetWindow(iWindow);

	return Window != NULL && Window->IsVisible() != false;
}

// dump 10DA59F0 (historical Lua UI callers 10D61D50 / 10D61FA0 / 10D63710; current ShowPanel/TogglePanel/WindowSetModal exist, with ABI/runtime limits)
void CNewUIManager::ShowWindow(int iWindow, bool bShow)
{
	std::shared_ptr<CNewUIObj> Window = this->GetWindow(iWindow);

	if (Window == NULL || Window->IsVisible() == bShow)
	{
		return;
	}

	if (bShow == false)
	{
		Window->m_bDragging = false;
	}

	Window->m_bVisible = bShow;
	Window->UpdatePosition();
}

// dump 10DA5AA0
void CNewUIManager::ToggleWindow(int iWindow)
{
	if (this->HasWindow(iWindow) != false)
	{
		this->ShowWindow(iWindow, this->IsWindowVisible(iWindow) == false);
	}
}

// dump 10DA3C40 (std::sort, the predicate of 10DA3760: a->m_iZOrder < b->m_iZOrder)
void CNewUIManager::SortWindows()
{
	std::sort(this->m_Windows.begin(), this->m_Windows.end(), [](const std::shared_ptr<CNewUIObj>& a, const std::shared_ptr<CNewUIObj>& b) { return a->m_iZOrder < b->m_iZOrder; });
}

// dump 10DA58E0
void CNewUIManager::Render(int iLayer)
{
	if (this->m_bSort != false)
	{
		this->SortWindows();
		this->m_bSort = false;
	}

	const size_t iWindowCount = this->m_Windows.size();

	for (size_t n = 0; n < iWindowCount && n < this->m_Windows.size(); n++)
	{
		if (this->m_Windows[n]->m_iLayer == iLayer && this->m_Windows[n]->IsVisible() != false && this->m_Windows[n]->m_bTopMost == false)
		{
			this->m_Windows[n]->Render();
		}
	}
}

// dump 10DA58A0
void CNewUIManager::RenderTopMost()
{
	for (std::vector<std::shared_ptr<CNewUIObj>>::iterator it = this->m_Windows.begin(); it != this->m_Windows.end(); it++)
	{
		if ((*it)->m_bTopMost != false && (*it)->IsVisible() != false)
		{
			(*it)->Render();
		}
	}
}

// dump 10DA5B50
void CNewUIManager::Update()
{
	for (std::vector<std::shared_ptr<CNewUIObj>>::iterator it = this->m_Windows.begin(); it != this->m_Windows.end(); it++)
	{
		if ((*it)->IsEnabled() != false)
		{
			(*it)->Update();
		}
	}
}

// dump 10DA5B80
void CNewUIManager::UpdateKeyEvent(UINT uMsg, WPARAM wParam, LPARAM lParam)
{
	// The SDK modal owner isolates keyboard input just as it isolates mouse input.
	std::shared_ptr<CNewUIObj> Focus = this->GetFocusWindow();

	if (Focus != NULL)
	{
		Focus->UpdateKeyEvent(uMsg, wParam, lParam);
		return;
	}

	for (std::vector<std::shared_ptr<CNewUIObj>>::iterator it = this->m_Windows.begin(); it != this->m_Windows.end(); it++)
	{
		if ((*it)->IsEnabled() != false && (*it)->IsVisible() != false)
		{
			(*it)->UpdateKeyEvent(uMsg, wParam, lParam);
		}
	}
}

// dump 10DA5BC0: the focus window first (its WM_MOUSEMOVE result only), then the top most windows and the others from the
// front; the window that takes the message goes to the front. WM_LBUTTONUP returns what WM_LBUTTONDOWN did.
bool CNewUIManager::UpdateMouseEvent(UINT uMsg, WPARAM wParam, LPARAM lParam)
{
	bool bResult = false;

	if (this->m_bSort != false)
	{
		this->SortWindows();
		this->m_bSort = false;
	}

	bool bMainCapture = this->m_bMainCapture != false && (uMsg == WM_LBUTTONUP || uMsg == WM_MOUSEMOVE);

	std::shared_ptr<CNewUIObj> Focus = this->GetFocusWindow();

	if (Focus != NULL && bMainCapture == false)
	{
		return Focus->UpdateMouseEvent(uMsg, wParam, lParam) != false || uMsg != WM_MOUSEMOVE;
	}

	for (int n = 0; n < 2 && bResult == false; n++)
	{
		for (std::vector<std::shared_ptr<CNewUIObj>>::iterator it = this->m_Windows.end(); it != this->m_Windows.begin() && bMainCapture == false;)
		{
			it--;

			CNewUIObj* lpWindow = it->get();

			if (lpWindow->m_bTopMost == (n == 0) && lpWindow->IsEnabled() != false)
			{
				lpWindow = it->get();

				if (lpWindow->IsVisible() != false)
				{
					lpWindow = it->get();

					if (lpWindow->m_bNoMouse == false)
					{
						bResult = lpWindow->UpdateMouseEvent(uMsg, wParam, lParam);

						if (bResult != false)
						{
							this->BringToFront(*it);
							break;
						}
					}
				}
			}
		}
	}

	if (uMsg == WM_LBUTTONDOWN)
	{
		this->m_bMouseDown = bResult;
	}
	else if (uMsg == WM_LBUTTONUP)
	{
		bResult = this->m_bMouseDown;

		this->m_bMouseDown = false;
	}

	return bResult;
}

// dump 10DA55B0
bool CNewUIManager::IsMouseInWindow()
{
	for (std::vector<std::shared_ptr<CNewUIObj>>::iterator it = this->m_Windows.begin(); it != this->m_Windows.end(); it++)
	{
		CNewUIObj* lpWindow = it->get();

		if (lpWindow->IsVisible() != false && lpWindow->m_bNoMouse == false && lpWindow->IsVisible() != false && IsMouseInBox(lpWindow) != false)
		{
			return true;
		}
	}

	for (std::vector<std::shared_ptr<UIElement>>::iterator it = this->m_Popups.begin(); it != this->m_Popups.end(); it++)
	{
		if ((*it)->m_bOpen != false && (*it)->IsMouseIn() != false)
		{
			return true;
		}
	}

	return false;
}

// dump 10DA5500
bool CNewUIManager::IsMouseInTopMost()
{
	for (std::vector<std::shared_ptr<CNewUIObj>>::iterator it = this->m_Windows.begin(); it != this->m_Windows.end(); it++)
	{
		CNewUIObj* lpWindow = it->get();

		if (lpWindow->m_bTopMost != false && lpWindow->IsVisible() != false && lpWindow->IsEnabled() != false && lpWindow->m_bNoMouse == false && lpWindow->IsVisible() != false && IsMouseInBox(lpWindow) != false)
		{
			return true;
		}
	}

	return false;
}

// dump 10DA54A0
bool CNewUIManager::IsKeyInputActive()
{
	for (std::vector<std::shared_ptr<CNewUIObj>>::iterator it = this->m_Windows.begin(); it != this->m_Windows.end(); it++)
	{
		if ((*it)->IsVisible() != false && (*it)->IsEnabled() != false && (*it)->IsInputActive() != false)
		{
			return true;
		}
	}

	return false;
}

// dump 10DA4390: Escape closes an open popup, else the front window of a layer
bool CNewUIManager::CloseTopWindow()
{
	for (std::vector<std::shared_ptr<UIElement>>::iterator it = this->m_Popups.begin(); it != this->m_Popups.end(); it++)
	{
		if ((*it)->m_bOpen != false)
		{
			(*it)->m_bOpen = false;
			return true;
		}
	}

	std::shared_ptr<CNewUIObj> Top;

	for (std::vector<std::shared_ptr<CNewUIObj>>::iterator it = this->m_Windows.begin(); it != this->m_Windows.end(); it++)
	{
		if ((*it)->IsVisible() != false && (*it)->m_iLayer != 0 && (Top == NULL || (*it)->m_iZOrder > Top->m_iZOrder))
		{
			Top = *it;
		}
	}

	if (Top == NULL)
	{
		return false;
	}

	Top->m_bDragging = false;
	Top->m_bVisible = false;
	Top->UpdatePosition();
	return true;
}

// local condition of 10DA4340 / 10DBD110: less than 120 ms since the main released the mouse button
bool CNewUIManager::IsReleaseDelay()
{
	return this->m_ullReleaseTime != 0 && GetTickCount64() - this->m_ullReleaseTime < NEWUI_RELEASE_DELAY;
}

// dump 10DA4340
bool CNewUIManager::IsMouseUsed()
{
	if (this->IsMouseInWindow() != false && this->m_bMainCapture == false && this->IsReleaseDelay() == false)
	{
		return true;
	}

	return CNewUIManager::IsMainMouseUsed();
}

// dump 10DA54F0
bool CNewUIManager::IsMainMouseUsed()
{
	void* lpSystem = ((void* (__cdecl*)())MAIN_NEWUI_SYSTEM)();

	return ((bool(__thiscall*)(void*))MAIN_CHECK_MOUSE_USE)(lpSystem);
}

// dump 10DA5DE0 (replaces the thiscall CheckMouseUse of the main; ecx of the main is not read)
bool __cdecl CNewUIManager::IsMouseUsedHook()
{
	return gNewUIManager.IsMouseUsed();
}

// dump 10DA5AD0: a field takes the keyboard, or lost it less than 250 ms ago
bool __cdecl CNewUIManager::IsTabBlocked()
{
	bool bActive = gNewUIManager.IsKeyInputActive();

	if (g_bTabInput != false && bActive == false)
	{
		g_ullTabTime = GetTickCount64();
		g_bTabInput = false;
	}
	else
	{
		g_bTabInput = bActive;

		if (bActive != false)
		{
			return true;
		}
	}

	return g_ullTabTime != 0 && GetTickCount64() - g_ullTabTime < NEWUI_TAB_DELAY;
}

// dump 10DA5880
void __cdecl CNewUIManager::RenderLayerMain()
{
	if (gNewUIManager.m_bMainUIFocus != false)
	{
		gNewUIManager.Render(1);
	}
}
