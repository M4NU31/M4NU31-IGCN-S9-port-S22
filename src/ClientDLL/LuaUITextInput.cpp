#include "stdafx.h"
#include "LuaUITextInput.h"
#include "LuaUIWindow.h"
#include "LuaUIManager.h"
#include "LangExtension.h"
#include "Config.h"
#include "WindowProc.h"
#include "UIRender.h"
#include "FontRenderer.h"
#include <imm.h>
#include <algorithm>
#include <stdexcept>

int LuaUITextInput::m_iWindowUnicode = -1;

// S22 IGC_dump.dll sub_10D56940: text/IME/caret/placeholder defaults.
LuaUITextInput::LuaUITextInput(LuaUIWindow* lpParent, int iId, float fX, float fY, float fWidth, float fHeight, int iMaxChars) : LuaUIControl(lpParent, iId, fX, fY, fWidth, fHeight)
{
	this->m_iEnterRef = LUA_NOREF;
	this->m_fFontSize = 0.0f;
	this->m_bFocus = false;
	this->m_bNumeric = false;
	this->m_iMaxChars = (iMaxChars > 0) ? iMaxChars : 32;
	this->m_iMaxBytes = 0;
	this->m_bStrictCodePage = true;
	this->m_byLeadByte = 0;
	this->m_wHighSurrogate = 0;
	this->m_iImeChars = 0;
	this->m_iMaxValue = INT_MAX;
	this->m_iCaretPosition = 0;
	this->m_bCaret = false;
	this->m_ullCaretTime = GetTickCount64();
	this->m_dwColor = 0xFFFFFFFF;
	this->m_dwBackColor = 0x000000C8;
	this->m_dwPlaceholderColor = 0x9696969B;
	this->m_iPlaceholderAlign = 0;
	this->m_bUseIME = true;
	this->m_iAlign = LUA_ALIGN_LEFT;
}

// S22 IGC_dump.dll sub_10D589A0: original UTF-8 byte construction.
std::string LuaUITextInput::EncodeChar(DWORD dwChar)
{
	std::string strChar;

	if (dwChar < 0x80)
	{
		strChar.push_back(static_cast<char>(dwChar));
	}
	else if (dwChar < 0x800)
	{
		strChar.push_back(static_cast<char>((dwChar >> 6) | 0xC0));
		strChar.push_back(static_cast<char>((dwChar & 0x3F) | 0x80));
	}
	else if (dwChar < 0x10000)
	{
		strChar.push_back(static_cast<char>((dwChar >> 12) | 0xE0));
		strChar.push_back(static_cast<char>(((dwChar >> 6) & 0x3F) | 0x80));
		strChar.push_back(static_cast<char>((dwChar & 0x3F) | 0x80));
	}
	else
	{
		strChar.push_back(static_cast<char>((dwChar >> 18) | 0xF0));
		strChar.push_back(static_cast<char>(((dwChar >> 12) & 0x3F) | 0x80));
		strChar.push_back(static_cast<char>(((dwChar >> 6) & 0x3F) | 0x80));
		strChar.push_back(static_cast<char>((dwChar & 0x3F) | 0x80));
	}

	return strChar;
}

// S22 IGC_dump.dll sub_10D58A90 + sub_10D58B10: lead-byte length, clamped
// to the stored byte count. This is traversal, not a new UTF-8 validator.
size_t LuaUITextInput::NextChar(const std::string& strText, size_t iPosition)
{
	if (iPosition >= strText.size())
	{
		return strText.size();
	}

	BYTE byLead = static_cast<BYTE>(strText[iPosition]);
	size_t iLength = (byLead < 0x80) ? 1 : ((byLead & 0xE0) == 0xC0) ? 2 : ((byLead & 0xF0) == 0xE0) ? 3 : ((byLead & 0xF8) == 0xF0) ? 4 : 1;

	return (std::min)(strText.size(), iPosition + iLength);
}

