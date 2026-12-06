#include "stdafx.h"
#include "LuaUIWindow.h"
#include "NewUIManager.h"
#include "CharacterInfo.h"
#include "UIRender.h"
#include "FontRenderer.h"
#include "ProtocolParse.h"
#include "LuaManager.h"
#include "LuaUIButton.h"
#include "LuaUIImage.h"
#include "LuaUILabel.h"
#include "LuaUITextInput.h"
#include "LuaUIScrollPanel.h"
#include "LuaUIModelView.h"
#include <algorithm>

// S22 IGC_dump.dll sub_10D529F0: original window defaults and scale10D72F00.
// Native naming prepends the nine-byte string10E88538 to decimal window ID.
LuaUIWindow::LuaUIWindow(lua_State* lpLua, int iId, float fX, float fY, float fWidth, float fHeight)
{
	this->m_lpLua = lpLua;
	this->m_lpUIManager = NULL;
	this->m_iId = iId;
	this->m_fX = fX;
	this->m_fY = fY;
	this->m_fWidth = fWidth;
	this->m_fHeight = fHeight;
	this->m_fScale = CUIRender::GetScale();
	this->m_strName = "LuaWindow" + std::to_string(iId);

	this->m_iRenderRef = LUA_NOREF;
	this->m_iUpdateRef = LUA_NOREF;
	this->m_iSelfRef = LUA_NOREF;
	this->m_iAttachRef = LUA_NOREF;
	this->m_bDisposed = false;
	this->m_bRendering = false;
	this->m_bOpening = false;
	this->m_bOpenSession = false;
	this->m_dwOpenParam = 0;
	this->m_iDimPercent = 0;
	this->m_bDimClickThrough = false;
	this->m_iCallbackErrors = 0;
	this->m_iWheel = 0;

	this->m_fDragAreaX = 0.0f;
	this->m_fDragAreaY = 0.0f;
	this->m_fDragAreaWidth = 0.0f;
	this->m_fDragAreaHeight = 0.0f;
	this->m_bDragArea = false;

	this->m_bScroll = false;
	this->m_fScrollOffset = 0.0f;
	this->m_fContentHeight = 0.0f;
	this->m_fScrollTop = 0.0f;
	this->m_fScrollBottom = 0.0f;
	this->m_fWheelStep = 22.0f;
	this->m_bScrollbar = false;
	this->m_fScrollbarWidth = 12.0f;
	this->m_fScrollbarMargin = 6.0f;
	this->m_fScrollbarTop = 0.0f;
	this->m_fScrollbarBottom = 0.0f;
	this->m_bScrollbarAutoHide = false;
	this->m_bScrollbarAlwaysVisible = false;
	this->m_bContentClipRight = true;
	this->m_bThumbDragging = false;
	this->m_fThumbDragMouseY = 0.0f;
	this->m_fThumbDragOffset = 0.0f;
	this->m_iScrollbarHover = LUA_WINDOW_SCROLL_NONE;
	this->m_iScrollbarPressed = LUA_WINDOW_SCROLL_NONE;
	this->m_ullScrollbarRepeat = 0;
	this->m_fScrollbarAlpha = 0.0f;
	this->m_ullScrollbarTime = 0;
	this->m_bVisible = false;
}

// S22 IGC_dump.dll sub_10D53060: owned C++ storage is destroyed here.
// Registry-reference cleanup is explicit10D54B60, before the VM is closed.
LuaUIWindow::~LuaUIWindow()
{
}

// Local reference replacement used by the original binding10D5A5B0 and
// self/attach registration10D634A0. A released window cannot acquire new refs.
void LuaUIWindow::ReplaceRef(int* lpRef, int iRef)
{
	if (this->m_lpLua == NULL)
	{
		return;
	}

	luaL_unref(this->m_lpLua, LUA_REGISTRYINDEX, *lpRef);
	*lpRef = iRef;
}

// S22 IGC_dump.dll sub_10D649C0, render assignment10D64EF9..10D64F03.
void LuaUIWindow::SetRenderRef(int iRef)
{
	this->ReplaceRef(&this->m_iRenderRef, iRef);
}

// S22 IGC_dump.dll sub_10D649C0, update assignment10D64F3F..10D64F49.
void LuaUIWindow::SetUpdateRef(int iRef)
{
	this->ReplaceRef(&this->m_iUpdateRef, iRef);
}

// Local self-reference integration for native callbacks10D538E0/10D53A00.
void LuaUIWindow::SetSelfRef(int iRef)
{
	if (this->m_lpLua == NULL)
	{
		return;
	}

	if (this->m_iSelfRef != LUA_NOREF && this->m_iSelfRef != LUA_REFNIL)
	{
		this->m_SupersededSelfRefs.push_back(this->m_iSelfRef);
	}
	this->m_iSelfRef = iRef;
}

