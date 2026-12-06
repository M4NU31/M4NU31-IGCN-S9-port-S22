//////////////////////////////////////////////////////////////////////
// UIRankingPanelV2.cpp
#include "stdafx.h"
#include "UIRankingPanelV2.h"
#include "DllConsole.h"
#include "NewUIManager.h"
#include "UIRender.h"
#include "CharacterInfo.h"
#include "FontRenderer.h"
#include "GameProtocol.h"
#include "ReconnectSystem.h"
#include "Language.h"

BYTE g_btRankingResetsColumn = 0;

// dump 10E8E9D0 / 10E8EA70 / 10E8E9E0 (10DAD889..10DAD8D5): backgrounds of the even / odd rows
static const UI_ELEMENT_STYLE g_RowStyle[2] =
{
	{ 7.0f, 847.0f, 600.0f, 20.0f, 600.0f, 25.0f },
	{ 7.0f, 867.0f, 600.0f, 20.0f, 600.0f, 25.0f },
};

// dump 10DA72A0
UIRankingPanelV2::UIRankingPanelV2(float fX, float fY, float fScale, const std::string& strTitle)
{
	static const UI_ELEMENT_STYLE TabStyle[UI_ELEMENT_STYLE_COUNT] =	// dump 10DA7466..10DA7558
	{
		{ 828.0f, 20.0f, 160.0f, 35.0f, 160.0f, 35.0f },
		{ 828.0f, 105.0f, 160.0f, 35.0f, 160.0f, 35.0f },
		{ 828.0f, 146.0f, 160.0f, 35.0f, 160.0f, 35.0f },
		{ 828.0f, 63.0f, 160.0f, 35.0f, 160.0f, 35.0f },
	};

	static const UI_ELEMENT_STYLE Frame[2] =	// dump 10DA7562..10DA7639
	{
		{ 0.0f, 0.0f, 827.0f, 82.0f, 827.0f, 82.0f },
		{ 0.0f, 83.0f, 827.0f, 725.0f, 827.0f, 725.0f },
	};

	static const UI_ELEMENT_STYLE CloseStyle[UI_ELEMENT_STYLE_COUNT] =	// dump 10DA7720..10DA7785
	{
		{ 859.0f, 191.0f, 30.0f, 30.0f, 30.0f, 30.0f },
		{ 829.0f, 191.0f, 30.0f, 30.0f, 30.0f, 30.0f },
		{ 859.0f, 221.0f, 30.0f, 30.0f, 30.0f, 30.0f },
		{ 829.0f, 221.0f, 30.0f, 30.0f, 30.0f, 30.0f },
	};

	static const UI_ELEMENT_STYLE HeaderStyle = { 7.0f, 820.0f, 600.0f, 25.0f, 600.0f, 30.0f };	// dump 10E8E9F0 / 10DA833B

	this->m_strName = strTitle;
	this->m_strTitle = strTitle;
	this->m_ullTick = GetTickCount64();

	memcpy(this->m_TabStyle, TabStyle, sizeof(this->m_TabStyle));

	this->m_fX = fX;
	this->m_fY = fY;
	this->m_fScale = fScale;
	this->m_fWidth = 0.0f;
	this->m_fHeight = 0.0f;

	this->m_Frame.assign(Frame, Frame + 2);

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

	std::unique_ptr<UIButton> CloseButton(new UIButton(RANKING_PANEL_BITMAP, 737.0f, 37.0f, 30.0f, 30.0f, this->m_fScale, ""));	// dump 10D8AC90

	for (int n = 0; n < UI_ELEMENT_STYLE_COUNT; n++)
	{
		CloseButton->SetStyle(n, &CloseStyle[n]);
	}

	CloseButton->SetCallback([this]() { this->Close(); });	// dump 10D8EFB0

	this->m_Buttons.push_back(std::shared_ptr<UIElement>(std::move(CloseButton)));

	this->m_ullMouseTime = GetTickCount64();

	this->m_DropDown = std::make_shared<UIDropDown>(13.0f, 105.0f, 178.0f, 25.0f, this->m_fScale);	// dump 10D98170

	this->m_TitleLabel.reset(new UILabel(33.0f, 32.0f, 765.0f, 39.0f, this->m_fScale, strTitle, FONT_ALIGN_CENTER));	// dump 10D8AEC0

	this->m_TitleLabel->m_fColor[0] = 198.0f;
	this->m_TitleLabel->m_fColor[1] = 157.0f;
	this->m_TitleLabel->m_fColor[2] = 0.0f;

	this->m_SubtitleLabel.reset(new UILabel(13.0f, 85.0f, 804.0f, 48.0f, this->m_fScale, gLanguage.GetText(LANGUAGE_RANKING_PANEL, RANKING_TEXT_SUBTITLE), FONT_ALIGN_CENTER));	// dump 10D8FA30

	this->m_SubtitleLabel->m_fColor[0] = 198.0f;
	this->m_SubtitleLabel->m_fColor[1] = 157.0f;
	this->m_SubtitleLabel->m_fColor[2] = 0.0f;

	this->m_TabLayout.reset(new UILayoutGroup(13.0f, 153.0f, 178.0f, 630.0f, this->m_fScale, 0, 1));	// dump 10D8B040

	this->m_TabLayout->SetSpacing(0.0f);
	this->m_TabLayout->SetPadding(0.0f, 0.0f, 0.0f, 0.0f);

	this->AddTab(RANKING_TEXT_TAB_PLAYERS, [this]() { this->ShowPlayers(); });	// dump 10DB3950
	this->AddTab(RANKING_TEXT_TAB_ARCA_BATTLE, [this]() { this->ShowArcaBattle(); });	// dump 10DB3980
	this->AddTab(RANKING_TEXT_TAB_BLOOD_CASTLE, [this]() { this->ShowBloodCastle(); });	// dump 10DB3900
	this->AddTab(RANKING_TEXT_TAB_CASTLE_SIEGE_KILLS, [this]() { this->ShowCastleSiegeKills(); });
	this->AddTab(RANKING_TEXT_TAB_CASTLE_SIEGE_TIME, [this]() { this->ShowCastleSiegeTime(); });	// dump 10DB38D0
	this->AddTab(RANKING_TEXT_TAB_CHAOS_CASTLE, [this]() { this->ShowChaosCastle(); });	// dump 10DB38E0
	this->AddTab(RANKING_TEXT_TAB_DEVIL_SQUARE, [this]() { this->ShowDevilSquare(); });	// dump 10DB3960
	this->AddTab(RANKING_TEXT_TAB_ILLUSION_TEMPLE, [this]() { this->ShowIllusionTemple(); });	// dump 10DB3940
	this->AddTab(RANKING_TEXT_TAB_LAST_MAN_STANDING, [this]() { this->ShowLastManStanding(); });	// dump 10DB3910

	this->m_RowLayout.reset(new UILayoutGroup(206.0f, 150.0f, 604.0f, 589.0f, this->m_fScale, 0, 1));	// dump 10D8B040

	this->m_RowLayout->SetSpacing(0.0f);
	this->m_RowLayout->SetPadding(0.0f, 0.0f, 0.0f, 0.0f);

	this->m_HeaderRow = std::make_shared<UILayoutGroup>(0.0f, 0.0f, RANKING_PANEL_ROW_WIDTH, RANKING_PANEL_HEADER_HEIGHT, this->m_fScale, 1, 1);	// dump 10D9A4D0

	this->m_HeaderRow->SetSpacing(0.0f);
	this->m_HeaderRow->SetPadding(0.0f, 0.0f, 0.0f, 0.0f);
	this->m_HeaderRow->SetBackground(HeaderStyle, RANKING_PANEL_BITMAP);

	this->m_Buttons.push_back(this->m_DropDown->m_Button);

	this->ShowPlayers();
	this->UpdateLayout();

	std::string strText = gLanguage.GetText(LANGUAGE_RANKING_PANEL, RANKING_TEXT_CONFIRM);

	this->m_MsgBox = std::make_shared<UIMsgBox>(RANKING_PANEL_MSGBOX_BITMAP, 250.0f, 250.0f, 280.0f, 90.0f, this->m_fScale, UI_MSGBOX_YES_NO, strText);	// dump 10DA5DF0

	gNewUIManager.m_Popups.push_back(this->m_MsgBox);
}

