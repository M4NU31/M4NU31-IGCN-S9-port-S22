#ifndef LUAUISCROLLPANEL_H
#define LUAUISCROLLPANEL_H

#include "LuaUIWindow.h"

// Native10D59420: an image slot plus pixel UV rectangle. Negative slot
// disables this skin entry. The eight entries are local, never wire data.
struct LUA_PANEL_SCROLL_IMAGE
{
	int iSlot;
	float fU;
	float fV;
	float fWidth;
	float fHeight;
};

enum eLuaPanelScrollImage
{
	LUA_PANEL_TRACK = 0,
	LUA_PANEL_THUMB_TOP = 1,
	LUA_PANEL_THUMB = 2,
	LUA_PANEL_THUMB_BOTTOM = 3,
	LUA_PANEL_UP = 4,
	LUA_PANEL_UP_PRESSED = 5,
	LUA_PANEL_DOWN = 6,
	LUA_PANEL_DOWN_PRESSED = 7,
	MAX_LUA_PANEL_SCROLL_IMAGES = 8,
};

// IGC_dump.dll RTTI LuaUIScrollPanel10EE0EC0, vtable10E8998C.
// Children retain the root LuaUIWindow as callback owner. Nested panels use
// their own ID namespace, clipping, wheel consumption and render context.
class LuaUIScrollPanel : public LuaUIControl
{
public:
	LuaUIScrollPanel(LuaUIWindow* lpParent, int iId, float fX, float fY, float fWidth, float fHeight);
	void Render(float fParentX, float fParentY, float fScale);
	bool UpdateMouseEvent(UINT uMsg, float fParentX, float fParentY, float fScale);
	bool UpdateKeyEvent(UINT uMsg, WPARAM wParam, LPARAM lParam);
	void UpdateLayout(float fParentX, float fParentY, float fScale);
	bool IsInputActive();
	void ReleaseLuaRefs(LuaUIReleaseMode Mode) override;
	void ClearInputFocus(LuaUITextInput* lpExcept, bool bNotifyIME);
	std::shared_ptr<LuaUIButton> AddButton(int iId, float fX, float fY, float fWidth, float fHeight);
	std::shared_ptr<LuaUIImage> AddImage(int iId, float fX, float fY, float fWidth, float fHeight);
	std::shared_ptr<LuaUILabel> AddLabel(int iId, float fX, float fY, float fWidth, float fHeight);
	std::shared_ptr<LuaUITextInput> AddTextInput(int iId, float fX, float fY, float fWidth, float fHeight, int iMaxChars);
	std::shared_ptr<LuaUIScrollPanel> AddScrollPanel(int iId, float fX, float fY, float fWidth, float fHeight);
	std::shared_ptr<LuaUIControl> GetControl(int iId) const;
	void DeleteControl(int iId);
	void SetAttachRef(int iRef);
	void SetScrollbar(bool bEnabled, float fWidth);
	void SetScrollbarMargin(float fRight, float fTop, float fBottom);
	float GetContentWidth() const;
	float GetScrollMax() const;
	void ClampScroll();
	bool GetScrollbarLayout(LUA_WINDOW_SCROLLBAR_LAYOUT* lpLayout) const;
	bool IsScrollbarVisible() const;
	void RenderColor(float fX, float fY, float fWidth, float fHeight, DWORD dwColor);
	void RenderText(const char* lpszText, float fX, float fY, float fWidth, float fHeight, int iAlign, DWORD dwColor, float fFontSize);
	void RenderImage(int iSlot, float fX, float fY, float fWidth, float fHeight, float fU, float fV, float fUWidth, float fVHeight, DWORD dwColor, DWORD dwFlags);
	bool RenderItem(BYTE* lpItem, float fX, float fY, float fWidth, float fHeight, bool bTooltip, float fScale);

	bool m_bScrollbar;
	float m_fScrollbarWidth;
	float m_fScrollbarMargin;
	float m_fScrollbarTop;
	float m_fScrollbarBottom;
	bool m_bScrollbarAutoHide;
	bool m_bContentClipRight;
	bool m_bScrollbarAlwaysVisible;
	float m_fWheelStep;
	LUA_PANEL_SCROLL_IMAGE m_ScrollImages[MAX_LUA_PANEL_SCROLL_IMAGES];
	DWORD m_dwTrackColor;
	DWORD m_dwArrowColor;
	DWORD m_dwArrowPressedColor;
	DWORD m_dwThumbColor;
	DWORD m_dwThumbDragColor;
	DWORD m_dwGlyphColor;
	DWORD m_dwGlyphPressedColor;
	float m_fScrollOffset;
	float m_fContentHeight;
	int m_iScrollbarHover;
	int m_iScrollbarPressed;
	ULONGLONG m_ullScrollbarRepeat;
	bool m_bThumbDragging;
	float m_fThumbDragMouseY;
	float m_fThumbDragOffset;
	float m_fScrollbarAlpha;
	ULONGLONG m_ullScrollbarTime;
	DWORD m_dwBackColor;
	int m_iAttachRef;
	bool m_bRendering;
	float m_fRenderX;
	float m_fRenderY;
	float m_fRenderScale;

private:
	friend class CLuaUIManager;

	void AddControl(const std::shared_ptr<LuaUIControl>& Control);
	bool IsScrollbarInteractive(bool bHover) const;
	bool ScrollbarMouseEvent(UINT uMsg, bool bHover, float fOriginX, float fOriginY, float fScale);
	bool UpdateScrollbar(bool bHover, int iWheel);
	void DrawScrollbar(float fOriginX, float fOriginY, float fScale);
	bool DrawSkin(int iImage, float fX, float fY, float fWidth, float fHeight, float fScale, float fAlpha, bool bCheckAvailability);
	static DWORD ScaleAlpha(DWORD dwColor, float fAlpha);
	std::vector<std::shared_ptr<LuaUIControl>> m_Controls;
};

#endif
