//////////////////////////////////////////////////////////////////////
// UIItemBank.h
// S22 item bank window of the DLL UI, dump IGC.dll 22.1.1.0 T4: RTTI UIItemBank (vftable 10E8E10C), CNewUIObj of
// CNewUIManager +0x2C (make_shared, 0x268 bytes), created hidden by C1 FA:20 with the item bank flag and shown by the
// command window entry (CustomText CommandWindow text 0xF).
//
// Frame of two pieces of cut-off-item-bank.tga (0x18720) centered on the screen, a close button, the title (ItemBank 0),
// the subtitle (text 5) and two tabs (texts 0 / 1):
//  - Items Bank: a row per bank of the character (CItemBankMng::UpdateWindow 10D38B70): the item model, the name and
//    "count/max" in the bank color, a + button (deposit popup, C1 FA:2C) and a - button (withdraw popup, C1 FA:2D);
//  - Options: a row per enabled bank to buy ("New") or to upgrade ("level -> next"), its slots and a price button that
//    asks for confirmation (with the withdraw fee of the bank) and sends C1 FA:2B {type, level}.
// The amount popup (UIItemBank_Popup) is in CNewUIManager::m_Popups; the message box shows the results of S2C FA:2B / 2C /
// 2D. The GS sends the banks of the character with C2 FA:2A.
#ifndef UIITEMBANK_H
#define UIITEMBANK_H

#include "NewUIBase.h"
#include "UIElement.h"

#define ITEM_BANK_BITMAP			0x18720		// Custom\Interface\UI\cut-off-item-bank.tga (CMainPatch 10E8B0B0)
#define ITEM_BANK_MSGBOX_BITMAP		0x1871B		// Custom\Interface\UI\Macros.tga
#define ITEM_BANK_UPDATE_TIME		1000		// dump 10D9F9A9: ms of the tick of Update (no reader)
#define ITEM_BANK_MOUSE_DELAY		1			// dump 10D9FA5D: ms between two mouse events
#define ITEM_BANK_SCROLL			2			// dump 10D9FAC2: rows of a wheel step
#define ITEM_BANK_MAX_AMOUNT		400			// dump 10D9F1DE / 10DA023C: highest amount of the popup
#define ITEM_BANK_FIELD_LENGTH		10			// dump 10DA1F1B
#define ITEM_BANK_FIELD_TEXT		"0"			// dump 10E8E484

// dump 10D9F8F0: the tabs (UIItemBank +0xA8)
enum eItemBankTab
{
	ITEM_BANK_TAB_ITEMS = 0,
	ITEM_BANK_TAB_OPTIONS = 1,
};

// dump 10D9F090 / 10DA00A0: UIItemBank_Popup +0x310
enum eItemBankPopupMode
{
	ITEM_BANK_POPUP_WITHDRAW = 0,
	ITEM_BANK_POPUP_DEPOSIT = 1,
};

// The model of the item of a bank (RTTI UIItemModel, vftable 10E8E518, make_shared 0x98 bytes, element type 0): the item
// of CUIItemRender cached by type and level, drawn in the box with the tooltip of the main.
class UIItemModel : public UIElement
{
public:
	UIItemModel(float fX, float fY, float fWidth, float fHeight, float fScale, int iCategory, int iIndex, int iLevel);	// dump 10DA26B0

	void Render();										// dump 10DA2730
	void Update();										// dump 10D588C0 (empty)

	int m_iCategory;			// +0x90 ItemCat
	int m_iIndex;				// +0x94 ItemIndex
	int m_iLevel;				// +0x98 ItemLevel
};

// The amount popup (RTTI UIItemBank_Popup, vftable 10E8E490, make_shared 0x318 bytes, element type 4 as UIMsgBox, of which it
// keeps the first fields): title, a number field (0..max, 10 digits) with + / - buttons, an information line, OK (the
// callback gets the amount) and Cancel (the callback gets 0). It is centered at half the height of the screen.
class UIItemBank_Popup : public UIElement
{
public:
	UIItemBank_Popup(int iBitmap, float fX, float fY, float fWidth, float fHeight, float fScale, int iMode, const std::string& strText);	// dump 10DA0F20

	void Render();										// dump 10DA20C0
	void Update();										// dump 10D588C0 (empty)
	void SetText(const std::string& strText);			// dump 10DA2340 (UIMsgBox::SetText on the same fields)
	void SetInfo(std::string strText);					// dump 10DA2230
	void SetMaxValue(int iValue);						// dump 10DA22B0
	void SetCallback(std::function<void(int*)> Callback);	// dump 10DA22D0
	void ResetValue();									// dump 10DA2180
	bool UpdateMouseEvent(UINT uMsg, WPARAM wParam, LPARAM lParam);	// dump 10DA23A0
	bool UpdateKeyEvent(UINT uMsg, WPARAM wParam, LPARAM lParam);	// dump 10DA2380
	void Confirm();										// dump 10DA1FB0 (OK)
	void Cancel();										// dump 10DA1340
	void Increment();									// dump 10DA14B0 (+)
	void Decrement();									// dump 10DA1370 (-)

