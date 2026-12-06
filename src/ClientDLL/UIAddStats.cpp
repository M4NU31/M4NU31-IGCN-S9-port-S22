//////////////////////////////////////////////////////////////////////
// UIAddStats.cpp
#include "stdafx.h"
#include "UIAddStats.h"
#include "NewUIManager.h"
#include "UIRender.h"
#include "CharacterInfo.h"
#include "FontRenderer.h"
#include "GameProtocol.h"
#include "Language.h"
#include <algorithm>

// dump 10D8B110
UIAddStats::UIAddStats(float fX, float fY, float fScale, const std::string& strTitle)
{
	static const UI_ELEMENT_STYLE Frame[2] =	// dump 10E8D9F0 / 10E8DA00 / 10E8DA10
	{
		{ 0.0f, 0.0f, 594.0f, 75.0f, 594.0f, 75.0f },
		{ 0.0f, 76.0f, 594.0f, 420.0f, 594.0f, 420.0f },
	};

	static const UI_ELEMENT_STYLE CloseStyle[UI_ELEMENT_STYLE_COUNT] =	// dump 10D8B403..10D8B506
	{
		{ 930.0f, 7.0f, 30.0f, 30.0f, 30.0f, 30.0f },
		{ 900.0f, 7.0f, 30.0f, 30.0f, 30.0f, 30.0f },
		{ 930.0f, 37.0f, 30.0f, 30.0f, 30.0f, 30.0f },
		{ 900.0f, 37.0f, 30.0f, 30.0f, 30.0f, 30.0f },
	};

	static const UI_ELEMENT_STYLE AddStyle[UI_ELEMENT_STYLE_COUNT] =	// dump 10D8B510..10D8B5F6
	{
		{ 605.0f, 12.0f, 65.0f, 38.0f, 65.0f, 38.0f },
		{ 605.0f, 12.0f, 65.0f, 38.0f, 65.0f, 38.0f },
		{ 678.0f, 12.0f, 65.0f, 38.0f, 65.0f, 38.0f },
		{ 678.0f, 12.0f, 65.0f, 38.0f, 65.0f, 38.0f },
	};

	static const UI_ELEMENT_STYLE RemoveStyle[UI_ELEMENT_STYLE_COUNT] =	// dump 10D8B600..10D8B6E6
	{
		{ 752.0f, 13.0f, 65.0f, 38.0f, 65.0f, 38.0f },
		{ 752.0f, 13.0f, 65.0f, 38.0f, 65.0f, 38.0f },
		{ 827.0f, 13.0f, 65.0f, 38.0f, 65.0f, 38.0f },
		{ 827.0f, 13.0f, 65.0f, 38.0f, 65.0f, 38.0f },
	};

	static const UI_ELEMENT_STYLE AutoStyle[UI_ELEMENT_STYLE_COUNT] =	// dump 10D8B6F0..10D8B7DE
	{
		{ 788.0f, 69.0f, 175.0f, 40.0f, 175.0f, 40.0f },
		{ 788.0f, 69.0f, 175.0f, 40.0f, 175.0f, 40.0f },
		{ 604.0f, 69.0f, 175.0f, 40.0f, 175.0f, 40.0f },
		{ 604.0f, 69.0f, 175.0f, 40.0f, 175.0f, 40.0f },
	};

	static const UI_ELEMENT_STYLE OkStyle[UI_ELEMENT_STYLE_COUNT] =	// dump 10D8B7E8..10D8B8CA
	{
		{ 606.0f, 125.0f, 134.0f, 36.0f, 134.0f, 36.0f },
		{ 606.0f, 125.0f, 134.0f, 36.0f, 134.0f, 36.0f },
		{ 745.0f, 125.0f, 134.0f, 36.0f, 134.0f, 36.0f },
		{ 745.0f, 125.0f, 134.0f, 36.0f, 134.0f, 36.0f },
	};

	static const UI_ELEMENT_STYLE PointsStyle = { 604.0f, 184.0f, 338.0f, 33.0f, 338.0f, 33.0f };	// dump 10D8B8D4
	static const UI_ELEMENT_STYLE BoxStyle = { 604.0f, 235.0f, 333.0f, 34.0f, 333.0f, 34.0f };	// dump 10D8B913
	static const UI_ELEMENT_STYLE NameStyle = { 601.0f, 282.0f, 178.0f, 34.0f, 178.0f, 34.0f };	// dump 10D8B94F

	static const int StatText[MAX_ADD_STATS] = { 0x6A5, 0x6A6, 0x6A7, 0x6A8, 0x6CA };	// dump 10D8BFB0..10D8C020: main texts

	memset(this->m_wStat, 0, sizeof(this->m_wStat));

	this->m_strTitle = strTitle;
	this->m_ullTick = GetTickCount64();

	memcpy(this->m_CloseStyle, CloseStyle, sizeof(this->m_CloseStyle));
	memcpy(this->m_AddStyle, AddStyle, sizeof(this->m_AddStyle));
	memcpy(this->m_RemoveStyle, RemoveStyle, sizeof(this->m_RemoveStyle));
	memcpy(this->m_AutoStyle, AutoStyle, sizeof(this->m_AutoStyle));
	memcpy(this->m_OkStyle, OkStyle, sizeof(this->m_OkStyle));

	this->m_PointsStyle = PointsStyle;
	this->m_BoxStyle = BoxStyle;
	this->m_NameStyle = NameStyle;

	this->m_strName = strTitle;

	this->m_fX = fX;
	this->m_fY = fY;
	this->m_fWidth = 0.0f;
	this->m_fHeight = 0.0f;
	this->m_fScale = fScale;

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

	std::unique_ptr<UIButton> CloseButton(new UIButton(ADD_STATS_BITMAP, 520.0f, 33.0f, this->m_CloseStyle[0].fWidth, this->m_CloseStyle[0].fHeight, this->m_fScale, ""));	// dump 10D8AC90

	for (int n = 0; n < UI_ELEMENT_STYLE_COUNT; n++)
	{
		CloseButton->SetStyle(n, &this->m_CloseStyle[n]);
	}

	CloseButton->SetCallback([this]() { this->Close(); });	// dump 10D8EFB0

	this->m_Buttons.push_back(std::shared_ptr<UIElement>(std::move(CloseButton)));

	this->m_ullMouseTime = GetTickCount64();

	this->m_TitleLabel.reset(new UILabel(29.0f, 29.0f, 536.0f, 37.0f, this->m_fScale, strTitle, FONT_ALIGN_CENTER));	// dump 10D8AEC0

	this->m_TitleLabel->m_fColor[0] = 198.0f;
	this->m_TitleLabel->m_fColor[1] = 157.0f;
	this->m_TitleLabel->m_fColor[2] = 0.0f;

	this->m_PointsLabel = std::make_shared<UILabel>(129.0f, 95.0f, 338.0f, 33.0f, this->m_fScale, "", FONT_ALIGN_CENTER);

	this->m_PointsLabel->m_fImageU = this->m_PointsStyle.fU;
	this->m_PointsLabel->m_fImageV = this->m_PointsStyle.fV;
	this->m_PointsLabel->m_fImageUWidth = this->m_PointsStyle.fUWidth;
	this->m_PointsLabel->m_fImageVHeight = this->m_PointsStyle.fVHeight;
	this->m_PointsLabel->m_fImageWidth = this->m_PointsStyle.fWidth;
	this->m_PointsLabel->m_fImageHeight = this->m_PointsStyle.fHeight;
	this->m_PointsLabel->m_iImage = ADD_STATS_BITMAP;
	this->m_PointsLabel->m_fColor[0] = 183.0f;
	this->m_PointsLabel->m_fColor[1] = 130.0f;
	this->m_PointsLabel->m_fColor[2] = 45.0f;

	this->UpdatePoints();

	this->m_Layout.reset(new UILayoutGroup(59.0f, 155.0f, 476.0f, 220.0f, this->m_fScale, 0, 1));	// dump 10D8B040

	this->m_Layout->SetSpacing(5.0f);
	this->m_Layout->SetPadding(0.0f, 0.0f, 0.0f, 0.0f);

	for (int n = 0; n < MAX_ADD_STATS; n++)
	{
		this->AddStatRow(CLanguage::GetMainTextUtf8(StatText[n]), n);
	}

	std::unique_ptr<UIButton> AutoButton(new UIButton(ADD_STATS_BITMAP, 207.0f, 393.0f, this->m_AutoStyle[0].fWidth, this->m_AutoStyle[0].fHeight, this->m_fScale, gLanguage.GetText(LANGUAGE_ADD_STATS, ADD_STATS_TEXT_AUTO_STAT)));	// dump 10D8AE00

	for (int n = 0; n < UI_ELEMENT_STYLE_COUNT; n++)
	{
		AutoButton->SetStyle(n, &this->m_AutoStyle[n]);
	}

	AutoButton->SetCallback([this]() { this->SendAutoStat(); });	// dump 10D8EFA0

	this->m_Buttons.push_back(std::shared_ptr<UIElement>(std::move(AutoButton)));

	std::unique_ptr<UIButton> OkButton(new UIButton(ADD_STATS_BITMAP, 226.0f, 439.0f, this->m_OkStyle[0].fWidth, this->m_OkStyle[0].fHeight, this->m_fScale, gLanguage.GetText(LANGUAGE_ADD_STATS, ADD_STATS_TEXT_OK)));	// dump 10D8AE00

	for (int n = 0; n < UI_ELEMENT_STYLE_COUNT; n++)
	{
		OkButton->SetStyle(n, &this->m_OkStyle[n]);
	}

	OkButton->SetCallback([this]() { this->Close(); });	// dump 10D8EFB0

	this->m_Buttons.push_back(std::shared_ptr<UIElement>(std::move(OkButton)));

	this->UpdateLayout();

	std::string strText = gLanguage.GetText(LANGUAGE_ADD_STATS, ADD_STATS_TEXT_CONFIRM);

	this->m_MsgBox = std::make_shared<UIMsgBox>(ADD_STATS_MSGBOX_BITMAP, 250.0f, 250.0f, 280.0f, 90.0f, this->m_fScale, UI_MSGBOX_YES_NO, strText);	// dump 10DA5DF0

	gNewUIManager.m_Popups.push_back(this->m_MsgBox);
}

