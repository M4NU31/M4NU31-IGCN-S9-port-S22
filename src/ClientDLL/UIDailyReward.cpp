//////////////////////////////////////////////////////////////////////
// UIDailyReward.cpp
#include "stdafx.h"
#include "UIDailyReward.h"
#include "DllConsole.h"
#include "UIAddStats.h"
#include "NewUIManager.h"
#include "UIRender.h"
#include "CharacterInfo.h"
#include "FontRenderer.h"
#include "GameProtocol.h"
#include "Language.h"
#include <sstream>
#include <ctime>

// dump 10D97490
UIDailyRewardObject::UIDailyRewardObject(float fX, float fY, float fWidth, float fHeight, float fScale) : UIElement(fX, fY, fWidth, fHeight, fScale, UI_ELEMENT_DAILY_REWARD), m_Label()
{
	static const UI_ELEMENT_STYLE CellStyle[2] =	// dump 10D975E9..10D9765B
	{
		{ 80.0f, 835.0f, 91.0f, 102.0f, 91.0f, 102.0f },
		{ 172.0f, 835.0f, 91.0f, 102.0f, 91.0f, 102.0f },
	};

	static const UI_ELEMENT_STYLE UnusedStyle = { 41.0f, 835.0f, 36.0f, 36.0f, 36.0f, 36.0f };	// dump 10D97661

	static const UI_ELEMENT_STYLE IconStyle[MAX_DAILY_REWARD_STATUS] =	// dump 10D9769D..10D97785
	{
		{ 678.0f, 974.0f, 49.0f, 49.0f, 49.0f, 49.0f },
		{ 735.0f, 974.0f, 49.0f, 49.0f, 49.0f, 49.0f },
		{ 790.0f, 974.0f, 51.0f, 49.0f, 49.0f, 49.0f },
		{ 854.0f, 962.0f, 54.0f, 62.0f, 49.0f, 49.0f },
	};

	this->m_iIndex = 0;
	this->m_iStatus = 0;

	memcpy(this->m_CellStyle, CellStyle, sizeof(this->m_CellStyle));

	this->m_UnusedStyle = UnusedStyle;

	memcpy(this->m_IconStyle, IconStyle, sizeof(this->m_IconStyle));
}

// dump 10D979A0: the day number (index + 1) at 35, 75 of the cell
void UIDailyRewardObject::Init(int iIndex, int iStatus, float fWidth, float fHeight)
{
	this->m_iStatus = iStatus;
	this->m_iIndex = iIndex;

	DWORD dwNumber = (DWORD)iIndex + 1u;
	int iNumber;
	memcpy(&iNumber, &dwNumber, sizeof(iNumber));

	this->m_Label = UILabel(35.0f, 75.0f, 20.0f, 20.0f, this->m_fScale, std::to_string(iNumber), FONT_ALIGN_CENTER);
}

// dump 10D97810: one line of the reward text (a 231 x 23 label of the info layout)
void UIDailyRewardObject::AddInfoLine(std::string strText)
{
	this->m_Info.push_back(std::make_shared<UILabel>(0.0f, 0.0f, 231.0f, 23.0f, this->m_fScale, strText, FONT_ALIGN_CENTER));
}

// dump 10D97980
void UIDailyRewardObject::ClearInfo()
{
	this->m_Info.clear();
}

// dump 10D97C80: the cell of the state, the status icon (size of the first icon) centered on the cell above its bottom
// 19 px, the day number. The dump reads past the icon table for a status above 3; such an icon is not drawn here.
void UIDailyRewardObject::Render()
{
	const UI_ELEMENT_STYLE* lpCell = &this->m_CellStyle[this->m_iState];

	float fCellWidth = (float)(CUIRender::CanTruncateToInt(this->m_CellStyle[0].fWidth) ? (int)this->m_CellStyle[0].fWidth : INT_MIN);
	float fCellHeight = (float)(CUIRender::CanTruncateToInt(this->m_CellStyle[0].fHeight) ? (int)this->m_CellStyle[0].fHeight : INT_MIN);
	float fIconWidth = (float)(CUIRender::CanTruncateToInt(this->m_IconStyle[0].fWidth) ? (int)this->m_IconStyle[0].fWidth : INT_MIN);
	float fIconHeight = (float)(CUIRender::CanTruncateToInt(this->m_IconStyle[0].fHeight) ? (int)this->m_IconStyle[0].fHeight : INT_MIN);

	CUIRender::RenderImage(DAILY_REWARD_BITMAP, this->m_fX, this->m_fY, lpCell->fWidth, lpCell->fHeight, lpCell->fU, lpCell->fV, lpCell->fUWidth, lpCell->fVHeight, this->m_fScale);

	if ((DWORD)this->m_iStatus < MAX_DAILY_REWARD_STATUS)
	{
		const UI_ELEMENT_STYLE* lpIcon = &this->m_IconStyle[this->m_iStatus];

		float fX = fCellWidth * this->m_fScale * DAILY_REWARD_ICON_SCALE + this->m_fX - fIconWidth * DAILY_REWARD_ICON_SCALE * this->m_fScale;
		float fY = (fCellHeight - DAILY_REWARD_DAY_ICON_Y) * this->m_fScale * DAILY_REWARD_ICON_SCALE + this->m_fY - fIconHeight * DAILY_REWARD_ICON_SCALE * this->m_fScale;

		CUIRender::RenderImage(DAILY_REWARD_BITMAP, fX, fY, fIconWidth, fIconHeight, lpIcon->fU, lpIcon->fV, lpIcon->fUWidth, lpIcon->fVHeight, this->m_fScale);
	}

	this->m_Label.SetPosition(this->m_fX, this->m_fY);
	this->m_Label.Render();
}

