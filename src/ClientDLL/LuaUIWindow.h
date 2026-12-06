#ifndef LUAUIWINDOW_H
#define LUAUIWINDOW_H

#include "NewUIBase.h"
#include "LuaUIControl.h"
#include "MuLua.h"
#include "protocol.h"

class LuaUIButton;
class LuaUIImage;
class LuaUILabel;
class LuaUITextInput;
class LuaUIScrollPanel;
class LuaUIModelView;
class CLuaUIManager;

#pragma pack(push, 1)
// Client -> GS opening request, IGC_dump.dll10D77B50, GS140622D50.
struct PMSG_LUA_WINDOW_OPEN_SEND
{
	PBMSG_HEAD2 header;	// C1:FA:31
	WORD wWindowId;
	DWORD dwParam;
};

// GS -> client verdict, IGC_dump.dll10D794F0. Result0 allows opening.
struct PMSG_LUA_WINDOW_OPEN_RECV
{
	PBMSG_HEAD2 header;	// C1:FA:31
	WORD wWindowId;
	DWORD dwParam;
	BYTE btResult;
};

// Client -> GS interface close, IGC_dump.dll10D77B20.
struct PMSG_LUA_WINDOW_CLOSE_SEND
{
	PBMSG_HEAD header;	// C1:26
};
#pragma pack(pop)

// Native10D545A0 output; all dimensions in the window's unscaled units.
// The layout is local, never transmitted or overlaid on the original DLL.
struct LUA_WINDOW_SCROLLBAR_LAYOUT
{
	bool bScrollable;
	float fX;
	float fWidth;
	float fUpY;
	float fUpHeight;
	float fDownY;
	float fDownHeight;
	float fTrackY;
	float fTrackHeight;
	float fThumbY;
	float fThumbHeight;
};

enum eLuaWindowScrollArrow
{
	LUA_WINDOW_SCROLL_NONE = 0,
	LUA_WINDOW_SCROLL_UP = 1,
	LUA_WINDOW_SCROLL_DOWN = 2,
};

// IGC_dump.dll RTTI LuaUIWindow10EE8B48, vtable10E885E8. Inherits the
// existing DLL UI owner, retaining its main-thread render/input arbitration.
// The C++ layout is local. LuaManager detaches windows/releases their refs
// before closing the VM; destruction alone does not access a possibly dead VM.
class LuaUIWindow : public CNewUIObj
{
public:
	LuaUIWindow(lua_State* lpLua, int iId, float fX, float fY, float fWidth, float fHeight);
	virtual ~LuaUIWindow();

	bool Render();
	bool Update();
	bool UpdateMouseEvent(UINT uMsg, WPARAM wParam, LPARAM lParam);
	bool UpdateKeyEvent(UINT uMsg, WPARAM wParam, LPARAM lParam);
	float GetLayerDepth();
	bool UpdatePosition();
	bool IsInputActive();

	void SetVisible(bool bVisible);
	void ApplyOpenResult(bool bAllowed, DWORD dwParam);
	void BringToFront();
	void ReleaseLuaRefs();
	void AddControl(std::shared_ptr<LuaUIControl> Control);
	void DeleteControl(int iId);
	std::shared_ptr<LuaUIButton> AddButton(int iId, float fX, float fY, float fWidth, float fHeight);
	std::shared_ptr<LuaUIImage> AddImage(int iId, float fX, float fY, float fWidth, float fHeight);
	std::shared_ptr<LuaUITextInput> AddTextInput(int iId, float fX, float fY, float fWidth, float fHeight, int iMaxChars);
	std::shared_ptr<LuaUIModelView> AddModelView(int iId, float fX, float fY, float fWidth, float fHeight);
	std::shared_ptr<LuaUIScrollPanel> AddScrollPanel(int iId, float fX, float fY, float fWidth, float fHeight);
	std::shared_ptr<LuaUILabel> AddLabel(int iId, float fX, float fY, float fWidth, float fHeight);
	std::shared_ptr<LuaUIControl> GetControl(int iId) const;
	bool CheckHover() const;
	bool CheckHover(float fX, float fY, float fWidth, float fHeight) const;
	bool IsMouseInDragArea() const;
	void SetDragArea(float fX, float fY, float fWidth, float fHeight);
	void SetScroll(float fTop, float fBottom);
	void SetScrollbar(bool bEnabled, float fWidth);
	void SetScrollbarMargin(float fRight, float fTop, float fBottom);
	float GetContentWidth() const;
	float GetScrollMax() const;
	void ClampScroll();
	bool GetScrollbarLayout(LUA_WINDOW_SCROLLBAR_LAYOUT* lpLayout) const;
	bool IsScrollbarVisible() const;
	bool IsScrollbarInteractive() const;
	bool ScrollbarMouseEvent(UINT uMsg);
	bool InvokeUpdate();
	void InvokeRender();