// S22 IGC_dump.dll sub_10D634A0, stored value consumed by10D62B50.
void LuaUIWindow::SetAttachRef(int iRef)
{
	this->ReplaceRef(&this->m_iAttachRef, iRef);
}

// S22 IGC_dump.dll sub_10D538E0 (boolean) / sub_10D53A00 (void): callback
// receives self or nil; errors are removed and the third consecutive one hides
// the window. The native result label is unused, so no invented argument passes.
bool LuaUIWindow::Invoke(int iRef, int iSelfRef, bool bBooleanResult)
{
	if (this->m_bDisposed || this->m_lpLua == NULL || iRef == LUA_NOREF || iRef == LUA_REFNIL)
	{
		return false;
	}

	lua_rawgeti(this->m_lpLua, LUA_REGISTRYINDEX, iRef);

	if (iSelfRef == LUA_NOREF || iSelfRef == LUA_REFNIL)
	{
		lua_pushnil(this->m_lpLua);
	}
	else
	{
		lua_rawgeti(this->m_lpLua, LUA_REGISTRYINDEX, iSelfRef);
	}

	if (lua_pcall(this->m_lpLua, 1, bBooleanResult ? 1 : 0, 0) != 0)
	{
		lua_pop(this->m_lpLua, 1);
		DWORD dwCallbackErrors = static_cast<DWORD>(this->m_iCallbackErrors) + 1u;
		memcpy(&this->m_iCallbackErrors, &dwCallbackErrors, sizeof(dwCallbackErrors));

		if (this->m_iCallbackErrors >= 3)
		{
			this->Close();
		}

		return false;
	}

	this->m_iCallbackErrors = 0;
	bool bResult = false;

	if (bBooleanResult)
	{
		bResult = lua_toboolean(this->m_lpLua, -1) != 0;
		lua_pop(this->m_lpLua, 1);
	}

	return bResult;
}

// S22 IGC_dump.dll sub_10D538E0, called by mouse-event tail10D5624E.
bool LuaUIWindow::InvokeUpdate()
{
	return this->Invoke(this->m_iUpdateRef, this->m_iSelfRef, true);
}

// S22 IGC_dump.dll sub_10D53A00, called by render10D54CCA.
void LuaUIWindow::InvokeRender()
{
	this->Invoke(this->m_iRenderRef, this->m_iSelfRef, false);
}

// S22 IGC_dump.dll sub_10D54B60: four owned refs, then each control's refs.
void LuaUIWindow::ReleaseLuaRefs()
{
	if (this->m_lpLua == NULL)
	{
		return;
	}

	this->ReplaceRef(&this->m_iRenderRef, LUA_NOREF);
	this->ReplaceRef(&this->m_iUpdateRef, LUA_NOREF);
	this->ReplaceRef(&this->m_iSelfRef, LUA_NOREF);
	this->ReplaceRef(&this->m_iAttachRef, LUA_NOREF);

	for (int iRef : this->m_SupersededSelfRefs)
	{
		luaL_unref(this->m_lpLua, LUA_REGISTRYINDEX, iRef);
	}
	this->m_SupersededSelfRefs.clear();
	this->m_lpLua = NULL;

	for (size_t i = 0; i < this->m_Controls.size(); i++)
	{
		std::shared_ptr<LuaUIControl> Control = this->m_Controls[i];
		Control->ReleaseLuaRefs(LuaUIReleaseMode::Close);
	}

	// Retained userdata may outlive a retired panel and its child vector.
	for (const std::weak_ptr<LuaUIControl>& Entry : this->m_PublishedControls)
	{
		std::shared_ptr<LuaUIControl> Control = Entry.lock();
		if (Control != NULL && Control->m_lpLua != NULL)
		{
			Control->ReleaseLuaRefs(LuaUIReleaseMode::Close);
		}
	}

	this->m_PublishedControls.clear();
	this->m_lpUIManager = NULL;
}

void LuaUIWindow::TrackLuaControl(const std::shared_ptr<LuaUIControl>& Control)
{
	auto& Controls = this->m_PublishedControls;
	if (Controls.size() == Controls.capacity())
	{
		Controls.erase(std::remove_if(Controls.begin(), Controls.end(),
			[](const std::weak_ptr<LuaUIControl>& Entry) { return Entry.expired(); }), Controls.end());
	}
	Controls.emplace_back(Control);
}

// Local append shared by native control factories10D530F0..10D538D0.
// Factories remove an old matching ID before constructing the new control.
void LuaUIWindow::AddControl(std::shared_ptr<LuaUIControl> Control)
{
	this->m_Controls.push_back(Control);
}

