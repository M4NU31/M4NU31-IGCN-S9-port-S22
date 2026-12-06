//////////////////////////////////////////////////////////////////////
// UIItemBank.cpp
#include "stdafx.h"
#include "UIItemBank.h"
#include "DllConsole.h"
#include "UIAddStats.h"
#include "ItemBankMng.h"
#include "NewUIManager.h"
#include "UIRender.h"
#include "UIItemRender.h"
#include "CharacterInfo.h"
#include "FontRenderer.h"
#include "GameProtocol.h"
#include "Language.h"

// dump 10DA26B0
UIItemModel::UIItemModel(float fX, float fY, float fWidth, float fHeight, float fScale, int iCategory, int iIndex, int iLevel) : UIElement(fX, fY, fWidth, fHeight, fScale, UI_ELEMENT_LABEL)
{
	this->m_iCategory = iCategory;
	this->m_iIndex = iIndex;
	this->m_iLevel = iLevel;
}

// dump 10DA2730: the cached item of the type in the scaled box, with the tooltip of the main
void UIItemModel::Render()
{
	BYTE* lpItem = gUIItemRender.GetCachedItem(this->m_iCategory, this->m_iIndex, this->m_iLevel);

	if (lpItem == NULL)
	{
		return;
	}

	glPushAttrib(GL_ALL_ATTRIB_BITS);	// 0xFFFFF

	gUIItemRender.RenderItem2D(lpItem, this->m_fX, this->m_fY, this->m_fScale * this->m_fWidth, this->m_fScale * this->m_fHeight, true, 1.0f);

	glPopAttrib();
}

// dump 10D588C0
void UIItemModel::Update()
{
}

// dump 10DA0F20
UIItemBank_Popup::UIItemBank_Popup(int iBitmap, float fX, float fY, float fWidth, float fHeight, float fScale, int iMode, const std::string& strText) : UIElement(fX, fY, fWidth, fHeight, fScale, UI_ELEMENT_MSGBOX), m_Title(), m_Info()
{
	this->m_iBitmap = iBitmap;
	this->m_strText = strText;
	this->m_fTextScale = fScale;
	this->m_iMode = iMode;

	this->InitLayout();
}

// dump 10DA15F0: the title and the information labels, the size (362 x 270) centered at half the height, the buttons and
// the field
void UIItemBank_Popup::InitLayout()
{
	this->m_fWidth = 0.0f;
	this->m_fHeight = 0.0f;

	this->m_Title = UILabel(9.0f, 27.0f, 345.0f, 21.0f, this->m_fTextScale, this->m_strText, FONT_ALIGN_CENTER);
	this->m_Info = UILabel(9.0f, 157.0f, 345.0f, 21.0f, this->m_fTextScale, "", FONT_ALIGN_CENTER);

	this->m_fHeight = 270.0f;
	this->m_fWidth = 362.0f;

	float fPos[2];

	CUIRender::CenterPosition(fPos, 362.0f, 270.0f, this->m_fTextScale);

	this->m_fX = fPos[0];
	this->m_fY = fPos[1] * 0.5f;	// dump 10E83BB4

	this->CreateButtons();
	this->CreateField();
}

// dump 10DA17E0: OK / Cancel (texts of the main 0xE4 / 0xE5) and + / -
void UIItemBank_Popup::CreateButtons()
{
	static const UI_ELEMENT_STYLE OkStyle[UI_ELEMENT_STYLE_COUNT] =	// dump 10E8E300
	{
		{ 583.0f, 627.0f, 98.0f, 34.0f, 98.0f, 34.0f },
		{ 583.0f, 744.0f, 98.0f, 33.0f, 98.0f, 34.0f },
		{ 583.0f, 707.0f, 98.0f, 33.0f, 98.0f, 34.0f },
		{ 583.0f, 666.0f, 98.0f, 33.0f, 98.0f, 34.0f },
	};

	static const UI_ELEMENT_STYLE CancelStyle[UI_ELEMENT_STYLE_COUNT] =	// dump 10E8E360
	{
		{ 839.0f, 629.0f, 98.0f, 33.0f, 98.0f, 33.0f },
		{ 839.0f, 666.0f, 98.0f, 33.0f, 98.0f, 33.0f },
		{ 839.0f, 705.0f, 98.0f, 33.0f, 98.0f, 33.0f },
		{ 839.0f, 745.0f, 98.0f, 33.0f, 98.0f, 33.0f },
	};

	static const UI_ELEMENT_STYLE PlusStyle[UI_ELEMENT_STYLE_COUNT] =	// dump 10E8E3C0
	{
		{ 757.0f, 708.0f, 51.0f, 28.0f, 51.0f, 28.0f },
		{ 757.0f, 708.0f, 51.0f, 28.0f, 51.0f, 28.0f },
		{ 757.0f, 747.0f, 51.0f, 28.0f, 51.0f, 28.0f },
		{ 757.0f, 708.0f, 51.0f, 28.0f, 51.0f, 28.0f },
	};

	static const UI_ELEMENT_STYLE MinusStyle[UI_ELEMENT_STYLE_COUNT] =	// dump 10E8E420
	{
		{ 695.0f, 708.0f, 51.0f, 28.0f, 51.0f, 28.0f },
		{ 695.0f, 708.0f, 51.0f, 28.0f, 51.0f, 28.0f },
		{ 695.0f, 748.0f, 51.0f, 28.0f, 51.0f, 28.0f },
		{ 695.0f, 708.0f, 51.0f, 28.0f, 51.0f, 28.0f },
	};

	this->m_Buttons.clear();

	std::shared_ptr<UIButton> OkButton = std::make_shared<UIButton>(this->m_iBitmap, 80.0f, 205.0f, 98.0f, 34.0f, this->m_fTextScale, CLanguage::GetMainTextUtf8(MAIN_TEXT_OK));	// dump 10D8ABB0, 10E8E310

	for (int n = 0; n < UI_ELEMENT_STYLE_COUNT; n++)
	{
		OkButton->SetStyle(n, &OkStyle[n]);
	}

	OkButton->SetCallback([this]() { this->Confirm(); });	// lambda 10E8E4A8 (10DA2550)

	this->m_Buttons.push_back(OkButton);

	std::shared_ptr<UIButton> CancelButton = std::make_shared<UIButton>(this->m_iBitmap, 183.0f, 205.0f, 98.0f, 33.0f, this->m_fTextScale, CLanguage::GetMainTextUtf8(MAIN_TEXT_CANCEL));	// dump 10D8ABB0, 10E8E370

	for (int n = 0; n < UI_ELEMENT_STYLE_COUNT; n++)
	{
		CancelButton->SetStyle(n, &CancelStyle[n]);
	}

	CancelButton->SetCallback([this]() { this->Cancel(); });	// lambda 10E8E4C4 (10DA2530)

	this->m_Buttons.push_back(CancelButton);

	std::shared_ptr<UIButton> PlusButton = std::make_shared<UIButton>(ITEM_BANK_BITMAP, 240.0f, 104.0f, 51.0f, 28.0f, this->m_fScale, "");	// dump 10DA0D90

	for (int n = 0; n < UI_ELEMENT_STYLE_COUNT; n++)
	{
		PlusButton->SetStyle(n, &PlusStyle[n]);
	}

	PlusButton->SetCallback([this]() { this->Increment(); });	// lambda 10E8E4E0 (10DA2520)

	this->m_Buttons.push_back(PlusButton);

	std::shared_ptr<UIButton> MinusButton = std::make_shared<UIButton>(ITEM_BANK_BITMAP, 68.0f, 104.0f, 51.0f, 28.0f, this->m_fScale, "");	// dump 10DA0D90

	for (int n = 0; n < UI_ELEMENT_STYLE_COUNT; n++)
	{
		MinusButton->SetStyle(n, &MinusStyle[n]);
	}

	MinusButton->SetCallback([this]() { this->Decrement(); });	// lambda 10E8E4FC (10DA2540)

	this->m_Buttons.push_back(MinusButton);
}

