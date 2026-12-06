//////////////////////////////////////////////////////////////////////
// FontRenderer.cpp
#include "stdafx.h"
#include "FontRenderer.h"
#include "UIRender.h"
#include <climits>
#include "Config.h"
#include "Language.h"
#include <iostream>
#include <dwrite.h>
#include FT_GLYPH_H
#include FT_OUTLINE_H
#include FT_MODULE_H
#include FT_DRIVER_H

#pragma comment(lib, "dwrite.lib")
#pragma comment(lib, "freetype.lib")	// FreeType\freetype.lib: import library of the freetype.dll of the client

CFontLoader gFontLoader;
CFontRenderer gFontRenderer;

// dump 10E8EAA8: CLanguage section 0, text 6 (neither the font nor ARIALUNI.TTF): font name, path of ARIALUNI.TTF
static const wchar_t* g_lpszFontMissingFile = L"The game cannot start because it has no font to display text with.\n\nThe font '%s' is not available on this computer, and the font file that comes with the game could not be opened:\n%s\n\nPlease reinstall the game client, or install that font, and try again.";

// dump 10E8ECA8: CLanguage section 0, text 8 (the configured font is not installed): font name
static const wchar_t* g_lpszFontNotInstalled = L"The game needs the font '%s', which is not installed on this computer.\n\nPlease install it and start the game again.";

// dump 10E8ED90: CLanguage section 0, text 7 (title)
static const wchar_t* g_lpszFontErrorTitle = L"Cannot start the game";

// dump 10FE3980 / 10FE3A7F: gamma table and its "ready" flag. The dump never sets the flag, so the table is rebuilt for
// every new glyph; kept as is.
static BYTE g_btFontGamma[256];
static bool g_bFontGammaReady = false;

// dump 10DB3CF0: [InstallFont] Check 0 = no check; 1 = the configured font must be installed (ARIALUNI.TTF when Name is
// unset); 2 or more = the configured font or ARIALUNI.TTF. Otherwise message (CLanguage section 0) and exit.
void CFontLoader::CheckFont()
{
	std::wstring strDefaultPath = CConfig::GetFilePathW(FONT_DEFAULT_FILE);
	wchar_t szName[FONT_NAME_SIZE];

	GetFontName(szName);

	int iCheck = g_Config.GetFontCheck();

	if (iCheck == 0)
	{
		return;
	}

	bool bNamed = false;
	bool bInstalled = false;

	if (szName[0] != 0 && lstrcmpW(szName, FONT_NAME_NONE) != 0)
	{
		bNamed = true;
		bInstalled = IsFontInstalled(szName);
	}

	bool bDefaultFile = GetFileAttributesW(strDefaultPath.c_str()) != INVALID_FILE_ATTRIBUTES;

	if (iCheck >= 2 || bNamed == false)
	{
		if (bInstalled != false || bDefaultFile != false)
		{
			return;
		}
	}
	else if (bInstalled != false)
	{
		return;
	}

	wchar_t szMessage[FONT_ERROR_SIZE];

	memset(szMessage, 0, sizeof(szMessage));

	std::wstring strFormat = (bDefaultFile == false) ? gLanguage.GetTextW(LANGUAGE_GAME_WINDOW, 6, g_lpszFontMissingFile) : gLanguage.GetTextW(LANGUAGE_GAME_WINDOW, 8, g_lpszFontNotInstalled);

	swprintf_s(szMessage, FONT_ERROR_SIZE, strFormat.c_str(), szName, strDefaultPath.c_str());

	std::wstring strTitle = gLanguage.GetTextW(LANGUAGE_GAME_WINDOW, 7, g_lpszFontErrorTitle);

	MessageBoxW(NULL, szMessage, strTitle.c_str(), MB_ICONERROR | MB_SETFOREGROUND | MB_TOPMOST);
	TerminateProcess(GetCurrentProcess(), 0);
	ExitProcess(0);
}

// dump 10DB4A70: font of config.ini by DirectWrite, then by GDI, then ARIALUNI.TTF of the main folder
bool CFontLoader::LoadFace(FT_Library lpLibrary, FT_Face* lpFace)
{
	std::wstring strDefaultPath = CConfig::GetFilePathW(FONT_DEFAULT_FILE);
	wchar_t szName[FONT_NAME_SIZE];

	GetFontName(szName);

	bool bResult = false;

	if (szName[0] != 0 && lstrcmpW(szName, FONT_NAME_NONE) != 0)
	{
		std::wstring strPath;
		UINT32 iIndex = 0;

		if (FindFontFile(szName, &strPath, &iIndex) != false)
		{
			bResult = this->LoadFile(lpLibrary, lpFace, strPath.c_str(), iIndex);
		}

		if (bResult == false)
		{
			bResult = this->LoadSystemFont(lpLibrary, lpFace, szName);
		}
	}

	if (bResult == false)
	{
		bResult = this->LoadFile(lpLibrary, lpFace, strDefaultPath.c_str(), 0);
	}

	return bResult;
}

// dump 10DB4C80
void CFontLoader::Clear()
{
	this->m_FontData.clear();
	this->m_FontData.shrink_to_fit();
}