// dump 10DA8EC0 / 10DA89A0
UIRankingPanelV2::~UIRankingPanelV2()
{
}

// dump 10DA8BE0: a 160 x 35 tab of the column; callback 10DB3840 disables the old tab, selects the captured shared tab, then
// invokes the handler. GCSettingsRecv clears ranking button callbacks before retirement; process unload remains unverified.
void UIRankingPanelV2::AddTab(int iText, std::function<void()> Handler)
{
	std::string strText = gLanguage.GetText(LANGUAGE_RANKING_PANEL, iText);

	std::shared_ptr<UIButton> Button = std::make_shared<UIButton>(RANKING_PANEL_BITMAP, 0.0f, 0.0f, RANKING_PANEL_TAB_WIDTH, RANKING_PANEL_TAB_HEIGHT, this->m_fScale, strText);

	for (int n = 0; n < UI_ELEMENT_STYLE_COUNT; n++)
	{
		Button->SetStyle(n, &this->m_TabStyle[n]);
	}

	std::shared_ptr<UIButton> Tab = Button;

	Button->SetCallback([this, Tab, Handler]()
	{
		if (this->m_SelectedTab != NULL)
		{
			this->m_SelectedTab->SetState(UI_STATE_DISABLED);
		}

		this->m_SelectedTab = Tab;
		this->m_SelectedTab->SetState(UI_STATE_NORMAL);

		Handler();
	});

	this->m_TabLayout->AddChild(Button);
	this->m_Buttons.push_back(Button);
}

// dump 10DB2DA0
bool UIRankingPanelV2::Render()
{
	if (this->IsVisible() != false)
	{
		this->RenderFrame();

		this->m_RowLayout->Render();
		this->m_TabLayout->Render();

		if (this->m_MsgBox->m_bOpen != false)
		{
			this->m_MsgBox->Render();
		}

		this->m_DropDown->Render();
	}

	return true;
}

// dump 10DB3AE0: the pieces of the frame, the buttons, the title and the subtitle; the main flag of a mouse on an interface is
// set
void UIRankingPanelV2::RenderFrame()
{
	float fY = this->m_fY;

	for (std::vector<UI_ELEMENT_STYLE>::iterator it = this->m_Frame.begin(); it != this->m_Frame.end(); it++)
	{
		CUIRender::RenderImage(RANKING_PANEL_BITMAP, this->m_fX, fY, it->fWidth, it->fHeight, it->fU, it->fV, it->fUWidth, it->fVHeight, this->m_fScale);

		fY += it->fHeight * this->m_fScale;
	}

	this->RenderButtons();

	if (this->m_TitleLabel != NULL)
	{
		this->m_TitleLabel->Render();
	}

	if (this->m_SubtitleLabel != NULL)
	{
		this->m_SubtitleLabel->Render();
	}

	*(BYTE*)MAIN_UI_MOUSE_FLAG = 1;
}

// dump 10DB3BF0 (its three float arguments are not read)
void UIRankingPanelV2::RenderButtons()
{
	for (std::vector<std::shared_ptr<UIElement>>::iterator it = this->m_Buttons.begin(); it != this->m_Buttons.end(); it++)
	{
		glPushAttrib(GL_ALL_ATTRIB_BITS);	// 0xFFFFF

		UIButton* lpButton = dynamic_cast<UIButton*>(it->get());

		if (lpButton != NULL)
		{
			lpButton->Render();
		}

		glPopAttrib();
	}
}

// dump 10D8DFA0 (shared with UIAddStats)
bool UIRankingPanelV2::Update()
{
	if (this->IsVisible() == false)
	{
		return false;
	}

	if (GetTickCount64() - this->m_ullTick > RANKING_PANEL_UPDATE_TIME)
	{
		this->m_ullTick = GetTickCount64();
	}

	return true;
}

