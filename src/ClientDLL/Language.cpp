//////////////////////////////////////////////////////////////////////
// Language.cpp
#include "stdafx.h"
#include <memory>
#include "Language.h"
#include "Config.h"
#include "ServerInfo.h"
#include "..\Library\Pugixml\src\pugixml.hpp"
#include <regex>

CLanguage gLanguage;

// dump 10E87210: the fixed sections, in the order of the table
static const LANGUAGE_SECTION_INFO g_LanguageSectionInfo[MAX_LANGUAGE_SECTION] =
{
	{ "GameWindow", LANGUAGE_GAME_WINDOW, false, true },
	{ "InGameGeneral", LANGUAGE_IN_GAME_GENERAL, true, true },
	{ "CommandWindow", LANGUAGE_COMMAND_WINDOW, false, true },
	{ "AddStats", LANGUAGE_ADD_STATS, false, true },
	{ "RankingPanel", LANGUAGE_RANKING_PANEL, false, true },
	{ "AntiLag", LANGUAGE_ANTI_LAG, true, true },
	{ "Reconnect", LANGUAGE_RECONNECT, true, true },
	{ "Camera3D", LANGUAGE_CAMERA_3D, true, true },
	{ "ExpToolTip", LANGUAGE_EXP_TOOLTIP, true, true },
	{ "BuffToolTip", LANGUAGE_BUFF_TOOLTIP, true, true },
	{ "ItemBank", LANGUAGE_ITEM_BANK, false, true },
	{ "DailyReward", LANGUAGE_DAILY_REWARD, false, true },
	{ "OptionText", LANGUAGE_OPTION_TEXT, false, false },
	{ "MapName", LANGUAGE_MAP_NAME, false, false },
};

// dump 10E87558 (object 10F9B2D4, built by 10D14D30 with ECMAScript): one printf argument or "%%"
static const std::regex g_LanguageFormatArgs("%%|%[-+#0]*(?:\\*|[0-9]+)?(?:\\.(?:\\*|[0-9]+))?(?:hh|h|ll|l|j|z|t|L|I64|I32|I)?[diouxXeEfFgGaAcspn]");

// dump 10D44AE0
CLanguage::CLanguage()
{
	this->Clear();
}

// dump 10D44D10
CLanguage::~CLanguage()
{
}

// dump 10D45A10: sets the missing text format and loads the files (tail jump to 10D45B40)
void CLanguage::Init()
{
	this->m_strMissingText = LANGUAGE_MISSING_TEXT;

	this->Load();
}

