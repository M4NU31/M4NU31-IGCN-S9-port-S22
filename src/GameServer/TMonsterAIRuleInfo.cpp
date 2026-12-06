// TMonsterAIRuleInfo.cpp: implementation of the TMonsterAIRuleInfo class.
//	GS-N	1.00.18	JPN	0x00562FB0	-	Completed
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "TMonsterAIRuleInfo.h"

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

TMonsterAIRuleInfo::TMonsterAIRuleInfo()
{
	this->Reset();
}

void TMonsterAIRuleInfo::Reset()
{
	this->m_iRuleNumber = -1;
	this->m_iMonsterClass = -1;
	this->m_iMonsterAIUnit = 0;
	this->m_iRuleCondition = -1;
	this->m_iWaitTime = -1;
	this->m_iContinuanceTime = -1;
	this->m_iMonth = -1;
	this->m_iDay = -1;
	this->m_iWeekDay = -1;
	this->m_iHour = -1;
	this->m_iMinute = -1;
	this->m_iAppliedTime = -1;
	this->m_iApplyingTime = -1;
	memset(this->m_szRuleDesc, 0, sizeof(this->m_szRuleDesc));
}


// S22 IGC.GameServer_R_dump.exe sub_1406470D0: condition 1 the specific date, 71 / 72 always false; the applied time is a
// GetTickCount64 (no 49 day wrap of the 32-bit tick)
BOOL TMonsterAIRuleInfo::IsValid()
{
	BOOL bIsValid = FALSE;

	switch ( this->m_iRuleCondition )
	{
		case 1:
			bIsValid = this->CheckConditionSpecificDate();
			break;

		case 71:
			bIsValid = this->CheckConditionCrywolfStart();
			break;

		case 72:
			bIsValid = this->CheckConditionCrywolfEnd();
			break;
	}

	if ( !bIsValid )
	{
		this->m_iAppliedTime = -1;
		this->m_iApplyingTime = -1;

		return FALSE;
	}

	if ( this->m_iAppliedTime == (ULONGLONG)-1 )
	{
		this->m_iAppliedTime = GetTickCount64();	// 140647138
	}

	if ( (this->m_iAppliedTime + (this->m_iWaitTime * 1000)) > GetTickCount64() )	// 140647150
	{
		return FALSE;
	}

	if ( (  this->m_iAppliedTime + this->m_iWaitTime * 1000 + this->m_iContinuanceTime * 1000) < GetTickCount64() )	// 14064717E
	{
		return FALSE;
	}

	return TRUE;
}

// Local helper (integration): CTime(year, month, day, hour, minute, 0) of sub_140647190 through _mktime64 (tm_isdst -1).
// The dump validates year >= 1970, month 1..12, day 1..31, hour 0..23 and minute 0..59 (ATLENSURE) and throws on a
// failure; ours returns -1 so the caller treats the rule as not valid instead of raising an exception.
static __time64_t MonsterAIRuleMakeTime(int iYear, int iMonth, int iDay, int iHour, int iMinute)
{
	if (iYear < 1970 || iMonth < 1 || iMonth > 12 || iDay < 1 || iDay > 31 || iHour < 0 || iHour > 23 || iMinute < 0 || iMinute > 59)
	{
		return -1;
	}

	struct tm tCondition = {0};

	tCondition.tm_year = iYear - 1900;
	tCondition.tm_mon = iMonth - 1;
	tCondition.tm_mday = iDay;
	tCondition.tm_hour = iHour;
	tCondition.tm_min = iMinute;
	tCondition.tm_sec = 0;
	tCondition.tm_isdst = -1;

	return _mktime64(&tCondition);
}

// S22 IGC.GameServer_R_dump.exe sub_140647190 (TMonsterAIRuleInfo::IsValid condition 1): current time by _time64 /
// _localtime64_s; every configured field that differs from the current one builds the condition time from the configured
// fields (current values for the unset ones, lower fields 0) and the rule is valid only while
// condition <= now <= condition + WaitTime + ContinuanceTime seconds. The week day is compared with tm_wday + 1
// (CTime::GetDayOfWeek, 1 = Sunday .. 7 = Saturday).
// Original defects not reproduced: the month branch builds CTime(year, Month, 0, 0, 0, 0), whose day 0 always makes ATL
// throw (E_FAIL) when the month differs; ours uses the first day of that month at 00:00, the start the condition means.
// The former port added two absolute SYSTEMTIME values and compared partially uninitialised SYSTEMTIME structs.
BOOL TMonsterAIRuleInfo::CheckConditionSpecificDate()
{
	__time64_t tCurrentTime = _time64(NULL);
	__int64 iValidRange = this->m_iWaitTime + this->m_iContinuanceTime;

	struct tm tCurrent = {0};

	if (_localtime64_s(&tCurrent, &tCurrentTime) != 0)
	{
		return FALSE;
	}

	int iYear = tCurrent.tm_year + 1900;
	int iMonth = tCurrent.tm_mon + 1;
	int iDay = tCurrent.tm_mday;
	int iDayOfWeek = tCurrent.tm_wday + 1;
	int iHour = tCurrent.tm_hour;
	int iMinute = tCurrent.tm_min;

	__time64_t tConditionTime;

	if (this->m_iMonth != -1)
	{
		if (this->m_iMonth != iMonth)
		{
			tConditionTime = MonsterAIRuleMakeTime(iYear, this->m_iMonth, 1, 0, 0);

			if (tConditionTime == -1 || tCurrentTime < tConditionTime || tCurrentTime > tConditionTime + iValidRange)
			{
				return FALSE;
			}
		}
	}

	if (this->m_iDay != -1)
	{
		if (this->m_iDay != iDay)
		{
			tConditionTime = MonsterAIRuleMakeTime(iYear, (this->m_iMonth == -1) ? iMonth : this->m_iMonth, this->m_iDay, 0, 0);

			if (tConditionTime == -1 || tCurrentTime < tConditionTime || tCurrentTime > tConditionTime + iValidRange)
			{
				return FALSE;
			}
		}
	}

	if (this->m_iWeekDay != -1)
	{
		if (this->m_iWeekDay != iDayOfWeek)
		{
			return FALSE;
		}
	}

	if (this->m_iHour != -1)
	{
		if (this->m_iHour != iHour)
		{
			tConditionTime = MonsterAIRuleMakeTime(iYear, (this->m_iMonth == -1) ? iMonth : this->m_iMonth, (this->m_iDay == -1) ? iDay : this->m_iDay, this->m_iHour, 0);

			if (tConditionTime == -1 || tCurrentTime < tConditionTime || tCurrentTime > tConditionTime + iValidRange)
			{
				return FALSE;
			}
		}
	}

	if (this->m_iMinute != -1)
	{
		if (this->m_iMinute != iMinute)
		{
			tConditionTime = MonsterAIRuleMakeTime(iYear, (this->m_iMonth == -1) ? iMonth : this->m_iMonth, (this->m_iDay == -1) ? iDay : this->m_iDay, (this->m_iHour == -1) ? iHour : this->m_iHour, this->m_iMinute);

			if (tConditionTime == -1 || tCurrentTime < tConditionTime || tCurrentTime > tConditionTime + iValidRange)
			{
				return FALSE;
			}
		}
	}

	return TRUE;
}

BOOL TMonsterAIRuleInfo::CheckConditionCrywolfStart()
{
	return FALSE;
}

BOOL TMonsterAIRuleInfo::CheckConditionCrywolfEnd()
{
	return FALSE;
}

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

