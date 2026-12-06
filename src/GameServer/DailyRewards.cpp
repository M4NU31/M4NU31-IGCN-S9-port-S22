//////////////////////////////////////////////////////////////////////
// DailyRewards.cpp
#include "stdafx.h"
#include "PersonalStore.h"
#include "GremoryCase.h"
#include "DailyRewards.h"
#include "user.h"
#include "protocol.h"
#include "DSProtocol.h"
#include "TLog.h"
#include "configread.h"
#include "GameMain.h"
#include "winutil.h"
#include "giocp.h"
#include "Lang.h"
#include "BagManager.h"
#include "GensSystem.h"
#include "BuffEffectSlot.h"
#include "MasterLevelSkillTreeSystem.h"
#include "NewPVP.h"

CDailyRewards g_DailyRewards;

#define DAILY_REWARD_RESULT_OK				0
#define DAILY_REWARD_RESULT_INVALID			-1
#define DAILY_REWARD_RESULT_NOT_AVAILABLE	-2
#define DAILY_REWARD_RESULT_NO_REWARD		-3
#define DAILY_REWARD_RESULT_MONTH			-4	// month not active
#define DAILY_REWARD_RESULT_LEVEL			-5	// MinCharacterLevel, value = level
#define DAILY_REWARD_RESULT_VIP				-6	// MinVipLevel
#define DAILY_REWARD_RESULT_NOT_COMPLETE	-7	// week / month not fully collected
#define DAILY_REWARD_RESULT_WRONG_DAY		-8
#define DAILY_REWARD_RESULT_HOURS			-9	// MinDailyHours / MinOnlineHours, value = MinOnlineHours

// dump 1400A03F0..1400A04D0 (day), 1400A057C..1400A066F (week), 1400A06B2..1400A079A (month): every key defaults to 0; the dump
// also reads InfoID (+32 of the 40 byte entry), which no server code reads (client side info), so it is not kept
static void DailyRewardRead(pugi::xml_node node, DAILY_REWARD_DATA * lpData)
{
	lpData->bEnable = true;
	lpData->i64Exp = node.attribute("Exp").as_llong(0);
	lpData->iLevelUp = node.attribute("LevelUp").as_int(0);
	lpData->iLevelUpPoints = node.attribute("LevelUpPoints").as_int(0);
	lpData->iGensContributions = node.attribute("GensContributions").as_int(0);
	lpData->iEventBagID = node.attribute("EventBagID").as_int(0);
}

CDailyRewards::CDailyRewards()
{
	this->m_bEnable = false;
}

CDailyRewards::~CDailyRewards()
{
}