// dump 10D588C0
void UIDailyRewardObject::Update()
{
}

// dump 10DB8ED0
UIWeeklyRewardObject::UIWeeklyRewardObject(float fX, float fY, float fWidth, float fHeight, float fScale, bool bMonth) : UIElement(fX, fY, fWidth, fHeight, fScale, UI_ELEMENT_DAILY_REWARD), m_Label()
{
	static const UI_ELEMENT_STYLE CellStyle[4] =	// dump 10DB9027..10DB90F9
	{
		{ 264.0f, 836.0f, 148.0f, 67.0f, 148.0f, 67.0f },
		{ 265.0f, 908.0f, 148.0f, 67.0f, 148.0f, 67.0f },
		{ 414.0f, 836.0f, 148.0f, 67.0f, 148.0f, 67.0f },
		{ 264.0f, 907.0f, 148.0f, 67.0f, 148.0f, 67.0f },
	};

	static const UI_ELEMENT_STYLE UnusedStyle = { 41.0f, 835.0f, 36.0f, 36.0f, 36.0f, 36.0f };	// dump 10DB90F4

	static const UI_ELEMENT_STYLE MonthIconStyle[MAX_DAILY_REWARD_STATUS] =	// dump 10DB9153..10DB9268
	{
		{ 264.0f, 987.0f, 45.0f, 37.0f, 45.0f, 37.0f },
		{ 318.0f, 987.0f, 45.0f, 37.0f, 45.0f, 37.0f },
		{ 368.0f, 983.0f, 45.0f, 41.0f, 45.0f, 37.0f },
		{ 419.0f, 981.0f, 43.0f, 43.0f, 45.0f, 37.0f },
	};

	static const UI_ELEMENT_STYLE WeekIconStyle[MAX_DAILY_REWARD_STATUS] =	// dump 10DB926C..10DB9335
	{
		{ 469.0f, 988.0f, 41.0f, 36.0f, 41.0f, 36.0f },
		{ 518.0f, 987.0f, 41.0f, 36.0f, 41.0f, 36.0f },
		{ 567.0f, 984.0f, 42.0f, 39.0f, 41.0f, 36.0f },
		{ 619.0f, 979.0f, 43.0f, 45.0f, 41.0f, 36.0f },
	};

	this->m_bMonth = bMonth;

	memcpy(this->m_CellStyle, CellStyle, sizeof(this->m_CellStyle));

	this->m_UnusedStyle = UnusedStyle;

	memcpy(this->m_MonthIconStyle, MonthIconStyle, sizeof(this->m_MonthIconStyle));
	memcpy(this->m_WeekIconStyle, WeekIconStyle, sizeof(this->m_WeekIconStyle));

	this->m_iIndex = 0;
	this->m_iStatus = 0;
}

// dump 10DB94F0: "Week n" (n = index - 30) or "Month", a 146 x 22 label at the bottom of the cell
void UIWeeklyRewardObject::Init(int iIndex, int iStatus, float fWidth, float fHeight)
{
	this->m_iStatus = iStatus;
	this->m_iIndex = iIndex;

	DWORD dwNumber = (DWORD)iIndex - 30u;
	int iNumber;
	memcpy(&iNumber, &dwNumber, sizeof(iNumber));

	char szText[DAILY_REWARD_WEEK_TEXT_SIZE];

	memset(szText, 0, sizeof(szText));

	std::string strNumber = std::to_string(iNumber);
	std::string strFormat = gLanguage.GetText(LANGUAGE_DAILY_REWARD, DAILY_REWARD_TEXT_WEEK);

	sprintf_s(szText, strFormat.c_str(), strNumber.c_str());

	float fY = this->m_CellStyle[0].fHeight - DAILY_REWARD_WEEK_LABEL_Y;

	if (this->m_bMonth == false)
	{
		this->m_Label = UILabel(0.0f, fY, 146.0f, 22.0f, this->m_fScale, szText, FONT_ALIGN_CENTER);
	}
	else
	{
		this->m_Label = UILabel(0.0f, fY, 146.0f, 22.0f, this->m_fScale, gLanguage.GetText(LANGUAGE_DAILY_REWARD, DAILY_REWARD_TEXT_MONTH), FONT_ALIGN_CENTER);
	}
}

