#include "stdafx.h"
#include "LuaUIScrollPanel.h"
#include "LuaUIButton.h"
#include "LuaUIImage.h"
#include "LuaUILabel.h"
#include "LuaUITextInput.h"
#include "LuaManager.h"
#include "CharacterInfo.h"
#include "UIRender.h"
#include "UIItemRender.h"
#include "FontRenderer.h"
#include <algorithm>
#include <cstring>

// S22 IGC_dump.dll sub_10D663B0: native panel and embedded scrollbar defaults.
LuaUIScrollPanel::LuaUIScrollPanel(LuaUIWindow* lpParent, int iId, float fX, float fY, float fWidth, float fHeight) : LuaUIControl(lpParent, iId, fX, fY, fWidth, fHeight)
{
	this->m_bScrollbar = false;
	this->m_fScrollbarWidth = 12.0f;
	this->m_fScrollbarMargin = 6.0f;
	this->m_fScrollbarTop = 0.0f;
	this->m_fScrollbarBottom = 0.0f;
	this->m_bScrollbarAutoHide = false;
	this->m_bContentClipRight = true;
	this->m_bScrollbarAlwaysVisible = false;
	this->m_fWheelStep = 22.0f;

	for (int i = 0; i < MAX_LUA_PANEL_SCROLL_IMAGES; i++)
	{
		this->m_ScrollImages[i] = { -1, 0.0f, 0.0f, 0.0f, 0.0f };
	}

	this->m_dwTrackColor = 0x00000099;
	this->m_dwArrowColor = 0x4A2A1AFF;
	this->m_dwArrowPressedColor = 0x7A4A2AFF;
	this->m_dwThumbColor = 0xC85A2AE0;
	this->m_dwThumbDragColor = 0xE07038FF;
	this->m_dwGlyphColor = 0xE0A060FF;
	this->m_dwGlyphPressedColor = 0xFFD8A0FF;
	this->m_fScrollOffset = 0.0f;
	this->m_fContentHeight = 0.0f;
	this->m_iScrollbarHover = LUA_WINDOW_SCROLL_NONE;
	this->m_iScrollbarPressed = LUA_WINDOW_SCROLL_NONE;
	this->m_ullScrollbarRepeat = 0;
	this->m_bThumbDragging = false;
	this->m_fThumbDragMouseY = 0.0f;
	this->m_fThumbDragOffset = 0.0f;
	this->m_fScrollbarAlpha = 0.0f;
	this->m_ullScrollbarTime = 0;
	this->m_dwBackColor = 0;
	this->m_iAttachRef = LUA_NOREF;
	this->m_bRendering = false;
	this->m_fRenderX = 0.0f;
	this->m_fRenderY = 0.0f;
	this->m_fRenderScale = 1.0f;
}

// S22 IGC_dump.dll sub_10D66F00..10D66FF0: local ID lookup.
std::shared_ptr<LuaUIControl> LuaUIScrollPanel::GetControl(int iId) const
{
	for (size_t i = 0; i < this->m_Controls.size(); i++)
	{
		if (this->m_Controls[i]->m_iId == iId)
		{
			return this->m_Controls[i];
		}
	}

	return std::shared_ptr<LuaUIControl>();
}

// S22 IGC_dump.dll sub_10D67350: release refs recursively before VM close.
void LuaUIScrollPanel::ReleaseLuaRefs(LuaUIReleaseMode Mode)
{
	if (this->m_lpLua != NULL)
	{
		this->ReplaceRef(&this->m_iRenderRef, LUA_NOREF);
		this->ReplaceRef(&this->m_iSelfRef, LUA_NOREF);
	}

	this->ReplaceRef(&this->m_iAttachRef, LUA_NOREF);
	if (Mode == LuaUIReleaseMode::Retire)
	{
		this->m_bRetired = true;
	}
	else
	{
		this->m_lpLua = NULL;
		this->m_lpParent = NULL;
	}
	std::vector<std::shared_ptr<LuaUIControl>> Controls = this->m_Controls;

	for (size_t i = 0; i < Controls.size(); i++)
	{
		Controls[i]->ReleaseLuaRefs(Mode);
	}
}

// S22 IGC_dump.dll sub_10D5FCE0: arbitrary attached Lua value.
void LuaUIScrollPanel::SetAttachRef(int iRef)
{
	this->ReplaceRef(&this->m_iAttachRef, iRef);
}

// Local extension of the verified exclusive-focus correction to nested panels.
// Native input callbacks still belong to their root window (sub_10D66792).
void LuaUIScrollPanel::ClearInputFocus(LuaUITextInput* lpExcept, bool bNotifyIME)
{
	std::vector<std::shared_ptr<LuaUIControl>> Controls = this->m_Controls;

	for (size_t i = 0; i < Controls.size(); i++)
	{
		LuaUITextInput* lpInput = dynamic_cast<LuaUITextInput*>(Controls[i].get());
		LuaUIScrollPanel* lpPanel = dynamic_cast<LuaUIScrollPanel*>(Controls[i].get());

		if (lpInput != NULL && lpInput != lpExcept)
		{
			if (bNotifyIME)
			{
				lpInput->SetFocus(false);
			}
			else
			{
				lpInput->m_bFocus = false;
				lpInput->m_iImeChars = 0;
				lpInput->m_byLeadByte = 0;
				lpInput->m_wHighSurrogate = 0;
			}
		}

		if (lpPanel != NULL)
		{
			lpPanel->ClearInputFocus(lpExcept, bNotifyIME);
		}
	}
}