// dump 10DB3140: the message box first (its result is dropped); then, 13 ms apart, the wheel scrolls the rows, a click goes to
// the drop down list, then to the buttons (the selected tab is skipped) and the title bar. The result is the mouse in the window
// for WM_LBUTTONDOWN, true for the wheel on the rows and the clicks taken by the drop down list.
bool UIRankingPanelV2::UpdateMouseEvent(UINT uMsg, WPARAM wParam, LPARAM lParam)
{
	if (this->IsVisible() == false)
	{
		return false;
	}

	if (this->m_MsgBox->m_bOpen != false)
	{
		this->m_MsgBox->UpdateMouseEvent(uMsg, wParam, lParam);
		return false;
	}

	if (GetTickCount64() - this->m_ullMouseTime < RANKING_PANEL_MOUSE_DELAY)
	{
		return false;
	}

	this->m_ullMouseTime = GetTickCount64();

	bool bResult = false;
	bool bClick = false;

	if (uMsg == WM_MOUSEWHEEL)
	{
		if (this->m_RowLayout->IsMouseOver(gCharacterInfo.m_iMouseX, gCharacterInfo.m_iMouseY) == false)
		{
			return false;
		}

		short sDelta = (short)HIWORD(wParam);

		if (sDelta > 0)
		{
			this->m_RowLayout->Scroll(-RANKING_PANEL_SCROLL);
		}
		else if (sDelta < 0)
		{
			this->m_RowLayout->Scroll(RANKING_PANEL_SCROLL);
		}
		else
		{
			return true;
		}

		this->m_RowLayout->LayoutRange(this->m_RowLayout->m_iScroll, (int)this->m_RowLayout->m_Children.size());
		return true;
	}

	if (uMsg == WM_LBUTTONDOWN)
	{
		if (this->m_DropDown->UpdateMouseEvent(uMsg, wParam, lParam) != false)
		{
			return true;
		}

		if (this->IsVisible() != false)
		{
			float fX = (float)gCharacterInfo.m_iMouseX;
			float fY = (float)gCharacterInfo.m_iMouseY;

			bResult = fX >= this->m_fX && this->m_fScale * this->m_fWidth + this->m_fX >= fX && fY >= this->m_fY && this->m_fScale * this->m_fHeight + this->m_fY >= fY;
		}

		const size_t iButtonCount = this->m_Buttons.size();

		for (size_t n = 0; n < iButtonCount && n < this->m_Buttons.size(); n++)
		{
			if (this->m_Buttons[n] == this->m_SelectedTab)
			{
				continue;
			}

			if (this->m_Buttons[n]->Click(gCharacterInfo.m_iMouseX, gCharacterInfo.m_iMouseY, true, this->m_fX, this->m_fY) != false)
			{
				bClick = true;

				this->m_Buttons[n]->SetState(UI_STATE_PRESSED);
			}
			else if (this->m_Buttons[n] != this->m_SelectedTab)
			{
				this->m_Buttons[n]->SetState(UI_STATE_NORMAL);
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

	if (uMsg == WM_LBUTTONUP)
	{
		if (this->IsDragging() != false)
		{
			this->m_bDragging = false;
		}

		return false;
	}

	if (uMsg == WM_MOUSEMOVE)
	{
		if (this->m_DropDown->UpdateMouseEvent(uMsg, wParam, lParam) == false)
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

				this->UpdateLayout();
			}
			else
			{
				const size_t iButtonCount = this->m_Buttons.size();

				for (size_t n = 0; n < iButtonCount && n < this->m_Buttons.size(); n++)
				{
					if (this->m_Buttons[n]->IsMouseOver(gCharacterInfo.m_iMouseX, gCharacterInfo.m_iMouseY) != false)
					{
						this->m_Buttons[n]->SetState(UI_STATE_HOVER);
					}
					else if (this->m_Buttons[n] != this->m_SelectedTab)
					{
						this->m_Buttons[n]->SetState(UI_STATE_NORMAL);
					}
				}
			}
		}

		gDllConsole.SetTitle(DLLCONSOLE_MOUSE_TEXT, gCharacterInfo.m_iMouseX, gCharacterInfo.m_iMouseY);	// dump 10DB34F5 (10E8E738)
		return false;
	}

	return false;
}

// dump 10DB3130
bool UIRankingPanelV2::UpdateKeyEvent(UINT uMsg, WPARAM wParam, LPARAM lParam)
{
	return true;
}

// dump 10D8DBC0
float UIRankingPanelV2::GetLayerDepth()
{
	return 0.0f;
}

// dump 10DB1EF0: after a show / hide (the window is not moved): the tabs lose their state, the Players tab is filled again
// (C1 FA:21) and the window goes to the front
bool UIRankingPanelV2::UpdatePosition()
{
	this->ResetTabs();
	this->ShowPlayers();

	gNewUIManager.BringToFront(this->shared_from_this());

	this->m_DropDown->Layout();
	return false;
}

// dump 10D24770
bool UIRankingPanelV2::IsInputActive()
{
	return false;
}

// dump 10DAE320: the controls follow the window (the drop down list is laid out through its list, 10DA3040 inlined)
void UIRankingPanelV2::UpdateLayout()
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

	if (this->m_SubtitleLabel != NULL)
	{
		this->m_SubtitleLabel->SetPosition(this->m_fX, this->m_fY);
	}

	if (this->m_RowLayout != NULL)
	{
		this->m_RowLayout->SetPosition(this->m_fX, this->m_fY);
		this->m_RowLayout->LayoutRange(0, (int)this->m_RowLayout->m_Children.size());
	}

	if (this->m_TabLayout != NULL)
	{
		this->m_TabLayout->SetPosition(this->m_fX, this->m_fY);
		this->m_TabLayout->LayoutRange(0, (int)this->m_TabLayout->m_Children.size());
	}

	if (this->m_DropDown != NULL)
	{
		this->m_DropDown->SetPosition(this->m_fX, this->m_fY);
		this->m_DropDown->Layout();
	}
}

// dump 10DB3100
void UIRankingPanelV2::ResetTabs()
{
	for (std::vector<std::shared_ptr<UIElement>>::iterator it = this->m_Buttons.begin(); it != this->m_Buttons.end(); it++)
	{
		(*it)->SetState(UI_STATE_NORMAL);
	}
}

// dump 10DB0730
void UIRankingPanelV2::ClearRows(bool bKeepHeader)
{
	if (this->m_RowLayout != NULL)
	{
		this->m_RowLayout->Clear(bKeepHeader);
	}
}