// dump 10D8CF20 / 10D8C780
UIAddStats::~UIAddStats()
{
}

// dump 10D8D090: a box of 333 x 34 (name, value, number field) and the + / - buttons in a row of 476 x 33
void UIAddStats::AddStatRow(std::string strText, int iType)
{
	if ((DWORD)iType > ADD_STATS_COMMAND)
	{
		return;
	}

	this->m_StatBox = std::shared_ptr<UILayoutGroup>(new UILayoutGroup(0.0f, 0.0f, 333.0f, 34.0f, this->m_fScale, 1, 1));	// dump 10D8B040

	this->m_StatBox->SetBackground(this->m_BoxStyle, ADD_STATS_BITMAP);

	std::shared_ptr<UILabel> Name = std::make_shared<UILabel>(0.0f, 0.0f, 106.0f, 34.0f, this->m_fScale, strText, FONT_ALIGN_CENTER);

	Name->m_fImageU = this->m_NameStyle.fU;
	Name->m_fImageV = this->m_NameStyle.fV;
	Name->m_fImageUWidth = this->m_NameStyle.fUWidth;
	Name->m_fImageVHeight = this->m_NameStyle.fVHeight;
	Name->m_fImageWidth = this->m_NameStyle.fWidth;
	Name->m_fImageHeight = this->m_NameStyle.fHeight;
	Name->m_iImage = ADD_STATS_BITMAP;
	Name->m_fColor[0] = 183.0f;
	Name->m_fColor[1] = 130.0f;
	Name->m_fColor[2] = 45.0f;

	this->m_StatBox->AddChild(Name);

	std::shared_ptr<UILabel> Value = std::make_shared<UILabel>(0.0f, 0.0f, 69.0f, 34.0f, this->m_fScale, std::to_string(this->m_wStat[iType]), FONT_ALIGN_CENTER);

	this->m_StatBox->AddChild(Value);

	this->m_ValueLabels[iType] = Value;

	std::shared_ptr<UIInputField> Field = std::make_shared<UIInputField>(ADD_STATS_BITMAP, 0.0f, 0.0f, 152.0f, 26.0f, this->m_fScale, ADD_STATS_FIELD_TEXT);

	Field->m_iMaxLength = ADD_STATS_FIELD_LENGTH;
	Field->m_bNumber = true;
	Field->m_iMaxValue = ADD_STATS_FIELD_MAX;

	this->m_Fields[iType] = Field;

	this->m_StatBox->AddChild(Field);

	this->m_StatRow = std::make_shared<UILayoutGroup>(0.0f, 0.0f, 476.0f, 33.0f, this->m_fScale, 1, 1);

	this->m_StatRow->SetSpacing(0.0f);
	this->m_StatRow->SetPadding(0.0f, 0.0f, 0.0f, 0.0f);
	this->m_StatRow->AddChild(this->m_StatBox);

	this->AddRowButton(this->m_AddStyle, [this, iType]() { this->AddPoints(iType); });	// lambda 10E8D9BC (10D8EFC0)
	this->AddRowButton(this->m_RemoveStyle, [this, iType]() { this->RemovePoints(iType); });	// lambda 10E8D9D8 (10D8EFD0)

	this->m_Layout->AddChild(this->m_StatRow);

	this->m_StatRows[iType] = this->m_StatRow;
}

