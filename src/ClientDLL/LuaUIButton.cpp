#include "stdafx.h"
#include "LuaUIButton.h"
#include "UIRender.h"
#include "FontRenderer.h"
#include <algorithm>

// S22 IGC_dump.dll sub_10D566E0: four unset images, callback and text defaults.
LuaUIButton::LuaUIButton(LuaUIWindow* lpParent, int iId, float fX, float fY, float fWidth, float fHeight) : LuaUIControl(lpParent, iId, fX, fY, fWidth, fHeight)
{
	this->m_iClickRef = LUA_NOREF;

	for (int i = 0; i < MAX_LUA_BUTTON_IMAGES; i++)
	{
		this->m_Images[i].iSlot = -1;
		this->m_Images[i].fU = 0.0f;
		this->m_Images[i].fV = 0.0f;
		this->m_Images[i].fWidth = 0.0f;
		this->m_Images[i].fHeight = 0.0f;
		this->m_Images[i].bSet = false;
	}

	this->m_dwTextColor = 0xFFFFFFFF;
	this->m_dwFaceColor = 0;
	this->m_fFontSize = 0.0f;
}

// S22 IGC_dump.dll sub_10D57930: click requires down and up inside.
bool LuaUIButton::UpdateMouseEvent(UINT uMsg, float fParentX, float fParentY, float fScale)
{
	bool bHover = this->CheckHover(fParentX, fParentY, fScale);
	this->m_bHover = bHover;

	switch (uMsg)
	{
		case WM_LBUTTONDOWN:
		{
			this->m_iState = bHover ? LUA_BUTTON_PRESSED : LUA_BUTTON_NORMAL;
			return bHover;
		}

		case WM_LBUTTONUP:
		{
			if (this->m_iState == LUA_BUTTON_PRESSED)
			{
				this->m_iState = bHover ? LUA_BUTTON_HOVER : LUA_BUTTON_NORMAL;

				if (bHover)
				{
					this->Invoke(this->m_iClickRef);
				}

				return bHover;
			}

			break;
		}

		case WM_MOUSEMOVE:
		{
			if (this->m_iState != LUA_BUTTON_PRESSED)
			{
				this->m_iState = bHover ? LUA_BUTTON_HOVER : LUA_BUTTON_NORMAL;
			}

			break;
		}
	}

	return false;
}

// S22 IGC_dump.dll sub_10D58940: held buttons retain pressed until release.
void LuaUIButton::UpdateLayout(float fParentX, float fParentY, float fScale)
{
	if (this->m_iState != LUA_BUTTON_PRESSED)
	{
		this->m_bHover = this->CheckHover(fParentX, fParentY, fScale);
		this->m_iState = this->m_bHover ? LUA_BUTTON_HOVER : LUA_BUTTON_NORMAL;
	}
}

// S22 IGC_dump.dll sub_10D57B10: base refs, then the click callback30.
void LuaUIButton::ReleaseLuaRefs(LuaUIReleaseMode Mode)
{
	if (this->m_lpLua == NULL)
	{
		return;
	}

	this->ReplaceRef(&this->m_iRenderRef, LUA_NOREF);
	this->ReplaceRef(&this->m_iSelfRef, LUA_NOREF);
	this->ReplaceRef(&this->m_iClickRef, LUA_NOREF);
	if (Mode == LuaUIReleaseMode::Retire)
	{
		this->m_bRetired = true;
	}
	else
	{
		this->m_lpLua = NULL;
		this->m_lpParent = NULL;
	}
}

// Local assignment for native click property, sub_10D5AD10.
void LuaUIButton::SetClickRef(int iRef)
{
	this->ReplaceRef(&this->m_iClickRef, iRef);
}