// S22 IGC_dump.dll sub_10D530F0: replace ID, construct, append shared owner.
std::shared_ptr<LuaUIButton> LuaUIWindow::AddButton(int iId, float fX, float fY, float fWidth, float fHeight)
{
	this->DeleteControl(iId);
	std::shared_ptr<LuaUIButton> Button = std::make_shared<LuaUIButton>(this, iId, fX, fY, fWidth, fHeight);

	this->AddControl(Button);
	return Button;
}

// S22 IGC_dump.dll sub_10D53240: image controls share the same ID namespace.
std::shared_ptr<LuaUIImage> LuaUIWindow::AddImage(int iId, float fX, float fY, float fWidth, float fHeight)
{
	this->DeleteControl(iId);
	std::shared_ptr<LuaUIImage> Image = std::make_shared<LuaUIImage>(this, iId, fX, fY, fWidth, fHeight);

	this->AddControl(Image);
	return Image;
}

// S22 IGC_dump.dll sub_10D53390: replace ID before creating the label.
std::shared_ptr<LuaUILabel> LuaUIWindow::AddLabel(int iId, float fX, float fY, float fWidth, float fHeight)
{
	this->DeleteControl(iId);
	std::shared_ptr<LuaUILabel> Label = std::make_shared<LuaUILabel>(this, iId, fX, fY, fWidth, fHeight);

	this->AddControl(Label);
	return Label;
}

// S22 IGC_dump.dll sub_10D53780: shared text-input factory with max chars.
std::shared_ptr<LuaUITextInput> LuaUIWindow::AddTextInput(int iId, float fX, float fY, float fWidth, float fHeight, int iMaxChars)
{
	this->DeleteControl(iId);
	std::shared_ptr<LuaUITextInput> Input = std::make_shared<LuaUITextInput>(this, iId, fX, fY, fWidth, fHeight, iMaxChars);

	this->AddControl(Input);
	return Input;
}

// Local common lookup of sub_10D54440/10D544F0/10D546E0, before the original RTTI
// type test. Stop at the first matching ID; typed bindings perform the cast.
std::shared_ptr<LuaUIControl> LuaUIWindow::GetControl(int iId) const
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

// S22 IGC_dump.dll sub_10D54100: first matching ID, cleanup before erase.
void LuaUIWindow::DeleteControl(int iId)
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

// Local correction of input focus for sub_10D55F80/sub_10D586E0.
// Keep owners during Win32 IME notifications; do not retain another singleton.
void LuaUIWindow::ClearInputFocus(LuaUITextInput* lpExcept, bool bNotifyIME)
{
	std::vector<std::shared_ptr<LuaUIControl>> Controls = this->m_Controls;

	for (size_t i = 0; i < Controls.size(); i++)
	{
		LuaUITextInput* lpInput = dynamic_cast<LuaUITextInput*>(Controls[i].get());
		LuaUIScrollPanel* lpPanel = dynamic_cast<LuaUIScrollPanel*>(Controls[i].get());

		if (lpPanel != NULL)
		{
			lpPanel->ClearInputFocus(lpExcept, bNotifyIME);
		}

		if (lpInput != NULL && lpInput != lpExcept)
		{
			if (bNotifyIME)
			{
				lpInput->SetFocus(false);
			}
			else
			{
				// SDK shutdown may outlive platform singletons. Clear state before
				// releasing Lua refs so their cleanup cannot re-enter Win32/IME.
				lpInput->m_bFocus = false;
				lpInput->m_iImeChars = 0;
				lpInput->m_byLeadByte = 0;
				lpInput->m_wHighSurrogate = 0;
			}
		}
	}
}

// S22 IGC_dump.dll sub_10D55630: HUD/overlay shows locally. Ordinary
// windows wait for C1FA31; accepted/opening states suppress duplicate requests.
void LuaUIWindow::SetVisible(bool bVisible)
{
	if (this->m_bDisposed)
	{
		return;
	}

	if (bVisible)
	{
		if (this->m_iLayer == 0)
		{
			this->m_bVisible = true;
			this->UpdatePosition();
		}
		else if (this->m_bOpenSession == false && this->m_bOpening == false)
		{
			this->m_bOpening = true;
			this->SendOpenRequest();
		}
	}
	else
	{
		this->m_bOpening = false;
		this->Close();
	}
}

// S22 IGC_dump.dll sub_10D53D10: only a pending, live window accepts a
// verdict. A rejection still stores the server param and releases opening.
void LuaUIWindow::ApplyOpenResult(bool bAllowed, DWORD dwParam)
{
	if (this->m_bDisposed == false && this->m_bOpening)
	{
		this->m_bOpening = false;
		this->m_dwOpenParam = dwParam;

		if (bAllowed)
		{
			this->m_bVisible = true;
			this->UpdatePosition();
			this->m_bOpenSession = true;
			this->BringToFront();
		}
	}
}

