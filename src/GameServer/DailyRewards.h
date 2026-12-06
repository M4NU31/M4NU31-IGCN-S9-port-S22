//////////////////////////////////////////////////////////////////////
// DailyRewards.h
// S22 Plugins\DailyReward.xml (dump CDailyRewards 14009FCC0..1400A20D0, object 1410A4450): one reward per day of the
// month, a weekly bonus when the 7 days of a week are collected and a monthly bonus for the 4 weeks. State per account
// in the DataServer (E9:00 load, E9:01 save, E9:02 log, IGC_DailyReward); client FA:2E state, FA:2F get, FA:30 open window.
#ifndef DAILYREWARDS_H
#define DAILYREWARDS_H

#pragma once

#include "prodef.h"

#define MAX_DAILY_REWARD_DAY		31
#define MAX_DAILY_REWARD_WEEK		4
#define MAX_DAILY_REWARD_STATE		36	// 31 days, 4 weeks, month (IGC_DailyReward.daily_reward_data)
#define DAILY_REWARD_STATE_WEEK		31
#define DAILY_REWARD_STATE_MONTH	35

enum DAILY_REWARD_STATE
{
	DAILY_REWARD_MISSED = 0,
	DAILY_REWARD_AVAILABLE = 1,
	DAILY_REWARD_LOCKED = 2,	// future day / week not complete
	DAILY_REWARD_COLLECTED = 3,
};

enum DAILY_REWARD_TYPE
{
	DAILY_REWARD_TYPE_DAY = 0,
	DAILY_REWARD_TYPE_WEEK = 1,
	DAILY_REWARD_TYPE_MONTH = 2,
};

struct DAILY_REWARD_DATA	// dump 40 bytes (Number, then the reward at +8)
{
	DAILY_REWARD_DATA() { this->bEnable = false; this->i64Exp = 0; this->iLevelUp = 0; this->iLevelUpPoints = 0; this->iGensContributions = 0; this->iEventBagID = -1; }

	bool bEnable;
	INT64 i64Exp;	// +0
	int iLevelUp;	// +8
	int iLevelUpPoints;	// +12
	int iGensContributions;	// +16
	int iEventBagID;	// +20
};

struct DAILY_REWARD_INFO	// dump PlayerData+85528..85592
{
	void Clear()
	{
		this->bLoad = false;
		memset(this->btState, 0, sizeof(this->btState));
		this->btMonth = 0;
		this->iOnlineHours = 0;
		this->ui64HourTick = 0;
		this->bLevelCheck = false;
		this->btDay = 0;
		this->iDailyHours = 0;
		this->bLock = false;
	}

	bool bLoad;	// +85528
	BYTE btState[MAX_DAILY_REWARD_STATE];	// +85529
	BYTE btMonth;	// +85565, 1..12
	int iOnlineHours;	// +85568
	ULONGLONG ui64HourTick;	// +85576
	bool bLevelCheck;	// +85584, a character of the account reached MinCharacterLevel
	BYTE btDay;	// +85585, 1..31
	int iDailyHours;	// +85588
	bool bLock;	// +85592
};

#pragma pack (1)
struct PMSG_REQ_DAILYREWARD_GET	// C1 FA:2F, dump 1400A11C0
{
	PBMSG_HEAD2 h;
	int iType;	// 4 - DAILY_REWARD_TYPE
	int iNumber;	// 8 - day 1..31, week 0..3
};

struct PMSG_ANS_DAILYREWARD_GET	// C1 FA:2F, dump 1400A17B0
{
	PBMSG_HEAD2 h;
	int iResult;	// 4
	int iValue;	// 8 - condition value of the error, -1
};

struct PMSG_DAILYREWARD_INFO	// C1 FA:2E, dump 1400A1110
{
	PBMSG_HEAD2 h;
	BYTE btMonthActive;	// 4
	BYTE btState[MAX_DAILY_REWARD_STATE];	// 5
};

struct PMSG_DAILYREWARD_OPEN	// C1 FA:30, dump 1400A1810
{
	PBMSG_HEAD2 h;
};

struct SDHP_REQ_DAILYREWARD_LOAD	// C1 E9:00 to the DataServer (DS dump 14002C660)
{
	PBMSG_HEAD2 h;
	int aIndex;	// 4
	char AccountID[MAX_ACCOUNT_LEN + 1];	// 8
	BYTE btPad;
	int iMinCharacterLevel;	// 14 - IGC_DailyRewardCheckCharLevel
};

struct SDHP_ANS_DAILYREWARD_LOAD	// C1 E9:00 from the DataServer
{
	PBMSG_HEAD2 h;
	int aIndex;	// 4
	char AccountID[MAX_ACCOUNT_LEN + 1];	// 8
	BYTE btState[MAX_DAILY_REWARD_STATE];	// 13
	BYTE btMonth;	// 37
	int iOnlineHours;	// 38
	BYTE btLevelCheck;	// 3C
	BYTE btDay;	// 3D
	BYTE btPad[2];
	int iDailyHours;	// 40
};

