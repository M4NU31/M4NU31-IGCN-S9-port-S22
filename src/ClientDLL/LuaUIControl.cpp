#include "stdafx.h"
#include "LuaUIControl.h"
#include "LuaUIWindow.h"
#include "NewUIManager.h"
#include "CharacterInfo.h"
#include "UIRender.h"
#include "FontRenderer.h"

// S22 IGC_dump.dll sub_10D567B0: geometry, parent, visible/state and two refs.
LuaUIControl::LuaUIControl(LuaUIWindow* lpParent, int iId, float fX, float fY, float fWidth, float fHeight)
{
	this->m_iId = iId;
	this->m_fX = fX;
	this->m_fY = fY;
	this->m_fWidth = fWidth;
	this->m_fHeight = fHeight;
	this->m_bVisible = true;
	this->m_iState = LUA_BUTTON_NORMAL;
	this->m_bHover = false;
	this->m_lpParent = lpParent;
	this->m_iRenderRef = LUA_NOREF;
	this->m_iSelfRef = LUA_NOREF;
	this->m_lpLua = (lpParent != NULL) ? lpParent->m_lpLua : NULL;
}

// S22 IGC_dump.dll sub_10D56B10: C++ storage only; refs use10D57B50.
LuaUIControl::~LuaUIControl()
{
}

// S22 IGC_dump.dll sub_10D579F0: the base control does not take mouse events.
bool LuaUIControl::UpdateMouseEvent(UINT uMsg, float fParentX, float fParentY, float fScale)
{
	return false;
}

// S22 IGC_dump.dll sub_10D57540: default key handler.
bool LuaUIControl::UpdateKeyEvent(UINT uMsg, WPARAM wParam, LPARAM lParam)
{
	return false;
}

// S22 IGC_dump.dll sub_10D588C0: default update is empty.
void LuaUIControl::Update()
{
}

// S22 IGC_dump.dll sub_10D58990: default layout is empty.
void LuaUIControl::UpdateLayout(float fParentX, float fParentY, float fScale)
{
}

// S22 IGC_dump.dll sub_10D24770: default control has no active text input.
bool LuaUIControl::IsInputActive()
{
	return false;
}

// Local SDK reference replacement serving original binding sub_10D5A5B0.
void LuaUIControl::ReplaceRef(int* lpRef, int iRef)
{
	if (this->m_lpLua == NULL)
	{
		return;
	}

	luaL_unref(this->m_lpLua, LUA_REGISTRYINDEX, *lpRef);
	*lpRef = iRef;
}

// Local assignment for native render ref28, set by sub_10D5AD10.
void LuaUIControl::SetRenderRef(int iRef)
{
	this->ReplaceRef(&this->m_iRenderRef, iRef);
}

// Local userdata ownership for native factories and callback self ref2C.
void LuaUIControl::SetSelfRef(int iRef)
{
	this->ReplaceRef(&this->m_iSelfRef, iRef);
}

// S22 IGC_dump.dll sub_10D57B50 releases refs28/2C. Window close also
// invalidates the SDK handle, including userdata retained outside the tree.
void LuaUIControl::ReleaseLuaRefs(LuaUIReleaseMode Mode)
{
	if (this->m_lpLua == NULL)
	{
		return;
	}

	this->ReplaceRef(&this->m_iRenderRef, LUA_NOREF);
	this->ReplaceRef(&this->m_iSelfRef, LUA_NOREF);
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

// S22 IGC_dump.dll sub_10D56E10: main capture/release delay, inclusive bounds.
bool LuaUIControl::CheckHover(float fParentX, float fParentY, float fScale) const
{
	if (gNewUIManager.m_bMainCapture || gNewUIManager.IsReleaseDelay())
	{
		return false;
	}

	float fX = fParentX + this->m_fX * fScale;
	float fY = fParentY + this->m_fY * fScale;
	float fMouseX = static_cast<float>(gCharacterInfo.m_iMouseX);
	float fMouseY = static_cast<float>(gCharacterInfo.m_iMouseY);

	return fMouseX >= fX && fMouseX <= fX + this->m_fWidth * fScale && fMouseY >= fY && fMouseY <= fY + this->m_fHeight * fScale;
}

// Local control-to-window forwarding used by native10D579A0/10D57C04.
// The original window owns the error counter and receives this control's self.
void LuaUIControl::Invoke(int iRef)
{
	if (this->m_lpParent != NULL && this->m_lpLua != NULL)
	{
		this->m_lpParent->Invoke(iRef, this->m_iSelfRef, false);
	}
}

// S22 IGC_dump.dll sub_10D574E0: bottom anchor and scaled physical text box.
LUA_CONTROL_TEXT_LAYOUT LuaUIControl::GetTextLayout(float fX, float fY, float fWidth, float fHeight, float fScale)
{
	LUA_CONTROL_TEXT_LAYOUT Layout{};

	Layout.fX = fX;
	Layout.fY = fY + fHeight * fScale;
	Layout.fWidth = CUIRender::ToScreenX(fWidth) * fScale;
	Layout.fHeight = CUIRender::ToScreenY(fHeight) * fScale;
	return Layout;
}

// S22 IGC_dump.dll sub_10D57A60: packed RGBA to the font renderer's units.
LUA_CONTROL_TEXT_COLOR LuaUIControl::GetTextColor(DWORD dwColor)
{
	LUA_CONTROL_TEXT_COLOR Color{};

	Color.fRed = static_cast<float>((dwColor >> 24) & 0xFF);
	Color.fGreen = static_cast<float>((dwColor >> 16) & 0xFF);
	Color.fBlue = static_cast<float>((dwColor >> 8) & 0xFF);
	Color.fAlpha = static_cast<float>(dwColor & 0xFF) / UI_COLOR_MAX;
	return Color;
}

// Local common scalar from native10D57E03/10D58042/10D580DB.
float LuaUIControl::GetFontScale(float fSize)
{
	return (fSize > 0.0f) ? fSize / static_cast<float>(gFontRenderer.GetSize()) : 1.0f;
}
