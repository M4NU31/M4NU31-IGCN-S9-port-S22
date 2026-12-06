//////////////////////////////////////////////////////////////////////
// EventSchedule.h
// S22 event schedule / entry level helpers:
//  - <Schedule><Start Year Month Day DayOfWeek Hour Minute Second /> : -1 = any, DayOfWeek 1 = Sunday .. 7 = Saturday
//    The dump keeps these in a per event std::list and, at each sync, feeds them to a shared scheduler (ctor 1402DB1E0,
//    AddSchedule 1402DB340, GetSchedule 1402DB290): every <Start> gives its next moment after now (-1 date fields =
//    any, Hour / Minute -1 = every hour / minute, Second -1 = 0, DayOfWeek checked by 1402DC420 with tm_wday + 1) and
//    the nearest one wins. EventScheduleFindNext does the same day by day
//  - <EntryLevel><X Level MinLevel MaxLevel /> : total level (Level + MasterLevel), MaxLevel accepts "MAX"
#ifndef EVENTSCHEDULE_H
#define EVENTSCHEDULE_H

#if _MSC_VER > 1000
#pragma once
#endif

#include "user.h"
#include "TLog.h"
#include "configread.h"

#define EVENT_ENTRY_LEVEL_MAX	65535

struct EVENT_SCHEDULE_DATE
{
	EVENT_SCHEDULE_DATE() { this->iYear = this->iMonth = this->iDay = this->iDayOfWeek = this->iSecond = -1; this->bAnyHour = this->bAnyMinute = false; }

	int iYear;
	int iMonth;
	int iDay;
	int iDayOfWeek;	// 1 Sunday .. 7 Saturday
	int iSecond;
	bool bAnyHour;	// Hour -1: every hour (dump AddSchedule 1402DB3BB / 1402DBB70 steps of 3600 s)
	bool bAnyMinute;	// Minute -1: every minute (steps of 60 s)

	// true when the 9.5 daily HH:MM calculation gives the same result (no date filter, fixed hour / minute, no second)
	bool IsAnyDay() const { return this->iYear == -1 && this->iMonth == -1 && this->iDay == -1 && this->iDayOfWeek == -1 &&
		this->bAnyHour == false && this->bAnyMinute == false && this->iSecond <= 0; }
};

inline void EventScheduleReadDate(pugi::xml_node start, EVENT_SCHEDULE_DATE & Date)
{
	Date.iYear = start.attribute("Year").as_int(-1);
	Date.iMonth = start.attribute("Month").as_int(-1);
	Date.iDay = start.attribute("Day").as_int(-1);
	Date.iDayOfWeek = start.attribute("DayOfWeek").as_int(-1);
	Date.iSecond = start.attribute("Second").as_int(-1);
	Date.bAnyHour = start.attribute("Hour").as_int(0) == -1;
	Date.bAnyMinute = start.attribute("Minute").as_int(0) == -1;
}

inline bool EventScheduleIsDateMatch(const EVENT_SCHEDULE_DATE & Date, const SYSTEMTIME & Time)
{
	if (Date.iYear != -1 && Date.iYear != Time.wYear) return false;
	if (Date.iMonth != -1 && Date.iMonth != Time.wMonth) return false;
	if (Date.iDay != -1 && Date.iDay != Time.wDay) return false;
	if (Date.iDayOfWeek != -1 && Date.iDayOfWeek != Time.wDayOfWeek + 1) return false;

	return true;
}

inline bool EventScheduleIsToday(const EVENT_SCHEDULE_DATE & Date)
{
	SYSTEMTIME Time;
	GetLocalTime(&Time);

	return EventScheduleIsDateMatch(Date, Time);
}

// S22 schedules carry the week day per <Start>; builds the 9.5 ActiveDay cycle (index = SYSTEMTIME::wDayOfWeek)
template <class T>
inline void EventScheduleBuildDayCycle(const T & vtStart, int * lpDayOfWeekCycle)
{
	for (int i = 0; i < 7; i++)
	{
		lpDayOfWeekCycle[i] = FALSE;
	}

	for (typename T::const_iterator It = vtStart.begin(); It != vtStart.end(); It++)
	{
		if (It->Date.iDayOfWeek >= 1 && It->Date.iDayOfWeek <= 7)
		{
			lpDayOfWeekCycle[It->Date.iDayOfWeek - 1] = TRUE;
		}
		else
		{
			for (int i = 0; i < 7; i++)
			{
				lpDayOfWeekCycle[i] = TRUE;
			}
		}
	}
}

#define EVENT_SCHEDULE_SEARCH_DAYS	400
#define EVENT_SCHEDULE_MSEC_MAX_SEC	(20 * 24 * 60 * 60)	// events with int msec counters
#define EVENT_SCHEDULE_RESYNC_MSEC	(60 * 60 * 1000)

