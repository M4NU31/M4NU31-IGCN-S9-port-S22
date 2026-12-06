//////////////////////////////////////////////////////////////////////
// CAntiAFK.h
// S22 Data\AntiAFK.xml (dump CAntiAFK 1412CF320, loader 14030DA50, second timer 14030DE90, map check 14030E130 from
// gObjMoveGate, password command 14030E3A0 = Commands.ini AntiAFKCMD 559): on the maps of the list the player gets a random
// password after ExecuteMin..ExecuteMax seconds and has NoticeMax seconds to type it with the command, else he is moved
// to the KickGate gate.
#ifndef ANTIAFK_H
#define ANTIAFK_H

#pragma once

#define MAX_ANTIAFK_MAP		200	// dump +10..+209
#define MAX_ANTIAFK_NOTICE	6	// dump +304, 32 bytes each

enum ANTIAFK_STATE	// PlayerData +75348
{
	ANTIAFK_STATE_OFF = -1,	// map without the system
	ANTIAFK_STATE_WAIT = 0,	// waiting the check time
	ANTIAFK_STATE_PASSWORD = 1,	// password asked
};

enum ANTIAFK_NOTICE	// <NoticeList> <Notice ID>
{
	ANTIAFK_NOTICE_NOT_ASKED = 0,	// command without a pending check
	ANTIAFK_NOTICE_WRONG_PASSWORD = 1,
	ANTIAFK_NOTICE_PASSWORD_OK = 2,
	ANTIAFK_NOTICE_PASSWORD_1 = 3,	// golden notices with the password (%s)
	ANTIAFK_NOTICE_PASSWORD_2 = 4,
	ANTIAFK_NOTICE_KICK = 5,	// moved to KickGate
};

struct OBJECTSTRUCT;

class CAntiAFK
{
public:
	CAntiAFK();	// dump 14030D870
	virtual ~CAntiAFK();

	void Load(LPSTR szFile);	// dump 14030DA50
	void Run();	// dump 14030DE90, every second (TimerProcQueue)
	void CheckMap(int aIndex);	// dump 14030E130, gObjMoveGate
	void CommandPassword(int aIndex, LPSTR szPassword);	// dump 14030E3A0

private:
	void Init();	// dump 14030D9A0
	bool IsAntiAFKMap(int iMapNumber);	// dump 14030E110
	std::string MakePassword();	// dump 14030E2A0
	void SendPasswordNotice(int aIndex, const std::string & strPassword);	// dump 14030E4D0
	const char * GetNotice(int iNotice);

	bool m_bFileLoad;	// +8
	bool m_bEnable;	// +9
	bool m_bMapEnable[MAX_ANTIAFK_MAP];	// +10
	int m_iExecuteMin;	// +212 seconds
	int m_iExecuteMax;	// +216
	int m_iPasswordLength;	// +220 <Password MaxCharacters>
	std::string m_strAlphaNum;	// +224 <Password AlphaNum>
	int m_iNoticeRepeat;	// +288 seconds between the password notices
	int m_iNoticeMax;	// +292 seconds to type the password
	int m_iKickGate;	// +296 <MapList KickGate>
	std::string m_strNotice[MAX_ANTIAFK_NOTICE];	// +304
};

extern CAntiAFK g_AntiAFK;

#endif