// dump 14009FD80 (virtualized head, emulated on test files): sub_14009FD60 clears only Enable and the active months, the reward
// tables keep the values of a previous load; an invalid Day / Week Number shows a MsgBox with Number - 1 and ends the load
// there (no weeks / month after it, no load OK log)
void CDailyRewards::Load(LPSTR szFile)
{
	this->m_bEnable = false;
	memset(this->m_bActiveMonth, 0, sizeof(this->m_bActiveMonth));

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("[DailyRewards] Error loading %s file (%s)", szFile, res.description());
		return;
	}

	pugi::xml_node main = file.child("DailyRewards");

	// dump emulation: Enable 0, MinCharacterLevel 0, MinVipLevel -1, MinOnlineHours 0, MinDailyHours 0,
	// OpenRewardWindowOnGameJoin 1, ActiveMonths "0;0;0;0;0;0;0;0;0;0;0;0" (boost tokenizer + std::stoi 1400A0272..1400A02DA)
	this->m_bEnable = main.attribute("Enable").as_bool(false);
	this->m_iMinCharacterLevel = main.attribute("MinCharacterLevel").as_int(0);
	this->m_iMinVipLevel = main.attribute("MinVipLevel").as_int(-1);
	this->m_iMinOnlineHours = main.attribute("MinOnlineHours").as_int(0);
	this->m_iMinDailyHours = main.attribute("MinDailyHours").as_int(0);
	this->m_bOpenRewardWindowOnGameJoin = main.attribute("OpenRewardWindowOnGameJoin").as_bool(true);

	char szMonths[64];
	strncpy_s(szMonths, main.attribute("ActiveMonths").as_string("0;0;0;0;0;0;0;0;0;0;0;0"), _TRUNCATE);

	char * lpContext = NULL;
	char * lpToken = strtok_s(szMonths, ";", &lpContext);

	for (int i = 0; lpToken != NULL && i < 12; i++)
	{
		this->m_bActiveMonth[i] = atoi(lpToken) != 0;
		lpToken = strtok_s(NULL, ";", &lpContext);
	}

	// dump 1400A03D4 / 1400A07C9: (unsigned)(Number - 1) > 30 shows the MsgBox and ends the load
	for (pugi::xml_node day = main.child("DailyReward").child("Day"); day; day = day.next_sibling())
	{
		int iNumber = day.attribute("Number").as_int(0);

		if ((unsigned int)(iNumber - 1) > MAX_DAILY_REWARD_DAY - 1)
		{
			g_Log.MsgBox("[DailyRewards] Invalid Day Number (%d)", iNumber - 1);
			return;
		}

		DailyRewardRead(day, &this->m_DayReward[iNumber - 1]);
	}

	// dump 1400A0560 / 1400A07DE: (unsigned)(Number - 1) > 3 shows the MsgBox and ends the load
	for (pugi::xml_node week = main.child("WeeklyBonus").child("Week"); week; week = week.next_sibling())
	{
		int iNumber = week.attribute("Number").as_int(0);

		if ((unsigned int)(iNumber - 1) > MAX_DAILY_REWARD_WEEK - 1)
		{
			g_Log.MsgBox("[DailyRewards] Invalid Week Number (%d)", iNumber - 1);
			return;
		}

		DailyRewardRead(week, &this->m_WeekReward[iNumber - 1]);
	}

	// dump 1400A06B2: the MonthlyBonus keys are read even when the node is missing (all 0)
	DailyRewardRead(main.child("MonthlyBonus"), &this->m_MonthReward);

	g_Log.Add("[DailyRewards] %s file load OK", szFile);	// dump 1400A07B4
}

// day of the month 1..31 (and month 1..12)
int CDailyRewards::GetToday(int * lpMonth)
{
	time_t tNow = time(NULL);
	tm tmNow;

	if (localtime_s(&tmNow, &tNow) != 0)
	{
		if (lpMonth != NULL)
		{
			*lpMonth = 0;
		}

		return 0;
	}

	if (lpMonth != NULL)
	{
		*lpMonth = tmNow.tm_mon + 1;
	}

	return tmNow.tm_mday;
}

bool CDailyRewards::IsMonthActive()
{
	int iMonth = 0;
	this->GetToday(&iMonth);

	return iMonth >= 1 && iMonth <= 12 && this->m_bActiveMonth[iMonth - 1] == true;
}

// dump 1400A2050 / 1400A2090 / 1400A20D0: the day / week entry whose stored Number / week index matches, the month entry always. An
// unset slot holds 0, so a day needs its Day node, week 0 always matches (its slot or an unset one, an empty reward) and the month
// always has its (maybe empty) reward
DAILY_REWARD_DATA * CDailyRewards::GetReward(int iType, int iNumber)
{
	if (iType == DAILY_REWARD_TYPE_DAY && iNumber >= 1 && iNumber <= MAX_DAILY_REWARD_DAY)
	{
		return (this->m_DayReward[iNumber - 1].bEnable == true) ? &this->m_DayReward[iNumber - 1] : NULL;
	}

	if (iType == DAILY_REWARD_TYPE_WEEK && iNumber >= 0 && iNumber < MAX_DAILY_REWARD_WEEK)
	{
		return (iNumber == 0 || this->m_WeekReward[iNumber].bEnable == true) ? &this->m_WeekReward[iNumber] : NULL;
	}

	if (iType == DAILY_REWARD_TYPE_MONTH)
	{
		return &this->m_MonthReward;
	}

	return NULL;
}

