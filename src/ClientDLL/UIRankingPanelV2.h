//////////////////////////////////////////////////////////////////////
// UIRankingPanelV2.h
// S22 ranking window of the DLL UI, dump IGC.dll 22.1.1.0 T4: RTTI UIRankingPanelV2 (vftable 10E8E754), CNewUIObj of
// CNewUIManager +0x1C (make_shared, 0x168 bytes), created hidden by C1 FA:20 with the ranking panel flag and shown by the
// command window entry (CustomText CommandWindow text 7).
//
// Frame of two pieces of rank_uiv2.tga (0x1871E) centered on the screen, a close button, the title (CustomText section
// RankingPanel, text 0) and a subtitle (text 0x27), a column of nine tabs (texts 0x28..0x30), a drop down list (UIDropDown) and
// the list of rows (a header row of column titles, then one row per entry, scrolled with the wheel).
// Each tab fills the header row and the drop down list and sends its request; the answers add the rows:
//  - Players: C1 FA:21 (all classes, drop down item 16) / C1 FA:22 {class} (items 0..15), answer C2 FA:21 / FA:22
//    (GameProtocol::GCPlayerRankingRecv -> AddPlayerRow); the Resets column needs g_btRankingResetsColumn;
//  - events: C1 FA:23 {type, level} (eEventRankingType; the level is the drop down value of Blood Castle / Devil Square / Chaos
//    Castle / Illusion Temple), answer C2 FA:23 (GameProtocol::GCEventRankingRecv -> the Add...Row of the type).
// Rows alternate two backgrounds; the first three get gold / white / bronze texts and the rows of the hero name green.
// Showing or hiding the window (UpdatePosition) opens the Players tab again and sends C1 FA:21 (as the constructor).
#ifndef UIRANKINGPANELV2_H
#define UIRANKINGPANELV2_H

#include "NewUIBase.h"
#include "UIElement.h"

#define RANKING_PANEL_BITMAP		0x1871E		// Custom\Interface\UI\rank_uiv2.tga (CMainPatch 10E8B0B0)
#define RANKING_PANEL_MSGBOX_BITMAP	0x1871B		// Custom\Interface\UI\Macros.tga
#define RANKING_PANEL_MOUSE_DELAY	13			// dump 10DB3196: ms between two mouse events
#define RANKING_PANEL_UPDATE_TIME	1000		// dump 10D8DFC9: ms of the tick of Update (no reader)
#define RANKING_PANEL_TAB_WIDTH		160.0f		// dump 10DA8C72
#define RANKING_PANEL_TAB_HEIGHT	35.0f		// dump 10DA8C6A
#define RANKING_PANEL_ROW_WIDTH		600.0f		// dump 10DAD8E9
#define RANKING_PANEL_ROW_HEIGHT	25.0f		// dump 10DAD8DF
#define RANKING_PANEL_HEADER_HEIGHT	30.0f		// dump 10DB204C
#define RANKING_PANEL_RESETS_WIDTH	36.666668f	// dump 10E8E704: added to the name, class and map columns without Resets
#define RANKING_PANEL_SCROLL		2			// dump 10DB31FC: rows of a wheel step
#define RANKING_PLAYER_ALL_CLASSES	16			// dump 10DB25F0: drop down value of "All" (C1 FA:21)
#define MAX_RANKING_PLAYER_CLASS	16			// dump 10DB263E..10DB2BB9: class items 0..15 (C1 FA:22)
#define MAX_RANKING_EVENT_LEVEL		7			// dump 10DAF118 / 10DB05B8 / 10DB0B68: levels of Blood Castle, Chaos Castle, Devil Square
#define MAX_RANKING_IT_LEVEL		5			// dump 10DB156B: levels of Illusion Temple
#define RANKING_SELECTED_LEVEL		6			// dump 10DAF15A: level selected by the Blood Castle / Chaos Castle / Devil Square tabs
#define RANKING_IT_SELECTED_LEVEL	4			// dump 10DB15C2: level selected by the Illusion Temple tab
#define RANKING_TOP_ROWS			3			// dump 10DADF66: rows with a medal color
#define RANKING_NO_GUILD			"[None]"	// dump 10E8E720: guild text of the players without a guild

