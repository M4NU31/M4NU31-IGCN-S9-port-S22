//////////////////////////////////////////////////////////////////////
// MuunInfo.h
// S22 MuunInfo.xml <Muun> (dump CMuunInfo, 400 entries)
#ifndef MUUNINFO_H
#define MUUNINFO_H

#include "MuunOpt.h"

enum MUUN_GRADE
{
	MUUN_GRADE_NORMAL = 0,
	MUUN_GRADE_PREMIUM = 1,
	MUUN_GRADE_TEMPEST = 2,
};

enum MUUN_SET_PERIOD
{
	MUUN_PERIOD_DATE = 1,	// OptionStartDate .. OptionEndDate
	MUUN_PERIOD_DAYS = 2,	// Duration days from the drop
	MUUN_PERIOD_SECONDS = 3,	// Duration seconds from the drop
};

class CMuunInfo
{
public:
	CMuunInfo() { this->Clear(); }

	void Clear()
	{
		this->m_iIndex = -1;
		this->m_iItemNum = -1;
		this->m_iGrade = 0;
		this->m_iMuunType = 0;
		this->m_iMuunRank = 0;
		this->m_iOptIndex = -1;
		this->m_iAddOptIndex = -1;
		this->m_iSetPeriod = 0;
		this->m_iDuration = 0;
		this->m_lAddOptStart = 0;
		this->m_lAddOptEnd = 0;
		this->m_iEvolutionMuunNum = -1;
		this->m_iDelayTime = 0;
	}

	int GetIndex() { return this->m_iIndex; }
	int GetItemNum() { return this->m_iItemNum; }
	int GetGrade() { return this->m_iGrade; }
	int GetMuunType() { return this->m_iMuunType; }
	int GetMuunRank() { return this->m_iMuunRank; }
	int GetOptIndex() { return this->m_iOptIndex; }
	int GetAddOptIndex() { return this->m_iAddOptIndex; }
	int GetSetPeriod() { return this->m_iSetPeriod; }
	int GetDuration() { return this->m_iDuration; }
	time_t GetAddOptStart() { return this->m_lAddOptStart; }
	time_t GetAddOptEnd() { return this->m_lAddOptEnd; }
	int GetEvolutionMuunNum() { return this->m_iEvolutionMuunNum; }
	int GetDelayTime() { return this->m_iDelayTime; }

	int m_iIndex;
	int m_iItemNum;
	int m_iGrade;	// MUUN_GRADE
	int m_iMuunType;
	int m_iMuunRank;
	int m_iOptIndex;	// MuunOption.xml
	int m_iAddOptIndex;	// MuunAddOption.xml
	int m_iSetPeriod;	// MUUN_SET_PERIOD
	int m_iDuration;
	time_t m_lAddOptStart;
	time_t m_lAddOptEnd;
	int m_iEvolutionMuunNum;
	int m_iDelayTime;
};

#endif
