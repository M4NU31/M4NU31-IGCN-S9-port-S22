//////////////////////////////////////////////////////////////////////
// BonusEvent.h
#ifndef BONUSEVENT_H
#define BONUSEVENT_H

// dump CBonusEvent::LoadFile 1404C0150 (0x1C bytes: DayOfWeek, StartHour, StartMinute, EndHour, EndMinute, Exp, MLExp, MJExp, Drop)
struct BONUS_EVENT_DATA
{
	WORD wDayOfWeek;	// S22: 1 Sunday .. 7 Saturday, -1 every day
	WORD wStartHour;
	WORD wStartMinute;	// S22
	WORD wEndHour;
	WORD wEndMinute;	// S22
	float AddExp;
	float AddMLExp;
	float AddMJExp;	// S22 MajesticExpMultiplier
	WORD AddDrop;
	WORD AddExcDrop;	// 9.5 only, not read by S22
};

class CBonusEvent
{
public:
	CBonusEvent();
	virtual ~CBonusEvent();

	void LoadFile(char *szFile);

	static void Run(void * lpParam);
	void StopThread();	// local: GS shutdown, before gObj is freed

	float GetAddExp();
	float GetAddMLExp();
	float GetAddMJExp();	// S22 dump 1404C0B00
	WORD GetAddDrop();

private:
	bool m_bEventEnable;
	bool m_bEventNotice;
	std::shared_ptr<BONUS_EVENT_DATA> m_curEvent_ptr;
	std::vector<std::shared_ptr<BONUS_EVENT_DATA>> m_vtEventData;
	CRITICAL_SECTION m_criti;
	HANDLE hThread;
	volatile bool m_bThreadStop;	// set by StopThread, read by Run every second
};

extern CBonusEvent g_BonusEvent;

#endif

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