// CustomText texts of the section RankingPanel (LANGUAGE_RANKING_PANEL); the names follow the texts of the S22 files
enum eRankingPanelText
{
	RANKING_TEXT_TITLE = 0,
	RANKING_TEXT_RANK = 1,
	RANKING_TEXT_PLAYER_NAME = 2,
	RANKING_TEXT_PLAYER_CLASS = 3,
	RANKING_TEXT_LEVEL = 4,
	RANKING_TEXT_RESETS = 5,
	RANKING_TEXT_MAP = 6,
	RANKING_TEXT_CONFIRM = 7,
	RANKING_TEXT_ALL = 8,
	RANKING_TEXT_SERVER = 9,
	RANKING_TEXT_NAME = 10,
	RANKING_TEXT_GUILD = 11,
	RANKING_TEXT_CLASS = 12,
	RANKING_TEXT_KILLS = 13,
	RANKING_TEXT_DEATHS = 14,
	RANKING_TEXT_BC_CLASS = 15,
	RANKING_TEXT_PLAY_COUNT = 16,
	RANKING_TEXT_POINTS = 17,
	RANKING_TEXT_BLOOD_CASTLE = 18,
	RANKING_TEXT_CHAOS_CASTLE = 19,
	RANKING_TEXT_DEVIL_SQUARE = 20,
	RANKING_TEXT_ILLUSION_TEMPLE = 21,
	RANKING_TEXT_CROWN_TIME = 22,
	RANKING_TEXT_SWITCH_TIME = 23,
	RANKING_TEXT_PVP_KILLS = 24,
	RANKING_TEXT_PVE_KILLS = 25,
	RANKING_TEXT_EXPERIENCE = 26,
	RANKING_TEXT_WIN_COUNT = 27,
	RANKING_TEXT_IT_WINS = 28,
	RANKING_TEXT_IT_SCORE = 29,
	RANKING_TEXT_IT_KILLS = 30,
	RANKING_TEXT_IT_RELICS = 31,
	RANKING_TEXT_IT_STORAGE = 32,
	RANKING_TEXT_IT_STATUES = 33,
	RANKING_TEXT_IT_PLAY_COUNT = 34,
	RANKING_TEXT_LMS_WINS = 35,
	RANKING_TEXT_LMS_LOSES = 36,
	RANKING_TEXT_LMS_KILLS = 37,
	RANKING_TEXT_LMS_DEATHS = 38,
	RANKING_TEXT_SUBTITLE = 39,
	RANKING_TEXT_TAB_PLAYERS = 40,
	RANKING_TEXT_TAB_ARCA_BATTLE = 41,
	RANKING_TEXT_TAB_BLOOD_CASTLE = 42,
	RANKING_TEXT_TAB_CASTLE_SIEGE_KILLS = 43,
	RANKING_TEXT_TAB_CASTLE_SIEGE_TIME = 44,
	RANKING_TEXT_TAB_CHAOS_CASTLE = 45,
	RANKING_TEXT_TAB_DEVIL_SQUARE = 46,
	RANKING_TEXT_TAB_ILLUSION_TEMPLE = 47,
	RANKING_TEXT_TAB_LAST_MAN_STANDING = 48,
};

// C1 / C2 FA:23 btType (dump 10D7AD00 and the tab handlers; GS port PMSG_REQ_EVENT_RANKING "0..7")
enum eEventRankingType
{
	EVENT_RANKING_BLOOD_CASTLE = 0,
	EVENT_RANKING_DEVIL_SQUARE = 1,
	EVENT_RANKING_CHAOS_CASTLE = 2,
	EVENT_RANKING_ILLUSION_TEMPLE = 3,
	EVENT_RANKING_LAST_MAN_STANDING = 4,
	EVENT_RANKING_ARCA_BATTLE = 5,
	EVENT_RANKING_CASTLE_SIEGE_KILLS = 6,
	EVENT_RANKING_CASTLE_SIEGE_TIME = 7,
};

class UIRankingPanelV2 : public CNewUIObj
{
public:
	UIRankingPanelV2(float fX, float fY, float fScale, const std::string& strTitle);	// dump 10DA72A0
	virtual ~UIRankingPanelV2();							// dump 10DA8EC0 / 10DA89A0

	bool Render();											// dump 10DB2DA0
	bool Update();											// dump 10D8DFA0
	bool UpdateMouseEvent(UINT uMsg, WPARAM wParam, LPARAM lParam);	// dump 10DB3140
	bool UpdateKeyEvent(UINT uMsg, WPARAM wParam, LPARAM lParam);	// dump 10DB3130
	float GetLayerDepth();									// dump 10D8DBC0
	bool UpdatePosition();									// dump 10DB1EF0
	bool IsInputActive();									// dump 10D24770