// S22 IGC_dump.dll sub_10D58AD0: walk backward over continuation bytes.
size_t LuaUITextInput::PreviousChar(const std::string& strText, size_t iPosition)
{
	if (iPosition == 0)
	{
		return 0;
	}

	iPosition--;

	while (iPosition != 0 && (static_cast<BYTE>(strText[iPosition]) & 0xC0) == 0x80)
	{
		iPosition--;
	}

	return iPosition;
}

// S22 IGC_dump.dll sub_10D58A60.
int LuaUITextInput::CountChars(const std::string& strText)
{
	int iCount = 0;

	for (size_t i = 0; i < strText.size(); i = LuaUITextInput::NextChar(strText, i))
	{
		iCount++;
	}

	return iCount;
}

// Local protected boundary: string/global __index and string.match may run Lua.
// Only Lua/POD locals cross the error boundary; no C++ destructor is skipped.
static int MatchAllowedCharacter(lua_State* lpLua)
{
	const LuaUITextInput* lpInput = static_cast<const LuaUITextInput*>(lua_touserdata(lpLua, 2));

	lua_getglobal(lpLua, "string");
	lua_getfield(lpLua, -1, "match");
	lua_pushvalue(lpLua, 1);
	lua_pushlstring(lpLua, lpInput->m_strAllow.data(), lpInput->m_strAllow.size());
	lua_call(lpLua, 2, 1);
	return 1;
}

// S22 IGC_dump.dll sub_10D56CC0: call string.match(char, allow); pattern
// errors permit input as in the original; the protected result/error is popped.
bool LuaUITextInput::MatchesAllow(const std::string& strChar) const
{
	lua_State* lpLua = this->m_lpLua;

	if (this->m_strAllow.empty() || lpLua == NULL)
	{
		return true;
	}

	lua_pushcfunction(lpLua, MatchAllowedCharacter);
	lua_pushlstring(lpLua, strChar.data(), strChar.size());
	lua_pushlightuserdata(lpLua, const_cast<LuaUITextInput*>(this));
	bool bAllowed = true;

	if (lua_pcall(lpLua, 2, 1, 0) == 0)
	{
		bAllowed = lua_type(lpLua, -1) != LUA_TNIL;
	}

	lua_pop(lpLua, 1);
	// The matcher may delete this control through window:delControl/panel:delControl.
	// Its traversal snapshot retains C++ storage, but released refs forbid a write.
	return this->m_lpLua == lpLua && bAllowed;
}

// S22 IGC_dump.dll sub_10D56D70 -> sub_10D6AE50: bytes in the configured
// code page, distinct from both UTF-8 storage and the character limit.
int LuaUITextInput::GetBytesUsed() const
{
	return static_cast<int>(this->GetTextCodePage().size());
}

// S22 IGC_dump.dll sub_10D56DE0 -> sub_10D6AE50.
std::string LuaUITextInput::GetTextCodePage() const
{
	return CLangExtension::ToCodePage(this->m_strText, NULL);
}

// S22 IGC_dump.dll sub_10D58830: programmatic assignment truncates only
// the character count, without applying numeric/allow/code-page input filters.
void LuaUITextInput::SetText(const std::string& strText)
{
	this->m_strText = strText;
	size_t iLength = 0;

	for (int i = 0; i < this->m_iMaxChars && iLength < this->m_strText.size(); i++)
	{
		iLength = LuaUITextInput::NextChar(this->m_strText, iLength);
	}

	if (iLength < this->m_strText.size())
	{
		this->m_strText.resize(iLength);
	}

	this->m_iCaretPosition = this->m_strText.size();
}

