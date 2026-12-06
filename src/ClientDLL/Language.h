//////////////////////////////////////////////////////////////////////
// Language.h
// S22 texts of the client, dump IGC.dll 22.1.1.0 T4: RTTI CLanguage (vftable 10E875C8), global object 10F9B270.
//
// Files (XML, the whole file XOR byte_10EDF9B0[i & 31], the same 32 bytes as the BMD key 10EDF86C):
//  - .\Data\Local\CustomText.bmd: <Language> with one child per section, <Msg ID Text [ColorID]>.
//  - .\Data\Local\Lang.template: the same layout; only the sections with the format check flag are read and only their
//    printf arguments are kept, to validate the CustomText.bmd texts at load (wrong count/order -> error and exit).
// Sections: the 14 of the table 10E87210 (ids 0..13) and every other child of <Language> as a custom section, ids from
// LANGUAGE_CUSTOM_SECTION in file order, attribute Utf8 (default 1).
// Lang.mpr is not read here: the main reads it itself (password patch MAIN_LANGMPR_PASSWORD, MainPatch.h).
// Current item/world/UI text consumers exist. The historical 43 callers of 10D454F0 require individual mapping/ABI review; this is not 43 missing implementations.
#ifndef LANGUAGE_H
#define LANGUAGE_H

#include <unordered_map>

namespace pugi
{
	class xml_document;
}

#define LANGUAGE_CUSTOM_TEXT_FILE	".\\Data\\Local\\CustomText.bmd"	// dump 10E87424
#define LANGUAGE_TEMPLATE_FILE		".\\Data\\Local\\Lang.template"		// dump 10E87368
#define LANGUAGE_MISSING_TEXT		"Missing Text: %d"					// dump 10E871FC
#define LANGUAGE_CUSTOM_SECTION		1000	// dump 10D464BE: id of the first custom section
#define LANGUAGE_CONVERT_SIZE		0x200	// dump 10D45E2D: buffer of the code page conversion (511 chars + 0)
#define LANGUAGE_UTF8_SIZE			0x1000	// dump 10D76F7F / 10D76B67: buffers of the UTF-8 conversion
#define MAIN_GLOBAL_TEXT			0x0069B689	// thiscall (MAIN_GLOBAL_TEXT_OBJECT, index) -> text of the main
#define MAIN_GLOBAL_TEXT_OBJECT		0x0732DFB0
#define LANGUAGE_MISSING_SIZE		128		// dump 10D454F0: buffer of the missing text (the dump passes 129 as its size)

// dump 10E87210: ids of the fixed sections (child names of <Language> in the table)
enum eLanguageSection
{
	LANGUAGE_GAME_WINDOW = 0,
	LANGUAGE_IN_GAME_GENERAL = 1,
	LANGUAGE_COMMAND_WINDOW = 2,
	LANGUAGE_ADD_STATS = 3,
	LANGUAGE_RANKING_PANEL = 4,
	LANGUAGE_ANTI_LAG = 5,
	LANGUAGE_RECONNECT = 6,
	LANGUAGE_CAMERA_3D = 7,
	LANGUAGE_EXP_TOOLTIP = 8,
	LANGUAGE_BUFF_TOOLTIP = 9,
	LANGUAGE_ITEM_BANK = 10,
	LANGUAGE_DAILY_REWARD = 11,
	LANGUAGE_OPTION_TEXT = 12,
	LANGUAGE_MAP_NAME = 13,
	MAX_LANGUAGE_SECTION = 14,
};

// dump 10E87210: one entry of the section table (12 bytes)
struct LANGUAGE_SECTION_INFO
{
	const char* lpszName;	// +0x00 child name of <Language>
	int iSection;			// +0x04 section id
	bool bConvert;			// +0x08 convert the UTF-8 text to the code page of [Language] (dump 10D76D00)
	bool bCheckFormat;		// +0x09 compare the printf arguments with Lang.template
};

// dump 10D45F04..10D45F36: one text of a section (0x20 bytes)
struct LANGUAGE_TEXT
{
	int iIndex;				// +0x00 Msg ID
	std::string strText;	// +0x04 Msg Text (Lang.template: only its printf arguments, see GetFormatArgs)
	int iColor;				// +0x1C Msg ColorID (0 if absent)
};

typedef std::vector<LANGUAGE_TEXT> LANGUAGE_TEXT_LIST;

class CLanguage
{
public:
	CLanguage();			// dump 10D44AE0
	virtual ~CLanguage();	// dump 10D44D10

	void Init();	// dump 10D45A10
	void Load();	// dump 10D45B40
	void Clear();	// dump 10D44FB0

	int GetColor(int iSection, int iIndex);								// dump 10D44FF0
	const char* GetTextPtr(int iSection, int iIndex);					// dump 10D453E0
	void CopyText(char* lpszBuffer, int iSize, int iSection, int iIndex);			// dump 10D45450
	std::string GetText(int iSection, int iIndex);						// dump 10D454F0
	std::wstring GetTextW(int iSection, int iIndex);					// dump 10D45610
	std::wstring GetTextW(int iSection, int iIndex, const wchar_t* lpszDefault);	// dump 10D45850
	bool IsText(int iSection, int iIndex);								// dump 10D459A0

private:
	static int ReadFile(const char* lpszFile, std::vector<BYTE>& vtData, pugi::xml_document& Document);	// dump 10D45A30
	void LoadTemplate();												// dump 10D46E20
	std::string GetTemplateText(int iSection, int iIndex);				// dump 10D458E0
	static std::string GetFormatArgs(std::string strText);				// dump 10D45060
	static bool CheckFormat(std::string strTemplate, std::string strText);	// dump 10D474B0
	static void ConvertText(const char* lpszText, char* lpszBuffer, int iSize);	// dump 10D76D00

public:
	static void ConvertTextUtf8(const char* lpszText, char* lpszBuffer, int iSize);	// dump 10D76BF0 (CLangExtension unit)
	static std::string GetMainTextUtf8(int iIndex);						// dump 10D76F50 (CLangExtension unit)
	static std::string GetTextUtf8(const char* lpszText);				// dump 10D76B30 (CLangExtension unit)

private:
	const LANGUAGE_TEXT* FindText(int iSection, int iIndex);			// local helper of 10D44FF0..10D459A0 (inlined lookup)

	std::unordered_map<int, LANGUAGE_TEXT_LIST> m_mapText;		// +0x04 section id -> texts of CustomText.bmd
	std::unordered_map<int, LANGUAGE_TEXT_LIST> m_mapTemplate;	// +0x24 section id -> printf arguments of Lang.template
	std::map<std::string, int> m_mapSection;					// +0x44 section name -> section id
	std::string m_strMissingText;								// +0x4C format of the missing text
};

extern CLanguage gLanguage;	// dump 10F9B270

#endif