// local part of the tab handlers: a column title of the header row (make_shared<UILabel> 10D9A260, 30 px high)
void UIRankingPanelV2::AddHeader(int iText, float fWidth, int iAlign)
{
	std::shared_ptr<UILabel> Label = std::make_shared<UILabel>(0.0f, 0.0f, fWidth, RANKING_PANEL_HEADER_HEIGHT, this->m_fScale, gLanguage.GetText(LANGUAGE_RANKING_PANEL, iText), iAlign);

	this->m_HeaderRow->AddChild(Label);
}

// local part of 10DAEC20 / 10DAFF20 / 10DB0750 / 10DB0C60: items "<text> 1".."<text> iCount" with the values 0..iCount - 1
void UIRankingPanelV2::AddEventLevels(int iText, int iCount)
{
	for (int n = 0; n < iCount; n++)
	{
		this->m_DropDown->AddItem(n, gLanguage.GetText(LANGUAGE_RANKING_PANEL, iText) + " " + std::to_string(n + 1));
	}
}

// dump 10DB1FC0: rank, name, class, level, resets (g_btRankingResetsColumn) and map; the drop down list has "All" (C1 FA:21)
// and the 16 classes (C1 FA:22)
void UIRankingPanelV2::ShowPlayers()
{
	static const int ClassText[MAX_RANKING_PLAYER_CLASS] =	// dump 10DB263E..10DB2BA8: main texts of the classes
	{
		0x14, 0x15, 0x16, 0x17, 0x18, 0x697, 0xC4E, 0x11EC, 0x14F8, 0x1596, 0x169A, 0x171A, 0x1723, 0x17AA, 0x19FC, 0x1A92,
	};

	this->m_HeaderRow->Clear(false);
	this->ClearRows(false);

	bool bResets = g_btRankingResetsColumn != 0;

	float fWidth = (bResets != false) ? 0.0f : RANKING_PANEL_RESETS_WIDTH;

	this->AddHeader(RANKING_TEXT_RANK, 67.0f, FONT_ALIGN_CENTER);
	this->AddHeader(RANKING_TEXT_PLAYER_NAME, 110.0f + fWidth, FONT_ALIGN_LEFT);
	this->AddHeader(RANKING_TEXT_PLAYER_CLASS, 110.0f + fWidth, FONT_ALIGN_CENTER);
	this->AddHeader(RANKING_TEXT_LEVEL, 110.0f, FONT_ALIGN_CENTER);

	if (bResets != false)
	{
		this->AddHeader(RANKING_TEXT_RESETS, 110.0f, FONT_ALIGN_CENTER);
	}

	this->AddHeader(RANKING_TEXT_MAP, 67.0f + fWidth, FONT_ALIGN_LEFT);

	this->m_RowLayout->AddChild(this->m_HeaderRow);

	this->m_DropDown->Clear();
	this->m_DropDown->AddItem(RANKING_PLAYER_ALL_CLASSES, gLanguage.GetText(LANGUAGE_RANKING_PANEL, RANKING_TEXT_ALL));

	for (int n = 0; n < MAX_RANKING_PLAYER_CLASS; n++)
	{
		this->m_DropDown->AddItem(n, CLanguage::GetMainTextUtf8(ClassText[n]));
	}

	this->m_DropDown->Select(RANKING_PLAYER_ALL_CLASSES);
	this->m_DropDown->SetCallback([this]() { this->SelectPlayerClass(); });	// lambda 10E8E8D0

	gGameProtocol.CGPlayerRankingSend();

	this->UpdateLayout();
}

// dump 10DAE4A0
void UIRankingPanelV2::ShowArcaBattle()
{
	this->m_HeaderRow->Clear(false);
	this->ClearRows(false);

	this->AddHeader(RANKING_TEXT_SERVER, 67.0f, FONT_ALIGN_CENTER);
	this->AddHeader(RANKING_TEXT_NAME, 110.0f, FONT_ALIGN_CENTER);
	this->AddHeader(RANKING_TEXT_GUILD, 110.0f, FONT_ALIGN_CENTER);
	this->AddHeader(RANKING_TEXT_CLASS, 110.0f, FONT_ALIGN_CENTER);
	this->AddHeader(RANKING_TEXT_KILLS, 110.0f, FONT_ALIGN_CENTER);
	this->AddHeader(RANKING_TEXT_DEATHS, 67.0f, FONT_ALIGN_CENTER);

	this->m_RowLayout->AddChild(this->m_HeaderRow);

	this->m_DropDown->Clear();
	this->m_DropDown->AddItem(0, gLanguage.GetText(LANGUAGE_RANKING_PANEL, RANKING_TEXT_ALL));
	this->m_DropDown->Select(0);
	this->m_DropDown->SetCallback([]() {});	// lambda 10E8E8EC (10D588C0)

	gGameProtocol.CGEventRankingSend(EVENT_RANKING_ARCA_BATTLE, 0);

	this->UpdateLayout();
}

// dump 10DAEC20: the request is level 0 while the list selects the seventh level (as the dump)
void UIRankingPanelV2::ShowBloodCastle()
{
	this->m_HeaderRow->Clear(false);
	this->ClearRows(false);

	this->AddHeader(RANKING_TEXT_PLAYER_NAME, 151.0f, FONT_ALIGN_CENTER);
	this->AddHeader(RANKING_TEXT_BC_CLASS, 151.0f, FONT_ALIGN_CENTER);
	this->AddHeader(RANKING_TEXT_PLAY_COUNT, 151.0f, FONT_ALIGN_CENTER);
	this->AddHeader(RANKING_TEXT_POINTS, 151.0f, FONT_ALIGN_CENTER);

	this->m_RowLayout->AddChild(this->m_HeaderRow);

	gGameProtocol.CGEventRankingSend(EVENT_RANKING_BLOOD_CASTLE, 0);

	this->UpdateLayout();

	this->m_DropDown->Clear();

	this->AddEventLevels(RANKING_TEXT_BLOOD_CASTLE, MAX_RANKING_EVENT_LEVEL);

	this->m_DropDown->SetCallback([this]() { this->SelectEventLevel(EVENT_RANKING_BLOOD_CASTLE); });	// lambda 10E8E908 (10DB38F0)
	this->m_DropDown->Select(RANKING_SELECTED_LEVEL);
}