// dump 10D45B40
void CLanguage::Load()
{
	std::vector<BYTE> vtData;
	pugi::xml_document file;

	switch (this->ReadFile(LANGUAGE_CUSTOM_TEXT_FILE, vtData, file))
	{
		case 1:
		{
			MessageBoxA(NULL, "CustomText.bmd file not found", "Error", MB_ICONERROR);
			ExitProcess(0);
		}
		break;

		case 2:
		{
			MessageBoxA(NULL, "CustomText.bmd file empty", "Error", MB_ICONERROR);
			ExitProcess(0);
		}
		break;

		case 3:
		{
			MessageBoxA(NULL, "CustomText.bmd file corrupted", "Error", MB_ICONERROR);
			ExitProcess(0);
		}
		break;
	}

	this->Clear();

	this->LoadTemplate();

	pugi::xml_node Language = file.child("Language");

	// dump 10D45C04..10D464B2: the fixed sections
	for (int n = 0; n < MAX_LANGUAGE_SECTION; n++)
	{
		const LANGUAGE_SECTION_INFO* lpInfo = &g_LanguageSectionInfo[n];

		pugi::xml_node Section = Language.child(lpInfo->lpszName);

		LANGUAGE_TEXT_LIST vtText;

		for (pugi::xml_node Msg = Section.child("Msg"); Msg; Msg = Msg.next_sibling("Msg"))
		{
			LANGUAGE_TEXT Text;

			Text.iIndex = Msg.attribute("ID").as_int(0);

			std::string strText = Msg.attribute("Text").as_string("");

			if (lpInfo->bCheckFormat != false)
			{
				if (this->CheckFormat(this->GetTemplateText(lpInfo->iSection, Text.iIndex), strText) == false)
				{
					char szMessage[0x200];

					_snprintf_s(szMessage, sizeof(szMessage), _TRUNCATE, "Invalid order/count of arguments in %s, section %s, Lang ID: %d", LANGUAGE_CUSTOM_TEXT_FILE, lpInfo->lpszName, Text.iIndex);

					MessageBoxA(NULL, szMessage, "Error", MB_ICONERROR);
					ExitProcess(1);
				}
			}

			if (lpInfo->bConvert != false)
			{
				char szBuffer[LANGUAGE_CONVERT_SIZE];

				memset(szBuffer, 0, sizeof(szBuffer));

				this->ConvertText(strText.c_str(), szBuffer, sizeof(szBuffer));

				Text.strText = szBuffer;
			}
			else
			{
				Text.strText = strText;
			}

			Text.iColor = Msg.attribute("ColorID").as_int(0);

			vtText.push_back(Text);
		}

		this->m_mapSection[lpInfo->lpszName] = lpInfo->iSection;

		// dump 10D46378: a section id already present keeps its texts
		this->m_mapText.insert(std::make_pair(lpInfo->iSection, vtText));
	}

	// dump 10D464B8..10D46D55: every other element of <Language> is a custom section
	int iSection = LANGUAGE_CUSTOM_SECTION;

	for (pugi::xml_node Section = Language.first_child(); Section; Section = Section.next_sibling())
	{
		if (Section.type() != pugi::node_element)
		{
			continue;
		}

		if (this->m_mapSection.find(Section.name()) != this->m_mapSection.end())
		{
			continue;
		}

		bool bConvert = Section.attribute("Utf8").as_bool(true);

		LANGUAGE_TEXT_LIST vtText;

		for (pugi::xml_node Msg = Section.child("Msg"); Msg; Msg = Msg.next_sibling("Msg"))
		{
			LANGUAGE_TEXT Text;

			Text.iIndex = Msg.attribute("ID").as_int(0);

			std::string strText = Msg.attribute("Text").as_string("");

			if (bConvert != false)
			{
				char szBuffer[LANGUAGE_CONVERT_SIZE];

				memset(szBuffer, 0, sizeof(szBuffer));

				this->ConvertText(strText.c_str(), szBuffer, sizeof(szBuffer));

				Text.strText = szBuffer;
			}
			else
			{
				Text.strText = strText;
			}

			Text.iColor = Msg.attribute("ColorID").as_int(0);

			vtText.push_back(Text);
		}

		this->m_mapSection[Section.name()] = iSection;

		this->m_mapText.insert(std::make_pair(iSection, vtText));

		iSection++;
	}
}

// dump 10D44FB0
void CLanguage::Clear()
{
	this->m_mapText.clear();
	this->m_mapTemplate.clear();
	this->m_mapSection.clear();
}

// dump 10D45A30: 1 = not found, 2 = empty, 3 = XML error, 0 = loaded
int CLanguage::ReadFile(const char* lpszFile, std::vector<BYTE>& vtData, pugi::xml_document& Document)
{
	FILE* hFile = fopen(lpszFile, "rb");

	if (hFile == NULL)
	{
		return 1;
	}

	// Close the ordinary file if the existing vector allocation unwinds.
	std::unique_ptr<FILE, int(*)(FILE*)> FileOwner(hFile, &fclose);

	fseek(hFile, 0, SEEK_END);
	long lSize = ftell(hFile);
	rewind(hFile);

	if (lSize <= 0)
	{
		FileOwner.reset();
		return 2;
	}

	vtData.resize(lSize);

	fread(&vtData[0], 1, lSize, hFile);
	FileOwner.reset();

	// dump 10D45AC0: XOR byte_10EDF9B0[i & 31], the same bytes as the BMD key
	ServerInfoDecodeBMD(vtData);

	pugi::xml_parse_result res = Document.load_buffer(&vtData[0], vtData.size(), pugi::parse_default, pugi::encoding_auto);

	return (res.status != pugi::status_ok) ? 3 : 0;
}

