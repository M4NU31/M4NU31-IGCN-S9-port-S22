//////////////////////////////////////////////////////////////////////
// NewUIManager.h
// S22 manager of the DLL UI windows, dump IGC.dll 22.1.1.0 T4: object 10FE3870 (no RTTI: the name is ours, after the S5
// CNewUIManager it plays the part of; constructor 10DA3E70 from the CRT initializer, destructor 10DA3F40 at exit).
//
// C1 FA:20 (10D7ACD0 -> GCSettingsRecv 10DA4910) hooks the main (10DA4510), removes the windows and popups of a previous
// packet and creates the windows its flags enable: UICommandWindow (+0x14), UIRankingPanelV2 (+0x1C), UIAddStats (+0x24),
// UIItemBank (+0x2C) and UIDailyReward (+0x34).
// The windows are kept sorted by m_iZOrder (std::sort when m_bSort); the front window gets the mouse first.
// Main hooks (10DA4510):
//  - call CNewUISystem::CheckMouseUse (0xCB2054) at 0x1481376 / 0x148CF28 / 0x1497A1D / 0x1499C33 / 0x1634C88 ->
//    IsMouseUsedHook (10DA5DE0): the mouse is on a DLL window too.
//  - jmp 0xC802E5 (IsPress(VK_TAB) of the main) -> TabHook (10DA48B0): no Tab while a field takes the keyboard (250 ms).
//  - call 0x811DE8 at 0x16370F3 -> RenderLayerHook (10DA48A0): the layer 1 windows inside the UI pass of the main while it
//    has the mouse (m_bMainUIFocus).
//  - call 0x83A07D (main window procedure of the UI, 4 arguments) at 0xFBA9C4 -> MainUIProcHook (10DA48E0): while the
//    WndProc forwards a message to the main for a click on a DLL window (g_bMainUIForward), the UI of the main gets the
//    WM_MOUSEMOVE far away and no other message.
// The WndProc routing (10DBD110) and the render order (10D733C0) are in WindowProc.cpp / MainPatch.cpp.
#ifndef NEWUIMANAGER_H
#define NEWUIMANAGER_H

#include "NewUIBase.h"
#include "protocol.h"

class UIElement;
class UICommandWindow;
class UIRankingPanelV2;
class UIAddStats;
class UIDailyReward;
class UIItemBank;

#define MAX_NEWUI_ENABLE			10			// dump 10DA495E: packet bytes 4..13 at +0x48
#define NEWUI_ZORDER_START			100			// dump 10DA3F07
#define NEWUI_FRONT_DELAY			500			// dump 10DA425C: ms between two BringToFront
#define NEWUI_RELEASE_DELAY			120			// dump 10DA436C: ms after the main capture before the windows get the mouse
#define NEWUI_TAB_DELAY				250			// dump 10DA5B37: ms after a field loses the keyboard

#define MAIN_NEWUI_SYSTEM			0x00CB2680	// CNewUISystem::GetInstance of the main
#define MAIN_CHECK_MOUSE_USE		0x00CB2054	// bool CNewUISystem::CheckMouseUse (thiscall)
#define MAIN_IS_PRESS				0x00C4A8FF	// bool IsPress(int key) (cdecl)
#define MAIN_MOUSE_USE_HOOK1		0x01481376	// call MAIN_CHECK_MOUSE_USE
#define MAIN_MOUSE_USE_HOOK2		0x0148CF28
#define MAIN_MOUSE_USE_HOOK3		0x01497A1D
#define MAIN_MOUSE_USE_HOOK4		0x01499C33
#define MAIN_MOUSE_USE_HOOK5		0x01634C88
#define MAIN_TAB_HOOK				0x00C802E5	// push 9 / call MAIN_IS_PRESS / pop ecx
#define MAIN_TAB_NEXT				0x00C802ED	// after the pop
#define MAIN_TAB_SKIP				0x00C81901	// epilogue of that function (al = 0)
#define MAIN_LAYER_HOOK				0x016370F3	// call MAIN_LAYER_CALL
#define MAIN_LAYER_CALL				0x00811DE8
#define MAIN_UI_PROC_HOOK			0x00FBA9C4	// call MAIN_UI_PROC
#define MAIN_UI_PROC				0x0083A07D	// thiscall (0x2096090, hWnd, uMsg, wParam, lParam), ret 0x10
#define MAIN_UI_PROC_FAR_MOUSE		0x7FFF7FFF	// dump 10DA48F4: lParam of the WM_MOUSEMOVE
#define MAIN_UI_MOUSE_FLAG			0x0B7A9A77	// BYTE of the main: a click went to an interface (cleared by the WndProc
												// before it gives a click to the main, set by the main and the DLL windows)

// C1 FA:20 GS -> client: the windows of the DLL UI (dump 10D7ACD0 copies the first 14 bytes to 10DA4910)
struct PMSG_UI_SETTINGS_RECV
{
	PBMSG_HEAD2 h;			// C1:FA:20
	BYTE btEnable[MAX_NEWUI_ENABLE];	// 0x04 eNewUIEnable
};
static_assert(sizeof(PMSG_UI_SETTINGS_RECV) == 14, "PMSG_UI_SETTINGS_RECV");