// dump 10DAF240
void UIRankingPanelV2::ShowCastleSiegeKills()
{
	this->m_HeaderRow->Clear(false);
	this->ClearRows(false);

	this->AddHeader(RANKING_TEXT_NAME, 110.0f, FONT_ALIGN_CENTER);
	this->AddHeader(RANKING_TEXT_GUILD, 110.0f, FONT_ALIGN_CENTER);
	this->AddHeader(RANKING_TEXT_CLASS, 110.0f, FONT_ALIGN_CENTER);
	this->AddHeader(RANKING_TEXT_KILLS, 110.0f, FONT_ALIGN_CENTER);
	this->AddHeader(RANKING_TEXT_DEATHS, 110.0f, FONT_ALIGN_CENTER);

	this->m_RowLayout->AddChild(this->m_HeaderRow);

	this->m_DropDown->Clear();
	this->m_DropDown->AddItem(0, gLanguage.GetText(LANGUAGE_RANKING_PANEL, RANKING_TEXT_ALL));
	this->m_DropDown->SetCallback([]() {});	// lambda 10E8E924 (10D588C0)

	gGameProtocol.CGEventRankingSend(EVENT_RANKING_CASTLE_SIEGE_KILLS, 0);

	this->UpdateLayout();

	this->m_DropDown->Select(0);
}

// dump 10DAF8B0
void UIRankingPanelV2::ShowCastleSiegeTime()
{
	this->m_HeaderRow->Clear(false);
	this->ClearRows(false);

	this->AddHeader(RANKING_TEXT_NAME, 110.0f, FONT_ALIGN_CENTER);
	this->AddHeader(RANKING_TEXT_GUILD, 110.0f, FONT_ALIGN_CENTER);
	this->AddHeader(RANKING_TEXT_CLASS, 110.0f, FONT_ALIGN_CENTER);
	this->AddHeader(RANKING_TEXT_CROWN_TIME, 110.0f, FONT_ALIGN_CENTER);
	this->AddHeader(RANKING_TEXT_SWITCH_TIME, 110.0f, FONT_ALIGN_CENTER);

	this->m_RowLayout->AddChild(this->m_HeaderRow);

	this->m_DropDown->Clear();
	this->m_DropDown->AddItem(0, gLanguage.GetText(LANGUAGE_RANKING_PANEL, RANKING_TEXT_ALL));
	this->m_DropDown->SetCallback([]() {});	// lambda 10E8E940 (10D588C0)
	this->m_DropDown->Select(0);

	gGameProtocol.CGEventRankingSend(EVENT_RANKING_CASTLE_SIEGE_TIME, 0);

	this->UpdateLayout();
}

// dump 10DAFF20
void UIRankingPanelV2::ShowChaosCastle()
{
	this->m_HeaderRow->Clear(false);
	this->ClearRows(false);

	this->AddHeader(RANKING_TEXT_NAME, 150.0f, FONT_ALIGN_CENTER);
	this->AddHeader(RANKING_TEXT_CLASS, 150.0f, FONT_ALIGN_CENTER);
	this->AddHeader(RANKING_TEXT_PVP_KILLS, 76.0f, FONT_ALIGN_CENTER);
	this->AddHeader(RANKING_TEXT_PVE_KILLS, 76.0f, FONT_ALIGN_CENTER);
	this->AddHeader(RANKING_TEXT_EXPERIENCE, 76.0f, FONT_ALIGN_CENTER);
	this->AddHeader(RANKING_TEXT_WIN_COUNT, 76.0f, FONT_ALIGN_CENTER);

	this->m_RowLayout->AddChild(this->m_HeaderRow);

	gGameProtocol.CGEventRankingSend(EVENT_RANKING_CHAOS_CASTLE, RANKING_SELECTED_LEVEL);

	this->UpdateLayout();

	this->m_DropDown->Clear();

	this->AddEventLevels(RANKING_TEXT_CHAOS_CASTLE, MAX_RANKING_EVENT_LEVEL);

	this->m_DropDown->SetCallback([this]() { this->SelectEventLevel(EVENT_RANKING_CHAOS_CASTLE); });	// lambda 10E8E95C (10DB3970)
	this->m_DropDown->Select(RANKING_SELECTED_LEVEL);
}

// dump 10DB0750
void UIRankingPanelV2::ShowDevilSquare()
{
	this->m_HeaderRow->Clear(false);
	this->ClearRows(false);

	this->AddHeader(RANKING_TEXT_NAME, 110.0f, FONT_ALIGN_CENTER);
	this->AddHeader(RANKING_TEXT_CLASS, 110.0f, FONT_ALIGN_CENTER);
	this->AddHeader(RANKING_TEXT_POINTS, 110.0f, FONT_ALIGN_CENTER);

	this->m_RowLayout->AddChild(this->m_HeaderRow);

	gGameProtocol.CGEventRankingSend(EVENT_RANKING_DEVIL_SQUARE, RANKING_SELECTED_LEVEL);

	this->UpdateLayout();

	this->m_DropDown->Clear();

	this->AddEventLevels(RANKING_TEXT_DEVIL_SQUARE, MAX_RANKING_EVENT_LEVEL);

	this->m_DropDown->SetCallback([this]() { this->SelectEventLevel(EVENT_RANKING_DEVIL_SQUARE); });	// lambda 10E8E978 (10DB3930)
	this->m_DropDown->Select(RANKING_SELECTED_LEVEL);
}