template <class T>
inline bool EventScheduleHasDates(const T & vtStart)
{
	for (typename T::const_iterator It = vtStart.begin(); It != vtStart.end(); It++)
	{
		if (It->Date.IsAnyDay() == false)
		{
			return true;
		}
	}

	return false;
}

inline void EventScheduleAddDays(const SYSTEMTIME & Time, int iDays, SYSTEMTIME & Out)
{
	FILETIME ft;
	ULARGE_INTEGER li;

	SystemTimeToFileTime(&Time, &ft);
	li.LowPart = ft.dwLowDateTime;
	li.HighPart = ft.dwHighDateTime;
	li.QuadPart += (ULONGLONG)iDays * 24 * 60 * 60 * 10000000;
	ft.dwLowDateTime = li.LowPart;
	ft.dwHighDateTime = li.HighPart;
	FileTimeToSystemTime(&ft, &Out);	// also fills wDayOfWeek
}

// next start (seconds from now, above iMinRemainSec) of a schedule with Year/Month/Day/DayOfWeek filters
template <class T, class E, class F>
inline bool EventScheduleFindNext(const T & vtStart, F E::*pHour, F E::*pMinute, int iMinRemainSec, int & iRemainSec, int & iHour, int & iMinute, SYSTEMTIME * lpStartDay = NULL)
{
	SYSTEMTIME Now;
	SYSTEMTIME Day;
	GetLocalTime(&Now);

	int iNowSec = Now.wHour * 60 * 60 + Now.wMinute * 60 + Now.wSecond;

	for (int iDay = 0; iDay <= EVENT_SCHEDULE_SEARCH_DAYS; iDay++)
	{
		EventScheduleAddDays(Now, iDay, Day);

		bool bFound = false;

		for (typename T::const_iterator It = vtStart.begin(); It != vtStart.end(); It++)
		{
			if (EventScheduleIsDateMatch(It->Date, Day) == false)
			{
				continue;
			}

			// Hour / Minute -1 (wildcards) expand to every hour / minute of the day
			int iHourFrom = It->Date.bAnyHour ? 0 : (int)((*It).*pHour);
			int iHourTo = It->Date.bAnyHour ? 23 : (int)((*It).*pHour);
			int iMinuteFrom = It->Date.bAnyMinute ? 0 : (int)((*It).*pMinute);
			int iMinuteTo = It->Date.bAnyMinute ? 59 : (int)((*It).*pMinute);

			for (int iH = iHourFrom; iH <= iHourTo; iH++)
			{
				for (int iM = iMinuteFrom; iM <= iMinuteTo; iM++)
				{
					int iStartSec = iH * 60 * 60 + iM * 60 + (It->Date.iSecond > 0 ? It->Date.iSecond : 0);
					int iRemain = iDay * 24 * 60 * 60 + iStartSec - iNowSec;

					if (iRemain <= iMinRemainSec)
					{
						continue;
					}

					if (bFound == false || iRemain < iRemainSec)
					{
						bFound = true;
						iRemainSec = iRemain;
						iHour = iH;
						iMinute = iM;

						if (lpStartDay != NULL)
						{
							*lpStartDay = Day;
						}
					}
				}
			}
		}

		if (bFound == true)
		{
			return true;
		}
	}

	return false;
}

// S22 <EntryLevel> MinLevel / MaxLevel (dump BC 1402F269C, CC 140362D9C, DS 14039952C, IT 1404C170B): "MAX" is
// Common.ini MaxNormalLevel + MaxMasterLevel (g_ConfigRead +0x338 + +0x336). Defaults of as_int: BC / IT 820, DS 920, CC 0
inline int EventReadEntryLevel(pugi::xml_node node, const char * szName, int iDefault)
{
	const char * szValue = node.attribute(szName).as_string("");

	if (strcmp(szValue, "MAX") == 0)
	{
		return g_ConfigRead.data.common.UserMaxLevel + g_ConfigRead.data.common.MLUserMaxLevel;
	}

	return node.attribute(szName).as_int(iDefault);
}

// S22 entry levels are total levels: Level + MasterLevel unless CalcCharacter.ini NotAddMasterLevelToLevel
// (dump CBloodCastle 1402F491F, CChaosCastle, CDevilSquare::SetClose 140399D7F, CIllusionTempleEvent_Renewal::CheckEnterLevel 1404C23BF)
inline int EventGetEntryLevel(OBJECTSTRUCT * lpObj)
{
	if (lpObj->Type == OBJ_USER && lpObj->m_PlayerData != NULL && g_ConfigRead.calc.NotAddMasterLevelToLevel == false)
	{
		return lpObj->Level + lpObj->m_PlayerData->MasterLevel;
	}

	return lpObj->Level;
}

#endif
