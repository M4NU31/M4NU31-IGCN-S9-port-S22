//////////////////////////////////////////////////////////////////////
// Lang.cpp
#include "stdafx.h"
#include "Lang.h"
#include "TLog.h"
#include "GameMain.h"
#include "configread.h"
#include <regex>

CLanguage Lang;

static const BYTE s_btLangTemplateKey[32] =	// dump 1409CC360
{
	0x3E, 0xE2, 0x99, 0x90, 0xB7, 0x2D, 0xD7, 0xB5, 0xE8, 0x85, 0xE0, 0x07, 0x91, 0x93, 0x4E, 0x02,
	0x37, 0x9D, 0xB3, 0x39, 0x8F, 0x4A, 0xE1, 0x09, 0x2D, 0x32, 0xA1, 0xB8, 0xCB, 0x9F, 0x12, 0xE1
};

// dump 1404F7B90: the format arguments of a text (std::regex "%[0-9]*[sd]") joined with a space
void CLanguage::GetArgSignature(const char * szText, std::string & szSignature)
{
	static const std::regex s_rxArg("%[0-9]*[sd]");
	std::string szSource = szText;

	szSignature.clear();

	for (std::sregex_iterator It(szSource.begin(), szSource.end(), s_rxArg), End; It != End; )
	{
		szSignature.append(It->str());

		if (++It != End)
		{
			szSignature.append(" ");
		}
	}
}

// dump 1404F81D0: strcmp of the template signature of the ID (empty when the template has no such ID) and the text signature
bool CLanguage::CheckArgSignature(int iSection, int iTextID, const char * szText)
{
	std::string szSignature;
	this->GetArgSignature(szText, szSignature);

	std::map<int, std::string>::iterator It = this->m_mapTemplate[iSection].find(iTextID);

	return szSignature == ((It != this->m_mapTemplate[iSection].end()) ? It->second : std::string(""));
}

// dump 1404F74E0 (CLanguage::Init, after LangBase.xml): Data\Langs\Lang.template, XOR 32-byte key; no file shows the MsgBox and ends
// the process (exit 0), a parse error shows the MsgBox and leaves no template (every text with an argument then fails its check)
bool CLanguage::LoadTemplate()
{
	for (int i = 0; i < MAX_LANG_TEMPLATE; i++)
	{
		this->m_mapTemplate[i].clear();
	}

	FILE * fp = NULL;

	if (fopen_s(&fp, g_ConfigRead.GetPath("\\Langs\\Lang.template"), "rb") != 0 || fp == NULL)
	{
		g_Log.MsgBox("[Lang] Lang.template file not found");
		ExitProcess(0);
	}

	fseek(fp, 0, SEEK_END);
	int iSize = ftell(fp);
	rewind(fp);

	std::vector<BYTE> vtBuffer((iSize > 0) ? iSize : 1, 0);

	if (iSize > 0)
	{
		fread(&vtBuffer[0], 1, iSize, fp);
	}

	fclose(fp);

	for (int i = 0; i < iSize; i++)
	{
		vtBuffer[i] ^= s_btLangTemplateKey[i % 32];
	}

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_buffer(&vtBuffer[0], (iSize > 0) ? iSize : 0);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("[Lang] Lang.template file load failed! (%s)", res.description());
		return false;
	}

	static const char * s_szSection[MAX_LANG_TEMPLATE] = { "Message", "AutoStat", "HideAndSeek", "RaffleEvent", "VIPSystem" };
	static const int s_iMaxID[MAX_LANG_TEMPLATE] = { 1023, 49, 19, 39, 119 };
	pugi::xml_node main = file.child("Language");

	for (int i = 0; i < MAX_LANG_TEMPLATE; i++)
	{
		for (pugi::xml_node msg = main.child(s_szSection[i]).child("Msg"); msg; msg = msg.next_sibling())
		{
			int iID = msg.attribute("ID").as_int(0);

			if ((unsigned int)iID > (unsigned int)s_iMaxID[i])
			{
				continue;
			}

			this->GetArgSignature(msg.attribute("Text").as_string(""), this->m_mapTemplate[i][iID]);
		}
	}

	return true;
}