// dump 10D8CB50 / 10D8CCB0: a 65 x 38 button of the row (make_shared 10D8ABB0, empty text)
void UIAddStats::AddRowButton(const UI_ELEMENT_STYLE* lpStyle, std::function<void()> Callback)
{
	std::shared_ptr<UIButton> Button = std::make_shared<UIButton>(ADD_STATS_BITMAP, 0.0f, 0.0f, 65.0f, 38.0f, this->m_fScale, "");

	for (int n = 0; n < UI_ELEMENT_STYLE_COUNT; n++)
	{
		Button->SetStyle(n, &lpStyle[n]);
	}

	Button->SetCallback(Callback);

	this->m_StatRow->AddChild(Button);
}

// local part of 10D8D000 / 10D8DB30: the number of the field (atoi of its label text, as a WORD)
WORD UIAddStats::GetFieldValue(int iType)
{
	std::string strText = this->m_Fields[iType]->m_Label.m_strText;

	return (WORD)atoi(strText.c_str());
}

// dump 10D8D000: C1 FA:90 when the free points are enough
void UIAddStats::AddPoints(int iType)
{
	if ((DWORD)iType > ADD_STATS_COMMAND)
	{
		return;
	}

	WORD wValue = this->GetFieldValue(iType);

	if (gCharacterInfo.m_iLevelUpPoint >= (int)wValue)
	{
		gGameProtocol.CGLevelUpPointAddSend((BYTE)iType, wValue);
	}
}