// S22 IGC_dump.dll sub_10D56EC0: per-character filters, character limit,
// converted-byte limit/replacement policy, insert at caret, numeric clamp.
void LuaUITextInput::AppendChar(DWORD dwChar)
{
	std::string strChar = LuaUITextInput::EncodeChar(dwChar);

	if (this->m_bNumeric && (dwChar > 0x7F || dwChar < '0' || dwChar > '9'))
	{
		return;
	}

	if (this->MatchesAllow(strChar) == false || LuaUITextInput::CountChars(this->m_strText) >= this->m_iMaxChars)
	{
		return;
	}

	if (this->m_iMaxBytes > 0 || this->m_bStrictCodePage)
	{
		bool bReplaced = false;
		std::string strCandidate = this->m_strText + strChar;
		std::string strEncoded = CLangExtension::ToCodePage(strCandidate, &bReplaced);

		if (this->m_iMaxBytes > 0 && static_cast<int>(strEncoded.size()) > this->m_iMaxBytes)
		{
			return;
		}

		if (bReplaced)
		{
			CLangExtension::IgnoreCodePageReplacement();

			if (this->m_bStrictCodePage)
			{
				return;
			}
		}
	}

	this->m_strText.insert(this->m_iCaretPosition, strChar);
	this->m_iCaretPosition += strChar.size();

	if (this->m_bNumeric && this->m_strText.empty() == false)
	{
		try
		{
			LONGLONG llValue = std::stoll(this->m_strText);

			this->m_strText = std::to_string((std::min)(llValue, static_cast<LONGLONG>(this->m_iMaxValue)));
		}
		catch (const std::exception&)
		{
			this->m_strText = "0";
		}

		this->m_iCaretPosition = this->m_strText.size();
	}
}

// S22 IGC_dump.dll sub_10D586E0: associate IME on focus transition,
// reset incomplete character state and position the caret at the end. Local
// correction: a single active field and no refocus after SDK disposal.
void LuaUITextInput::SetFocus(bool bFocus)
{
	if (bFocus && (this->m_lpLua == NULL || (this->m_lpParent != NULL && this->m_lpParent->m_bDisposed)))
	{
		return;
	}

	// Original mouse traversal stops at the clicked control and leaves earlier
	// fields focused. The existing UI owner clears other fields before this one.
	if (bFocus && !this->m_bRetired && this->m_lpParent != NULL && this->m_lpParent->m_lpUIManager != NULL)
	{
		this->m_lpParent->m_lpUIManager->FocusInput(this);
		if (this->m_lpLua == NULL || (this->m_lpParent != NULL && this->m_lpParent->m_bDisposed))
		{
			return;
		}
	}

	if (this->m_bFocus != bFocus)
	{
		if (!this->m_bRetired && gWindowProc.GetWindow() != NULL)
		{
			if (bFocus && this->m_bUseIME)
			{
				ImmAssociateContextEx(gWindowProc.GetWindow(), NULL, IACE_DEFAULT);
			}
			else
			{
				ImmAssociateContext(gWindowProc.GetWindow(), NULL);
			}
		}

		if (bFocus && (this->m_lpLua == NULL || (this->m_lpParent != NULL && this->m_lpParent->m_bDisposed)))
		{
			return;
		}

		// The association may have already applied the requested focus state.
		if (this->m_bFocus != bFocus)
		{
			this->m_iImeChars = 0;
			this->m_byLeadByte = 0;
			this->m_wHighSurrogate = 0;
		}
	}

	this->m_bFocus = bFocus;

	if (bFocus)
	{
		this->m_iCaretPosition = this->m_strText.size();
	}
}

// S22 IGC_dump.dll sub_10D56E00.
bool LuaUITextInput::IsInputActive()
{
	return this->m_bFocus;
}

// S22 IGC_dump.dll sub_10D57A00: a left down sets focus by inclusive hit.
bool LuaUITextInput::UpdateMouseEvent(UINT uMsg, float fParentX, float fParentY, float fScale)
{
	if (uMsg != WM_LBUTTONDOWN)
	{
		return false;
	}

	bool bHover = this->CheckHover(fParentX, fParentY, fScale);

	this->SetFocus(bHover);
	return bHover;
}