// dump 10DA1DD0: the number field (10 digits, no limit until SetMaxValue) with its background of the bitmap
void UIItemBank_Popup::CreateField()
{
	static const UI_ELEMENT_STYLE FieldStyle = { 462.0f, 777.0f, 102.0f, 26.0f, 102.0f, 26.0f };	// dump 10DA1F52..10DA1F84

	this->m_Field = std::make_shared<UIInputField>(ITEM_BANK_BITMAP, 129.0f, 105.0f, 102.0f, 26.0f, this->m_fScale, ITEM_BANK_FIELD_TEXT);	// dump 10D99770

	this->m_Field->m_iMaxLength = ITEM_BANK_FIELD_LENGTH;
	this->m_Field->m_bNumber = true;
	this->m_Field->m_iMaxValue = 0x7FFFFFFF;
	this->m_Field->m_iBackgroundBitmap = ITEM_BANK_BITMAP;
	this->m_Field->m_Background = FieldStyle;
}

// dump 10DA2340
void UIItemBank_Popup::SetText(const std::string& strText)
{
	this->m_strText = strText;
	this->m_Title.SetText(strText);
}

// dump 10DA2230
void UIItemBank_Popup::SetInfo(std::string strText)
{
	this->m_Info.SetText(strText);
}

// dump 10DA22B0
void UIItemBank_Popup::SetMaxValue(int iValue)
{
	this->m_Field->m_iMaxValue = iValue;
}

// dump 10DA22D0
void UIItemBank_Popup::SetCallback(std::function<void(int*)> Callback)
{
	this->m_Callback = Callback;
}

// dump 10DA2180: the text of the field label (not the text typed before, as the dump)
void UIItemBank_Popup::ResetValue()
{
	this->m_Field->m_strText = ITEM_BANK_FIELD_TEXT;
	this->m_Field->m_iCursor = (int)this->m_Field->m_strText.size();
	this->m_Field->m_Label.SetText(this->m_Field->m_strText);
}

// dump 10DA1320: the free slots of a bank
int UIItemBank_Popup::GetFreeCount(int iCount, int iMaxCount)
{
	return (iMaxCount - iCount >= 0) ? iMaxCount - iCount : 0;
}

// local part of 10DA1370 / 10DA14B0 / 10DA1FB0: stoi of the field label. The dump throws std::invalid_argument /
// std::out_of_range (10DA148F..10DA15D6 / 10DA209F) on a text that is not a number, which ends the client; here it is
// false and the caller does nothing.
bool UIItemBank_Popup::GetValue(int* lpValue)
{
	try
	{
		*lpValue = std::stoi(this->m_Field->m_Label.m_strText, NULL, 10);
	}
	catch (...)
	{
		return false;
	}

	return true;
}

// dump 10DA1370: the value - 1 (not below 0), only for a value above 0
void UIItemBank_Popup::Decrement()
{
	if (this->m_Field->m_bNumber == false)
	{
		return;
	}

	int iValue = 0;

	if (this->GetValue(&iValue) == false || iValue <= 0)
	{
		return;
	}

	this->m_Field->m_strText = std::to_string((iValue - 1 >= 0) ? iValue - 1 : 0);
	this->m_Field->m_iCursor = (int)this->m_Field->m_strText.size();
	this->m_Field->m_Label.SetText(this->m_Field->m_strText);
}

// dump 10DA14B0: the value + 1 while below the highest value
void UIItemBank_Popup::Increment()
{
	if (this->m_Field->m_bNumber == false)
	{
		return;
	}

	int iValue = 0;

	if (this->GetValue(&iValue) == false || iValue >= this->m_Field->m_iMaxValue)
	{
		return;
	}

	this->m_Field->m_strText = std::to_string(iValue + 1);
	this->m_Field->m_iCursor = (int)this->m_Field->m_strText.size();
	this->m_Field->m_Label.SetText(this->m_Field->m_strText);
}

// dump 10DA1FB0: the callback gets the value, the popup closes
void UIItemBank_Popup::Confirm()
{
	if (this->m_Callback)
	{
		int iValue = 0;

		if (this->GetValue(&iValue) == false)
		{
			return;
		}

		this->m_Callback(&iValue);
	}

	this->m_bOpen = false;
}

// dump 10DA1340: the callback gets 0, the popup closes
void UIItemBank_Popup::Cancel()
{
	if (this->m_Callback)
	{
		int iValue = 0;

		this->m_Callback(&iValue);
	}

	this->m_bOpen = false;
}

// dump 10DA20C0
void UIItemBank_Popup::Render()
{
	if (this->m_bOpen == false)
	{
		return;
	}

	this->RenderFrame();

	this->m_Title.SetPosition(this->m_fX, this->m_fY);
	this->m_Title.Render();

	this->m_Info.SetPosition(this->m_fX, this->m_fY);
	this->m_Info.Render();

	this->m_Field->SetPosition(this->m_fX, this->m_fY);
	this->m_Field->Render();
}

// dump 10DA25A0: the box (584, 340, 362 x 270 of the bitmap), then the buttons
void UIItemBank_Popup::RenderFrame()
{
	CUIRender::RenderImage(ITEM_BANK_BITMAP, this->m_fX, this->m_fY, 362.0f, 270.0f, 584.0f, 340.0f, 362.0f, 270.0f, this->m_fTextScale);

	this->RenderButtons(this->m_fX, this->m_fY);
}

// dump 10DA2630
void UIItemBank_Popup::RenderButtons(float fX, float fY)
{
	for (std::vector<std::shared_ptr<UIElement>>::iterator it = this->m_Buttons.begin(); it != this->m_Buttons.end(); it++)
	{
		glPushAttrib(GL_ALL_ATTRIB_BITS);	// 0xFFFFF

		UIButton* lpButton = dynamic_cast<UIButton*>(it->get());

		lpButton->SetPosition(this->m_fX, this->m_fY);
		lpButton->Render();

		glPopAttrib();
	}
}