// dump 10D8DB30: C1 FA:91 (no check)
void UIAddStats::RemovePoints(int iType)
{
	if ((DWORD)iType > ADD_STATS_COMMAND)
	{
		return;
	}

	WORD wValue = this->GetFieldValue(iType);

	gGameProtocol.CGLevelUpPointRemoveSend((BYTE)iType, wValue);
}

// dump 10D8DB20
void UIAddStats::SendAutoStat()
{
	gGameProtocol.CGCustomMenuSend(ADD_STATS_AUTO_STAT);
}

// local part of 10D8DC00 / 10D8DE10: "Remaining Point: " and the free points
std::string UIAddStats::GetPointsText()
{
	return gLanguage.GetText(LANGUAGE_ADD_STATS, ADD_STATS_TEXT_POINTS) + std::to_string(gCharacterInfo.m_iLevelUpPoint);
}

// dump 10D8DE10 (CCharacterInfo::SetLevelUpPoint 10D1B3A0 and the constructor)
void UIAddStats::UpdatePoints()
{
	std::string strText = this->GetPointsText();

	if (this->m_PointsLabel != NULL)
	{
		this->m_PointsLabel->SetText(strText);
	}
}

// dump 10D8EAA0 (S2C C5:05)
void UIAddStats::SetStat(int iType, WORD wValue)
{
	if ((DWORD)iType > ADD_STATS_COMMAND)
	{
		return;
	}

	this->m_wStat[iType] = wValue;
	this->m_ValueLabels[iType]->SetText(std::to_string(wValue));
}

