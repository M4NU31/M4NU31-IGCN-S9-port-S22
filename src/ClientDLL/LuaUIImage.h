#ifndef LUAUIIMAGE_H
#define LUAUIIMAGE_H

#include "LuaUIControl.h"

// S22 IGC_dump.dll RTTI LuaUIImage10EE8D18, vtable10E887C4.
class LuaUIImage : public LuaUIControl
{
public:
	LuaUIImage(LuaUIWindow* lpParent, int iId, float fX, float fY, float fWidth, float fHeight);
	void Render(float fParentX, float fParentY, float fScale);
	void SetImage(int iSlot, float fU, float fV, float fWidth, float fHeight);

	int m_iSlot;	// UI image slot0..2999, default-1 (unset).
	float m_fU;	// Source rectangle in pixels.
	float m_fV;
	float m_fImageWidth;
	float m_fImageHeight;
};

#endif