// dump 10D588C0
void UIItemBank_Popup::Update()
{
}

// dump 10DA23A0: open, a click goes to the first button under the mouse (true) or to the field (false); a move sets the
// hover states
bool UIItemBank_Popup::UpdateMouseEvent(UINT uMsg, WPARAM wParam, LPARAM lParam)
{
	if (this->m_bOpen == false)
	{
		return false;
	}

	if (uMsg == WM_LBUTTONDOWN)
	{
		const size_t iButtonCount = this->m_Buttons.size();

		for (size_t n = 0; n < iButtonCount && n < this->m_Buttons.size(); n++)
		{
			bool bClicked = this->m_Buttons[n]->Click(gCharacterInfo.m_iMouseX, gCharacterInfo.m_iMouseY, true, this->m_fX, this->m_fY);

			this->m_Buttons[n]->SetState(bClicked != false ? UI_STATE_PRESSED : UI_STATE_NORMAL);

			if (bClicked != false)
			{
				return true;
			}
		}

		if (this->m_Field != NULL)
		{
			this->m_Field->UpdateMouseEvent(WM_LBUTTONDOWN, wParam, lParam);
		}

		return false;
	}

	if (uMsg == WM_MOUSEMOVE)
	{
		const size_t iButtonCount = this->m_Buttons.size();

		for (size_t n = 0; n < iButtonCount && n < this->m_Buttons.size(); n++)
		{
			this->m_Buttons[n]->SetHoverState(gCharacterInfo.m_iMouseX, gCharacterInfo.m_iMouseY);
		}
	}

	return false;
}

// dump 10DA2380
bool UIItemBank_Popup::UpdateKeyEvent(UINT uMsg, WPARAM wParam, LPARAM lParam)
{
	if (this->m_Field != NULL)
	{
		this->m_Field->UpdateKeyEvent(uMsg, wParam, lParam);
	}

	return true;
}

// dump 10D9A5C0
UIItemBank::UIItemBank(float fX, float fY, float fScale, const std::string& strTitle)
{
	static const UI_ELEMENT_STYLE DepositStyle[UI_ELEMENT_STYLE_COUNT] =	// dump 10D9A7F5..10D9A89F
	{
		{ 757.0f, 708.0f, 51.0f, 28.0f, 51.0f, 28.0f },
		{ 757.0f, 708.0f, 51.0f, 28.0f, 51.0f, 28.0f },
		{ 757.0f, 747.0f, 51.0f, 28.0f, 51.0f, 28.0f },
		{ 757.0f, 708.0f, 51.0f, 28.0f, 51.0f, 28.0f },
	};

	static const UI_ELEMENT_STYLE WithdrawStyle[UI_ELEMENT_STYLE_COUNT] =	// dump 10D9A8A9..10D9A9CB
	{
		{ 695.0f, 708.0f, 51.0f, 28.0f, 51.0f, 28.0f },
		{ 695.0f, 708.0f, 51.0f, 28.0f, 51.0f, 28.0f },
		{ 695.0f, 748.0f, 51.0f, 28.0f, 51.0f, 28.0f },
		{ 695.0f, 708.0f, 51.0f, 28.0f, 51.0f, 28.0f },
	};

	static const UI_ELEMENT_STYLE PriceStyle[UI_ELEMENT_STYLE_COUNT] =	// dump 10D9A9D5..10D9AABF
	{
		{ 586.0f, 87.0f, 127.0f, 36.0f, 127.0f, 36.0f },
		{ 720.0f, 87.0f, 127.0f, 36.0f, 127.0f, 36.0f },
		{ 586.0f, 127.0f, 127.0f, 36.0f, 127.0f, 36.0f },
		{ 720.0f, 125.0f, 127.0f, 36.0f, 127.0f, 36.0f },
	};

	this->m_strTitle = strTitle;
	this->m_iTab = ITEM_BANK_TAB_ITEMS;
	this->m_ullTick = GetTickCount64();

	memcpy(this->m_DepositStyle, DepositStyle, sizeof(this->m_DepositStyle));
	memcpy(this->m_WithdrawStyle, WithdrawStyle, sizeof(this->m_WithdrawStyle));
	memcpy(this->m_PriceStyle, PriceStyle, sizeof(this->m_PriceStyle));

	this->m_strName = strTitle;

	this->m_fX = fX;
	this->m_fY = fY;
	this->m_fWidth = 0.0f;
	this->m_fHeight = 0.0f;
	this->m_fScale = fScale;

	this->m_ullMouseTime = GetTickCount64();

	this->InitFrame();
	this->InitTabLayout();
	this->AddTab(gLanguage.GetText(LANGUAGE_ITEM_BANK, ITEM_BANK_TEXT_TITLE), ITEM_BANK_TAB_ITEMS);
	this->AddTab(gLanguage.GetText(LANGUAGE_ITEM_BANK, ITEM_BANK_TEXT_OPTIONS), ITEM_BANK_TAB_OPTIONS);
	this->InitItemsTab();
	this->InitOptionsTab();
	this->SelectTab(ITEM_BANK_TAB_ITEMS);
	this->UpdateLayout();

	this->m_Popup = std::make_shared<UIItemBank_Popup>(ITEM_BANK_BITMAP, 250.0f, 250.0f, 100.0f, 100.0f, this->m_fScale, ITEM_BANK_POPUP_DEPOSIT, " ");	// dump 10DA0F20, 10E8E0D8

	std::string strText = gLanguage.GetText(LANGUAGE_ITEM_BANK, ITEM_BANK_TEXT_CONFIRM);

	this->m_MsgBox = std::make_shared<UIMsgBox>(ITEM_BANK_MSGBOX_BITMAP, 250.0f, 250.0f, 280.0f, 90.0f, this->m_fScale, UI_MSGBOX_YES_NO, strText);	// dump 10DA5DF0

	gNewUIManager.m_Popups.push_back(this->m_Popup);
}

// dump 10D9B780 / 10D9AF60
UIItemBank::~UIItemBank()
{
}