// S22 IGC_dump.dll sub_10D588D0: focused caret toggles every500ms;
// an unfocused field suppresses the caret without changing its last tick.
void LuaUITextInput::Update()
{
	if (this->m_bFocus == false)
	{
		this->m_bCaret = false;
		return;
	}

	ULONGLONG ullNow = GetTickCount64();

	if (ullNow - this->m_ullCaretTime >= 500)
	{
		this->m_ullCaretTime = ullNow;
		this->m_bCaret = this->m_bCaret == false;
	}
}

// Local SDK assignment for the native onEnter setter sub_10D5C1F0.
void LuaUITextInput::SetEnterRef(int iRef)
{
	this->ReplaceRef(&this->m_iEnterRef, iRef);
}

// S22 IGC_dump.dll sub_10D57B10 is shared by Button and TextInput: base
// refs28/2C then callback30. Window close also clears local input state.
void LuaUITextInput::ReleaseLuaRefs(LuaUIReleaseMode Mode)
{
	if (this->m_lpLua == NULL)
	{
		return;
	}

	this->ReplaceRef(&this->m_iRenderRef, LUA_NOREF);
	this->ReplaceRef(&this->m_iSelfRef, LUA_NOREF);
	this->ReplaceRef(&this->m_iEnterRef, LUA_NOREF);
	if (Mode == LuaUIReleaseMode::Retire)
	{
		this->m_bRetired = true;
	}
	else
	{
		this->m_lpLua = NULL;
		this->m_lpParent = NULL;
	}

	if (Mode == LuaUIReleaseMode::Close)
	{
		this->SetFocus(false);
		this->m_iImeChars = 0;
		this->m_byLeadByte = 0;
		this->m_wHighSurrogate = 0;
	}
}

