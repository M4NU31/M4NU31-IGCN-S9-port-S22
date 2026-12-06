//////////////////////////////////////////////////////////////////////
// LangExtension.cpp
#include "stdafx.h"
#include "LangExtension.h"
#include "HookManager.h"
#include "Config.h"
#include "ServerInfo.h"

CLangExtension gLangExtension;
ULONGLONG CLangExtension::m_ullCodePageWarningTime = 0;

tMultiByteToWideChar CLangExtension::m_lpMultiByteToWideChar = NULL;
tWideCharToMultiByte CLangExtension::m_lpWideCharToMultiByte = NULL;

static DWORD g_dwCharHookNext = MAIN_CHAR_HOOK_NEXT;

// dump 10D76A90 (jmp at 0x7F55E4): the character in eax converted by ConvertChar instead of [ebp - 0x1C]; as the dump,
// the argument of ConvertChar stays on the stack (the frame of the main is left with leave)
static void __declspec(naked) CharHook()
{
	__asm
	{
		MOV DWORD PTR DS:[gLangExtension + 4], EAX;
		PUSH DWORD PTR DS:[gLangExtension + 4];
		CALL CLangExtension::ConvertChar;
		PUSH 0;
		PUSH EAX;
		LEA ECX, SS:[EBP - 0x2C];
		JMP DWORD PTR DS:[g_dwCharHookNext];
	}
}

// dump 10D76A50
CLangExtension::CLangExtension()
{
	this->m_dwLastChar = 0;
}

// dump 10D76A60
CLangExtension::~CLangExtension()
{
}

// dump 10D77080 / 10D77010: Init (virtualized, recovered by emulation) and its native part 10D77010
void CLangExtension::Init()
{
	int iCodePage = g_Config.GetCodePage();

	g_ServerInfo.SetWindowTitle(iCodePage);	// 10D80040

	this->SetCodePagePatches();	// 10D77110

	// 10D77010

	m_lpMultiByteToWideChar = *(tMultiByteToWideChar*)MAIN_IAT_MULTIBYTETOWIDECHAR;
	m_lpWideCharToMultiByte = *(tWideCharToMultiByte*)MAIN_IAT_WIDECHARTOMULTIBYTE;

	ChangeAddress(MAIN_IAT_MULTIBYTETOWIDECHAR, (DWORD)&CLangExtension::MultiByteToWideCharHook);
	ChangeAddress(MAIN_IAT_WIDECHARTOMULTIBYTE, (DWORD)&CLangExtension::WideCharToMultiByteHook);

	ChangeAddress(MAIN_FONT_CHARSET, CLangExtension::GetCharset(iCodePage));

	SetOp(MAIN_CHAR_HOOK, ASM_JMP, (DWORD)&CharHook);
}

// dump 10D77110
void CLangExtension::SetCodePagePatches()
{
	if (g_Config.GetCodePage() == 1252)
	{
		return;
	}

	MemSet(0x006E1CEF, ASM_JMPS, 1);
	MemSet(0x0089D008, ASM_JMPS, 1);
	MemSet(0x008DA02B, ASM_JMPS, 1);
	MemSet(0x008DA0F4, ASM_JMPS, 1);
}

// dump 10D76E30: GDI charset of a code page (DEFAULT_CHARSET for the others)
int CLangExtension::GetCharset(int iCodePage)
{
	switch (iCodePage)
	{
		case 874:
			return THAI_CHARSET;

		case 932:
			return SHIFTJIS_CHARSET;

		case 936:
			return GB2312_CHARSET;

		case 949:
			return HANGUL_CHARSET;

		case 950:
			return CHINESEBIG5_CHARSET;

		case 1250:
			return EASTEUROPE_CHARSET;

		case 1251:
			return RUSSIAN_CHARSET;

		case 1252:
			return ANSI_CHARSET;

		case 1253:
			return GREEK_CHARSET;

		case 1254:
			return TURKISH_CHARSET;

		case 1255:
			return HEBREW_CHARSET;

		case 1256:
			return ARABIC_CHARSET;

		case 1257:
			return BALTIC_CHARSET;

		case 1258:
			return VIETNAMESE_CHARSET;
	}

	return DEFAULT_CHARSET;
}

// dump 10D76AB0: first UTF-16 unit of the character in the code page of the language (zero extended), 0 on failure
DWORD __cdecl CLangExtension::ConvertChar(char cChar)
{
	char szChar[2] = { cChar, 0 };

	int iSize = MultiByteToWideChar(g_Config.GetCodePage(), 0, szChar, -1, NULL, 0);

	if (iSize == 0)
	{
		return 0;
	}

	wchar_t* lpszWide = (wchar_t*)malloc(iSize * sizeof(wchar_t));

	if (lpszWide == NULL)
	{
		return 0;
	}

	if (MultiByteToWideChar(g_Config.GetCodePage(), 0, szChar, -1, lpszWide, iSize) == 0)
	{
		free(lpszWide);
		return 0;
	}

	DWORD dwChar = (WORD)lpszWide[0];

	free(lpszWide);

	return dwChar;
}

