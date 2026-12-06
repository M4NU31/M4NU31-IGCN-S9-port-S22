#ifndef LUAUICONTROL_H
#define LUAUICONTROL_H

#include "MuLua.h"

class LuaUIWindow;

enum class LuaUIReleaseMode
{
	Retire,
	Close,
};

// The native UI uses 0/2/3 for normal/hover/pressed. Image entry1 exists but
// its meaning is not identified; no invented disabled state is assigned to it.
enum eLuaButtonState
{
	LUA_BUTTON_NORMAL = 0,
	LUA_BUTTON_HOVER = 2,
	LUA_BUTTON_PRESSED = 3,
};

enum eLuaControlAlign
{
	LUA_ALIGN_LEFT = 1,
	LUA_ALIGN_RIGHT = 2,
	LUA_ALIGN_CENTER = 4,
};

// Native10D574E0: x/y in640x480, bottom anchor; sizes in physical pixels.
struct LUA_CONTROL_TEXT_LAYOUT
{
	float fX;
	float fY;
	float fWidth;
	float fHeight;
};

// Native10D57A60: R/G/B in0..255, alpha in0..1, packed input0xRRGGBBAA.
struct LUA_CONTROL_TEXT_COLOR
{
	float fRed;
	float fGreen;
	float fBlue;
	float fAlpha;
};

// IGC_dump.dll RTTI LuaUIControl10EE0EA4, vtable10E88758, ctor10D567B0.
// Abstract Render with the original default input/update/layout methods. Local
// SDK layout, never overlaid on the DLL. Owner releases refs before VM close.
class LuaUIControl
{
public:
	LuaUIControl(LuaUIWindow* lpParent, int iId, float fX, float fY, float fWidth, float fHeight);
	virtual ~LuaUIControl();

	virtual void Render(float fParentX, float fParentY, float fScale) = 0;
	virtual bool UpdateMouseEvent(UINT uMsg, float fParentX, float fParentY, float fScale);
	virtual bool UpdateKeyEvent(UINT uMsg, WPARAM wParam, LPARAM lParam);
	virtual void Update();
	virtual void UpdateLayout(float fParentX, float fParentY, float fScale);
	virtual bool IsInputActive();
	virtual void ReleaseLuaRefs(LuaUIReleaseMode Mode);
	bool CheckHover(float fParentX, float fParentY, float fScale) const;
	void SetRenderRef(int iRef);
	void SetSelfRef(int iRef);

	int m_iId;	// Exact control ID, compared by window lookup/removal.
	float m_fX;	// Relative to parent, in unscaled UI units.
	float m_fY;
	float m_fWidth;
	float m_fHeight;
	bool m_bVisible;	// Window render/update/event traversal filter.
	int m_iState;	// eLuaButtonState, used by buttons.
	bool m_bHover;	// Last layout/mouse hit result for buttons.
	LuaUIWindow* m_lpParent;	// Root callback owner, cleared at window close.
	int m_iRenderRef;	// Native28: optional control renderer.
	int m_iSelfRef;	// Native2C: userdata passed to render/click callbacks.

protected:
	friend class CLuaUIManager;
	friend class LuaUIScrollPanel;
	friend class LuaUIWindow;

	void ReplaceRef(int* lpRef, int iRef);
	void Invoke(int iRef);
	static LUA_CONTROL_TEXT_LAYOUT GetTextLayout(float fX, float fY, float fWidth, float fHeight, float fScale);
	static LUA_CONTROL_TEXT_COLOR GetTextColor(DWORD dwColor);
	static float GetFontScale(float fSize);

	lua_State* m_lpLua;
	bool m_bRetired = false;
};

#endif