// dump 10DB3F20: scalable face with a Unicode charmap
bool CFontLoader::IsFaceUsable(FT_Face lpFace)
{
	if (lpFace == NULL || (lpFace->face_flags & FT_FACE_FLAG_SCALABLE) == 0)
	{
		return false;
	}

	return FT_Select_Charmap(lpFace, FT_ENCODING_UNICODE) == 0;
}

// dump 10DB4900: family of the system collection with that name (any of its localized names); the caller releases it
IDWriteFontFamily* CFontLoader::FindFamily(IDWriteFactory* lpFactory, const wchar_t* lpszName)
{
	IDWriteFontCollection* lpCollection = NULL;

	if (FAILED(lpFactory->GetSystemFontCollection(&lpCollection, FALSE)) || lpCollection == NULL)
	{
		return NULL;
	}

	IDWriteFontFamily* lpResult = NULL;
	UINT32 iCount = lpCollection->GetFontFamilyCount();

	for (UINT32 i = 0; i < iCount && lpResult == NULL; i++)
	{
		IDWriteFontFamily* lpFamily = NULL;

		if (FAILED(lpCollection->GetFontFamily(i, &lpFamily)) || lpFamily == NULL)
		{
			continue;
		}

		IDWriteLocalizedStrings* lpNames = NULL;

		if (SUCCEEDED(lpFamily->GetFamilyNames(&lpNames)) && lpNames != NULL)
		{
			UINT32 iNames = lpNames->GetCount();

			for (UINT32 n = 0; n < iNames; n++)
			{
				wchar_t szFamily[FONT_NAME_SIZE];

				memset(szFamily, 0, sizeof(szFamily));

				if (SUCCEEDED(lpNames->GetString(n, szFamily, FONT_NAME_SIZE)) && lstrcmpiW(szFamily, lpszName) == 0)
				{
					lpResult = lpFamily;
					break;
				}
			}

			lpNames->Release();
		}

		if (lpResult == NULL)
		{
			lpFamily->Release();
		}
	}

	lpCollection->Release();
	return lpResult;
}

// dump 10DB3F50: file path and face index of the regular font of the family (local font file loader)
bool CFontLoader::GetFamilyFile(IDWriteFontFamily* lpFamily, std::wstring* lpPath, UINT32* lpIndex)
{
	IDWriteFont* lpFont = NULL;

	if (FAILED(lpFamily->GetFirstMatchingFont(DWRITE_FONT_WEIGHT_NORMAL, DWRITE_FONT_STRETCH_NORMAL, DWRITE_FONT_STYLE_NORMAL, &lpFont)))
	{
		return false;
	}

	bool bResult = false;
	IDWriteFontFace* lpFace = NULL;

	if (SUCCEEDED(lpFont->CreateFontFace(&lpFace)))
	{
		UINT32 iFiles = 1;
		IDWriteFontFile* lpFile = NULL;

		if (SUCCEEDED(lpFace->GetFiles(&iFiles, &lpFile)) && lpFile != NULL)
		{
			const void* lpKey = NULL;
			UINT32 iKeySize = 0;
			IDWriteFontFileLoader* lpLoader = NULL;

			if (SUCCEEDED(lpFile->GetReferenceKey(&lpKey, &iKeySize)) && SUCCEEDED(lpFile->GetLoader(&lpLoader)))
			{
				IDWriteLocalFontFileLoader* lpLocalLoader = NULL;

				if (SUCCEEDED(lpLoader->QueryInterface(__uuidof(IDWriteLocalFontFileLoader), (void**)&lpLocalLoader)))
				{
					UINT32 iLength = 0;

					if (SUCCEEDED(lpLocalLoader->GetFilePathLengthFromKey(lpKey, iKeySize, &iLength)))
					{
						std::vector<wchar_t> Path(iLength + 1, 0);

						if (SUCCEEDED(lpLocalLoader->GetFilePathFromKey(lpKey, iKeySize, &Path[0], iLength + 1)))
						{
							lpPath->assign(&Path[0]);
							*lpIndex = lpFace->GetIndex();
							bResult = true;
						}
					}

					lpLocalLoader->Release();
				}

				lpLoader->Release();
			}

			lpFile->Release();
		}

		lpFace->Release();
	}

	lpFont->Release();
	return bResult;
}

// dump 10DB4470
bool CFontLoader::IsFontInstalled(const wchar_t* lpszName)
{
	IDWriteFactory* lpFactory = NULL;

	if (FAILED(DWriteCreateFactory(DWRITE_FACTORY_TYPE_ISOLATED, __uuidof(IDWriteFactory), (IUnknown**)&lpFactory)))
	{
		return false;
	}

	IDWriteFontFamily* lpFamily = FindFamily(lpFactory, lpszName);
	bool bResult = lpFamily != NULL;

	if (lpFamily != NULL)
	{
		lpFamily->Release();
	}

	lpFactory->Release();
	return bResult;
}

// dump 10DB44D0
bool CFontLoader::FindFontFile(const wchar_t* lpszName, std::wstring* lpPath, UINT32* lpIndex)
{
	IDWriteFactory* lpFactory = NULL;

	if (FAILED(DWriteCreateFactory(DWRITE_FACTORY_TYPE_ISOLATED, __uuidof(IDWriteFactory), (IUnknown**)&lpFactory)))
	{
		return false;
	}

	bool bResult = false;
	IDWriteFontFamily* lpFamily = FindFamily(lpFactory, lpszName);

	if (lpFamily != NULL)
	{
		bResult = GetFamilyFile(lpFamily, lpPath, lpIndex);
		lpFamily->Release();
	}

	lpFactory->Release();
	return bResult;
}

