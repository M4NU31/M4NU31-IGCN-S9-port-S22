//////////////////////////////////////////////////////////////////////
// UIElement.h
// S22 controls of the DLL UI windows, dump IGC.dll 22.1.1.0 T4: RTTI UIElement (vftable 10E8DA24) and its subclasses
// UILabel (10E8DA3C), UIButton (10E8DA54), UIInputField (10E8E060), UILayoutGroup (10E8E534), UIMsgBox (10E8E5B8) and
// UIDropDown (10E8E024).
//
// Virtuals of UIElement (5, no virtual destructor in the dump: the controls are owned by std::shared_ptr / unique_ptr of
// their own type): Render, Update, SetPosition, SetSize, OnClick. Positions: m_fOffsetX / m_fOffsetY are relative to the
// parent (scaled by m_fScale), SetPosition sets the absolute m_fX / m_fY from the parent position; sizes are unscaled.
// Mouse coordinates are the 640 x 480 position of CCharacterInfo (10EEB5D8 / 10EEB5DC).
// The windows that use them (UICommandWindow 10D8FB00, UIMsgBox of the command window) are in UICommandWindow.cpp.
#ifndef UIELEMENT_H
#define UIELEMENT_H

#include <memory>
#include <functional>
#include <chrono>

#define UI_ELEMENT_STYLE_COUNT		4			// dump 10D99410: m_Style[4]
#define UI_LABEL_COLOR				211.0f		// dump 10DA281C: default text color (R = G = B)
#define UI_LABEL_SCROLL_MAX_STEP	0.1f		// dump 10E85870: longest frame time of the text scroll
#define UI_NANOSECONDS				1000000000.0f	// dump 10E8E52C

#define UI_MSGBOX_BUTTON_WIDTH		72.0f		// dump 10DA64F7
#define UI_MSGBOX_BUTTON_HEIGHT		33.0f		// dump 10DA64EC
#define UI_MSGBOX_BUTTON_X			36.0f		// dump 10E8E65C
#define UI_MSGBOX_BUTTON_Y			16.5f		// dump 10E8E658
#define UI_MSGBOX_TITLE_Y			10.0f		// dump 10E88340
#define UI_MSGBOX_TITLE_WIDTH		280.0f		// dump 10DA60F5
#define UI_MSGBOX_TITLE_HEIGHT		30.0f		// dump 10DA60ED
#define UI_MSGBOX_SEPARATOR_Y		2.0f		// dump 10E886AC
#define UI_FRAME_BITMAP				0x1871A		// Custom\Interface\UI\CommandWindowFrame.tga (CMainPatch 10E8B0B0)
#define UI_DROPDOWN_BITMAP			0x1871F		// Custom\Interface\UI\utils.tga (CMainPatch 10E8B0B0)
#define UI_DROPDOWN_LIST_OFFSET		13.0f		// dump 10E8E054: x and y of the list from the control
#define UI_DROPDOWN_LIST_ROWS		8.0f		// dump 10E886B0: height of the empty list in items
#define UI_DROPDOWN_LABEL_WIDTH		180.0f		// dump 10D98750
#define UI_DROPDOWN_ROW_WIDTH		205.0f		// dump 10D98897
#define UI_INPUT_CARET_TIME			500			// dump 10D99C5F: ms of the caret blink

#define MAIN_TEXT_OK				0xE4		// main texts (GetMainTextUtf8) of the message box buttons
#define MAIN_TEXT_CANCEL			0xE5
#define MAIN_TEXT_YES				0x40D
#define MAIN_TEXT_NO				0x40E

// dump 10D99390: m_iType (UIElement +0x88)
enum eUIElementType
{
	UI_ELEMENT_LABEL = 0,
	UI_ELEMENT_BUTTON = 1,
	UI_ELEMENT_INPUT_FIELD = 2,
	UI_ELEMENT_LAYOUT_GROUP = 3,
	UI_ELEMENT_MSGBOX = 4,
	UI_ELEMENT_DROPDOWN = 5,
	UI_ELEMENT_DAILY_REWARD = 6,	// UIDailyRewardObject 10D97490 / UIWeeklyRewardObject 10DB8ED0
};

// dump 10D99520 callers: m_iState (UIElement +0x24), index of m_Style when m_bStateStyle is set
enum eUIElementState
{
	UI_STATE_NORMAL = 0,
	UI_STATE_DISABLED = 1,	// style used when m_bStateStyle is 0 (10D8F9C0)
	UI_STATE_HOVER = 2,		// 10D994A0
	UI_STATE_PRESSED = 3,	// 10D99530 callers
};

