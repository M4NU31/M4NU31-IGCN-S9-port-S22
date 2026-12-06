//////////////////////////////////////////////////////////////////////
// Config.cpp
#include "stdafx.h"
#include "Config.h"

CConfig g_Config;

// dump 10E84194
static const int g_iConfigCodePage[MAX_CONFIG_CODEPAGE] =
{
	874, 932, 936, 949, 950, 1250, 1251, 1252, 1253, 1254, 1255, 1256, 1257, 1258, 65001,
};

// dump 10D1BFF0
CConfig::CConfig()
{
	this->m_iLanguage = 0;
	this->m_iCodePage = 1252;

	for (int i = 0; i < MAX_CONFIG_LANGUAGE; i++)
	{
		this->m_iLanguageCodePage[i] = -1;
	}

	this->m_strFontName = "-1";
	this->m_iFontCheck = 0;
	this->m_iFontHinting = 0;
	this->m_bFontLibCheck = true;
	this->m_iGrassMode = 0;
	this->m_bDebugConsole = false;
	this->m_bTraceIO = false;
	this->m_iWindowWidth = 0;
	this->m_iWindowHeight = 0;
	this->m_iFontSize = 12;
	this->m_bTitleFps = false;
	this->m_iShadowMode = 0;
	this->m_iShadowAlpha = 50;

	// +0x5C..+0x6B written as dwords 0x01010101, 0x01000101, 0x01010101, 0x00000100
	this->m_bShadowStencil = true;
	this->m_bEngineOptimize = true;
	this->m_bEngineDecal = true;
	this->m_bEngineTransform = true;
	this->m_bEngineMesh = true;
	this->m_bEngineMeshBuffer = true;
	this->m_bEngineMeshBufferForce = false;
	this->m_bEngineFrame = true;
	this->m_bEngineMath = true;
	this->m_bEngineAnimation = true;
	this->m_bEngineSprites = true;
	this->m_bEngineLookup = true;
	this->m_bTestKey1 = true;
	this->m_bOption6A = false;
	this->m_bOption6B = false;

	// +0x6C..+0x78 are not written by the constructor (zero in the global object)
	this->m_bDisableDebugConsole = false;
	this->m_bFog = false;
	this->m_bCulling = false;
	this->m_iChatBubbleRange = 0;
	this->m_iPlateMinScale = 0;
	this->m_bPlateHoverFullSize = false;
}

// dump 10D1C150
CConfig::~CConfig()
{
}

// dump 10D1C1D0: a name with ':' or a leading '\' is returned as it is; otherwise the name goes to wide (CP_ACP, 0x104
// characters, 10D1C284), GetFilePathW (10D1C350) adds the folder of the main and the result comes back to CP_ACP with
// WC_NO_BEST_FIT_CHARS in 0x208 bytes (10D1C2DF); when a character has no CP_ACP form the name is returned as it is
std::string CConfig::GetFilePath(const char* lpszFile)
{
	if (lpszFile != NULL && (strchr(lpszFile, ':') != NULL || lpszFile[0] == '\\'))
	{
		return std::string(lpszFile);
	}

	wchar_t szFile[0x104];

	memset(szFile, 0, sizeof(szFile));

	MultiByteToWideChar(CP_ACP, 0, (lpszFile != NULL) ? lpszFile : "", -1, szFile, 0x104);

	std::wstring strPath = CConfig::GetFilePathW(szFile);

	char szPath[0x208];
	BOOL bUsedDefault = FALSE;

	memset(szPath, 0, sizeof(szPath));

	WideCharToMultiByte(CP_ACP, WC_NO_BEST_FIT_CHARS, strPath.c_str(), -1, szPath, sizeof(szPath), NULL, &bUsedDefault);

	if (bUsedDefault != FALSE)
	{
		return std::string((lpszFile != NULL) ? lpszFile : "");
	}

	return std::string(szPath);
}

// dump 10D1C350: wide "<folder of the main>\<file>"
std::wstring CConfig::GetFilePathW(const wchar_t* lpszFile)
{
	if (lpszFile != NULL && (wcschr(lpszFile, L':') != NULL || lpszFile[0] == L'\\'))
	{
		return std::wstring(lpszFile);
	}

	wchar_t szPath[MAX_PATH];

	memset(szPath, 0, sizeof(szPath));

	GetModuleFileNameW(NULL, szPath, MAX_PATH);

	wchar_t* lpszSlash = wcsrchr(szPath, L'\\');

	if (lpszSlash != NULL)
	{
		lpszSlash[1] = 0;
	}
	else
	{
		szPath[0] = 0;
	}

	return std::wstring(szPath) + ((lpszFile != NULL) ? lpszFile : L"");
}

// dump 10D1C530: '0'..'9' -> 0..9, 'A'..'E' / 'a'..'e' -> 10..14
int CConfig::GetCodePageIndex(char cValue)
{
	if ((BYTE)(cValue - '0') <= 9)
	{
		return cValue - '0';
	}

	if ((BYTE)(cValue - 'A') <= 4)
	{
		return cValue - 'A' + 10;
	}

	if ((BYTE)(cValue - 'a') <= 4)
	{
		return cValue - 'a' + 10;
	}

	return -1;
}

// dump 10D1C570: the language without its own code page uses the one of language 0
int CConfig::GetLanguageCodePage(int iLanguage)
{
	if ((unsigned int)iLanguage > 5)
	{
		return 1252;
	}

	if (this->m_iLanguageCodePage[iLanguage] == -1)
	{
		return this->m_iLanguageCodePage[0];
	}

	return this->m_iLanguageCodePage[iLanguage];
}

