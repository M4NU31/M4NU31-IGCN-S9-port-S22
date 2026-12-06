//////////////////////////////////////////////////////////////////////
// MuunInfoMng.cpp
#include "StdAfx.h"
#include "MuunInfoMng.h"
#include "TLog.h"
#include "configread.h"
#include "zzzitem.h"
#include "winutil.h"

CMuunInfoMng::CMuunInfoMng()
{
	this->m_iMuunInfoCount = 0;
	this->m_iMuunOptCount = 0;
	this->m_iMuunAddOptCount = 0;
}

CMuunInfoMng::~CMuunInfoMng()
{
}

// "MAX" or -1: MaxNormalLevel + MaxMasterLevel of Common.ini
int CMuunInfoMng::ReadLevelValue(const char * szValue, int iDefault)
{
	int iMaxLevel = g_ConfigRead.data.common.UserMaxLevel + g_ConfigRead.data.common.MLUserMaxLevel;

	if (szValue == NULL || szValue[0] == 0)
	{
		return iDefault;
	}

	if (_stricmp(szValue, "MAX") == 0)
	{
		return iMaxLevel;
	}

	int iValue = atoi(szValue);
	return iValue == -1 ? iMaxLevel : iValue;
}

bool CMuunInfoMng::LoadScriptMuunSystemInfo(char *lpszFileName)
{
	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(lpszFileName);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("Error loading %s file (%s)", lpszFileName, res.description());
		return false;
	}

	for (int i = 0; i < MAX_MUUN_ITEM; i++)
	{
		this->m_MuunInfo[i].Clear();
	}

	this->m_iMuunInfoCount = 0;

	for (pugi::xml_node muun = file.child("MuunSystem").child("Muun"); muun; muun = muun.next_sibling())
	{
		if (this->m_iMuunInfoCount >= MAX_MUUN_ITEM)
		{
			g_Log.MsgBox("[MuunSystem] Too many Muuns in %s (max %d)", lpszFileName, MAX_MUUN_ITEM);
			break;
		}

		CMuunInfo Info;

		Info.m_iIndex = muun.attribute("ID").as_int(0);

		// dump 14054DAEB: an ID out of 0..399 stops the load with an error
		if (Info.m_iIndex < 0 || Info.m_iIndex >= MAX_MUUN_ITEM)
		{
			g_Log.Add("[MuunSystem][LoadScriptMuunSystemInfo] Invalid Index");
			g_Log.MsgBox("[MuunSystem] Invalid Index : %d", Info.m_iIndex);
			return false;
		}
		Info.m_iItemNum = ITEMGET(muun.attribute("ItemCat").as_int(0), muun.attribute("ItemIndex").as_int(0));
		Info.m_iGrade = muun.attribute("Grade").as_int(0);
		Info.m_iMuunType = muun.attribute("Type").as_int(0);
		Info.m_iMuunRank = muun.attribute("Rank").as_int(0);
		Info.m_iOptIndex = muun.attribute("OptionIndex").as_int(0);
		Info.m_iAddOptIndex = muun.attribute("AddOptionIndex").as_int(0);
		Info.m_iSetPeriod = muun.attribute("SetPeriod").as_int(0);
		Info.m_iDelayTime = muun.attribute("SkillDelayTime").as_int(0);

		if (Info.m_iSetPeriod == MUUN_PERIOD_DATE)
		{
			Info.m_lAddOptStart = this->ConvertStringToTime(muun.attribute("OptionStartDate").as_string("2000-01-01"));
			Info.m_lAddOptEnd = this->ConvertStringToTime(muun.attribute("OptionEndDate").as_string("2000-01-01"));
		}
		else if (Info.m_iSetPeriod == MUUN_PERIOD_DAYS || Info.m_iSetPeriod == MUUN_PERIOD_SECONDS)
		{
			Info.m_iDuration = muun.attribute("Duration").as_int(0);
		}

		int iEvolutionType = muun.attribute("EvolutionItemCat").as_int(-1);
		int iEvolutionIndex = muun.attribute("EvolutionItemIndex").as_int(-1);

		Info.m_iEvolutionMuunNum = (iEvolutionType == -1 || iEvolutionIndex == -1) ? -1 : ITEMGET(iEvolutionType, iEvolutionIndex);

		this->m_MuunInfo[this->m_iMuunInfoCount++] = Info;
	}

	return true;
}