// dump 10D99410 / 10D8FD20: 0x18 bytes, one image of a bitmap atlas (pixels) and its size on screen
struct UI_ELEMENT_STYLE
{
	float fU;		// +0x00
	float fV;		// +0x04
	float fUWidth;	// +0x08
	float fVHeight;	// +0x0C
	float fWidth;	// +0x10 size of a frame piece (unscaled)
	float fHeight;	// +0x14
};

class UIElement
{
public:
	UIElement(float fX, float fY, float fWidth, float fHeight, float fScale, int iType);	// dump 10D99390

	virtual void Render() = 0;									// vtable +0x00
	virtual void Update() = 0;									// vtable +0x04
	virtual void SetPosition(float fX, float fY);				// vtable +0x08 dump 10D994D0
	virtual void SetSize(float fWidth, float fHeight);			// vtable +0x0C dump 10D99500
	virtual void OnClick();										// vtable +0x10 dump 10D588C0 (empty)

	bool IsMouseOver(int iX, int iY);							// dump 10D99440
	bool IsMouseIn();											// dump 10D99590 (mouse of CCharacterInfo)
	bool Click(int iX, int iY, bool bClick, float fParentX, float fParentY);	// dump 10D99530 (the parent position is not read)
	void SetState(int iState);									// dump 10D99520
	void SetHoverState(int iX, int iY);							// dump 10D994A0 (reads the mouse of CCharacterInfo, not its arguments)
	void SetStyle(int iIndex, const UI_ELEMENT_STYLE* lpStyle);	// dump 10D99410

	float m_fX;			// +0x04 absolute position (SetPosition)
	float m_fY;			// +0x08
	float m_fWidth;		// +0x0C
	float m_fHeight;	// +0x10
	float m_fScale;		// +0x14
	// +0x18: zeroed by the constructor, no other access found
	float m_fOffsetX;	// +0x1C position in the parent (unscaled)
	float m_fOffsetY;	// +0x20
	int m_iState;		// +0x24 eUIElementState
	UI_ELEMENT_STYLE m_Style[UI_ELEMENT_STYLE_COUNT];	// +0x28
	int m_iType;		// +0x88 eUIElementType
	bool m_bVisible;	// +0x8C 1 (read by UILayoutGroup::Render)
	bool m_bOpen;		// +0x8D 0, popups (UIMsgBox) shown
	bool m_bStateStyle;	// +0x8E 1, the background style follows m_iState
};

class UILabel : public UIElement
{
public:
	UILabel();	// Source-only inline initial state; no clock query.
	UILabel(float fX, float fY, float fWidth, float fHeight, float fScale, const std::string& strText, int iAlign);	// dump 10DA27C0

	void Render();										// dump 10DA2970
	void Update();										// dump 10D588C0 (empty)
	void SetText(const std::string& strText);			// dump 10DA2BA0

	float m_fColor[3];			// +0x90 R, G, B 0..255
	std::string m_strText;		// +0x9C
	std::chrono::steady_clock::time_point m_LastTime;	// +0xB8 previous Render (scroll speed)
	float m_fScroll;			// +0xC0 scroll of a text that does not fit, while the mouse is on the label
	int m_iAlign;				// +0xC4 eFontAlign
	float m_fImageU;			// +0xC8 optional image (m_iImage > 0)
	float m_fImageV;
	float m_fImageUWidth;
	float m_fImageVHeight;
	float m_fImageWidth;		// +0xD8
	float m_fImageHeight;		// +0xDC
	int m_iImage;				// +0xE0 bitmap, 0 = none
};

class UIButton : public UIElement
{
public:
	UIButton(int iBitmap, float fX, float fY, float fWidth, float fHeight, float fScale, const std::string& strText);	// dump 10D8F410

	void Render();										// dump 10D8F8D0
	void Update();										// dump 10D588C0 (empty)
	void OnClick();										// dump 10D8F8B0
	void SetCallback(std::function<void()> Callback);	// dump 10D8F910

private:
	void UpdateLabel();									// dump 10D8F660
	void RenderBackground();							// dump 10D8F980

public:
	int m_iBitmap;				// +0x90 bitmap of m_Style
	std::string m_strText;		// +0x94
	std::function<void()> m_Callback;	// +0xB0 OnClick (std::function impl +0xD4)
	// +0xD8: WORD zeroed by the constructor, no other access found
	float m_fTextScale;			// +0xDC
	UILabel m_Label;			// +0xE0 text, centered in the button
};

