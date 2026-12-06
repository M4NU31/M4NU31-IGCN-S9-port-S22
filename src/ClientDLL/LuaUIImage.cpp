#include "stdafx.h"
#include "LuaUIImage.h"
#include "UIRender.h"

// S22 IGC_dump.dll sub_10D56820.
LuaUIImage::LuaUIImage(LuaUIWindow* lpParent, int iId, float fX, float fY, float fWidth, float fHeight) : LuaUIControl(lpParent, iId, fX, fY, fWidth, fHeight)
{
	this->m_iSlot = -1;
	this->m_fU = 0.0f;
	this->m_fV = 0.0f;
	this->m_fImageWidth = 0.0f;
	this->m_fImageHeight = 0.0f;
}

// S22 IGC_dump.dll sub_10D587B0.
void LuaUIImage::SetImage(int iSlot, float fU, float fV, float fWidth, float fHeight)
{
	this->m_iSlot = iSlot;
	this->m_fU = fU;
	this->m_fV = fV;
	this->m_fImageWidth = fWidth;
	this->m_fImageHeight = fHeight;
}

// S22 IGC_dump.dll sub_10D57E90: unloaded/unset slots draw nothing.
void LuaUIImage::Render(float fParentX, float fParentY, float fScale)
{
	if (this->m_iSlot < 0 || CUIRender::HasLuaImage(this->m_iSlot) == false)
	{
		return;
	}

	CUIRender::RenderImage(LUA_UI_FIRST_BITMAP + this->m_iSlot, fParentX + this->m_fX * fScale, fParentY + this->m_fY * fScale, this->m_fWidth, this->m_fHeight, this->m_fU, this->m_fV, this->m_fImageWidth, this->m_fImageHeight, fScale);
}