// S22 IGC_dump.dll sub_10D67040: active descendants, including hidden ones.
bool LuaUIScrollPanel::IsInputActive()
{
	std::vector<std::shared_ptr<LuaUIControl>> Controls = this->m_Controls;

	for (size_t i = 0; i < Controls.size(); i++)
	{
		if (Controls[i]->IsInputActive())
		{
			return true;
		}
	}

	return false;
}

// S22 IGC_dump.dll sub_10D67070: forward keyboard order, first consumer wins.
bool LuaUIScrollPanel::UpdateKeyEvent(UINT uMsg, WPARAM wParam, LPARAM lParam)
{
	std::vector<std::shared_ptr<LuaUIControl>> Controls = this->m_Controls;

	for (size_t i = 0; i < Controls.size(); i++)
	{
		if (Controls[i]->m_bVisible && Controls[i]->UpdateKeyEvent(uMsg, wParam, lParam))
		{
			return true;
		}
	}

	return false;
}

// S22 IGC_dump.dll sub_10D670D0: reverse DOWN inside, forward MOVE/UP.
// Current-slot traversal keeps the active child owner alive through callbacks.
bool LuaUIScrollPanel::UpdateMouseEvent(UINT uMsg, float fParentX, float fParentY, float fScale)
{
	const float fOriginX = fParentX + this->m_fX * fScale;
	const float fOriginY = fParentY + this->m_fY * fScale;
	bool bHover = this->CheckHover(fParentX, fParentY, fScale);

	if (this->ScrollbarMouseEvent(uMsg, bHover, fOriginX, fOriginY, fScale))
	{
		return true;
	}

	const size_t iControlCount = this->m_Controls.size();
	float fChildY = fOriginY - this->m_fScrollOffset * fScale;
	bool bUsed = false;

	if (uMsg == WM_LBUTTONDOWN)
	{
		if (bHover == false)
		{
			return false;
		}

		for (size_t i = iControlCount; i > 0; i--)
		{
			if (i > this->m_Controls.size())
			{
				continue;
			}

			const std::shared_ptr<LuaUIControl> Control = this->m_Controls[i - 1];
			if (Control->m_bVisible && Control->UpdateMouseEvent(uMsg, fOriginX, fChildY, fScale))
			{
				break;
			}
		}

		return true;
	}

	if (uMsg == WM_MOUSEMOVE || uMsg == WM_LBUTTONUP)
	{
		for (size_t i = 0; i < iControlCount && i < this->m_Controls.size(); i++)
		{
			const std::shared_ptr<LuaUIControl> Control = this->m_Controls[i];
			if (Control->m_bVisible)
			{
				bool bChildUsed = Control->UpdateMouseEvent(uMsg, fOriginX, fChildY, fScale);

				bUsed = bChildUsed || bUsed;
			}
		}
	}

	return uMsg == WM_LBUTTONUP && bUsed;
}

// S22 IGC_dump.dll sub_10D67A40: children first, then panel wheel/drag/repeat.
void LuaUIScrollPanel::UpdateLayout(float fParentX, float fParentY, float fScale)
{
	this->m_fRenderX = fParentX + this->m_fX * fScale;
	this->m_fRenderY = fParentY + this->m_fY * fScale;
	this->m_fRenderScale = fScale;
	std::vector<std::shared_ptr<LuaUIControl>> Controls = this->m_Controls;
	float fChildY = this->m_fRenderY - this->m_fScrollOffset * fScale;

	for (size_t i = 0; i < Controls.size(); i++)
	{
		Controls[i]->Update();
		Controls[i]->UpdateLayout(this->m_fRenderX, fChildY, fScale);
	}

	bool bHover = this->CheckHover(fParentX, fParentY, fScale);
	int iWheel = gLuaManager.GetInputWheel();

	if (this->UpdateScrollbar(bHover, iWheel))
	{
		gLuaManager.ConsumeInputWheel();
	}
}