// dump 10DB4540 + 10DB4C90: [InstallFont] Name as UTF-8, or in the ANSI code page when it is not valid UTF-8
void CFontLoader::GetFontName(wchar_t* lpszName)
{
	memset(lpszName, 0, FONT_NAME_SIZE * sizeof(wchar_t));

	std::string strName = g_Config.GetFontName();

	if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, strName.c_str(), -1, lpszName, FONT_NAME_SIZE) == 0)
	{
		MultiByteToWideChar(CP_ACP, 0, strName.c_str(), -1, lpszName, FONT_NAME_SIZE);
	}
}

// dump 10DB45F0: font file (up to 1 GB) into the buffer and FT_New_Memory_Face
bool CFontLoader::LoadFile(FT_Library lpLibrary, FT_Face* lpFace, const wchar_t* lpszPath, FT_Long iIndex)
{
	HANDLE hFile = CreateFileW(lpszPath, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);

	if (hFile == INVALID_HANDLE_VALUE)
	{
		return false;
	}

	bool bResult = false;
	LARGE_INTEGER Size;

	Size.QuadPart = 0;

	if (GetFileSizeEx(hFile, &Size) != 0 && (ULONGLONG)(Size.QuadPart - 1) <= 0x3FFFFFFE)
	{
		this->m_FontData.resize((size_t)Size.QuadPart);

		DWORD dwRead = 0;

		if (ReadFile(hFile, &this->m_FontData[0], (DWORD)this->m_FontData.size(), &dwRead, NULL) != 0 && dwRead == this->m_FontData.size())
		{
			bResult = FT_New_Memory_Face(lpLibrary, &this->m_FontData[0], (FT_Long)this->m_FontData.size(), iIndex, lpFace) == 0;
		}
	}

	CloseHandle(hFile);

	if (bResult != false)
	{
		if (IsFaceUsable(*lpFace) != false)
		{
			return true;
		}

		FT_Done_Face(*lpFace);
		*lpFace = NULL;
		bResult = false;
	}

	this->Clear();
	return bResult;
}

// dump 10DB4700: installed font through GDI (GetFontData of the whole 'ttcf' collection, or of the single font)
bool CFontLoader::LoadSystemFont(FT_Library lpLibrary, FT_Face* lpFace, const wchar_t* lpszName)
{
	if (lpszName == NULL || lpszName[0] == 0)
	{
		return false;
	}

	HDC hDC = CreateCompatibleDC(NULL);

	if (hDC == NULL)
	{
		return false;
	}

	LOGFONTW LogFont;

	memset(&LogFont, 0, sizeof(LogFont));

	LogFont.lfCharSet = DEFAULT_CHARSET;
	LogFont.lfOutPrecision = OUT_TT_ONLY_PRECIS;

	lstrcpynW(LogFont.lfFaceName, lpszName, FONT_NAME_SIZE);

	HFONT hFont = CreateFontIndirectW(&LogFont);

	if (hFont == NULL)
	{
		DeleteDC(hDC);
		return false;
	}

	HGDIOBJ hOldFont = SelectObject(hDC, hFont);
	wchar_t szFace[FONT_NAME_SIZE];
	bool bResult = false;

	memset(szFace, 0, sizeof(szFace));

	GetTextFaceW(hDC, FONT_NAME_SIZE, szFace);

	if (lstrcmpiW(szFace, lpszName) == 0)
	{
		DWORD dwTable = 'fctt';
		DWORD dwSize = GetFontData(hDC, dwTable, 0, NULL, 0);

		if (dwSize == GDI_ERROR)
		{
			dwTable = 0;
			dwSize = GetFontData(hDC, 0, 0, NULL, 0);
		}

		if (dwSize != GDI_ERROR && dwSize != 0)
		{
			this->m_FontData.resize(dwSize);

			if (GetFontData(hDC, dwTable, 0, &this->m_FontData[0], dwSize) == dwSize)
			{
				FT_Long iIndex = this->FindCollectionFace(lpLibrary, dwTable == 'fctt', dwSize, lpszName);

				bResult = FT_New_Memory_Face(lpLibrary, &this->m_FontData[0], dwSize, iIndex, lpFace) == 0;

				if (bResult != false && IsFaceUsable(*lpFace) == false)
				{
					FT_Done_Face(*lpFace);
					*lpFace = NULL;
					bResult = false;
				}
			}
		}
	}

	if (bResult == false)
	{
		this->m_FontData.clear();
		this->Release();
	}

	SelectObject(hDC, hOldFont);
	DeleteObject(hFont);
	DeleteDC(hDC);
	return bResult;
}