// dump 10D9E180: the frame (10E8E2D0) centered, the close button, the title and the subtitle
void UIItemBank::InitFrame()
{
	static const UI_ELEMENT_STYLE Frame[2] =	// dump 10E8E2D0
	{
		{ 0.0f, 0.0f, 565.0f, 82.0f, 565.0f, 82.0f },
		{ 0.0f, 83.0f, 565.0f, 569.0f, 565.0f, 569.0f },
	};

	static const UI_ELEMENT_STYLE CloseStyle[UI_ELEMENT_STYLE_COUNT] =	// dump 10E8E2B0 / 10E8E270 / 10E8DFB0 / 10E8E2A0 / 10E8E280
	{
		{ 900.0f, 40.0f, 30.0f, 30.0f, 30.0f, 30.0f },
		{ 870.0f, 10.0f, 30.0f, 30.0f, 30.0f, 30.0f },
		{ 870.0f, 40.0f, 30.0f, 30.0f, 30.0f, 30.0f },
		{ 900.0f, 10.0f, 30.0f, 30.0f, 30.0f, 30.0f },
	};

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

	std::unique_ptr<UIButton> CloseButton(new UIButton(ITEM_BANK_BITMAP, 479.0f, 35.0f, CloseStyle[0].fWidth, CloseStyle[0].fHeight, this->m_fScale, ""));	// dump 10D8AC90

	for (int n = 0; n < UI_ELEMENT_STYLE_COUNT; n++)
	{
		CloseButton->SetStyle(n, &CloseStyle[n]);
	}

	CloseButton->SetCallback([this]() { this->Close(); });	// lambda 10E8E210 (10D8EFB0)

	this->m_Buttons.push_back(std::shared_ptr<UIElement>(std::move(CloseButton)));

	this->m_TitleLabel.reset(new UILabel(28.0f, 31.0f, 509.0f, 39.0f, this->m_fScale, this->m_strTitle, FONT_ALIGN_CENTER));	// dump 10D8AEC0

	this->m_TitleLabel->m_fColor[0] = 198.0f;
	this->m_TitleLabel->m_fColor[1] = 157.0f;
	this->m_TitleLabel->m_fColor[2] = 0.0f;

	this->m_SubtitleLabel.reset(new UILabel(15.0f, 86.0f, 538.0f, 58.0f, this->m_fScale, gLanguage.GetText(LANGUAGE_ITEM_BANK, ITEM_BANK_TEXT_SUBTITLE), FONT_ALIGN_CENTER));	// dump 10D8FA30

	this->m_SubtitleLabel->m_fColor[0] = 198.0f;
	this->m_SubtitleLabel->m_fColor[1] = 157.0f;
	this->m_SubtitleLabel->m_fColor[2] = 0.0f;
}

// dump 10D9F340
void UIItemBank::InitTabLayout()
{
	this->m_TabLayout = std::shared_ptr<UILayoutGroup>(new UILayoutGroup(21.0f, 146.0f, 528.0f, 33.0f, this->m_fScale, 1, 1));	// dump 10D8B040

	this->m_TabLayout->SetSpacing(0.0f);
	this->m_TabLayout->SetPadding(0.0f, 0.0f, 0.0f, 0.0f);
}

// dump 10D9EE00: a 262 x 33 tab of the tab layout (also in m_Buttons); the first one is selected (state 0, the others are
// drawn with the state 1 style once another tab is clicked)
void UIItemBank::AddTab(std::string strText, int iTab)
{
	static const UI_ELEMENT_STYLE TabStyle[UI_ELEMENT_STYLE_COUNT] =	// dump 10E8E078
	{
		{ 583.0f, 174.0f, 262.0f, 33.0f, 262.0f, 33.0f },
		{ 583.0f, 212.0f, 262.0f, 33.0f, 262.0f, 33.0f },
		{ 583.0f, 254.0f, 262.0f, 33.0f, 262.0f, 33.0f },
		{ 583.0f, 296.0f, 262.0f, 33.0f, 262.0f, 33.0f },
	};

	std::shared_ptr<UIButton> Tab = std::make_shared<UIButton>(ITEM_BANK_BITMAP, 0.0f, 0.0f, 262.0f, 33.0f, this->m_fScale, strText);

	for (int n = 0; n < UI_ELEMENT_STYLE_COUNT; n++)
	{
		Tab->SetStyle(n, &TabStyle[n]);
	}

	Tab->SetCallback([this, iTab, Tab]()	// lambda 10E8E22C (10DA0980; the dump keeps a shared_ptr of the tab)
	{
		if (this->m_SelectedTab != NULL)
		{
			this->m_SelectedTab->SetState(UI_STATE_DISABLED);
		}

		this->m_SelectedTab = Tab;

		this->m_SelectedTab->SetState(UI_STATE_NORMAL);

		this->SelectTab(iTab);
	});

	this->m_TabLayout->AddChild(Tab);

	this->m_Buttons.push_back(Tab);

	if (iTab == ITEM_BANK_TAB_ITEMS)
	{
		this->m_SelectedTab = Tab;
		this->m_SelectedTab->SetState(UI_STATE_NORMAL);
	}
}

// dump 10D9E640 / 10D9D880 (10D9A340): a 2 x 34 separator of the headers
std::shared_ptr<UILabel> UIItemBank::CreateSeparator()
{
	static const UI_ELEMENT_STYLE SeparatorStyle = { 542.0f, 696.0f, 2.0f, 17.0f, 2.0f, 34.0f };	// dump 10D9E89F..10D9E8D1 / 10E8E290

	std::shared_ptr<UILabel> Separator = std::make_shared<UILabel>(0.0f, 0.0f, 2.0f, 34.0f, this->m_fScale, "", FONT_ALIGN_CENTER);

	Separator->m_iImage = ITEM_BANK_BITMAP;
	Separator->m_fImageU = SeparatorStyle.fU;
	Separator->m_fImageV = SeparatorStyle.fV;
	Separator->m_fImageUWidth = SeparatorStyle.fUWidth;
	Separator->m_fImageVHeight = SeparatorStyle.fVHeight;
	Separator->m_fImageWidth = SeparatorStyle.fWidth;
	Separator->m_fImageHeight = SeparatorStyle.fHeight;

	return Separator;
}

// dump 10D9E640: the rows list (21, 215, 528 x 386) and the header (21, 181, 528 x 34): a 46 px space, Item Name (225),
// Amount (115) and Withdraw/Deposit (135) between separators
void UIItemBank::InitItemsTab()
{
	this->m_ItemsList = std::shared_ptr<UILayoutGroup>(new UILayoutGroup(21.0f, 215.0f, 528.0f, 386.0f, this->m_fScale, 0, 1));	// dump 10D8B040

	this->m_ItemsList->SetSpacing(0.0f);
	this->m_ItemsList->SetPadding(0.0f, 0.0f, 0.0f, 0.0f);

	this->m_ItemsHeader = std::shared_ptr<UILayoutGroup>(new UILayoutGroup(21.0f, 181.0f, 528.0f, 34.0f, this->m_fScale, 1, 1));	// dump 10D8B040

	this->m_ItemsHeader->SetSpacing(0.0f);
	this->m_ItemsHeader->SetPadding(0.0f, 0.0f, 0.0f, 0.0f);

	std::shared_ptr<UILabel> Separators[2];

	for (int n = 0; n < 2; n++)
	{
		Separators[n] = this->CreateSeparator();
	}

	std::shared_ptr<UILabel> Space = std::make_shared<UILabel>(0.0f, 0.0f, 46.0f, 34.0f, this->m_fScale, "", FONT_ALIGN_CENTER);	// dump 10D9E99B

	std::shared_ptr<UILabel> Columns[3];
	static const int ColumnText[3] = { ITEM_BANK_TEXT_ITEM_NAME, ITEM_BANK_TEXT_AMOUNT, ITEM_BANK_TEXT_WITHDRAW_DEPOSIT };
	static const float ColumnWidth[3] = { 225.0f, 115.0f, 135.0f };	// dump 10D9E9D4 / 10D9EA88 / 10D9EB3C

	for (int n = 0; n < 3; n++)
	{
		Columns[n] = std::make_shared<UILabel>(0.0f, 0.0f, ColumnWidth[n], 34.0f, this->m_fScale, gLanguage.GetText(LANGUAGE_ITEM_BANK, ColumnText[n]), FONT_ALIGN_CENTER);	// dump 10D9A260

		Columns[n]->m_fColor[0] = 198.0f;
		Columns[n]->m_fColor[1] = 157.0f;
		Columns[n]->m_fColor[2] = 0.0f;
	}

	this->m_ItemsHeader->AddChild(Space);
	this->m_ItemsHeader->AddChild(Columns[0]);
	this->m_ItemsHeader->AddChild(Separators[0]);
	this->m_ItemsHeader->AddChild(Columns[1]);
	this->m_ItemsHeader->AddChild(Separators[1]);
	this->m_ItemsHeader->AddChild(Columns[2]);
}