// dump 1400A18F0: today available, earlier days missed, later days locked; weeks / month available when collected
void CDailyRewards::UpdateState(OBJECTSTRUCT * lpObj)
{
	DAILY_REWARD_INFO * lpInfo = &lpObj->m_PlayerData->m_DailyReward;

	if (lpInfo->bLoad == false)
	{
		return;
	}

	int iMonth = 0;
	int iDay = this->GetToday(&iMonth);

	if (iDay < 1)
	{
		return;
	}

	if (lpInfo->btMonth != iMonth)
	{
		memset(lpInfo->btState, 0, sizeof(lpInfo->btState));
		lpInfo->btMonth = iMonth;
	}

	int iToday = iDay - 1;

	if ((lpInfo->btState[iToday] & 0xFD) == 0)
	{
		lpInfo->btState[iToday] = DAILY_REWARD_AVAILABLE;
	}

	for (int i = 0; i < iToday; i++)
	{
		if (lpInfo->btState[i] == DAILY_REWARD_AVAILABLE || lpInfo->btState[i] == DAILY_REWARD_LOCKED)
		{
			lpInfo->btState[i] = DAILY_REWARD_MISSED;
		}
	}

	for (int i = iDay; i < MAX_DAILY_REWARD_DAY; i++)
	{
		lpInfo->btState[i] = DAILY_REWARD_LOCKED;
	}

	for (int w = 0; w < MAX_DAILY_REWARD_WEEK; w++)
	{
		BYTE & btWeek = lpInfo->btState[DAILY_REWARD_STATE_WEEK + w];

		if ((btWeek & 0xFD) != 0)
		{
			continue;
		}

		bool bComplete = true;

		for (int i = w * 7; i < (w + 1) * 7; i++)
		{
			if (lpInfo->btState[i] != DAILY_REWARD_COLLECTED)
			{
				bComplete = false;
				break;
			}
		}

		if (bComplete == true)
		{
			btWeek = DAILY_REWARD_AVAILABLE;
		}
		else
		{
			btWeek = (iToday > (w + 1) * 7) ? DAILY_REWARD_MISSED : DAILY_REWARD_LOCKED;
		}
	}

	BYTE & btMonthState = lpInfo->btState[DAILY_REWARD_STATE_MONTH];

	if ((btMonthState & 0xFD) == 0)
	{
		bool bComplete = true;

		for (int w = 0; w < MAX_DAILY_REWARD_WEEK; w++)
		{
			if (lpInfo->btState[DAILY_REWARD_STATE_WEEK + w] != DAILY_REWARD_COLLECTED)
			{
				bComplete = false;
				break;
			}
		}

		btMonthState = (bComplete == true) ? DAILY_REWARD_AVAILABLE : DAILY_REWARD_LOCKED;
	}
}

// dump 1400A1C30
bool CDailyRewards::HasAvailableReward(OBJECTSTRUCT * lpObj)
{
	DAILY_REWARD_INFO * lpInfo = &lpObj->m_PlayerData->m_DailyReward;

	if (lpInfo->bLoad == false)
	{
		return false;
	}

	for (int i = 0; i < MAX_DAILY_REWARD_STATE; i++)
	{
		if (lpInfo->btState[i] == DAILY_REWARD_AVAILABLE)
		{
			return true;
		}
	}

	return false;
}

// dump 1400A1FD0
bool CDailyRewards::CanOpenWindow(OBJECTSTRUCT * lpObj)
{
	DAILY_REWARD_INFO * lpInfo = &lpObj->m_PlayerData->m_DailyReward;

	return this->IsMonthActive() == true && this->HasAvailableReward(lpObj) == true &&
		lpObj->Level + lpObj->m_PlayerData->MasterLevel >= this->m_iMinCharacterLevel &&
		lpObj->m_PlayerData->VipType >= this->m_iMinVipLevel &&
		lpInfo->iOnlineHours >= this->m_iMinOnlineHours && lpInfo->iDailyHours >= this->m_iMinDailyHours;
}

// dump 1400A0850 (TimerProcQueue timer 1004): an hour of play (not offline levelling) adds to the online and daily hours
void CDailyRewards::Run()
{
	if (this->m_bEnable == false || g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE)
	{
		return;
	}

	for (int n = g_ConfigRead.server.GetObjectStartUserIndex(); n < g_ConfigRead.server.GetObjectMax(); n++)
	{
		LPOBJ lpObj = &gObj[n];

		if (lpObj->Connected < PLAYER_PLAYING || lpObj->Type != OBJ_USER || lpObj->m_PlayerData->m_DailyReward.bLoad == false)
		{
			continue;
		}

		DAILY_REWARD_INFO * lpInfo = &lpObj->m_PlayerData->m_DailyReward;

		if (lpObj->m_bOff == false && GetTickCount64() - lpInfo->ui64HourTick >= 3600000)
		{
			lpInfo->ui64HourTick = GetTickCount64();

			if (lpInfo->iOnlineHours < 2000000000)
			{
				lpInfo->iOnlineHours++;
			}

			lpInfo->iDailyHours++;
			this->GDReqSave(lpObj);
		}
	}
}