// dump 10DB0C60
void UIRankingPanelV2::ShowIllusionTemple()
{
	this->m_HeaderRow->Clear(false);
	this->ClearRows(false);

	this->AddHeader(RANKING_TEXT_NAME, 80.0f, FONT_ALIGN_CENTER);
	this->AddHeader(RANKING_TEXT_CLASS, 80.0f, FONT_ALIGN_CENTER);
	this->AddHeader(RANKING_TEXT_IT_WINS, 55.5f, FONT_ALIGN_CENTER);
	this->AddHeader(RANKING_TEXT_IT_SCORE, 55.5f, FONT_ALIGN_CENTER);
	this->AddHeader(RANKING_TEXT_IT_KILLS, 55.5f, FONT_ALIGN_CENTER);
	this->AddHeader(RANKING_TEXT_IT_RELICS, 55.5f, FONT_ALIGN_CENTER);
	this->AddHeader(RANKING_TEXT_IT_STORAGE, 55.5f, FONT_ALIGN_CENTER);
	this->AddHeader(RANKING_TEXT_IT_STATUES, 55.5f, FONT_ALIGN_CENTER);
	this->AddHeader(RANKING_TEXT_IT_PLAY_COUNT, 55.5f, FONT_ALIGN_CENTER);

	this->m_RowLayout->AddChild(this->m_HeaderRow);

	this->m_DropDown->Clear();

	this->AddEventLevels(RANKING_TEXT_ILLUSION_TEMPLE, MAX_RANKING_IT_LEVEL);

	this->m_DropDown->SetCallback([this]() { this->SelectEventLevel(EVENT_RANKING_ILLUSION_TEMPLE); });	// lambda 10E8E994 (10DB3920)

	gGameProtocol.CGEventRankingSend(EVENT_RANKING_ILLUSION_TEMPLE, RANKING_IT_SELECTED_LEVEL);

	this->UpdateLayout();

	this->m_DropDown->Select(RANKING_IT_SELECTED_LEVEL);
}

// dump 10DB1770
void UIRankingPanelV2::ShowLastManStanding()
{
	this->m_HeaderRow->Clear(false);
	this->ClearRows(false);

	this->AddHeader(RANKING_TEXT_NAME, 150.0f, FONT_ALIGN_CENTER);
	this->AddHeader(RANKING_TEXT_CLASS, 150.0f, FONT_ALIGN_CENTER);
	this->AddHeader(RANKING_TEXT_LMS_WINS, 76.0f, FONT_ALIGN_CENTER);
	this->AddHeader(RANKING_TEXT_LMS_LOSES, 76.0f, FONT_ALIGN_CENTER);
	this->AddHeader(RANKING_TEXT_LMS_KILLS, 76.0f, FONT_ALIGN_CENTER);
	this->AddHeader(RANKING_TEXT_LMS_DEATHS, 76.0f, FONT_ALIGN_CENTER);

	this->m_RowLayout->AddChild(this->m_HeaderRow);

	this->m_DropDown->Clear();
	this->m_DropDown->AddItem(0, gLanguage.GetText(LANGUAGE_RANKING_PANEL, RANKING_TEXT_ALL));
	this->m_DropDown->SetCallback([]() {});	// lambda 10E8E9B0 (10D588C0)
	this->m_DropDown->Select(0);

	gGameProtocol.CGEventRankingSend(EVENT_RANKING_LAST_MAN_STANDING, 0);

	this->UpdateLayout();
}

// dump 10DB2F30: "All" asks every class (C1 FA:21), a class item its value (C1 FA:22); the rows are replaced by the answer
void UIRankingPanelV2::SelectPlayerClass()
{
	int iValue;

	{
		UI_DROPDOWN_ITEM Item = this->m_DropDown->GetSelectedItem();

		iValue = Item.iValue;
	}

	if (iValue == RANKING_PLAYER_ALL_CLASSES)
	{
		gGameProtocol.CGPlayerRankingSend();
	}
	else
	{
		gGameProtocol.CGPlayerRankingClassSend((BYTE)this->m_DropDown->m_iValue);
	}
}

// dump 10DB2DF0 (Blood Castle) / 10DB2E90 (Chaos Castle) / 10DB2FC0 (Devil Square) / 10DB3060 (Illusion Temple): the rows are
// cleared (the header row kept) and the level of the selected item is asked
void UIRankingPanelV2::SelectEventLevel(int iType)
{
	this->ClearRows(true);

	{
		UI_DROPDOWN_ITEM Item = this->m_DropDown->GetSelectedItem();

		gGameProtocol.CGEventRankingSend((BYTE)iType, (BYTE)Item.iValue);
	}

	this->m_DropDown->m_bOpen = false;
}

// local part of 10DAD830 and the row builders: a 600 x 25 horizontal row with the background of its parity; lpRank gets the
// rows already shown below the header (0 for the first row)
std::shared_ptr<UILayoutGroup> UIRankingPanelV2::NewRow(int* lpRank)
{
	int iCount = (int)this->m_RowLayout->m_Children.size();

	*lpRank = iCount - 1;

	std::shared_ptr<UILayoutGroup> Row = std::make_shared<UILayoutGroup>(0.0f, 0.0f, RANKING_PANEL_ROW_WIDTH, RANKING_PANEL_ROW_HEIGHT, this->m_fScale, 1, 1);	// dump 10D9A4D0

	Row->SetSpacing(0.0f);
	Row->SetPadding(0.0f, 0.0f, 0.0f, 0.0f);
	Row->SetBackground(g_RowStyle[iCount & 1], RANKING_PANEL_BITMAP);

	return Row;
}

// local part of the row builders: a cell of the row (make_shared<UILabel> 10D9A260, 25 px high)
void UIRankingPanelV2::AddLabel(std::vector<std::shared_ptr<UILabel>>& Labels, const std::string& strText, float fWidth, int iAlign)
{
	Labels.push_back(std::make_shared<UILabel>(0.0f, 0.0f, fWidth, RANKING_PANEL_ROW_HEIGHT, this->m_fScale, strText, iAlign));
}

// local part of 10DAD830 and the row builders: the first three rows get gold / white / bronze, the rows of the hero name
// (CReconnectSystem 10FDAF2B, compared as a string by 10D47910) green
void UIRankingPanelV2::SetRowColor(std::vector<std::shared_ptr<UILabel>>& Labels, int iRank, const std::string& strName)
{
	float fColor[3] = { 255.0f, 255.0f, 255.0f };	// dump 10E83C08

	if (iRank == 0)
	{
		fColor[1] = 215.0f;	// dump 10E8E71C
		fColor[2] = 0.0f;
	}
	else if (iRank == 2)
	{
		fColor[0] = 205.0f;	// dump 10E8E718
		fColor[1] = 127.0f;	// dump 10E8E714
		fColor[2] = 50.0f;	// dump 10E8E708
	}

	if (iRank < RANKING_TOP_ROWS)
	{
		for (std::vector<std::shared_ptr<UILabel>>::iterator it = Labels.begin(); it != Labels.end(); it++)
		{
			(*it)->m_fColor[0] = fColor[0];
			(*it)->m_fColor[1] = fColor[1];
			(*it)->m_fColor[2] = fColor[2];
		}
	}

	// The saved B7:15 body is name[10] followed by its slot, not a C string.
	const char* lpszOwnName = gReconnectSystem.GetCharacterName();
	std::string strOwnName(lpszOwnName, strnlen_s(lpszOwnName, 10));

	if (strName == strOwnName)
	{
		for (std::vector<std::shared_ptr<UILabel>>::iterator it = Labels.begin(); it != Labels.end(); it++)
		{
			(*it)->m_fColor[0] = 71.0f;
			(*it)->m_fColor[1] = 255.0f;
			(*it)->m_fColor[2] = 71.0f;
		}
	}
}