// dump 10D9D880: the rows list and the header of the options: Level (90), Name (133), Slots (75) and Price (213) between
// separators
void UIItemBank::InitOptionsTab()
{
	this->m_OptionsList = std::shared_ptr<UILayoutGroup>(new UILayoutGroup(21.0f, 215.0f, 528.0f, 386.0f, this->m_fScale, 0, 1));	// dump 10D8B040

	this->m_OptionsList->SetSpacing(0.0f);
	this->m_OptionsList->SetPadding(0.0f, 0.0f, 0.0f, 0.0f);

	this->m_OptionsHeader = std::shared_ptr<UILayoutGroup>(new UILayoutGroup(21.0f, 181.0f, 528.0f, 34.0f, this->m_fScale, 1, 1));	// dump 10D8B040

	this->m_OptionsHeader->SetSpacing(0.0f);
	this->m_OptionsHeader->SetPadding(0.0f, 0.0f, 0.0f, 0.0f);

	std::shared_ptr<UILabel> Separators[3];

	for (int n = 0; n < 3; n++)
	{
		Separators[n] = this->CreateSeparator();
	}

	std::shared_ptr<UILabel> Columns[4];
	static const int ColumnText[4] = { ITEM_BANK_TEXT_LEVEL, ITEM_BANK_TEXT_NAME, ITEM_BANK_TEXT_SLOTS, ITEM_BANK_TEXT_PRICE };
	static const float ColumnWidth[4] = { 90.0f, 133.0f, 75.0f, 213.0f };	// dump 10D9DC3F / 10D9DCF3 / 10D9DDA7 / 10D9DE5B

	for (int n = 0; n < 4; n++)
	{
		Columns[n] = std::make_shared<UILabel>(0.0f, 0.0f, ColumnWidth[n], 34.0f, this->m_fScale, gLanguage.GetText(LANGUAGE_ITEM_BANK, ColumnText[n]), FONT_ALIGN_CENTER);	// dump 10D9A260

		Columns[n]->m_fColor[0] = 198.0f;
		Columns[n]->m_fColor[1] = 157.0f;
		Columns[n]->m_fColor[2] = 0.0f;
	}

	this->m_OptionsHeader->AddChild(Columns[0]);
	this->m_OptionsHeader->AddChild(Separators[0]);
	this->m_OptionsHeader->AddChild(Columns[1]);
	this->m_OptionsHeader->AddChild(Separators[1]);
	this->m_OptionsHeader->AddChild(Columns[2]);
	this->m_OptionsHeader->AddChild(Separators[2]);
	this->m_OptionsHeader->AddChild(Columns[3]);
}

// dump 10D9F8F0: the list of the tab is shown, its header and list become the current ones
void UIItemBank::SelectTab(int iTab)
{
	this->m_iTab = iTab;

	this->m_ItemsList->m_bVisible = false;
	this->m_OptionsList->m_bVisible = false;

	if (this->m_iTab == ITEM_BANK_TAB_ITEMS)
	{
		this->m_ItemsList->m_bVisible = true;
		this->m_Header = this->m_ItemsHeader;
		this->m_List = this->m_ItemsList;
	}
	else if (this->m_iTab == ITEM_BANK_TAB_OPTIONS)
	{
		this->m_OptionsList->m_bVisible = true;
		this->m_Header = this->m_OptionsHeader;
		this->m_List = this->m_OptionsList;
	}

	this->UpdateLayout();
}

// dump 10D9D360: the controls follow the window
void UIItemBank::UpdateLayout()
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

	if (this->m_TabLayout != NULL)
	{
		this->m_TabLayout->SetPosition(this->m_fX, this->m_fY);
		this->m_TabLayout->Layout();
	}

	if (this->m_Header != NULL)
	{
		this->m_Header->SetPosition(this->m_fX, this->m_fY);
		this->m_Header->Layout();
	}

	if (this->m_List != NULL)
	{
		this->m_List->SetPosition(this->m_fX, this->m_fY);
		this->m_List->LayoutRange(this->m_List->m_iScroll, (int)this->m_List->m_Children.size());
	}
}

// dump 10D9D850
void UIItemBank::ClearRows(bool bKeepFirst)
{
	if (this->m_ItemsList != NULL)
	{
		this->m_ItemsList->Clear(bKeepFirst);
	}

	if (this->m_OptionsList != NULL)
	{
		this->m_OptionsList->Clear(bKeepFirst);
	}
}

// dump 10D9B300 / 10D9B460 / 10D9B5C0: a button of a row group (bitmap 0x18720)
std::shared_ptr<UIButton> UIItemBank::AddRowButton(UILayoutGroup* lpGroup, const UI_ELEMENT_STYLE* lpStyle, float fX, float fWidth, float fHeight, std::string strText, std::function<void()> Callback)
{
	std::shared_ptr<UIButton> Button = std::make_shared<UIButton>(ITEM_BANK_BITMAP, fX, 0.0f, fWidth, fHeight, this->m_fScale, strText);	// dump 10D8ABB0

	for (int n = 0; n < UI_ELEMENT_STYLE_COUNT; n++)
	{
		Button->SetStyle(n, &lpStyle[n]);
	}

	Button->SetCallback(Callback);

	lpGroup->AddChild(Button);

	return Button;
}

