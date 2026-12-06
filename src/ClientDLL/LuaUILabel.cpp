#include "stdafx.h"
#include "LuaUILabel.h"
#include "FontRenderer.h"
#include <algorithm>

// S22 IGC_dump.dll sub_10D568A0.
LuaUILabel::LuaUILabel(LuaUIWindow* lpParent, int iId, float fX, float fY, float fWidth, float fHeight) : LuaUIControl(lpParent, iId, fX, fY, fWidth, fHeight)
{
	this->m_dwColor = 0xFFFFFFFF;
	this->m_iAlign = LUA_ALIGN_CENTER;
	this->m_fFontSize = 0.0f;
	this->m_bSlide = true;
	this->m_bBold = false;
	this->m_fSlideOffset = 0.0f;
	this->m_ullSlideTime = 0;
}

// S22 IGC_dump.dll sub_10D57F10: hover scrolling, native alignment mapping,
// fixed bottom-anchored text otherwise. Elapsed scroll frame is capped0.1s.
void LuaUILabel::Render(float fParentX, float fParentY, float fScale)
{
	if (this->m_strText.empty())
	{
		return;
	}

	LUA_CONTROL_TEXT_LAYOUT Layout = this->GetTextLayout(fParentX + this->m_fX * fScale, fParentY + this->m_fY * fScale, this->m_fWidth, this->m_fHeight, fScale);
	LUA_CONTROL_TEXT_COLOR Color = this->GetTextColor(this->m_dwColor);
	int iAlign = (this->m_iAlign == LUA_ALIGN_CENTER) ? FONT_ALIGN_CENTER : (this->m_iAlign == LUA_ALIGN_RIGHT) ? FONT_ALIGN_RIGHT : FONT_ALIGN_LEFT;

	if (this->m_bSlide && this->CheckHover(fParentX, fParentY, fScale))
	{
		ULONGLONG ullNow = GetTickCount64();
		float fElapsed = (this->m_ullSlideTime != 0) ? static_cast<float>(ullNow - this->m_ullSlideTime) / 1000.0f : 0.0f;

		this->m_ullSlideTime = ullNow;

		gFontRenderer.RenderTextScroll(this->m_strText, Layout.fX, Layout.fY, Layout.fWidth, Layout.fHeight, this->GetFontScale(this->m_fFontSize), Color.fRed, Color.fGreen, Color.fBlue, Color.fAlpha, iAlign, (std::min)(0.1f, fElapsed), &this->m_fSlideOffset, false, this->m_bBold);
		return;
	}

	this->m_ullSlideTime = 0;
	this->m_fSlideOffset = 0.0f;

	gFontRenderer.RenderText(this->m_strText, Layout.fX, Layout.fY, Layout.fWidth, Layout.fHeight, this->GetFontScale(this->m_fFontSize), Color.fRed, Color.fGreen, Color.fBlue, Color.fAlpha, iAlign, this->m_bBold);
}
