//////////////////////////////////////////////////////////////////////
// UICommandWindow.cpp
#include "stdafx.h"
#include "UICommandWindow.h"
#include "DllConsole.h"
#include "NewUIManager.h"
#include "UIRankingPanelV2.h"
#include "UIAddStats.h"
#include "UIDailyReward.h"
#include "UIItemBank.h"
#include "UIRender.h"
#include "CharacterInfo.h"
#include "FontRenderer.h"
#include "GameProtocol.h"
#include "Language.h"

// dump 10D8FB00: everything after the members needs the command window flag of CNewUIManager (the dump returns early)
UICommandWindow::UICommandWindow(float fX, float fY, float fScale, const std::string& strTitle)
{
	static const UI_ELEMENT_STYLE Frame[4] =	// dump 10E8DCE0 / 10E8DC50 / 10E8DD20 / 10E8DD10 / 10E8DC40 / 10E8DD30
	{
		{ 653.0f, 0.0f, 325.0f, 73.0f, 325.0f, 78.0f },
		{ 327.0f, 0.0f, 323.0f, 180.0f, 323.0f, 180.0f },
		{ 327.0f, 20.0f, 323.0f, 159.0f, 323.0f, 160.0f },
		{ 1.0f, 0.0f, 323.0f, 384.0f, 323.0f, 382.0f },
	};

	static const UI_ELEMENT_STYLE CloseStyle[UI_ELEMENT_STYLE_COUNT] =	// dump 10E8DC70 / 10E8DC60 / 10E8DC80 / 10E8DC90 / 10E8DCA0
	{
		{ 1000.0f, 0.0f, 20.0f, 20.0f, 20.0f, 20.0f },
		{ 980.0f, 0.0f, 20.0f, 20.0f, 20.0f, 20.0f },
		{ 1000.0f, 20.0f, 20.0f, 20.0f, 20.0f, 20.0f },
		{ 980.0f, 20.0f, 20.0f, 20.0f, 20.0f, 20.0f },
	};

	static const UI_ELEMENT_STYLE ButtonStyle[UI_ELEMENT_STYLE_COUNT] =	// dump 10E8DCC0 / 10E8DCF0 / 10E8DCB0 / 10E8DCD0 / 10E8DD00
	{
		{ 653.0f, 76.0f, 123.0f, 33.0f, 123.0f, 33.0f },
		{ 653.0f, 113.0f, 123.0f, 33.0f, 123.0f, 33.0f },
		{ 780.0f, 76.0f, 123.0f, 33.0f, 123.0f, 33.0f },
		{ 780.0f, 113.0f, 123.0f, 33.0f, 123.0f, 33.0f },
	};

	this->m_strTitle = strTitle;
	this->m_ullTick = GetTickCount64();

	if (gNewUIManager.m_btEnable[NEWUI_ENABLE_COMMAND_WINDOW] == 0)
	{
		return;
	}

	this->m_strName = strTitle;
	this->m_fX = fX;
	this->m_fY = fY;
	this->m_fScale = fScale;
	this->m_fWidth = 0.0f;
	this->m_fHeight = 0.0f;

	this->m_Frame.assign(Frame, Frame + 4);

	float fWidth = 0.0f;

	for (std::vector<UI_ELEMENT_STYLE>::iterator it = this->m_Frame.begin(); it != this->m_Frame.end(); it++)
	{
		fWidth = max(it->fWidth, fWidth);

		this->m_fHeight += it->fHeight;
	}

	this->m_fWidth = fWidth;

	float fPos[2];

	CUIRender::CenterPosition(fPos, this->m_fWidth, this->m_fHeight, this->m_fScale);

	this->m_fX = fPos[0];
	this->m_fY = fPos[1];
	this->m_fTitleHeight = this->m_Frame[0].fHeight;

	std::unique_ptr<UIButton> CloseButton(new UIButton(UI_FRAME_BITMAP, 270.0f, 45.0f, 20.0f, 20.0f, this->m_fScale, ""));	// dump 10D8AC90

	for (int n = 0; n < UI_ELEMENT_STYLE_COUNT; n++)
	{
		CloseButton->SetStyle(n, &CloseStyle[n]);
	}

	CloseButton->SetCallback([this]() { this->Close(); });	// dump 10D8EFB0

	this->m_Buttons.push_back(std::shared_ptr<UIElement>(std::move(CloseButton)));

	this->m_ullMouseTime = GetTickCount64();

	this->m_TitleLabel.reset(new UILabel(25.0f, 41.0f, 272.0f, 28.0f, this->m_fScale, strTitle, FONT_ALIGN_CENTER));	// dump 10D8FA30

	this->m_Layout.reset(new UILayoutGroup(5.0f, this->m_Frame[0].fHeight, 303.0f, this->m_fHeight - this->m_Frame[0].fHeight, this->m_fScale, 0, 1));	// dump 10D8B040

	this->m_Layout->SetSpacing(5.0f);
	this->m_Layout->SetPadding(0.0f, 0.0f, 10.0f, 0.0f);

	if (gNewUIManager.m_btEnable[NEWUI_ENABLE_RESET] != 0)
	{
		this->AddCommand(COMMAND_TEXT_RESET, ButtonStyle, [this]() { this->ConfirmReset(); });	// dump 10D91D10
	}

	if (gNewUIManager.m_btEnable[NEWUI_ENABLE_CLEAR_INVENTORY] != 0)
	{
		this->AddCommand(COMMAND_TEXT_CLEAR_INVENTORY, ButtonStyle, [this]() { this->ConfirmClearInventory(); });	// dump 10D91D00
	}

	if (gNewUIManager.m_btEnable[NEWUI_ENABLE_OFF_LEVEL] != 0)
	{
		this->AddCommand(COMMAND_TEXT_OFF_LEVEL, ButtonStyle, [this]() { this->ConfirmOffLevel(); });	// dump 10D91D90
	}

	if (gNewUIManager.m_btEnable[NEWUI_ENABLE_OFF_TRADE] != 0)
	{
		this->AddCommand(COMMAND_TEXT_OFF_TRADE, ButtonStyle, [this]() { this->ConfirmOffTrade(); });	// dump 10D91DC0
	}

	if (gNewUIManager.m_btEnable[NEWUI_ENABLE_EVENT_TIME] != 0)
	{
		this->AddCommand(COMMAND_TEXT_EVENT_TIME, ButtonStyle, [this]() { this->SendEventTime(); });	// dump 10D91D20
	}

	if (gNewUIManager.m_btEnable[NEWUI_ENABLE_ADD_STATS] != 0)
	{
		this->AddCommand(COMMAND_TEXT_ADD_STATS, ButtonStyle, [this]() { this->ToggleAddStats(); });	// dump 10D91CC0
	}

	if (gNewUIManager.m_btEnable[NEWUI_ENABLE_RANKING_PANEL] != 0)
	{
		this->AddCommand(COMMAND_TEXT_RANKING_PANEL, ButtonStyle, [this]() { this->ToggleRankingPanel(); });	// dump 10D91DA0
	}

	if (gNewUIManager.m_btEnable[NEWUI_ENABLE_ITEM_BANK] != 0)
	{
		this->AddCommand(COMMAND_TEXT_ITEM_BANK, ButtonStyle, [this]() { this->ToggleItemBank(); });	// dump 10D91CF0
	}

	if (gNewUIManager.m_btEnable[NEWUI_ENABLE_DAILY_REWARD] != 0)
	{
		this->AddCommand(COMMAND_TEXT_DAILY_REWARD, ButtonStyle, [this]() { this->ToggleDailyReward(); });	// dump 10D91DB0
	}

	this->UpdatePosition();

	std::string strText = gLanguage.GetText(LANGUAGE_COMMAND_WINDOW, COMMAND_TEXT_MSGBOX);

	this->m_MsgBox = std::make_shared<UIMsgBox>(COMMAND_WINDOW_MSGBOX_BITMAP, 250.0f, 250.0f, 280.0f, 90.0f, this->m_fScale, UI_MSGBOX_YES_NO, strText);	// dump 10DA5DF0

	gNewUIManager.m_Popups.push_back(this->m_MsgBox);
}