// S22 IGC_dump.dll sub_10D673C0 +10D65520/10D65690: intersect, restore clip.
void LuaUIScrollPanel::Render(float fParentX, float fParentY, float fScale)
{
	const float fOriginX = fParentX + this->m_fX * fScale;
	const float fOriginY = fParentY + this->m_fY * fScale;
	this->m_fRenderX = fOriginX;
	this->m_fRenderY = fOriginY;
	this->m_fRenderScale = fScale;
	this->m_bRendering = true;
	if ((this->m_dwBackColor & 0xFF) != 0)
	{
		CUIRender::RenderColorQuad(fOriginX, fOriginY, this->m_fWidth, this->m_fHeight, this->m_dwBackColor, fScale);
	}
	this->Invoke(this->m_iRenderRef);

	const float fClipRight = fOriginX + this->GetContentWidth() * fScale;
	const float fClipBottom = fOriginY + this->m_fHeight * fScale;
	GLint iClip[4]{};
	GLboolean bClipped = glIsEnabled(GL_SCISSOR_TEST);
	glGetIntegerv(GL_SCISSOR_BOX, iClip);

	// Match the clip helper's masked float conversion and 32-bit edge arithmetic.
	auto ToClipCoordinate = [](float fValue)
	{
		return fValue >= -2147483648.0f && fValue < 2147483648.0f ? static_cast<int>(fValue) : (-2147483647 - 1);
	};
	auto ClipCoordinateFromBits = [](DWORD dwBits)
	{
		int iValue;
		std::memcpy(&iValue, &dwBits, sizeof(iValue));
		return iValue;
	};

	int iLeft = ToClipCoordinate(CUIRender::ToScreenX(fOriginX));
	int iRight = ToClipCoordinate(CUIRender::ToScreenX(fClipRight));
	int iTop = ToClipCoordinate(CUIRender::ToScreenY(fOriginY));
	int iBottom = ToClipCoordinate(CUIRender::ToScreenY(fClipBottom));
	const DWORD dwWindowHeight = static_cast<DWORD>(*(int*)MAIN_WINDOW_HEIGHT);
	int iClipY = ClipCoordinateFromBits(dwWindowHeight - static_cast<DWORD>(iBottom));
	int iClipTop = ClipCoordinateFromBits(dwWindowHeight - static_cast<DWORD>(iTop));

	if (bClipped)
	{
		iLeft = (std::max)(iLeft, iClip[0]);
		iRight = (std::min)(iRight, ClipCoordinateFromBits(static_cast<DWORD>(iClip[0]) + static_cast<DWORD>(iClip[2])));
		iClipY = (std::max)(iClipY, iClip[1]);
		iClipTop = (std::min)(iClipTop, ClipCoordinateFromBits(static_cast<DWORD>(iClip[1]) + static_cast<DWORD>(iClip[3])));
	}

	const int iClipWidth = ClipCoordinateFromBits(static_cast<DWORD>(iRight) - static_cast<DWORD>(iLeft));
	const int iClipHeight = ClipCoordinateFromBits(static_cast<DWORD>(iClipTop) - static_cast<DWORD>(iClipY));
	glEnable(GL_SCISSOR_TEST);
	glScissor(iLeft, iClipY, (std::max)(0, iClipWidth), (std::max)(0, iClipHeight));
	const size_t iControlCount = this->m_Controls.size();
	const float fScrollDistance = this->m_fScrollOffset * fScale;

	// Keep the initial limit, but take each current owner before its callback.
	for (size_t i = 0; i < iControlCount && i < this->m_Controls.size(); i++)
	{
		const std::shared_ptr<LuaUIControl> Control = this->m_Controls[i];
		if (Control->m_bVisible)
		{
			Control->Render(fOriginX, fOriginY - fScrollDistance, fScale);
		}
	}

	if (bClipped)
	{
		glScissor(iClip[0], iClip[1], iClip[2], iClip[3]);
	}
	else
	{
		glDisable(GL_SCISSOR_TEST);
	}

	this->DrawScrollbar(fOriginX, fOriginY, fScale);
	this->m_bRendering = false;
}

// S22 IGC_dump.dll sub_10D67600: local panel rectangle, render callback only.
void LuaUIScrollPanel::RenderColor(float fX, float fY, float fWidth, float fHeight, DWORD dwColor)
{
	if (this->m_bRendering)
	{
		CUIRender::RenderColorQuad(this->m_fRenderX + fX * this->m_fRenderScale, this->m_fRenderY + fY * this->m_fRenderScale, fWidth, fHeight, dwColor, this->m_fRenderScale);
	}
}

// S22 IGC_dump.dll sub_10D67870: text keeps the panel origin, not scroll offset.
void LuaUIScrollPanel::RenderText(const char* lpszText, float fX, float fY, float fWidth, float fHeight, int iAlign, DWORD dwColor, float fFontSize)
{
	if (this->m_bRendering == false)
	{
		return;
	}

	LUA_CONTROL_TEXT_LAYOUT Layout = this->GetTextLayout(this->m_fRenderX + fX * this->m_fRenderScale, this->m_fRenderY + fY * this->m_fRenderScale, fWidth, fHeight, this->m_fRenderScale);
	LUA_CONTROL_TEXT_COLOR Color = this->GetTextColor(dwColor);
	int iFontAlign = (iAlign == LUA_ALIGN_CENTER) ? FONT_ALIGN_CENTER : ((iAlign == LUA_ALIGN_RIGHT) ? FONT_ALIGN_RIGHT : FONT_ALIGN_LEFT);

	gFontRenderer.RenderText(lpszText, Layout.fX, Layout.fY, Layout.fWidth, Layout.fHeight, this->GetFontScale(fFontSize), Color.fRed, Color.fGreen, Color.fBlue, Color.fAlpha, iFontAlign, false);
}