// dump 10DB9360
void UIWeeklyRewardObject::AddInfoLine(std::string strText)
{
	this->m_Info.push_back(std::make_shared<UILabel>(0.0f, 0.0f, 231.0f, 23.0f, this->m_fScale, strText, FONT_ALIGN_CENTER));
}

// dump 10DB94D0
void UIWeeklyRewardObject::ClearInfo()
{
	this->m_Info.clear();
}

// dump 10DB9810: a week draws m_CellStyle[state] and m_WeekIconStyle, the month m_CellStyle[state + 2] and m_MonthIconStyle;
// the icon (size of the first icon of its table) is centered on the cell above its bottom 14 px, then the label
void UIWeeklyRewardObject::Render()
{
	const UI_ELEMENT_STYLE* lpCell = (this->m_bMonth == false) ? &this->m_CellStyle[this->m_iState] : &this->m_CellStyle[this->m_iState + 2];
	const UI_ELEMENT_STYLE* lpBaseCell = (this->m_bMonth == false) ? &this->m_CellStyle[0] : &this->m_CellStyle[2];
	const UI_ELEMENT_STYLE* lpIcons = (this->m_bMonth == false) ? this->m_WeekIconStyle : this->m_MonthIconStyle;

	float fCellWidth = (float)(CUIRender::CanTruncateToInt(lpBaseCell->fWidth) ? (int)lpBaseCell->fWidth : INT_MIN);
	float fCellHeight = (float)(CUIRender::CanTruncateToInt(lpBaseCell->fHeight) ? (int)lpBaseCell->fHeight : INT_MIN);
	float fIconWidth = (float)(CUIRender::CanTruncateToInt(lpIcons[0].fWidth) ? (int)lpIcons[0].fWidth : INT_MIN);
	float fIconHeight = (float)(CUIRender::CanTruncateToInt(lpIcons[0].fHeight) ? (int)lpIcons[0].fHeight : INT_MIN);

	CUIRender::RenderImage(DAILY_REWARD_BITMAP, this->m_fX, this->m_fY, lpCell->fWidth, lpCell->fHeight, lpCell->fU, lpCell->fV, lpCell->fUWidth, lpCell->fVHeight, this->m_fScale);

	if ((DWORD)this->m_iStatus < MAX_DAILY_REWARD_STATUS)
	{
		const UI_ELEMENT_STYLE* lpIcon = &lpIcons[this->m_iStatus];

		float fX = fCellWidth * this->m_fScale * DAILY_REWARD_ICON_SCALE + this->m_fX - fIconWidth * DAILY_REWARD_ICON_SCALE * this->m_fScale;
		float fY = (fCellHeight - DAILY_REWARD_WEEK_ICON_Y) * this->m_fScale * DAILY_REWARD_ICON_SCALE + this->m_fY - fIconHeight * DAILY_REWARD_ICON_SCALE * this->m_fScale;

		CUIRender::RenderImage(DAILY_REWARD_BITMAP, fX, fY, fIconWidth, fIconHeight, lpIcon->fU, lpIcon->fV, lpIcon->fUWidth, lpIcon->fVHeight, this->m_fScale);
	}

	this->m_Label.SetPosition(this->m_fX, this->m_fY);
	this->m_Label.Render();
}

// dump 10D588C0
void UIWeeklyRewardObject::Update()
{
}

// dump 10D92AE0
UIDailyReward::UIDailyReward(float fX, float fY, float fScale, const std::string& strTitle)
{
	static const UI_ELEMENT_STYLE ClaimStyle[UI_ELEMENT_STYLE_COUNT] =	// dump 10D92C9D..10D92D87
	{
		{ 565.0f, 834.0f, 188.0f, 52.0f, 188.0f, 52.0f },
		{ 757.0f, 888.0f, 188.0f, 52.0f, 188.0f, 52.0f },
		{ 756.0f, 834.0f, 188.0f, 52.0f, 188.0f, 52.0f },
		{ 565.0f, 889.0f, 188.0f, 52.0f, 188.0f, 52.0f },
	};

	this->m_strTitle = strTitle;
	this->m_ullTick = GetTickCount64();

	memcpy(this->m_ClaimStyle, ClaimStyle, sizeof(this->m_ClaimStyle));

	this->m_strName = strTitle;

	this->m_fX = fX;
	this->m_fY = fY;
	this->m_fWidth = 0.0f;
	this->m_fHeight = 0.0f;
	this->m_fScale = fScale;
	this->m_ullMouseTime = GetTickCount64();

	this->InitFrame();
	this->BuildCalendar();
	this->UpdateLayout();

	// the text of the section ItemBank ("Confirm?"), as in the dump; no opener of this box as YES / NO was found
	std::string strText = gLanguage.GetText(LANGUAGE_ITEM_BANK, 2);

	this->m_MsgBox = std::make_shared<UIMsgBox>(DAILY_REWARD_MSGBOX_BITMAP, 250.0f, 250.0f, 280.0f, 90.0f, this->m_fScale, UI_MSGBOX_YES_NO, strText);	// dump 10DA5DF0

	gNewUIManager.m_Popups.push_back(this->m_MsgBox);
}