// dump 10DB4350: face of the collection whose family name (ANSI code page) is lpszName, 0 when not found
FT_Long CFontLoader::FindCollectionFace(FT_Library lpLibrary, bool bCollection, DWORD dwSize, const wchar_t* lpszName)
{
	if (bCollection == false)
	{
		return 0;
	}

	FT_Face lpFace = NULL;

	if (FT_New_Memory_Face(lpLibrary, &this->m_FontData[0], dwSize, -1, &lpFace) != 0)
	{
		return 0;
	}

	FT_Long iFaces = lpFace->num_faces;

	FT_Done_Face(lpFace);

	for (FT_Long i = 0; i < iFaces; i++)
	{
		if (FT_New_Memory_Face(lpLibrary, &this->m_FontData[0], dwSize, i, &lpFace) != 0)
		{
			continue;
		}

		wchar_t szFamily[FONT_NAME_SIZE];

		memset(szFamily, 0, sizeof(szFamily));

		if (lpFace->family_name != NULL && MultiByteToWideChar(CP_ACP, 0, lpFace->family_name, -1, szFamily, FONT_NAME_SIZE) != 0 && lstrcmpiW(szFamily, lpszName) == 0)
		{
			FT_Done_Face(lpFace);
			return i;
		}

		FT_Done_Face(lpFace);
	}

	return 0;
}

// dump 10DB4CE0
void CFontLoader::Release()
{
	this->m_FontData.shrink_to_fit();
}

// dump 10DB5830
CFontRenderer::CFontRenderer()
{
	this->m_Library = NULL;
	this->m_Face = NULL;
	this->m_iSize = FONT_DEFAULT_SIZE;
	this->m_iPixelSize = 0;
}

// dump 10DB5B90
CFontRenderer::~CFontRenderer()
{
	this->Release();
}

// dump 10DB6390: FreeType, TrueType interpreter 35 and the face; iSize = [InstallFont] Size (8..32, 12 when <= 0)
bool CFontRenderer::Init(int iSize)
{
	if (this->m_Face != NULL)
	{
		return true;
	}

	if (this->m_Library == NULL && FT_Init_FreeType(&this->m_Library) != 0)
	{
		return false;
	}

	FT_UInt iInterpreter = TT_INTERPRETER_VERSION_35;

	FT_Property_Set(this->m_Library, "truetype", "interpreter-version", &iInterpreter);

	if (gFontLoader.LoadFace(this->m_Library, &this->m_Face) == false)
	{
		return false;
	}

	this->m_iSize = (iSize > 0) ? iSize : FONT_DEFAULT_SIZE;

	if (this->m_iSize < FONT_MIN_SIZE)
	{
		this->m_iSize = FONT_MIN_SIZE;
	}
	else if (this->m_iSize > FONT_MAX_SIZE)
	{
		this->m_iSize = FONT_MAX_SIZE;
	}

	this->m_iPixelSize = this->m_iSize;

	FT_Set_Pixel_Sizes(this->m_Face, 0, this->m_iSize);
	FT_Select_Charmap(this->m_Face, FT_ENCODING_UNICODE);
	return true;
}

// dump 10DB6260: width in pixels (sum of the advances); fSize is a pixel size relative to the base size (<= 0 = base)
float CFontRenderer::MeasureText(const std::string& strText, bool bBold, float fSize)
{
	std::wstring strWide = ConvertText(strText);
	float fScale = (fSize > 0.0f) ? fSize / (float)this->m_iSize : 1.0f;
	int iPixelSize = this->GetPixelSize(fScale);
	float fWidth = 0.0f;

	for (size_t i = 0; i < strWide.size(); i++)
	{
		fWidth += this->GetGlyph(strWide[i], bBold, iPixelSize).Advance;
	}

	return fWidth;
}

// Local integer-domain check, retaining the original float floor/ceil endpoints.
static bool GetTextScissor(bool bScissor, const GLint* lpBox, float fX, float fY, float fWidth, float fHeight, GLint* lpResult)
{
	if (CUIRender::IsFinite(fX) == false || CUIRender::IsFinite(fY) == false ||
		CUIRender::IsFinite(fWidth) == false || CUIRender::IsFinite(fHeight) == false)
	{
		return false;
	}

	float fLeft = (float)floor(fX);
	float fBottom = (float)floor(fY);
	float fRight = (float)ceil(fX + fWidth);
	float fTop = (float)ceil(fY + fHeight);

	if (CUIRender::CanTruncateToInt(fLeft) == false || CUIRender::CanTruncateToInt(fBottom) == false ||
		CUIRender::CanTruncateToInt(fRight) == false || CUIRender::CanTruncateToInt(fTop) == false)
	{
		return false;
	}

	__int64 iLeft = (int)fLeft;
	__int64 iBottom = (int)fBottom;
	__int64 iRight = (int)fRight;
	__int64 iTop = (int)fTop;
	__int64 iWidth = iRight - iLeft;
	__int64 iHeight = iTop - iBottom;

	if (bScissor != false)
	{
		iLeft = max(iLeft, (__int64)lpBox[0]);
		iBottom = max(iBottom, (__int64)lpBox[1]);
		iRight = min(iRight, (__int64)lpBox[0] + lpBox[2]);
		iTop = min(iTop, (__int64)lpBox[1] + lpBox[3]);
		iWidth = (iRight > iLeft) ? iRight - iLeft : 0;
		iHeight = (iTop > iBottom) ? iTop - iBottom : 0;
	}

	if (iLeft < INT_MIN || iLeft > INT_MAX || iBottom < INT_MIN || iBottom > INT_MAX ||
		iWidth < 0 || iWidth > INT_MAX || iHeight < 0 || iHeight > INT_MAX)
	{
		return false;
	}

	lpResult[0] = (GLint)iLeft;
	lpResult[1] = (GLint)iBottom;
	lpResult[2] = (GLint)iWidth;
	lpResult[3] = (GLint)iHeight;
	return true;
}