bool CMuunInfoMng::LoadScriptMuunSystemOption(const char *lpszFileName)
{
	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(lpszFileName);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("Error loading %s file (%s)", lpszFileName, res.description());
		return false;
	}

	for (int i = 0; i < MAX_MUUN_OPTION; i++)
	{
		this->m_MuunOpt[i].Clear();
	}

	this->m_iMuunOptCount = 0;

	for (pugi::xml_node option = file.child("MuunSystem").child("Option"); option; option = option.next_sibling())
	{
		CMuunOpt Opt;
		char szAttr[16];

		Opt.m_iIndex = option.attribute("Index").as_int(0);

		if (Opt.m_iIndex < 0 || Opt.m_iIndex >= MAX_MUUN_OPTION)	// dump 14054E03B: the load fails
		{
			g_Log.Add("[MuunSystem][LoadScriptMuunSystemOption] Invalid Index");
			g_Log.MsgBox("[MuunSystem] Invalid Index : %s %d", lpszFileName, Opt.m_iIndex);
			return false;
		}

		if (this->m_iMuunOptCount >= MAX_MUUN_OPTION)	// dump 14054E075: no free entry, the option is skipped
		{
			continue;
		}

		Opt.m_iPlayerMinLevel = option.attribute("PlayerMinLevel").as_int(1);
		Opt.m_iPlayerMaxLevel = this->ReadLevelValue(option.attribute("PlayerMaxLevel").as_string(""), 0);
		Opt.m_iOptType = option.attribute("Type").as_int(0);

		for (int i = 0; i < MAX_MUUN_OPT_LEVEL_VALUE; i++)
		{
			sprintf_s(szAttr, sizeof(szAttr), "Value%d", i);
			Opt.m_iMuunLvVal[i] = option.attribute(szAttr).as_int(0);
		}

		Opt.m_iConditionType = option.attribute("ConditionType").as_int(0);
		Opt.m_iConditionVal1 = option.attribute("ConditionValue1").as_int(0);
		Opt.m_iConditionVal2 = this->ReadLevelValue(option.attribute("ConditionValue2").as_string(""), 0);
		Opt.m_iTempestConditionType = option.attribute("TempestConditionType").as_int(0);
		Opt.m_iTempestConditionVal1 = option.attribute("TempestConditionValue1").as_int(0);
		Opt.m_iTempestConditionVal2 = this->ReadLevelValue(option.attribute("TempestConditionValue2").as_string(""), 0);

		this->m_MuunOpt[this->m_iMuunOptCount++] = Opt;
	}

	return true;
}

// S22 IGC.GameServer_R_dump.exe sub_14054E180: CMuunInfoMng::LoadScriptMuunAddOption (MuunAddOption.xml)
bool CMuunInfoMng::LoadScriptMuunAddOption(const char *lpszFileName)
{
	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(lpszFileName);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("Error loading %s file (%s)", lpszFileName, res.description());
		return false;
	}

	for (int i = 0; i < MAX_MUUN_ADD_OPTION; i++)
	{
		this->m_MuunAddOpt[i].Clear();
	}

	this->m_iMuunAddOptCount = 0;

	for (pugi::xml_node option = file.child("MuunSystem").child("Option"); option; option = option.next_sibling())
	{
		CMuunAddOpt AddOpt;
		char szAttr[16];

		AddOpt.m_iIndex = option.attribute("Index").as_int(0);

		// 14054E434: an index over 19 stops the load (false). The dump looks for a free entry among 200 (14054E45E) of a
		// 20 entry table; ours stops at the 20 entries of m_MuunAddOpt
		if (AddOpt.m_iIndex < 0 || AddOpt.m_iIndex >= MAX_MUUN_ADD_OPTION || this->m_iMuunAddOptCount >= MAX_MUUN_ADD_OPTION)
		{
			g_Log.Add("[MuunSystem][LoadScriptMuunSystemAddOption] Invalid Index");
			g_Log.MsgBox("[MuunSystem] Invalid Index : %s %d", lpszFileName, AddOpt.m_iIndex);
			return false;
		}

		AddOpt.m_iPlayerMinLevel = option.attribute("PlayerMinLevel").as_int(1);
		AddOpt.m_iPlayerMaxLevel = this->ReadLevelValue(option.attribute("PlayerMaxLevel").as_string(""), 0);
		AddOpt.m_iAddOptType = option.attribute("Type").as_int(0);

		for (int i = 0; i < MAX_MUUN_OPT_LEVEL_VALUE; i++)
		{
			sprintf_s(szAttr, sizeof(szAttr), "Value%d", i);
			AddOpt.m_iMuunLvVal[i] = option.attribute(szAttr).as_int(0);
		}

		this->m_MuunAddOpt[this->m_iMuunAddOptCount++] = AddOpt;
	}

	return true;
}