// A text field (UIAddStats); the vtable slot OnClick is UIButton::OnClick (10D8F8B0, m_Callback). Its bitmap argument is not
// stored: m_iBackgroundBitmap stays 0 and no writer was found (the background of 10D9A020 is never drawn).
class UIInputField : public UIElement
{
public:
	UIInputField(int iBitmap, float fX, float fY, float fWidth, float fHeight, float fScale, const std::string& strText);	// dump 10D99770

	void Render();										// dump 10D99B50
	void Update();										// dump 10D99C30 (caret blink)
	void OnClick();										// dump 10D8F8B0
	bool UpdateKeyEvent(UINT uMsg, WPARAM wParam, LPARAM lParam);	// dump 10D99CA0
	bool UpdateMouseEvent(UINT uMsg, WPARAM wParam, LPARAM lParam);	// dump 10D99FD0

private:
	void UpdateLabel();									// dump 10D99970
	void RenderBackground();							// dump 10D9A020

public:
	int m_iBackgroundBitmap;	// +0x90 0
	std::string m_strText;		// +0x94
	std::function<void()> m_Callback;	// +0xB0 Enter (impl +0xD4)
	std::string m_strInitText;	// +0xD8 copy of the constructor text, not read
	// +0xF0: WORD zeroed by the constructor, no other access found
	float m_fTextScale;			// +0xF4
	UILabel m_Label;			// +0xF8 text
	UI_ELEMENT_STYLE m_Background;	// +0x1E0
	bool m_bFocus;				// +0x1F8
	bool m_bCaret;				// +0x1F9 blink state (500 ms)
	ULONGLONG m_ullCaretTime;	// +0x200
	int m_iCursor;				// +0x208
	int m_iMaxLength;			// +0x20C
	bool m_bNumber;				// +0x210 digits only
	int m_iMaxValue;			// +0x214 highest number (m_bNumber)
};

class UILayoutGroup : public UIElement
{
public:
	UILayoutGroup(float fX, float fY, float fWidth, float fHeight, float fScale, int iOrientation, int iAlign);	// dump 10DA2C50

	void Render();										// dump 10DA3360
	void Update();										// dump 10DA3570
	void AddChild(std::shared_ptr<UIElement> Child);	// dump 10DA2D30
	void Layout();										// dump 10DA3040
	void LayoutRange(int iFirst, int iLast);			// dump 10DA2DE0
	void SetBackground(UI_ELEMENT_STYLE Style, int iBitmap);	// dump 10DA3490
	void SetPadding(float fLeft, float fRight, float fTop, float fBottom);	// dump 10DA34C0
	void SetSpacing(float fSpacing);					// dump 10DA3550
	void Scroll(int iCount);							// dump 10DA3500
	int GetVisibleCount();								// dump 10DA32A0
	void Clear(bool bKeepFirst);						// dump 10DA32D0

	std::vector<std::shared_ptr<UIElement>> m_Children;	// +0x90
	int m_iOrientation;			// +0x9C 0 vertical, 1 horizontal, 2 rows (wrap)
	int m_iAlign;				// +0xA0 1 = centered (vertical)
	float m_fSpacing;			// +0xA4
	float m_fPaddingLeft;		// +0xA8
	float m_fPaddingRight;		// +0xAC
	float m_fPaddingTop;		// +0xB0
	float m_fPaddingBottom;		// +0xB4 not read
	UI_ELEMENT_STYLE m_Background;	// +0xB8
	bool m_bBackground;			// +0xD0
	int m_iBackgroundBitmap;	// +0xD4
	// +0xD8: BYTE zeroed by the constructor, no other access found
	int m_iScroll;				// +0xDC first child shown (vertical)
};

enum eUIMsgBoxType
{
	UI_MSGBOX_OK = 0,			// MAIN_TEXT_OK
	UI_MSGBOX_YES_NO = 1,		// MAIN_TEXT_YES / MAIN_TEXT_NO
	UI_MSGBOX_OK_CANCEL = 2,	// MAIN_TEXT_OK / MAIN_TEXT_CANCEL
};

class UIMsgBox : public UIElement
{
public:
	UIMsgBox(int iBitmap, float fX, float fY, float fWidth, float fHeight, float fScale, int iType, const std::string& strText);	// dump 10DA5DF0

