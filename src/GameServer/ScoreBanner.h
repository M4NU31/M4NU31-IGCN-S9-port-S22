//////////////////////////////////////////////////////////////////////
// ScoreBanner.h
// Event score banner of the client, Data\ScoreBanner.xml (dump 1404806C0). On character load the client is told
// whether the banner is used (C1 49:00); the score updates (49:01) belong to the EvoMon event (Type 2).
#ifndef SCOREBANNER_H
#define SCOREBANNER_H

#pragma once

class CScoreBanner
{
public:
	CScoreBanner();
	virtual ~CScoreBanner();

	void Load(LPSTR szFile);
	void GCSendUsingScoreBoard(int aIndex);	// dump 140480830
	void GCSendScoreUpdateValue(int aIndex, INT64 i64Score, int iEventSubType);	// 49:01, dump 1404808A0
	int GetEventType() { return this->m_iEventType; }
	int GetEventSubType() { return this->m_iEventSubType; }

private:
	bool m_bEnable;
	int m_iEventType;	// 0 MuRummy, 2 EvoMon
	int m_iEventSubType;
};

extern CScoreBanner g_ScoreBanner;

#endif