// local part of 10DAD830 and the row builders: the cells go to the row and the row to the list, laid out from the first row
void UIRankingPanelV2::AddRow(std::shared_ptr<UILayoutGroup> Row, std::vector<std::shared_ptr<UILabel>>& Labels)
{
	for (std::vector<std::shared_ptr<UILabel>>::iterator it = Labels.begin(); it != Labels.end(); it++)
	{
		Row->AddChild(*it);
	}

	this->m_RowLayout->AddChild(Row);
	this->m_RowLayout->LayoutRange(0, (int)this->m_RowLayout->m_Children.size());
}

// dump 10DAD830 (C2 FA:21 / FA:22): rank, "[guild] name", class, level, resets (g_btRankingResetsColumn) and map; a guild
// "[None]" shows the plain name in the name cell
void UIRankingPanelV2::AddPlayerRow(std::string strDisplay, std::string strName, std::string strClass, int iLevel, int iResets, std::string strMap)
{
	if (this->m_RowLayout == NULL)
	{
		return;
	}

	int iRank;

	std::shared_ptr<UILayoutGroup> Row = this->NewRow(&iRank);

	bool bResets = g_btRankingResetsColumn != 0;

	float fWidth = (bResets != false) ? 0.0f : RANKING_PANEL_RESETS_WIDTH;

	std::vector<std::shared_ptr<UILabel>> Labels;

	this->AddLabel(Labels, std::to_string(iRank + 1), 67.0f, FONT_ALIGN_CENTER);
	this->AddLabel(Labels, strDisplay, 110.0f + fWidth, FONT_ALIGN_LEFT);
	this->AddLabel(Labels, strClass, 110.0f + fWidth, FONT_ALIGN_CENTER);
	this->AddLabel(Labels, std::to_string(iLevel), 110.0f, FONT_ALIGN_CENTER);

	if (bResets != false)
	{
		this->AddLabel(Labels, std::to_string(iResets), 110.0f, FONT_ALIGN_CENTER);
	}

	this->AddLabel(Labels, strMap, 67.0f + fWidth, FONT_ALIGN_LEFT);

	this->SetRowColor(Labels, iRank, strName);

	if (strDisplay.find(RANKING_NO_GUILD) != std::string::npos)
	{
		Labels[1]->SetText(strName);
	}

	this->AddRow(Row, Labels);
}

// dump 10DA8EF0 (C2 FA:23 type 5; the server cell is the 0 given by the packet handler)
void UIRankingPanelV2::AddArcaBattleRow(int iServer, std::string strGuild, std::string strName, std::string strClass, int iKills, int iDeaths)
{
	if (this->m_RowLayout == NULL)
	{
		return;
	}

	int iRank;

	std::shared_ptr<UILayoutGroup> Row = this->NewRow(&iRank);

	std::vector<std::shared_ptr<UILabel>> Labels;

	this->AddLabel(Labels, std::to_string(iServer), 67.0f, FONT_ALIGN_CENTER);
	this->AddLabel(Labels, strName, 110.0f, FONT_ALIGN_CENTER);
	this->AddLabel(Labels, strGuild, 110.0f, FONT_ALIGN_CENTER);
	this->AddLabel(Labels, strClass, 110.0f, FONT_ALIGN_CENTER);
	this->AddLabel(Labels, std::to_string(iKills), 110.0f, FONT_ALIGN_CENTER);
	this->AddLabel(Labels, std::to_string(iDeaths), 67.0f, FONT_ALIGN_CENTER);

	this->SetRowColor(Labels, iRank, strName);
	this->AddRow(Row, Labels);
}

// dump 10DA9890 (C2 FA:23 type 0)
void UIRankingPanelV2::AddBloodCastleRow(std::string strName, std::string strClass, __int64 iPoints, int iPlayCount)
{
	if (this->m_RowLayout == NULL)
	{
		return;
	}

	int iRank;

	std::shared_ptr<UILayoutGroup> Row = this->NewRow(&iRank);

	std::vector<std::shared_ptr<UILabel>> Labels;

	this->AddLabel(Labels, strName, 151.0f, FONT_ALIGN_CENTER);
	this->AddLabel(Labels, strClass, 151.0f, FONT_ALIGN_CENTER);
	this->AddLabel(Labels, std::to_string(iPlayCount), 151.0f, FONT_ALIGN_CENTER);
	this->AddLabel(Labels, std::to_string(iPoints), 151.0f, FONT_ALIGN_CENTER);	// dump 10D56510

	this->SetRowColor(Labels, iRank, strName);
	this->AddRow(Row, Labels);
}

// dump 10DAA020 (C2 FA:23 type 2)
void UIRankingPanelV2::AddChaosCastleRow(std::string strName, std::string strClass, int iPvpKills, int iPveKills, __int64 iExperience, int iWinCount)
{
	if (this->m_RowLayout == NULL)
	{
		return;
	}

	int iRank;

	std::shared_ptr<UILayoutGroup> Row = this->NewRow(&iRank);

	std::vector<std::shared_ptr<UILabel>> Labels;

	this->AddLabel(Labels, strName, 150.0f, FONT_ALIGN_CENTER);
	this->AddLabel(Labels, strClass, 150.0f, FONT_ALIGN_CENTER);
	this->AddLabel(Labels, std::to_string(iPvpKills), 76.0f, FONT_ALIGN_CENTER);
	this->AddLabel(Labels, std::to_string(iPveKills), 76.0f, FONT_ALIGN_CENTER);
	this->AddLabel(Labels, std::to_string(iExperience), 76.0f, FONT_ALIGN_CENTER);	// dump 10D56510
	this->AddLabel(Labels, std::to_string(iWinCount), 76.0f, FONT_ALIGN_CENTER);

	this->SetRowColor(Labels, iRank, strName);
	this->AddRow(Row, Labels);
}