void CLanguage::Init()
{
	this->m_LangData.Init();

	char * szFile = g_ConfigRead.GetPath("LangBase.xml"); 

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("Error - LangBase.xml file load failed! (%s)", res.description());	// dump 1404F7260
		ExitProcess(0);
	}

	this->LoadTemplate();	// dump 1404F7271

	pugi::xml_node main = file.child("LanguageSystem");
	this->m_LangData.DefaultLang = main.attribute("DefaultLang").as_int();

	// dump 1404F7276..1404F730D: <LanguageSystem Set="7">, one hex digit per language ID (at most 6), each one an index of the
	// client code page table (0 Thai .. E UTF-8); the scan stops at the first character that is not a digit 0..E
	static const int s_iCodePageTable[15] = { 874, 932, 936, 949, 950, 1250, 1251, 1252, 1253, 1254, 1255, 1256, 1257, 1258, 65001 };	// dump 1409CC380
	const char * szSet = main.attribute("Set").as_string("7");

	for (int i = 0; i < MAX_LANG_CODEPAGE && szSet[i] != 0; i++)
	{
		if (isxdigit((BYTE)szSet[i]) == 0)
		{
			break;
		}

		int iDigit = isdigit((BYTE)szSet[i]) ? (szSet[i] - '0') : (toupper((BYTE)szSet[i]) - 'A' + 10);

		if (iDigit >= 15)
		{
			break;
		}

		this->m_LangData.CodePage[i] = s_iCodePageTable[iDigit];
	}

	for (pugi::xml_node lang = main.child("Lang"); lang; lang = lang.next_sibling())
	{
		Language m_Lang;
		
		m_Lang.LangID = lang.attribute("ID").as_int();

		// dump 1404F7360..1404F73AD: ID above 5 is rejected, ID 0 (default language) is always enabled
		if ((unsigned int)m_Lang.LangID > 5)
		{
			g_Log.AddC(TColor::Red, "Error - Language ID is out of bound (%d) (Max ID:%d)", m_Lang.LangID, 5);
			continue;
		}

		m_Lang.Enable = (m_Lang.LangID == 0) ? true : lang.attribute("Enable").as_bool();
		strcpy(m_Lang.FileName, lang.attribute("FileName").as_string());
		
		if (m_Lang.Enable == true)
		{
			if(this->LoadLanguage(m_Lang) == false)
			{
				g_Log.AddC(TColor::DarkOrange, "[Language] Load %s language failed", m_Lang.FileName);
				continue;
			}

			else
			{
				g_Log.AddC(TColor::DarkOrange, "[Language] Load %s language definition", m_Lang.FileName);
			}
		}

		this->m_LangData.m_mapLanguages.insert(std::pair<int, Language>(m_Lang.LangID, m_Lang));
	}
}

// dump 1404F86B0: Data\Langs\<FileName>. Message, AutoStat, HideAndSeek, RaffleEvent and VIPSystem: an ID out of bound shows the
// MsgBox and is skipped, a text whose arguments differ from Lang.template shows the MsgBox and ends the process (exit 1); then Map
// (IDs 0..149, no template). A later text of the same ID replaces the former one
bool CLanguage::LoadLanguage(Language & Lang)
{
	pugi::xml_document file;
	char szTemp[256];

	sprintf(szTemp, "\\Langs\\%s", Lang.FileName);
	pugi::xml_parse_result res = file.load_file(g_ConfigRead.GetPath(szTemp));

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("[Lang] %s file load failed! (%s)", szTemp, res.description());
		return false;
	}

	pugi::xml_node main = file.child("Language");

	static const char * s_szSection[MAX_LANG_TEMPLATE] = { "Message", "AutoStat", "HideAndSeek", "RaffleEvent", "VIPSystem" };
	static const int s_iMaxID[MAX_LANG_TEMPLATE] = { 1023, 49, 19, 39, 119 };

	for (int i = 0; i < MAX_LANG_TEMPLATE; i++)
	{
		pugi::xml_node section = main.child(s_szSection[i]);

		// the dump logs the VIPSystem errors with the name of the RaffleEvent node (1404F8DE7 / 1404F8EF6), kept
		const char * szLogSection = main.child(s_szSection[(i == LANG_TEMPLATE_VIP) ? LANG_TEMPLATE_RAFFLE : i]).name();

		for (pugi::xml_node msg = section.child("Msg"); msg; msg = msg.next_sibling())
		{
			int iID = msg.attribute("ID").as_int(0);

			if ((unsigned int)iID > (unsigned int)s_iMaxID[i])
			{
				// dump 1404F8881: for Message the dump passes the ID to the first %s and the section name to %d (a crash); the
				// arguments are given in the order of the text here, as for the other sections
				g_Log.MsgBox("[Lang] (%s)(%s) Text ID is out of bound (%d) (Max ID:%d)", Lang.FileName, szLogSection, iID, s_iMaxID[i]);
				continue;
			}

			const char * szText = msg.attribute("Text").as_string("");

			if (this->CheckArgSignature(i, iID, szText) == false)
			{
				g_Log.MsgBox("Invalid order/count of arguments in %s, section %s, Lang ID: %d", Lang.FileName, szLogSection, iID);
				ExitProcess(1);
			}

			switch (i)
			{
				case LANG_TEMPLATE_MESSAGE:		Lang.m_vtText[iID] = szText;	break;
				case LANG_TEMPLATE_AUTOSTAT:	Lang.m_vtSection[LANG_SECTION_AUTOSTAT][iID] = szText;	break;
				case LANG_TEMPLATE_HIDEANDSEEK:	Lang.m_vtSection[LANG_SECTION_HIDEANDSEEK][iID] = szText;	break;
				case LANG_TEMPLATE_RAFFLE:		Lang.m_vtSection[LANG_SECTION_RAFFLE][iID] = szText;	break;
				case LANG_TEMPLATE_VIP:			Lang.m_vtVip[iID] = szText;	break;
			}
		}
	}

	pugi::xml_node map = main.child("Map");

	for (pugi::xml_node msg = map.child("Msg"); msg; msg = msg.next_sibling())
	{
		int iID = msg.attribute("ID").as_int(0);

		if ((unsigned int)iID > 149)	// dump 1404F8F55
		{
			g_Log.MsgBox("[Lang] (%s)(%s) Map Name is out of bound (%d) (Max ID:%d)", Lang.FileName, map.name(), iID, 149);
			continue;
		}

		Lang.m_vtMap[iID] = msg.attribute("Text").as_string("");
	}

	return true;
}