// S22 IGC_dump.dll sub_10D57550: Unicode/ANSI WM_CHAR and WM_IME_CHAR,
// duplicate IME suppression, arrows/backspace/enter/escape. Corrected ANSI
// lead detection uses the configured page; Enter/Escape also release IME. No clipboard or
// selection callback is invented; other focused KEYDOWN messages are consumed.
bool LuaUITextInput::UpdateKeyEvent(UINT uMsg, WPARAM wParam, LPARAM lParam)
{
	if (this->m_bFocus == false)
	{
		return false;
	}

	if (uMsg == WM_IME_CHAR)
	{
		if (IsWindowUnicode(gWindowProc.GetWindow()))
		{
			WORD wChar = static_cast<WORD>(wParam);

			if (wChar >= 0xD800 && wChar <= 0xDBFF)
			{
				this->m_wHighSurrogate = wChar;
			}
			else if (wChar >= 0xDC00 && wChar <= 0xDFFF && this->m_wHighSurrogate != 0)
			{
				DWORD dwChar = 0x10000 + ((this->m_wHighSurrogate - 0xD800) << 10) + (wChar - 0xDC00);

				this->m_wHighSurrogate = 0;
				this->AppendChar(dwChar);
			}
			else
			{
				this->AppendChar(wChar);
			}
		}
		else
		{
			char szChar[2] = { static_cast<char>(wParam >> 8), static_cast<char>(wParam) };
			WCHAR szWide[2]{};
			const char* lpszChar = (wParam > 0xFF) ? szChar : &szChar[1];
			int iBytes = (wParam > 0xFF) ? 2 : 1;

			// Native LangExtension detours non-UTF8 conversions to this code page.
			if (MultiByteToWideChar(g_Config.GetCodePage(), 0, lpszChar, iBytes, szWide, 2) > 0)
			{
				this->AppendChar(szWide[0]);
			}
		}

		DWORD dwImeChars = static_cast<DWORD>(this->m_iImeChars) + 1u;
		memcpy(&this->m_iImeChars, &dwImeChars, sizeof(dwImeChars));
		return true;
	}

	if (uMsg == WM_CHAR)
	{
		if (wParam < 0x20)
		{
			this->m_iImeChars = 0;
		}
		else if (this->m_iImeChars > 0)
		{
			this->m_iImeChars--;
			return true;
		}

		if (LuaUITextInput::m_iWindowUnicode < 0)
		{
			LuaUITextInput::m_iWindowUnicode = IsWindowUnicode(gWindowProc.GetWindow()) ? 1 : 0;
		}

		if (this->m_wHighSurrogate != 0)
		{
			WORD wHigh = this->m_wHighSurrogate;
			WORD wChar = static_cast<WORD>(wParam);

			this->m_wHighSurrogate = 0;

			if (wChar >= 0xDC00 && wChar <= 0xDFFF)
			{
				this->AppendChar(0x10000 + ((wHigh - 0xD800) << 10) + (wChar - 0xDC00));
			}

			return true;
		}

		if (this->m_byLeadByte != 0)
		{
			char szChar[2] = { static_cast<char>(this->m_byLeadByte), static_cast<char>(wParam) };
			WCHAR szWide[2]{};

			this->m_byLeadByte = 0;

			if (MultiByteToWideChar(g_Config.GetCodePage(), 0, szChar, 2, szWide, 2) > 0)
			{
				this->AppendChar(szWide[0]);
			}

			return true;
		}

		if (wParam == VK_BACK)
		{
			if (this->m_iCaretPosition != 0 && this->m_strText.empty() == false)
			{
				size_t iPrevious = LuaUITextInput::PreviousChar(this->m_strText, this->m_iCaretPosition);

				this->m_strText.erase(iPrevious, this->m_iCaretPosition - iPrevious);
				this->m_iCaretPosition = iPrevious;
			}
		}
		else if (wParam == VK_RETURN)
		{
			this->Invoke(this->m_iEnterRef);
			this->SetFocus(false);
		}
		else if (wParam >= 0x20)
		{
			if (LuaUITextInput::m_iWindowUnicode != 0)
			{
				WORD wChar = static_cast<WORD>(wParam);

				if (wChar >= 0xD800 && wChar <= 0xDBFF)
				{
					this->m_wHighSurrogate = wChar;
				}
				else
				{
					this->AppendChar(wChar);
				}
			}
			else if (IsDBCSLeadByteEx(g_Config.GetCodePage(), static_cast<BYTE>(wParam)))
			{
				this->m_byLeadByte = static_cast<BYTE>(wParam);
			}
			else
			{
				char szChar = static_cast<char>(wParam);
				WCHAR wChar = 0;

				if (MultiByteToWideChar(g_Config.GetCodePage(), 0, &szChar, 1, &wChar, 1) > 0)
				{
					this->AppendChar(wChar);
				}
			}
		}

		return true;
	}

	if (uMsg == WM_KEYDOWN)
	{
		switch (wParam)
		{
			case VK_ESCAPE:
			{
				this->SetFocus(false);
				break;
			}

			case VK_LEFT:
			{
				this->m_iCaretPosition = LuaUITextInput::PreviousChar(this->m_strText, this->m_iCaretPosition);
				break;
			}

			case VK_RIGHT:
			{
				this->m_iCaretPosition = LuaUITextInput::NextChar(this->m_strText, this->m_iCaretPosition);
				break;
			}
		}

		return true;
	}

	return false;
}