// S22 IGC_dump.dll sub_10D54310: use the existing DLL UI z-order owner.
void LuaUIWindow::BringToFront()
{
	if (this->m_bDisposed == false)
	{
		gNewUIManager.BringToFront(this->shared_from_this());
	}
}

// S22 IGC_dump.dll sub_10D77B50, native ten-byte C1FA31 request.
void LuaUIWindow::SendOpenRequest()
{
	PMSG_LUA_WINDOW_OPEN_SEND pMsg{};

	pMsg.header.set(reinterpret_cast<BYTE*>(&pMsg), 0xFA, 0x31, sizeof(pMsg));
	pMsg.wWindowId = static_cast<WORD>(this->m_iId);
	pMsg.dwParam = this->m_dwOpenParam;

	gProtocolParse.DataSend(reinterpret_cast<BYTE*>(&pMsg), sizeof(pMsg), 0, 0);
}

// S22 IGC_dump.dll sub_10D77B20, common interface-close request.
void LuaUIWindow::SendCloseRequest()
{
	PMSG_LUA_WINDOW_CLOSE_SEND pMsg{};

	pMsg.header.set(reinterpret_cast<BYTE*>(&pMsg), 0x26, sizeof(pMsg));

	gProtocolParse.DataSend(reinterpret_cast<BYTE*>(&pMsg), sizeof(pMsg), 0, 0);
}

// S22 IGC_dump.dll sub_10D24780, LuaUIWindow vtable slot+24: true only.
bool LuaUIWindow::UpdatePosition()
{
	// Native CNewUIObj::Close hides the window without blurring its fields.
	// Release their focus/IME through this existing show/hide notification.
	if (this->m_bVisible == false)
	{
		this->ClearInputFocus(NULL);
	}

	return true;
}

// S22 IGC_dump.dll sub_10D54540: z-order exposed as floating depth.
float LuaUIWindow::GetLayerDepth()
{
	return static_cast<float>(this->m_iZOrder);
}

// S22 IGC_dump.dll sub_10D549C0: all controls, no window visibility test.
bool LuaUIWindow::IsInputActive()
{
	for (size_t i = 0; i < this->m_Controls.size(); i++)
	{
		if (this->m_Controls[i]->IsInputActive())
		{
			return true;
		}
	}

	return false;
}

// S22 IGC_dump.dll sub_10D56490: visible window, inclusive scaled bounds.
bool LuaUIWindow::CheckHover() const
{
	if (const_cast<LuaUIWindow*>(this)->IsVisible() == false)
	{
		return false;
	}

	float fMouseX = static_cast<float>(gCharacterInfo.m_iMouseX);
	float fX = this->m_fX;

	if ((fMouseX >= fX) == false)
	{
		return false;
	}

	float fScale = this->m_fScale;
	float fRight = fScale * this->m_fWidth;
	fRight = fRight + fX;

	if ((fRight >= fMouseX) == false)
	{
		return false;
	}

	float fMouseY = static_cast<float>(gCharacterInfo.m_iMouseY);
	float fY = this->m_fY;

	if ((fMouseY >= fY) == false)
	{
		return false;
	}

	float fBottom = fScale * this->m_fHeight;
	fBottom = fBottom + fY;
	return fBottom >= fMouseY;
}

// S22 IGC_dump.dll sub_10D53B10: local rectangle -> absolute mouse bounds.
bool LuaUIWindow::CheckHover(float fX, float fY, float fWidth, float fHeight) const
{
	float fLeft = this->m_fX + fX * this->m_fScale;
	float fTop = this->m_fY + fY * this->m_fScale;
	float fMouseX = static_cast<float>(gCharacterInfo.m_iMouseX);
	float fMouseY = static_cast<float>(gCharacterInfo.m_iMouseY);

	return fMouseX >= fLeft && fMouseX <= fLeft + fWidth * this->m_fScale && fMouseY >= fTop && fMouseY <= fTop + fHeight * this->m_fScale;
}

// S22 IGC_dump.dll sub_10D54080: drag area only when both sizes positive.
bool LuaUIWindow::IsMouseInDragArea() const
{
	return this->m_bDragArea && this->CheckHover(this->m_fDragAreaX, this->m_fDragAreaY, this->m_fDragAreaWidth, this->m_fDragAreaHeight);
}

// S22 IGC_dump.dll sub_10D55830.
void LuaUIWindow::SetDragArea(float fX, float fY, float fWidth, float fHeight)
{
	this->m_fDragAreaX = fX;
	this->m_fDragAreaY = fY;
	this->m_fDragAreaWidth = fWidth;
	this->m_fDragAreaHeight = fHeight;
	this->m_bDragArea = fWidth > 0.0f && fHeight > 0.0f;
}

// S22 IGC_dump.dll sub_10D55890.
void LuaUIWindow::SetScroll(float fTop, float fBottom)
{
	this->m_fScrollTop = fTop;
	this->m_fScrollBottom = fBottom;
	this->m_bScroll = fBottom > fTop;
}