// S22 IGC.GameServer_R_dump.exe sub_14054E530: 0 without a date or over 20 characters; year, month and day are the first three
// tokens of "-: " and the time is the local end of that day, 23:59:59 (CTime 1402C1990, nDST -1)
time_t CMuunInfoMng::ConvertStringToTime(const char *pchTime)
{
	if (pchTime == NULL)
	{
		return 0;
	}

	char szTime[21];
	int iLen = strlen(pchTime);

	if (iLen - 1 > 19)
	{
		return 0;
	}

	memset(szTime, 0, sizeof(szTime));
	memcpy(szTime, pchTime, iLen);

	char * pchToken = strtok(szTime, "-: ");
	int iYear = (pchToken != NULL) ? atoi(pchToken) : 0;

	pchToken = strtok(NULL, "-: ");
	int iMonth = (pchToken != NULL) ? atoi(pchToken) : 0;

	pchToken = strtok(NULL, "-: ");
	int iDay = (pchToken != NULL) ? atoi(pchToken) : 0;

	tm stTime;

	memset(&stTime, 0, sizeof(stTime));
	stTime.tm_year = iYear - 1900;
	stTime.tm_mon = iMonth - 1;
	stTime.tm_mday = iDay;
	stTime.tm_hour = 23;
	stTime.tm_min = 59;
	stTime.tm_sec = 59;
	stTime.tm_isdst = -1;

	return mktime(&stTime);
}

CMuunInfo * CMuunInfoMng::GetMuunItemNumToMuunInfo(int iMuunItemNum)
{
	for (int i = 0; i < this->m_iMuunInfoCount; i++)
	{
		if (this->m_MuunInfo[i].GetItemNum() == iMuunItemNum)
		{
			return &this->m_MuunInfo[i];
		}
	}

	return NULL;
}

CMuunOpt * CMuunInfoMng::GetMuunOpt(int iOptIndex, int iPlayerLevel)
{
	for (int i = 0; i < this->m_iMuunOptCount; i++)
	{
		if (this->m_MuunOpt[i].m_iIndex == iOptIndex && this->m_MuunOpt[i].IsPlayerLevel(iPlayerLevel) == true)
		{
			return &this->m_MuunOpt[i];
		}
	}

	return NULL;
}

CMuunAddOpt * CMuunInfoMng::GetMuunAddOpt(int iAddOptIndex, int iPlayerLevel)
{
	for (int i = 0; i < this->m_iMuunAddOptCount; i++)
	{
		if (this->m_MuunAddOpt[i].m_iIndex == iAddOptIndex && this->m_MuunAddOpt[i].IsPlayerLevel(iPlayerLevel) == true)
		{
			return &this->m_MuunAddOpt[i];
		}
	}

	return NULL;
}

int CMuunInfoMng::GetBeforeEvolutionMuunItemIndex(int iItemNum)
{
	for (int i = 0; i < this->m_iMuunInfoCount; i++)
	{
		if (this->m_MuunInfo[i].GetEvolutionMuunNum() == iItemNum)
		{
			return this->m_MuunInfo[i].GetItemNum();
		}
	}

	return -1;
}