// dump 10D770B0
int WINAPI CLangExtension::MultiByteToWideCharHook(UINT CodePage, DWORD dwFlags, LPCCH lpMultiByteStr, int cbMultiByte, LPWSTR lpWideCharStr, int cchWideChar)
{
	if (CodePage != CP_UTF8)
	{
		CodePage = g_Config.GetCodePage();
	}

	return m_lpMultiByteToWideChar(CodePage, dwFlags, lpMultiByteStr, cbMultiByte, lpWideCharStr, cchWideChar);
}

// dump 10D770F0
int WINAPI CLangExtension::WideCharToMultiByteHook(UINT CodePage, DWORD dwFlags, LPCWCH lpWideCharStr, int cchWideChar, LPSTR lpMultiByteStr, int cbMultiByte, LPCCH lpDefaultChar, LPBOOL lpUsedDefaultChar)
{
	if (CodePage != CP_UTF8)
	{
		CodePage = g_Config.GetCodePage();
	}

	return m_lpWideCharToMultiByte(CodePage, dwFlags, lpWideCharStr, cchWideChar, lpMultiByteStr, cbMultiByte, lpDefaultChar, lpUsedDefaultChar);
}

// S22 IGC_dump.dll sub_10D6AE50: shared Lua UI UTF-8/code-page conversion.
// Uses the existing language owner; paths and the global language are unchanged.
std::string CLangExtension::ToCodePage(const std::string& strText, bool* lpUsedDefault)
{
	if (lpUsedDefault != NULL)
	{
		*lpUsedDefault = false;
	}

	UINT uiCodePage = static_cast<UINT>(g_Config.GetCodePage());

	if (strText.empty() || uiCodePage == CP_UTF8)
	{
		return strText;
	}

	int iWideSize = MultiByteToWideChar(CP_UTF8, 0, strText.data(), static_cast<int>(strText.size()), NULL, 0);

	if (iWideSize <= 0)
	{
		return strText;
	}

	std::wstring strWide(iWideSize, 0);

	MultiByteToWideChar(CP_UTF8, 0, strText.data(), static_cast<int>(strText.size()), &strWide[0], iWideSize);

	uiCodePage = static_cast<UINT>(g_Config.GetCodePage());

	int iBytes = WideCharToMultiByte(uiCodePage, 0, strWide.data(), iWideSize, NULL, 0, NULL, NULL);

	if (iBytes <= 0)
	{
		return strText;
	}

	std::string strEncoded(iBytes, 0);
	BOOL bUsedDefault = FALSE;
	bool bDetectDefault = uiCodePage != CP_UTF8 && uiCodePage != CP_UTF7 && uiCodePage != 54936;

	WideCharToMultiByte(uiCodePage, 0, strWide.data(), iWideSize, &strEncoded[0], iBytes, NULL, bDetectDefault ? &bUsedDefault : NULL);

	if (lpUsedDefault != NULL && bDetectDefault && bUsedDefault != FALSE)
	{
		*lpUsedDefault = true;
	}

	return strEncoded;
}

// S22 IGC_dump.dll sub_10D6B020: only the5000ms timestamp is updated.
// The original has no console call; do not invent a warning or Lua callback.
void CLangExtension::IgnoreCodePageReplacement()
{
	ULONGLONG ullNow = GetTickCount64();

	if (ullNow - CLangExtension::m_ullCodePageWarningTime >= 5000)
	{
		CLangExtension::m_ullCodePageWarningTime = ullNow;
	}
}

// S22 IGC_dump.dll sub_10D6ACE0: exact byte lengths, configured page to UTF-8.
// Empty/UTF-8 input or a failed size query preserves the original bytes; fills publish their buffer.
std::string CLangExtension::FromCodePage(const std::string& strText)
{
	UINT uiCodePage = static_cast<UINT>(g_Config.GetCodePage());

	if (strText.empty() || uiCodePage == CP_UTF8)
	{
		return strText;
	}

	int iWideSize = MultiByteToWideChar(uiCodePage, 0, strText.data(), static_cast<int>(strText.size()), NULL, 0);

	if (iWideSize <= 0)
	{
		return strText;
	}

	std::wstring strWide(iWideSize, 0);

	MultiByteToWideChar(uiCodePage, 0, strText.data(), static_cast<int>(strText.size()), &strWide[0], iWideSize);
	int iBytes = WideCharToMultiByte(CP_UTF8, 0, strWide.data(), iWideSize, NULL, 0, NULL, NULL);

	if (iBytes <= 0)
	{
		return strText;
	}

	std::string strUtf8(iBytes, 0);

	WideCharToMultiByte(CP_UTF8, 0, strWide.data(), iWideSize, &strUtf8[0], iBytes, NULL, NULL);
	return strUtf8;
}