// dump 10D9B7B0: a row of the Items tab (524 x 46, background 10, 684, 524 x 40): the model of the bank item (or an empty
// label without the bank), the name (left) and "count/max" in the color, and the + / - buttons (deposit / withdraw)
void UIItemBank::AddItemRow(std::string strName, std::string strPrice, int iCount, int iMaxCount, int iType, const BYTE* lpColor)
{
	static const UI_ELEMENT_STYLE RowStyle = { 10.0f, 684.0f, 524.0f, 40.0f, 0.0f, 0.0f };	// dump 10E8E2C0

	std::shared_ptr<UILayoutGroup> Row = std::shared_ptr<UILayoutGroup>(new UILayoutGroup(0.0f, 0.0f, 524.0f, 46.0f, this->m_fScale, 1, 1));	// dump 10D9A4D0

	Row->SetSpacing(0.0f);
	Row->SetPadding(0.0f, 0.0f, 0.0f, 0.0f);
	Row->SetBackground(RowStyle, ITEM_BANK_BITMAP);

	ITEM_BANK_DATA* lpBank = gItemBankMng.GetBank(iType);

	if (lpBank != NULL)
	{
		Row->AddChild(std::make_shared<UIItemModel>(0.0f, 0.0f, 46.0f, 43.0f, this->m_fScale, lpBank->wItem >> 9, lpBank->wItem & 0x1FF, lpBank->btItemLevel));
	}
	else
	{
		Row->AddChild(std::make_shared<UILabel>(0.0f, 0.0f, 46.0f, 43.0f, this->m_fScale, " ", FONT_ALIGN_CENTER));	// dump 10E8E0F4
	}

	std::shared_ptr<UILabel> Name = std::make_shared<UILabel>(0.0f, 0.0f, 225.0f, 43.0f, this->m_fScale, strName, FONT_ALIGN_LEFT);	// dump 10D9A260
	std::shared_ptr<UILabel> Amount = std::make_shared<UILabel>(0.0f, 0.0f, 122.0f, 43.0f, this->m_fScale, std::to_string(iCount) + gLanguage.GetText(LANGUAGE_ITEM_BANK, ITEM_BANK_TEXT_SLASH) + std::to_string(iMaxCount), FONT_ALIGN_CENTER);	// dump 10D9A260

	for (int n = 0; n < 3; n++)
	{
		Name->m_fColor[n] = (float)lpColor[n];
		Amount->m_fColor[n] = (float)lpColor[n];
	}

	Row->AddChild(Name);
	Row->AddChild(Amount);

	std::shared_ptr<UILayoutGroup> Buttons = std::shared_ptr<UILayoutGroup>(new UILayoutGroup(0.0f, 3.0f, 127.0f, 37.0f, this->m_fScale, 1, 1));	// dump 10D9A4D0

	Buttons->SetSpacing(0.0f);
	Buttons->SetPadding(0.0f, 0.0f, 0.0f, 0.0f);

	this->AddRowButton(Buttons.get(), this->m_DepositStyle, 0.0f, 65.0f, 38.0f, "", [this, strName, iType, iCount, iMaxCount]() { this->OpenDeposit(strName, iType, iCount, iMaxCount); });	// dump 10D9B460, lambda 10E8E168 (10DA0900)
	this->AddRowButton(Buttons.get(), this->m_WithdrawStyle, 0.0f, 65.0f, 38.0f, "", [this, strName, iType, iCount, iMaxCount]() { this->OpenWithdraw(strName, iType, iCount, iMaxCount); });	// dump 10D9B300, lambda 10E8E184 (10DA0950)

	Row->AddChild(Buttons);

	this->m_ItemsList->AddChild(Row);
	this->m_ItemsList->LayoutRange(this->m_ItemsList->m_iScroll, (int)this->m_ItemsList->m_Children.size());
}

// dump 10D9C480: a row of the Options tab (524 x 40): the level ("New", else "level+1 -> next+1"), the name (left), the
// slots ("max", else "max -> next max") in the color and the price button (purchase confirmation)
void UIItemBank::AddOptionRow(int iType, int iLevel, int iNextLevel, int iMaxCount, int iNextMaxCount, std::string strName, std::string strPrice, const BYTE* lpColor)
{
	static const UI_ELEMENT_STYLE RowStyle = { 10.0f, 684.0f, 524.0f, 40.0f, 0.0f, 0.0f };	// dump 10E8E2C0

	std::shared_ptr<UILayoutGroup> Row = std::shared_ptr<UILayoutGroup>(new UILayoutGroup(0.0f, 0.0f, 524.0f, 40.0f, this->m_fScale, 1, 1));	// dump 10D9A4D0

	Row->SetSpacing(0.0f);
	Row->SetPadding(0.0f, 0.0f, 0.0f, 0.0f);
	Row->SetBackground(RowStyle, ITEM_BANK_BITMAP);

	std::string strArrow = gLanguage.GetText(LANGUAGE_ITEM_BANK, ITEM_BANK_TEXT_ARROW);
	std::string strLevel;

	if (iLevel == -1)
	{
		strLevel = gLanguage.GetText(LANGUAGE_ITEM_BANK, ITEM_BANK_TEXT_NEW);
	}
	else
	{
		DWORD dwDisplayLevel = static_cast<DWORD>(iLevel) + 1u;
		DWORD dwDisplayNextLevel = static_cast<DWORD>(iNextLevel) + 1u;
		int iDisplayLevel;
		int iDisplayNextLevel;

		memcpy(&iDisplayLevel, &dwDisplayLevel, sizeof(iDisplayLevel));
		memcpy(&iDisplayNextLevel, &dwDisplayNextLevel, sizeof(iDisplayNextLevel));
		strLevel = std::to_string(iDisplayLevel) + strArrow + std::to_string(iDisplayNextLevel);
	}
	std::string strSlots = (iLevel == -1) ? std::to_string(iMaxCount) : std::to_string(iMaxCount) + strArrow + std::to_string(iNextMaxCount);

	std::shared_ptr<UILabel> Level = std::make_shared<UILabel>(0.0f, 0.0f, 90.0f, 37.0f, this->m_fScale, strLevel, FONT_ALIGN_CENTER);	// dump 10D9A260
	std::shared_ptr<UILabel> Name = std::make_shared<UILabel>(0.0f, 0.0f, 133.0f, 37.0f, this->m_fScale, strName, FONT_ALIGN_LEFT);	// dump 10D9A260
	std::shared_ptr<UILabel> Slots = std::make_shared<UILabel>(0.0f, 0.0f, 75.0f, 37.0f, this->m_fScale, strSlots, FONT_ALIGN_CENTER);	// dump 10D9A260

	for (int n = 0; n < 3; n++)
	{
		Level->m_fColor[n] = (float)lpColor[n];
		Name->m_fColor[n] = (float)lpColor[n];
		Slots->m_fColor[n] = (float)lpColor[n];
	}

	Row->AddChild(Level);
	Row->AddChild(Name);
	Row->AddChild(Slots);

	std::shared_ptr<UILayoutGroup> Buttons = std::shared_ptr<UILayoutGroup>(new UILayoutGroup(0.0f, 0.0f, 127.0f, 37.0f, this->m_fScale, 1, 1));	// dump 10D9A4D0

	Buttons->SetSpacing(0.0f);
	Buttons->SetPadding(0.0f, 0.0f, 0.0f, 0.0f);

	this->AddRowButton(Buttons.get(), this->m_PriceStyle, 45.0f, 127.0f, 36.0f, strPrice, [this, iType, iNextLevel]() { this->ConfirmPurchase(iType, iNextLevel); });	// dump 10D9B5C0, lambda 10E8E1A0 (10DA08F0)

	Row->AddChild(Buttons);

	this->m_OptionsList->AddChild(Row);
	this->m_OptionsList->LayoutRange(this->m_OptionsList->m_iScroll, (int)this->m_OptionsList->m_Children.size());
}