// dump 10D8DF70 (S2C C5:05: the command row)
void UIAddStats::SetStatVisible(int iType, bool bVisible)
{
	std::unordered_map<int, std::shared_ptr<UILayoutGroup>>::iterator Row = this->m_StatRows.find(iType);

	if (Row == this->m_StatRows.end() || Row->second == NULL)
	{
		return;
	}

	Row->second->m_bVisible = bVisible;

	if (bVisible == false)
	{
		std::unordered_map<int, std::shared_ptr<UIInputField>>::iterator Field = this->m_Fields.find(iType);

		if (Field != this->m_Fields.end() && Field->second != NULL)
		{
			Field->second->m_bFocus = false;
		}
	}
}

// dump 10D8DDD0
bool UIAddStats::Render()
{
	if (this->IsVisible() != false)
	{
		this->RenderFrame();

		this->m_PointsLabel->Render();
		this->m_Layout->Render();

		if (this->m_MsgBox->m_bOpen != false)
		{
			this->m_MsgBox->Render();
		}
	}

	return true;
}

// dump 10D8F2B0: the pieces of the frame, the buttons and the title; the main flag of a mouse on an interface is set
void UIAddStats::RenderFrame()
{
	float fY = this->m_fY;

	const size_t iFrameCount = this->m_Frame.size();

	for (size_t n = 0; n < iFrameCount && n < this->m_Frame.size(); n++)
	{
		const float fFrameStep = this->m_Frame[n].fHeight * this->m_fScale;

		CUIRender::RenderImage(ADD_STATS_BITMAP, this->m_fX, fY, this->m_Frame[n].fWidth, this->m_Frame[n].fHeight, this->m_Frame[n].fU, this->m_Frame[n].fV, this->m_Frame[n].fUWidth, this->m_Frame[n].fVHeight, this->m_fScale);

		fY += fFrameStep;
	}

	this->RenderButtons();

	if (this->m_TitleLabel != NULL)
	{
		this->m_TitleLabel->Render();
	}

	*(BYTE*)MAIN_UI_MOUSE_FLAG = 1;
}

// dump 10D8F3B0 (its three float arguments are not read)
void UIAddStats::RenderButtons()
{
	const size_t iButtonCount = this->m_Buttons.size();

	for (size_t n = 0; n < iButtonCount && n < this->m_Buttons.size(); n++)
	{
		glPushAttrib(GL_ALL_ATTRIB_BITS);	// 0xFFFFF

		UIButton* lpButton = dynamic_cast<UIButton*>(this->m_Buttons[n].get());

		if (lpButton != NULL)
		{
			lpButton->Render();
		}

		glPopAttrib();
	}
}

// dump 10D8DFA0 (shared with UIRankingPanelV2)
bool UIAddStats::Update()
{
	if (this->IsVisible() == false)
	{
		return false;
	}

	if (GetTickCount64() - this->m_ullTick > ADD_STATS_UPDATE_TIME)
	{
		this->m_ullTick = GetTickCount64();
	}

	return true;
}

