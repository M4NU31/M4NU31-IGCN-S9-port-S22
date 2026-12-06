//////////////////////////////////////////////////////////////////////
// UIDailyReward.h
// S22 daily reward window of the DLL UI, dump IGC.dll 22.1.1.0 T4: RTTI UIDailyReward (vftable 10E8DEA0), CNewUIObj of
// CNewUIManager +0x34 (make_shared, 0x170 bytes), created hidden by C1 FA:20 with the daily reward flag and shown by the
// command window entry (CustomText CommandWindow text 0x10) or by S2C C1 FA:30.
//
// Frame of two pieces of daily_reward.tga (0x18721) centered on the screen, a close button, the title (CustomText section
// DailyReward, text 0) and its subtitle (text 13). The calendar of the current month (local time): the month name (texts
// 1..12), one UIDailyRewardObject per day (index 0..days-1, the current day selected), the four weeks and the month
// (UIWeeklyRewardObject, index 31..34 and 35), the reward text of the selected cell (info layout) and "Get Reward!" (text 14),
// active only while the selected cell can be claimed (status 1): C1 FA:2F {type, number}.
// S2C C1 FA:2E sets the status and the reward text of the 36 cells (CDailyReward LangID table, DailyReward.h), S2C C1 FA:2F
// shows the result of a claim (texts 17..25 / 27) in a message box.
#ifndef UIDAILYREWARD_H
#define UIDAILYREWARD_H

#include "NewUIBase.h"
#include "UIElement.h"

#define DAILY_REWARD_BITMAP			0x18721		// Custom\Interface\UI\daily_reward.tga (CMainPatch 10E8B0B0)
#define DAILY_REWARD_MSGBOX_BITMAP	0x1871B		// Custom\Interface\UI\Macros.tga
#define DAILY_REWARD_UPDATE_TIME	1000		// dump 10D953B9: ms of the tick of Update (no reader)
#define DAILY_REWARD_MOUSE_DELAY	1			// dump 10D95B1D: ms between two mouse events
#define DAILY_REWARD_WEEK_COUNT		4			// dump 10D943BE
#define DAILY_REWARD_FIRST_WEEK		31			// dump 10D94C46: index of the first UIWeeklyRewardObject
#define DAILY_REWARD_MONTH			35			// dump 10D94427 / 10D94C31: index of the month object
#define MAX_DAILY_REWARD_CELL		36			// dump 10D7A601: cells of S2C FA:2E (31 days, 4 weeks, the month)
#define DAILY_REWARD_ICON_SCALE		0.5f		// dump 10E83BB4: the status icon is centered on the cell
#define DAILY_REWARD_DAY_ICON_Y		19.0f		// dump 10E8E018: height kept under the icon of a day
#define DAILY_REWARD_WEEK_ICON_Y	14.0f		// dump 10E83BEC: height kept under the icon of a week
#define DAILY_REWARD_WEEK_LABEL_Y	22.0f		// dump 10E8C1F8: the label of a week is this much above its bottom
#define DAILY_REWARD_WEEK_TEXT_SIZE	0x80		// dump 10DB9525: buffer of "Week %s"
#define DAILY_REWARD_RESULT_SIZE	0x100		// dump 10D78B16: buffer of the result text of S2C FA:2F

// dump 10D92AE0..10D95A86 / 10D78B65..10D78BEC: CustomText texts of the section DailyReward (LANGUAGE_DAILY_REWARD); the
// LangID of the rewards (DailyReward.bmd) are other texts of the same section
enum eDailyRewardText
{
	DAILY_REWARD_TEXT_TITLE = 0,
	DAILY_REWARD_TEXT_JANUARY = 1,			// 1..12: month names (tm_mon + 1)
	DAILY_REWARD_TEXT_SUBTITLE = 13,
	DAILY_REWARD_TEXT_GET_REWARD = 14,
	DAILY_REWARD_TEXT_WEEK = 15,			// "Week %s" (1..4)
	DAILY_REWARD_TEXT_MONTH = 16,
	DAILY_REWARD_TEXT_SUCCESS = 17,			// S2C FA:2F result 0
	DAILY_REWARD_TEXT_LEVEL = 22,			// S2C FA:2F result -5, "%d" = iValue
	DAILY_REWARD_TEXT_NOT_AVAILABLE = 26,	// S2C FA:2E without rewards this month
	DAILY_REWARD_TEXT_ONLINE_TIME = 27,		// S2C FA:2F result -9, "%d" = iValue
};

// dump 10D94BE6 / 10D94C3B / 10D94C4E: btType of C1 FA:2F (CDailyReward::GetLangID type too)
enum eDailyRewardType
{
	DAILY_REWARD_TYPE_DAY = 0,
	DAILY_REWARD_TYPE_WEEK = 1,
	DAILY_REWARD_TYPE_MONTH = 2,
};

// dump 10D97C80 / 10DB9810: index of the status icon (m_iStatus, byte of S2C FA:2E); 1 is the only status the window reads
// (the reward can be claimed)
enum eDailyRewardStatus
{
	DAILY_REWARD_STATUS_LOCKED = 0,			// also the status of a cell without rewards this month
	DAILY_REWARD_STATUS_AVAILABLE = 1,
	MAX_DAILY_REWARD_STATUS = 4,
};

// A day of the calendar (element type 6, RTTI UIDailyRewardObject, vftable 10E8E004, make_shared 0x238 bytes): the cell of
// m_Style[m_iState] (0 normal, 1 selected), the status icon centered on it and the day number.
class UIDailyRewardObject : public UIElement
{
public:
	UIDailyRewardObject(float fX, float fY, float fWidth, float fHeight, float fScale);	// dump 10D97490