// S22 IGC_dump.dll sub_10D67720; full-image overload10D67670 uses texture size.
void LuaUIScrollPanel::RenderImage(int iSlot, float fX, float fY, float fWidth, float fHeight, float fU, float fV, float fUWidth, float fVHeight, DWORD dwColor, DWORD dwFlags)
{
	if (this->m_bRendering && CUIRender::HasLuaImage(iSlot))
	{
		CUIRender::RenderImageColored(LUA_UI_FIRST_BITMAP + iSlot, this->m_fRenderX + fX * this->m_fRenderScale, this->m_fRenderY + fY * this->m_fRenderScale, fWidth, fHeight, fU, fV, fUWidth, fVHeight, this->m_fRenderScale, dwColor, dwFlags);
	}
}

// S22 IGC_dump.dll sub_10D677F0 ->10D54A00: item preview in panel coordinates.
bool LuaUIScrollPanel::RenderItem(BYTE* lpItem, float fX, float fY, float fWidth, float fHeight, bool bTooltip, float fScale)
{
	if (this->m_bRendering == false)
	{
		return false;
	}

	return gUIItemRender.RenderItem2D(lpItem, this->m_fRenderX + fX * this->m_fRenderScale, this->m_fRenderY + fY * this->m_fRenderScale, fWidth * this->m_fRenderScale, fHeight * this->m_fRenderScale, bTooltip, fScale);
}

void LuaUIScrollPanel::AddControl(const std::shared_ptr<LuaUIControl>& Control)
{
	Control->m_bRetired = this->m_bRetired;
	this->m_Controls.push_back(Control);
}

// S22 IGC_dump.dll sub_10D666E0: root callback owner, panel ID namespace.
std::shared_ptr<LuaUIButton> LuaUIScrollPanel::AddButton(int iId, float fX, float fY, float fWidth, float fHeight)
{
	this->DeleteControl(iId);
	std::shared_ptr<LuaUIButton> Button = std::make_shared<LuaUIButton>(this->m_lpParent, iId, fX, fY, fWidth, fHeight);

	this->AddControl(Button);
	return Button;
}


// S22 IGC_dump.dll sub_10D66840: root callback owner, panel ID namespace.
std::shared_ptr<LuaUIImage> LuaUIScrollPanel::AddImage(int iId, float fX, float fY, float fWidth, float fHeight)
{
	this->DeleteControl(iId);
	std::shared_ptr<LuaUIImage> Image = std::make_shared<LuaUIImage>(this->m_lpParent, iId, fX, fY, fWidth, fHeight);

	this->AddControl(Image);
	return Image;
}


// S22 IGC_dump.dll sub_10D66990: root callback owner, panel ID namespace.
std::shared_ptr<LuaUILabel> LuaUIScrollPanel::AddLabel(int iId, float fX, float fY, float fWidth, float fHeight)
{
	this->DeleteControl(iId);
	std::shared_ptr<LuaUILabel> Label = std::make_shared<LuaUILabel>(this->m_lpParent, iId, fX, fY, fWidth, fHeight);

	this->AddControl(Label);
	return Label;
}


// S22 IGC_dump.dll sub_10D66C40: root callback owner, panel ID namespace.
std::shared_ptr<LuaUITextInput> LuaUIScrollPanel::AddTextInput(int iId, float fX, float fY, float fWidth, float fHeight, int iMaxChars)
{
	this->DeleteControl(iId);
	std::shared_ptr<LuaUITextInput> Input = std::make_shared<LuaUITextInput>(this->m_lpParent, iId, fX, fY, fWidth, fHeight, iMaxChars);

	this->AddControl(Input);
	return Input;
}


// S22 IGC_dump.dll sub_10D66E20: root callback owner, panel ID namespace.
void LuaUIScrollPanel::DeleteControl(int iId)
{
	for (std::vector<std::shared_ptr<LuaUIControl>>::iterator it = this->m_Controls.begin(); it != this->m_Controls.end(); it++)
	{
		if ((*it)->m_iId == iId)
		{
			(*it)->ReleaseLuaRefs(LuaUIReleaseMode::Retire);
			this->m_Controls.erase(it);
			return;
		}
	}
}


// S22 IGC_dump.dll sub_10D66AE0: recursive panel factory.
std::shared_ptr<LuaUIScrollPanel> LuaUIScrollPanel::AddScrollPanel(int iId, float fX, float fY, float fWidth, float fHeight)
{
	this->DeleteControl(iId);
	std::shared_ptr<LuaUIScrollPanel> Panel = std::make_shared<LuaUIScrollPanel>(this->m_lpParent, iId, fX, fY, fWidth, fHeight);

	this->AddControl(Panel);
	return Panel;
}


// S22 IGC_dump.dll sub_10D5FF40: embedded panel scrollbar.
void LuaUIScrollPanel::SetScrollbar(bool bEnabled, float fWidth)
{
	this->m_bScrollbar = bEnabled;

	if (fWidth > 0.0f)
	{
		this->m_fScrollbarWidth = fWidth;
	}
}