// dump 10D90BF0 / 10D908C0
UICommandWindow::~UICommandWindow()
{
}

// dump 10D90A50: a 123 x 33 button of the column
void UICommandWindow::AddCommand(int iText, const UI_ELEMENT_STYLE* lpStyle, std::function<void()> Callback)
{
	std::string strText = gLanguage.GetText(LANGUAGE_COMMAND_WINDOW, iText);

	std::shared_ptr<UIButton> Button = std::make_shared<UIButton>(UI_FRAME_BITMAP, 0.0f, 0.0f, COMMAND_WINDOW_BUTTON_WIDTH, COMMAND_WINDOW_BUTTON_HEIGHT, this->m_fScale, strText);

	for (int n = 0; n < UI_ELEMENT_STYLE_COUNT; n++)
	{
		Button->SetStyle(n, &lpStyle[n]);
	}

	Button->SetCallback(Callback);

	this->m_Layout->AddChild(Button);
}

// dump 10D914D0
bool UICommandWindow::Render()
{
	if (this->IsVisible() != false)
	{
		this->RenderFrame();

		if (this->m_Layout != NULL)
		{
			this->m_Layout->Render();
		}

		if (this->m_MsgBox->m_bOpen != false)
		{
			this->m_MsgBox->Render();
		}
	}

	return true;
}

