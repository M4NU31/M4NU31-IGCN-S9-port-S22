//////////////////////////////////////////////////////////////////////
// Lang.h
#pragma once

// S22 Langs\*.xml sections besides Message / Map / VIPSystem (dump language section ids)
enum LANG_SECTION
{
	LANG_SECTION_AUTOSTAT = 0,
	LANG_SECTION_HIDEANDSEEK = 1,	// dump section 3
	LANG_SECTION_RAFFLE = 2,
	MAX_LANG_SECTION = 3,
};

// dump 1404F72B6..1404F730D: one code page per language ID 0..5
#define MAX_LANG_CODEPAGE 6

// sections of a language file checked against Data\Langs\Lang.template (dump 1404F74E0 / 1404F86B0): each text must have the same
// format arguments (regex %[0-9]*[sd], in order) as the template text of its ID
enum LANG_TEMPLATE_SECTION
{
	LANG_TEMPLATE_MESSAGE = 0,	// IDs 0..1023
	LANG_TEMPLATE_AUTOSTAT = 1,	// 0..49
	LANG_TEMPLATE_HIDEANDSEEK = 2,	// 0..19
	LANG_TEMPLATE_RAFFLE = 3,	// 0..39
	LANG_TEMPLATE_VIP = 4,	// 0..119
	MAX_LANG_TEMPLATE = 5,
};

struct Language
{
	void Clear()
	{
		this->LangID = 0;
		this->Enable = false;

		this->m_vtText.clear();
		this->m_vtMap.clear();
		this->m_vtVip.clear();

		for (int i = 0; i < MAX_LANG_SECTION; i++)
		{
			this->m_vtSection[i].clear();
		}

		strcpy(this->FileName, "");
	}

	int LangID;
	char FileName[64];
	bool Enable;

	std::map<int, std::string> m_vtText;
	std::map<int, std::string> m_vtMap;
	std::map<int, std::string> m_vtVip;	// S22 <VIPSystem> section (VIP names, rate change messages)
	std::map<int, std::string> m_vtSection[MAX_LANG_SECTION];	// <AutoStat>, <HideAndSeek>, <RaffleEvent>
};

struct LangData
{
	LangData()
	{
		this->Init();
	}

	void Init()
	{
		this->DefaultLang = 0;
		this->m_mapLanguages.clear();

		for (int i = 0; i < MAX_LANG_CODEPAGE; i++)
		{
			this->CodePage[i] = -1;
		}
	}

	int DefaultLang;
	std::map<int, Language> m_mapLanguages;
	int CodePage[MAX_LANG_CODEPAGE];	// dump Lang+0xC: Windows code page of language ID 0..5 from <LanguageSystem Set>, -1 when not set
};

class CLanguage
{
public:
	void Init();
	bool LoadLanguage(Language & Lang);

	char *GetText(int LangID, int TextID);
	char *GetMap(int LangID, int MapID);
	char *GetVipText(int LangID, int TextID);	// NULL when missing
	char *GetSectionText(int LangID, int iSection, int TextID);	// "" when missing
	int GetDefaultLangID() { return this->m_LangData.DefaultLang; }
	bool IsLangEnabled(int LangID);	// dump 1404F9190
	int GetCodePage(int LangID);	// dump 1404F91B0: code page used to read names / chat of a player of that language

private:
	bool LoadTemplate();	// dump 1404F74E0
	static void GetArgSignature(const char * szText, std::string & szSignature);	// dump 1404F7B90
	bool CheckArgSignature(int iSection, int iTextID, const char * szText);	// dump 1404F81D0

	LangData m_LangData;
	std::map<int, std::string> m_mapTemplate[MAX_LANG_TEMPLATE];	// argument signature of each template text
};

extern CLanguage Lang;

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