// S22 IGC_dump.dll sub_10D558C0.
void LuaUIWindow::SetScrollbar(bool bEnabled, float fWidth)
{
	this->m_bScrollbar = bEnabled;

	if (fWidth > 0.0f)
	{
		this->m_fScrollbarWidth = fWidth;
	}
}

// S22 IGC_dump.dll sub_10D558F0: each negative argument leaves its value.
void LuaUIWindow::SetScrollbarMargin(float fRight, float fTop, float fBottom)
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

// S22 IGC_dump.dll sub_10D54490.
float LuaUIWindow::GetContentWidth() const
{
	if (this->m_bScrollbar && this->m_bScroll && this->m_bContentClipRight)
	{
		return (std::max)(0.0f, this->m_fWidth - this->m_fScrollbarWidth - this->m_fScrollbarMargin - 2.0f);
	}

	return this->m_fWidth;
}

// Local scalar extraction from S22 IGC_dump.dll sub_10D53B80/10D545A0.
float LuaUIWindow::GetScrollMax() const
{
	return (std::max)(0.0f, this->m_fContentHeight - (this->m_fScrollBottom - this->m_fScrollTop));
}

// S22 IGC_dump.dll sub_10D53B80.
void LuaUIWindow::ClampScroll()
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

// S22 IGC_dump.dll sub_10D545A0: unscaled buttons/track/thumb geometry.
// Small viewports use0.4 of available height for each arrow; minimum thumb14.
bool LuaUIWindow::GetScrollbarLayout(LUA_WINDOW_SCROLLBAR_LAYOUT* lpLayout) const
{
	lpLayout->bScrollable = false;

	if (this->m_bScrollbar == false || this->m_bScroll == false)
	{
		return false;
	}

	lpLayout->fX = this->m_fWidth - this->m_fScrollbarWidth - this->m_fScrollbarMargin;
	lpLayout->fWidth = this->m_fScrollbarWidth;
	float fTop = this->m_fScrollTop + this->m_fScrollbarTop;
	float fBottom = this->m_fScrollBottom - this->m_fScrollbarBottom;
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
		float fThumb = (this->m_fScrollBottom - this->m_fScrollTop) / this->m_fContentHeight * lpLayout->fTrackHeight;

		// Preserve native MAXSS/MINSS second-operand selection when unordered.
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

// S22 IGC_dump.dll sub_10D557C0: always-visible bypasses overflow only.
bool LuaUIWindow::IsScrollbarVisible() const
{
	return this->m_bScrollbar && this->m_bScroll && (this->m_bScrollbarAlwaysVisible || this->GetScrollMax() > 0.0f);
}

// S22 IGC_dump.dll sub_10D55730: auto-hide can remain interactive during drag.
bool LuaUIWindow::IsScrollbarInteractive() const
{
	return this->IsScrollbarVisible() && (this->m_bScrollbarAutoHide == false || this->CheckHover() || this->m_bThumbDragging || this->m_iScrollbarPressed != LUA_WINDOW_SCROLL_NONE);
}

// S22 IGC_dump.dll sub_10D54730: arrows, thumb drag, then page-track click.
bool LuaUIWindow::ScrollbarMouseEvent(UINT uMsg)
{
	if (this->IsScrollbarInteractive() == false || uMsg != WM_LBUTTONDOWN)
	{
		return false;
	}

	LUA_WINDOW_SCROLLBAR_LAYOUT Layout{};
	bool bScrollable = this->GetScrollbarLayout(&Layout);
	float fX = (static_cast<float>(gCharacterInfo.m_iMouseX) - this->m_fX) / this->m_fScale;
	float fY = (static_cast<float>(gCharacterInfo.m_iMouseY) - this->m_fY) / this->m_fScale;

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
		float fPage = this->m_fScrollBottom - this->m_fScrollTop;

		this->m_fScrollOffset += (fY < Layout.fThumbY) ? -fPage : fPage;
		this->ClampScroll();
		return true;
	}

	return false;
}