// S22 IGC_dump.dll sub_10D601B0: embedded panel scrollbar.
void LuaUIScrollPanel::SetScrollbarMargin(float fRight, float fTop, float fBottom)
{
	if (fRight >= 0.0f)
	{
		this->m_fScrollbarMargin = fRight;
	}

	if (fTop >= 0.0f)
	{
		this->m_fScrollbarTop = fTop;
	}

	if (fBottom >= 0.0f)
	{
		this->m_fScrollbarBottom = fBottom;
	}
}


// S22 IGC_dump.dll sub_10D65030: embedded panel scrollbar.
float LuaUIScrollPanel::GetContentWidth() const
{
	if (this->m_bScrollbar && this->m_bContentClipRight)
	{
		return (std::max)(0.0f, this->m_fWidth - this->m_fScrollbarWidth - this->m_fScrollbarMargin - 2.0f);
	}

	return this->m_fWidth;
}


// S22 IGC_dump.dll sub_10D65FA0: embedded panel scrollbar.
float LuaUIScrollPanel::GetScrollMax() const
{
	return (std::max)(0.0f, this->m_fContentHeight - this->m_fHeight);
}


// S22 IGC_dump.dll sub_10D64FE0: embedded panel scrollbar.
void LuaUIScrollPanel::ClampScroll()
{
	float fMaximum = this->GetScrollMax();

	if (this->m_fScrollOffset < 0.0f)
	{
		this->m_fScrollOffset = 0.0f;
	}

	if (this->m_fScrollOffset > fMaximum)
	{
		this->m_fScrollOffset = fMaximum;
	}
}


// S22 IGC_dump.dll sub_10D65080: embedded panel scrollbar.
bool LuaUIScrollPanel::GetScrollbarLayout(LUA_WINDOW_SCROLLBAR_LAYOUT* lpLayout) const
{
	lpLayout->bScrollable = false;

	if (this->m_bScrollbar == false)
	{
		return false;
	}

	lpLayout->fX = this->m_fWidth - this->m_fScrollbarWidth - this->m_fScrollbarMargin;
	lpLayout->fWidth = this->m_fScrollbarWidth;
	float fTop = this->m_fScrollbarTop;
	float fBottom = this->m_fHeight - this->m_fScrollbarBottom;
	float fButtonHeight = this->m_fScrollbarWidth;

	if (fButtonHeight * 2.0f > fBottom - fTop)
	{
		fButtonHeight = (fBottom - fTop) * 0.4f;
	}

	lpLayout->fUpY = fTop;
	lpLayout->fUpHeight = fButtonHeight;
	lpLayout->fDownY = fBottom - fButtonHeight;
	lpLayout->fDownHeight = fButtonHeight;
	lpLayout->fTrackY = fTop + fButtonHeight;
	lpLayout->fTrackHeight = lpLayout->fDownY - lpLayout->fTrackY;

	float fMaximum = this->GetScrollMax();

	if (fMaximum > 0.0f && !(lpLayout->fTrackHeight <= 0.0f))
	{
		float fThumb = this->m_fHeight / this->m_fContentHeight * lpLayout->fTrackHeight;

		// Preserve the native second operand on unordered thumb comparisons.
		float fMinimumThumb = (fThumb < 14.0f) ? 14.0f : fThumb;
		lpLayout->fThumbHeight = (lpLayout->fTrackHeight < fMinimumThumb) ? lpLayout->fTrackHeight : fMinimumThumb;
		lpLayout->fThumbY = lpLayout->fTrackY + this->m_fScrollOffset / fMaximum * (lpLayout->fTrackHeight - lpLayout->fThumbHeight);
		lpLayout->bScrollable = true;
		return true;
	}

	lpLayout->fThumbY = lpLayout->fTrackY;
	lpLayout->fThumbHeight = lpLayout->fTrackHeight;
	return false;
}


// S22 IGC_dump.dll sub_10D556E0: embedded panel scrollbar.
DWORD LuaUIScrollPanel::ScaleAlpha(DWORD dwColor, float fAlpha)
{
	float fScaled = static_cast<float>(dwColor & 0xFF) * fAlpha;
	fScaled = fScaled + 0.5f;
	int iAlpha = -2147483647 - 1;

	if (fScaled >= -2147483648.0f && fScaled < 2147483648.0f)
	{
		iAlpha = static_cast<int>(fScaled);
	}

	iAlpha = (std::max)(0, (std::min)(255, iAlpha));
	return (dwColor & 0xFFFFFF00) | static_cast<DWORD>(iAlpha);
}


