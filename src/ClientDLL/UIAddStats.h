//////////////////////////////////////////////////////////////////////
// UIAddStats.h
// S22 add stats window of the DLL UI, dump IGC.dll 22.1.1.0 T4: RTTI UIAddStats (vftable 10E8D8A8), CNewUIObj of
// CNewUIManager +0x24 (make_shared, 0x390 bytes), created hidden by C1 FA:20 with the add stats flag and shown by the command
// window entry (CustomText CommandWindow text 6).
//
// Frame of two pieces of cutoff-add-stat.tga (0x1871D) centered on the screen, a close button, the title (CustomText section
// AddStats, text 0), the free points ("Remaining Point: " text 4 + CCharacterInfo::m_iLevelUpPoint) and one row per stat
// (strength, dexterity, vitality, energy, command: main texts 0x6A5..0x6A8 / 0x6CA): name, value, a number field (5 digits,
// up to 0xFFFF) and the buttons + (C1 FA:90 {stat, number}, only with enough free points) and - (C1 FA:91 {stat, number}).
// "Auto Stat" (text 1) sends C1 FA:20 type 6 (GS port CGReqCustomMenu), "OK" (text 2) closes the window.
// S2C C5:05 (GameProtocol 10D7C360) sets the five values and shows the command row only with a command value.
#ifndef UIADDSTATS_H
#define UIADDSTATS_H

#include "NewUIBase.h"
#include "UIElement.h"
#include <unordered_map>

#define ADD_STATS_BITMAP			0x1871D		// Custom\Interface\UI\cutoff-add-stat.tga (CMainPatch 10E8B0B0)
#define ADD_STATS_MSGBOX_BITMAP		0x1871B		// Custom\Interface\UI\Macros.tga
#define ADD_STATS_UPDATE_TIME		1000		// dump 10D8DFC9: ms of the tick of Update (no reader)
#define ADD_STATS_MOUSE_DELAY		1			// dump 10D8E38C: ms between two mouse events
#define ADD_STATS_SCROLL			2			// dump 10D8E3F0: rows of a wheel step
#define ADD_STATS_FIELD_LENGTH		5			// dump 10D8D548
#define ADD_STATS_FIELD_MAX			0xFFFF		// dump 10D8D55F
#define ADD_STATS_FIELD_TEXT		"0"			// dump 10E8D8A0
#define ADD_STATS_AUTO_STAT			6			// dump 10D8DB20: C1 FA:20 btType of the Auto Stat button

// dump 10D8BFA9..10D8C030: rows of the window, the stat type of C1 FA:90 / FA:91 (GS port LEVELUP_POINT_STAT)
enum eAddStatsType
{
	ADD_STATS_STRENGTH = 0,
	ADD_STATS_DEXTERITY = 1,
	ADD_STATS_VITALITY = 2,
	ADD_STATS_ENERGY = 3,
	ADD_STATS_COMMAND = 4,
	MAX_ADD_STATS = 5,
};

// dump 10D8BFB0..10D8C035 / 10D8DC3E: CustomText texts of the section AddStats (LANGUAGE_ADD_STATS)
enum eAddStatsText
{
	ADD_STATS_TEXT_TITLE = 0,
	ADD_STATS_TEXT_AUTO_STAT = 1,
	ADD_STATS_TEXT_OK = 2,
	ADD_STATS_TEXT_CONFIRM = 3,
	ADD_STATS_TEXT_POINTS = 4,
};

class UIAddStats : public CNewUIObj
{
public:
	UIAddStats(float fX, float fY, float fScale, const std::string& strTitle);	// dump 10D8B110
	virtual ~UIAddStats();									// dump 10D8CF20 / 10D8C780

	bool Render();											// dump 10D8DDD0
	bool Update();											// dump 10D8DFA0
	bool UpdateMouseEvent(UINT uMsg, WPARAM wParam, LPARAM lParam);	// dump 10D8E300
	bool UpdateKeyEvent(UINT uMsg, WPARAM wParam, LPARAM lParam);	// dump 10D8E0F0
	float GetLayerDepth();									// dump 10D8DBC0
	bool UpdatePosition();									// dump 10D8DC00
	bool IsInputActive();									// dump 10D8DBD0