// dump 1400A0970 (TimerProcQueue timer 1003, on the log date change, 140539573): the day of the month (0 when localtime_s fails)
// and no daily hours for every playing user with its info loaded, then the state and the info packet
void CDailyRewards::DayChange()
{
	if (this->m_bEnable == false || g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE)
	{
		return;
	}

	for (int n = g_ConfigRead.server.GetObjectStartUserIndex(); n < g_ConfigRead.server.GetObjectMax(); n++)
	{
		LPOBJ lpObj = &gObj[n];

		if (lpObj->Connected < PLAYER_PLAYING || lpObj->Type != OBJ_USER || lpObj->m_PlayerData->m_DailyReward.bLoad == false)
		{
			continue;
		}

		DAILY_REWARD_INFO * lpInfo = &lpObj->m_PlayerData->m_DailyReward;

		lpInfo->btDay = this->GetToday(NULL);
		lpInfo->iDailyHours = 0;
		this->UpdateState(lpObj);	// dump 1400A18F0
		this->GCSendInfo(n);	// dump 1400A1110
	}
}

void CDailyRewards::GDReqLoad(int aIndex)
{
	if (this->m_bEnable == false || g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE || ObjectMaxRange(aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER || lpObj->m_PlayerData->m_DailyReward.bLoad == true)
	{
		return;
	}

	SDHP_REQ_DAILYREWARD_LOAD pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xE9, 0x00, sizeof(pMsg));
	pMsg.aIndex = aIndex;
	memcpy(pMsg.AccountID, lpObj->AccountID, MAX_ACCOUNT_LEN);
	pMsg.iMinCharacterLevel = this->m_iMinCharacterLevel;

	wsDataCli.DataSend((char *)&pMsg, sizeof(pMsg));
	g_Log.Add("[DailyReward][%s][%s] Request to Load DailyReward Info", lpObj->AccountID, lpObj->Name);
}

void CDailyRewards::DGAnsLoad(SDHP_ANS_DAILYREWARD_LOAD * lpMsg)
{
	if (this->m_bEnable == false || g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE || ObjectMaxRange(lpMsg->aIndex) == false)
	{
		return;
	}

	int aIndex = lpMsg->aIndex;
	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER || lpObj->m_PlayerData->m_DailyReward.bLoad == true || strncmp(lpObj->AccountID, lpMsg->AccountID, MAX_ACCOUNT_LEN) != 0)
	{
		return;
	}

	DAILY_REWARD_INFO * lpInfo = &lpObj->m_PlayerData->m_DailyReward;
	int iMonth = 0;
	int iDay = this->GetToday(&iMonth);

	lpInfo->Clear();
	lpInfo->btMonth = lpMsg->btMonth;
	lpInfo->iOnlineHours = lpMsg->iOnlineHours;
	lpInfo->btDay = lpMsg->btDay;
	lpInfo->iDailyHours = lpMsg->iDailyHours;

	if (lpInfo->btDay != iDay)	// a new day since the last save
	{
		lpInfo->btDay = iDay;
		lpInfo->iDailyHours = 0;
	}

	lpInfo->ui64HourTick = GetTickCount64();

	if (lpInfo->btMonth == iMonth)
	{
		memcpy(lpInfo->btState, lpMsg->btState, sizeof(lpInfo->btState));
	}

	lpInfo->bLevelCheck = lpMsg->btLevelCheck != 0;

	if (lpInfo->bLevelCheck == false && lpObj->Level + lpObj->m_PlayerData->MasterLevel >= this->m_iMinCharacterLevel)
	{
		lpInfo->bLevelCheck = true;
	}

	lpInfo->bLoad = true;

	this->UpdateState(lpObj);
	this->GCSendInfo(aIndex);
	g_Log.Add("[DailyReward][%s][%s] Load DailyReward Info OK", lpObj->AccountID, lpObj->Name);

	if (this->m_bOpenRewardWindowOnGameJoin == true && this->CanOpenWindow(lpObj) == true)
	{
		this->GCSendOpenWindow(aIndex);
	}
}

