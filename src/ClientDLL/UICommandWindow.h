//////////////////////////////////////////////////////////////////////
// UICommandWindow.h
// S22 command window of the DLL UI, dump IGC.dll 22.1.1.0 T4: RTTI UICommandWindow (vftable 10E8DA88), CNewUIObj of
// CNewUIManager +0x14 (make_shared, 0xF0 bytes), created hidden by C1 FA:20 with the command window flag.
//
// Frame of four pieces of CommandWindowFrame.tga (0x1871A) centered on the screen, a close button, the title (CustomText
// section CommandWindow, text 0) and a centered column of 123 x 33 buttons, one for each entry enabled by the packet
// (eNewUIEnable 1..9, texts 1..7 / 0xF / 0x10):
//  - texts 1..4: Yes / No message box (texts 9..0xC, UIMsgBox 0x1871B of CNewUIManager::m_Popups), then C1 FA:20 with the
//    GS command 0 (reset) / 1 (clear inventory) / 2 (off level) / 4 (off trade) (GS port CGReqCustomMenu);
//  - text 5: C1 FA:20 command 5 (event times);
//  - texts 6 / 7 / 0xF / 0x10: show / hide the UIAddStats / UIRankingPanelV2 / UIItemBank / UIDailyReward window.
// The window is moved with the title bar (78 px of the first piece), Escape closes it (CNewUIManager::CloseTopWindow).
#ifndef UICOMMANDWINDOW_H
#define UICOMMANDWINDOW_H

#include "NewUIBase.h"
#include "UIElement.h"

#define COMMAND_WINDOW_MSGBOX_BITMAP	0x1871B		// Custom\Interface\UI\Macros.tga (CMainPatch 10E8B0B0)
#define COMMAND_WINDOW_BUTTON_WIDTH		123.0f		// dump 10D90AE2
#define COMMAND_WINDOW_BUTTON_HEIGHT	33.0f		// dump 10D90ADA
#define COMMAND_WINDOW_UPDATE_TIME		1000		// dump 10D916AE: ms of the tick of Update (no reader)

// dump 10D8FC86..10D9062D: CustomText texts of the section CommandWindow (LANGUAGE_COMMAND_WINDOW)
enum eCommandWindowText
{
	COMMAND_TEXT_TITLE = 0,
	COMMAND_TEXT_RESET = 1,
	COMMAND_TEXT_CLEAR_INVENTORY = 2,
	COMMAND_TEXT_OFF_LEVEL = 3,
	COMMAND_TEXT_OFF_TRADE = 4,
	COMMAND_TEXT_EVENT_TIME = 5,
	COMMAND_TEXT_ADD_STATS = 6,
	COMMAND_TEXT_RANKING_PANEL = 7,
	COMMAND_TEXT_MSGBOX = 8,			// text of the message box before the first use
	COMMAND_TEXT_CONFIRM_RESET = 9,
	COMMAND_TEXT_CONFIRM_CLEAR_INVENTORY = 10,
	COMMAND_TEXT_CONFIRM_OFF_LEVEL = 11,
	COMMAND_TEXT_CONFIRM_OFF_TRADE = 12,
	COMMAND_TEXT_INVALID_CLASS = 13,	// GameProtocol::GetClassText (dump 10D72B06)
	COMMAND_TEXT_ITEM_BANK = 15,
	COMMAND_TEXT_DAILY_REWARD = 16,
};

// C1 FA:20 btType, GS port PMSG_REQ_CUSTOM_MENU / CGReqCustomMenu
enum eCustomMenuCommand
{
	CUSTOM_MENU_RESET = 0,
	CUSTOM_MENU_CLEAR_INVENTORY = 1,
	CUSTOM_MENU_OFF_LEVEL = 2,
	CUSTOM_MENU_OFF_TRADE = 4,
	CUSTOM_MENU_EVENT_TIME = 5,
};

class UICommandWindow : public CNewUIObj
{
public:
	UICommandWindow(float fX, float fY, float fScale, const std::string& strTitle);	// dump 10D8FB00
	virtual ~UICommandWindow();								// dump 10D90BF0 / 10D908C0

	bool Render();											// dump 10D914D0
	bool Update();											// dump 10D91690
	bool UpdateMouseEvent(UINT uMsg, WPARAM wParam, LPARAM lParam);	// dump 10D91700
	bool UpdateKeyEvent(UINT uMsg, WPARAM wParam, LPARAM lParam);	// dump 10D916E0
	float GetLayerDepth();									// dump 10D8DBC0
	bool UpdatePosition();									// dump 10D91280
	bool IsInputActive();									// dump 10D91160

private:
	void AddCommand(int iText, const UI_ELEMENT_STYLE* lpStyle, std::function<void()> Callback);	// dump 10D90A50
	void RenderFrame();										// dump 10D91EF0
	void RenderButtons();									// dump 10D91FF0
	void ConfirmReset();									// dump 10D91510
	void ConfirmClearInventory();							// dump 10D90F40
	void ConfirmOffLevel();									// dump 10D90C20
	void ConfirmOffTrade();									// dump 10D90D30
	void OpenMsgBox(int iText, std::function<void(bool)> Callback);	// local part of 10D91510 / 10D90F40 / 10D90C20 / 10D90D30
	void SendEventTime();									// dump 10D91150
	void ToggleAddStats();									// dump 10D90E40
	void ToggleRankingPanel();								// dump 10D913D0
	void ToggleItemBank();									// dump 10D91180
	void ToggleDailyReward();								// dump 10D91050
	void ToggleWindow(CNewUIObj* lpWindow);					// local part of 10D90E40 / 10D913D0 / 10D91180 / 10D91050

public:
	std::string m_strTitle;									// +0x5C
	// +0x78: std::function, never set
	std::vector<UI_ELEMENT_STYLE> m_Frame;					// +0xA0 four pieces drawn top to bottom
	std::vector<std::shared_ptr<UIElement>> m_Buttons;		// +0xAC close button (UIButton)
	ULONGLONG m_ullMouseTime;								// +0xB8 last mouse event (1 ms apart)
	std::unique_ptr<UILabel> m_TitleLabel;					// +0xC0
	std::unique_ptr<UILayoutGroup> m_Layout;				// +0xC4 the command buttons
	// +0xC8: std::vector of shared_ptr, never filled
	std::shared_ptr<UIMsgBox> m_MsgBox;						// +0xD4 also in CNewUIManager::m_Popups
	std::shared_ptr<UIInputField> m_InputField;				// +0xDC never created (only zeroed by the constructor)
	ULONGLONG m_ullTick;									// +0xE8 Update tick (1 s)
};

#endif