	void UpdatePoints();									// dump 10D8DE10 (its argument is not read)
	void SetStat(int iType, WORD wValue);					// dump 10D8EAA0
	void SetStatVisible(int iType, bool bVisible);			// dump 10D8DF70

private:
	void AddStatRow(std::string strText, int iType);		// dump 10D8D090
	void AddRowButton(const UI_ELEMENT_STYLE* lpStyle, std::function<void()> Callback);	// dump 10D8CB50 (+) / 10D8CCB0 (-)
	void UpdateLayout();									// dump 10D8D9C0
	void RenderFrame();										// dump 10D8F2B0
	void RenderButtons();									// dump 10D8F3B0 (its three float arguments are not read)
	void AddPoints(int iType);								// dump 10D8D000
	void RemovePoints(int iType);							// dump 10D8DB30
	void SendAutoStat();									// dump 10D8DB20
	WORD GetFieldValue(int iType);							// local part of 10D8D000 / 10D8DB30
	std::string GetPointsText();							// local part of 10D8DC00 / 10D8DE10

public:
	static std::vector<std::shared_ptr<UIElement>> GetVisibleChildren(UILayoutGroup* lpGroup);	// local input clipping shared by item bank/daily reward
	static bool ClickGroup(UILayoutGroup* lpGroup, int iX, int iY, float fParentX, float fParentY, UINT uMsg, WPARAM wParam, LPARAM lParam);	// dump 10D8E920 (UIDailyReward / UIItemBank too)
	static void HoverGroup(UILayoutGroup* lpGroup, int iX, int iY);	// dump 10D8DFF0 (UIItemBank too)

private:
	static bool KeyGroup(UILayoutGroup* lpGroup, UINT uMsg, WPARAM wParam, LPARAM lParam);	// dump 10D8E1F0

public:
	WORD m_wStat[MAX_ADD_STATS];							// +0x5C values of S2C C5:05
	std::string m_strTitle;									// +0x68
	// +0x80: std::function, never set
	std::vector<UI_ELEMENT_STYLE> m_Frame;					// +0xA8 two pieces drawn top to bottom
	std::vector<std::shared_ptr<UIElement>> m_Buttons;		// +0xB4 close, Auto Stat, OK
	ULONGLONG m_ullMouseTime;								// +0xC0 last mouse event
	std::unique_ptr<UILabel> m_TitleLabel;					// +0xC8
	std::unique_ptr<UILayoutGroup> m_Layout;				// +0xCC the stat rows
	std::shared_ptr<UILayoutGroup> m_StatRow;				// +0xD0 last row built (box and buttons)
	std::shared_ptr<UILayoutGroup> m_StatBox;				// +0xD8 last box built (name, value, field)
	// +0xE0: std::vector of shared_ptr, never filled
	std::shared_ptr<UIMsgBox> m_MsgBox;						// +0xEC also in CNewUIManager::m_Popups (no opener found)
	std::shared_ptr<UILabel> m_PointsLabel;					// +0xF4
	ULONGLONG m_ullTick;									// +0x100 Update tick (1 s)
	std::unordered_map<int, std::shared_ptr<UILabel>> m_ValueLabels;		// +0x108 eAddStatsType -> value
	std::unordered_map<int, std::shared_ptr<UIInputField>> m_Fields;		// +0x128 eAddStatsType -> number field
	std::unordered_map<int, std::shared_ptr<UILayoutGroup>> m_StatRows;		// +0x148 eAddStatsType -> row
	UI_ELEMENT_STYLE m_CloseStyle[UI_ELEMENT_STYLE_COUNT];	// +0x168
	UI_ELEMENT_STYLE m_AddStyle[UI_ELEMENT_STYLE_COUNT];	// +0x1C8 the + buttons
	UI_ELEMENT_STYLE m_RemoveStyle[UI_ELEMENT_STYLE_COUNT];	// +0x228 the - buttons
	UI_ELEMENT_STYLE m_AutoStyle[UI_ELEMENT_STYLE_COUNT];	// +0x288 Auto Stat
	UI_ELEMENT_STYLE m_OkStyle[UI_ELEMENT_STYLE_COUNT];		// +0x2E8 OK
	UI_ELEMENT_STYLE m_PointsStyle;							// +0x348 image of the points label
	UI_ELEMENT_STYLE m_BoxStyle;							// +0x360 background of a stat box
	UI_ELEMENT_STYLE m_NameStyle;							// +0x378 image of a stat name
};

#endif