void CDailyRewards::GDReqSave(OBJECTSTRUCT * lpObj)
{
	DAILY_REWARD_INFO * lpInfo = &lpObj->m_PlayerData->m_DailyReward;

	if (this->m_bEnable == false || lpInfo->bLoad == false)
	{
		return;
	}

	SDHP_REQ_DAILYREWARD_SAVE pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xE9, 0x01, sizeof(pMsg));
	memcpy(pMsg.AccountID, lpObj->AccountID, MAX_ACCOUNT_LEN);
	memcpy(pMsg.btState, lpInfo->btState, sizeof(pMsg.btState));
	pMsg.btMonth = lpInfo->btMonth;
	pMsg.iOnlineHours = lpInfo->iOnlineHours;
	pMsg.btDay = lpInfo->btDay;
	pMsg.iDailyHours = lpInfo->iDailyHours;

	wsDataCli.DataSend((char *)&pMsg, sizeof(pMsg));
	g_Log.Add("[DailyReward][%s][%s] Request to Save DailyReward Info", lpObj->AccountID, lpObj->Name);
}

void CDailyRewards::GDReqLog(OBJECTSTRUCT * lpObj, BYTE btType, BYTE btNumber)
{
	SDHP_REQ_DAILYREWARD_LOG pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xE9, 0x02, sizeof(pMsg));
	memcpy(pMsg.AccountID, lpObj->AccountID, MAX_ACCOUNT_LEN);
	memcpy(pMsg.Name, lpObj->Name, MAX_ACCOUNT_LEN);
	strncpy_s(pMsg.Ip, lpObj->m_PlayerData->Ip_addr, _TRUNCATE);
	pMsg.btType = btType;
	pMsg.btNumber = btNumber;

	wsDataCli.DataSend((char *)&pMsg, sizeof(pMsg));
}