// dump 10DB6AA0: one line in the box, vertically centered, aligned by iAlign, clipped to the box (and the current scissor)
void CFontRenderer::RenderText(const std::string& strText, float fX, float fY, float fWidth, float fHeight, float fScale, float fRed, float fGreen, float fBlue, float fAlpha, int iAlign, bool bBold)
{
	GLint iTexture = 0;

	glGetIntegerv(GL_TEXTURE_BINDING_2D, &iTexture);

	bool bScissor = glIsEnabled(GL_SCISSOR_TEST) != 0;
	GLint ScissorBox[4] = { 0, 0, 0, 0 };

	if (bScissor != false)
	{
		glGetIntegerv(GL_SCISSOR_BOX, ScissorBox);
	}

	fX = GetScreenX(fX);
	fY = GetScreenY(fY);
	fY = FlipScreenY(fY);

	GLint Clip[4];

	if (GetTextScissor(bScissor, ScissorBox, fX, fY, fWidth, fHeight, Clip) == false)
	{
		return;
	}

	glPushAttrib(GL_ALL_ATTRIB_BITS);

	std::wstring strWide = ConvertText(strText);
	int iPixelSize = this->GetPixelSize(fScale);
	float fTextWidth = 0.0f;

	for (size_t i = 0; i < strWide.size(); i++)
	{
		fTextWidth += this->GetGlyph(strWide[i], bBold, iPixelSize).Advance * 1.0f;
	}

	float fLineHeight = this->GetLineHeight(bBold, iPixelSize);
	float fPenX = 0.0f;

	if (iAlign == FONT_ALIGN_CENTER)
	{
		fPenX = (fWidth - fTextWidth * 1.0f) * 0.5f + fX;
	}
	else if (iAlign == FONT_ALIGN_RIGHT)
	{
		fPenX = max(fWidth - fTextWidth * 1.0f, 0.0f) + fX;
	}
	else if (iAlign == FONT_ALIGN_LEFT)
	{
		fPenX = fX;
	}

	float fPenY = (fHeight - fLineHeight) * 0.5f + fY;

	BeginScissor(bScissor, ScissorBox, fX, fY, fWidth, fHeight);

	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glEnable(GL_TEXTURE_2D);
	glColor4f(fRed / 255.0f, fGreen / 255.0f, fBlue / 255.0f, fAlpha);

	for (size_t i = 0; i < strWide.size(); i++)
	{
		FONT_GLYPH_INFO Glyph = this->GetGlyph(strWide[i], bBold, iPixelSize);
		float fLeft = roundf((float)Glyph.Box.xMin * 1.0f + fPenX);
		float fBottom = roundf((float)Glyph.Box.yMin * 1.0f + fPenY);
		float fRight = (float)(Glyph.Box.xMax - Glyph.Box.xMin) * 1.0f + fLeft;
		float fTop = (float)(Glyph.Box.yMax - Glyph.Box.yMin) * 1.0f + fBottom;

		glBindTexture(GL_TEXTURE_2D, Glyph.Texture);
		glBegin(GL_QUADS);
		glTexCoord2f(0.0f, 1.0f);
		glVertex2f(fLeft, fBottom);
		glTexCoord2f(1.0f, 1.0f);
		glVertex2f(fRight, fBottom);
		glTexCoord2f(1.0f, 0.0f);
		glVertex2f(fRight, fTop);
		glTexCoord2f(0.0f, 0.0f);
		glVertex2f(fLeft, fTop);
		glEnd();

		fPenX += Glyph.Advance * 1.0f;
	}

	glBindTexture(GL_TEXTURE_2D, iTexture);
	glDisable(GL_BLEND);
	glDisable(GL_SCISSOR_TEST);
	glPopAttrib();
}