	void ClearRows(bool bKeepHeader);						// dump 10DB0730
	void AddPlayerRow(std::string strDisplay, std::string strName, std::string strClass, int iLevel, int iResets, std::string strMap);	// dump 10DAD830
	void AddArcaBattleRow(int iServer, std::string strGuild, std::string strName, std::string strClass, int iKills, int iDeaths);	// dump 10DA8EF0
	void AddBloodCastleRow(std::string strName, std::string strClass, __int64 iPoints, int iPlayCount);	// dump 10DA9890
	void AddChaosCastleRow(std::string strName, std::string strClass, int iPvpKills, int iPveKills, __int64 iExperience, int iWinCount);	// dump 10DAA020
	void AddCastleSiegeKillsRow(std::string strName, std::string strGuild, std::string strClass, int iKills, int iDeaths);	// dump 10DAA9D0
	void AddCastleSiegeTimeRow(std::string strName, std::string strGuild, std::string strClass, __int64 iCrownTime, __int64 iSwitchTime);	// dump 10DAB270
	void AddDevilSquareRow(std::string strName, std::string strClass, __int64 iPoints);	// dump 10DABB20
	void AddIllusionTempleRow(std::string strName, std::string strClass, int iWins, __int64 iScore, int iKills, int iRelics, int iStorage, int iStatues, int iPlayCount);	// dump 10DAC1C0
	void AddLastManStandingRow(std::string strName, std::string strClass, int iWins, int iLoses, int iKills, int iDeaths);	// dump 10DACE80

private:
	void AddTab(int iText, std::function<void()> Handler);	// dump 10DA8BE0
	void UpdateLayout();									// dump 10DAE320
	void RenderFrame();										// dump 10DB3AE0
	void RenderButtons();									// dump 10DB3BF0 (its three float arguments are not read)
	void ResetTabs();										// dump 10DB3100
	void AddHeader(int iText, float fWidth, int iAlign);	// local part of the tab handlers (make_shared label 10D9A260)
	void AddEventLevels(int iText, int iCount);				// local part of 10DAEC20 / 10DAFF20 / 10DB0750 / 10DB0C60
	std::shared_ptr<UILayoutGroup> NewRow(int* lpRank);		// local part of 10DAD830 and the row builders
	void AddLabel(std::vector<std::shared_ptr<UILabel>>& Labels, const std::string& strText, float fWidth, int iAlign);	// local part of the row builders
	void SetRowColor(std::vector<std::shared_ptr<UILabel>>& Labels, int iRank, const std::string& strName);	// local part of the row builders
	void AddRow(std::shared_ptr<UILayoutGroup> Row, std::vector<std::shared_ptr<UILabel>>& Labels);	// local part of the row builders

	void ShowPlayers();										// dump 10DB1FC0
	void ShowArcaBattle();									// dump 10DAE4A0
	void ShowBloodCastle();									// dump 10DAEC20
	void ShowCastleSiegeKills();							// dump 10DAF240
	void ShowCastleSiegeTime();								// dump 10DAF8B0
	void ShowChaosCastle();									// dump 10DAFF20
	void ShowDevilSquare();									// dump 10DB0750
	void ShowIllusionTemple();								// dump 10DB0C60
	void ShowLastManStanding();								// dump 10DB1770

	void SelectPlayerClass();								// dump 10DB2F30
	void SelectEventLevel(int iType);						// dump 10DB2DF0 (0) / 10DB2E90 (2) / 10DB2FC0 (1) / 10DB3060 (3)

public:
	std::string m_strTitle;									// +0x5C
	// +0x78: std::function, never set
	std::vector<UI_ELEMENT_STYLE> m_Frame;					// +0xA0 two pieces drawn top to bottom
	std::vector<std::shared_ptr<UIElement>> m_Buttons;		// +0xAC close button, tabs, drop down button
	ULONGLONG m_ullMouseTime;								// +0xB8 last mouse event
	std::unique_ptr<UILabel> m_TitleLabel;					// +0xC0
	std::unique_ptr<UILabel> m_SubtitleLabel;				// +0xC4
	std::unique_ptr<UILayoutGroup> m_TabLayout;				// +0xC8 the tabs
	std::unique_ptr<UILayoutGroup> m_RowLayout;				// +0xCC header row and rows
	std::shared_ptr<UILayoutGroup> m_HeaderRow;				// +0xD0 column titles of the tab
	// +0xD8: std::vector of shared_ptr, never filled
	std::shared_ptr<UIMsgBox> m_MsgBox;						// +0xE4 also in CNewUIManager::m_Popups (never opened)
	std::shared_ptr<UIDropDown> m_DropDown;					// +0xEC
	std::shared_ptr<UIElement> m_SelectedTab;				// +0xF4
	ULONGLONG m_ullTick;									// +0x100 Update tick (1 s)
	UI_ELEMENT_STYLE m_TabStyle[UI_ELEMENT_STYLE_COUNT];	// +0x108
};

// dump 10FDB404 (CServerInfoBMD +0x49C): the Players tab shows the Resets column; C1 FA:A1 btResetSystemEnable sets it
// (10D7D170, VM, emulated with _port\tools\emu\t_fa_a1_map.py)
extern BYTE g_btRankingResetsColumn;

#endif