// dump 1404F9190: ID 0..5 with Enable set
bool CLanguage::IsLangEnabled(int LangID)
{
	if ((unsigned int)LangID > 5)
	{
		return false;
	}

	std::map<int, Language>::iterator It = this->m_LangData.m_mapLanguages.find(LangID);

	return (It != this->m_LangData.m_mapLanguages.end()) && (It->second.Enable == true);
}

// S22 IGC.GameServer_R_dump.exe sub_1404F91B0: code page of language ID 0..5; out of range or not set -> the one of
// language 0, and 1252 (Western) when that one is not set either
int CLanguage::GetCodePage(int LangID)
{
	if ((unsigned int)LangID <= 5 && this->m_LangData.CodePage[LangID] != -1)
	{
		return this->m_LangData.CodePage[LangID];
	}

	if (this->m_LangData.CodePage[0] != -1)
	{
		return this->m_LangData.CodePage[0];
	}

	return 1252;
}

char *CLanguage::GetVipText(int LangID, int TextID)
{
	int iLangID = (LangID == 0) ? this->m_LangData.DefaultLang : LangID;

	std::map<int, Language>::iterator It = this->m_LangData.m_mapLanguages.find(iLangID);

	if (It == this->m_LangData.m_mapLanguages.end())
	{
		return NULL;
	}

	std::map<int, std::string>::iterator ItText = It->second.m_vtVip.find(TextID);

	return (ItText != It->second.m_vtVip.end()) ? (char *)ItText->second.c_str() : NULL;
}

char *CLanguage::GetSectionText(int LangID, int iSection, int TextID)
{
	static char szEmpty[1] = "";
	int iLangID = (LangID == 0) ? this->m_LangData.DefaultLang : LangID;

	if (iSection < 0 || iSection >= MAX_LANG_SECTION)
	{
		return szEmpty;
	}

	std::map<int, Language>::iterator It = this->m_LangData.m_mapLanguages.find(iLangID);

	if (It == this->m_LangData.m_mapLanguages.end())
	{
		return szEmpty;
	}

	std::map<int, std::string>::iterator ItText = It->second.m_vtSection[iSection].find(TextID);

	return (ItText != It->second.m_vtSection[iSection].end()) ? (char *)ItText->second.c_str() : szEmpty;
}

char *CLanguage::GetText(int LangID, int TextID)
{
	int iLangID;

	if (LangID == 0)
	{
		iLangID = this->m_LangData.DefaultLang;
	}

	else
	{
		iLangID = LangID;
	}

	static __declspec(thread) char szError[64];	// was a stack buffer returned to the caller
	sprintf(szError, "NONE (%d)", TextID);

	std::map<int, Language>::iterator It = this->m_LangData.m_mapLanguages.find(iLangID);

	if (It == this->m_LangData.m_mapLanguages.end())
	{
		return szError;
	}

	std::map<int, std::string>::iterator ItText = It->second.m_vtText.find(TextID);

	return (ItText != It->second.m_vtText.end()) ? (char *)ItText->second.c_str() : szError;
}

char *CLanguage::GetMap(int LangID, int MapID)
{
	int iLangID;

	if (LangID == 0)
	{
		iLangID = this->m_LangData.DefaultLang;
	}

	else
	{
		iLangID = LangID;
	}

	static __declspec(thread) char szError[64];	// was a stack buffer returned to the caller
	sprintf(szError, "NONE (%d)", MapID);

	std::map<int, Language>::iterator It = this->m_LangData.m_mapLanguages.find(iLangID);

	if (It == this->m_LangData.m_mapLanguages.end())
	{
		return szError;
	}

	std::map<int, std::string>::iterator ItText = It->second.m_vtMap.find(MapID);

	return (ItText != It->second.m_vtMap.end()) ? (char *)ItText->second.c_str() : szError;
}

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