	static int GetFreeCount(int iCount, int iMaxCount);	// dump 10DA1320

private:
	void InitLayout();									// dump 10DA15F0
	void CreateButtons();								// dump 10DA17E0
	void CreateField();									// dump 10DA1DD0
	void RenderFrame();									// dump 10DA25A0
	void RenderButtons(float fX, float fY);				// dump 10DA2630 (its third float argument is not read)
	bool GetValue(int* lpValue);						// local part of 10DA1370 / 10DA14B0 / 10DA1FB0 (stoi of the field)

public:
	int m_iBitmap;				// +0x90
	std::string m_strText;		// +0x94 title
	// +0xD4: int 0, +0xD8: WORD 0 (as UIMsgBox), no reader found
	float m_fTextScale;			// +0xDC
	UILabel m_Title;			// +0xE0
	UILabel m_Info;				// +0x1C8
	// +0x2B0: 12 bytes zeroed (an empty vector), no reader found
	std::vector<std::shared_ptr<UIElement>> m_Buttons;	// +0x2BC OK, Cancel, +, -
	std::function<void(int*)> m_Callback;				// +0x2E0 (impl +0x304)
	std::shared_ptr<UIInputField> m_Field;				// +0x308
	int m_iMode;				// +0x310 eItemBankPopupMode
};

class UIItemBank : public CNewUIObj
{
public:
	UIItemBank(float fX, float fY, float fScale, const std::string& strTitle);	// dump 10D9A5C0
	virtual ~UIItemBank();									// dump 10D9B780 / 10D9AF60

	bool Render();											// dump 10D9F530
	bool Update();											// dump 10D9F980
	bool UpdateMouseEvent(UINT uMsg, WPARAM wParam, LPARAM lParam);	// dump 10D9FA00
	bool UpdateKeyEvent(UINT uMsg, WPARAM wParam, LPARAM lParam);	// dump 10D9F9D0
	float GetLayerDepth();									// dump 10D8DBC0
	bool UpdatePosition();									// dump 10D9F470
	bool IsInputActive();									// dump 10D9F440

	void ClearRows(bool bKeepFirst);						// dump 10D9D850
	void AddItemRow(std::string strName, std::string strPrice, int iCount, int iMaxCount, int iType, const BYTE* lpColor);	// dump 10D9B7B0
	void AddOptionRow(int iType, int iLevel, int iNextLevel, int iMaxCount, int iNextMaxCount, std::string strName, std::string strPrice, const BYTE* lpColor);	// dump 10D9C480
	void ShowMessage(std::string strTitle, std::string strText);	// dump 10D9F590 (S2C FA:2B / 2C / 2D)
	void SelectTab(int iTab);								// dump 10D9F8F0

private:
	void InitFrame();										// dump 10D9E180
	void InitTabLayout();									// dump 10D9F340
	void AddTab(std::string strText, int iTab);				// dump 10D9EE00
	void InitItemsTab();									// dump 10D9E640
	void InitOptionsTab();									// dump 10D9D880
	void UpdateLayout();									// dump 10D9D360
	void RenderFrame();										// dump 10DA0C20
	void RenderButtons();									// dump 10DA0D30 (its three float arguments are not read)
	void OpenDeposit(std::string strName, int iType, int iCount, int iMaxCount);	// dump 10D9F090
	void OpenWithdraw(std::string strName, int iType, int iCount, int iMaxCount);	// dump 10DA00A0
	void ConfirmPurchase(int iType, int iLevel);			// dump 10D9D4C0
	bool IsMouseInWindow();									// dump 10D56490
	std::shared_ptr<UILabel> CreateSeparator();				// local part of 10D9E640 / 10D9D880 (10D9A340 with the image)
	std::shared_ptr<UIButton> AddRowButton(UILayoutGroup* lpGroup, const UI_ELEMENT_STYLE* lpStyle, float fX, float fWidth, float fHeight, std::string strText, std::function<void()> Callback);	// dump 10D9B300 / 10D9B460 / 10D9B5C0

public:
	std::shared_ptr<UIMsgBox> m_MsgBox;						// +0x5C results of the packets, purchase confirmation
	std::string m_strTitle;									// +0x64
	int m_iTab;												// +0xA8 eItemBankTab
	std::vector<UI_ELEMENT_STYLE> m_Frame;					// +0xAC two pieces drawn top to bottom
	std::vector<std::shared_ptr<UIElement>> m_Buttons;		// +0xB8 close, the two tabs
	ULONGLONG m_ullMouseTime;								// +0xC8 last mouse event
	std::unique_ptr<UILabel> m_TitleLabel;					// +0xD0
	std::unique_ptr<UILabel> m_SubtitleLabel;				// +0xD4
	std::shared_ptr<UILayoutGroup> m_Header;				// +0xD8 header of the current tab
	std::shared_ptr<UILayoutGroup> m_List;					// +0xE0 rows of the current tab
	std::shared_ptr<UILayoutGroup> m_TabLayout;				// +0xE8
	std::shared_ptr<UILayoutGroup> m_ItemsHeader;			// +0xF0
	std::shared_ptr<UILayoutGroup> m_ItemsList;				// +0xF8
	std::shared_ptr<UILayoutGroup> m_OptionsHeader;			// +0x100
	std::shared_ptr<UILayoutGroup> m_OptionsList;			// +0x108
	// +0x110: two empty shared_ptr, +0x120: 12 bytes zeroed; no reader found
	std::shared_ptr<UIItemBank_Popup> m_Popup;				// +0x12C also in CNewUIManager::m_Popups
	std::shared_ptr<UIButton> m_SelectedTab;				// +0x134
	ULONGLONG m_ullTick;									// +0x140 Update tick (1 s)
	UI_ELEMENT_STYLE m_DepositStyle[UI_ELEMENT_STYLE_COUNT];	// +0x148 the + buttons
	UI_ELEMENT_STYLE m_WithdrawStyle[UI_ELEMENT_STYLE_COUNT];	// +0x1A8 the - buttons
	UI_ELEMENT_STYLE m_PriceStyle[UI_ELEMENT_STYLE_COUNT];		// +0x208 the price buttons
};

#endif
