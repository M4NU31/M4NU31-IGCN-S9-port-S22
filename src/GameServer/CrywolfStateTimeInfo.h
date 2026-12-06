// CrywolfStateTimeInfo.h: interface for the CCrywolfStateTimeInfo class.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_CRYWOLFSTATETIMEINFO_H__0CB24640_4832_4A12_85E0_88DF55431959__INCLUDED_)
#define AFX_CRYWOLFSTATETIMEINFO_H__0CB24640_4832_4A12_85E0_88DF55431959__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

class CCrywolfStateTimeInfo
{

public:

	CCrywolfStateTimeInfo()
	{
		this->Reset();
	}

	void Reset()
	{
		this->m_bUsed = FALSE;
		this->m_iStateNumber = -1;	
		this->m_iYear = -1;	
		this->m_iMonth = -1;	
		this->m_iDay = -1;	
		this->m_iDayOfWeek = -1;	
		this->m_iHour = -1;	
		this->m_iMinute = -1;	
		this->m_iSecond = -1;	
		this->m_iContinuanceTime = 0;	
		this->m_dwAppliedTickCount = 0;	
	}

	void SetAppliedTime()
	{
		this->m_dwAppliedTickCount = GetTickCount();
	}

	void ResetAppliedTime()
	{
		this->m_dwAppliedTickCount = 0;
	}

	BOOL CheckContinuanceTime()
	{
		if ( (GetTickCount() - this->m_dwAppliedTickCount ) > this->m_iContinuanceTime )
		{
			return FALSE;
		}

		return TRUE;
	}

	// S22 IGC.GameServer_R_dump.exe sub_14038E050 (CCrywolf::CheckStateTimeSync 14038FE40): the start time matches when every set
	// field (-1 = any) is the current one; a set day / hour / minute that differs still matches while now is inside
	// [that time, that time + ContinuanceTime minutes] (a late start after a restart). Port fixes: a month that differs gives no
	// start (the dump raises AtlThrow E_FAIL), and DayOfWeek is compared with tm_wday 0..6 from Sunday as CryWolf.xml documents
	// (the dump compares tm_wday + 1).
	BOOL CheckScheduleTime()
	{
		time_t tNow = time(NULL);
		tm Now;

		localtime_s(&Now, &tNow);

		int iMonth = (this->m_iMonth != -1) ? this->m_iMonth : Now.tm_mon + 1;
		int iDay = (this->m_iDay != -1) ? this->m_iDay : Now.tm_mday;
		int iHour = (this->m_iHour != -1) ? this->m_iHour : Now.tm_hour;

		if (this->m_iMonth != -1 && this->m_iMonth != Now.tm_mon + 1)
		{
			return FALSE;
		}

		if (this->m_iDay != -1 && this->m_iDay != Now.tm_mday)
		{
			if (this->IsInScheduleWindow(tNow, Now.tm_year, iMonth, this->m_iDay, 0, 0) == FALSE)
			{
				return FALSE;
			}
		}

		if (this->m_iDayOfWeek != -1 && this->m_iDayOfWeek != Now.tm_wday)
		{
			return FALSE;
		}

		if (this->m_iHour != -1 && this->m_iHour != Now.tm_hour)
		{
			if (this->IsInScheduleWindow(tNow, Now.tm_year, iMonth, iDay, this->m_iHour, 0) == FALSE)
			{
				return FALSE;
			}
		}

		if (this->m_iMinute == -1 || this->m_iMinute == Now.tm_min)
		{
			return TRUE;
		}

		return this->IsInScheduleWindow(tNow, Now.tm_year, iMonth, iDay, iHour, this->m_iMinute);
	}

	// local integration of sub_14038E050: CTime(year, month, day, hour, minute, 0) <= now <= that + ContinuanceTime * 60
	BOOL IsInScheduleWindow(time_t tNow, int iYear, int iMonth, int iDay, int iHour, int iMinute)
	{
		if (iMonth < 1 || iMonth > 12 || iDay < 1 || iDay > 31 || iHour < 0 || iHour > 23 || iMinute < 0 || iMinute > 59)
		{
			return FALSE;
		}

		tm Start;

		memset(&Start, 0, sizeof(Start));
		Start.tm_year = iYear;
		Start.tm_mon = iMonth - 1;
		Start.tm_mday = iDay;
		Start.tm_hour = iHour;
		Start.tm_min = iMinute;
		Start.tm_isdst = -1;

		time_t tStart = mktime(&Start);

		if (tStart == -1)
		{
			return FALSE;
		}

		return tNow >= tStart && tNow <= tStart + (time_t)this->m_iContinuanceTime * 60;
	}

	int GetLeftTime()
	{
		if ( this->CheckContinuanceTime() )
		{
			int iLeftTime = this->m_iContinuanceTime - (GetTickCount() - this->m_dwAppliedTickCount);

			if ( iLeftTime < 0 )
				iLeftTime = 0;

			return iLeftTime;
		}

		return 0;
	}

public:

	BOOL m_bUsed;	// 0
	int m_iStateNumber;	// 4
	int m_iYear;	// 8
	int m_iMonth;	// C
	int m_iDay;	// 10
	int m_iDayOfWeek;	// 14
	int m_iHour;	// 18
	int m_iMinute;	// 1C
	int m_iSecond;	// 20
	int m_iContinuanceTime;	// 24
	DWORD m_dwAppliedTickCount;	// 28

};

#endif // !defined(AFX_CRYWOLFSTATETIMEINFO_H__0CB24640_4832_4A12_85E0_88DF55431959__INCLUDED_)


//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