// dump 10D91EF0: the pieces of the frame, the close button and the title; the main flag of a mouse on an interface is set
void UICommandWindow::RenderFrame()
{
	float fY = this->m_fY;

	const size_t iFrameCount = this->m_Frame.size();

	for (size_t n = 0; n < iFrameCount && n < this->m_Frame.size(); n++)
	{
		const UI_ELEMENT_STYLE* it = &this->m_Frame[n];
		float fHeight = it->fHeight * this->m_fScale;

		CUIRender::RenderImage(UI_FRAME_BITMAP, this->m_fX, fY, it->fWidth, it->fHeight, it->fU, it->fV, it->fUWidth, it->fVHeight, this->m_fScale);

		fY += fHeight;
	}

	this->RenderButtons();

	if (this->m_TitleLabel != NULL)
	{
		this->m_TitleLabel->Render();
	}

	*(BYTE*)MAIN_UI_MOUSE_FLAG = 1;
}

// dump 10D91FF0 (its three float arguments are not read)
void UICommandWindow::RenderButtons()
{
	const size_t iButtonCount = this->m_Buttons.size();

	for (size_t n = 0; n < iButtonCount && n < this->m_Buttons.size(); n++)
	{
		UIButton* lpButton = dynamic_cast<UIButton*>(this->m_Buttons[n].get());

		if (lpButton != NULL)
		{
			lpButton->Render();
		}
	}
}

// dump 10D91690
bool UICommandWindow::Update()
{
	if (GetTickCount64() - this->m_ullTick > COMMAND_WINDOW_UPDATE_TIME)
	{
		this->m_ullTick = GetTickCount64();
	}

	this->m_Layout->Update();
	return true;
}