// dump 10DAA9D0 (C2 FA:23 type 6)
void UIRankingPanelV2::AddCastleSiegeKillsRow(std::string strName, std::string strGuild, std::string strClass, int iKills, int iDeaths)
{
	if (this->m_RowLayout == NULL)
	{
		return;
	}

	int iRank;

	std::shared_ptr<UILayoutGroup> Row = this->NewRow(&iRank);

	std::vector<std::shared_ptr<UILabel>> Labels;

	this->AddLabel(Labels, strName, 110.0f, FONT_ALIGN_CENTER);
	this->AddLabel(Labels, strGuild, 110.0f, FONT_ALIGN_CENTER);
	this->AddLabel(Labels, strClass, 110.0f, FONT_ALIGN_CENTER);
	this->AddLabel(Labels, std::to_string(iKills), 110.0f, FONT_ALIGN_CENTER);
	this->AddLabel(Labels, std::to_string(iDeaths), 110.0f, FONT_ALIGN_CENTER);

	this->SetRowColor(Labels, iRank, strName);
	this->AddRow(Row, Labels);
}

// dump 10DAB270 (C2 FA:23 type 7)
void UIRankingPanelV2::AddCastleSiegeTimeRow(std::string strName, std::string strGuild, std::string strClass, __int64 iCrownTime, __int64 iSwitchTime)
{
	if (this->m_RowLayout == NULL)
	{
		return;
	}

	int iRank;

	std::shared_ptr<UILayoutGroup> Row = this->NewRow(&iRank);

	std::vector<std::shared_ptr<UILabel>> Labels;

	this->AddLabel(Labels, strName, 110.0f, FONT_ALIGN_CENTER);
	this->AddLabel(Labels, strGuild, 110.0f, FONT_ALIGN_CENTER);
	this->AddLabel(Labels, strClass, 110.0f, FONT_ALIGN_CENTER);
	this->AddLabel(Labels, std::to_string(iCrownTime), 110.0f, FONT_ALIGN_CENTER);	// dump 10D56510
	this->AddLabel(Labels, std::to_string(iSwitchTime), 110.0f, FONT_ALIGN_CENTER);	// dump 10D56510

	this->SetRowColor(Labels, iRank, strName);
	this->AddRow(Row, Labels);
}

// dump 10DABB20 (C2 FA:23 type 1)
void UIRankingPanelV2::AddDevilSquareRow(std::string strName, std::string strClass, __int64 iPoints)
{
	if (this->m_RowLayout == NULL)
	{
		return;
	}

	int iRank;

	std::shared_ptr<UILayoutGroup> Row = this->NewRow(&iRank);

	std::vector<std::shared_ptr<UILabel>> Labels;

	this->AddLabel(Labels, strName, 110.0f, FONT_ALIGN_CENTER);
	this->AddLabel(Labels, strClass, 110.0f, FONT_ALIGN_CENTER);
	this->AddLabel(Labels, std::to_string(iPoints), 110.0f, FONT_ALIGN_CENTER);	// dump 10D56510

	this->SetRowColor(Labels, iRank, strName);
	this->AddRow(Row, Labels);
}

// dump 10DAC1C0 (C2 FA:23 type 3)
void UIRankingPanelV2::AddIllusionTempleRow(std::string strName, std::string strClass, int iWins, __int64 iScore, int iKills, int iRelics, int iStorage, int iStatues, int iPlayCount)
{
	if (this->m_RowLayout == NULL)
	{
		return;
	}

	int iRank;

	std::shared_ptr<UILayoutGroup> Row = this->NewRow(&iRank);

	std::vector<std::shared_ptr<UILabel>> Labels;

	this->AddLabel(Labels, strName, 80.0f, FONT_ALIGN_CENTER);
	this->AddLabel(Labels, strClass, 80.0f, FONT_ALIGN_CENTER);
	this->AddLabel(Labels, std::to_string(iWins), 55.5f, FONT_ALIGN_CENTER);
	this->AddLabel(Labels, std::to_string(iScore), 55.5f, FONT_ALIGN_CENTER);	// dump 10D56510
	this->AddLabel(Labels, std::to_string(iKills), 55.5f, FONT_ALIGN_CENTER);
	this->AddLabel(Labels, std::to_string(iRelics), 55.5f, FONT_ALIGN_CENTER);
	this->AddLabel(Labels, std::to_string(iStorage), 55.5f, FONT_ALIGN_CENTER);
	this->AddLabel(Labels, std::to_string(iStatues), 55.5f, FONT_ALIGN_CENTER);
	this->AddLabel(Labels, std::to_string(iPlayCount), 55.5f, FONT_ALIGN_CENTER);

	this->SetRowColor(Labels, iRank, strName);
	this->AddRow(Row, Labels);
}

// dump 10DACE80 (C2 FA:23 type 4)
void UIRankingPanelV2::AddLastManStandingRow(std::string strName, std::string strClass, int iWins, int iLoses, int iKills, int iDeaths)
{
	if (this->m_RowLayout == NULL)
	{
		return;
	}

	int iRank;

	std::shared_ptr<UILayoutGroup> Row = this->NewRow(&iRank);

	std::vector<std::shared_ptr<UILabel>> Labels;

	this->AddLabel(Labels, strName, 150.0f, FONT_ALIGN_CENTER);
	this->AddLabel(Labels, strClass, 150.0f, FONT_ALIGN_CENTER);
	this->AddLabel(Labels, std::to_string(iWins), 76.0f, FONT_ALIGN_CENTER);
	this->AddLabel(Labels, std::to_string(iLoses), 76.0f, FONT_ALIGN_CENTER);
	this->AddLabel(Labels, std::to_string(iKills), 76.0f, FONT_ALIGN_CENTER);
	this->AddLabel(Labels, std::to_string(iDeaths), 76.0f, FONT_ALIGN_CENTER);

	this->SetRowColor(Labels, iRank, strName);
	this->AddRow(Row, Labels);
}
