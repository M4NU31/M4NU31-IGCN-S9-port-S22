#ifndef LUAUILABEL_H
#define LUAUILABEL_H

#include "LuaUIControl.h"
#include <string>

// S22 IGC_dump.dll RTTI LuaUILabel10EE0F1C, vtable10E887A0.
class LuaUILabel : public LuaUIControl
{
public:
	LuaUILabel(LuaUIWindow* lpParent, int iId, float fX, float fY, float fWidth, float fHeight);
	void Render(float fParentX, float fParentY, float fScale);

	DWORD m_dwColor;	//0xRRGGBBAA; white by default.
	int m_iAlign;	// eLuaControlAlign; native default4(center).
	float m_fFontSize;	//0 uses the base font size.
	std::string m_strText;	// Bytes retained, including native UTF-8 font path.
	bool m_bSlide;	// Native default true; scroll text only while hovered.
	bool m_bBold;
	float m_fSlideOffset;	// Passed by reference to the existing font renderer.
	ULONGLONG m_ullSlideTime;	// Last hovered-render tick, ms.
};

#endif