// dump 10DB7070: like RenderText, but a text wider than the box scrolls: *lpScroll += 30 * fScrollStep, back to 0 (bRestart)
// or held at the end. GL_TEXTURE_2D is not enabled here (the caller's state is used), as in the dump.
void CFontRenderer::RenderTextScroll(const std::string& strText, float fX, float fY, float fWidth, float fHeight, float fScale, float fRed, float fGreen, float fBlue, float fAlpha, int iAlign, float fScrollStep, float* lpScroll, bool bRestart, bool bBold)
{
	GLint iTexture = 0;

	glGetIntegerv(GL_TEXTURE_BINDING_2D, &iTexture);

	bool bScissor = glIsEnabled(GL_SCISSOR_TEST) != 0;
	GLint ScissorBox[4] = { 0, 0, 0, 0 };

	if (bScissor != false)
	{
		glGetIntegerv(GL_SCISSOR_BOX, ScissorBox);
	}

	fX = GetScreenX(fX);
	fY = GetScreenY(fY);
	fY = FlipScreenY(fY);

	GLint Clip[4];

	if (GetTextScissor(bScissor, ScissorBox, fX, fY, fWidth, fHeight, Clip) == false)
	{
		return;
	}

	glPushAttrib(GL_ALL_ATTRIB_BITS);

	std::wstring strWide = ConvertText(strText);
	int iPixelSize = this->GetPixelSize(fScale);
	float fTextWidth = 0.0f;
	float fTextRight = 0.0f;

	for (size_t i = 0; i < strWide.size(); i++)
	{
		FONT_GLYPH_INFO Glyph = this->GetGlyph(strWide[i], bBold, iPixelSize);

		fTextRight = max((float)Glyph.Box.xMax + fTextWidth, fTextRight);
		fTextWidth += Glyph.Advance;
	}

	fTextRight = max(fTextRight, fTextWidth) + 1.0f;

	float fLineHeight = this->GetLineHeight(bBold, iPixelSize);
	bool bOverflow = fTextRight > fWidth;

	if (bOverflow != false)
	{
		*lpScroll = FONT_SCROLL_SPEED * fScrollStep + *lpScroll;

		if (*lpScroll > fTextRight - fWidth)
		{
			*lpScroll = (bRestart != false) ? 0.0f : fTextRight - fWidth;
		}
	}
	else
	{
		*lpScroll = 0.0f;
	}

	BeginScissor(bScissor, ScissorBox, fX, fY, fWidth, fHeight);

	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glColor4f(fRed / 255.0f, fGreen / 255.0f, fBlue / 255.0f, fAlpha);

	float fPenY = (fHeight - fLineHeight) * 0.5f + fY;
	float fPenX = 0.0f;

	if (bOverflow != false)
	{
		fPenX = fX - *lpScroll;
	}
	else if (iAlign == FONT_ALIGN_CENTER)
	{
		fPenX = (fWidth - fTextWidth) * 0.5f + fX;
	}
	else if (iAlign == FONT_ALIGN_RIGHT)
	{
		fPenX = max(fWidth - fTextWidth, 0.0f) + fX;
	}
	else if (iAlign == FONT_ALIGN_LEFT)
	{
		fPenX = fX;
	}
	else
	{
		// dump 10DB7444: another iAlign reads the stack slot that holds this (ebp - 0x30) as the start x; kept as is
		CFontRenderer* lpThis = this;

		memcpy(&fPenX, &lpThis, sizeof(fPenX));
	}

	for (size_t i = 0; i < strWide.size(); i++)
	{
		FONT_GLYPH_INFO Glyph = this->GetGlyph(strWide[i], bBold, iPixelSize);
		float fLeft = roundf((float)Glyph.Box.xMin + fPenX);
		float fBottom = roundf((float)Glyph.Box.yMin + fPenY);
		float fRight = (float)(Glyph.Box.xMax - Glyph.Box.xMin) + fLeft;
		float fTop = (float)(Glyph.Box.yMax - Glyph.Box.yMin) + fBottom;

		glBindTexture(GL_TEXTURE_2D, Glyph.Texture);
		glBegin(GL_QUADS);
		glTexCoord2f(0.0f, 1.0f);
		glVertex2f(fLeft, fBottom);
		glTexCoord2f(1.0f, 1.0f);
		glVertex2f(fRight, fBottom);
		glTexCoord2f(1.0f, 0.0f);
		glVertex2f(fRight, fTop);
		glTexCoord2f(0.0f, 0.0f);
		glVertex2f(fLeft, fTop);
		glEnd();

		fPenX += Glyph.Advance;
	}

	glDisable(GL_SCISSOR_TEST);
	glBindTexture(GL_TEXTURE_2D, iTexture);
	glDisable(GL_BLEND);
	glPopAttrib();
}

// dump 10DB5F50: glyph textures (only with a current GL context), caches, face, library and the font file
void CFontRenderer::Release()
{
	if (wglGetCurrentContext() != NULL)
	{
		for (std::unordered_map<DWORD, FONT_GLYPH_INFO>::iterator it = this->m_Glyph.begin(); it != this->m_Glyph.end(); it++)
		{
			glDeleteTextures(1, &it->second.Texture);
		}
	}

	this->m_Glyph.clear();
	this->m_LineHeight.clear();
	this->m_AutoHint.clear();

	if (this->m_Face != NULL)
	{
		FT_Done_Face(this->m_Face);
		this->m_Face = NULL;
	}

	if (this->m_Library != NULL)
	{
		FT_Done_FreeType(this->m_Library);
		this->m_Library = NULL;
	}

	gFontLoader.Clear();
}