// dump 10D91700: the message box first; then (1 ms apart) the close button, the command buttons and the drag of the title bar.
// The result is the mouse in the window for WM_LBUTTONDOWN, else 0.
bool UICommandWindow::UpdateMouseEvent(UINT uMsg, WPARAM wParam, LPARAM lParam)
{
	if (this->m_MsgBox->m_bOpen != false && this->m_MsgBox->UpdateMouseEvent(uMsg, wParam, lParam) != false)
	{
		return true;
	}

	if (GetTickCount64() - this->m_ullMouseTime < 1)
	{
		return false;
	}

	this->m_ullMouseTime = GetTickCount64();

	bool bResult = false;
	bool bClick = false;

	if (uMsg == WM_LBUTTONUP)
	{
		if (this->IsDragging() != false)
		{
			this->m_bDragging = false;
		}

		return false;
	}

	if (uMsg == WM_LBUTTONDOWN)
	{
		if (this->IsVisible() != false)
		{
			float fX = (float)gCharacterInfo.m_iMouseX;
			float fY = (float)gCharacterInfo.m_iMouseY;

			bResult = fX >= this->m_fX && this->m_fScale * this->m_fWidth + this->m_fX >= fX && fY >= this->m_fY && this->m_fScale * this->m_fHeight + this->m_fY >= fY;
		}

		const size_t iButtonCount = this->m_Buttons.size();

		for (size_t n = 0; n < iButtonCount && n < this->m_Buttons.size(); n++)
		{
			bool bClicked = this->m_Buttons[n]->Click(gCharacterInfo.m_iMouseX, gCharacterInfo.m_iMouseY, true, this->m_fX, this->m_fY);

			if (bClicked != false)
			{
				bClick = true;
			}

			this->m_Buttons[n]->SetState(bClicked != false ? UI_STATE_PRESSED : UI_STATE_NORMAL);
		}

		if (bClick != false)
		{
			return bResult;
		}

		UILayoutGroup* lpLayout = this->m_Layout.get();
		const size_t iChildCount = lpLayout->m_Children.size();

		for (size_t n = 0; n < iChildCount && n < lpLayout->m_Children.size(); n++)
		{
			UIElement* lpChild = lpLayout->m_Children[n].get();

			if (lpChild->m_iType == UI_ELEMENT_BUTTON)
			{
				if (lpChild->Click(gCharacterInfo.m_iMouseX, gCharacterInfo.m_iMouseY, true, this->m_fX, this->m_fY) != false)
				{
					bClick = true;

					lpLayout->m_Children[n]->SetState(UI_STATE_PRESSED);
				}
				else
				{
					lpLayout->m_Children[n]->SetState(UI_STATE_NORMAL);
				}
			}

			lpChild = lpLayout->m_Children[n].get();

			if (lpChild->m_iType == UI_ELEMENT_INPUT_FIELD && lpChild != NULL)
			{
				((UIInputField*)lpChild)->UpdateMouseEvent(WM_LBUTTONDOWN, wParam, lParam);
			}
		}

		if (bClick != false)
		{
			return bResult;
		}

		if (this->IsMouseInTitle() != false)
		{
			this->m_bDragging = true;
			this->m_fDragX = (float)gCharacterInfo.m_iMouseX - this->m_fX;
			this->m_fDragY = (float)gCharacterInfo.m_iMouseY - this->m_fY;
		}

		return bResult;
	}

	if (uMsg == WM_MOUSEMOVE)
	{
		if (this->IsDragging() != false)
		{
			if ((GetAsyncKeyState(VK_LBUTTON) & 0x8000) == 0)
			{
				this->m_bDragging = false;
			}

			float fWidth = this->m_fScale * this->m_fWidth;
			float fHeight = this->m_fScale * this->m_fHeight;
			float fScreenWidth = (float)*(int*)MAIN_WINDOW_WIDTH;
			float fScreenHeight = (float)*(int*)MAIN_WINDOW_HEIGHT;
			float fX = max(0.0f, (float)gCharacterInfo.m_iMouseX - this->m_fDragX);
			float fY = max(0.0f, (float)gCharacterInfo.m_iMouseY - this->m_fDragY);

			if (fWidth + fX > fScreenWidth)
			{
				fX = fScreenWidth - fWidth;
			}

			if (fHeight + fY > fScreenHeight)
			{
				fY = fScreenHeight - fHeight;
			}

			this->m_fX = fX;
			this->m_fY = fY;

			this->UpdatePosition();
		}

		UILayoutGroup* lpLayout = this->m_Layout.get();
		const size_t iChildCount = lpLayout->m_Children.size();

		for (size_t n = 0; n < iChildCount && n < lpLayout->m_Children.size(); n++)
		{
			bool bHover = lpLayout->m_Children[n]->IsMouseOver(gCharacterInfo.m_iMouseX, gCharacterInfo.m_iMouseY);

			lpLayout->m_Children[n]->SetState(bHover != false ? UI_STATE_HOVER : UI_STATE_NORMAL);
		}

		gDllConsole.SetTitle(DLLCONSOLE_MOUSE_TEXT, gCharacterInfo.m_iMouseX, gCharacterInfo.m_iMouseY);	// dump 10D91A7F (10E8DA6C)
		return false;
	}

	return false;
}