// S22 IGC_dump.dll sub_10D651C0: panel arrow/track/thumb press.
bool LuaUIScrollPanel::ScrollbarMouseEvent(UINT uMsg, bool bHover, float fOriginX, float fOriginY, float fScale)
{
	if ((this->IsScrollbarVisible() && this->IsScrollbarInteractive(bHover)) == false || uMsg != WM_LBUTTONDOWN)
	{
		return false;
	}

	LUA_WINDOW_SCROLLBAR_LAYOUT Layout{};
	bool bScrollable = this->GetScrollbarLayout(&Layout);
	float fX = (static_cast<float>(gCharacterInfo.m_iMouseX) - fOriginX) / fScale;
	float fY = (static_cast<float>(gCharacterInfo.m_iMouseY) - fOriginY) / fScale;

	if (fX < Layout.fX || fX > Layout.fX + Layout.fWidth)
	{
		return false;
	}

	if (fY >= Layout.fUpY && fY <= Layout.fUpY + Layout.fUpHeight)
	{
		this->m_fScrollOffset -= this->m_fWheelStep;
		this->ClampScroll();
		this->m_iScrollbarPressed = LUA_WINDOW_SCROLL_UP;
		this->m_iScrollbarHover = LUA_WINDOW_SCROLL_UP;
		this->m_ullScrollbarRepeat = GetTickCount64() + 350;
		return true;
	}

	if (fY >= Layout.fDownY && fY <= Layout.fDownY + Layout.fDownHeight)
	{
		this->m_fScrollOffset += this->m_fWheelStep;
		this->ClampScroll();
		this->m_iScrollbarPressed = LUA_WINDOW_SCROLL_DOWN;
		this->m_iScrollbarHover = LUA_WINDOW_SCROLL_DOWN;
		this->m_ullScrollbarRepeat = GetTickCount64() + 350;
		return true;
	}

	if (bScrollable && fY >= Layout.fThumbY && fY <= Layout.fThumbY + Layout.fThumbHeight)
	{
		this->m_bThumbDragging = true;
		this->m_fThumbDragMouseY = static_cast<float>(gCharacterInfo.m_iMouseY);
		this->m_fThumbDragOffset = this->m_fScrollOffset;
		return true;
	}

	if (fY >= Layout.fTrackY && fY <= Layout.fTrackY + Layout.fTrackHeight)
	{
		float fPage = this->m_fHeight;

		this->m_fScrollOffset += (fY < Layout.fThumbY) ? -fPage : fPage;
		this->ClampScroll();
		return true;
	}

	return false;
}


// S22 IGC_dump.dll sub_10D65FD0: fade, consumed wheel, drag and repeat.
bool LuaUIScrollPanel::UpdateScrollbar(bool bHover, int iWheel)
{
	float fTarget = (this->IsScrollbarVisible() && this->IsScrollbarInteractive(bHover)) ? 1.0f : 0.0f;
	ULONGLONG ullNow = GetTickCount64();
	float fElapsed = (this->m_ullScrollbarTime != 0) ? static_cast<float>(ullNow - this->m_ullScrollbarTime) / 1000.0f : 0.0f;
	float fStep = (std::min)(0.1f, fElapsed) * 8.0f;

	this->m_ullScrollbarTime = ullNow;

	if (fTarget > this->m_fScrollbarAlpha)
	{
		this->m_fScrollbarAlpha = (std::min)(fTarget, this->m_fScrollbarAlpha + fStep);
	}
	else if (fTarget < this->m_fScrollbarAlpha)
	{
		this->m_fScrollbarAlpha = (std::max)(fTarget, this->m_fScrollbarAlpha - fStep);
	}

	bool bWheelConsumed = bHover && iWheel != 0 && this->GetScrollMax() > 0.0f;

	if (bWheelConsumed)
	{
		this->m_fScrollOffset -= static_cast<float>(iWheel) * this->m_fWheelStep;
	}

	if (this->m_bThumbDragging)
	{
		if ((GetAsyncKeyState(VK_LBUTTON) & 0x8000) == 0)
		{
			this->m_bThumbDragging = false;
		}
		else if (this->m_bScrollbar)
		{
			LUA_WINDOW_SCROLLBAR_LAYOUT Layout{};

			this->GetScrollbarLayout(&Layout);

			float fThumbTravel = Layout.fTrackHeight - Layout.fThumbHeight;

			if (fThumbTravel > 0.0f)
			{
				float fMaximum = this->GetScrollMax();
				float fDistance = (static_cast<float>(gCharacterInfo.m_iMouseY) - this->m_fThumbDragMouseY) / this->m_fRenderScale;
				float fRatio = fDistance / fThumbTravel;
				float fDragOffset = this->m_fThumbDragOffset;
				float fOffset;

				// Round to float only after the x87 multiply and add, using the active control word.
				__asm
				{
					fld fMaximum
					fmul fRatio
					fadd fDragOffset
					fstp fOffset
				}

				this->m_fScrollOffset = fOffset;
			}
		}
	}

	if (this->m_iScrollbarPressed != LUA_WINDOW_SCROLL_NONE)
	{
		if ((GetAsyncKeyState(VK_LBUTTON) & 0x8000) == 0)
		{
			this->m_iScrollbarPressed = LUA_WINDOW_SCROLL_NONE;
			this->m_iScrollbarHover = LUA_WINDOW_SCROLL_NONE;
		}
		else if (this->m_bScrollbar)
		{
			LUA_WINDOW_SCROLLBAR_LAYOUT Layout{};

			this->GetScrollbarLayout(&Layout);

			float fX = (static_cast<float>(gCharacterInfo.m_iMouseX) - this->m_fRenderX) / this->m_fRenderScale;
			float fY = (static_cast<float>(gCharacterInfo.m_iMouseY) - this->m_fRenderY) / this->m_fRenderScale;
			bool bOver = false;

			if (fX >= Layout.fX && fX <= Layout.fX + Layout.fWidth)
			{
				bOver = this->m_iScrollbarPressed == LUA_WINDOW_SCROLL_UP && fY >= Layout.fUpY && fY <= Layout.fUpY + Layout.fUpHeight;
				bOver = bOver || (this->m_iScrollbarPressed == LUA_WINDOW_SCROLL_DOWN && fY >= Layout.fDownY && fY <= Layout.fDownY + Layout.fDownHeight);
			}

			this->m_iScrollbarHover = bOver ? this->m_iScrollbarPressed : LUA_WINDOW_SCROLL_NONE;

			if (bOver)
			{
				ULONGLONG ullRepeatNow = GetTickCount64();

				if (ullRepeatNow >= this->m_ullScrollbarRepeat)
				{
					this->m_fScrollOffset += (this->m_iScrollbarPressed == LUA_WINDOW_SCROLL_UP) ? -this->m_fWheelStep : this->m_fWheelStep;
					this->m_ullScrollbarRepeat = ullRepeatNow + 55;
				}
			}
		}
		else
		{
			this->m_iScrollbarHover = LUA_WINDOW_SCROLL_NONE;
		}
	}

	this->ClampScroll();
	return bWheelConsumed;
}