// Local input selection mirrors UILayoutGroup::Render; clipped rows keep old positions.
std::vector<std::shared_ptr<UIElement>> UIAddStats::GetVisibleChildren(UILayoutGroup* lpGroup)
{
	std::vector<std::shared_ptr<UIElement>> Children;

	if (lpGroup == NULL || lpGroup->m_bVisible == false)
	{
		return Children;
	}

	float fHeight = 0.0f;
	int iIndex = 0;

	for (std::vector<std::shared_ptr<UIElement>>::iterator it = lpGroup->m_Children.begin(); it != lpGroup->m_Children.end(); it++, iIndex++)
	{
		if (*it == NULL)
		{
			continue;
		}

		if (lpGroup->m_iOrientation == 0)
		{
			float fNext = fHeight + (*it)->m_fHeight;

			if (!(lpGroup->m_fHeight >= fNext && iIndex >= lpGroup->m_iScroll))
			{
				continue;
			}

			fHeight = fNext;
		}

		if ((*it)->m_bVisible != false)
		{
			Children.push_back(*it);
		}
	}

	return Children;
}

// dump 10D8E920: a click on the buttons (no state change) and the fields of a group and its child groups
bool UIAddStats::ClickGroup(UILayoutGroup* lpGroup, int iX, int iY, float fParentX, float fParentY, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
	if (lpGroup == NULL)
	{
		return false;
	}

	std::vector<std::shared_ptr<UIElement>> Children = UIAddStats::GetVisibleChildren(lpGroup);

	for (std::vector<std::shared_ptr<UIElement>>::iterator it = Children.begin(); it != Children.end(); it++)
	{
		UIElement* lpChild = it->get();

		if (lpChild->m_iType == UI_ELEMENT_LAYOUT_GROUP)
		{
			if (UIAddStats::ClickGroup(dynamic_cast<UILayoutGroup*>(lpChild), iX, iY, fParentX, fParentY, uMsg, wParam, lParam) != false)	// dump 10D58EA0
			{
				return true;
			}
		}
		else if (lpChild->m_iType == UI_ELEMENT_BUTTON)
		{
			if (lpChild->Click(iX, iY, true, fParentX, fParentY) != false)
			{
				return true;
			}
		}
		else if (lpChild->m_iType == UI_ELEMENT_INPUT_FIELD && lpChild != NULL)
		{
			if (((UIInputField*)lpChild)->UpdateMouseEvent(uMsg, wParam, lParam) != false)
			{
				return true;
			}
		}
	}

	return false;
}

// dump 10D8DFF0: hover state of the controls of a group and its child groups (the window position is passed and not read)
void UIAddStats::HoverGroup(UILayoutGroup* lpGroup, int iX, int iY)
{
	if (lpGroup == NULL)
	{
		return;
	}

	std::vector<std::shared_ptr<UIElement>> Children = UIAddStats::GetVisibleChildren(lpGroup);

	for (std::vector<std::shared_ptr<UIElement>>::iterator it = Children.begin(); it != Children.end(); it++)
	{
		UIElement* lpChild = it->get();

		if (lpChild->m_iType == UI_ELEMENT_LAYOUT_GROUP)
		{
			UIAddStats::HoverGroup(dynamic_cast<UILayoutGroup*>(lpChild), iX, iY);	// dump 10D58EA0
		}
		else
		{
			lpChild->SetState((lpChild->IsMouseOver(iX, iY) != false) ? UI_STATE_HOVER : UI_STATE_NORMAL);
		}
	}
}

// dump 10D8E1F0: the keys to the fields of a group and its child groups, until one takes them
bool UIAddStats::KeyGroup(UILayoutGroup* lpGroup, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
	if (lpGroup == NULL)
	{
		return false;
	}

	std::vector<std::shared_ptr<UIElement>> Children = UIAddStats::GetVisibleChildren(lpGroup);

	for (std::vector<std::shared_ptr<UIElement>>::iterator it = Children.begin(); it != Children.end(); it++)
	{
		UIElement* lpChild = it->get();

		if (lpChild->m_iType == UI_ELEMENT_LAYOUT_GROUP)
		{
			if (UIAddStats::KeyGroup(dynamic_cast<UILayoutGroup*>(lpChild), uMsg, wParam, lParam) != false)	// dump 10D58EA0
			{
				return true;
			}
		}
		else if (lpChild->m_iType == UI_ELEMENT_INPUT_FIELD && lpChild != NULL)
		{
			if (((UIInputField*)lpChild)->UpdateKeyEvent(uMsg, wParam, lParam) != false)
			{
				return true;
			}
		}
	}

	return false;
}