// dump 10D9F090: the popup asks for the amount to deposit (up to the free slots, at most 400): C1 FA:2C {type, amount}
void UIItemBank::OpenDeposit(std::string strName, int iType, int iCount, int iMaxCount)
{
	this->m_Popup->m_iMode = ITEM_BANK_POPUP_DEPOSIT;
	this->m_Popup->SetText(gLanguage.GetText(LANGUAGE_ITEM_BANK, ITEM_BANK_TEXT_DEPOSIT_TO) + strName);

	int iMax = UIItemBank_Popup::GetFreeCount(iCount, iMaxCount);

	this->m_Popup->SetMaxValue((iMax > ITEM_BANK_MAX_AMOUNT) ? ITEM_BANK_MAX_AMOUNT : iMax);
	this->m_Popup->ResetValue();
	this->m_Popup->m_bOpen = true;
	this->m_Popup->SetInfo(std::string());

	std::shared_ptr<CNewUIObj> Self = this->shared_from_this();	// the dump captures shared_from_this

	this->m_Popup->SetCallback([Self, iType](int* lpValue)	// lambda 10E8E1D8 (10DA0A10)
	{
		if (*lpValue > 0)
		{
			gGameProtocol.CGItemBankDepositSend(iType, *lpValue);
		}
	});
}

// dump 10DA00A0: the popup asks for the amount to withdraw (up to the items stored, at most 400) and shows the commission
// of the bank: C1 FA:2D {type, amount}
void UIItemBank::OpenWithdraw(std::string strName, int iType, int iCount, int iMaxCount)
{
	BYTE btCoinType = ITEM_BANK_COIN_FREE;
	int iValue = 0;

	gItemBankMng.GetCommission(iType, &btCoinType, &iValue);

	this->m_Popup->m_iMode = ITEM_BANK_POPUP_WITHDRAW;
	this->m_Popup->SetText(gLanguage.GetText(LANGUAGE_ITEM_BANK, ITEM_BANK_TEXT_WITHDRAW_FROM) + strName);
	this->m_Popup->SetMaxValue((iCount > ITEM_BANK_MAX_AMOUNT) ? ITEM_BANK_MAX_AMOUNT : iCount);
	this->m_Popup->ResetValue();
	this->m_Popup->m_bOpen = true;

	if (iValue > 0 && btCoinType != ITEM_BANK_COIN_FREE)
	{
		char szText[0x100];

		memset(szText, 0, sizeof(szText));

		std::string strPrice = gItemBankMng.GetPriceText(iValue, btCoinType);
		std::string strFormat = gLanguage.GetText(LANGUAGE_ITEM_BANK, ITEM_BANK_TEXT_COMMISSION);

		sprintf_s(szText, strFormat.c_str(), strPrice.c_str());

		this->m_Popup->SetInfo(szText);
	}
	else
	{
		this->m_Popup->SetInfo(gLanguage.GetText(LANGUAGE_ITEM_BANK, ITEM_BANK_TEXT_NO_COMMISSION));
	}

	std::shared_ptr<CNewUIObj> Self = this->shared_from_this();	// the dump captures shared_from_this

	this->m_Popup->SetCallback([Self, iType](int* lpValue)	// lambda 10E8E1F4 (10DA0930)
	{
		if (*lpValue > 0)
		{
			gGameProtocol.CGItemBankWithdrawSend(iType, *lpValue);
		}
	});
}

// dump 10D9D4C0 (price button): the Yes / No box with the withdraw fee of the bank (text 44, or text 43 without one) and
// "Do you want to buy?"; Yes sends C1 FA:2B {type, level}
void UIItemBank::ConfirmPurchase(int iType, int iLevel)
{
	this->m_MsgBox->m_iType = UI_MSGBOX_YES_NO;
	this->m_MsgBox->CreateButtons();

	BYTE btCoinType = ITEM_BANK_COIN_FREE;
	int iValue = 0;
	std::string strText;

	gItemBankMng.GetCommission(iType, &btCoinType, &iValue);

	if (iValue <= 0 || btCoinType == ITEM_BANK_COIN_FREE)
	{
		strText = gLanguage.GetText(LANGUAGE_ITEM_BANK, ITEM_BANK_TEXT_FREE_BANK) + " " + gLanguage.GetText(LANGUAGE_ITEM_BANK, ITEM_BANK_TEXT_BUY);
	}
	else
	{
		char szText[0x100];

		memset(szText, 0, sizeof(szText));

		std::string strPrice = gItemBankMng.GetPriceText(iValue, btCoinType);
		std::string strFormat = gLanguage.GetText(LANGUAGE_ITEM_BANK, ITEM_BANK_TEXT_WITHDRAW_FEE);

		sprintf_s(szText, strFormat.c_str(), strPrice.c_str());

		strText = std::string(szText) + " " + gLanguage.GetText(LANGUAGE_ITEM_BANK, ITEM_BANK_TEXT_BUY);
	}

	this->m_MsgBox->SetText(strText);

	std::shared_ptr<CNewUIObj> Self = this->shared_from_this();	// the dump captures shared_from_this

	this->m_MsgBox->SetCallback([Self, iType, iLevel](bool bResult)	// lambda 10E8E1BC (10DA08D0)
	{
		if (bResult != false)
		{
			gGameProtocol.CGItemBankPurchaseSend(iType, iLevel);
		}
	});

	this->m_MsgBox->m_bOpen = true;
}

// dump 10D9F590 (S2C FA:2B / 2C / 2D): the box as OK with "title text"; its callback (lambda 10E8E248, 10D964B0) does
// nothing
void UIItemBank::ShowMessage(std::string strTitle, std::string strText)
{
	this->m_MsgBox->m_iType = UI_MSGBOX_OK;
	this->m_MsgBox->CreateButtons();
	this->m_MsgBox->SetText(strTitle + " " + strText);
	std::shared_ptr<CNewUIObj> Self = this->shared_from_this();

	this->m_MsgBox->SetCallback([Self](bool bResult) {});
	this->m_MsgBox->m_bOpen = true;
}

// dump 10D9F530
bool UIItemBank::Render()
{
	if (this->IsVisible() != false)
	{
		this->RenderFrame();

		if (this->m_Header != NULL)
		{
			this->m_Header->Render();
		}

		if (this->m_List != NULL)
		{
			this->m_List->Render();
		}

		if (this->m_Popup->m_bOpen != false)
		{
			this->m_Popup->Render();
		}

		if (this->m_MsgBox->m_bOpen != false)
		{
			this->m_MsgBox->Render();
		}
	}

	return true;
}