// dump 10DB6470: cached glyph, or loads it (autohint by GetAutoHint, emboldened outline when bBold), applies the gamma
// and uploads a GL_ALPHA texture. A glyph that cannot be loaded / rendered is logged to std::cerr and returned empty
// (not cached).
FONT_GLYPH_INFO CFontRenderer::GetGlyph(wchar_t wcChar, bool bBold, int iPixelSize)
{
	if (iPixelSize <= 0)
	{
		iPixelSize = this->m_iSize;
	}

	DWORD dwKey = (DWORD)(WORD)wcChar | ((DWORD)bBold << 16) | ((DWORD)iPixelSize << 17);
	std::unordered_map<DWORD, FONT_GLYPH_INFO>::iterator it = this->m_Glyph.find(dwKey);

	if (it != this->m_Glyph.end())
	{
		return it->second;
	}

	FONT_GLYPH_INFO Glyph;

	memset(&Glyph, 0, sizeof(Glyph));

	if (iPixelSize != this->m_iPixelSize)
	{
		FT_Set_Pixel_Sizes(this->m_Face, 0, iPixelSize);
		this->m_iPixelSize = iPixelSize;
	}

	FT_Int32 iFlags = (this->GetAutoHint(iPixelSize) != false) ? (FT_LOAD_NO_BITMAP | FT_LOAD_FORCE_AUTOHINT) : FT_LOAD_NO_BITMAP;

	if (FT_Load_Char(this->m_Face, (WORD)wcChar, iFlags) != 0)
	{
		std::cerr << "Could not load character '" << (long)(WORD)wcChar << "'" << std::endl;
		return Glyph;
	}

	if (bBold != false && this->m_Face->glyph->format == FT_GLYPH_FORMAT_OUTLINE)
	{
		FT_Outline_Embolden(&this->m_Face->glyph->outline, FONT_BOLD_STRENGTH);
	}

	if (FT_Render_Glyph(this->m_Face->glyph, FT_RENDER_MODE_NORMAL) != 0)
	{
		std::cerr << "Could not render character '" << (long)(WORD)wcChar << "'" << std::endl;
		return Glyph;
	}

	if (g_bFontGammaReady == false)
	{
		for (int i = 0; i < 256; i++)
		{
			g_btFontGamma[i] = (BYTE)(int)(pow((double)i / 255.0, FONT_GAMMA) * 255.0 + 0.5);
		}
	}

	FT_GlyphSlot lpSlot = this->m_Face->glyph;
	int iPitch = abs(lpSlot->bitmap.pitch);
	int iOffset = 0;

	for (unsigned int y = 0; y < lpSlot->bitmap.rows; y++)
	{
		BYTE* lpRow = lpSlot->bitmap.buffer + iOffset;

		for (unsigned int x = 0; x < lpSlot->bitmap.width; x++)
		{
			lpRow[x] = g_btFontGamma[lpRow[x]];
		}

		iOffset += iPitch;
	}

	GLint iTexture = 0;

	glGetIntegerv(GL_TEXTURE_BINDING_2D, &iTexture);
	glGenTextures(1, &Glyph.Texture);
	glBindTexture(GL_TEXTURE_2D, Glyph.Texture);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_ALPHA, lpSlot->bitmap.width, lpSlot->bitmap.rows, 0, GL_ALPHA, GL_UNSIGNED_BYTE, lpSlot->bitmap.buffer);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

	Glyph.Width = (float)lpSlot->bitmap.width;
	Glyph.Height = (float)lpSlot->bitmap.rows;
	Glyph.BearingX = (float)lpSlot->bitmap_left;
	Glyph.BearingY = (float)lpSlot->bitmap_top;
	Glyph.Advance = (float)(lpSlot->advance.x >> 6);

	this->GetGlyphBox(&Glyph);

	glBindTexture(GL_TEXTURE_2D, iTexture);

	this->m_Glyph[dwKey] = Glyph;
	return Glyph;
}

// dump 10DB69B0: height of 'A' (bbox), or the ascender of the face when it is empty
float CFontRenderer::GetLineHeight(bool bBold, int iPixelSize)
{
	if (iPixelSize <= 0)
	{
		iPixelSize = this->m_iSize;
	}

	DWORD dwKey = FONT_LINE_HEIGHT_CHAR | ((DWORD)bBold << 16) | ((DWORD)iPixelSize << 17);
	std::unordered_map<DWORD, float>::iterator it = this->m_LineHeight.find(dwKey);

	if (it != this->m_LineHeight.end())
	{
		return it->second;
	}

	FONT_GLYPH_INFO Glyph = this->GetGlyph(FONT_LINE_HEIGHT_CHAR, bBold, iPixelSize);
	float fHeight = (float)(Glyph.Box.yMax - Glyph.Box.yMin);

	if (fHeight <= 0.0f && this->m_Face != NULL && this->m_Face->size != NULL)
	{
		fHeight = (float)(this->m_Face->size->metrics.ascender >> 6);
	}

	this->m_LineHeight[dwKey] = fHeight;
	return fHeight;
}

// dump 10DB6960: base size * fScale rounded, 6..128 (base size when fScale <= 0)
int CFontRenderer::GetPixelSize(float fScale)
{
	if (fScale <= 0.0f)
	{
		return this->m_iSize;
	}

	float fPixelSize = (float)this->m_iSize * fScale + 0.5f;

	if (!(fPixelSize >= (float)FONT_MIN_PIXEL_SIZE))
	{
		return FONT_MIN_PIXEL_SIZE;
	}

	// Native CVTTSS2SI returns INT_MIN on overflow; its clamp then selects 6.
	if (fPixelSize >= 2147483648.0f)
	{
		return FONT_MIN_PIXEL_SIZE;
	}

	if (fPixelSize >= (float)FONT_MAX_PIXEL_SIZE)
	{
		return FONT_MAX_PIXEL_SIZE;
	}

	return (int)fPixelSize;
}

// dump 10DB5E50: [InstallFont] Hinting 1 = autohint, 2 or more = no autohint, 0 = CheckAutoHint once per pixel size
bool CFontRenderer::GetAutoHint(int iPixelSize)
{
	int iHinting = g_Config.GetFontHinting();

	if (iHinting != 0)
	{
		return iHinting == 1;
	}

	std::unordered_map<int, bool>::iterator it = this->m_AutoHint.find(iPixelSize);

	if (it != this->m_AutoHint.end())
	{
		return it->second;
	}

	bool bAutoHint = this->CheckAutoHint();

	this->m_AutoHint[iPixelSize] = bAutoHint;
	return bAutoHint;
}