// dump 10D8E300: the message box first (its result is dropped); then (1 ms apart) the wheel scrolls the rows, a click goes to the
// buttons, the rows (buttons and fields) and the title bar, a move drags and sets the hover states. The result is the mouse in
// the window for WM_LBUTTONDOWN, else false (the wheel too).
bool UIAddStats::UpdateMouseEvent(UINT uMsg, WPARAM wParam, LPARAM lParam)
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

	if (GetTickCount64() - this->m_ullMouseTime < ADD_STATS_MOUSE_DELAY)
	{
		return false;
	}

	this->m_ullMouseTime = GetTickCount64();

	bool bResult = false;
	bool bClick = false;

	int iMouseX = gCharacterInfo.m_iMouseX;
	int iMouseY = gCharacterInfo.m_iMouseY;

	if (uMsg == WM_MOUSEWHEEL)
	{
		if (this->m_Layout->IsMouseOver(iMouseX, iMouseY) == false)
		{
			return false;
		}

		short sDelta = (short)HIWORD(wParam);

		if (sDelta > 0)
		{
			this->m_Layout->Scroll(-ADD_STATS_SCROLL);
		}
		else if (sDelta < 0)
		{
			this->m_Layout->Scroll(ADD_STATS_SCROLL);
		}
		else
		{
			return false;
		}

		this->m_Layout->LayoutRange(this->m_Layout->m_iScroll, (int)this->m_Layout->m_Children.size());
		return false;
	}

	if (uMsg == WM_LBUTTONDOWN)
	{
		float fX = (float)iMouseX;
		float fY = (float)iMouseY;

		bResult = this->IsVisible() != false && fX >= this->m_fX && this->m_fScale * this->m_fWidth + this->m_fX >= fX && fY >= this->m_fY && this->m_fScale * this->m_fHeight + this->m_fY >= fY;

		for (std::vector<std::shared_ptr<UIElement>>::iterator it = this->m_Buttons.begin(); it != this->m_Buttons.end(); it++)
		{
			if ((*it)->Click(iMouseX, iMouseY, true, this->m_fX, this->m_fY) != false)
			{
				bClick = true;

				(*it)->SetState(UI_STATE_PRESSED);
			}
			else
			{
				(*it)->SetState(UI_STATE_NORMAL);
			}
		}

		if (bClick != false)
		{
			return bResult;
		}

		std::vector<std::shared_ptr<UIElement>> Children = UIAddStats::GetVisibleChildren(this->m_Layout.get());

		for (std::vector<std::shared_ptr<UIElement>>::iterator it = Children.begin(); it != Children.end(); it++)
		{
			UIElement* lpChild = it->get();

			if (lpChild->m_iType == UI_ELEMENT_LAYOUT_GROUP)
			{
				if (UIAddStats::ClickGroup(dynamic_cast<UILayoutGroup*>(lpChild), iMouseX, iMouseY, (float)(int)this->m_fX, (float)(int)this->m_fY, uMsg, wParam, lParam) != false)
				{
					bClick = true;
				}
			}
			else if (lpChild->m_iType == UI_ELEMENT_BUTTON)
			{
				if (lpChild->Click(iMouseX, iMouseY, true, this->m_fX, this->m_fY) != false)
				{
					bClick = true;

					lpChild->SetState(UI_STATE_PRESSED);
				}
				else
				{
					lpChild->SetState(UI_STATE_NORMAL);
				}
			}
			else if (lpChild->m_iType == UI_ELEMENT_INPUT_FIELD && lpChild != NULL)
			{
				((UIInputField*)lpChild)->UpdateMouseEvent(uMsg, wParam, lParam);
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

		for (std::vector<std::shared_ptr<UIElement>>::iterator it = this->m_Buttons.begin(); it != this->m_Buttons.end(); it++)
		{
			(*it)->SetState(((*it)->IsMouseOver(gCharacterInfo.m_iMouseX, gCharacterInfo.m_iMouseY) != false) ? UI_STATE_HOVER : UI_STATE_NORMAL);
		}

		std::vector<std::shared_ptr<UIElement>> Children = UIAddStats::GetVisibleChildren(this->m_Layout.get());

		for (std::vector<std::shared_ptr<UIElement>>::iterator it = Children.begin(); it != Children.end(); it++)
		{
			UIElement* lpChild = it->get();

			if (lpChild->m_iType == UI_ELEMENT_LAYOUT_GROUP)
			{
				UIAddStats::HoverGroup(dynamic_cast<UILayoutGroup*>(lpChild), gCharacterInfo.m_iMouseX, gCharacterInfo.m_iMouseY);
			}
			else
			{
				lpChild->SetState((lpChild->IsMouseOver(gCharacterInfo.m_iMouseX, gCharacterInfo.m_iMouseY) != false) ? UI_STATE_HOVER : UI_STATE_NORMAL);
			}
		}

		return false;
	}

	return false;
}

// dump 10D8E0F0: the keys go to the fields of the rows until one takes them; always true
bool UIAddStats::UpdateKeyEvent(UINT uMsg, WPARAM wParam, LPARAM lParam)
{
	std::vector<std::shared_ptr<UIElement>> Children = UIAddStats::GetVisibleChildren(this->m_Layout.get());

	for (std::vector<std::shared_ptr<UIElement>>::iterator it = Children.begin(); it != Children.end(); it++)
	{
		UIElement* lpChild = it->get();

		if (lpChild->m_iType == UI_ELEMENT_LAYOUT_GROUP)
		{
			if (UIAddStats::KeyGroup(dynamic_cast<UILayoutGroup*>(lpChild), uMsg, wParam, lParam) != false)	// dump 10D58EA0
			{
				break;
			}
		}
		else if (lpChild->m_iType == UI_ELEMENT_INPUT_FIELD && lpChild != NULL)
		{
			((UIInputField*)lpChild)->UpdateKeyEvent(uMsg, wParam, lParam);
		}
	}

	return true;
}

// dump 10D8DBC0
float UIAddStats::GetLayerDepth()
{
	return 0.0f;
}

// dump 10D8DC00: after a show / hide (the window is not moved): the free points and the window to the front
bool UIAddStats::UpdatePosition()
{
	std::string strText = this->GetPointsText();

	this->m_PointsLabel->SetText(strText);

	gNewUIManager.BringToFront(this->shared_from_this());
	return false;
}

// dump 10D8DBD0: a number field has the keyboard
bool UIAddStats::IsInputActive()
{
	std::vector<std::shared_ptr<UIElement>> Children = UIAddStats::GetVisibleChildren(this->m_Layout.get());

	for (std::unordered_map<int, std::shared_ptr<UILayoutGroup>>::iterator it = this->m_StatRows.begin(); it != this->m_StatRows.end(); it++)
	{
		if (std::find(Children.begin(), Children.end(), it->second) == Children.end())
		{
			continue;
		}

		std::unordered_map<int, std::shared_ptr<UIInputField>>::iterator Field = this->m_Fields.find(it->first);

		if (Field != this->m_Fields.end() && Field->second != NULL && Field->second->m_bFocus != false)
		{
			return true;
		}
	}

	return false;
}

// dump 10D8D9C0: the controls follow the window (the dump also copies the title text and drops the copy)
void UIAddStats::UpdateLayout()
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

	if (this->m_PointsLabel != NULL)
	{
		this->m_PointsLabel->SetPosition(this->m_fX, this->m_fY);
	}

	if (this->m_Layout != NULL)
	{
		this->m_Layout->SetPosition(this->m_fX, this->m_fY);
		this->m_Layout->LayoutRange(0, (int)this->m_Layout->m_Children.size());
	}
}
