//////////////////////////////////////////////////////////////////////
// MovePlayers.cpp
#include "stdafx.h"
#include "MovePlayers.h"
#include "MapClass.h"
#include "user.h"
#include "TLog.h"
#include "configread.h"

CMovePlayers g_MovePlayers;

CMovePlayers::CMovePlayers()
{
	this->Init();
}

CMovePlayers::~CMovePlayers()
{
}

// dump 1400C0320
void CMovePlayers::Init()
{
	this->m_bEnable = false;
	this->m_iGate = -1;
	this->m_vtSchedule.clear();
	this->m_dwLastTick = GetTickCount64();
}

// dump 1400C0360: <MovePlayers Enable Gate><Schedule><Start Year Month Day DayOfWeek Hour Minute ActiveMaps="0,2,3"/></Schedule>
void CMovePlayers::LoadFile(LPSTR szFile)
{
	this->Init();

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)	// the dump returns silently (the file is not shipped)
	{
		return;
	}

	pugi::xml_node main = file.child("MovePlayers");

	this->m_bEnable = main.attribute("Enable").as_bool(false);
	this->m_iGate = main.attribute("Gate").as_int(0);

	for (pugi::xml_node start = main.child("Schedule").child("Start"); start; start = start.next_sibling())
	{
		MOVE_PLAYERS_SCHEDULE Schedule;
		memset(Schedule.btActiveMap, 0, sizeof(Schedule.btActiveMap));

		Schedule.iYear = start.attribute("Year").as_int(0);
		Schedule.iMonth = start.attribute("Month").as_int(0);
		Schedule.iDay = start.attribute("Day").as_int(0);
		Schedule.iDayOfWeek = start.attribute("DayOfWeek").as_int(0);
		Schedule.iHour = start.attribute("Hour").as_int(0);
		Schedule.iMinute = start.attribute("Minute").as_int(0);

		// comma separated map numbers (boost tokenizer + std::stoi in the dump); only maps < 200 (the dump also calls 140508AA0,
		// virtualized: emulated, maps 147 and up need the IGC license feature 23, on in the port, so every map passes)
		std::string strMaps = start.attribute("ActiveMaps").as_string("");
		size_t pos = 0;

		while (pos <= strMaps.size())
		{
			size_t next = strMaps.find(',', pos);

			if (next == std::string::npos)
			{
				next = strMaps.size();
			}

			std::string strToken = strMaps.substr(pos, next - pos);
			pos = next + 1;

			if (strToken.empty())
			{
				continue;
			}

			// the dump's std::stoi throws on a non number (aborting the load): skip the token instead
			char * pEnd = NULL;
			long lMap = strtol(strToken.c_str(), &pEnd, 10);

			if (pEnd == strToken.c_str())
			{
				g_Log.Add("[MovePlayers] Invalid ActiveMaps token (%s) in %s", strToken.c_str(), szFile);
				continue;
			}

			if (lMap >= 0 && lMap < MOVE_PLAYERS_MAX_MAP && MapNumberCheck(lMap) == TRUE)
			{
				Schedule.btActiveMap[lMap] = 1;
			}
		}

		this->m_vtSchedule.push_back(Schedule);
	}
}

// dump 1400C0C10: -1 = any value
bool CMovePlayers::CheckTime(MOVE_PLAYERS_SCHEDULE * lpSchedule)
{
	time_t tNow = time(NULL);
	tm tmNow;

	if (localtime_s(&tmNow, &tNow) != 0)
	{
		memset(&tmNow, 0, sizeof(tmNow));
	}

	if (lpSchedule->iYear != -1 && lpSchedule->iYear != tmNow.tm_year + 1900)
	{
		return false;
	}

	if (lpSchedule->iMonth != -1 && lpSchedule->iMonth != tmNow.tm_mon + 1)
	{
		return false;
	}

	if (lpSchedule->iDay != -1 && lpSchedule->iDay != tmNow.tm_mday)
	{
		return false;
	}

	if (lpSchedule->iDayOfWeek != -1 && lpSchedule->iDayOfWeek != tmNow.tm_wday + 1)
	{
		return false;
	}

	if (lpSchedule->iHour != -1 && lpSchedule->iHour != tmNow.tm_hour)
	{
		return false;
	}

	if (lpSchedule->iMinute != -1 && lpSchedule->iMinute != tmNow.tm_min)
	{
		return false;
	}

	return true;
}

// dump 1400C0B10: checked every 10 seconds (so a matching minute moves the characters again while it lasts, as in the dump)
void CMovePlayers::Run()
{
	if (this->m_bEnable == false)
	{
		return;
	}

	if (GetTickCount64() - this->m_dwLastTick < 10000)
	{
		return;
	}

	this->m_dwLastTick = GetTickCount64();

	for (std::vector<MOVE_PLAYERS_SCHEDULE>::iterator it = this->m_vtSchedule.begin(); it != this->m_vtSchedule.end(); ++it)
	{
		if (this->CheckTime(&(*it)) == false)
		{
			continue;
		}

		for (int n = g_ConfigRead.server.GetObjectStartUserIndex(); n < g_ConfigRead.server.GetObjectMax(); n++)
		{
			if (gObj[n].Connected != PLAYER_PLAYING || gObj[n].Type != OBJ_USER)
			{
				continue;
			}

			if (gObj[n].MapNumber < 0 || gObj[n].MapNumber >= MOVE_PLAYERS_MAX_MAP)	// the dump indexes the 200 flags with the WORD map number
			{
				continue;
			}

			if (it->btActiveMap[gObj[n].MapNumber] == 1)
			{
				gObjMoveGate(n, this->m_iGate);
			}
		}
	}
}