struct SDHP_REQ_DAILYREWARD_SAVE	// C1 E9:01 to the DataServer (DS dump 14002C880)
{
	PBMSG_HEAD2 h;
	char AccountID[MAX_ACCOUNT_LEN + 1];	// 4
	BYTE btState[MAX_DAILY_REWARD_STATE];	// F
	BYTE btMonth;	// 33
	int iOnlineHours;	// 34
	BYTE btDay;	// 38
	BYTE btPad[3];
	int iDailyHours;	// 3C
};

struct SDHP_REQ_DAILYREWARD_LOG	// C1 E9:02 to the DataServer (DS dump 14002C980, IGC_DailyRewardLog)
{
	PBMSG_HEAD2 h;
	char AccountID[MAX_ACCOUNT_LEN + 1];	// 4
	char Name[MAX_ACCOUNT_LEN + 1];	// F
	char Ip[20];	// 1A
	BYTE btType;	// 2E
	BYTE btNumber;	// 2F
};
#pragma pack ()

static_assert(sizeof(PMSG_REQ_DAILYREWARD_GET) == 12, "PMSG_REQ_DAILYREWARD_GET must be 12 bytes");
static_assert(sizeof(PMSG_ANS_DAILYREWARD_GET) == 12, "PMSG_ANS_DAILYREWARD_GET must be 12 bytes");
static_assert(sizeof(PMSG_DAILYREWARD_INFO) == 41, "PMSG_DAILYREWARD_INFO must be 41 bytes");
static_assert(sizeof(PMSG_DAILYREWARD_OPEN) == 4, "PMSG_DAILYREWARD_OPEN must be 4 bytes");
static_assert(sizeof(SDHP_REQ_DAILYREWARD_LOAD) == 24, "SDHP_REQ_DAILYREWARD_LOAD must be 24 bytes");
static_assert(sizeof(SDHP_ANS_DAILYREWARD_LOAD) == 68, "SDHP_ANS_DAILYREWARD_LOAD must be 68 bytes");
static_assert(sizeof(SDHP_REQ_DAILYREWARD_SAVE) == 64, "SDHP_REQ_DAILYREWARD_SAVE must be 64 bytes");
static_assert(sizeof(SDHP_REQ_DAILYREWARD_LOG) == 48, "SDHP_REQ_DAILYREWARD_LOG must be 48 bytes");

struct OBJECTSTRUCT;

class CDailyRewards
{
public:
	CDailyRewards();
	virtual ~CDailyRewards();

	void Load(LPSTR szFile);
	bool IsEnable() { return this->m_bEnable; }
	int GetMinCharacterLevel() { return this->m_iMinCharacterLevel; }	// dump gObjLevelUp 140668B40 / MasterLevelUp 140528196

	void Run();	// dump 1400A0850, TimerProcQueue timer 1004: the online hours
	void DayChange();	// dump 1400A0970, TimerProcQueue timer 1003 on the log date change
	void GDReqLoad(int aIndex);	// dump 1400A0A90
	void DGAnsLoad(SDHP_ANS_DAILYREWARD_LOAD * lpMsg);	// dump 1400A0BB0
	void CGReqGet(PMSG_REQ_DAILYREWARD_GET * lpMsg, int aIndex);	// dump 1400A11C0

	void GDReqSave(OBJECTSTRUCT * lpObj);	// dump 1400A0E60
private:
	bool IsMonthActive();	// dump 1400A1850
	int GetToday(int * lpMonth);
	void UpdateState(OBJECTSTRUCT * lpObj);	// dump 1400A18F0
	bool HasAvailableReward(OBJECTSTRUCT * lpObj);	// dump 1400A1C30
	bool CanOpenWindow(OBJECTSTRUCT * lpObj);	// dump 1400A1FD0
	DAILY_REWARD_DATA * GetReward(int iType, int iNumber);	// dump 1400A2050 / 1400A2090 / 1400A20D0
	void GiveReward(OBJECTSTRUCT * lpObj, DAILY_REWARD_DATA * lpReward);	// dump 1400A1C90
	void GDReqLog(OBJECTSTRUCT * lpObj, BYTE btType, BYTE btNumber);	// dump 1400A0FE0
	void GCSendInfo(int aIndex);	// dump 1400A1110
	void GCSendResult(int aIndex, int iResult, int iValue);	// dump 1400A17B0
	void GCSendOpenWindow(int aIndex);	// dump 1400A1810
	bool CheckInterface(OBJECTSTRUCT * lpObj);

	bool m_bEnable;	// 1410A4458
	bool m_bActiveMonth[12];	// 1410A4459
	int m_iMinCharacterLevel;	// 1410A4468
	int m_iMinVipLevel;	// 1410A446C
	int m_iMinOnlineHours;	// 1410A4470
	int m_iMinDailyHours;	// 1410A4474
	bool m_bOpenRewardWindowOnGameJoin;	// 1410A4478
	DAILY_REWARD_DATA m_DayReward[MAX_DAILY_REWARD_DAY];	// 1410A4480
	DAILY_REWARD_DATA m_WeekReward[MAX_DAILY_REWARD_WEEK];	// 1410A4958
	DAILY_REWARD_DATA m_MonthReward;	// 1410A49F8
};

extern CDailyRewards g_DailyRewards;

#endif
