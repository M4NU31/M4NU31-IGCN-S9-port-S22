#ifndef LUAUIBUTTON_H
#define LUAUIBUTTON_H

#include "LuaUIControl.h"
#include <string>

enum eLuaButtonLimit
{
	MAX_LUA_BUTTON_IMAGES = 4,
};

// Native24-byte image entry10D56740/10D58750. UV/source sizes in pixels;
// slot0..2999 is resolved by the UI texture table, not a main bitmap ID.
struct LUA_BUTTON_IMAGE
{
	int iSlot;
	float fU;
	float fV;
	float fWidth;
	float fHeight;
	bool bSet;
};

// S22 IGC_dump.dll RTTI LuaUIButton10EE0EE0, vtable10E8877C.
class LuaUIButton : public LuaUIControl
{
public:
	LuaUIButton(LuaUIWindow* lpParent, int iId, float fX, float fY, float fWidth, float fHeight);
	void Render(float fParentX, float fParentY, float fScale);
	bool UpdateMouseEvent(UINT uMsg, float fParentX, float fParentY, float fScale);
	void UpdateLayout(float fParentX, float fParentY, float fScale);
	void ReleaseLuaRefs(LuaUIReleaseMode Mode) override;
	void SetClickRef(int iRef);
	void SetImage(int iState, int iSlot, float fU, float fV, float fWidth, float fHeight);
	void SetText(const std::string& strText, DWORD dwColor, float fSize);

	int m_iClickRef;	// Native30; receives the same userdata2C as render.
	LUA_BUTTON_IMAGE m_Images[MAX_LUA_BUTTON_IMAGES];
	std::string m_strText;
	DWORD m_dwTextColor;	//0xRRGGBBAA, native default white.
	DWORD m_dwFaceColor;	//0 uses the native three state colors.
	float m_fFontSize;	//0 uses the base font size.
};

#endif