// dump 10D93B70
UIDailyReward::~UIDailyReward()
{
}

// dump 10D946B0: the frame (10E8DD40) centered, the close button, the title and the subtitle
void UIDailyReward::InitFrame()
{
	static const UI_ELEMENT_STYLE Frame[2] =	// dump 10E8DD40
	{
		{ 0.0f, 0.0f, 937.0f, 82.0f, 937.0f, 82.0f },
		{ 0.0f, 83.0f, 937.0f, 751.0f, 937.0f, 751.0f },
	};

	static const UI_ELEMENT_STYLE CloseStyle[UI_ELEMENT_STYLE_COUNT] =	// dump 10E8DD70..
	{
		{ 33.0f, 875.0f, 30.0f, 30.0f, 30.0f, 30.0f },
		{ 33.0f, 907.0f, 30.0f, 30.0f, 30.0f, 30.0f },
		{ 2.0f, 907.0f, 30.0f, 30.0f, 30.0f, 30.0f },
		{ 2.0f, 875.0f, 30.0f, 30.0f, 30.0f, 30.0f },
	};

	float fWidth = 0.0f;
	float fHeight = 0.0f;

	for (int n = 0; n < 2; n++)
	{
		fWidth = max(Frame[n].fWidth, fWidth);
		fHeight += Frame[n].fHeight;
	}

	this->m_fWidth = fWidth;
	this->m_fHeight = fHeight;

	float fPos[2];

	CUIRender::CenterPosition(fPos, this->m_fWidth, this->m_fHeight, this->m_fScale);

	this->m_fX = fPos[0];
	this->m_fY = fPos[1];
	this->m_fTitleHeight = Frame[0].fHeight;

	std::unique_ptr<UIButton> CloseButton(new UIButton(DAILY_REWARD_BITMAP, 844.0f, 34.0f, CloseStyle[0].fWidth, CloseStyle[0].fHeight, this->m_fScale, ""));	// dump 10D8AC90

	for (int n = 0; n < UI_ELEMENT_STYLE_COUNT; n++)
	{
		CloseButton->SetStyle(n, &CloseStyle[n]);
	}

	CloseButton->SetCallback([this]() { this->Close(); });	// lambda 10E8DF54 (10D8EFB0)

	this->m_Buttons.push_back(std::shared_ptr<UIElement>(std::move(CloseButton)));

	this->m_TitleLabel.reset(new UILabel(30.0f, 32.0f, 870.0f, 39.0f, this->m_fScale, this->m_strTitle, FONT_ALIGN_CENTER));	// dump 10D8AEC0

	this->m_TitleLabel->m_fColor[0] = 198.0f;
	this->m_TitleLabel->m_fColor[1] = 157.0f;
	this->m_TitleLabel->m_fColor[2] = 0.0f;

	this->m_SubtitleLabel.reset(new UILabel(67.0f, 100.0f, 788.0f, 30.0f, this->m_fScale, gLanguage.GetText(LANGUAGE_DAILY_REWARD, DAILY_REWARD_TEXT_SUBTITLE), FONT_ALIGN_CENTER));	// dump 10D8FA30

	this->m_SubtitleLabel->m_fColor[0] = 198.0f;
	this->m_SubtitleLabel->m_fColor[1] = 157.0f;
	this->m_SubtitleLabel->m_fColor[2] = 0.0f;
}

// dump 10DBA680; intentional correction: BuildCalendar supplies civil year and tm_mon (0..11).
// Use Gregorian leap February; the original assigned29 to March and excluded400-year leap years.
int UIDailyReward::GetDaysInMonth(int iYear, int iMonth)
{
	static const int Days[13] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31, 29 };

	if ((unsigned int)iMonth >= 13)
	{
		return 0;
	}

	if (iMonth == 2 && (iYear % 4) == 0 && (iYear % 100) != 0)
	{
		return 29;
	}

	return Days[iMonth];
}