// dump 10DA4910 / 10D8FC86..10D9062D: index of PMSG_UI_SETTINGS_RECV::btEnable (CNewUIManager +0x48)
enum eNewUIEnable
{
	NEWUI_ENABLE_COMMAND_WINDOW = 0,	// the windows need it (GetWindow, the command window entries)
	NEWUI_ENABLE_RESET = 1,				// command window entry, CommandWindow text 1
	NEWUI_ENABLE_CLEAR_INVENTORY = 2,	// text 2
	NEWUI_ENABLE_OFF_LEVEL = 3,			// text 3
	NEWUI_ENABLE_OFF_TRADE = 4,			// text 4
	NEWUI_ENABLE_EVENT_TIME = 5,		// text 5
	NEWUI_ENABLE_ADD_STATS = 6,			// text 6 and the UIAddStats window
	NEWUI_ENABLE_RANKING_PANEL = 7,		// text 7 and the UIRankingPanelV2 window
	NEWUI_ENABLE_ITEM_BANK = 8,			// text 0xF and the UIItemBank window
	NEWUI_ENABLE_DAILY_REWARD = 9,		// text 0x10 and the UIDailyReward window
};

// dump 10DA4690: index of GetWindow
enum eNewUIWindow
{
	NEWUI_WINDOW_COMMAND = 0,
	NEWUI_WINDOW_RANKING_PANEL = 1,
	NEWUI_WINDOW_ADD_STATS = 2,
	NEWUI_WINDOW_ITEM_BANK = 3,
	NEWUI_WINDOW_DAILY_REWARD = 4,
};

class CNewUIManager
{
public:
	CNewUIManager();										// dump 10DA3E70
	~CNewUIManager();										// dump 10DA3F40

	void GCSettingsRecv(PMSG_UI_SETTINGS_RECV* lpMsg);		// dump 10DA4910 (through 10D7ACD0)

	void AddWindow(std::shared_ptr<CNewUIObj> Window);		// dump 10DA4170
	void RemoveWindow(std::shared_ptr<CNewUIObj> Window);	// dump 10DA5750
	void BringToFront(std::shared_ptr<CNewUIObj> Window);	// dump 10DA4220
	std::shared_ptr<CNewUIObj> GetFocusWindow();			// dump 10DA45C0
	void SetFocusWindow(std::shared_ptr<CNewUIObj> Window);	// dump 10DA5950
	std::shared_ptr<CNewUIObj> GetWindow(int iWindow);		// dump 10DA4690
	bool HasWindow(int iWindow);							// dump 10DA5670
	bool IsWindowVisible(int iWindow);						// dump 10DA56D0
	void ShowWindow(int iWindow, bool bShow);				// dump 10DA59F0
	void ToggleWindow(int iWindow);							// dump 10DA5AA0

	void Render(int iLayer);								// dump 10DA58E0
	void RenderTopMost();									// dump 10DA58A0
	void Update();											// dump 10DA5B50
	void UpdateKeyEvent(UINT uMsg, WPARAM wParam, LPARAM lParam);	// dump 10DA5B80
	bool UpdateMouseEvent(UINT uMsg, WPARAM wParam, LPARAM lParam);	// dump 10DA5BC0
	bool IsMouseInWindow();									// dump 10DA55B0
	bool IsMouseInTopMost();								// dump 10DA5500
	bool IsKeyInputActive();								// dump 10DA54A0
	bool CloseTopWindow();									// dump 10DA4390 (Escape)
	bool IsMouseUsed();										// dump 10DA4340
	bool IsReleaseDelay();									// local condition of 10DA4340 / 10DBD110 (120 ms)

	static bool IsMainMouseUsed();							// dump 10DA54F0
	static bool __cdecl IsMouseUsedHook();					// dump 10DA5DE0
	static bool __cdecl IsTabBlocked();						// dump 10DA5AD0
	static void __cdecl RenderLayerMain();					// dump 10DA5880

private:
	void SetHooks();										// dump 10DA4510
	void SortWindows();										// dump 10DA3C40 (std::sort by m_iZOrder)

public:
	std::vector<std::shared_ptr<CNewUIObj>> m_Windows;		// +0x00 (10FE3870)
	std::weak_ptr<CNewUIObj> m_FocusWindow;					// +0x0C (10FE387C)
	std::shared_ptr<UICommandWindow> m_CommandWindow;		// +0x14 (10FE3884)
	std::shared_ptr<UIRankingPanelV2> m_RankingPanel;		// +0x1C (10FE388C)
	std::shared_ptr<UIAddStats> m_AddStats;					// +0x24 (10FE3894)
	std::shared_ptr<UIItemBank> m_ItemBank;					// +0x2C (10FE389C)
	std::shared_ptr<UIDailyReward> m_DailyReward;			// +0x34 (10FE38A4)
	std::vector<std::shared_ptr<UIElement>> m_Popups;		// +0x3C (10FE38AC) open popups take the mouse / Escape
	BYTE m_btEnable[MAX_NEWUI_ENABLE];						// +0x48 (10FE38B8) eNewUIEnable
	int m_iZOrder;											// +0x54 last z order given
	bool m_bSort;											// +0x58 the windows must be sorted again
	ULONGLONG m_ullFrontTime;								// +0x60 last BringToFront
	bool m_bMouseDown;										// +0x68 (10FE38D8) WM_LBUTTONDOWN taken by a window (its WM_LBUTTONUP too)
	bool m_bMainUIFocus;									// +0x69 (10FE38D9) the last click went to the UI of the main
	bool m_bMainCapture;									// +0x6A (10FE38DA) the main has the mouse button
	ULONGLONG m_ullReleaseTime;								// +0x70 (10FE38E0) end of m_bMainCapture
};

extern CNewUIManager gNewUIManager;	// dump 10FE3870
extern bool g_bMainUIForward;		// dump 10FE3868: the WndProc forwards a message to the main for a click on a DLL window

#endif