// dump 10D46E20: only the sections with the format check, only the printf arguments of the texts
void CLanguage::LoadTemplate()
{
	std::vector<BYTE> vtData;
	pugi::xml_document file;

	switch (this->ReadFile(LANGUAGE_TEMPLATE_FILE, vtData, file))
	{
		case 1:
		{
			MessageBoxA(NULL, "[Lang] Lang.template file not found", "Error", MB_ICONERROR);
			ExitProcess(0);
		}
		break;

		case 2:
		{
			MessageBoxA(NULL, "Lang.template file empty", "Error", MB_ICONERROR);
			ExitProcess(0);
		}
		break;

		case 3:
		{
			MessageBoxA(NULL, "Lang.template file corrupted", "Error", MB_ICONERROR);
			ExitProcess(0);
		}
		break;
	}

	pugi::xml_node Language = file.child("Language");

	for (int n = 0; n < MAX_LANGUAGE_SECTION; n++)
	{
		const LANGUAGE_SECTION_INFO* lpInfo = &g_LanguageSectionInfo[n];

		if (lpInfo->bCheckFormat == false)
		{
			continue;
		}

		pugi::xml_node Section = Language.child(lpInfo->lpszName);

		LANGUAGE_TEXT_LIST vtText;

		for (pugi::xml_node Msg = Section.child("Msg"); Msg; Msg = Msg.next_sibling("Msg"))
		{
			LANGUAGE_TEXT Text;

			Text.strText = this->GetFormatArgs(Msg.attribute("Text").as_string(""));
			Text.iIndex = Msg.attribute("ID").as_int(0);
			Text.iColor = Msg.attribute("ColorID").as_int(0);

			vtText.push_back(Text);
		}

		this->m_mapTemplate.insert(std::make_pair(lpInfo->iSection, vtText));
	}
}

// dump 10D458E0: the printf arguments of a Lang.template text, empty if it is not there
std::string CLanguage::GetTemplateText(int iSection, int iIndex)
{
	std::unordered_map<int, LANGUAGE_TEXT_LIST>::iterator it = this->m_mapTemplate.find(iSection);

	if (it == this->m_mapTemplate.end())
	{
		return std::string();
	}

	for (LANGUAGE_TEXT_LIST::iterator lpText = it->second.begin(); lpText != it->second.end(); lpText++)
	{
		if (lpText->iIndex == iIndex)
		{
			return lpText->strText;
		}
	}

	return std::string();
}

// dump 10D45060: the printf arguments of the text separated by a space ("%%" is skipped)
std::string CLanguage::GetFormatArgs(std::string strText)
{
	std::string strResult;

	for (std::sregex_iterator it(strText.begin(), strText.end(), g_LanguageFormatArgs), end; it != end; it++)
	{
		std::string strArg = it->str();

		if (strArg.compare("%%") == 0)
		{
			continue;
		}

		if (strResult.empty() == false)
		{
			strResult.append(" ");
		}

		strResult.append(strArg);
	}

	return strResult;
}

// dump 10D474B0
bool CLanguage::CheckFormat(std::string strTemplate, std::string strText)
{
	return _stricmp(strTemplate.c_str(), GetFormatArgs(strText).c_str()) == 0;
}

// dump 10D76D00: UTF-8 text to the code page of [Language] (copied as it is with code page 65001)
void CLanguage::ConvertText(const char* lpszText, char* lpszBuffer, int iSize)
{
	if (lpszBuffer == NULL)
	{
		return;
	}

	if (lpszText == NULL)
	{
		if (iSize > 0)
		{
			lpszBuffer[0] = 0;
		}

		return;
	}

	if (iSize <= 0)
	{
		return;
	}

	if (g_Config.GetCodePage() == CP_UTF8)
	{
		strncpy(lpszBuffer, lpszText, iSize - 1);
		lpszBuffer[iSize - 1] = 0;
		return;
	}

	int iWideSize = MultiByteToWideChar(CP_UTF8, 0, lpszText, -1, NULL, 0);

	if (iWideSize <= 0)
	{
		lpszBuffer[0] = 0;
		return;
	}

	wchar_t* lpszWide = (wchar_t*)malloc(iWideSize * sizeof(wchar_t));

	if (lpszWide == NULL)
	{
		lpszBuffer[0] = 0;
		return;
	}

	if (MultiByteToWideChar(CP_UTF8, 0, lpszText, -1, lpszWide, iWideSize) == 0)
	{
		free(lpszWide);
		lpszBuffer[0] = 0;
		return;
	}

	int iMultiSize = WideCharToMultiByte(g_Config.GetCodePage(), 0, lpszWide, -1, NULL, 0, NULL, NULL);

	char* lpszMulti = (iMultiSize > 0) ? (char*)malloc(iMultiSize) : NULL;

	if (lpszMulti == NULL)
	{
		free(lpszWide);
		lpszBuffer[0] = 0;
		return;
	}

	if (WideCharToMultiByte(g_Config.GetCodePage(), 0, lpszWide, -1, lpszMulti, iMultiSize, NULL, NULL) == 0)
	{
		free(lpszWide);
		free(lpszMulti);
		lpszBuffer[0] = 0;
		return;
	}

	strncpy(lpszBuffer, lpszMulti, iSize - 1);
	lpszBuffer[iSize - 1] = 0;

	free(lpszWide);
	free(lpszMulti);
}