	// Local SDK reference setters for the original binding's5C/60/64/68.
	// Superseded self references remain registered until window close.
	void SetRenderRef(int iRef);
	void SetUpdateRef(int iRef);
	void SetSelfRef(int iRef);
	void SetAttachRef(int iRef);

	int m_iId;
	bool m_bDisposed;
	bool m_bRendering;
	bool m_bOpening;
	bool m_bOpenSession;	// Accepted server open; close26 when Update observes hidden.
	DWORD m_dwOpenParam;
	int m_iDimPercent;	// Modal full-screen black alpha, percent, default0.
	bool m_bDimClickThrough;
	int m_iCallbackErrors;	// Shared render/update consecutive failures;3 hides window.
	int m_iWheel;	// WM_MOUSEWHEEL whole120-unit steps for this window.

	float m_fDragAreaX;
	float m_fDragAreaY;
	float m_fDragAreaWidth;
	float m_fDragAreaHeight;
	bool m_bDragArea;

	bool m_bScroll;
	float m_fScrollOffset;
	float m_fContentHeight;
	float m_fScrollTop;
	float m_fScrollBottom;
	float m_fWheelStep;	// Unscaled units, native default22.
	bool m_bScrollbar;
	float m_fScrollbarWidth;	// Native default12.
	float m_fScrollbarMargin;	// Right-side gap, native default6.
	float m_fScrollbarTop;
	float m_fScrollbarBottom;
	bool m_bScrollbarAutoHide;
	bool m_bScrollbarAlwaysVisible;
	bool m_bContentClipRight;	// Reserve scrollbar width+margin+2 from content width.
	bool m_bThumbDragging;
	float m_fThumbDragMouseY;
	float m_fThumbDragOffset;
	int m_iScrollbarHover;	// eLuaWindowScrollArrow.
	int m_iScrollbarPressed;
	ULONGLONG m_ullScrollbarRepeat;	// ms;350 initial delay,55 repeats.
	float m_fScrollbarAlpha;	//0..1; native fade8per second, frame step capped0.1s.
	ULONGLONG m_ullScrollbarTime;

private:
	friend class LuaUIControl;
	friend class LuaUITextInput;
	friend class LuaUIScrollPanel;
	friend class LuaUIModelView;
	friend class CLuaUIManager;

	void TrackLuaControl(const std::shared_ptr<LuaUIControl>& Control);
	void ReplaceRef(int* lpRef, int iRef);
	void ClearInputFocus(LuaUITextInput* lpExcept, bool bNotifyIME = true);
	bool Invoke(int iRef, int iSelfRef, bool bBooleanResult);
	void DrawScrollbar();
	void UpdateScrollbar();
	void SendOpenRequest();
	void SendCloseRequest();
	static DWORD ScaleAlpha(DWORD dwColor, float fAlpha);

	CLuaUIManager* m_lpUIManager;	// SDK parent owner for exclusive input focus; not native layout.
	lua_State* m_lpLua;
	int m_iRenderRef;
	int m_iUpdateRef;
	int m_iSelfRef;
	int m_iAttachRef;
	std::vector<int> m_SupersededSelfRefs;
	std::vector<std::shared_ptr<LuaUIControl>> m_Controls;
	std::vector<std::weak_ptr<LuaUIControl>> m_PublishedControls;
};

#endif