// dump 10D93D90: the month of the local time (10DBA660), a cell per day (the current day selected), the weeks, the month
// and the claim button
void UIDailyReward::BuildCalendar()
{
	time_t tNow = time(NULL);
	tm* lpTime = localtime(&tNow);	// dump 10DBA660 (the dump reads it again for each field)

	int iYear = lpTime->tm_year + 1900;

	tNow = time(NULL);
	lpTime = localtime(&tNow);
	int iMonth = lpTime->tm_mon;

	tNow = time(NULL);
	localtime(&tNow);	// Native performs this third query even though its result is discarded.
	int iDays = UIDailyReward::GetDaysInMonth(iYear, iMonth);

	this->m_MonthLabel.reset(new UILabel(17.0f, 146.0f, 665.0f, 24.0f, this->m_fScale, gLanguage.GetText(LANGUAGE_DAILY_REWARD, iMonth + 1), FONT_ALIGN_CENTER));	// dump 10D8FA30

	this->m_MonthLabel->m_fColor[0] = 198.0f;
	this->m_MonthLabel->m_fColor[1] = 157.0f;
	this->m_MonthLabel->m_fColor[2] = 0.0f;

	this->m_Days = std::shared_ptr<UILayoutGroup>(new UILayoutGroup(21.0f, 173.0f, 657.0f, 542.0f, this->m_fScale, 2, 1));	// dump 10D8B040

	this->m_Days->SetSpacing(1.0f);
	this->m_Days->SetPadding(2.0f, 0.0f, 0.0f, 0.0f);

	this->m_Info = std::shared_ptr<UILayoutGroup>(new UILayoutGroup(690.0f, 148.0f, 231.0f, 231.0f, this->m_fScale, 0, 1));	// dump 10D8B040

	for (int n = 0; n < iDays; n++)
	{
		std::shared_ptr<UIDailyRewardObject> Day = std::make_shared<UIDailyRewardObject>(0.0f, 0.0f, 91.0f, 102.0f, this->m_fScale);

		Day->Init(n, DAILY_REWARD_STATUS_LOCKED, 91.0f, 102.0f);

		this->m_Days->AddChild(Day);

		tNow = time(NULL);
		lpTime = localtime(&tNow);

		if (n + 1 == lpTime->tm_mday)
		{
			this->m_Selected = Day;

			Day->SetState(1);

			this->UpdateInfo();
		}
	}

	this->m_Weeks = std::shared_ptr<UILayoutGroup>(new UILayoutGroup(22.0f, 751.0f, 897.0f, 65.0f, this->m_fScale, 2, 1));	// dump 10D8B040

	this->m_Weeks->SetSpacing(0.0f);
	this->m_Weeks->SetPadding(74.0f, 0.0f, 0.0f, 0.0f);

	for (int n = 0; n < DAILY_REWARD_WEEK_COUNT; n++)
	{
		std::shared_ptr<UIWeeklyRewardObject> Week = std::make_shared<UIWeeklyRewardObject>(0.0f, 0.0f, 148.0f, 67.0f, this->m_fScale, false);

		Week->Init(DAILY_REWARD_FIRST_WEEK + n, DAILY_REWARD_STATUS_LOCKED, 148.0f, 67.0f);

		this->m_Weeks->AddChild(Week);
	}

	std::shared_ptr<UIWeeklyRewardObject> Month = std::make_shared<UIWeeklyRewardObject>(0.0f, 0.0f, 148.0f, 67.0f, this->m_fScale, true);	// dump 10D92460

	Month->Init(DAILY_REWARD_MONTH, DAILY_REWARD_STATUS_LOCKED, 148.0f, 67.0f);

	this->m_Weeks->AddChild(Month);

	std::unique_ptr<UIButton> ClaimButton(new UIButton(DAILY_REWARD_BITMAP, 714.0f, 398.0f, this->m_ClaimStyle[0].fWidth, this->m_ClaimStyle[0].fHeight, this->m_fScale, gLanguage.GetText(LANGUAGE_DAILY_REWARD, DAILY_REWARD_TEXT_GET_REWARD)));	// dump 10D8AE00

	for (int n = 0; n < UI_ELEMENT_STYLE_COUNT; n++)
	{
		ClaimButton->SetStyle(n, &this->m_ClaimStyle[n]);
	}

	ClaimButton->m_bStateStyle = false;

	ClaimButton->SetCallback([this]() { this->Claim(); });	// lambda 10E8DF70 (10D964C0)

	this->m_ClaimButton = std::shared_ptr<UIButton>(std::move(ClaimButton));

	this->m_Buttons.push_back(this->m_ClaimButton);
}