// dump 10DB6910: the autohinter is used when it keeps the rendered height of 'H' and 'x' at the current pixel size
bool CFontRenderer::CheckAutoHint()
{
	static const wchar_t wcCheck[2] = { L'H', L'x' };	// dump 10DB6917: 0x00780048

	for (int i = 0; i < 2; i++)
	{
		int iRows = GetRenderedRows(this->m_Face, wcCheck[i], FT_LOAD_NO_BITMAP);
		int iAutoRows = GetRenderedRows(this->m_Face, wcCheck[i], FT_LOAD_NO_BITMAP | FT_LOAD_FORCE_AUTOHINT);

		if (iRows == 0 || iAutoRows != iRows)
		{
			return false;
		}
	}

	return true;
}

// dump 10DB7690
int CFontRenderer::GetRenderedRows(FT_Face lpFace, FT_ULong iChar, FT_Int32 iFlags)
{
	if (FT_Get_Char_Index(lpFace, iChar) == 0)
	{
		return 0;
	}

	if (FT_Load_Char(lpFace, iChar, iFlags) != 0 || FT_Render_Glyph(lpFace->glyph, FT_RENDER_MODE_NORMAL) != 0)
	{
		return 0;
	}

	return lpFace->glyph->bitmap.rows;
}

// dump 10DB5EE0: pixel bbox of the glyph, or the bitmap size when FT_Get_Glyph fails
void CFontRenderer::GetGlyphBox(FONT_GLYPH_INFO* lpInfo)
{
	FT_Glyph lpGlyph = reinterpret_cast<FT_Glyph>(lpInfo);

	if (FT_Get_Glyph(this->m_Face->glyph, &lpGlyph) == 0)
	{
		FT_Glyph_Get_CBox(lpGlyph, FT_GLYPH_BBOX_PIXELS, &lpInfo->Box);
		FT_Done_Glyph(lpGlyph);
		return;
	}

	// Native CVTTSS2SI selects INT_MIN for NaN, infinity and overflow.
	float fWidth = lpInfo->Width;
	int iWidth = INT_MIN;

	if (fWidth >= -2147483648.0f && fWidth < 2147483648.0f)
	{
		iWidth = static_cast<int>(fWidth);
	}

	lpInfo->Box.xMin = 0;
	lpInfo->Box.yMin = 0;
	lpInfo->Box.xMax = iWidth;

	float fHeight = lpInfo->Height;
	int iHeight = INT_MIN;

	if (fHeight >= -2147483648.0f && fHeight < 2147483648.0f)
	{
		iHeight = static_cast<int>(fHeight);
	}

	lpInfo->Box.yMax = iHeight;
}

// dump 10DB5FE0: UTF-8, or the code page of [Language] (CConfig +8) when the text is not valid UTF-8
std::wstring CFontRenderer::ConvertText(const std::string& strText)
{
	if (strText.empty() != false)
	{
		return std::wstring();
	}

	UINT iCodePage = CP_UTF8;
	DWORD dwFlags = MB_ERR_INVALID_CHARS;

	if (MultiByteToWideChar(iCodePage, dwFlags, strText.c_str(), (int)strText.size(), NULL, 0) <= 0)
	{
		iCodePage = g_Config.GetCodePage();
		dwFlags = 0;
	}

	int iLength = MultiByteToWideChar(iCodePage, dwFlags, strText.c_str(), (int)strText.size(), NULL, 0);

	if (iLength <= 0)
	{
		return std::wstring();
	}

	std::wstring strWide(iLength, 0);

	MultiByteToWideChar(iCodePage, dwFlags, strText.c_str(), (int)strText.size(), &strWide[0], iLength);
	return strWide;
}

// dump 10DB6200
float CFontRenderer::GetScreenX(float fX)
{
	return (float)*(int*)MAIN_WINDOW_WIDTH * fX / FONT_UI_WIDTH;
}

// dump 10DB6230
float CFontRenderer::GetScreenY(float fY)
{
	return (float)*(int*)MAIN_WINDOW_HEIGHT * fY / FONT_UI_HEIGHT;
}

// dump 10DB6450
float CFontRenderer::FlipScreenY(float fY)
{
	return (float)*(int*)MAIN_WINDOW_HEIGHT - fY;
}

// Local integration: the scissor of the box shared by RenderText (dump 10DB6C5D..10DB6D8B) and RenderTextScroll
// (10DB724C..10DB736C): box from floor(x, y) to ceil(x + width, y + height), intersected with the previous scissor box.
// GL_SCISSOR_TEST is enabled twice (before and after the computation), as in both originals.
void CFontRenderer::BeginScissor(bool bScissor, const GLint* lpBox, float fX, float fY, float fWidth, float fHeight)
{
	GLint Box[4];

	if (GetTextScissor(bScissor, lpBox, fX, fY, fWidth, fHeight, Box) == false)
	{
		return;
	}

	glEnable(GL_SCISSOR_TEST);
	glEnable(GL_SCISSOR_TEST);
	glScissor(Box[0], Box[1], Box[2], Box[3]);
}