// S22 IGC_dump.dll sub_10D58750: reject state outside unsigned0..3.
void LuaUIButton::SetImage(int iState, int iSlot, float fU, float fV, float fWidth, float fHeight)
{
	if (static_cast<unsigned int>(iState) >= MAX_LUA_BUTTON_IMAGES)
	{
		return;
	}

	LUA_BUTTON_IMAGE* lpImage = &this->m_Images[iState];

	lpImage->iSlot = iSlot;
	lpImage->fU = fU;
	lpImage->fV = fV;
	lpImage->fWidth = fWidth;
	lpImage->fHeight = fHeight;
	lpImage->bSet = true;
}

// S22 IGC_dump.dll sub_10D587F0.
void LuaUIButton::SetText(const std::string& strText, DWORD dwColor, float fSize)
{
	this->m_strText = strText;
	this->m_dwTextColor = dwColor;
	this->m_fFontSize = fSize;
}

// S22 IGC_dump.dll sub_10D57BB0: custom render, state image/default face,
// then centered text. An assigned but unloaded image suppresses fallback fill.
void LuaUIButton::Render(float fParentX, float fParentY, float fScale)
{
	float fX = fParentX + this->m_fX * fScale;
	float fY = fParentY + this->m_fY * fScale;

	if (this->m_iRenderRef != LUA_NOREF && this->m_iRenderRef != LUA_REFNIL && this->m_lpParent != NULL)
	{
		this->Invoke(this->m_iRenderRef);
		return;
	}

	LUA_BUTTON_IMAGE* lpImage = this->m_Images[this->m_iState].bSet ? &this->m_Images[this->m_iState] : &this->m_Images[LUA_BUTTON_NORMAL];

	if (lpImage->bSet)
	{
		if (CUIRender::HasLuaImage(lpImage->iSlot))
		{
			CUIRender::RenderImage(LUA_UI_FIRST_BITMAP + lpImage->iSlot, fX, fY, this->m_fWidth, this->m_fHeight, lpImage->fU, lpImage->fV, lpImage->fWidth, lpImage->fHeight, fScale);
		}
	}
	else
	{
		DWORD dwColor = (this->m_iState == LUA_BUTTON_PRESSED) ? 0x2A2A55FF : (this->m_iState == LUA_BUTTON_HOVER) ? 0x4A4A88FF : 0x33336AFF;

		if (this->m_dwFaceColor != 0)
		{
			int iShade = (this->m_iState == LUA_BUTTON_HOVER) ? 34 : (this->m_iState == LUA_BUTTON_PRESSED) ? -26 : 0;
			int iRed = (std::max)(0, (std::min)(255, static_cast<int>((this->m_dwFaceColor >> 24) & 0xFF) + iShade));
			int iGreen = (std::max)(0, (std::min)(255, static_cast<int>((this->m_dwFaceColor >> 16) & 0xFF) + iShade));
			int iBlue = (std::max)(0, (std::min)(255, static_cast<int>((this->m_dwFaceColor >> 8) & 0xFF) + iShade));

			dwColor = (static_cast<DWORD>(iRed) << 24) | (static_cast<DWORD>(iGreen) << 16) | (static_cast<DWORD>(iBlue) << 8) | (this->m_dwFaceColor & 0xFF);
		}

		CUIRender::RenderColorQuad(fX, fY, this->m_fWidth, this->m_fHeight, dwColor, fScale);
	}

	if (this->m_strText.empty() == false)
	{
		LUA_CONTROL_TEXT_LAYOUT Layout = this->GetTextLayout(fX, fY, this->m_fWidth, this->m_fHeight, fScale);
		LUA_CONTROL_TEXT_COLOR Color = this->GetTextColor(this->m_dwTextColor);

		gFontRenderer.RenderText(this->m_strText, Layout.fX, Layout.fY, Layout.fWidth, Layout.fHeight, this->GetFontScale(this->m_fFontSize), Color.fRed, Color.fGreen, Color.fBlue, Color.fAlpha, FONT_ALIGN_CENTER, false);
	}
}