	void Render();										// dump 10D97C80
	void Update();										// dump 10D588C0 (empty)
	void Init(int iIndex, int iStatus, float fWidth, float fHeight);	// dump 10D979A0 (the size is not read)
	void AddInfoLine(std::string strText);				// dump 10D97810
	void ClearInfo();									// dump 10D97980

	int m_iIndex;				// +0x90 day - 1
	int m_iStatus;				// +0x94 eDailyRewardStatus
	UILabel m_Label;			// +0x98 day number
	std::vector<std::shared_ptr<UILabel>> m_Info;		// +0x180 lines of the reward text (info layout of the window)
	UI_ELEMENT_STYLE m_CellStyle[2];					// +0x18C normal / selected cell
	UI_ELEMENT_STYLE m_UnusedStyle;						// +0x1BC no reader found
	UI_ELEMENT_STYLE m_IconStyle[MAX_DAILY_REWARD_STATUS];	// +0x1D4 status icons (drawn with the size of [0])
};

// A week or the month (element type 6, RTTI UIWeeklyRewardObject, vftable 10E8EF20, make_shared 0x2D0 bytes): the cell, the
// status icon and the label "Week n" / "Month" at its bottom.
class UIWeeklyRewardObject : public UIElement
{
public:
	UIWeeklyRewardObject(float fX, float fY, float fWidth, float fHeight, float fScale, bool bMonth);	// dump 10DB8ED0

	void Render();										// dump 10DB9810
	void Update();										// dump 10D588C0 (empty)
	void Init(int iIndex, int iStatus, float fWidth, float fHeight);	// dump 10DB94F0 (the size is not read)
	void AddInfoLine(std::string strText);				// dump 10DB9360
	void ClearInfo();									// dump 10DB94D0

	int m_iIndex;				// +0x90 31..34 weeks, 35 month
	int m_iStatus;				// +0x94 eDailyRewardStatus
	bool m_bMonth;				// +0x98
	UILabel m_Label;			// +0xA0 "Week n" / "Month"
	std::vector<std::shared_ptr<UILabel>> m_Info;		// +0x188
	UI_ELEMENT_STYLE m_CellStyle[4];					// +0x194 week normal / selected, month normal / selected
	UI_ELEMENT_STYLE m_UnusedStyle;						// +0x1F4 no reader found
	UI_ELEMENT_STYLE m_MonthIconStyle[MAX_DAILY_REWARD_STATUS];	// +0x20C status icons of the month (size of [0])
	UI_ELEMENT_STYLE m_WeekIconStyle[MAX_DAILY_REWARD_STATUS];	// +0x26C status icons of a week (size of [0])
};

class UIDailyReward : public CNewUIObj
{
public:
	UIDailyReward(float fX, float fY, float fScale, const std::string& strTitle);	// dump 10D92AE0
	virtual ~UIDailyReward();								// dump 10D93B70

	bool Render();											// dump 10D94FC0
	bool Update();											// dump 10D95390
	bool UpdateMouseEvent(UINT uMsg, WPARAM wParam, LPARAM lParam);	// dump 10D95AC0
	bool UpdateKeyEvent(UINT uMsg, WPARAM wParam, LPARAM lParam);	// dump 10D57540 (false)
	float GetLayerDepth();									// dump 10D8DBC0
	bool UpdatePosition();									// dump 10D94CC0
	bool IsInputActive();									// dump 10D24770 (false)

	void SetReward(int iIndex, int iStatus, int iLangID, bool bAvailable);	// dump 10D953E0 (S2C FA:2E)
	void ShowMessage(std::string strText, std::string strValue);			// dump 10D95030 (S2C FA:2F)

	static int GetDaysInMonth(int iYear, int iMonth);		// dump 10DBA680

private:
	void InitFrame();										// dump 10D946B0
	void BuildCalendar();									// dump 10D93D90
	void UpdateLayout();									// dump 10D93C10
	void UpdateInfo();										// dump 10D94D80
	void Claim();											// dump 10D94B70
	void RenderFrame();										// dump 10D96D10
	void RenderButtons();									// dump 10D96E20 (its three float arguments are not read)
	void SelectCell(std::shared_ptr<UIElement> Cell);		// local part of 10D95AC0 (a click on a cell)

public:
	std::shared_ptr<UIMsgBox> m_MsgBox;						// +0x5C also in CNewUIManager::m_Popups (FA:2F results)
	std::string m_strTitle;									// +0x64
	std::vector<std::shared_ptr<UIElement>> m_Buttons;		// +0xA8 close, Get Reward!
	ULONGLONG m_ullMouseTime;								// +0xB8 last mouse event
	std::unique_ptr<UILabel> m_TitleLabel;					// +0xC0
	std::unique_ptr<UILabel> m_SubtitleLabel;				// +0xC4
	std::unique_ptr<UILabel> m_MonthLabel;					// +0xC8
	std::shared_ptr<UILayoutGroup> m_Days;					// +0xCC UIDailyRewardObject
	std::shared_ptr<UILayoutGroup> m_Weeks;					// +0xD4 UIWeeklyRewardObject
	std::shared_ptr<UILayoutGroup> m_Info;					// +0xDC reward text of the selected cell
	ULONGLONG m_ullTick;									// +0xF8 Update tick (1 s)
	std::shared_ptr<UIButton> m_ClaimButton;				// +0x100 "Get Reward!", active (m_bStateStyle) for status 1
	std::shared_ptr<UIElement> m_Selected;					// +0x108 selected cell
	UI_ELEMENT_STYLE m_ClaimStyle[UI_ELEMENT_STYLE_COUNT];	// +0x110
};

#endif