// dump 10D93C10: the controls follow the window
void UIDailyReward::UpdateLayout()
{
	for (std::vector<std::shared_ptr<UIElement>>::iterator it = this->m_Buttons.begin(); it != this->m_Buttons.end(); it++)
	{
		UIButton* lpButton = dynamic_cast<UIButton*>(it->get());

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

	if (this->m_MonthLabel != NULL)
	{
		this->m_MonthLabel->SetPosition(this->m_fX, this->m_fY);
	}

	if (this->m_Days != NULL)
	{
		this->m_Days->SetPosition(this->m_fX, this->m_fY);
		this->m_Days->Layout();
	}

	if (this->m_Weeks != NULL)
	{
		this->m_Weeks->SetPosition(this->m_fX, this->m_fY);
		this->m_Weeks->Layout();
	}

	if (this->m_Info != NULL)
	{
		this->m_Info->SetPosition(this->m_fX, this->m_fY);
		this->m_Info->Layout();
	}
}

// dump 10D94D80: the info layout shows the reward lines of the selected cell
void UIDailyReward::UpdateInfo()
{
	this->m_Info->Clear(false);

	std::vector<std::shared_ptr<UILabel>> Lines;

	{
		std::shared_ptr<UIDailyRewardObject> Day = std::dynamic_pointer_cast<UIDailyRewardObject>(this->m_Selected);	// dump 10D92150

		if (Day != NULL)
		{
			Lines = Day->m_Info;
		}
		else
		{
			std::shared_ptr<UIWeeklyRewardObject> Week = std::dynamic_pointer_cast<UIWeeklyRewardObject>(this->m_Selected);	// dump 10D921D0

			if (Week != NULL)
			{
				Lines = Week->m_Info;
			}
		}
	}

	for (std::vector<std::shared_ptr<UILabel>>::iterator it = Lines.begin(); it != Lines.end(); it++)
	{
		if (*it != NULL)
		{
			this->m_Info->AddChild(*it);
		}
	}

	this->m_Info->Layout();
}

// dump 10D94B70 (Get Reward!): C1 FA:2F for the selected cell when it can be claimed: day {0, day}, week {1, 0..3},
// month {2, tm_mon + 1}
void UIDailyReward::Claim()
{
	if (this->m_Selected == NULL)
	{
		return;
	}

	std::shared_ptr<UIDailyRewardObject> Day = std::dynamic_pointer_cast<UIDailyRewardObject>(this->m_Selected);	// dump 10D92150

	if (Day != NULL)
	{
		if (Day->m_iStatus == DAILY_REWARD_STATUS_AVAILABLE)
		{
			DWORD dwValue = (DWORD)Day->m_iIndex + 1u;
			int iValue;
			memcpy(&iValue, &dwValue, sizeof(iValue));

			gGameProtocol.CGDailyRewardSend(DAILY_REWARD_TYPE_DAY, iValue);
		}

		return;
	}

	std::shared_ptr<UIWeeklyRewardObject> Week = std::dynamic_pointer_cast<UIWeeklyRewardObject>(this->m_Selected);	// dump 10D921D0

	if (Week == NULL || Week->m_iStatus != DAILY_REWARD_STATUS_AVAILABLE)
	{
		return;
	}

	if (Week->m_iIndex == DAILY_REWARD_MONTH)
	{
		time_t tNow = time(NULL);
		tm* lpTime = localtime(&tNow);	// dump 10DBA660

		gGameProtocol.CGDailyRewardSend(DAILY_REWARD_TYPE_MONTH, lpTime->tm_mon + 1);
	}
	else
	{
		DWORD dwWeek = (DWORD)Week->m_iIndex - (DWORD)DAILY_REWARD_FIRST_WEEK;

		if (dwWeek <= 3u)
		{
			gGameProtocol.CGDailyRewardSend(DAILY_REWARD_TYPE_WEEK, (int)dwWeek);
		}
	}
}

// dump 10D953E0 (S2C FA:2E): the cell of the index (the days first, then the weeks and the month) gets its status and the
// lines of its reward text (text 26 when the rewards are not available, the LangID text, or none for a LangID of -1). The
// claim button follows the status of the cell when it is the selected one; the info layout is rebuilt for it.
void UIDailyReward::SetReward(int iIndex, int iStatus, int iLangID, bool bAvailable)
{
	{
		std::shared_ptr<UIDailyRewardObject> Day;

		for (std::vector<std::shared_ptr<UIElement>>::iterator it = this->m_Days->m_Children.begin(); it != this->m_Days->m_Children.end(); it++)
		{
			if (*it == NULL || (*it)->m_iType != UI_ELEMENT_DAILY_REWARD)
			{
				continue;
			}

			std::shared_ptr<UIDailyRewardObject> Child = std::dynamic_pointer_cast<UIDailyRewardObject>(*it);

			if (Child != NULL && Child->m_iIndex == iIndex)
			{
				Day = Child;
				break;
			}
		}

		if (Day != NULL)
		{
			Day->ClearInfo();
			Day->m_iStatus = iStatus;

			std::string strText = (bAvailable == false) ? gLanguage.GetText(LANGUAGE_DAILY_REWARD, DAILY_REWARD_TEXT_NOT_AVAILABLE) : ((iLangID > -1) ? gLanguage.GetText(LANGUAGE_DAILY_REWARD, iLangID) : std::string());
			std::istringstream Stream(strText);

			while (Stream.good())
			{
				std::string strLine;
				std::getline(Stream, strLine, '\n');
				Day->AddInfoLine(strLine);
			}

			if (this->m_Selected == Day)
			{
				this->m_ClaimButton->m_bStateStyle = (Day->m_iStatus == DAILY_REWARD_STATUS_AVAILABLE);
				this->UpdateInfo();
			}
		}
		else
		{
			std::shared_ptr<UIWeeklyRewardObject> Week;

			for (std::vector<std::shared_ptr<UIElement>>::iterator it = this->m_Weeks->m_Children.begin(); it != this->m_Weeks->m_Children.end(); it++)
			{
				if (*it == NULL || (*it)->m_iType != UI_ELEMENT_DAILY_REWARD)
				{
					continue;
				}

				std::shared_ptr<UIWeeklyRewardObject> Child = std::dynamic_pointer_cast<UIWeeklyRewardObject>(*it);

				if (Child != NULL && Child->m_iIndex == iIndex)
				{
					Week = Child;
					break;
				}
			}

			if (Week == NULL)
			{
				return;
			}

			Week->ClearInfo();
			Week->m_iStatus = iStatus;

			std::string strText = (bAvailable == false) ? gLanguage.GetText(LANGUAGE_DAILY_REWARD, DAILY_REWARD_TEXT_NOT_AVAILABLE) : ((iLangID > -1) ? gLanguage.GetText(LANGUAGE_DAILY_REWARD, iLangID) : std::string());
			std::istringstream Stream(strText);

			while (Stream.good())
			{
				std::string strLine;
				std::getline(Stream, strLine, '\n');
				Week->AddInfoLine(strLine);
			}

			if (this->m_Selected == Week)
			{
				this->UpdateInfo();
			}
		}
	}

	this->m_Days->Layout();
	this->m_Weeks->Layout();
}

// dump 10D95030 (S2C FA:2F): the message box as OK with "text value" (the second text is always empty there), opened. Its
// callback (lambda 10E8DF8C, 10D964B0) does nothing but retains shared_from_this; GCSettingsRecv clears popup callbacks
// before retiring windows (37). The strong capture lasts until replacement/clear; process unload remains unverified.
void UIDailyReward::ShowMessage(std::string strText, std::string strValue)
{
	this->m_MsgBox->m_iType = UI_MSGBOX_OK;
	this->m_MsgBox->CreateButtons();
	this->m_MsgBox->SetText(strText + " " + strValue);
	std::shared_ptr<CNewUIObj> Self = this->shared_from_this();

	this->m_MsgBox->SetCallback([Self](bool bResult) {});
	this->m_MsgBox->m_bOpen = true;
}

// dump 10D94FC0
bool UIDailyReward::Render()
{
	if (this->IsVisible() != false)
	{
		this->RenderFrame();

		if (this->m_MonthLabel != NULL)
		{
			this->m_MonthLabel->Render();
		}

		if (this->m_Days != NULL)
		{
			this->m_Days->Render();
		}

		if (this->m_Weeks != NULL)
		{
			this->m_Weeks->Render();
		}

		if (this->m_Info != NULL)
		{
			this->m_Info->Render();
		}

		if (this->m_MsgBox->m_bOpen != false)
		{
			this->m_MsgBox->Render();
		}
	}

	return true;
}

// dump 10D96D10: the pieces of the frame (10E8DD40), the buttons, the title and the subtitle; the main flag of a mouse on an
// interface is set
void UIDailyReward::RenderFrame()
{
	static const UI_ELEMENT_STYLE Frame[2] =	// dump 10E8DD40
	{
		{ 0.0f, 0.0f, 937.0f, 82.0f, 937.0f, 82.0f },
		{ 0.0f, 83.0f, 937.0f, 751.0f, 937.0f, 751.0f },
	};

	float fY = this->m_fY;

	for (int n = 0; n < 2; n++)
	{
		CUIRender::RenderImage(DAILY_REWARD_BITMAP, this->m_fX, fY, Frame[n].fWidth, Frame[n].fHeight, Frame[n].fU, Frame[n].fV, Frame[n].fUWidth, Frame[n].fVHeight, this->m_fScale);

		fY += Frame[n].fHeight * this->m_fScale;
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

// dump 10D96E20 (its three float arguments are not read)
void UIDailyReward::RenderButtons()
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

// dump 10D95390
bool UIDailyReward::Update()
{
	if (this->IsVisible() == false)
	{
		return false;
	}

	if (GetTickCount64() - this->m_ullTick > DAILY_REWARD_UPDATE_TIME)
	{
		this->m_ullTick = GetTickCount64();
	}

	return true;
}

// local part of 10D95AC0 (10D95F46 / 10D9619F): a clicked cell is selected, the info layout shows its reward and the claim
// button follows its status
void UIDailyReward::SelectCell(std::shared_ptr<UIElement> Cell)
{
	Cell->SetState(1);

	this->m_Selected = Cell;

	this->UpdateInfo();

	std::shared_ptr<UIDailyRewardObject> Day = std::dynamic_pointer_cast<UIDailyRewardObject>(this->m_Selected);

	if (Day != NULL)
	{
		this->m_ClaimButton->m_bStateStyle = (Day->m_iStatus == DAILY_REWARD_STATUS_AVAILABLE);
		return;
	}

	std::shared_ptr<UIWeeklyRewardObject> Week = std::dynamic_pointer_cast<UIWeeklyRewardObject>(this->m_Selected);

	if (Week != NULL)
	{
		this->m_ClaimButton->m_bStateStyle = (Week->m_iStatus == DAILY_REWARD_STATUS_AVAILABLE);
	}
}

// dump 10D95AC0: (1 ms apart) a click goes to the open message box (true), else to the active buttons (m_bStateStyle), the
// controls of the days and of the weeks (a cell clicked is selected, the others lose the selection) and the title bar; the
// result is the mouse in the window. A move goes to the open message box, drags and sets the hover state of the active
// buttons; a button up ends the drag. The move writes the mouse in the title of the DLL console (10D2EEF0).
bool UIDailyReward::UpdateMouseEvent(UINT uMsg, WPARAM wParam, LPARAM lParam)
{
	if (this->IsVisible() == false)
	{
		return false;
	}

	if (GetTickCount64() - this->m_ullMouseTime < DAILY_REWARD_MOUSE_DELAY)
	{
		return false;
	}

	this->m_ullMouseTime = GetTickCount64();

	int iMouseX = gCharacterInfo.m_iMouseX;
	int iMouseY = gCharacterInfo.m_iMouseY;

	if (uMsg == WM_LBUTTONDOWN)
	{
		if (this->m_MsgBox->m_bOpen != false)
		{
			this->m_MsgBox->UpdateMouseEvent(WM_LBUTTONDOWN, wParam, lParam);
			return true;
		}

		float fX = (float)iMouseX;
		float fY = (float)iMouseY;

		bool bResult = this->IsVisible() != false && fX >= this->m_fX && this->m_fScale * this->m_fWidth + this->m_fX >= fX && fY >= this->m_fY && this->m_fScale * this->m_fHeight + this->m_fY >= fY;
		bool bClick = false;

		for (std::vector<std::shared_ptr<UIElement>>::iterator it = this->m_Buttons.begin(); it != this->m_Buttons.end(); it++)
		{
			if ((*it)->m_bStateStyle == false)
			{
				continue;
			}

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

		std::shared_ptr<UILayoutGroup> Groups[2] = { this->m_Days, this->m_Weeks };

		for (int n = 0; n < 2; n++)
		{
			std::vector<std::shared_ptr<UIElement>> Children = UIAddStats::GetVisibleChildren(Groups[n].get());

			for (std::vector<std::shared_ptr<UIElement>>::iterator it = Children.begin(); it != Children.end(); it++)
			{
				UIElement* lpChild = it->get();

				if (lpChild->m_iType == UI_ELEMENT_LAYOUT_GROUP)
				{
					if (UIAddStats::ClickGroup(dynamic_cast<UILayoutGroup*>(lpChild), iMouseX, iMouseY, (float)(int)this->m_fX, (float)(int)this->m_fY, WM_LBUTTONDOWN, wParam, lParam) != false)	// dump 10D8E920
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
					((UIInputField*)lpChild)->UpdateMouseEvent(WM_LBUTTONDOWN, wParam, lParam);
				}
				else if (lpChild->m_iType == UI_ELEMENT_DAILY_REWARD)
				{
					if (lpChild->Click(iMouseX, iMouseY, true, this->m_fX, this->m_fY) != false)
					{
						bClick = true;

						this->SelectCell(*it);
					}
					else
					{
						lpChild->SetState(0);
					}
				}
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

		for (std::vector<std::shared_ptr<UIElement>>::iterator it = this->m_Buttons.begin(); it != this->m_Buttons.end(); it++)
		{
			if ((*it)->m_bStateStyle != false)
			{
				(*it)->SetState(((*it)->IsMouseOver(iMouseX, iMouseY) != false) ? UI_STATE_HOVER : UI_STATE_NORMAL);
			}
		}

		return false;
	}

	if (uMsg == WM_MOUSEMOVE)
	{
		if (this->m_MsgBox->m_bOpen != false)
		{
			this->m_MsgBox->UpdateMouseEvent(WM_MOUSEMOVE, wParam, lParam);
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
			if ((*it)->m_bStateStyle != false)
			{
				(*it)->SetState(((*it)->IsMouseOver(gCharacterInfo.m_iMouseX, gCharacterInfo.m_iMouseY) != false) ? UI_STATE_HOVER : UI_STATE_NORMAL);
			}
		}

		gDllConsole.SetTitle(DLLCONSOLE_MOUSE_TEXT, gCharacterInfo.m_iMouseX, gCharacterInfo.m_iMouseY);	// dump 10D963BA (10E8DD70)
		return false;
	}

	return false;
}

// dump 10D57540
bool UIDailyReward::UpdateKeyEvent(UINT uMsg, WPARAM wParam, LPARAM lParam)
{
	return false;
}

// dump 10D8DBC0
float UIDailyReward::GetLayerDepth()
{
	return 0.0f;
}

// dump 10D94CC0: after a show / hide (the window is not moved): the window to the front while the packet enables it
bool UIDailyReward::UpdatePosition()
{
	if (gNewUIManager.m_btEnable[NEWUI_ENABLE_DAILY_REWARD] != 0)
	{
		gNewUIManager.BringToFront(this->shared_from_this());
	}

	return false;
}

// dump 10D24770
bool UIDailyReward::IsInputActive()
{
	return false;
}