// dump 10D76BF0 (CLangExtension unit): text of the code page of [Language] to UTF-8
void CLanguage::ConvertTextUtf8(const char* lpszText, char* lpszBuffer, int iSize)
{
	if (lpszBuffer == NULL || iSize <= 0)
	{
		return;
	}

	if (lpszText == NULL)
	{
		lpszBuffer[0] = 0;
		return;
	}

	int iWideSize = MultiByteToWideChar(g_Config.GetCodePage(), 0, lpszText, -1, NULL, 0);

	if (iWideSize <= 0)
	{
		lpszBuffer[0] = 0;
		return;
	}

	wchar_t* lpszWide = (wchar_t*)malloc(iWideSize * sizeof(wchar_t));

	if (lpszWide == NULL)
	{
		lpszBuffer[0] = 0;
		return;
	}

	if (MultiByteToWideChar(g_Config.GetCodePage(), 0, lpszText, -1, lpszWide, iWideSize) == 0)
	{
		free(lpszWide);
		lpszBuffer[0] = 0;
		return;
	}

	int iMultiSize = WideCharToMultiByte(CP_UTF8, 0, lpszWide, -1, NULL, 0, NULL, NULL);

	if (iMultiSize > 0)
	{
		char* lpszMulti = (char*)malloc(iMultiSize);

		if (lpszMulti != NULL)
		{
			if (WideCharToMultiByte(CP_UTF8, 0, lpszWide, -1, lpszMulti, iMultiSize, NULL, NULL) == 0)
			{
				free(lpszWide);
				free(lpszMulti);
				lpszBuffer[0] = 0;
				return;
			}

			strncpy(lpszBuffer, lpszMulti, iSize - 1);
			lpszBuffer[iSize - 1] = 0;

			free(lpszWide);
			free(lpszMulti);
			return;
		}
	}

	free(lpszWide);
	lpszBuffer[0] = 0;
}

// dump 10D76F50 (CLangExtension unit): text iIndex of the main (0x69B689) in UTF-8
std::string CLanguage::GetMainTextUtf8(int iIndex)
{
	char szText[LANGUAGE_UTF8_SIZE];
	char szUtf8[LANGUAGE_UTF8_SIZE];

	memset(szText, 0, sizeof(szText));
	wsprintfA(szText, ((char*(__thiscall*)(void*, int))MAIN_GLOBAL_TEXT)((void*)MAIN_GLOBAL_TEXT_OBJECT, iIndex));

	memset(szUtf8, 0, sizeof(szUtf8));
	CLanguage::ConvertTextUtf8(szText, szUtf8, sizeof(szUtf8));
	szUtf8[sizeof(szUtf8) - 1] = 0;

	return szUtf8;
}

// dump 10D76B30 (CLangExtension unit): a text of the code page of [Language] in UTF-8 ("(null)" for NULL)
std::string CLanguage::GetTextUtf8(const char* lpszText)
{
	char szText[LANGUAGE_UTF8_SIZE];
	char szUtf8[LANGUAGE_UTF8_SIZE];

	if (lpszText == NULL)
	{
		return "(null)";
	}

	memset(szText, 0, sizeof(szText));
	_snprintf_s(szText, sizeof(szText), _TRUNCATE, "%s", lpszText);

	memset(szUtf8, 0, sizeof(szUtf8));
	CLanguage::ConvertTextUtf8(szText, szUtf8, sizeof(szUtf8));
	szUtf8[sizeof(szUtf8) - 1] = 0;

	return szUtf8;
}

