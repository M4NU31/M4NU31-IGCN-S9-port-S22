//////////////////////////////////////////////////////////////////////
// DailyReward.cpp
#include "stdafx.h"
#include <memory>
#include "DailyReward.h"
#include "ServerInfo.h"
#include "..\Library\Pugixml\src\pugixml.hpp"

CDailyReward gDailyReward;

// dump 10D2E920: only the flag and the status bytes are zeroed (the table of a global object is zero)
CDailyReward::CDailyReward()
{
	memset(this->m_Day, 0, sizeof(this->m_Day));
	memset(this->m_Week, 0, sizeof(this->m_Week));

	this->m_iMonthLangID = 0;
	this->m_btLoaded = 0;

	memset(this->m_btStatus, 0, sizeof(this->m_btStatus));
}

// dump 10D2E950 / 10D2E960
CDailyReward::~CDailyReward()
{
}

// dump 10D2E9D0 (virtualized): rebuilt loader of DailyReward.bmd (see DailyReward.h for the evidence). A missing file shows
// the message of the dump and exits as the native loaders; a corrupted file loads nothing; a Day / Week Number out of range
// shows its message of the dump and stops the load (CItemSellSystem 10D3A200).
void CDailyReward::Init()
{
	FILE* hFile = fopen(DAILY_REWARD_FILE, "rb");

	if (hFile == NULL)
	{
		MessageBoxA(NULL, "DailyReward.bmd file not found", "Error", MB_ICONERROR);
		ExitProcess(0);
	}

	// Close the ordinary file if the existing vector allocation unwinds.
	std::unique_ptr<FILE, int(*)(FILE*)> FileOwner(hFile, &fclose);

	fseek(hFile, 0, SEEK_END);
	long lSize = ftell(hFile);
	fseek(hFile, 0, SEEK_SET);

	std::vector<BYTE> vtData((lSize > 0) ? lSize : 0);

	if (lSize > 0)
	{
		fread(&vtData[0], 1, lSize, hFile);
	}

	FileOwner.reset();

	ServerInfoDecodeBMD(vtData);	// XOR with 10EDF86C

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_buffer(vtData.empty() ? "" : (const char*)&vtData[0], vtData.size(), pugi::parse_default, pugi::encoding_auto);

	if (res.status != pugi::status_ok)
	{
		return;
	}

	pugi::xml_node DailyRewards = file.child("DailyRewards");

	for (pugi::xml_node Day = DailyRewards.child("DailyReward").child("Day"); Day; Day = Day.next_sibling())
	{
		int iNumber = Day.attribute("Number").as_int(0);

		if (iNumber < 1 || iNumber > MAX_DAILY_REWARD_DAY)
		{
			MessageBoxA(NULL, "[DailyRewards] Invalid Day Number", "Error", MB_OK);
			return;
		}

		this->m_Day[iNumber - 1].iNumber = iNumber;
		this->m_Day[iNumber - 1].iLangID = Day.attribute("LangID").as_int(-1);
	}

	for (pugi::xml_node Week = DailyRewards.child("WeeklyBonus").child("Week"); Week; Week = Week.next_sibling())
	{
		int iNumber = Week.attribute("Number").as_int(0);

		if (iNumber < 1 || iNumber > MAX_DAILY_REWARD_WEEK)
		{
			MessageBoxA(NULL, "[DailyRewards] Invalid Week Number", "Error", MB_OK);
			return;
		}

		this->m_Week[iNumber - 1].iNumber = iNumber;
		this->m_Week[iNumber - 1].iLangID = Week.attribute("LangID").as_int(-1);
	}

	this->m_iMonthLangID = DailyRewards.child("MonthlyBonus").attribute("LangID").as_int(-1);
}

// dump 10D2E990: type0 day,1 week,2 month (index ignored); local correction rejects out-of-array day/week indices.
int CDailyReward::GetLangID(BYTE btType, int iIndex)
{
	if (btType == 0)
	{
		if ((unsigned int)iIndex >= MAX_DAILY_REWARD_DAY)
		{
			return -1;
		}

		return this->m_Day[iIndex].iLangID;
	}

	if (btType == 1)
	{
		if ((unsigned int)iIndex >= MAX_DAILY_REWARD_WEEK)
		{
			return -1;
		}

		return this->m_Week[iIndex].iLangID;
	}

	if (btType == 2)
	{
		return this->m_iMonthLangID;
	}

	return -1;
}

// part of GameProtocol 10D7A580: the 36 status bytes of S2C FA:2E
void CDailyReward::SetStatus(const BYTE* lpStatus)
{
	memcpy(this->m_btStatus, lpStatus, sizeof(this->m_btStatus));
}