// S22 IGC_dump.dll sub_10D58170: custom renderer or background/text,
// placeholder alignment, measured UTF-8 caret and IME candidate positioning.
void LuaUITextInput::Render(float fParentX, float fParentY, float fScale)
{
	float fX = fParentX + this->m_fX * fScale;
	float fY = fParentY + this->m_fY * fScale;

	if (this->m_iRenderRef != LUA_NOREF && this->m_iRenderRef != LUA_REFNIL && this->m_lpParent != NULL)
	{
		this->Invoke(this->m_iRenderRef);
		return;
	}

	if ((this->m_dwBackColor & 0xFF) != 0)
	{
		CUIRender::RenderColorQuad(fX, fY, this->m_fWidth, this->m_fHeight, this->m_dwBackColor, fScale);
	}

	bool bPlaceholder = this->m_strText.empty() && this->m_strPlaceholder.empty() == false;
	DWORD dwColor = bPlaceholder ? this->m_dwPlaceholderColor : this->m_dwColor;
	int iAlign = (bPlaceholder && this->m_iPlaceholderAlign != 0) ? this->m_iPlaceholderAlign : this->m_iAlign;
	int iFontAlign = (iAlign == LUA_ALIGN_CENTER) ? FONT_ALIGN_CENTER : (iAlign == LUA_ALIGN_RIGHT) ? FONT_ALIGN_RIGHT : FONT_ALIGN_LEFT;
	float fTextX = fX + 2.0f * fScale;
	LUA_CONTROL_TEXT_LAYOUT Layout = this->GetTextLayout(fTextX, fY, this->m_fWidth - 4.0f, this->m_fHeight, fScale);
	LUA_CONTROL_TEXT_COLOR Color = this->GetTextColor(dwColor);
	const std::string& strText = bPlaceholder ? this->m_strPlaceholder : this->m_strText;

	gFontRenderer.RenderText(strText, Layout.fX, Layout.fY, Layout.fWidth, Layout.fHeight, this->GetFontScale(this->m_fFontSize), Color.fRed, Color.fGreen, Color.fBlue, Color.fAlpha, iFontAlign, false);

	if (this->m_bFocus == false || this->m_bCaret == false)
	{
		return;
	}

	size_t iCaret = (std::min)(this->m_iCaretPosition, this->m_strText.size());
	float fPrefixWidth = gFontRenderer.MeasureText(this->m_strText.substr(0, iCaret), false, this->m_fFontSize);
	float fTextWidth = gFontRenderer.MeasureText(this->m_strText, false, this->m_fFontSize);
	float fCaretX = CUIRender::ToScreenX(fTextX);

	if (this->m_iAlign == LUA_ALIGN_RIGHT)
	{
		fCaretX += CUIRender::ToScreenX(this->m_fWidth - 4.0f) * fScale - fTextWidth;
	}
	else if (this->m_iAlign == LUA_ALIGN_CENTER)
	{
		fCaretX += (CUIRender::ToScreenX(this->m_fWidth - 4.0f) * fScale - fTextWidth) * 0.5f;
	}

	fCaretX += fPrefixWidth;
	fCaretX += 1.0f;
	float fCaretTop = CUIRender::ToScreenY(fY) + 2.0f;
	float fCaretHeight = CUIRender::ToScreenY(this->m_fHeight) * fScale - 4.0f;

	if (this->m_bUseIME && gWindowProc.GetWindow() != NULL)
	{
		HIMC hContext = ImmGetContext(gWindowProc.GetWindow());

		if (hContext != NULL)
		{
			int iCaretX = static_cast<int>(fCaretX);
			int iBottom = static_cast<int>(CUIRender::ToScreenY(fY) + CUIRender::ToScreenY(this->m_fHeight) * fScale);
			COMPOSITIONFORM Composition{};
			CANDIDATEFORM Candidate{};

			Composition.dwStyle = CFS_POINT;
			Composition.ptCurrentPos.x = iCaretX;
			Composition.ptCurrentPos.y = iBottom;
			ImmSetCompositionWindow(hContext, &Composition);

			Candidate.dwIndex = 0;
			Candidate.dwStyle = CFS_CANDIDATEPOS;
			Candidate.ptCurrentPos.x = iCaretX;
			Candidate.ptCurrentPos.y = iBottom;
			ImmSetCandidateWindow(hContext, &Candidate);
			ImmReleaseContext(gWindowProc.GetWindow(), hContext);
		}
	}

	float fBottom = static_cast<float>(*(int*)MAIN_WINDOW_HEIGHT) - fCaretTop - fCaretHeight;

	glPushAttrib(GL_CURRENT_BIT | GL_ENABLE_BIT);
	glDisable(GL_TEXTURE_2D);
	glColor4ub(255, 255, 255, 255);
	glBegin(GL_LINES);
	glVertex2f(fCaretX, fBottom);
	glVertex2f(fCaretX, fBottom + fCaretHeight);
	glEnd();
	glPopAttrib();
}
