#ifndef LUAUITEXTINPUT_H
#define LUAUITEXTINPUT_H

#include "LuaUIControl.h"
#include <string>

// S22 IGC_dump.dll RTTI LuaUITextInput10EE0EFC, vtable10E887E8.
// Local SDK object: UTF-8 text, byte-indexed caret, single-line WM_CHAR/IME
// editing. No overlay on the native0xC0 object and no new network fields.
class LuaUITextInput : public LuaUIControl
{
public:
	LuaUITextInput(LuaUIWindow* lpParent, int iId, float fX, float fY, float fWidth, float fHeight, int iMaxChars);
	void Render(float fParentX, float fParentY, float fScale);
	bool UpdateMouseEvent(UINT uMsg, float fParentX, float fParentY, float fScale);
	bool UpdateKeyEvent(UINT uMsg, WPARAM wParam, LPARAM lParam);
	void Update();
	bool IsInputActive();
	void ReleaseLuaRefs(LuaUIReleaseMode Mode) override;
	void SetText(const std::string& strText);
	void SetFocus(bool bFocus);
	void SetEnterRef(int iRef);
	int GetBytesUsed() const;
	std::string GetTextCodePage() const;

	int m_iEnterRef;	// Native30, receives the control userdata2C.
	std::string m_strText;	// UTF-8; limits below use different units.
	float m_fFontSize;	//0 uses the font renderer's base size, not a scale.
	bool m_bFocus;
	bool m_bNumeric;	// User input accepts only ASCII digits; SetText does not filter.
	std::string m_strAllow;	// Lua string.match pattern applied to each encoded character.
	int m_iMaxChars;	// Native6C; constructor<=0 defaults to32; counts UTF-8 characters.
	int m_iMaxBytes;	// Native70; positive values limit bytes in configured code page.
	bool m_bStrictCodePage;	// Reject replacement input; native default true.
	BYTE m_byLeadByte;	// Pending ANSI/DBCS lead byte, zero when absent.
	WORD m_wHighSurrogate;	// Pending UTF-16 high surrogate, zero when absent.
	int m_iImeChars;	// Number of subsequent WM_CHAR messages suppressed after IME.
	int m_iMaxValue;	// Numeric upper limit, native default INT_MAX.
	size_t m_iCaretPosition;	// UTF-8 byte offset in text, not a character index.
	bool m_bCaret;
	ULONGLONG m_ullCaretTime;	// Blink interval500ms.
	DWORD m_dwColor;	// Text0xRRGGBBAA, white by default.
	DWORD m_dwBackColor;	// Native default0x000000C8; low byte controls visibility.
	std::string m_strPlaceholder;
	DWORD m_dwPlaceholderColor;	// Native default0x9696969B.
	int m_iPlaceholderAlign;	//0 falls back to m_iAlign, otherwise eLuaControlAlign.
	bool m_bUseIME;	// Native property "ime", true by default.
	int m_iAlign;	// eLuaControlAlign, default left1.

private:
	void AppendChar(DWORD dwChar);
	bool MatchesAllow(const std::string& strChar) const;
	static std::string EncodeChar(DWORD dwChar);
	static int CountChars(const std::string& strText);
	static size_t NextChar(const std::string& strText, size_t iPosition);
	static size_t PreviousChar(const std::string& strText, size_t iPosition);
	static int m_iWindowUnicode;	// Native10EDF9FC, -1 until the first WM_CHAR query.
};

#endif