// local helper: the lookup inlined in 10D44FF0 / 10D453E0 / 10D45450 / 10D454F0 / 10D459A0 (first text with the id)
const LANGUAGE_TEXT* CLanguage::FindText(int iSection, int iIndex)
{
	std::unordered_map<int, LANGUAGE_TEXT_LIST>::iterator it = this->m_mapText.find(iSection);

	if (it == this->m_mapText.end())
	{
		return NULL;
	}

	for (LANGUAGE_TEXT_LIST::iterator lpText = it->second.begin(); lpText != it->second.end(); lpText++)
	{
		if (lpText->iIndex == iIndex)
		{
			return &(*lpText);
		}
	}

	return NULL;
}

// dump 10D44FF0
int CLanguage::GetColor(int iSection, int iIndex)
{
	const LANGUAGE_TEXT* lpText = this->FindText(iSection, iIndex);

	return (lpText == NULL) ? 0 : lpText->iColor;
}

// dump 10D453E0: the missing text is the unformatted "Missing Text: %d"
const char* CLanguage::GetTextPtr(int iSection, int iIndex)
{
	const LANGUAGE_TEXT* lpText = this->FindText(iSection, iIndex);

	return (lpText == NULL) ? this->m_strMissingText.c_str() : lpText->strText.c_str();
}

// dump 10D45450; the own SDK API additionally carries actual destination capacity.
// Local correction bounds both normal and missing-text output without changing the main ABI.
void CLanguage::CopyText(char* lpszBuffer, int iSize, int iSection, int iIndex)
{
	if (lpszBuffer == NULL || iSize <= 0)
	{
		return;
	}

	const LANGUAGE_TEXT* lpText = this->FindText(iSection, iIndex);

	if (lpText == NULL)
	{
		size_t iFormatSize = this->m_strMissingText.size() + 1;
		int iLimit = (iFormatSize < (size_t)iSize) ? (int)iFormatSize : iSize;

		_snprintf_s(lpszBuffer, iLimit, _TRUNCATE, this->m_strMissingText.c_str(), iIndex);
		return;
	}

	size_t iLength = lpText->strText.size();
	size_t iCopy = (iLength < (size_t)iSize) ? iLength : (size_t)(iSize - 1);

	memcpy(lpszBuffer, lpText->strText.c_str(), iCopy);
	lpszBuffer[iCopy] = 0;
}

// dump 10D454F0
std::string CLanguage::GetText(int iSection, int iIndex)
{
	const LANGUAGE_TEXT* lpText = this->FindText(iSection, iIndex);

	if (lpText != NULL)
	{
		return lpText->strText;
	}

	char szText[LANGUAGE_MISSING_SIZE];

	memset(szText, 0, sizeof(szText));

	_snprintf_s(szText, sizeof(szText), _TRUNCATE, this->m_strMissingText.c_str(), iIndex);

	return std::string(szText);
}

// dump 10D45610: GetText read as UTF-8 (empty if the text is empty or the conversion fails)
std::wstring CLanguage::GetTextW(int iSection, int iIndex)
{
	std::string strText = this->GetText(iSection, iIndex);

	if (strText.empty() != false)
	{
		return std::wstring();
	}

	int iSize = MultiByteToWideChar(CP_UTF8, 0, strText.c_str(), -1, NULL, 0);

	if (iSize == 0)
	{
		return std::wstring();
	}

	std::wstring strResult(iSize - 1, 0);

	if (MultiByteToWideChar(CP_UTF8, 0, strText.c_str(), -1, &strResult[0], iSize) == 0)
	{
		return std::wstring();
	}

	return strResult;
}

// dump 10D45850: lpszDefault (or empty) when the text is not in the file
std::wstring CLanguage::GetTextW(int iSection, int iIndex, const wchar_t* lpszDefault)
{
	if (this->IsText(iSection, iIndex) == false)
	{
		return std::wstring((lpszDefault != NULL) ? lpszDefault : L"");
	}

	return this->GetTextW(iSection, iIndex);
}

// dump 10D459A0
bool CLanguage::IsText(int iSection, int iIndex)
{
	return this->FindText(iSection, iIndex) != NULL;
}
