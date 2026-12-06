#ifndef LUAUIMODELVIEW_H
#define LUAUIMODELVIEW_H

#include "LuaUIControl.h"

// RTTI IGC_dump.dll LuaUIModelView10EE8D34, vtable10E899C4, ctor10D67BD0.
// Slot is owned by CModelView; the control releases it on cleanup/destruction.
class LuaUIModelView : public LuaUIControl
{
public:
	LuaUIModelView(LuaUIWindow* lpParent, int iId, float fX, float fY, float fWidth, float fHeight);
	~LuaUIModelView();
	void Render(float fParentX, float fParentY, float fScale);
	bool UpdateMouseEvent(UINT uMsg, float fParentX, float fParentY, float fScale);
	void Update();
	void ReleaseLuaRefs(LuaUIReleaseMode Mode) override;
	bool IsReady() const;

	float m_fAngle;	// Degrees, fmod360 after updating.
	float m_fSpin;	// Degrees per second, elapsed capped0.25s.
	float m_fZoom;	// Divisor of the calculated field of view, minimum0.05.
	bool m_bDrag;
	bool m_bDragging;
	int m_iSlot;	// -1 or0..3.
	int m_iMonster;	// Requested main monster type, -1 initially.
	int m_iLoadedMonster;
	int m_iLoadedWorld;
	float m_fDragMouseX;
	ULONGLONG m_ullUpdateTime;
};

#endif