// dump 10D916E0
bool UICommandWindow::UpdateKeyEvent(UINT uMsg, WPARAM wParam, LPARAM lParam)
{
	if (this->m_InputField != NULL)
	{
		this->m_InputField->UpdateKeyEvent(uMsg, wParam, lParam);
	}

	return true;
}

// dump 10D8DBC0
float UICommandWindow::GetLayerDepth()
{
	return 0.0f;
}

// dump 10D91280: the controls follow the window (the dump also copies the title text and drops the copy)
bool UICommandWindow::UpdatePosition()
{
	const size_t iButtonCount = this->m_Buttons.size();

	for (size_t n = 0; n < iButtonCount && n < this->m_Buttons.size(); n++)
	{
		UIButton* lpButton = dynamic_cast<UIButton*>(this->m_Buttons[n].get());

		if (lpButton != NULL)
		{
			lpButton->SetPosition(this->m_fX, this->m_fY);
		}
	}

	if (this->m_TitleLabel != NULL)
	{
		this->m_TitleLabel->SetPosition(this->m_fX, this->m_fY);
	}

	if (this->m_InputField != NULL)
	{
		this->m_InputField->SetPosition(this->m_fX, this->m_fY);
	}

	if (this->m_Layout != NULL)
	{
		this->m_Layout->SetPosition(this->m_fX, this->m_fY);
		this->m_Layout->Layout();
	}

	return false;
}

// dump 10D91160
bool UICommandWindow::IsInputActive()
{
	return this->m_InputField != NULL && this->m_InputField->m_bFocus != false;
}

// local part of 10D91510 / 10D90F40 / 10D90C20 / 10D90D30: the Yes / No box with a text of the section
void UICommandWindow::OpenMsgBox(int iText, std::function<void(bool)> Callback)
{
	this->m_MsgBox->m_iType = UI_MSGBOX_YES_NO;
	this->m_MsgBox->CreateButtons();
	this->m_MsgBox->SetText(gLanguage.GetText(LANGUAGE_COMMAND_WINDOW, iText));
	this->m_MsgBox->SetCallback(Callback);
	this->m_MsgBox->m_bOpen = true;
}

// dump 10D91510: the callback (10D91CD0) keeps a shared_ptr of the window, as the dump
void UICommandWindow::ConfirmReset()
{
	this->m_MsgBox->m_iType = UI_MSGBOX_YES_NO;
	this->m_MsgBox->CreateButtons();

	UIMsgBox* lpMsgBox = this->m_MsgBox.get();
	std::string strText = gLanguage.GetText(LANGUAGE_COMMAND_WINDOW, COMMAND_TEXT_CONFIRM_RESET);

	lpMsgBox->SetText(strText);

	std::shared_ptr<CNewUIObj> Self = this->shared_from_this();

	this->m_MsgBox->SetCallback([Self](bool bOk) { if (bOk != false) { gGameProtocol.CGCustomMenuSend(CUSTOM_MENU_RESET); } });
	this->m_MsgBox->m_bOpen = true;
}

// dump 10D90F40 (callback 10D91D70)
void UICommandWindow::ConfirmClearInventory()
{
	this->OpenMsgBox(COMMAND_TEXT_CONFIRM_CLEAR_INVENTORY, [](bool bOk) { if (bOk != false) { gGameProtocol.CGCustomMenuSend(CUSTOM_MENU_CLEAR_INVENTORY); } });
}

// dump 10D90C20 (callback 10D91D50)
void UICommandWindow::ConfirmOffLevel()
{
	this->OpenMsgBox(COMMAND_TEXT_CONFIRM_OFF_LEVEL, [](bool bOk) { if (bOk != false) { gGameProtocol.CGCustomMenuSend(CUSTOM_MENU_OFF_LEVEL); } });
}