// dump 10DA0C20: the pieces of the frame, the buttons (close and the tabs), the title and the subtitle; the main flag of
// a mouse on an interface is set
void UIItemBank::RenderFrame()
{
	float fY = this->m_fY;

	for (std::vector<UI_ELEMENT_STYLE>::iterator it = this->m_Frame.begin(); it != this->m_Frame.end(); it++)
	{
		CUIRender::RenderImage(ITEM_BANK_BITMAP, this->m_fX, fY, it->fWidth, it->fHeight, it->fU, it->fV, it->fUWidth, it->fVHeight, this->m_fScale);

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

// dump 10DA0D30 (its three float arguments are not read)
void UIItemBank::RenderButtons()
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

// dump 10D9F980
bool UIItemBank::Update()
{
	if (this->IsVisible() == false)
	{
		return false;
	}

	if (GetTickCount64() - this->m_ullTick > ITEM_BANK_UPDATE_TIME)
	{
		this->m_ullTick = GetTickCount64();
	}

	return true;
}

// dump 10D56490
bool UIItemBank::IsMouseInWindow()
{
	if (this->IsVisible() == false)
	{
		return false;
	}

	float fX = (float)gCharacterInfo.m_iMouseX;
	float fY = (float)gCharacterInfo.m_iMouseY;

	return fX >= this->m_fX && this->m_fScale * this->m_fWidth + this->m_fX >= fX && fY >= this->m_fY && this->m_fScale * this->m_fHeight + this->m_fY >= fY;
}

// dump 10D9FA00: (1 ms apart) the wheel scrolls the list under the mouse (true), else true in the window; a click goes to
// the open message box or popup (true), else to the buttons (close, tabs), the controls of the rows (UIAddStats 10D8E920)
// and the title bar, the result is the mouse in the window; a button up ends the drag; a move goes to the open box and
// popup, drags and sets the hover states. The move writes the mouse in the title of the DLL console (10D2EEF0).
bool UIItemBank::UpdateMouseEvent(UINT uMsg, WPARAM wParam, LPARAM lParam)
{
	if (this->IsVisible() == false)
	{
		return false;
	}

	if (GetTickCount64() - this->m_ullMouseTime < ITEM_BANK_MOUSE_DELAY)
	{
		return false;
	}

	this->m_ullMouseTime = GetTickCount64();

	int iMouseX = gCharacterInfo.m_iMouseX;
	int iMouseY = gCharacterInfo.m_iMouseY;

	if (uMsg == WM_MOUSEWHEEL)
	{
		if (this->m_List->IsMouseOver(iMouseX, iMouseY) == false)
		{
			return this->IsMouseInWindow();
		}

		short sDelta = (short)HIWORD(wParam);

		if (sDelta > 0)
		{
			this->m_List->Scroll(-ITEM_BANK_SCROLL);
		}
		else if (sDelta < 0)
		{
			this->m_List->Scroll(ITEM_BANK_SCROLL);
		}
		else
		{
			return true;
		}

		this->m_List->LayoutRange(this->m_List->m_iScroll, (int)this->m_List->m_Children.size());
		return true;
	}

	if (uMsg == WM_LBUTTONDOWN)
	{
		if (this->m_MsgBox->m_bOpen != false)
		{
			this->m_MsgBox->UpdateMouseEvent(uMsg, wParam, lParam);
			return true;
		}

		if (this->m_Popup->m_bOpen != false)
		{
			this->m_Popup->UpdateMouseEvent(uMsg, wParam, lParam);
			return true;
		}

		bool bResult = this->IsMouseInWindow();
		bool bClick = false;

		std::vector<std::shared_ptr<UIElement>> Buttons = this->m_Buttons;

		for (std::vector<std::shared_ptr<UIElement>>::iterator it = Buttons.begin(); it != Buttons.end(); it++)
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

		std::vector<std::shared_ptr<UIElement>> Children = UIAddStats::GetVisibleChildren(this->m_List.get());

		for (std::vector<std::shared_ptr<UIElement>>::iterator it = Children.begin(); it != Children.end(); it++)
		{
			UIElement* lpChild = it->get();

			if (lpChild->m_iType == UI_ELEMENT_LAYOUT_GROUP)
			{
				if (UIAddStats::ClickGroup(dynamic_cast<UILayoutGroup*>(lpChild), iMouseX, iMouseY, (float)(int)this->m_fX, (float)(int)this->m_fY, uMsg, wParam, lParam) != false)	// dump 10D8E920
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
			else if (lpChild->m_iType == UI_ELEMENT_INPUT_FIELD)
			{
				((UIInputField*)lpChild)->UpdateMouseEvent(uMsg, wParam, lParam);
			}
		}

		if (bClick == false && this->IsMouseInTitle() != false)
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
		if (this->m_MsgBox->m_bOpen != false)
		{
			this->m_MsgBox->UpdateMouseEvent(uMsg, wParam, lParam);
		}

		if (this->m_Popup->m_bOpen != false)
		{
			this->m_Popup->UpdateMouseEvent(uMsg, wParam, lParam);
		}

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

		std::vector<std::shared_ptr<UIElement>> Children = UIAddStats::GetVisibleChildren(this->m_List.get());

		for (std::vector<std::shared_ptr<UIElement>>::iterator it = Children.begin(); it != Children.end(); it++)
		{
			UIElement* lpChild = it->get();

			if (lpChild->m_iType == UI_ELEMENT_LAYOUT_GROUP)
			{
				UIAddStats::HoverGroup(dynamic_cast<UILayoutGroup*>(lpChild), gCharacterInfo.m_iMouseX, gCharacterInfo.m_iMouseY);	// dump 10D8DFF0
			}
			else
			{
				lpChild->SetState((lpChild->IsMouseOver(gCharacterInfo.m_iMouseX, gCharacterInfo.m_iMouseY) != false) ? UI_STATE_HOVER : UI_STATE_NORMAL);
			}
		}

		gDllConsole.SetTitle(DLLCONSOLE_MOUSE_TEXT, gCharacterInfo.m_iMouseX, gCharacterInfo.m_iMouseY);	// dump 10DA0049 (10E8E0DC)
		return false;
	}

	return false;
}

// dump 10D9F9D0: the keys go to the field of the open popup
bool UIItemBank::UpdateKeyEvent(UINT uMsg, WPARAM wParam, LPARAM lParam)
{
	if (this->m_Popup->m_bOpen != false && this->m_Popup->UpdateKeyEvent(uMsg, wParam, lParam) != false)
	{
		return true;
	}

	return false;
}

// dump 10D8DBC0
float UIItemBank::GetLayerDepth()
{
	return 0.0f;
}

// dump 10D9F470: after a show / hide (the window is not moved): the rows are built again and the window comes to the front
bool UIItemBank::UpdatePosition()
{
	gItemBankMng.UpdateWindow();	// dump 10D38B70

	gNewUIManager.BringToFront(this->shared_from_this());
	return false;
}

// dump 10D9F440: the field of the open popup has the keyboard
bool UIItemBank::IsInputActive()
{
	return this->m_Popup != NULL && this->m_Popup->m_bOpen != false && this->m_Popup->m_Field != NULL && this->m_Popup->m_Field->m_bFocus != false;
}