void CDailyRewards::GCSendInfo(int aIndex)
{
	PMSG_DAILYREWARD_INFO pMsg;

	PHeadSubSetB((LPBYTE)&pMsg, 0xFA, 0x2E, sizeof(pMsg));
	pMsg.btMonthActive = this->IsMonthActive();
	memcpy(pMsg.btState, gObj[aIndex].m_PlayerData->m_DailyReward.btState, sizeof(pMsg.btState));

	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

void CDailyRewards::GCSendResult(int aIndex, int iResult, int iValue)
{
	PMSG_ANS_DAILYREWARD_GET pMsg;

	PHeadSubSetB((LPBYTE)&pMsg, 0xFA, 0x2F, sizeof(pMsg));
	pMsg.iResult = iResult;
	pMsg.iValue = iValue;

	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

void CDailyRewards::GCSendOpenWindow(int aIndex)
{
	PMSG_DAILYREWARD_OPEN pMsg;

	PHeadSubSetB((LPBYTE)&pMsg, 0xFA, 0x30, sizeof(pMsg));
	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// dump 1400A11C0: the account lock, open interfaces and pending transactions block the reward
// busy-interface chain of CGReqDailyRewardGet (dump 1400A11C0, chain 1400A1210..1400A13E0)
bool CDailyRewards::CheckInterface(OBJECTSTRUCT * lpObj)
{
	if (lpObj->m_PlayerData->m_bSecurityCheck == false || lpObj->m_PlayerData->m_bItemLockCheck == false)	// PD+248 / PD+256
	{
		GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID,521), lpObj->m_Index, 1);
		return false;
	}

	if (lpObj->m_bMapSvrMoveReq == true)	// obj+3265
	{
		g_Log.Add("[CGReqDailyRewardGet] MapServerMove User. Can't RewardGet. return!! [%s], IP [%s]", lpObj->AccountID, lpObj->m_PlayerData->Ip_addr);
		return false;
	}

	if (lpObj->m_bMapSvrMoveQuit == true)	// obj+3264
	{
		g_Log.Add("[CGReqDailyRewardGet] m_bMapSvrMoveQuit is true . Can't RewardGet. return!! [%s], IP [%s]", lpObj->AccountID, lpObj->m_PlayerData->Ip_addr);
		return false;
	}

	if (lpObj->CloseType >= 0 || lpObj->m_PlayerData->m_bPStoreOpen == true)	// obj+11 / PD+0x12688
	{
		return false;
	}

	if (g_GremoryCase.IsWaitingItemReward(lpObj) == true)	// 14043A1D0
	{
		g_Log.Add("[GremoryCase][DebugLog][%s][%s] Waiting Item Reward(CGReqDailyRewardGet)", lpObj->AccountID, lpObj->Name);
		GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID,561), lpObj->m_Index, 1);
		return false;
	}

	if (g_PersonalStore.IsTransaction(lpObj) == true)	// 14046DA90
	{
		g_Log.Add("[PersonalStore][DebugLog][%s][%s] Waiting DB Transaction(CGReqDailyRewardGet)", lpObj->AccountID, lpObj->Name);
		GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID,864), lpObj->m_Index, 1);
		return false;
	}

	if (lpObj->m_PlayerData->m_JoinUnityBattle == 1 && g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE)	// dump 1400A1369, PD+0xD24C
	{
		GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID,618), lpObj->m_Index, 1);
		return false;
	}

	if (lpObj->m_IfState.use == 1 || lpObj->m_PlayerData->m_bIsMining == true)	// PD+0xD204
	{
		return false;
	}

	if (ObjectMaxRange(lpObj->m_iDuelUser) == true || ObjectMaxRange(lpObj->m_iDuelUserReserved) == true ||
		ObjectMaxRange(lpObj->m_iDuelUserRequested) == true || g_NewPVP.IsObserver(*lpObj) != FALSE)	// obj+0xC40 / +0xC38 / +0xC3C, 14055B2B0
	{
		return false;
	}

	if (gObjFixInventoryPointer(lpObj->m_Index) == false)
	{
		g_Log.Add("[Fix Inv.Ptr] False Location - %s, %d", __FILE__, __LINE__);
	}

	if (lpObj->pTransaction == 1)
	{
		g_Log.Add("[%s][%s] CGReqDailyRewardGet() Failed : Transaction == 1, IF_TYPE : %d", lpObj->AccountID, lpObj->Name, lpObj->m_IfState.type);
		return false;
	}

	return true;
}