	void Render();										// dump 10DA6CC0
	void Update();										// dump 10D588C0 (empty)
	void CreateButtons();								// dump 10DA63F0
	void SetText(const std::string& strText);			// dump 10DA2340
	void SetCallback(std::function<void(bool)> Callback);	// dump 10DA6D10
	bool UpdateMouseEvent(UINT uMsg, WPARAM wParam, LPARAM lParam);	// dump 10DA6D80
	void OnOk();										// dump 10DA6C90
	void OnCancel();									// dump 10DA6000

private:
	void InitLayout();									// dump 10DA6030
	void RenderFrame();									// dump 10DA6F70
	void RenderButtons();								// dump 10DA70D0 (its three float arguments are not read)
	void AddButton(int iText, float fX, float fY, int iButton);	// local part of 10DA63F0 (one button)

public:
	int m_iBitmap;				// +0x90 bitmap of the buttons and the separator
	std::string m_strText;		// +0x94 (+0xB0..+0xD8: the UIButton fields, unused here)
	float m_fTextScale;			// +0xDC
	UILabel m_Label;			// +0xE0 text
	std::vector<UI_ELEMENT_STYLE> m_Frame;	// +0x1C8 pieces drawn top to bottom with UI_FRAME_BITMAP
	std::vector<std::shared_ptr<UIElement>> m_Buttons;	// +0x1D4 UIButton
	UI_ELEMENT_STYLE m_Separator;	// +0x1E0
	int m_iType;				// +0x1F8 eUIMsgBoxType
	std::function<void(bool)> m_Callback;	// +0x200 true = Ok / Yes (impl +0x224)
};

// dump 10D98A50: one item of UIDropDown (12 bytes)
struct UI_DROPDOWN_ITEM
{
	int iValue;							// +0x00 value given to AddItem, read back by GetSelectedItem / Select
	std::shared_ptr<UILabel> Label;		// +0x04 text of the item in the list
};

// Closed: a row with the button (25 x 25) and the label of the selected item. The button toggles the list; open, the list is
// drawn 13 px right and down of the control (frame pieces of utils.tga) and a click on an item selects it, closes the list and
// calls the callback. The owner window gives it the mouse (UpdateMouseEvent) and keeps m_Button with its own buttons.
class UIDropDown : public UIElement
{
public:
	UIDropDown(float fX, float fY, float fWidth, float fHeight, float fScale);	// dump 10D98170

	void Render();										// dump 10D98DA0
	void Update();										// dump 10D588C0 (empty)
	void AddItem(int iValue, const std::string& strText);	// dump 10D98A50
	void Layout();										// dump 10D98C50
	void Clear();										// dump 10D98C60
	UI_DROPDOWN_ITEM GetSelectedItem();					// dump 10D98D50
	void Select(int iValue);							// dump 10D99040
	void SetCallback(std::function<void()> Callback);	// dump 10D8F910 (the std::function at +0xB0, as UIButton)
	bool UpdateMouseEvent(UINT uMsg, WPARAM wParam, LPARAM lParam);	// dump 10D991E0

	// +0x90: 8 bytes zeroed by the constructor, no other access found
	std::vector<UI_DROPDOWN_ITEM> m_Items;		// +0x98
	int m_iSelected;							// +0xA4 index in m_Items, -1 none
	int m_iValue;								// +0xA8 value of the selected item, -1 none
	bool m_bOpen;								// +0xAC the list is shown
	std::function<void()> m_Callback;			// +0xB0 an item was clicked (impl +0xD4)
	std::shared_ptr<UILayoutGroup> m_List;		// +0xD8 labels of the items
	std::shared_ptr<UIButton> m_Button;			// +0xE0 opens / closes the list
	std::shared_ptr<UILayoutGroup> m_Row;		// +0xE8 m_Button and m_Label
	std::shared_ptr<UILabel> m_Label;			// +0xF0 text of the selected item
	UI_ELEMENT_STYLE m_ButtonStyle[UI_ELEMENT_STYLE_COUNT];	// +0xF8 only [2] is read: the style of every state of m_Button
	UI_ELEMENT_STYLE m_TopStyle;				// +0x158 first piece of the open list
	UI_ELEMENT_STYLE m_ItemStyle;				// +0x170 size of an item, middle piece
	UI_ELEMENT_STYLE m_BottomStyle;				// +0x188 last piece
	UI_ELEMENT_STYLE m_HoverStyle;				// +0x1A0 image of the item under the mouse
};

#endif
