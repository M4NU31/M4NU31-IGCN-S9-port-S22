//////////////////////////////////////////////////////////////////////
// LangExtension.h
// S22 code page of the main, dump IGC.dll 22.1.1.0 T4: RTTI CLangExtension (vftable 10E8B318), object 10FDA4B8.
//
// Setup calls Init (10D77080), which is virtualized and runs to its end in the emulator (_port\tools\emu\t_langext.py,
// 27/10/2026, with __isa_available = 1 so the CRT does not take its AVX2 paths): CServerInfoBMD::SetWindowTitle (10D80040,
// title suffix by code page), the code page patches (10D77110) and its native part 10D77010 (the saved originals
// 10FDA4B0 / 10FDA4B4 of the dumped object are Detours trampolines, 0x369B00D8 / 0x369B0120):
//  - MultiByteToWideChar / WideCharToMultiByte with any code page but UTF-8 use the code page of the language
//    (CConfig +0x08) (10D770B0 / 10D770F0);
//  - the charset of the code page (10D76E30) into the main 0x205DC20 (0x81 HANGUL in the main);
//  - jmp 0x7F55E4 -> 10D76A90: the character of a WM_CHAR of the main is converted with that code page (10D76AB0).
// Adaptation: the dump detours kernel32 with Microsoft Detours (not in this project, see FontWatch.h), which also reaches
// the calls of the DLL and of the other modules; here the import slots of the main (0x1D1C190 / 0x1D1C194) are patched,
// so only the main gets the code page.
// The conversions of this unit used by the texts (10D76D00, 10D76BF0, 10D76F50, 10D76B30) are in CLanguage.
#ifndef LANGEXTENSION_H
#define LANGEXTENSION_H

#define MAIN_IAT_MULTIBYTETOWIDECHAR	0x01D1C190	// kernel32!MultiByteToWideChar in the import table of the main
#define MAIN_IAT_WIDECHARTOMULTIBYTE	0x01D1C194	// kernel32!WideCharToMultiByte
#define MAIN_FONT_CHARSET				0x0205DC20	// DWORD charset of the fonts of the main
#define MAIN_CHAR_HOOK					0x007F55E4	// push 0 / push [ebp - 0x1C] (character of the WM_CHAR, in eax)
#define MAIN_CHAR_HOOK_NEXT				0x007F55EC	// dump 10EDFC88: call 0x7F7671 (thiscall, 2 arguments)

typedef int (WINAPI* tMultiByteToWideChar)(UINT CodePage, DWORD dwFlags, LPCCH lpMultiByteStr, int cbMultiByte, LPWSTR lpWideCharStr, int cchWideChar);
typedef int (WINAPI* tWideCharToMultiByte)(UINT CodePage, DWORD dwFlags, LPCWCH lpWideCharStr, int cchWideChar, LPSTR lpMultiByteStr, int cbMultiByte, LPCCH lpDefaultChar, LPBOOL lpUsedDefaultChar);

class CLangExtension
{
public:
	CLangExtension();			// dump 10D76A50 (static init)
	virtual ~CLangExtension();	// dump 10D76A60 (scalar deleting 10D76A70)

	void Init();				// dump 10D77080 (virtualized, by emulation)
	void SetCodePagePatches();	// dump 10D77110: je -> jmp at 0x6E1CEF / 0x89D008 / 0x8DA02B / 0x8DA0F4 with a code page other than 1252

	static std::string ToCodePage(const std::string& strText, bool* lpUsedDefault);	// sub_10D6AE50, UTF-8 to configured code page.
	static std::string FromCodePage(const std::string& strText);	// sub_10D6ACE0, configured code page to UTF-8.
	static void IgnoreCodePageReplacement();	// sub_10D6B020, timestamp only, no emitted log.
	static int GetCharset(int iCodePage);	// dump 10D76E30
	static DWORD __cdecl ConvertChar(char cChar);	// dump 10D76AB0
	static int WINAPI MultiByteToWideCharHook(UINT CodePage, DWORD dwFlags, LPCCH lpMultiByteStr, int cbMultiByte, LPWSTR lpWideCharStr, int cchWideChar);	// dump 10D770B0
	static int WINAPI WideCharToMultiByteHook(UINT CodePage, DWORD dwFlags, LPCWCH lpWideCharStr, int cchWideChar, LPSTR lpMultiByteStr, int cbMultiByte, LPCCH lpDefaultChar, LPBOOL lpUsedDefaultChar);	// dump 10D770F0

	static tMultiByteToWideChar m_lpMultiByteToWideChar;	// 10FDA4B0 original
	static tWideCharToMultiByte m_lpWideCharToMultiByte;	// 10FDA4B4 original

private:
	static ULONGLONG m_ullCodePageWarningTime;	// Native10FB0F60,5000ms throttle of replacement notices.

public:
	DWORD m_dwLastChar;		// +0x04 (10FDA4BC) character of the last WM_CHAR given to ConvertChar (written by CharHook at +4)
};

extern CLangExtension gLangExtension;	// dump 10FDA4B8
#endif
