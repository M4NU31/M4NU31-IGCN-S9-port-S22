//////////////////////////////////////////////////////////////////////
// HideAndSeek.h
// S22 Plugins\HideAndSeek.xml (dump CHideAndSeek 141298FD0, 1402E6F80..1402E8060): at the scheduled times an NPC hides
// on a random map / spawn for MaxRounds rounds, with timed hints; the first player to talk to it gets the round bag.
#ifndef HIDEANDSEEK_H
#define HIDEANDSEEK_H

#pragma once

enum HIDEANDSEEK_STATE
{
	HIDEANDSEEK_STATE_NONE = 0,
	HIDEANDSEEK_STATE_IDLE = 1,	// sync the next start
	HIDEANDSEEK_STATE_CLOSED = 2,	// waiting for the start
	HIDEANDSEEK_STATE_PLAYING = 3,
	HIDEANDSEEK_STATE_PLAYEND = 4,	// round over, waiting for the next round / the end
};

struct HIDEANDSEEK_SCHEDULE
{
	int iYear;
	int iMonth;
	int iDay;
	int iDayOfWeek;
	int iHour;
	int iMinute;
	int iSecond;
};

struct HIDEANDSEEK_ROUND
{
	int iTime;	// minutes
	int iItemBagID;
};

struct HIDEANDSEEK_HINT
{
	int iID;
	std::string strText;
	int iDisplayTime;	// minute of the round
};

struct HIDEANDSEEK_SPAWN	// dump 40 bytes
{
	int iStartX;
	int iStartY;
	int iEndX;
	int iEndY;
	int iDir;	// -1 random
	std::map<int, HIDEANDSEEK_HINT> mapHint;
};

struct HIDEANDSEEK_LOCATION	// dump 32 bytes
{
	int iMapNumber;
	int iNpcType;
	std::vector<HIDEANDSEEK_SPAWN> vtSpawn;
};

struct OBJECTSTRUCT;

class CHideAndSeek
{
public:
	CHideAndSeek();
	virtual ~CHideAndSeek();

	void Load(LPSTR szFile);
	void Run();	// dump 1402E7580
	bool NpcTalk(OBJECTSTRUCT * lpNpc, OBJECTSTRUCT * lpObj);	// dump NpcTalk -> 1402E8060
	bool IsEventNpc(int aIndex) const;	// Pure BaseAct query: enabled event and the registered NPC index.
	void ResetNpcIndex() { this->m_iNpcIndex = -1; }	// GameMonsterAllCloseAndReLoad deleted the NPC (dump 1403FE1F0)

private:
	void SetState(int iState);	// dump 1402E7170
	void SetStateIdle();	// dump 1402E71C0
	void SetStateClosed();	// dump 1402E71F0
	void SetStatePlaying();	// dump 1402E7240
	void SetStatePlayEnd();	// dump 1402E7460
	void ProcStateIdle();	// dump 1402E6F80
	void ProcStateClosed();	// dump 1402E75D0
	void ProcStatePlaying();	// dump 1402E7740
	void ProcStatePlayEnd();	// dump 1402E7A30
	bool SelectLocation();	// dump 1402E7AC0
	bool SpawnNpc();	// dump 1402E7D90
	void ClearMonster();	// dump CHideAndSeek::ClearMonster
	bool UpdateRemainTime();
	void SendNoticeAll(LPSTR szMsg);
	void SendNoticeLangAll(int iTextID, ...);	// text iTextID of the languages 0..5 (14064CE80 x6 + 14064CF80)
	char * GetText(int iLangID, int iTextID);

	bool m_bEnable;	// +8
	bool m_bFireWorks;	// +12
	int m_iMaxRounds;	// +16
	int m_iNextRoundTime;	// +20, minutes
	int m_iEndTime;	// +24, minutes
	std::vector<HIDEANDSEEK_SCHEDULE> m_vtSchedule;	// +32
	std::map<int, HIDEANDSEEK_ROUND> m_mapRound;	// +48
	std::vector<HIDEANDSEEK_LOCATION> m_vtLocation;	// +64
	int m_iRound;	// +88
	int m_iMapNumber;	// +92
	int m_iNpcType;	// +96
	int m_iX;	// +100
	int m_iY;	// +104
	int m_iDir;	// +108
	std::map<int, HIDEANDSEEK_HINT> m_mapHint;	// +112
	int m_iHintCount;	// +128
	bool m_bWinner;	// +132
	std::string m_strWinnerName;	// +136
	INT64 m_i64RemainMSec;	// +168
	ULONGLONG m_ui64RoundTick;	// +176
	ULONGLONG m_ui64Tick;	// +184
	int m_iNotifyMinute;
	int m_iNotifyRoundMinute;
	int m_iState;	// +200
	int m_iNpcIndex;	// +204
};

extern CHideAndSeek g_HideAndSeek;

#endif