// S22 IGC.GameServer_R_dump.exe sub_1400A11C0 (CGReqDailyRewardGet, FA:2F): checks (CheckInterface), lock, claim, save, log, reward
void CDailyRewards::CGReqGet(PMSG_REQ_DAILYREWARD_GET * lpMsg, int aIndex)
{
	if (this->m_bEnable == false || ObjectMaxRange(aIndex) == false || GSProtocol.PacketCheckTime(aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER || lpObj->Connected != PLAYER_PLAYING || this->CheckInterface(lpObj) == false)
	{
		return;
	}

	DAILY_REWARD_INFO * lpInfo = &lpObj->m_PlayerData->m_DailyReward;

	if (lpInfo->bLoad == false)
	{
		return;
	}

	if (this->IsMonthActive() == false)
	{
		this->GCSendResult(aIndex, DAILY_REWARD_RESULT_MONTH, -1);
		return;
	}

	if (lpObj->m_PlayerData->VipType < this->m_iMinVipLevel)
	{
		this->GCSendResult(aIndex, DAILY_REWARD_RESULT_VIP, -1);
		return;
	}

	if (lpInfo->iDailyHours < this->m_iMinDailyHours || lpInfo->iOnlineHours < this->m_iMinOnlineHours)
	{
		this->GCSendResult(aIndex, DAILY_REWARD_RESULT_HOURS, this->m_iMinOnlineHours);
		return;
	}

	if (lpInfo->bLevelCheck == false)
	{
		this->GCSendResult(aIndex, DAILY_REWARD_RESULT_LEVEL, this->m_iMinCharacterLevel);
		return;
	}

	if (lpInfo->bLock == true)
	{
		return;
	}

	lpInfo->bLock = true;

	int iDay = this->GetToday(NULL);
	int iStatePos = -1;
	int iResult = DAILY_REWARD_RESULT_OK;
	DAILY_REWARD_DATA * lpReward = NULL;

	switch (lpMsg->iType)
	{
		case DAILY_REWARD_TYPE_DAY:
			if (lpMsg->iNumber < 1 || lpMsg->iNumber > MAX_DAILY_REWARD_DAY)
			{
				iResult = DAILY_REWARD_RESULT_INVALID;
			}
			else if (lpMsg->iNumber != iDay)
			{
				iResult = DAILY_REWARD_RESULT_WRONG_DAY;
			}
			else
			{
				iStatePos = lpMsg->iNumber - 1;
			}
			break;
		case DAILY_REWARD_TYPE_WEEK:
			if (lpMsg->iNumber < 0 || lpMsg->iNumber >= MAX_DAILY_REWARD_WEEK)
			{
				iResult = DAILY_REWARD_RESULT_INVALID;
			}
			else if (lpMsg->iNumber + 1 != iDay / 7)	// dump: claimed in the week after its 7 days
			{
				iResult = DAILY_REWARD_RESULT_WRONG_DAY;
			}
			else
			{
				iStatePos = DAILY_REWARD_STATE_WEEK + lpMsg->iNumber;

				for (int i = lpMsg->iNumber * 7; i < (lpMsg->iNumber + 1) * 7; i++)
				{
					if (lpInfo->btState[i] != DAILY_REWARD_COLLECTED)
					{
						iResult = DAILY_REWARD_RESULT_NOT_COMPLETE;
						break;
					}
				}
			}
			break;
		case DAILY_REWARD_TYPE_MONTH:
			iStatePos = DAILY_REWARD_STATE_MONTH;

			for (int w = 0; w < MAX_DAILY_REWARD_WEEK; w++)
			{
				if (lpInfo->btState[DAILY_REWARD_STATE_WEEK + w] != DAILY_REWARD_COLLECTED)
				{
					iResult = DAILY_REWARD_RESULT_NOT_COMPLETE;
					break;
				}
			}
			break;
		default:
			iResult = DAILY_REWARD_RESULT_INVALID;
			break;
	}

	if (iResult == DAILY_REWARD_RESULT_OK && lpInfo->btState[iStatePos] != DAILY_REWARD_AVAILABLE)
	{
		iResult = DAILY_REWARD_RESULT_NOT_AVAILABLE;
	}

	if (iResult == DAILY_REWARD_RESULT_OK)
	{
		lpReward = this->GetReward(lpMsg->iType, lpMsg->iNumber);

		if (lpReward == NULL)
		{
			iResult = DAILY_REWARD_RESULT_NO_REWARD;
		}
	}

	if (iResult != DAILY_REWARD_RESULT_OK)
	{
		lpInfo->bLock = false;
		this->GCSendResult(aIndex, iResult, -1);
		return;
	}

	lpInfo->btState[iStatePos] = DAILY_REWARD_COLLECTED;
	lpInfo->bLock = false;

	this->UpdateState(lpObj);
	this->GCSendInfo(aIndex);
	this->GDReqSave(lpObj);
	this->GDReqLog(lpObj, lpMsg->iType, lpMsg->iNumber);
	this->GiveReward(lpObj, lpReward);
	this->GCSendResult(aIndex, DAILY_REWARD_RESULT_OK, -1);
}

// dump 1400A1C90
void CDailyRewards::GiveReward(OBJECTSTRUCT * lpObj, DAILY_REWARD_DATA * lpReward)
{
	int aIndex = lpObj->m_Index;

	if (lpReward->iLevelUp > 0)
	{
		// dump 1400A1D0D..1400A1D3A: the levels go through gObjMasterExpPotionLevelUp 1406A45F0 (master level users) or
		// gObjExpPotionLevelUp 1406A3FE0, both with no experience. The master one adds LevelUp master levels when the master level
		// is below the class max (1406A477D); the normal one returns at once while the experience is below NextExp
		// (1406A4171), so a normal level user only gets the levels when the experience already reached NextExp (a dump defect,
		// kept). Each level is spent here through gObjLevelUp / MasterLevelUp; the class max stops the loop (the dump loop does not
		// check it after the first level, the level tables would be read past the max).
		bool bMaster = g_MasterLevelSkillTreeSystem.IsMasterLevelUser(lpObj);
		bool bLevelUp = true;

		if (bMaster == false && (lpObj->Level >= g_ConfigRead.data.common.UserMaxLevel || lpObj->m_PlayerData->Experience < lpObj->m_PlayerData->NextExp))
		{
			bLevelUp = false;
		}

		for (int i = 0; bLevelUp == true && i < lpReward->iLevelUp; i++)
		{
			if (bMaster == true)
			{
				int iMaxMasterLevel = g_MasterLevelSkillTreeSystem.Is4thClassReady(lpObj) ? g_ConfigRead.data.common.MLUserMaxLevel : g_ConfigRead.data.common.MLMaxLevelFor3rdClass;

				if (lpObj->m_PlayerData->MasterLevel >= iMaxMasterLevel)
				{
					break;
				}

				UINT64 ui64Exp = lpObj->m_PlayerData->MasterNextExp - lpObj->m_PlayerData->MasterExperience;	// the experience is added by gObjLevelUp / MasterLevelUp (dump 14066884B / 140527C9D)
				gObjLevelUp(lpObj, ui64Exp, -1, "Daily Reward");
			}
			else
			{
				if (lpObj->Level >= g_ConfigRead.data.common.UserMaxLevel)
				{
					break;
				}

				UINT64 ui64Exp = (lpObj->m_PlayerData->NextExp > lpObj->m_PlayerData->Experience) ? lpObj->m_PlayerData->NextExp - lpObj->m_PlayerData->Experience : 0;
				gObjLevelUp(lpObj, ui64Exp, -1, "Daily Reward");
			}
		}

		g_Log.Add("[DailyReward] Reward LevelUp [%s][%s] LevelUp[%d]", lpObj->AccountID, lpObj->Name, lpReward->iLevelUp);
	}

	if (lpReward->i64Exp > 0)
	{
		UINT64 ui64Exp = lpReward->i64Exp;

		// dump: no experience under the seals of sustenance
		if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_PCS_MARK3) == true || gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_PCBANG_POINT_MARK3) == true)
		{
			ui64Exp = 0;
		}

		// dump 1400A1DA1..1400A1DF6: gObjLevelUp even with no experience left, monster type 0 and the Lang text 308 (default
		// language) as the event name; the experience is added by gObjLevelUp / MasterLevelUp (dump 14066884B / 140527C9D), the
		// 9C packet without a level up for both level kinds
		if (gObjLevelUp(lpObj, ui64Exp, 0, Lang.GetText(Lang.GetDefaultLangID(), 308)) == true)
		{
			GSProtocol.GCKillPlayerExpSend(aIndex, -1, ui64Exp, 0, 0, 0, ui64Exp);	// dump 1400A1DF6: the exp is also the base exp of the record
		}

		g_Log.Add("[DailyReward] Reward Exp [%s][%s] Exp[%I64d]", lpObj->AccountID, lpObj->Name, lpReward->i64Exp);
	}

	if (lpReward->iLevelUpPoints > 0)
	{
		lpObj->m_PlayerData->LevelUpPoint += lpReward->iLevelUpPoints;
		GSProtocol.GCLevelUpPointSend(aIndex);
		g_Log.Add("[DailyReward] Reward LevelUpPoint [%s][%s] LevelUpPoint[%d]", lpObj->AccountID, lpObj->Name, lpReward->iLevelUpPoints);
	}

	if (lpReward->iGensContributions > 0 && g_GensSystem.GetGensInfluence(lpObj) > 0)
	{
		g_GensSystem.AddContributePoint(lpObj, lpReward->iGensContributions);
		g_GensSystem.GDReqSaveContributePoint(lpObj);
		MsgOutput(aIndex, Lang.GetText(gObj[aIndex].m_iLangID,564), lpReward->iGensContributions, g_GensSystem.GetContributePoint(lpObj));
		g_Log.Add("[DailyReward] Reward Contirbute Point [%s][%s] Point[%d]", lpObj->AccountID, lpObj->Name, lpReward->iGensContributions);
	}

	if (lpReward->iEventBagID > 0)	// dump 1400A1F8B
	{
		g_BagManager.SearchAndUseBag(aIndex, BAG_EVENT, lpReward->iEventBagID, aIndex);	// dump 1400A1F9C: bag type 3 (event bag)
	}
}