// S22 IGC_dump.dll sub_10D654E0: overflow or explicit always-visible.
bool LuaUIScrollPanel::IsScrollbarVisible() const
{
	return this->m_bScrollbar && (this->m_bScrollbarAlwaysVisible || this->GetScrollMax() > 0.0f);
}

// S22 IGC_dump.dll sub_10D64FB0: auto-hide does not interrupt held input.
bool LuaUIScrollPanel::IsScrollbarInteractive(bool bHover) const
{
	return this->m_bScrollbar && (this->m_bScrollbarAutoHide == false || bHover || this->m_bThumbDragging || this->m_iScrollbarPressed != LUA_WINDOW_SCROLL_NONE);
}

// Local split of sub_10D656C0: optional skin, original10D73A80 rounded alpha.
bool LuaUIScrollPanel::DrawSkin(int iImage, float fX, float fY, float fWidth, float fHeight, float fScale, float fAlpha, bool bCheckAvailability)
{
	const LUA_PANEL_SCROLL_IMAGE* lpImage = &this->m_ScrollImages[iImage];

	if (bCheckAvailability && (lpImage->iSlot < 0 || CUIRender::HasLuaImage(lpImage->iSlot) == false))
	{
		return false;
	}

	float fOpacity = (std::min)(1.0f, (std::max)(0.0f, fAlpha));
	DWORD dwColor = 0xFFFFFF00 | static_cast<DWORD>(fOpacity * 255.0f + 0.5f);
	DWORD dwBitmap = static_cast<DWORD>(LUA_UI_FIRST_BITMAP) + static_cast<DWORD>(lpImage->iSlot);
	int iBitmap;
	std::memcpy(&iBitmap, &dwBitmap, sizeof(iBitmap));

	CUIRender::RenderImageColored(iBitmap, fX, fY, fWidth, fHeight, lpImage->fU, lpImage->fV, lpImage->fWidth, lpImage->fHeight, fScale, dwColor, 0);
	return true;
}