// dump 10D90D30 (callback 10D91D30)
void UICommandWindow::ConfirmOffTrade()
{
	this->OpenMsgBox(COMMAND_TEXT_CONFIRM_OFF_TRADE, [](bool bOk) { if (bOk != false) { gGameProtocol.CGCustomMenuSend(CUSTOM_MENU_OFF_TRADE); } });
}

// dump 10D91150
void UICommandWindow::SendEventTime()
{
	gGameProtocol.CGCustomMenuSend(CUSTOM_MENU_EVENT_TIME);
}

// local part of 10D90E40 / 10D913D0 / 10D91180 / 10D91050: shows / hides a window; when it is shown the command window (not
// the shown window, as the dump) goes to the front
void UICommandWindow::ToggleWindow(CNewUIObj* lpWindow)
{
	if (gNewUIManager.m_btEnable[NEWUI_ENABLE_COMMAND_WINDOW] == 0)
	{
		return;
	}

	if (lpWindow == NULL)
	{
		return;	// No registered instance is available for this selection; retain the existing null guard.
	}

	bool bVisible = lpWindow->IsVisible();

	if (bVisible != false)
	{
		lpWindow->m_bDragging = false;
	}

	lpWindow->m_bVisible = bVisible == false;
	lpWindow->UpdatePosition();
}

// dump 10D90E40 (CNewUIManager +0x24)
void UICommandWindow::ToggleAddStats()
{
	if (gNewUIManager.m_btEnable[NEWUI_ENABLE_COMMAND_WINDOW] == 0)
	{
		return;
	}

	CNewUIObj* lpWindow = gNewUIManager.m_AddStats.get();

	if (lpWindow == NULL)
	{
		return;
	}

	this->ToggleWindow(lpWindow);

	lpWindow = gNewUIManager.m_AddStats.get();

	if (lpWindow != NULL && lpWindow->IsVisible() != false)
	{
		gNewUIManager.BringToFront(this->shared_from_this());
	}
}

// dump 10D913D0 (CNewUIManager +0x1C)
void UICommandWindow::ToggleRankingPanel()
{
	if (gNewUIManager.m_btEnable[NEWUI_ENABLE_COMMAND_WINDOW] == 0)
	{
		return;
	}

	CNewUIObj* lpWindow = gNewUIManager.m_RankingPanel.get();

	if (lpWindow == NULL)
	{
		return;
	}

	this->ToggleWindow(lpWindow);

	lpWindow = gNewUIManager.m_RankingPanel.get();

	if (lpWindow != NULL && lpWindow->IsVisible() != false)
	{
		gNewUIManager.BringToFront(this->shared_from_this());
	}
}

// dump 10D91180 (CNewUIManager +0x2C)
void UICommandWindow::ToggleItemBank()
{
	if (gNewUIManager.m_btEnable[NEWUI_ENABLE_COMMAND_WINDOW] == 0)
	{
		return;
	}

	CNewUIObj* lpWindow = gNewUIManager.m_ItemBank.get();

	if (lpWindow == NULL)
	{
		return;
	}

	this->ToggleWindow(lpWindow);

	lpWindow = gNewUIManager.m_ItemBank.get();

	if (lpWindow != NULL && lpWindow->IsVisible() != false)
	{
		gNewUIManager.BringToFront(this->shared_from_this());
	}
}

// dump 10D91050 (CNewUIManager +0x34)
void UICommandWindow::ToggleDailyReward()
{
	if (gNewUIManager.m_btEnable[NEWUI_ENABLE_COMMAND_WINDOW] == 0)
	{
		return;
	}

	CNewUIObj* lpWindow = gNewUIManager.m_DailyReward.get();

	if (lpWindow == NULL)
	{
		return;
	}

	this->ToggleWindow(lpWindow);

	lpWindow = gNewUIManager.m_DailyReward.get();

	if (lpWindow != NULL && lpWindow->IsVisible() != false)
	{
		gNewUIManager.BringToFront(this->shared_from_this());
	}
}