// S22 IGC_dump.dll sub_10D55970, scroll/alpha/held-input portion.
void LuaUIWindow::UpdateScrollbar()
{
	float fTarget = this->IsScrollbarInteractive() ? 1.0f : 0.0f;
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

	if (this->CheckHover() && this->GetScrollMax() > 0.0f)
	{
		int iWheel = gLuaManager.GetInputWheel();

		if (iWheel != 0)
		{
			this->m_fScrollOffset -= static_cast<float>(iWheel) * this->m_fWheelStep;
			gLuaManager.ConsumeInputWheel();
		}
	}

	if (this->m_bThumbDragging)
	{
		if ((GetAsyncKeyState(VK_LBUTTON) & 0x8000) == 0)
		{
			this->m_bThumbDragging = false;
		}
		else
		{
			LUA_WINDOW_SCROLLBAR_LAYOUT Layout{};

			this->GetScrollbarLayout(&Layout);

			if (Layout.fTrackHeight - Layout.fThumbHeight > 0.0f)
			{
				float fDistance = (static_cast<float>(gCharacterInfo.m_iMouseY) - this->m_fThumbDragMouseY) / this->m_fScale;

				this->m_fScrollOffset = this->m_fThumbDragOffset + fDistance / (Layout.fTrackHeight - Layout.fThumbHeight) * this->GetScrollMax();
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
		else
		{
			LUA_WINDOW_SCROLLBAR_LAYOUT Layout{};

			this->GetScrollbarLayout(&Layout);

			float fX = (static_cast<float>(gCharacterInfo.m_iMouseX) - this->m_fX) / this->m_fScale;
			float fY = (static_cast<float>(gCharacterInfo.m_iMouseY) - this->m_fY) / this->m_fScale;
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
	}

	this->ClampScroll();
}

// S22 IGC_dump.dll sub_10D55970: close notification, child layout, scroll,
// dragging. This virtual Update does not invoke the mouse-event Lua callback.
bool LuaUIWindow::Update()
{
	if (this->m_bDisposed)
	{
		return false;
	}

	if (this->m_bOpenSession && this->m_bVisible == false)
	{
		this->SendCloseRequest();
		this->m_bOpenSession = false;
	}

	float fParentY = this->m_fY - (this->m_bScroll ? this->m_fScrollOffset * this->m_fScale : 0.0f);

	// Original iterators can be invalidated by a control callback deleting an ID.
	// Retain the current traversal and its owners until those callbacks return.
	std::vector<std::shared_ptr<LuaUIControl>> Controls = this->m_Controls;

	for (size_t i = 0; i < Controls.size(); i++)
	{
		LuaUIControl* lpControl = Controls[i].get();

		if (lpControl->m_bVisible)
		{
			lpControl->Update();
			lpControl->UpdateLayout(this->m_fX, fParentY, this->m_fScale);
		}
	}

	if (this->m_bScroll)
	{
		this->UpdateScrollbar();
	}

	if (this->m_bDragging)
	{
		if ((GetAsyncKeyState(VK_LBUTTON) & 0x8000) == 0)
		{
			this->m_bDragging = false;
		}
		else
		{
			float fX = (std::max)(0.0f, static_cast<float>(gCharacterInfo.m_iMouseX) - this->m_fDragX);
			float fY = (std::max)(0.0f, static_cast<float>(gCharacterInfo.m_iMouseY) - this->m_fDragY);
			float fWidth = this->m_fWidth * this->m_fScale;
			float fHeight = this->m_fHeight * this->m_fScale;

			if (fX + fWidth > UI_SCREEN_WIDTH)
			{
				fX = UI_SCREEN_WIDTH - fWidth;
			}

			if (fY + fHeight > UI_SCREEN_HEIGHT)
			{
				fY = UI_SCREEN_HEIGHT - fHeight;
			}

			this->m_fX = fX;
			this->m_fY = fY;
		}
	}

	return true;
}

// S22 IGC_dump.dll sub_10D55F10: forward to visible children in insertion order.
bool LuaUIWindow::UpdateKeyEvent(UINT uMsg, WPARAM wParam, LPARAM lParam)
{
	if (this->m_bDisposed || this->m_bVisible == false)
	{
		return false;
	}

	// Original iterators can be invalidated by a control callback deleting an ID.
	// Retain the current traversal and its owners until those callbacks return.
	std::vector<std::shared_ptr<LuaUIControl>> Controls = this->m_Controls;

	for (size_t i = 0; i < Controls.size(); i++)
	{
		LuaUIControl* lpControl = Controls[i].get();

		if (lpControl->m_bVisible && lpControl->UpdateKeyEvent(uMsg, wParam, lParam))
		{
			return true;
		}
	}

	return false;
}

// S22 IGC_dump.dll sub_10D55F80, including jump tables10D562AC/10D562C0.
bool LuaUIWindow::UpdateMouseEvent(UINT uMsg, WPARAM wParam, LPARAM lParam)
{
	if (this->m_bDisposed || this->m_bVisible == false)
	{
		return false;
	}

	float fParentY = this->m_fY - (this->m_bScroll ? this->m_fScrollOffset * this->m_fScale : 0.0f);
	float fMouseY = static_cast<float>(gCharacterInfo.m_iMouseY);
	bool bInContent = this->m_bScroll == false || (fMouseY >= this->m_fY + this->m_fScrollTop * this->m_fScale && fMouseY <= this->m_fY + this->m_fScrollBottom * this->m_fScale);

	if (this->ScrollbarMouseEvent(uMsg))
	{
		return true;
	}

	bool bUsed = false;
	// Original iterators can be invalidated by a control callback deleting an ID.
	// Retain the current traversal and its owners until those callbacks return.
	std::vector<std::shared_ptr<LuaUIControl>> Controls = this->m_Controls;

	switch (uMsg)
	{
		case WM_LBUTTONDOWN:
		{
			bUsed = this->CheckHover();

			if (bInContent)
			{
				for (size_t i = Controls.size(); i > 0; i--)
				{
					LuaUIControl* lpControl = Controls[i - 1].get();

					if (lpControl->m_bVisible && lpControl->UpdateMouseEvent(uMsg, this->m_fX, fParentY, this->m_fScale))
					{
						bUsed = true;
						goto MouseTail;
					}
				}
			}

			if (bUsed && this->IsMouseInDragArea())
			{
				this->m_bDragging = true;
				this->m_fDragX = static_cast<float>(gCharacterInfo.m_iMouseX) - this->m_fX;
				this->m_fDragY = static_cast<float>(gCharacterInfo.m_iMouseY) - this->m_fY;
			}

			break;
		}

		case WM_LBUTTONUP:
		{
			bUsed = this->m_bThumbDragging || this->m_iScrollbarPressed != LUA_WINDOW_SCROLL_NONE;
			this->m_bThumbDragging = false;

			if (this->m_iScrollbarPressed != LUA_WINDOW_SCROLL_NONE)
			{
				this->m_iScrollbarPressed = LUA_WINDOW_SCROLL_NONE;
				this->m_iScrollbarHover = LUA_WINDOW_SCROLL_NONE;
			}

			for (size_t i = 0; i < Controls.size(); i++)
			{
				LuaUIControl* lpControl = Controls[i].get();

				if (lpControl->m_bVisible && lpControl->UpdateMouseEvent(uMsg, this->m_fX, fParentY, this->m_fScale))
				{
					bUsed = true;
				}
			}

			if (this->m_bDragging)
			{
				this->m_bDragging = false;
				bUsed = true;
			}

			break;
		}

		case WM_MOUSEMOVE:
		{
			for (size_t i = 0; i < Controls.size(); i++)
			{
				LuaUIControl* lpControl = Controls[i].get();

				if (lpControl->m_bVisible)
				{
					lpControl->UpdateMouseEvent(uMsg, this->m_fX, fParentY, this->m_fScale);
				}
			}

			break;
		}

		case WM_MOUSEWHEEL:
		{
			if (this->CheckHover())
			{
				this->m_iWheel = static_cast<short>(HIWORD(wParam)) / WHEEL_DELTA;
				bUsed = true;
			}

			break;
		}
	}

MouseTail:
	if (this->InvokeUpdate())
	{
		bUsed = true;
	}

	return bUsed || (this->m_iDimPercent > 0 && this->m_bDimClickThrough == false && uMsg != WM_MOUSEMOVE);
}

// S22 IGC_dump.dll sub_10D556E0: multiply low-byte alpha, round and clamp.
DWORD LuaUIWindow::ScaleAlpha(DWORD dwColor, float fAlpha)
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

// S22 IGC_dump.dll sub_10D54C40, scrollbar draw portion10D54E58..10D551FC.
void LuaUIWindow::DrawScrollbar()
{
	if (this->IsScrollbarVisible() == false || this->m_fScrollbarAlpha <= 0.004f)
	{
		return;
	}

	LUA_WINDOW_SCROLLBAR_LAYOUT Layout{};
	bool bScrollable = this->GetScrollbarLayout(&Layout);
	float fX = this->m_fX + Layout.fX * this->m_fScale;
	float fUpY = this->m_fY + Layout.fUpY * this->m_fScale;
	float fDownY = this->m_fY + Layout.fDownY * this->m_fScale;
	float fWidth = Layout.fWidth;
	float fAlpha = this->m_fScrollbarAlpha;

	CUIRender::RenderColorQuad(fX, this->m_fY + Layout.fTrackY * this->m_fScale, fWidth, Layout.fTrackHeight, this->ScaleAlpha(0x00000099, fAlpha), this->m_fScale);
	CUIRender::RenderColorQuad(fX, fUpY, fWidth, Layout.fUpHeight, this->ScaleAlpha(this->m_iScrollbarHover == LUA_WINDOW_SCROLL_UP ? 0x7A4A2AFF : 0x4A2A1AFF, fAlpha), this->m_fScale);
	CUIRender::RenderColorQuad(fX, fDownY, fWidth, Layout.fDownHeight, this->ScaleAlpha(this->m_iScrollbarHover == LUA_WINDOW_SCROLL_DOWN ? 0x7A4A2AFF : 0x4A2A1AFF, fAlpha), this->m_fScale);

	float fMiddle = this->m_fX + (Layout.fX + fWidth * 0.5f) * this->m_fScale;
	float fLeft = this->m_fX + (Layout.fX + 3.0f) * this->m_fScale;
	float fRight = this->m_fX + (Layout.fX + fWidth - 3.0f) * this->m_fScale;

	CUIRender::RenderTriangle(fMiddle, fUpY + 3.0f * this->m_fScale, fLeft, fUpY + (Layout.fUpHeight - 3.0f) * this->m_fScale, fRight, fUpY + (Layout.fUpHeight - 3.0f) * this->m_fScale, this->ScaleAlpha(this->m_iScrollbarHover == LUA_WINDOW_SCROLL_UP ? 0xFFD8A0FF : 0xE0A060FF, fAlpha));
	CUIRender::RenderTriangle(fLeft, fDownY + 3.0f * this->m_fScale, fRight, fDownY + 3.0f * this->m_fScale, fMiddle, fDownY + (Layout.fDownHeight - 3.0f) * this->m_fScale, this->ScaleAlpha(this->m_iScrollbarHover == LUA_WINDOW_SCROLL_DOWN ? 0xFFD8A0FF : 0xE0A060FF, fAlpha));

	if (bScrollable)
	{
		CUIRender::RenderColorQuad(fX, this->m_fY + Layout.fThumbY * this->m_fScale, fWidth, Layout.fThumbHeight, this->ScaleAlpha(this->m_bThumbDragging ? 0xE07038FF : 0xC85A2AE0, fAlpha), this->m_fScale);
	}
}

// S22 IGC_dump.dll sub_10D54C40: modal dim, Lua renderer, clipped controls,
// scrollbar, restore GL attributes. UI resources/bindings remain separate.
bool LuaUIWindow::Render()
{
	if (this->m_bVisible == false || this->m_bDisposed)
	{
		return false;
	}

	glPushAttrib(GL_ALL_ATTRIB_BITS);

	if (this->m_iDimPercent > 0)
	{
		CUIRender::RenderColorQuad(0.0f, 0.0f, UI_SCREEN_WIDTH, UI_SCREEN_HEIGHT, this->m_iDimPercent * 255 / 100, 1.0f);
	}

	this->m_bRendering = true;
	CUIRender::SetLuaRendering(true);
	this->InvokeRender();

	if (this->m_bScroll)
	{
		int iLeft = static_cast<int>(CUIRender::ToScreenX(this->m_fX));
		int iRight = static_cast<int>(CUIRender::ToScreenX(this->m_fX + this->GetContentWidth() * this->m_fScale));
		int iTop = static_cast<int>(CUIRender::ToScreenY(this->m_fY + this->m_fScrollTop * this->m_fScale));
		int iBottom = static_cast<int>(CUIRender::ToScreenY(this->m_fY + this->m_fScrollBottom * this->m_fScale));

		glEnable(GL_SCISSOR_TEST);
		glScissor(iLeft, *(int*)MAIN_WINDOW_HEIGHT - iBottom, iRight - iLeft, iBottom - iTop);
	}

	float fParentY = this->m_fY - (this->m_bScroll ? this->m_fScrollOffset * this->m_fScale : 0.0f);

	// Original iterators can be invalidated by a control callback deleting an ID.
	// Retain the current traversal and its owners until those callbacks return.
	std::vector<std::shared_ptr<LuaUIControl>> Controls = this->m_Controls;

	for (size_t i = 0; i < Controls.size(); i++)
	{
		LuaUIControl* lpControl = Controls[i].get();

		if (lpControl->m_bVisible)
		{
			lpControl->Render(this->m_fX, fParentY, this->m_fScale);
		}
	}

	if (this->m_bScroll)
	{
		glDisable(GL_SCISSOR_TEST);
	}

	this->DrawScrollbar();
	this->m_bRendering = false;
	CUIRender::SetLuaRendering(false);

	glPopAttrib();
	return true;
}

// S22 IGC_dump.dll sub_10D53630: replace ID before constructing a panel.
std::shared_ptr<LuaUIScrollPanel> LuaUIWindow::AddScrollPanel(int iId, float fX, float fY, float fWidth, float fHeight)
{
	this->DeleteControl(iId);
	std::shared_ptr<LuaUIScrollPanel> Panel = std::make_shared<LuaUIScrollPanel>(this, iId, fX, fY, fWidth, fHeight);

	this->AddControl(Panel);
	return Panel;
}

// S22 IGC_dump.dll sub_10D534E0: root model-view factory.
std::shared_ptr<LuaUIModelView> LuaUIWindow::AddModelView(int iId, float fX, float fY, float fWidth, float fHeight)
{
	this->DeleteControl(iId);
	std::shared_ptr<LuaUIModelView> Panel = std::make_shared<LuaUIModelView>(this, iId, fX, fY, fWidth, fHeight);

	this->AddControl(Panel);
	return Panel;
}