// S22 IGC_dump.dll sub_10D656C0: eight skin entries, color fallback and
// three-piece thumb caps (each at most45% of thumb height).
void LuaUIScrollPanel::DrawScrollbar(float fOriginX, float fOriginY, float fScale)
{
	if (this->IsScrollbarVisible() == false || this->m_fScrollbarAlpha <= 0.004f)
	{
		return;
	}

	const float fAlpha = this->m_fScrollbarAlpha;
	LUA_WINDOW_SCROLLBAR_LAYOUT Layout{};
	bool bScrollable = this->GetScrollbarLayout(&Layout);
	float fX = fOriginX + Layout.fX * fScale;
	float fTrackY = fOriginY + Layout.fTrackY * fScale;

	if (this->DrawSkin(LUA_PANEL_TRACK, fX, fTrackY, Layout.fWidth, Layout.fTrackHeight, fScale, fAlpha, true) == false)
	{
		CUIRender::RenderColorQuad(fX, fTrackY, Layout.fWidth, Layout.fTrackHeight, this->ScaleAlpha(this->m_dwTrackColor, fAlpha), fScale);
	}

	int iUpImage = (this->m_iScrollbarHover == LUA_WINDOW_SCROLL_UP && this->m_ScrollImages[LUA_PANEL_UP_PRESSED].iSlot >= 0) ? LUA_PANEL_UP_PRESSED : LUA_PANEL_UP;
	float fUpY = fOriginY + Layout.fUpY * fScale;

	if (this->DrawSkin(iUpImage, fX, fUpY, Layout.fWidth, Layout.fUpHeight, fScale, fAlpha, true) == false)
	{
		CUIRender::RenderColorQuad(fX, fUpY, Layout.fWidth, Layout.fUpHeight, this->ScaleAlpha(this->m_iScrollbarHover == LUA_WINDOW_SCROLL_UP ? this->m_dwArrowPressedColor : this->m_dwArrowColor, fAlpha), fScale);
		float fMiddle = fOriginX + (Layout.fX + Layout.fWidth * 0.5f) * fScale;
		float fLeft = fOriginX + (Layout.fX + 3.0f) * fScale;
		float fRight = fOriginX + (Layout.fX + Layout.fWidth - 3.0f) * fScale;
		float fTip = fOriginY + (Layout.fUpY + 3.0f) * fScale;
		float fBase = fOriginY + (Layout.fUpY + Layout.fUpHeight - 3.0f) * fScale;
		CUIRender::RenderTriangle(fMiddle, fTip, fLeft, fBase, fRight, fBase, this->ScaleAlpha(this->m_iScrollbarHover == LUA_WINDOW_SCROLL_UP ? this->m_dwGlyphPressedColor : this->m_dwGlyphColor, fAlpha));
	}

	int iDownImage = (this->m_iScrollbarHover == LUA_WINDOW_SCROLL_DOWN && this->m_ScrollImages[LUA_PANEL_DOWN_PRESSED].iSlot >= 0) ? LUA_PANEL_DOWN_PRESSED : LUA_PANEL_DOWN;
	float fDownY = fOriginY + Layout.fDownY * fScale;

	if (this->DrawSkin(iDownImage, fX, fDownY, Layout.fWidth, Layout.fDownHeight, fScale, fAlpha, true) == false)
	{
		CUIRender::RenderColorQuad(fX, fDownY, Layout.fWidth, Layout.fDownHeight, this->ScaleAlpha(this->m_iScrollbarHover == LUA_WINDOW_SCROLL_DOWN ? this->m_dwArrowPressedColor : this->m_dwArrowColor, fAlpha), fScale);
		float fMiddle = fOriginX + (Layout.fX + Layout.fWidth * 0.5f) * fScale;
		float fLeft = fOriginX + (Layout.fX + 3.0f) * fScale;
		float fRight = fOriginX + (Layout.fX + Layout.fWidth - 3.0f) * fScale;
		float fBase = fOriginY + (Layout.fDownY + 3.0f) * fScale;
		float fTip = fOriginY + (Layout.fDownY + Layout.fDownHeight - 3.0f) * fScale;
		CUIRender::RenderTriangle(fLeft, fBase, fRight, fBase, fMiddle, fTip, this->ScaleAlpha(this->m_iScrollbarHover == LUA_WINDOW_SCROLL_DOWN ? this->m_dwGlyphPressedColor : this->m_dwGlyphColor, fAlpha));
	}

	if (bScrollable == false)
	{
		return;
	}

	const LUA_PANEL_SCROLL_IMAGE* lpThumb = &this->m_ScrollImages[LUA_PANEL_THUMB];
	float fThumbY = fOriginY + Layout.fThumbY * fScale;

	if (lpThumb->iSlot >= 0 && CUIRender::HasLuaImage(lpThumb->iSlot))
	{
		const LUA_PANEL_SCROLL_IMAGE* lpTop = &this->m_ScrollImages[LUA_PANEL_THUMB_TOP];
		const LUA_PANEL_SCROLL_IMAGE* lpBottom = &this->m_ScrollImages[LUA_PANEL_THUMB_BOTTOM];

		if (lpTop->iSlot >= 0 && lpBottom->iSlot >= 0)
		{
			float fCapLimit = Layout.fThumbHeight * 0.45f;
			// The UV height is the native second operand for ties and unordered values.
			float fTopHeight = (fCapLimit < lpTop->fHeight) ? fCapLimit : lpTop->fHeight;
			float fBottomHeight = (fCapLimit < lpBottom->fHeight) ? fCapLimit : lpBottom->fHeight;
			float fMiddleHeight = Layout.fThumbHeight - fTopHeight - fBottomHeight;

			// The center readiness gate also admits the cap draws.
			this->DrawSkin(LUA_PANEL_THUMB_TOP, fX, fThumbY, Layout.fWidth, fTopHeight, fScale, fAlpha, false);

			if (fMiddleHeight > 0.0f)
			{
				float fMiddleY = fOriginY + (Layout.fThumbY + fTopHeight) * fScale;
				this->DrawSkin(LUA_PANEL_THUMB, fX, fMiddleY, Layout.fWidth, fMiddleHeight, fScale, fAlpha, false);
			}

			float fBottomY = fOriginY + (Layout.fThumbY + Layout.fThumbHeight - fBottomHeight) * fScale;
			this->DrawSkin(LUA_PANEL_THUMB_BOTTOM, fX, fBottomY, Layout.fWidth, fBottomHeight, fScale, fAlpha, false);
		}
		else
		{
			this->DrawSkin(LUA_PANEL_THUMB, fX, fThumbY, Layout.fWidth, Layout.fThumbHeight, fScale, fAlpha, false);
		}
	}
	else
	{
		CUIRender::RenderColorQuad(fX, fThumbY, Layout.fWidth, Layout.fThumbHeight, this->ScaleAlpha(this->m_bThumbDragging ? this->m_dwThumbDragColor : this->m_dwThumbColor, fAlpha), fScale);
	}
}