// dump 10D1C590
void CConfig::Load()
{
	std::string strPath = GetFilePath("config.ini");
	const char* lpszPath = strPath.c_str();
	char szSet[7];

	memset(szSet, 0, sizeof(szSet));

	GetPrivateProfileStringA("Language", "Set", "7", szSet, sizeof(szSet), lpszPath);

	for (int i = 0; i < MAX_CONFIG_LANGUAGE; i++)
	{
		int iIndex = GetCodePageIndex(szSet[i]);

		if ((unsigned int)iIndex > (MAX_CONFIG_CODEPAGE - 1))
		{
			break;
		}

		this->m_iLanguageCodePage[i] = g_iConfigCodePage[iIndex];
	}

	this->m_iLanguage = GetPrivateProfileIntA("Language", "ID", 0, lpszPath);

	if ((unsigned int)this->m_iLanguage > 5)
	{
		// dump 10D1CC66: message and exit (the exit import is resolved, 10E832C4)
		MessageBoxA(NULL, "Invalid language ID set in config.ini", "Error", MB_ICONERROR);
		ExitProcess(0);
	}

	this->m_iCodePage = this->GetLanguageCodePage(this->m_iLanguage);

	// dump 10D1C68E
	char szFontName[MAX_CONFIG_FONT_NAME];

	memset(szFontName, 0, sizeof(szFontName));

	GetPrivateProfileStringA("InstallFont", "Name", "-1", szFontName, sizeof(szFontName), lpszPath);

	this->m_strFontName = szFontName;
	this->m_iFontCheck = GetPrivateProfileIntA("InstallFont", "Check", 0, lpszPath);
	this->m_iFontHinting = GetPrivateProfileIntA("InstallFont", "Hinting", 0, lpszPath);
	this->m_bFontLibCheck = GetPrivateProfileIntA("InstallFont", "FontLibCheck", 1, lpszPath) != 0;
	this->m_iFontSize = GetPrivateProfileIntA("InstallFont", "Size", 12, lpszPath);

	// ours: the "Main" debug console only on request (the IGCN DLL opened it always)
	this->m_bDebugConsole = GetPrivateProfileIntA("Debug", "Console", 0, lpszPath) != 0;
	this->m_bTraceIO = GetPrivateProfileIntA("Debug", "TraceIO", 0, lpszPath) != 0;
	this->m_iWindowWidth = GetPrivateProfileIntA("Display", "Width", 0, lpszPath);
	this->m_iWindowHeight = GetPrivateProfileIntA("Display", "Height", 0, lpszPath);

	// dump 10D1C868
	this->m_bTitleFps = GetPrivateProfileIntA("Performance", "TitleFps", 0, lpszPath) != 0;
	this->m_iShadowMode = GetPrivateProfileIntA("Performance", "ShadowMode", 0, lpszPath);
	this->m_iShadowAlpha = GetPrivateProfileIntA("Performance", "ShadowAlpha", 50, lpszPath);
	this->m_bShadowStencil = GetPrivateProfileIntA("Performance", "ShadowStencil", 1, lpszPath) != 0;
	this->m_bEngineOptimize = GetPrivateProfileIntA("Performance", "EngineOptimize", 1, lpszPath) != 0;
	this->m_bEngineDecal = GetPrivateProfileIntA("Performance", "EngineDecal", 1, lpszPath) != 0;
	this->m_bEngineTransform = GetPrivateProfileIntA("Performance", "EngineTransform", 1, lpszPath) != 0;
	this->m_bEngineMesh = GetPrivateProfileIntA("Performance", "EngineMesh", 1, lpszPath) != 0;
	this->m_bEngineMeshBuffer = GetPrivateProfileIntA("Performance", "EngineMeshBuffer", 1, lpszPath) != 0;
	this->m_bEngineMeshBufferForce = GetPrivateProfileIntA("Performance", "EngineMeshBufferForce", 0, lpszPath) != 0;
	this->m_bEngineFrame = GetPrivateProfileIntA("Performance", "EngineFrame", 1, lpszPath) != 0;
	this->m_bEngineMath = GetPrivateProfileIntA("Performance", "EngineMath", 1, lpszPath) != 0;
	this->m_bEngineAnimation = GetPrivateProfileIntA("Performance", "EngineAnimation", 1, lpszPath) != 0;
	this->m_bEngineSprites = GetPrivateProfileIntA("Performance", "EngineSprites", 1, lpszPath) != 0;
	this->m_bEngineLookup = GetPrivateProfileIntA("Performance", "EngineLookup", 1, lpszPath) != 0;

	// dump 10D1CAE3
	this->m_bTestKey1 = GetPrivateProfileIntA("Test", "Key1", 1, lpszPath) != 0;

	// dump 10D1CB0E
	this->m_bFog = GetPrivateProfileIntA("Graphics", "Fog", 1, lpszPath) != 0;
	this->m_bCulling = GetPrivateProfileIntA("Graphics", "Culling", 1, lpszPath) != 0;
	this->m_iChatBubbleRange = GetPrivateProfileIntA("Graphics", "ChatBubbleRange", 15, lpszPath);
	this->m_iPlateMinScale = GetPrivateProfileIntA("Graphics", "PlateMinScale", 35, lpszPath);
	this->m_bPlateHoverFullSize = GetPrivateProfileIntA("Graphics", "PlateHoverFullSize", 1, lpszPath) != 0;
	this->m_iGrassMode = GetPrivateProfileIntA("Graphics", "GrassMode", 0, lpszPath);

	// dump 10D1CC01
	this->m_bDisableDebugConsole = GetPrivateProfileIntA("Lua", "DisableDebugConsole", 0, lpszPath) != 0;
}
