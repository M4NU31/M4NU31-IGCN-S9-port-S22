//////////////////////////////////////////////////////////////////////
// DevilSquareNormal.cpp
// S22 Tormented Square Battle (dump CDevilSquareNormal 140330BE0..140338A80, protocol 140617D70..140619340)
#include "stdafx.h"
#include "DevilSquareNormal.h"
#include "user.h"
#include "TLog.h"
#include "protocol.h"
#include "winutil.h"
#include "GameMain.h"
#include "TNotice.h"
#include "gObjMonster.h"
#include "configread.h"
#include "MonsterSetBase.h"
#include "MonsterAttr.h"
#include "PartyClass.h"
#include "BagManager.h"
#include "DSProtocol.h"
#include "UnityBattleField.h"
#include "MagicDamage.h"

CDevilSquareNormal g_DevilSquareNormal;

CDevilSquareNormal::CDevilSquareNormal()	// dump 140330D50
{
	for (int nRoomCnt = 0; nRoomCnt < MAX_DSN_ROOM; nRoomCnt++)
	{
		this->m_DSRoomInfo[nRoomCnt].Clear();
	}

	this->m_bEnable = false;
	this->m_btMode = 0;
	this->m_iGoblinTeleportRuleCount = 0;
	memset(this->m_GoblinTeleportRule, 0, sizeof(this->m_GoblinTeleportRule));
	this->Initialize_DSNSchedule();
	this->Initialize_DSNMonster();

	InitializeCriticalSection(&this->m_critUserData);
	InitializeCriticalSection(&this->m_criPartyData);
}

CDevilSquareNormal::~CDevilSquareNormal()
{
	DeleteCriticalSection(&this->m_critUserData);
	DeleteCriticalSection(&this->m_criPartyData);
}

void CDevilSquareNormal::Initialize_DSNSchedule()
{
	this->m_DSNTimeRuleInfo.Clear();

	for (int nRoomIndex = 0; nRoomIndex < MAX_DSN_ROOM; nRoomIndex++)
	{
		this->m_DSNUnitInfo[nRoomIndex].Clear();
	}

	for (int nScheduleCount = 0; nScheduleCount < MAX_DSN_OPEN_SCHEDULE_INFO; nScheduleCount++)
	{
		this->m_DSNOpenSchedule[nScheduleCount].Clear();
	}

	for (int nRoundCount = 0; nRoundCount < MAX_DSN_ROUND; nRoundCount++)
	{
		this->m_DSNEventMonsterRate[nRoundCount].Clear();
	}

	memset(this->m_GoblinTeleportRule, 0, sizeof(this->m_GoblinTeleportRule));
	this->m_iGoblinTeleportRuleCount = 0;
}

// Events\Tormented Square Battle\TormentedSquare_Battle.xml (dump 140330E80)
BOOL CDevilSquareNormal::LoadDSNScheduleScript(char *pchFileName)
{
	this->Initialize_DSNSchedule();

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(pchFileName);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("Failed to load %s file (%s)", pchFileName, res.description());
		return FALSE;
	}

	pugi::xml_node main = file.child("TormentedSquareBattle");

	// the dump gates Enable with the DSF flag of the server type event table (+0x103), the run with its own (+0x105)
	if (g_ConfigRead.server.GetStateFromEventTable(g_ConfigRead.server.GetServerType(), EV_TABLE_DSF) == true)
	{
		this->m_bEnable = main.attribute("Enable").as_int(0) != 0;
	}
	else
	{
		this->m_bEnable = false;
	}

	pugi::xml_node time = main.child("Time");
	this->m_DSNTimeRuleInfo.nBeforeEnterMinute = time.attribute("StartIn").as_int(0);
	this->m_DSNTimeRuleInfo.nAfterEnterMinute = time.attribute("WaitingArea").as_int(0);
	this->m_DSNTimeRuleInfo.nEachRoundMinute = time.attribute("Round").as_int(0);
	this->m_DSNTimeRuleInfo.nAfterRoundSecond = time.attribute("AfterRound").as_int(0);
	this->m_DSNTimeRuleInfo.nAfterBossRoundSecond = time.attribute("AfterBossRound").as_int(0);
	this->m_DSNTimeRuleInfo.nCommentTime = time.attribute("TownSpawn").as_int(0);

	int nScheduleCount = 0;

	for (pugi::xml_node start = main.child("EventSchedule").child("Start"); start; start = start.next_sibling())
	{
		if (nScheduleCount >= MAX_DSN_OPEN_SCHEDULE_INFO)	// the dump does not check it
		{
			g_Log.MsgBox("[DevilSquareNormal][%s] Max Over ScheduleCount", pchFileName);
			break;
		}

		this->m_DSNOpenSchedule[nScheduleCount].nHour = start.attribute("Hour").as_int(0);
		this->m_DSNOpenSchedule[nScheduleCount].nMinute = start.attribute("Minute").as_int(0);
		nScheduleCount++;
	}

	int nMaxLevel = g_ConfigRead.data.common.UserMaxLevel + g_ConfigRead.data.common.MLUserMaxLevel;

	for (pugi::xml_node square = main.child("EntryLevel").child("Square"); square; square = square.next_sibling())
	{
		int nRoomIndex = square.attribute("Number").as_int(0);

		if (nRoomIndex < 0 || nRoomIndex >= MAX_DSN_ROOM)
		{
			g_Log.MsgBox("[DevilSquareNormal] Wrong RoomIndex %d", nRoomIndex);
			continue;
		}

		DSN_UNIT_INFO * lpUnit = &this->m_DSNUnitInfo[nRoomIndex];

		lpUnit->nDSNEnterLevelMin = (strcmp(square.attribute("MinLevel").as_string(""), "MAX") == 0) ? nMaxLevel : square.attribute("MinLevel").as_int(0);
		// the dump reads "MinLevel" again when MaxLevel is not "MAX" (only the exact MinLevel could enter); MaxLevel is read here
		lpUnit->nDSNEnterLevelMax = (strcmp(square.attribute("MaxLevel").as_string(""), "MAX") == 0) ? nMaxLevel : square.attribute("MaxLevel").as_int(0);
		lpUnit->nMonsterUnitNumber = square.attribute("MaxMonsters").as_int(0);
		lpUnit->nMinUserCnt = square.attribute("MinPlayers").as_int(0);
		lpUnit->nMaxUserCnt = square.attribute("MaxPlayers").as_int(0);
	}

	int nRateCount = 0;

	for (pugi::xml_node round = main.child("ChaosGoblinAppearanceRate").child("Round"); round; round = round.next_sibling())
	{
		int nRoundNum = round.attribute("Number").as_int(0) - 1;

		if (nRoundNum < 0 || nRoundNum >= MAX_DSN_ROUND || nRateCount >= MAX_DSN_ROUND)
		{
			g_Log.MsgBox("[DevilSquareNormal] Wrong nRoundNum %d", nRoundNum);
			continue;
		}

		// stored in file order, SetMonster reads it by round index (as the dump)
		this->m_DSNEventMonsterRate[nRateCount].nRoundNum = nRoundNum;
		this->m_DSNEventMonsterRate[nRateCount].bAdvent = false;
		this->m_DSNEventMonsterRate[nRateCount].nRate = round.attribute("SpawnRate").as_int(0);
		nRateCount++;
	}

	for (pugi::xml_node teleport = main.child("ChaosGoblinTeleportSettings").child("Teleport"); teleport; teleport = teleport.next_sibling())
	{
		if (this->m_iGoblinTeleportRuleCount >= MAX_DSN_TELEPORT_RULE)
		{
			g_Log.MsgBox("[DevilSquareNormal] Teleport max number info reached %d", this->m_iGoblinTeleportRuleCount);
			continue;
		}

		this->m_GoblinTeleportRule[this->m_iGoblinTeleportRuleCount].nTeleportCount = teleport.attribute("Number").as_int(0);
		this->m_GoblinTeleportRule[this->m_iGoblinTeleportRuleCount].nMinimumHP = teleport.attribute("MinimumHP").as_int(0);
		this->m_iGoblinTeleportRuleCount++;
	}

	g_Log.Add("[DevilSquareNormal] File Loaded (%s) (Enable:%d)", pchFileName, this->m_bEnable);
	return TRUE;
}

void CDevilSquareNormal::Initialize_DSNMonster()
{
	for (int nRoomIndex = 0; nRoomIndex < MAX_DSN_ROOM; nRoomIndex++)
	{
		for (int nRoundCount = 0; nRoundCount < MAX_DSN_ROUND; nRoundCount++)
		{
			this->m_DSNMonsterInfo[nRoomIndex][nRoundCount].Clear();
			this->m_DSNEventMonsterInfo[nRoomIndex][nRoundCount].Clear();
		}
	}
}

static void DSNReadMonsterNode(pugi::xml_node node, const char * szChild, DSN_MONSTER_INFO (*lpInfo)[MAX_DSN_ROUND])
{
	int nLastRoom = 0;
	int nCount = 0;

	for (pugi::xml_node square = node.child(szChild).child("Square"); square; square = square.next_sibling())
	{
		int nRoomIndex = square.attribute("Number").as_int(0);

		if (nRoomIndex < 0 || nRoomIndex >= MAX_DSN_ROOM)
		{
			g_Log.MsgBox("[DevilSquareNormal] Wrong RoomIndex %d", nRoomIndex);
			continue;
		}

		if (nRoomIndex != nLastRoom)	// each Square restarts the round counter
		{
			nCount = 0;
			nLastRoom = nRoomIndex;
		}

		if (nCount >= MAX_DSN_ROUND)	// the dump does not check it
		{
			continue;
		}

		DSN_MONSTER_INFO * lpMonster = &lpInfo[nRoomIndex][nCount];

		lpMonster->Clear();
		lpMonster->nRoundNum = nCount;
		lpMonster->nRegenMapNumber = square.attribute("MapNumber").as_int(0);
		lpMonster->nMonsterType = square.attribute("MonsterIndex").as_int(0);
		lpMonster->nRegenBeginX = square.attribute("StartX").as_int(0);
		lpMonster->nRegenBeginY = square.attribute("StartY").as_int(0);
		lpMonster->nRegenEndX = square.attribute("EndX").as_int(0);
		lpMonster->nRegenEndY = square.attribute("EndY").as_int(0);
		lpMonster->nMonsterMaxNumber = square.attribute("RoundMaxMonster").as_int(0);
		lpMonster->nMonsterKind = 0;
		lpMonster->nMonsterPoint = square.attribute("Point").as_int(0);
		lpMonster->btAttribute = square.attribute("Respawn").as_int(0);
		nCount++;
	}
}

// Events\Tormented Square Battle\TormentedSquare_Battle_Monsters.xml (dump 140331580): one entry per round inside each Square
BOOL CDevilSquareNormal::LoadDSNMonsterScript(char *pchFileName)
{
	this->Initialize_DSNMonster();

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(pchFileName);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("Failed to load %s file (%s)", pchFileName, res.description());
		return FALSE;
	}

	pugi::xml_node main = file.child("TormentedSquareBattle");

	DSNReadMonsterNode(main, "RegularMonsters", this->m_DSNMonsterInfo);
	DSNReadMonsterNode(main, "EventMonsters", this->m_DSNEventMonsterInfo);
	return TRUE;
}

BOOL CDevilSquareNormal::DSNEventInit()	// dump 140331B00
{
	if (g_ConfigRead.server.GetStateFromEventTable(g_ConfigRead.server.GetServerType(), EV_TABLE_DSN) == true)
	{
		g_Log.Add("[DevilSquareNormal][DSNEventInit] Event Initialize");
	}

	EnterCriticalSection(&this->m_criPartyData);

	for (int nRoomCnt = 0; nRoomCnt < MAX_DSN_ROOM; nRoomCnt++)
	{
		for (int nPartyCnt = 0; nPartyCnt < MAX_DSN_TEAM; nPartyCnt++)
		{
			this->m_DSRoomInfo[nRoomCnt].m_PartyDataSave[nPartyCnt].Clear();
		}
	}

	LeaveCriticalSection(&this->m_criPartyData);
	EnterCriticalSection(&this->m_critUserData);

	for (int nRoomCnt = 0; nRoomCnt < MAX_DSN_ROOM; nRoomCnt++)
	{
		for (int nUserCnt = 0; nUserCnt < MAX_DSN_USER; nUserCnt++)
		{
			this->m_DSRoomInfo[nRoomCnt].m_UserData[nUserCnt].Clear();
		}
	}

	LeaveCriticalSection(&this->m_critUserData);
	return TRUE;
}

void CDevilSquareNormal::DSN_Run()	// dump 140331F60 (TimerProcQueue)
{
	ULONGLONG dwCurTime = GetTickCount64();

	if (g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE)
	{
		this->Proc_DSN(dwCurTime);
	}
	else
	{
		this->Proc_NormalServer_SendNoti(dwCurTime);
	}
}

void CDevilSquareNormal::SendAllUserNotice(int iTextIndex, int iValue)	// dump 14064CE80 (one per language) + 14064CF80
{
	TNotice::AllSendNoticeLang(0, iTextIndex, iValue);
}

void CDevilSquareNormal::LogUserAndPartyData(const char * szFunc, int nRoomIndex)
{
	DSN_ROOM_INFO * lpRoom = &this->m_DSRoomInfo[nRoomIndex];

	for (int i = 0; i < MAX_DSN_USER; i++)
	{
		g_Log.Add("[DevilSquareNormal][DebugLog][UserData_Arr][%s]Team : %d UserName: %s UserIndex:%d RoomIndex ==> %d",
			szFunc, (char)lpRoom->m_UserData[i].m_btTeam, lpRoom->m_UserData[i].szPlayerRealName, lpRoom->m_UserData[i].m_nIndex, nRoomIndex);
	}

	for (int i = 0; i < MAX_DSN_TEAM; i++)
	{
		DSN_PARTY * lpParty = &lpRoom->m_PartyDataSave[i];

		g_Log.Add("[DevilSquareNormal][DebugLog][PartyDataSave_Arr][%s]TeamIndex:[%d], PartyUserName1:%s, PartyUserName2:%s, PartyUserName3:%s,PartyUserName4:%s, PartyUserName5:%s ,bEntered:%d ,IsParty:%d ,bUse:%d   RoomIndex ==> %d",
			szFunc, (char)lpParty->btTeamIndex, lpParty->szUserRealName[0], lpParty->szUserRealName[1], lpParty->szUserRealName[2],
			lpParty->szUserRealName[3], lpParty->szUserRealName[4], lpParty->bEntered, lpParty->bIsParty, lpParty->bUse, nRoomIndex);
	}
}

void CDevilSquareNormal::Set_DSNState(BYTE btState, int nRoomIndex)	// dump 140331F90
{
	this->m_DSRoomInfo[nRoomIndex].btState = btState;

	switch (btState)
	{
		case DSN_CUR_STATE_NONE:
			this->Set_DSNState_None(nRoomIndex);
			break;
		case DSN_CUR_STATE_READY:
			this->Set_DSNState_Ready(nRoomIndex);
			break;
		case DSN_CUR_STATE_PLAYING:
			this->Set_DSNState_Playing(nRoomIndex);
			break;
		case DSN_CUR_STATE_END:
			this->Set_DSNState_End(nRoomIndex);
			break;
		case DSN_CUR_STATE_ROUNDBREAK:
			this->Set_DSNState_RoundBreak(nRoomIndex);
			break;
	}
}

void CDevilSquareNormal::Set_DSNState_None(int nRoomIndex)	// dump 140331FF0
{
	this->EndUserMove(nRoomIndex);
	this->SendDSNState(DSN_CUR_STATE_NONE, nRoomIndex, -1);
	this->DSN_ProcessInit(nRoomIndex);

	g_Log.Add("[DevilSquareNormal][Set_DSNState_None] State NONE RoomIndex ==> %d", nRoomIndex);
}

void CDevilSquareNormal::Set_DSNState_Playing(int nRoomIndex)	// dump 140332040
{
	DSN_ROOM_INFO * lpRoom = &this->m_DSRoomInfo[nRoomIndex];

	lpRoom->m_nRemainTimeMSec = 60000 * this->m_DSNTimeRuleInfo.nEachRoundMinute;
	this->SetMonster(nRoomIndex);

	g_Log.Add("[DevilSquareNormal][Set_DSNState_Playing] State PLAYING RoomIndex ==> %d", nRoomIndex);
	this->SendDSNState(DSN_CUR_STATE_PLAYING, nRoomIndex, -1);

	if (lpRoom->m_btDSNRound == 1)
	{
		lpRoom->m_nUserCountForRewardCalc = lpRoom->m_nUserCount;
	}
}

void CDevilSquareNormal::Set_DSNState_Ready(int nRoomIndex)	// dump 1403320D0: team list DD:07 to the users of the room
{
	DSN_ROOM_INFO * lpRoom = &this->m_DSRoomInfo[nRoomIndex];

	lpRoom->m_nRemainTimeMSec = 60000 * this->m_DSNTimeRuleInfo.nAfterEnterMinute;

	BYTE sendbuf[2048];
	memset(sendbuf, 0, sizeof(sendbuf));

	int iSize = sizeof(PMSG_DSN_TEAM_USERNAME);
	int nPartyCount = 0;

	for (int i = 0; i < MAX_DSN_TEAM; i++)
	{
		DSN_PARTY * lpParty = &lpRoom->m_PartyDataSave[i];

		if (lpParty->bUse == false)
		{
			continue;
		}

		PMSG_DSN_TEAM_USERNAME_ENTRY * lpEntry = (PMSG_DSN_TEAM_USERNAME_ENTRY *)&sendbuf[iSize];
		memset(lpEntry, 0, sizeof(PMSG_DSN_TEAM_USERNAME_ENTRY));
		lpEntry->iTeamIndex = (char)lpParty->btTeamIndex;

		char * lpNames[5] = { lpEntry->szUserName1, lpEntry->szUserName2, lpEntry->szUserName3, lpEntry->szUserName4, lpEntry->szUserName5 };

		for (int k = 0; k < 5; k++)
		{
			if (ObjectMaxRange(lpParty->nUserIndex[k]) == true)
			{
				memcpy(lpNames[k], gObj[lpParty->nUserIndex[k]].m_PlayerData->m_RealNameOfUBF, MAX_ACCOUNT_LEN + 1);
			}
		}

		lpEntry->iTeamLevel = lpParty->nUserLevel[0] + lpParty->nUserLevel[1] + lpParty->nUserLevel[2] + lpParty->nUserLevel[3] + lpParty->nUserLevel[4];

		g_Log.Add("[DevilSquareNormal][DSNState_Ready]TeamIndex:[%d], PartyUserName1:%s, PartyUserName2:%s, PartyUserName3:%s,PartyUserName4:%s, PartyUserName5:%s  RoomIndex ==> %d",
			lpEntry->iTeamIndex, lpEntry->szUserName1, lpEntry->szUserName2, lpEntry->szUserName3, lpEntry->szUserName4, lpEntry->szUserName5, nRoomIndex);

		iSize += sizeof(PMSG_DSN_TEAM_USERNAME_ENTRY);
		nPartyCount++;
	}

	PMSG_DSN_TEAM_USERNAME * lpMsg = (PMSG_DSN_TEAM_USERNAME *)sendbuf;
	PHeadSubSetW((LPBYTE)lpMsg, 0xDD, 0x07, iSize);
	lpMsg->nPartyCount = nPartyCount;
	lpMsg->btResult = (nPartyCount > 0) ? 0 : 100;

	for (int j = 0; j < MAX_DSN_USER; j++)
	{
		int nIndex = lpRoom->m_UserData[j].m_nIndex;

		if (ObjectMaxRange(nIndex) == true && gObj[nIndex].Connected > PLAYER_LOGGED)
		{
			IOCP.DataSend(nIndex, sendbuf, iSize);
		}
	}

	if (lpRoom->m_bGameStart == FALSE)
	{
		lpRoom->m_bGameStart = TRUE;
	}

	this->LogUserAndPartyData("Set_DSNState_Ready", nRoomIndex);
	this->SendDSNState(DSN_CUR_STATE_READY, nRoomIndex, -1);

	g_Log.Add("[DevilSquareNormal][Set_DSNState_Ready] State READY RoomIndex ==> %d", nRoomIndex);
}

void CDevilSquareNormal::Set_DSNState_End(int nRoomIndex)	// dump 140332610
{
	this->m_DSRoomInfo[nRoomIndex].m_nRemainTimeMSec = 1000 * this->m_DSNTimeRuleInfo.nAfterRoundSecond;

	this->ClearMonster(nRoomIndex);
	this->SendDSNState(DSN_CUR_STATE_END, nRoomIndex, -1);

	g_Log.Add("[DevilSquareNormal][Set_DSNState_End] State END RoomIndex ==> %d", nRoomIndex);
}

void CDevilSquareNormal::Set_DSNState_RoundBreak(int nRoomIndex)	// dump 140332670
{
	DSN_ROOM_INFO * lpRoom = &this->m_DSRoomInfo[nRoomIndex];

	if (lpRoom->m_bRoundBreak == FALSE)
	{
		lpRoom->m_bRoundBreak = TRUE;
		lpRoom->m_nRemainTimeMSec = 1000 * this->m_DSNTimeRuleInfo.nAfterRoundSecond;
	}

	this->ClearMonster(nRoomIndex);
	this->SendDSNState(DSN_CUR_STATE_ROUNDBREAK, nRoomIndex, -1);
	this->LogUserAndPartyData("Set_DSNState_RoundBreak", nRoomIndex);

	g_Log.Add("[DevilSquareNormal][Set_DSNState_RoundBreak] State ROUNDBREAK RoomIndex ==> %d", nRoomIndex);
}

void CDevilSquareNormal::ClearMonster(int nRoomIndex)	// dump 140332780
{
	int nMapNumber = this->GetMapNumber(nRoomIndex);

	for (int n = 0; n < g_ConfigRead.server.GetObjectMaxMonster(); n++)
	{
		if (gObj[n].MapNumber == nMapNumber && gObj[n].Type == OBJ_MONSTER)
		{
			gObjDel(n);
		}
	}

	g_Log.Add("[DevilSquareNormal][ClearMonster] Clear Monster RoomIndex ==> %d", nRoomIndex);
}

void CDevilSquareNormal::DSN_ProcessInit(int nRoomIndex)	// dump 1403328D0
{
	g_Log.Add("[DevilSquareNormal][DSN_ProcessInit] Init RoomIndex ==> %d", nRoomIndex);

	EnterCriticalSection(&this->m_critUserData);

	for (int i = 0; i < MAX_DSN_USER; i++)
	{
		this->m_DSRoomInfo[nRoomIndex].m_UserData[i].Clear();
		this->m_DSRoomInfo[nRoomIndex].m_EnteredPlayerName[i].Clear();
	}

	LeaveCriticalSection(&this->m_critUserData);
	EnterCriticalSection(&this->m_criPartyData);

	for (int i = 0; i < MAX_DSN_TEAM; i++)
	{
		this->m_DSRoomInfo[nRoomIndex].m_PartyDataSave[i].Clear();
	}

	LeaveCriticalSection(&this->m_criPartyData);
	this->m_DSRoomInfo[nRoomIndex].Clear();
}

void CDevilSquareNormal::SendDSNState(BYTE btDSNState, int nRoomIndex, int nIndex)	// dump 140332C20
{
	PMSG_DSN_STATE pMsg;
	PHeadSubSetB((LPBYTE)&pMsg, 0xDD, 0x04, sizeof(pMsg));
	pMsg.btDSNState = btDSNState;

	if (nIndex != -1)
	{
		IOCP.DataSend(nIndex, (LPBYTE)&pMsg, pMsg.h.size);
		return;
	}

	for (int i = 0; i < MAX_DSN_USER; i++)
	{
		int nUserIndex = this->m_DSRoomInfo[nRoomIndex].m_UserData[i].m_nIndex;

		if (ObjectMaxRange(nUserIndex) == true && gObj[nUserIndex].Connected > PLAYER_LOGGED && DSN_MAP_RANGE(gObj[nUserIndex].MapNumber))
		{
			IOCP.DataSend(nUserIndex, (LPBYTE)&pMsg, pMsg.h.size);
		}
	}
}

void CDevilSquareNormal::Proc_DSN(ULONGLONG dwCurTime)	// dump 140332CF0
{
	for (int nRoomIndex = 0; nRoomIndex < MAX_DSN_ROOM; nRoomIndex++)
	{
		switch (this->m_DSRoomInfo[nRoomIndex].btState)
		{
			case DSN_CUR_STATE_NONE:
				this->Proc_DSNState_None(dwCurTime, nRoomIndex);
				break;
			case DSN_CUR_STATE_READY:
				this->Proc_DSNState_Ready(dwCurTime, nRoomIndex);
				break;
			case DSN_CUR_STATE_PLAYING:
				this->Proc_DSNState_Playing(dwCurTime, nRoomIndex);
				break;
			case DSN_CUR_STATE_END:
				this->Proc_DSNState_End(dwCurTime, nRoomIndex);
				break;
			case DSN_CUR_STATE_ROUNDBREAK:
				this->Proc_DSNState_RoundBreak(dwCurTime, nRoomIndex);
				break;
		}
	}
}

static ULONGLONG DSNGetDayMSec(int * lpMinuteOfDay)
{
	time_t ltime;
	time(&ltime);
	tm * today = localtime(&ltime);

	*lpMinuteOfDay = today->tm_min + 60 * today->tm_hour;
	return (ULONGLONG)(1000 * (today->tm_sec + 60 * (*lpMinuteOfDay)));
}

// the doors schedule: open nCommentTime minutes before the start (Lang 660), "closes in" while the remaining
// minutes are <= nBeforeEnterMinute (661), entrance open until 5 seconds before the start, closed (662)
void CDevilSquareNormal::Proc_DSNState_None(ULONGLONG dwCurTime, int nRoomIndex)	// dump 140332D90
{
	DSN_ROOM_INFO * lpRoom = &this->m_DSRoomInfo[nRoomIndex];
	ULONGLONG dwTickMSec = dwCurTime - lpRoom->m_dwTickCount;

	int nMinuteOfDay = 0;
	ULONGLONG dwCurTimeSec = DSNGetDayMSec(&nMinuteOfDay);

	if (lpRoom->bNotiBeforeEnterRamin5Minute == FALSE)
	{
		for (int nScheduleCnt = 0; nScheduleCnt < MAX_DSN_OPEN_SCHEDULE_INFO; nScheduleCnt++)
		{
			if (this->m_DSNOpenSchedule[nScheduleCnt].nHour == -1 || this->m_DSNOpenSchedule[nScheduleCnt].nMinute == -1)
			{
				continue;
			}

			ULONGLONG dwBattleStartTime = 60000 * (this->m_DSNOpenSchedule[nScheduleCnt].nMinute + 60 * this->m_DSNOpenSchedule[nScheduleCnt].nHour);
			ULONGLONG dwNotiBefore = 60000 * this->m_DSNTimeRuleInfo.nCommentTime;

			if (this->m_btMode == 1)
			{
				dwNotiBefore = 120000;
				dwBattleStartTime = 60000 * (nMinuteOfDay + 2);
			}

			if (dwCurTimeSec + dwNotiBefore < dwBattleStartTime || dwCurTimeSec >= dwBattleStartTime)
			{
				continue;
			}

			if (this->m_btMode == 1)
			{
				lpRoom->m_nRemainTimeMin = 2;
			}

			EnterCriticalSection(&this->m_critUserData);

			for (int nUserCnt = 0; nUserCnt < MAX_DSN_USER; nUserCnt++)
			{
				lpRoom->m_UserData[nUserCnt].Clear();
			}

			LeaveCriticalSection(&this->m_critUserData);
			EnterCriticalSection(&this->m_criPartyData);

			for (int nPartyCnt = 0; nPartyCnt < MAX_DSN_TEAM; nPartyCnt++)
			{
				lpRoom->m_PartyDataSave[nPartyCnt].Clear();
			}

			LeaveCriticalSection(&this->m_criPartyData);

			if (this->m_btMode == 0)
			{
				lpRoom->m_nRemainTimeMin = this->m_DSNTimeRuleInfo.nCommentTime;
			}

			if (nRoomIndex == 0)
			{
				this->SendAllUserNotice(660, this->m_DSRoomInfo[0].m_nRemainTimeMin);
			}

			g_Log.Add("[DevilSquareNormal] Open Door after %d minutes RoomIndex ==> %d", lpRoom->m_nRemainTimeMin, nRoomIndex);
			lpRoom->m_nRemainTimeMin++;
			lpRoom->bNotiBeforeEnterRamin5Minute = TRUE;
			break;
		}
	}

	if (lpRoom->bNotiBeforeEnterRamin5Minute != TRUE)
	{
		return;
	}

	if (lpRoom->m_nRemainTimeMin < 0)
	{
		g_Log.Add("[DevilSquareNormal][TEST_LOG] m_dwNextTimeMin:%I64d, dwCurTimeSec:%I64d , m_nRemainTimeMin:%d RoomIndex ==> %d",
			lpRoom->m_dwNextTimeMin, dwCurTimeSec, lpRoom->m_nRemainTimeMin, nRoomIndex);
	}

	if (lpRoom->m_dwNextTimeMin > dwCurTimeSec + 60000)
	{
		lpRoom->m_dwNextTimeMin = dwCurTimeSec + 60000;
	}

	if (lpRoom->m_dwNextTimeMin < dwCurTimeSec)
	{
		lpRoom->m_dwNextTimeMin = dwCurTimeSec + 60000;
		lpRoom->m_nRemainTimeMin--;
		lpRoom->m_nRemainTimeMSec = 60000 * lpRoom->m_nRemainTimeMin;

		if (lpRoom->m_nRemainTimeMin <= this->m_DSNTimeRuleInfo.nBeforeEnterMinute && lpRoom->m_nRemainTimeMin > 0)
		{
			if (nRoomIndex == 0)
			{
				this->SendAllUserNotice(661, this->m_DSRoomInfo[0].m_nRemainTimeMin);
			}

			g_Log.Add("[DevilSquareNormal] Close Door after %d minutes RoomIndex ==> %d", lpRoom->m_nRemainTimeMin, nRoomIndex);
		}
	}

	if (dwTickMSec >= 1000)
	{
		if (lpRoom->m_nRemainTimeMSec > 0)
		{
			lpRoom->m_nRemainTimeMSec -= (int)dwTickMSec;
		}

		lpRoom->m_dwTickCount = dwCurTime;

		if (lpRoom->m_nRemainTimeMin <= this->m_DSNTimeRuleInfo.nBeforeEnterMinute && lpRoom->m_nRemainTimeMSec > 5000 && lpRoom->bEntrance == FALSE)
		{
			lpRoom->bEntrance = TRUE;
			g_Log.Add("[DevilSquareNormal] Door Opened RoomIndex ==> %d", nRoomIndex);
		}

		if (lpRoom->m_nRemainTimeMSec <= 5000 && lpRoom->bEntrance == TRUE)
		{
			lpRoom->bEntrance = FALSE;

			if (nRoomIndex == 0)
			{
				TNotice::AllSendNoticeLang(0, 662);
			}

			g_Log.Add("[DevilSquareNormal] Door Closed RoomIndex ==> %d", nRoomIndex);
		}
	}

	if (lpRoom->m_nRemainTimeMin > 0 || lpRoom->m_nRemainTimeMSec > 0)
	{
		return;
	}

	lpRoom->bEntrance = FALSE;
	lpRoom->bNotiBeforeEnterRamin5Minute = FALSE;
	this->CheckUsersOnConnect(nRoomIndex);

	for (int nTeam = 0; nTeam < MAX_DSN_TEAM; nTeam++)
	{
		lpRoom->m_PartyDataSave[nTeam].btTeamIndex = nTeam;
	}

	if (this->CanStartDSNBattle(nRoomIndex) == TRUE)
	{
		this->Set_DSNState(DSN_CUR_STATE_READY, nRoomIndex);
		return;
	}

	lpRoom->bAllKickUser = TRUE;

	PMSG_ANS_DSN_ENTER pResult;
	PHeadSubSetB((LPBYTE)&pResult, 0xDD, 0x01, sizeof(pResult));
	pResult.btResult = DSN_ERROR_NOTENOUGH_USER;
	memset(pResult.Name, 0, sizeof(pResult.Name));

	for (int i = 0; i < MAX_DSN_USER; i++)
	{
		int nIndex = lpRoom->m_UserData[i].m_nIndex;

		if (nIndex == -1 || gObj[nIndex].Connected <= PLAYER_LOGGED || gObj[nIndex].MapNumber != this->GetMapNumber(nRoomIndex))
		{
			continue;
		}

		gObjMoveGate(nIndex, 333);
		gObjViewportListProtocolCreate(&gObj[nIndex]);
		this->ClearUserData(nRoomIndex, i);
		IOCP.DataSend(nIndex, (LPBYTE)&pResult, pResult.h.size);
	}

	g_Log.Add("[DevilSquareNormal][Proc_DSNState_None] Failed to Start DSN (UserCount: %d) (m_nRemainTimeMin:%d)(m_nRemainTimeMSec:%d)(RoomIndex:%d)",
		lpRoom->m_nUserCount, lpRoom->m_nRemainTimeMin, lpRoom->m_nRemainTimeMSec, nRoomIndex);

	this->Set_DSNState(DSN_CUR_STATE_END, nRoomIndex);
}

void CDevilSquareNormal::Proc_DSNState_Ready(ULONGLONG dwCurTime, int nRoomIndex)	// dump 140333AC0
{
	DSN_ROOM_INFO * lpRoom = &this->m_DSRoomInfo[nRoomIndex];
	ULONGLONG dwTickMSec = dwCurTime - lpRoom->m_dwTickCount;

	if (dwTickMSec >= 1000)
	{
		lpRoom->m_nRemainTimeMSec -= (int)dwTickMSec;
		lpRoom->m_dwTickCount = dwCurTime;

		if (lpRoom->m_nRemainTimeMSec <= 20000 && lpRoom->m_nRemainTimeMSec > 0)
		{
			PMSG_SET_DEVILSQUARE pMsg;
			PHeadSetB((LPBYTE)&pMsg, 0x92, sizeof(pMsg));
			pMsg.Type = DSN_MSG_BEFORE_PLAY;

			for (int i = 0; i < MAX_DSN_USER; i++)
			{
				int nUserIndex = lpRoom->m_UserData[i].m_nIndex;

				if (ObjectMaxRange(nUserIndex) == true && gObj[nUserIndex].Connected > PLAYER_LOGGED && gObj[nUserIndex].MapNumber == this->GetMapNumber(nRoomIndex))
				{
					IOCP.DataSend(nUserIndex, (LPBYTE)&pMsg, pMsg.h.size);
				}
			}

			g_Log.Add("[DevilSquareNormal][Proc_DSNState_Ready] %d seconds to start RoomIndex ==> %d", lpRoom->m_nRemainTimeMSec / 1000, nRoomIndex);
		}

		if (lpRoom->m_nRemainTimeMSec > 0)
		{
			for (int i = 0; i < MAX_DSN_TEAM; i++)
			{
				this->Send_DSN_PlayState(nRoomIndex, i);
			}
		}
	}

	if (lpRoom->m_nUserCount <= 0)
	{
		this->Set_DSNState(DSN_CUR_STATE_END, nRoomIndex);
		g_Log.Add("[DevilSquareNormal][Proc_DSNState_Ready] No users, UserCnt:%d, RoomIndex ==> %d", lpRoom->m_nUserCount, nRoomIndex);
		return;
	}

	if (lpRoom->m_nRemainTimeMSec <= 0)
	{
		lpRoom->m_btDSNRound++;
		this->Set_DSNState(DSN_CUR_STATE_PLAYING, nRoomIndex);

		for (int i = 0; i < MAX_DSN_TEAM; i++)
		{
			this->Send_DSN_PlayState(nRoomIndex, i);
		}
	}
}

void CDevilSquareNormal::Proc_DSNState_Playing(ULONGLONG dwCurTime, int nRoomIndex)	// dump 140333C90
{
	DSN_ROOM_INFO * lpRoom = &this->m_DSRoomInfo[nRoomIndex];
	ULONGLONG dwTickMSec = dwCurTime - lpRoom->m_dwTickCount;

	lpRoom->m_bRoundBreak = FALSE;

	if (dwTickMSec >= 1000)
	{
		lpRoom->m_nRemainTimeMSec -= (int)dwTickMSec;
		lpRoom->m_dwTickCount = dwCurTime;

		if (lpRoom->m_nRemainTimeMSec > 0)
		{
			for (int i = 0; i < MAX_DSN_TEAM; i++)
			{
				this->Send_DSN_PlayState(nRoomIndex, i);
			}
		}
	}

	if (lpRoom->m_nRemainTimeMSec <= 0)
	{
		if (lpRoom->m_btDSNRound != MAX_DSN_ROUND)
		{
			this->Set_DSNState(DSN_CUR_STATE_ROUNDBREAK, nRoomIndex);
		}
		else
		{
			for (int i = 0; i < MAX_DSN_TEAM; i++)
			{
				this->Send_DSN_PlayState(nRoomIndex, i);
			}

			this->Set_DSNState(DSN_CUR_STATE_END, nRoomIndex);
			this->SendDSNState(DSN_CUR_STATE_CLEAR, nRoomIndex, -1);
			lpRoom->m_bWinnerResultMsgSend = TRUE;
			g_Log.Add("[DevilSquareNormal][Proc_DSNState_Playing] Event finish RoomIndex ==> %d", nRoomIndex);
		}
	}

	if (lpRoom->m_nUserCount <= 0)
	{
		lpRoom->m_nEnventEndRemainTime = (lpRoom->m_nRemainTimeMSec <= 0) ? 0 : lpRoom->m_nRemainTimeMSec / 1000;

		for (int i = 0; i < MAX_DSN_TEAM; i++)
		{
			this->Send_DSN_PlayState(nRoomIndex, i);
		}

		this->Set_DSNState(DSN_CUR_STATE_END, nRoomIndex);
		g_Log.Add("[DevilSquareNormal][Proc_DSNState_Playing] No users, UserCnt:%d, RoomIndex ==> %d", lpRoom->m_nUserCount, nRoomIndex);
	}
}

void CDevilSquareNormal::Proc_DSNState_End(ULONGLONG dwCurTime, int nRoomIndex)	// dump 140333E10
{
	DSN_ROOM_INFO * lpRoom = &this->m_DSRoomInfo[nRoomIndex];
	ULONGLONG dwTickMSec = dwCurTime - lpRoom->m_dwTickCount;

	if (dwTickMSec >= 1000)
	{
		lpRoom->m_nRemainTimeMSec -= (int)dwTickMSec;
		lpRoom->m_dwTickCount = dwCurTime;
	}

	if (lpRoom->m_nRemainTimeMSec <= 1000 * (this->m_DSNTimeRuleInfo.nAfterRoundSecond - 3) && lpRoom->m_nRemainTimeMSec > 0 &&
		lpRoom->m_bResultPointSend == FALSE && lpRoom->m_btDSNRound == MAX_DSN_ROUND && lpRoom->m_nUserCount > 0)
	{
		this->SendDSNResult(nRoomIndex);
		this->GiveRewardItem(nRoomIndex);
		lpRoom->m_bResultPointSend = TRUE;
	}

	if (lpRoom->m_nRemainTimeMSec <= 0)
	{
		BYTE btRound = lpRoom->m_btDSNRound;

		this->Set_DSNState(DSN_CUR_STATE_NONE, nRoomIndex);
		g_Log.Add("[DevilSquareNormal][Proc_DSNState_End] Close Room Round:%d RoomIndex ==> %d", btRound, nRoomIndex);
	}
}

void CDevilSquareNormal::Proc_DSNState_RoundBreak(ULONGLONG dwCurTime, int nRoomIndex)	// dump 140333F20
{
	DSN_ROOM_INFO * lpRoom = &this->m_DSRoomInfo[nRoomIndex];
	ULONGLONG dwTickMSec = dwCurTime - lpRoom->m_dwTickCount;

	if (dwTickMSec >= 1000)
	{
		lpRoom->m_nRemainTimeMSec -= (int)dwTickMSec;
		lpRoom->m_dwTickCount = dwCurTime;

		for (int i = 0; i < MAX_DSN_TEAM; i++)
		{
			this->Send_DSN_PlayState(nRoomIndex, i);
		}
	}

	if (lpRoom->m_nRemainTimeMSec <= 0)
	{
		lpRoom->m_btDSNRound++;
		g_Log.Add("[DevilSquareNormal][Proc_DSNState_RoundBreak] Set Next Round: %d RooomIndex ==> %d", lpRoom->m_btDSNRound, nRoomIndex);

		this->Set_DSNState(DSN_CUR_STATE_PLAYING, nRoomIndex);
		lpRoom->m_bRoundBreak = FALSE;
	}

	if (lpRoom->m_nUserCount <= 0)
	{
		g_Log.Add("[DevilSquareNormal][Proc_DSNState_RoundBreak] No users, UserCnt:%d, RoomIndex ==> %d", lpRoom->m_nUserCount, nRoomIndex);
		this->Set_DSNState(DSN_CUR_STATE_END, nRoomIndex);
	}
}

BOOL CDevilSquareNormal::CanStartDSNBattle(int nRoomIndex)	// dump 140334020: MinPlayers..MaxPlayers connected users (S12: 3 fixed)
{
	int nEnterUserCnt = 0;

	for (int i = 0; i < MAX_DSN_USER; i++)
	{
		DSN_USER * lpUser = &this->m_DSRoomInfo[nRoomIndex].m_UserData[i];

		if (lpUser->m_nIndex != -1 && lpUser->m_bEnterOk == TRUE && gObjIsConnected(lpUser->m_nIndex) != FALSE)
		{
			nEnterUserCnt++;
		}
	}

	return (nEnterUserCnt >= this->m_DSNUnitInfo[nRoomIndex].nMinUserCnt && nEnterUserCnt <= this->m_DSNUnitInfo[nRoomIndex].nMaxUserCnt) ? TRUE : FALSE;
}

void CDevilSquareNormal::ClearUserData(int nRoomIndex, int nIndex)	// dump 1403341B0
{
	if (nIndex < 0 || nIndex >= MAX_DSN_USER)
	{
		g_Log.Add("return %s %d", __FILE__, __LINE__);
		return;
	}

	EnterCriticalSection(&this->m_critUserData);
	this->m_DSRoomInfo[nRoomIndex].m_UserData[nIndex].Clear();
	LeaveCriticalSection(&this->m_critUserData);
}

void CDevilSquareNormal::EndUserMove(int nRoomIndex)	// dump 1403342B0: save the goblin boxes (UBF) and back to the lobby
{
	this->m_DSRoomInfo[nRoomIndex].bAllKickUser = TRUE;

	for (int i = 0; i < MAX_DSN_USER; i++)
	{
		int nIndex = this->m_DSRoomInfo[nRoomIndex].m_UserData[i].m_nIndex;

		if (nIndex == -1 || gObj[nIndex].Connected <= PLAYER_LOGGED || gObj[nIndex].MapNumber != this->GetMapNumber(nRoomIndex))
		{
			continue;
		}

		if (ObjectMaxRange(nIndex) == true)
		{
			this->GD_Req_SaveDSNNormal_RewardInfomation_UBF(nIndex);
			gObjMoveGate(nIndex, 333);
			gObj[nIndex].m_Change = -1;
			gObjViewportListProtocolCreate(&gObj[nIndex]);
		}
	}
}

int CDevilSquareNormal::GetMapNumber(int nRoomIndex)	// dump 140334390
{
	switch (nRoomIndex)
	{
		case 0:	return MAP_INDEX_TORMENTED_SQUARE_BATTLE1;
		case 1:	return MAP_INDEX_TORMENTED_SQUARE_BATTLE2;
		case 2:	return MAP_INDEX_TORMENTED_SQUARE_BATTLE3;
		case 3:	return MAP_INDEX_TORMENTED_SQUARE_BATTLE4;
	}

	return -1;
}

int CDevilSquareNormal::GetGateNumber(int nRoomIndex)	// dump 1403343D0
{
	switch (nRoomIndex)
	{
		case 0:	return 483;
		case 1:	return 484;
		case 2:	return 485;
		case 3:	return 486;
	}

	return -1;
}

static void DSNSetMonsterPosition(LPOBJ lpMonster, int nMapNumber, const DSN_MONSTER_INFO * lpInfo)
{
	gMSetBase.GetBoxPosition(nMapNumber, lpInfo->nRegenBeginX, lpInfo->nRegenBeginY, lpInfo->nRegenEndX, lpInfo->nRegenEndY, lpMonster->X, lpMonster->Y);

	lpMonster->MapNumber = nMapNumber;
	lpMonster->TX = lpMonster->X;
	lpMonster->TY = lpMonster->Y;
	lpMonster->m_OldX = lpMonster->X;
	lpMonster->m_OldY = lpMonster->Y;
	lpMonster->StartX = lpMonster->X;
	lpMonster->StartY = lpMonster->Y;
}

// monsters of the round: the regular entry (RoundMaxMonster), the event entry, and the Chaos Goblin by SpawnRate
int CDevilSquareNormal::SetMonster(int nRoomIndex)	// dump 140334410
{
	DSN_ROOM_INFO * lpRoom = &this->m_DSRoomInfo[nRoomIndex];
	BYTE btCurrentRound = lpRoom->m_btDSNRound - 1;

	if (btCurrentRound >= MAX_DSN_ROUND)
	{
		return 0;
	}

	int nMonsterType = 0;
	int iMonsterMaxNumber = 0;
	bool bFound = false;

	for (int i = 0; i < MAX_DSN_ROUND; i++)
	{
		if (this->m_DSNMonsterInfo[nRoomIndex][i].nRoundNum == btCurrentRound)
		{
			nMonsterType = this->m_DSNMonsterInfo[nRoomIndex][i].nMonsterType;
			iMonsterMaxNumber = this->m_DSNMonsterInfo[nRoomIndex][i].nMonsterMaxNumber;
			bFound = true;
			break;
		}
	}

	if (bFound == false || nMonsterType == 0 || gMAttr.GetAttr(nMonsterType) == NULL)
	{
		return 0;
	}

	int nMapNumber = this->GetMapNumber(nRoomIndex);
	const DSN_MONSTER_INFO * lpRoundInfo = &this->m_DSNMonsterInfo[nRoomIndex][btCurrentRound];
	int iAddMonsterCount = 0;

	for (int n = 0; n < MAX_DSN_MONSTER_REGEN_INFO; n++)
	{
		if (lpRoundInfo->nRegenMapNumber != nMapNumber)
		{
			continue;
		}

		if (iMonsterMaxNumber <= iAddMonsterCount)
		{
			break;
		}

		int nResult = gObjAddMonster(nMapNumber);

		if (nResult < 0)
		{
			continue;
		}

		gObj[nResult].m_PosNum = n;
		DSNSetMonsterPosition(&gObj[nResult], nMapNumber, lpRoundInfo);
		gObjSetMonster(nResult, nMonsterType);
		gObj[nResult].MaxRegenTime = 500;
		gObj[nResult].Dir = rand() % 8;
		gObj[nResult].m_ViewRange = 8;
		gObj[nResult].m_nDSNRoomIndexForMonster = nRoomIndex;
		gObj[nResult].m_nDSNRoundForMonster = btCurrentRound;
		iAddMonsterCount++;
	}

	g_Log.Add("[DevilSquareNormal][SetMonster] Add Monster Type:%d Count:%d Round:%d RoomIndex ==> %d", nMonsterType, iAddMonsterCount, lpRoom->m_btDSNRound, nRoomIndex);

	int nEventMonsterType = 0;
	int iEventMonsterMaxNumber = 0;

	for (int i = 0; i < MAX_DSN_ROUND; i++)
	{
		if (this->m_DSNEventMonsterInfo[nRoomIndex][i].nRoundNum == btCurrentRound)
		{
			nEventMonsterType = this->m_DSNEventMonsterInfo[nRoomIndex][i].nMonsterType;
			iEventMonsterMaxNumber = this->m_DSNEventMonsterInfo[nRoomIndex][i].nMonsterMaxNumber;
			break;
		}
	}

	// the dump (and S12) takes the event box from the entry of the spawn counter; the port uses the round entry
	const DSN_MONSTER_INFO * lpEventInfo = &this->m_DSNEventMonsterInfo[nRoomIndex][btCurrentRound];
	int iEventMonsterCount = 0;

	for (int n = 0; n < MAX_DSN_MONSTER_REGEN_INFO; n++)
	{
		if (lpEventInfo->nRegenMapNumber != nMapNumber)
		{
			continue;
		}

		if (iEventMonsterMaxNumber <= iEventMonsterCount)
		{
			break;
		}

		int nResult = gObjAddMonster(nMapNumber);

		if (nResult < 0)
		{
			continue;
		}

		gObj[nResult].m_PosNum = n;
		DSNSetMonsterPosition(&gObj[nResult], nMapNumber, lpEventInfo);
		gObjSetMonster(nResult, nEventMonsterType);
		gObj[nResult].MaxRegenTime = 500;
		gObj[nResult].Dir = rand() % 8;
		gObj[nResult].m_ViewRange = 8;
		gObj[nResult].m_nDSNRoomIndexForMonster = nRoomIndex;
		gObj[nResult].m_nDSNRoundForMonster = btCurrentRound;
		iEventMonsterCount++;
	}

	g_Log.Add("[DevilSquareNormal][SetMonster] Add EventMonster Type:%d Count:%d Round:%d RoomIndex ==> %d", nEventMonsterType, iEventMonsterCount, lpRoom->m_btDSNRound, nRoomIndex);

	if (lpRoom->bGoblin == FALSE && (rand() % 100) < this->m_DSNEventMonsterRate[btCurrentRound].nRate)
	{
		int nResult = gObjAddMonster(nMapNumber);
		int nGoblinType = this->GetGoblinType(nRoomIndex);

		if (nGoblinType >= 0 && nResult >= 0)
		{
			gObj[nResult].m_PosNum = -1;
			DSNSetMonsterPosition(&gObj[nResult], nMapNumber, lpRoundInfo);
			gObjSetMonster(nResult, nGoblinType);
			gObj[nResult].MaxRegenTime = 500;
			gObj[nResult].Dir = rand() % 8;
			gObj[nResult].m_ViewRange = 8;
			gObj[nResult].m_nDSNRoomIndexForMonster = nRoomIndex;
			gObj[nResult].m_nDSNRoundForMonster = btCurrentRound;
			gObj[nResult].m_nChaosGoblinTeleportCnt = 0;
			lpRoom->bGoblin = TRUE;

			PMSG_DSN_REGEN_GOBLIN pMsg;
			PHeadSubSetB((LPBYTE)&pMsg, 0xDD, 0x08, sizeof(pMsg));

			for (int i = 0; i < MAX_DSN_USER; i++)
			{
				int nUserIndex = lpRoom->m_UserData[i].m_nIndex;

				if (ObjectMaxRange(nUserIndex) == true && DSN_MAP_RANGE(gObj[nUserIndex].MapNumber))
				{
					IOCP.DataSend(nUserIndex, (LPBYTE)&pMsg, pMsg.h.size);
				}
			}

			g_Log.Add("[DevilSquareNormal][SetMonster] Add Goblin Type:%d Round:%d X:%d Y:%d RoomIndex ==> %d",
				nGoblinType, lpRoom->m_btDSNRound, gObj[nResult].X, gObj[nResult].Y, nRoomIndex);
		}
	}

	return iEventMonsterCount + iAddMonsterCount;
}

int CDevilSquareNormal::Enter_DSN(int nIndex, BYTE btSlotNum, int nRoomIndex)	// dump 140334BB0
{
	if (this->m_bEnable == false)
	{
		g_Log.Add("[DevilSquareNormal] Enter Error: DSN is not active");
		return -1;
	}

	if (ObjectMaxRange(nIndex) == false)
	{
		g_Log.Add("[DevilSquareNormal] return %s %d", __FILE__, __LINE__);
		return -2;
	}

	LPOBJ lpObj = &gObj[nIndex];

	if (lpObj->Type != OBJ_USER)
	{
		g_Log.Add("[DevilSquareNormal] return %s %d", __FILE__, __LINE__);
		return -3;
	}

	DSN_ROOM_INFO * lpRoom = &this->m_DSRoomInfo[nRoomIndex];

	if (lpRoom->btState >= DSN_CUR_STATE_READY)
	{
		return -4;
	}

	int nDsnIndex = this->GetDsnIndex(nRoomIndex, nIndex);

	if (nDsnIndex != -1)
	{
		g_Log.Add("[DevilSquareNormal][Enter_DSN] Enter Error: Name:%s  DSNIndex Fail %d  RoomIndex ==> %d", lpObj->m_PlayerData->m_RealNameOfUBF, nDsnIndex, nRoomIndex);
		return -5;
	}

	BOOL bResult = FALSE;
	int nArrayIndex = -1;

	EnterCriticalSection(&this->m_critUserData);

	for (int i = 0; i < MAX_DSN_USER; i++)
	{
		DSN_USER * lpUser = &lpRoom->m_UserData[i];

		if (lpUser->m_nIndex != -1)
		{
			continue;
		}

		lpUser->m_btTeam = btSlotNum;
		lpUser->m_nIndex = nIndex;
		lpUser->m_bInDsn = TRUE;
		lpUser->m_bEnterOk = TRUE;
		lpRoom->m_nUserCount++;
		lpUser->m_nRoomIndex = nRoomIndex;

		if (lpObj->PartyNumber == -1)
		{
			lpUser->m_nPartyIdx = -1;
		}
		else if (lpObj->PartyNumber == lpRoom->m_PartyDataSave[btSlotNum].nPartyNo)
		{
			lpUser->m_nPartyIdx = lpObj->PartyNumber;
		}

		lpObj->m_nDSNIndex = i;
		memcpy(lpUser->szPlayerName, lpObj->Name, MAX_ACCOUNT_LEN + 1);
		memcpy(lpUser->szPlayerRealName, lpObj->m_PlayerData->m_RealNameOfUBF, MAX_ACCOUNT_LEN + 1);
		lpRoom->m_nTeamUserCount[btSlotNum]++;

		bResult = TRUE;
		nArrayIndex = i;

		g_Log.Add("[DevilSquareNormal][Enter_DSN][%s][%s][%s][%d] User Add UserCnt:[%d] DSNIndex:[%d] Team:%d RoomIndex ==> %d",
			lpObj->AccountID, lpObj->m_PlayerData->m_RealNameOfUBF, lpObj->Name, lpObj->m_PlayerData->m_nServerCodeOfHomeWorld,
			lpRoom->m_nUserCount, lpObj->m_nDSNIndex, (char)lpUser->m_btTeam, nRoomIndex);
		break;
	}

	this->LogUserAndPartyData("Enter_DSN", nRoomIndex);
	LeaveCriticalSection(&this->m_critUserData);

	if (nArrayIndex != -1 && nArrayIndex < MAX_DSN_USER)
	{
		memcpy(lpRoom->m_EnteredPlayerName[nArrayIndex].PlayerName, lpObj->Name, MAX_ACCOUNT_LEN + 1);
	}

	if (bResult == FALSE)
	{
		g_Log.Add("[DSN][Enter_DSN][%s][%s][%s][%d] Enter Fail, class : %d   RoomIndex ==> %d",
			lpObj->AccountID, lpObj->m_PlayerData->m_RealNameOfUBF, lpObj->Name, lpObj->m_PlayerData->m_nServerCodeOfHomeWorld, lpObj->Class, nRoomIndex);
		return -6;
	}

	lpRoom->m_PartyDataSave[btSlotNum].bEntered = true;

	g_Log.Add("[DSN][Enter_DSN][%s][%s][%s][%d] Enter Success, class : %d   RoomIndex ==> %d",
		lpObj->AccountID, lpObj->m_PlayerData->m_RealNameOfUBF, lpObj->Name, lpObj->m_PlayerData->m_nServerCodeOfHomeWorld, lpObj->Class, nRoomIndex);

	this->SendDSNState(DSN_CUR_STATE_NONE, nRoomIndex, nIndex);
	return 0;
}

BOOL CDevilSquareNormal::Leave_DSN(int nIndex, int nRoomIndex)	// dump 1403351C0
{
	if (ObjectMaxRange(nIndex) == false)
	{
		g_Log.Add("return %s %d", __FILE__, __LINE__);
		return FALSE;
	}

	if (nRoomIndex < 0 || nRoomIndex >= MAX_DSN_ROOM)
	{
		g_Log.Add("return %s %d", __FILE__, __LINE__);
		return FALSE;
	}

	int nDsnIndex = this->GetDsnIndex(nRoomIndex, nIndex);

	if (nDsnIndex < 0 || nDsnIndex >= MAX_DSN_USER)
	{
		return FALSE;
	}

	DSN_ROOM_INFO * lpRoom = &this->m_DSRoomInfo[nRoomIndex];
	LPOBJ lpObj = &gObj[nIndex];
	BYTE btTeam = lpRoom->m_UserData[nDsnIndex].m_btTeam;

	if (btTeam >= MAX_DSN_TEAM)
	{
		g_Log.Add("return %s %d", __FILE__, __LINE__);
		return FALSE;
	}

	if (lpRoom->bAllKickUser == TRUE)
	{
		g_Log.Add("[DevilSquareNormal][Leave_DSN][%s][%s][%s][%d] User Leave, All Kick user DSNIndex:[%d] RoomIndex ==> %d",
			lpObj->AccountID, lpObj->m_PlayerData->m_RealNameOfUBF, lpObj->Name, lpObj->m_PlayerData->m_nServerCodeOfHomeWorld, nDsnIndex, nRoomIndex);

		lpObj->m_nDSNIndex = -1;
		lpRoom->m_nUserCount--;

		if (lpRoom->m_nUserCount < 0)
		{
			lpRoom->m_nUserCount = 0;
		}

		return TRUE;
	}

	DSN_PARTY * lpParty = &lpRoom->m_PartyDataSave[btTeam];

	if (lpParty->nUserIndex[0] == nIndex && lpParty->bIsParty == true)
	{
		g_Log.Add("[DevilSquareNormal][Leave_DSN][%s][%s][%s][%d] Leave PartyLeader : Kick All PartyMember, TeamIndex:[%d], PartyUserName1:%s, PartyUserName2:%s, PartyUserName3:%s,PartyUserName4:%s, PartyUserName5:%s   RoomIndex ==> %d",
			lpObj->AccountID, lpObj->m_PlayerData->m_RealNameOfUBF, lpObj->Name, lpObj->m_PlayerData->m_nServerCodeOfHomeWorld, (char)lpParty->btTeamIndex,
			lpParty->szUserRealName[0], lpParty->szUserRealName[1], lpParty->szUserRealName[2], lpParty->szUserRealName[3], lpParty->szUserRealName[4], nRoomIndex);

		this->KickPartyMemberWithoutMe(nRoomIndex, btTeam, nIndex);
	}

	if (nIndex == lpRoom->m_UserData[nDsnIndex].m_nIndex && gObjIsConnected(nIndex) == TRUE)
	{
		this->ClearUserData(nRoomIndex, nDsnIndex);
		lpObj->m_nDSNIndex = -1;
		lpRoom->m_nUserCount--;

		g_Log.Add("[DevilSquareNormal][Leave_DSN][%s][%s][%s][%d] User Leave, UserCnt:[%d], DSNIndex:[%d] RoomIndex ==> %d",
			lpObj->AccountID, lpObj->m_PlayerData->m_RealNameOfUBF, lpObj->Name, lpObj->m_PlayerData->m_nServerCodeOfHomeWorld, lpRoom->m_nUserCount, nDsnIndex, nRoomIndex);
	}
	else
	{
		g_Log.Add("[DevilSquareNormal][Leave_DSN] Fail [%s][%s][%s][%d] User Leave, UserCnt:[%d], DSNIndex:[%d] RoomIndex ==> %d",
			lpObj->AccountID, lpObj->m_PlayerData->m_RealNameOfUBF, lpObj->Name, lpObj->m_PlayerData->m_nServerCodeOfHomeWorld, lpRoom->m_nUserCount, nDsnIndex, nRoomIndex);
	}

	gObjViewportListProtocolCreate(lpObj);
	lpObj->m_nDSNIndex = -1;

	this->LogUserAndPartyData("Leave_DSN", nRoomIndex);
	return TRUE;
}

BYTE CDevilSquareNormal::Find_EmptyPartySlot(int nRoomIndex, BYTE &btSlotNum)	// dump 1403356C0
{
	for (int i = 0; i < MAX_DSN_TEAM; i++)
	{
		if (this->m_DSRoomInfo[nRoomIndex].m_PartyDataSave[i].bUse == false)
		{
			btSlotNum = i;
			return 0;
		}
	}

	return -2;
}

// team slot of a party (all members) or of a solo user; [0] is the requester
BYTE CDevilSquareNormal::SetParty(int nRoomIndex, BYTE btSlotOrder, int nPartyIdx, int nUserIndex)	// dump 140335700
{
	if (btSlotOrder >= MAX_DSN_TEAM)
	{
		return -3;
	}

	DSN_PARTY * lpParty = &this->m_DSRoomInfo[nRoomIndex].m_PartyDataSave[btSlotOrder];

	if (lpParty->bUse == true)
	{
		return -4;
	}

	EnterCriticalSection(&this->m_criPartyData);

	lpParty->bRequest = true;
	lpParty->bUse = true;
	lpParty->bIsParty = nPartyIdx >= 0;
	lpParty->btRank = 1;

	int nSlot = 0;
	int nLastUserIndex = -1;

	for (int i = 0; i < MAX_USER_IN_PARTY + 1 && nSlot < 5; i++)
	{
		int nMemberIndex = nUserIndex;

		if (i > 0)	// members after the requester
		{
			if (nPartyIdx < 0)
			{
				break;
			}

			int nDBNumber = 0;
			gParty.GetIndexUser(gObj[nUserIndex].PartyNumber, i - 1, nMemberIndex, nDBNumber);

			if (ObjectMaxRange(nMemberIndex) == false || nMemberIndex == nLastUserIndex || nMemberIndex == nUserIndex)
			{
				continue;
			}

			nLastUserIndex = nMemberIndex;
		}

		LPOBJ lpMember = &gObj[nMemberIndex];

		lpParty->nUserIndex[nSlot] = nMemberIndex;
		memcpy(lpParty->szUserID[nSlot], lpMember->AccountID, MAX_ACCOUNT_LEN + 1);
		memcpy(lpParty->szUserName[nSlot], lpMember->Name, MAX_ACCOUNT_LEN + 1);
		memcpy(lpParty->szUserRealName[nSlot], lpMember->m_PlayerData->m_RealNameOfUBF, MAX_ACCOUNT_LEN + 1);
		lpParty->nUserServerCode[nSlot] = lpMember->m_PlayerData->m_nServerCodeOfHomeWorld;
		lpParty->nUserClass[nSlot] = lpMember->Class;
		lpParty->nUserLevel[nSlot] = lpMember->Level + lpMember->m_PlayerData->MasterLevel;
		lpParty->nTeamUserCount++;
		lpParty->nTotalLevel += lpParty->nUserLevel[nSlot];

		if (i > 0)
		{
			g_Log.Add("[DevilSquareNormal][SetParty] Team:%d  Name : %s , TeamUserCount : %d, RoomIndex : %d",
				btSlotOrder, lpMember->m_PlayerData->m_RealNameOfUBF, lpParty->nTeamUserCount, nRoomIndex);
		}

		nSlot++;
	}

	if (nPartyIdx >= 0)
	{
		lpParty->nPartyNo = nPartyIdx;
	}
	else
	{
		g_Log.Add("[DSN][SetParty] Team:%d  Name : %s , TeamUserCount : %d, RoomIndex : %d",
			btSlotOrder, gObj[nUserIndex].m_PlayerData->m_RealNameOfUBF, lpParty->nTeamUserCount, nRoomIndex);
	}

	LeaveCriticalSection(&this->m_criPartyData);

	this->LogUserAndPartyData("SetParty", nRoomIndex);
	return 0;
}

BYTE CDevilSquareNormal::DeleteParty(int nRoomIndex, int nPartyNumber)	// dump 140335F30
{
	if (nRoomIndex < 0 || nRoomIndex >= MAX_DSN_ROOM)
	{
		return 1;
	}

	BYTE btReturn = 1;
	EnterCriticalSection(&this->m_criPartyData);

	for (int i = 0; i < MAX_DSN_TEAM; i++)
	{
		if (this->m_DSRoomInfo[nRoomIndex].m_PartyDataSave[i].nPartyNo == nPartyNumber)
		{
			this->m_DSRoomInfo[nRoomIndex].m_PartyDataSave[i].Clear();
			btReturn = 0;
			break;
		}
	}

	LeaveCriticalSection(&this->m_criPartyData);

	this->LogUserAndPartyData("DeleteParty", nRoomIndex);
	return btReturn;
}

BYTE CDevilSquareNormal::DeletePartyForPartyArray(int nRoomIndex, int nArrayIndex)	// dump 1403360D0
{
	if (nArrayIndex < 0 || nArrayIndex >= MAX_DSN_TEAM || nRoomIndex < 0 || nRoomIndex >= MAX_DSN_ROOM)
	{
		g_Log.Add("return %s %d", __FILE__, __LINE__);
		return 1;
	}

	EnterCriticalSection(&this->m_criPartyData);
	this->m_DSRoomInfo[nRoomIndex].m_PartyDataSave[nArrayIndex].Clear();
	LeaveCriticalSection(&this->m_criPartyData);

	this->LogUserAndPartyData("DeletePartyForPartyArray", nRoomIndex);
	return 0;
}

int CDevilSquareNormal::GetRoomIndex(int nUserIndex)	// dump 1403362B0: room of any team slot of the user
{
	if (ObjectMaxRange(nUserIndex) == false)
	{
		g_Log.Add("return %s %d", __FILE__, __LINE__);
		return -1;
	}

	for (int k = 0; k < MAX_DSN_ROOM; k++)
	{
		for (int i = 0; i < MAX_DSN_TEAM; i++)
		{
			for (int n = 0; n < 5; n++)
			{
				if (this->m_DSRoomInfo[k].m_PartyDataSave[i].nUserIndex[n] == nUserIndex)
				{
					return k;
				}
			}
		}
	}

	return -1;
}

BYTE CDevilSquareNormal::Find_PartySlot(int nRoomIndex, int nPartyNumber, BYTE &btSlotNum)	// dump 140336360
{
	if (nPartyNumber < 0 || nRoomIndex < 0 || nRoomIndex >= MAX_DSN_ROOM)
	{
		return -1;
	}

	for (int i = 0; i < MAX_DSN_TEAM; i++)
	{
		if (this->m_DSRoomInfo[nRoomIndex].m_PartyDataSave[i].nPartyNo == nPartyNumber)
		{
			btSlotNum = i;
			return 0;
		}
	}

	return -2;
}

BYTE CDevilSquareNormal::Find_EmptyUserSlotCount(int nRoomIndex)	// dump 1403363B0: counts the used user slots
{
	if (nRoomIndex < 0 || nRoomIndex >= MAX_DSN_ROOM)
	{
		return 0;
	}

	BYTE btCount = 0;
	EnterCriticalSection(&this->m_critUserData);

	for (int i = 0; i < MAX_DSN_USER; i++)
	{
		if (ObjectMaxRange(this->m_DSRoomInfo[nRoomIndex].m_UserData[i].m_nIndex) == true)
		{
			btCount++;
		}
	}

	LeaveCriticalSection(&this->m_critUserData);
	return btCount;
}

BYTE CDevilSquareNormal::Find_PartySlotForSolo(int nRoomIndex, int nUserIndex, BYTE &btSlotNum)	// dump 140336450
{
	if (nRoomIndex < 0 || nRoomIndex >= MAX_DSN_ROOM)
	{
		g_Log.Add("return %s %d", __FILE__, __LINE__);
		return -1;
	}

	for (int i = 0; i < MAX_DSN_TEAM; i++)
	{
		if (this->m_DSRoomInfo[nRoomIndex].m_PartyDataSave[i].nUserIndex[0] == nUserIndex)
		{
			btSlotNum = i;
			return 0;
		}
	}

	return -2;
}

// before READY: drop the users that left or are not in the room map, and the teams nobody entered
void CDevilSquareNormal::CheckUsersOnConnect(int nRoomIndex)	// dump 1403364D0
{
	if (nRoomIndex < 0 || nRoomIndex >= MAX_DSN_ROOM)
	{
		g_Log.Add("return %s %d", __FILE__, __LINE__);
		return;
	}

	DSN_ROOM_INFO * lpRoom = &this->m_DSRoomInfo[nRoomIndex];

	EnterCriticalSection(&this->m_critUserData);
	lpRoom->m_nUserCount = 0;

	for (int i = 0; i < MAX_DSN_USER; i++)
	{
		int nIndex = lpRoom->m_UserData[i].m_nIndex;

		if (nIndex == -1)
		{
			continue;
		}

		if (gObjIsConnected(nIndex) == FALSE || gObj[nIndex].MapNumber != this->GetMapNumber(nRoomIndex))
		{
			gObj[nIndex].m_nDSNIndex = -1;
			this->ClearUserData(nRoomIndex, i);
			continue;
		}

		lpRoom->m_nUserCount++;
	}

	for (int i = 0; i < MAX_DSN_TEAM; i++)
	{
		if (lpRoom->m_PartyDataSave[i].bEntered == false)
		{
			lpRoom->m_PartyDataSave[i].Clear();
		}
	}

	LeaveCriticalSection(&this->m_critUserData);
}

// regen of a dead monster: entries with Respawn 0 and the goblin are deleted (dump CDevilSquareNormal::DSNMonsterRegen)
void CDevilSquareNormal::DSNMonsterRegen(LPOBJ lpObj)
{
	if (lpObj == NULL)
	{
		g_Log.Add("return %s %d", __FILE__, __LINE__);
		return;
	}

	if (lpObj->Class == 0xFFFF)
	{
		g_Log.Add("[DevilSquareNormal][DSNMonsterRegen] [%d] Invalid MonterClass", lpObj->Class);
		return;
	}

	for (int k = 0; k < MAX_DSN_ROOM; k++)
	{
		for (int i = 0; i < MAX_DSN_ROUND; i++)
		{
			if ((this->m_DSNEventMonsterInfo[k][i].nMonsterType == lpObj->Class && this->m_DSNEventMonsterInfo[k][i].btAttribute == 0) ||
				(this->m_DSNMonsterInfo[k][i].nMonsterType == lpObj->Class && this->m_DSNMonsterInfo[k][i].btAttribute == 0))
			{
				gObjDel(lpObj->m_Index);
				return;
			}
		}
	}

	if (this->IsGoblinMonster(lpObj->Class) == TRUE)
	{
		gObjDel(lpObj->m_Index);
		return;
	}

	gObjSetMonster(lpObj->m_Index, lpObj->Class);
	lpObj->DieRegen = 0;
	gObjMonsterHitDamageInit(lpObj);
	gObjMonsterRegen(lpObj);
	CreateFrustrum(lpObj->X, lpObj->Y, lpObj->m_Index);
	lpObj->MaxRegenTime = 1000;

	g_Log.Add("[DevilSquareNormal][DSNMonsterRegen] Monter Regen [%d][%d,%d]", lpObj->Class, lpObj->X, lpObj->Y);
}

BYTE CDevilSquareNormal::GetUserTeam(int nIndex)	// dump 1403367B0
{
	if (ObjectMaxRange(nIndex) == false)
	{
		g_Log.Add("return %s %d", __FILE__, __LINE__);
		return 0xFF;
	}

	for (int i = 0; i < MAX_DSN_ROOM; i++)
	{
		for (int k = 0; k < MAX_DSN_USER; k++)
		{
			if (this->m_DSRoomInfo[i].m_UserData[k].m_nIndex == nIndex && gObj[nIndex].Connected > PLAYER_LOGGED)
			{
				return this->m_DSRoomInfo[i].m_UserData[k].m_btTeam;
			}
		}
	}

	return 0xFF;
}

void CDevilSquareNormal::DSNUserDie(LPOBJ lpObj)	// dump 140336890 (gObjUserDie)
{
	int nRoomIndex = this->GetRoomIndex(lpObj->m_Index);

	if (nRoomIndex < 0 || nRoomIndex >= MAX_DSN_ROOM)
	{
		return;
	}

	if (this->GetDsnIndex(nRoomIndex, lpObj->m_Index) == -1)
	{
		return;
	}

	int nDsnIndex = lpObj->m_nDSNIndex;

	if (nDsnIndex < 0 || nDsnIndex >= MAX_DSN_USER)
	{
		return;
	}

	DSN_ROOM_INFO * lpRoom = &this->m_DSRoomInfo[nRoomIndex];

	if (lpRoom->m_UserData[nDsnIndex].m_nIndex != lpObj->m_Index || gObjIsConnected(lpObj->m_Index) == FALSE)
	{
		return;
	}

	BYTE btTeam = lpRoom->m_UserData[nDsnIndex].m_btTeam;

	if (btTeam < MAX_DSN_TEAM)
	{
		lpRoom->m_nTeamUserCount[btTeam]--;
	}

	lpObj->m_nDSNIndex = -1;
	lpRoom->m_nUserCount--;

	this->GD_Req_SaveDSNNormal_RewardInfomation_UBF(lpObj->m_Index);

	g_Log.Add("[DevilSquareNormal][DSNUserDie][%s][%s][%s][%d] UserDie   RoomIndex ==> %d",
		lpObj->AccountID, lpObj->m_PlayerData->m_RealNameOfUBF, lpObj->Name, lpObj->m_PlayerData->m_nServerCodeOfHomeWorld, nRoomIndex);
}

// team points: Point / 10 * (10 - members) + Point / members
void CDevilSquareNormal::MonsterKillPointCalc(int nIndex, int nTargetIndex, int nPoint)	// dump 140336990 (gObjLifeCheck)
{
	if (ObjectMaxRange(nIndex) == false)
	{
		g_Log.Add("return %s %d", __FILE__, __LINE__);
		return;
	}

	if (ObjectMaxRange(nTargetIndex) == false)
	{
		g_Log.Add("return %s %d", __FILE__, __LINE__);
		return;
	}

	int nRoomIndex = this->GetRoomIndex(nIndex);
	BYTE btTeam = this->GetUserTeam(nIndex);

	if (nRoomIndex < 0 || nRoomIndex >= MAX_DSN_ROOM || btTeam >= MAX_DSN_TEAM)
	{
		return;
	}

	DSN_PARTY * lpParty = &this->m_DSRoomInfo[nRoomIndex].m_PartyDataSave[btTeam];

	if (lpParty->nTeamUserCount <= 0)	// the dump divides without the check
	{
		return;
	}

	nPoint = nPoint / 10 * (10 - lpParty->nTeamUserCount) + nPoint / lpParty->nTeamUserCount;
	lpParty->nPoint += nPoint;

	g_Log.Add("[DevilSquareNormal][MonsterKill][%s][%s][%s][%d] MonsterType:%d, KillPoint:%d,  team:%d, CurrentTeamTotalPoint: %d RoomIndex:%d",
		gObj[nIndex].AccountID, gObj[nIndex].m_PlayerData->m_RealNameOfUBF, gObj[nIndex].Name, gObj[nIndex].m_PlayerData->m_nServerCodeOfHomeWorld,
		gObj[nTargetIndex].Class, nPoint, btTeam, lpParty->nPoint, nRoomIndex);
}

int CDevilSquareNormal::MonsterKillPoint(LPOBJ lpTargetObj)	// dump 140336B20
{
	if (lpTargetObj == NULL)
	{
		return 0;
	}

	int nRoomIndex = lpTargetObj->m_nDSNRoomIndexForMonster;
	int nRoundIndex = lpTargetObj->m_nDSNRoundForMonster;

	if (nRoomIndex < 0 || nRoomIndex >= MAX_DSN_ROOM || nRoundIndex < 0 || nRoundIndex >= MAX_DSN_ROUND)
	{
		return 0;
	}

	if (this->m_DSNMonsterInfo[nRoomIndex][nRoundIndex].nMonsterType == lpTargetObj->Class)
	{
		return this->m_DSNMonsterInfo[nRoomIndex][nRoundIndex].nMonsterPoint;
	}

	if (this->m_DSNEventMonsterInfo[nRoomIndex][nRoundIndex].nMonsterType == lpTargetObj->Class)
	{
		return this->m_DSNEventMonsterInfo[nRoomIndex][nRoundIndex].nMonsterPoint;
	}

	return 0;
}

void CDevilSquareNormal::Send_DSN_PlayState(int nRoomIndex, BYTE btTeam)	// dump 140336B90
{
	if (nRoomIndex < 0 || nRoomIndex >= MAX_DSN_ROOM || btTeam >= MAX_DSN_TEAM)
	{
		return;
	}

	DSN_ROOM_INFO * lpRoom = &this->m_DSRoomInfo[nRoomIndex];

	if (lpRoom->m_nRemainTimeMSec < 0)
	{
		lpRoom->m_nRemainTimeMSec = 0;
	}

	this->NotExistEventMapScoreZero(nRoomIndex);

	PMSG_DSN_PLAY_STATE pMsg;
	memset(&pMsg, 0, sizeof(pMsg));

	for (int i = 0; i < MAX_DSN_TEAM; i++)
	{
		pMsg.nTeamPoint[i] = lpRoom->m_PartyDataSave[i].nPoint;
	}

	pMsg.btMyTeam = btTeam;
	pMsg.wRemainSec = lpRoom->m_nRemainTimeMSec / 1000;
	PHeadSubSetB((LPBYTE)&pMsg, 0xDD, 0x05, sizeof(pMsg));

	for (int i = 0; i < MAX_DSN_USER; i++)
	{
		DSN_USER * lpUser = &lpRoom->m_UserData[i];
		int nUserIndex = lpUser->m_nIndex;

		if (nUserIndex == -1 || gObj[nUserIndex].Connected <= PLAYER_LOGGED || lpUser->m_btTeam != btTeam)
		{
			continue;
		}

		if (DSN_MAP_RANGE(gObj[nUserIndex].MapNumber) && strcmp(gObj[nUserIndex].Name, lpUser->szPlayerName) == 0)
		{
			IOCP.DataSend(nUserIndex, (LPBYTE)&pMsg, pMsg.h.size);
		}
	}
}

void CDevilSquareNormal::SendDSNResult(int nRoomIndex)	// dump 140336E00
{
	DSN_ROOM_INFO * lpRoom = &this->m_DSRoomInfo[nRoomIndex];

	this->NotExistEventMapScoreZero(nRoomIndex);

	PMSG_DSN_RESULT pMsg;
	memset(&pMsg, 0, sizeof(pMsg));
	pMsg.nRoomIndex = nRoomIndex;

	for (int i = 0; i < MAX_DSN_TEAM; i++)
	{
		pMsg.nTeamPoint[i] = lpRoom->m_PartyDataSave[i].nPoint;

		g_Log.Add("[DevilSquareNormal][SendDSNResult] LeaderName: %s Team:%d Point: %d RoomIndex : %d",
			lpRoom->m_PartyDataSave[i].szUserRealName[0], (char)lpRoom->m_PartyDataSave[i].btTeamIndex, lpRoom->m_PartyDataSave[i].nPoint, nRoomIndex);
	}

	PHeadSubSetB((LPBYTE)&pMsg, 0xDD, 0x06, sizeof(pMsg));

	for (int i = 0; i < MAX_DSN_USER; i++)
	{
		int nUserIndex = lpRoom->m_UserData[i].m_nIndex;

		if (ObjectMaxRange(nUserIndex) == false || gObj[nUserIndex].Connected <= PLAYER_LOGGED || !DSN_MAP_RANGE(gObj[nUserIndex].MapNumber))
		{
			continue;
		}

		if (strcmp(gObj[nUserIndex].Name, lpRoom->m_UserData[i].szPlayerName) == 0)
		{
			IOCP.DataSend(nUserIndex, (LPBYTE)&pMsg, pMsg.h.size);
			g_Log.Add("[DevilSquareNormal][SendDSNResult] DSN Result Send - UserIndex:%d, Team:%d", nUserIndex, (char)lpRoom->m_UserData[i].m_btTeam);
		}
	}

	for (int i = 0; i < MAX_DSN_TEAM; i++)
	{
		DSN_PARTY * lpParty = &lpRoom->m_PartyDataSave[i];

		if (lpParty->bUse == false)
		{
			continue;
		}

		g_Log.Add("[DevilSquareNormal][SendDSNResult] - [%s][%s][%s][%d] / [%s][%s][%s][%d] / [%s][%s][%s][%d] / [%s][%s][%s][%d] /[%s][%s][%s][%d]  DSN Team Result - Point : %d",
			lpParty->szUserID[0], lpParty->szUserRealName[0], lpParty->szUserName[0], lpParty->nUserServerCode[0],
			lpParty->szUserID[1], lpParty->szUserRealName[1], lpParty->szUserName[1], lpParty->nUserServerCode[1],
			lpParty->szUserID[2], lpParty->szUserRealName[2], lpParty->szUserName[2], lpParty->nUserServerCode[2],
			lpParty->szUserID[3], lpParty->szUserRealName[3], lpParty->szUserName[3], lpParty->nUserServerCode[3],
			lpParty->szUserID[4], lpParty->szUserRealName[4], lpParty->szUserName[4], lpParty->nUserServerCode[4],
			lpParty->nPoint);
	}

	this->LogUserAndPartyData("SendDSNResult", nRoomIndex);
}

int CDevilSquareNormal::GetGoblinType(int nRoomIndex)	// dump 140337270
{
	switch (nRoomIndex)
	{
		case 0:	return 709;
		case 1:	return 710;
		case 2:	return 711;
		case 3:	return 712;
	}

	return -1;
}

// the Chaos Goblin drops its monster bag (ItemBags, monster class) to the max hit user (dump 1403372B0, gObjMonsterDieGiveItem)
void CDevilSquareNormal::SearchDSNDropMonsterItem(int iMonsterIndex, int iMaxHitUserIndex)
{
	if (ObjectMaxRange(iMonsterIndex) == false || ObjectMaxRange(iMaxHitUserIndex) == false)
	{
		return;
	}

	LPOBJ lpMonster = &gObj[iMonsterIndex];
	LPOBJ lpUser = &gObj[iMaxHitUserIndex];

	if (this->IsGoblinMonster(lpMonster->Class) == FALSE)
	{
		return;
	}

	CItem Item;
	time_t Duration = 0;

	if (g_BagManager.GetItemFromBag(iMaxHitUserIndex, BAG_MONSTER, lpMonster->Class, iMonsterIndex, false, Item, Duration) == 0)
	{
		return;
	}

	ItemCreate(iMaxHitUserIndex, lpUser->MapNumber, lpUser->X, lpUser->Y, Item.m_Type, Item.m_Level, Item.m_Durability, Item.m_Option1,
		Item.m_Option2, Item.m_Option3, iMaxHitUserIndex, Item.m_NewOption, Item.m_SetOption, Duration, Item.m_SocketOption, Item.m_BonusSocketOption);

	g_Log.Add("[DevilSquareNormal] Monster Dropped DevilSquare Item to [%s][%s][%s] (%d)(Item:%s)",
		lpUser->AccountID, lpUser->Name, lpUser->m_PlayerData->m_RealNameOfUBF, iMonsterIndex, ItemAttribute[Item.m_Type].Name);
}

BOOL CDevilSquareNormal::IsGoblinMonster(int nClass)	// dump 1403374C0
{
	return (nClass >= 709 && nClass <= 712) ? TRUE : FALSE;
}

// gObjMonsterStateProc aMsgCode 0 (dump inline): the goblin teleports once per ChaosGoblinTeleportSettings rule whose
// Number is the teleport count and MinimumHP >= life, then flees from the attacker
void CDevilSquareNormal::ChaosGoblinTeleport(LPOBJ lpObj, int aTargetIndex)
{
	if (ObjectMaxRange(aTargetIndex) == false || gObj[aTargetIndex].Live != TRUE || gObj[aTargetIndex].m_State != 2)
	{
		return;
	}

	BOOL bTeleport = FALSE;

	for (int i = 0; i < this->m_iGoblinTeleportRuleCount; i++)
	{
		if (lpObj->m_nChaosGoblinTeleportCnt == this->m_GoblinTeleportRule[i].nTeleportCount && lpObj->Life <= (double)this->m_GoblinTeleportRule[i].nMinimumHP)
		{
			lpObj->m_nChaosGoblinTeleportCnt++;
			bTeleport = TRUE;
			break;
		}
	}

	if (bTeleport == TRUE)
	{
		BYTE btX = lpObj->X;
		BYTE btY = lpObj->Y;

		if (gObjGetRandomFreeLocation(lpObj->MapNumber, btX, btY, 8, 8, 30) == TRUE)
		{
			PMSG_MAGICATTACK_RESULT pAttack;
			PHeadSetBE((LPBYTE)&pAttack, S2C_MAGIC_ATTACK, sizeof(pAttack));
			pAttack.SourceNumberH = HIBYTE(lpObj->m_Index);
			pAttack.SourceNumberL = LOBYTE(lpObj->m_Index);
			pAttack.MagicNumberH = HIBYTE(AT_SKILL_TELEPORT);
			pAttack.MagicNumberL = LOBYTE(AT_SKILL_TELEPORT);
			pAttack.TargetNumberH = HIBYTE(lpObj->m_Index);
			pAttack.TargetNumberL = LOBYTE(lpObj->m_Index);
			GSProtocol.MsgSendV2(lpObj, (LPBYTE)&pAttack, pAttack.h.size);

			g_Log.Add("[%s] Warp [%d,%d] -> [%d,%d]", lpObj->Name, lpObj->X, lpObj->Y, btX, btY);
			gObjTeleportMagicUse(lpObj->m_Index, btX, btY);
		}
	}

	lpObj->m_ActState.Emotion = 2;
	lpObj->m_ActState.EmotionCount = 10;
	lpObj->TargetNumber = aTargetIndex;
}

// rank by points, then total level, then lower team index
void CDevilSquareNormal::CalcRank(int nRoomIndex)	// dump 1403374E0
{
	DSN_ROOM_INFO * lpRoom = &this->m_DSRoomInfo[nRoomIndex];

	for (int i = 0; i < MAX_DSN_TEAM; i++)
	{
		DSN_PARTY * lpParty = &lpRoom->m_PartyDataSave[i];

		if (lpParty->bUse == false)
		{
			continue;
		}

		for (int j = 0; j < MAX_DSN_TEAM; j++)
		{
			DSN_PARTY * lpOther = &lpRoom->m_PartyDataSave[j];

			if (lpParty->nPoint < lpOther->nPoint ||
				(lpParty->nPoint == lpOther->nPoint && (lpParty->nTotalLevel < lpOther->nTotalLevel ||
				(lpParty->nTotalLevel == lpOther->nTotalLevel && lpParty->btTeamIndex > lpOther->btTeamIndex))))
			{
				lpParty->btRank++;
			}
		}
	}

	for (int i = 0; i < MAX_DSN_TEAM; i++)
	{
		if (lpRoom->m_PartyDataSave[i].btRank != 0xFF)
		{
			g_Log.Add("[DevilSquareNormal][RANKING_INFO] DSN Rank -  Team:%d ,PartyLeaderName:%s, Rank:%d, Point:%d RoomIndex:%d",
				i, lpRoom->m_PartyDataSave[i].szUserRealName[0], lpRoom->m_PartyDataSave[i].btRank, lpRoom->m_PartyDataSave[i].nPoint, nRoomIndex);
		}
	}
}

// UBF reward type (BattleCore.xml TormentedSquareBattle 5..14) by room, rank and the users at the start of round 1
void CDevilSquareNormal::GiveRewardItem(int nRoomIndex)	// dump 1403376A0
{
	DSN_ROOM_INFO * lpRoom = &this->m_DSRoomInfo[nRoomIndex];

	this->CalcRank(nRoomIndex);

	for (int i = 0; i < MAX_DSN_TEAM; i++)
	{
		DSN_PARTY * lpParty = &lpRoom->m_PartyDataSave[i];

		if (lpParty->bUse == false || lpParty->nPoint <= 0)
		{
			continue;
		}

		int nRank = lpParty->btRank;
		int nDiff = (BYTE)lpRoom->m_nUserCountForRewardCalc - nRank;
		int nValue = (nDiff != 0) ? nRoomIndex + 2 * nDiff / 13 : nRoomIndex;
		BYTE btRewardType = nValue + ((nRoomIndex > 0) ? 7 : 4) + ((nRank == 1) ? 1 : 0) + 1;

		if (btRewardType > MAX_UBF_REWARD_TYPE)
		{
			btRewardType = MAX_UBF_REWARD_TYPE;
		}

		for (int n = 0; n < 5; n++)
		{
			int nUserIndex = lpParty->nUserIndex[n];

			if (ObjectMaxRange(nUserIndex) == true && gObjIsConnected(nUserIndex) != FALSE && DSN_MAP_RANGE(gObj[nUserIndex].MapNumber))
			{
				g_UnityBattleField.GDReqSaveRewardInfoOfUnityBattleField(g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE, nUserIndex, UBF_REWARD_KIND_DSN, btRewardType, 1);
			}
		}
	}
}

// takes the goblin boxes (TormentedSquareBattle rewards 1..4) out of the inventory and saves them as UBF rewards
void CDevilSquareNormal::GD_Req_SaveDSNNormal_RewardInfomation_UBF(int nIndex)	// dump 140337950
{
	if (ObjectMaxRange(nIndex) == false || gObjIsConnected(nIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpObj = &gObj[nIndex];
	int nRewardCount[4] = { 0, 0, 0, 0 };

	for (int x = 0; x < INVENTORY_SIZE; x++)
	{
		if (lpObj->pInventory[x].IsItem() != TRUE)
		{
			continue;
		}

		for (int nType = 0; nType < 4; nType++)
		{
			if (lpObj->pInventory[x].m_Type == g_UnityBattleField.GetRewardItemCode(UBF_REWARD_KIND_DSN, nType + 1))
			{
				gObjInventoryItemSet(nIndex, x, 0xFF);
				gObjInventoryDeleteItem(nIndex, x);
				GSProtocol.GCInventoryItemDeleteSend(nIndex, x, 1);
				nRewardCount[nType]++;
			}
		}
	}

	g_Log.Add("[DevilSquareNormal][GD_CountAndDeleteRewardItem][%s][%s][%s] Save Requested Reward ItemCount To DB, iDSN_Reward_Type_1:%d, iDSN_Reward_Type_2:%d, iDSN_Reward_Type_3:%d, iDSN_Reward_Type_4:%d",
		lpObj->AccountID, lpObj->m_PlayerData->m_RealNameOfUBF, lpObj->Name, nRewardCount[0], nRewardCount[1], nRewardCount[2], nRewardCount[3]);

	for (int nType = 0; nType < 4; nType++)
	{
		if (nRewardCount[nType] <= 0)
		{
			continue;
		}

		int iItemCode = g_UnityBattleField.GetRewardItemCode(UBF_REWARD_KIND_DSN, nType + 1);
		char szText[256];

		sprintf(szText, Lang.GetText(gObj[nIndex].m_iLangID, 720), nRewardCount[nType], (iItemCode >= 0 && iItemCode < MAX_ITEMS) ? ItemAttribute[iItemCode].Name : "");
		GSProtocol.GCServerMsgStringSend(szText, nIndex, 1);
		g_UnityBattleField.GDReqSaveRewardInfoOfUnityBattleField(TRUE, nIndex, UBF_REWARD_KIND_DSN, nType + 1, nRewardCount[nType]);
	}
}

// other servers: only the doors notices of room 0 (dump 140337DD0)
void CDevilSquareNormal::Proc_NormalServer_SendNoti(ULONGLONG dwCurTime)
{
	if (this->m_bEnable == false)
	{
		return;
	}

	DSN_ROOM_INFO * lpRoom = &this->m_DSRoomInfo[0];
	ULONGLONG dwTickMSec = dwCurTime - lpRoom->m_dwTickCount;

	int nMinuteOfDay = 0;
	ULONGLONG dwCurTimeSec = DSNGetDayMSec(&nMinuteOfDay);

	if (lpRoom->bNotiBeforeEnterRamin5Minute == FALSE)
	{
		for (int nScheduleCnt = 0; nScheduleCnt < MAX_DSN_OPEN_SCHEDULE_INFO; nScheduleCnt++)
		{
			if (this->m_DSNOpenSchedule[nScheduleCnt].nHour == -1 || this->m_DSNOpenSchedule[nScheduleCnt].nMinute == -1)
			{
				continue;
			}

			ULONGLONG dwBattleStartTime = 60000 * (this->m_DSNOpenSchedule[nScheduleCnt].nMinute + 60 * this->m_DSNOpenSchedule[nScheduleCnt].nHour);

			if (dwCurTimeSec + 60000 * this->m_DSNTimeRuleInfo.nCommentTime < dwBattleStartTime || dwCurTimeSec >= dwBattleStartTime)
			{
				continue;
			}

			lpRoom->m_nRemainTimeMin = this->m_DSNTimeRuleInfo.nCommentTime;
			this->SendAllUserNotice(660, lpRoom->m_nRemainTimeMin);

			g_Log.Add("[DevilSquareNormal] Open Door after %d minutes", lpRoom->m_nRemainTimeMin);
			lpRoom->m_nRemainTimeMin++;
			lpRoom->bNotiBeforeEnterRamin5Minute = TRUE;
			break;
		}
	}

	if (lpRoom->bNotiBeforeEnterRamin5Minute != TRUE)
	{
		return;
	}

	if (lpRoom->m_dwNextTimeMin > dwCurTimeSec + 60000)
	{
		lpRoom->m_dwNextTimeMin = dwCurTimeSec + 60000;
	}

	if (lpRoom->m_dwNextTimeMin < dwCurTimeSec)
	{
		lpRoom->m_dwNextTimeMin = dwCurTimeSec + 60000;
		lpRoom->m_nRemainTimeMin--;
		lpRoom->m_nRemainTimeMSec = 60000 * lpRoom->m_nRemainTimeMin;

		if (lpRoom->m_nRemainTimeMin <= this->m_DSNTimeRuleInfo.nBeforeEnterMinute && lpRoom->m_nRemainTimeMin > 0)
		{
			this->SendAllUserNotice(661, lpRoom->m_nRemainTimeMin);
			g_Log.Add("[DevilSquareNormal] Close Door after %d minutes", lpRoom->m_nRemainTimeMin);
		}
	}

	if (dwTickMSec >= 1000)
	{
		if (lpRoom->m_nRemainTimeMSec > 0)
		{
			lpRoom->m_nRemainTimeMSec -= (int)dwTickMSec;
		}

		lpRoom->m_dwTickCount = dwCurTime;

		if (lpRoom->m_nRemainTimeMin <= this->m_DSNTimeRuleInfo.nBeforeEnterMinute && lpRoom->m_nRemainTimeMSec > 5000 && lpRoom->bEntrance == FALSE)
		{
			lpRoom->bEntrance = TRUE;
			g_Log.Add("[DevilSquareNormal] Door Opened");
		}

		if (lpRoom->m_nRemainTimeMSec <= 5000 && lpRoom->bEntrance == TRUE)
		{
			lpRoom->bEntrance = FALSE;

			TNotice::AllSendNoticeLang(0, 662);

			g_Log.Add("[DevilSquareNormal] Door Closed");
		}
	}

	if (lpRoom->m_nRemainTimeMin <= 0 && lpRoom->m_nRemainTimeMSec <= 0)
	{
		lpRoom->Clear();
		g_Log.Add("[DevilSquareNormal][Proc_DSNState_None] SetState NONE");
	}
}

// the leader left the event: every member of the team still in the room goes back with DD:01 result 1
void CDevilSquareNormal::KickPartyMember(int nRoomIndex, BYTE btTeamIndex)	// dump 1403383E0
{
	this->KickPartyMemberWithoutMe(nRoomIndex, btTeamIndex, -1);
}

// dump 140338560 does not skip nIndex; the port skips it as S12: Leave_DSN runs from gObjMoveGate before the map
// changes, so moving the leaving leader again would enter Leave_DSN again
void CDevilSquareNormal::KickPartyMemberWithoutMe(int nRoomIndex, BYTE btTeamIndex, int nIndex)
{
	if (btTeamIndex >= MAX_DSN_TEAM)
	{
		g_Log.Add("return %s %d", __FILE__, __LINE__);
		return;
	}

	if (nRoomIndex < 0 || nRoomIndex >= MAX_DSN_ROOM)
	{
		g_Log.Add("return %s %d", __FILE__, __LINE__);
		return;
	}

	if (nIndex != -1 && ObjectMaxRange(nIndex) == false)
	{
		g_Log.Add("return %s %d", __FILE__, __LINE__);
		return;
	}

	PMSG_ANS_DSN_ENTER pResult;
	PHeadSubSetB((LPBYTE)&pResult, 0xDD, 0x01, sizeof(pResult));
	memset(pResult.Name, 0, sizeof(pResult.Name));

	for (int i = 0; i < MAX_DSN_USER; i++)
	{
		int nUserIndex = this->m_DSRoomInfo[nRoomIndex].m_UserData[i].m_nIndex;

		if (ObjectMaxRange(nUserIndex) == false || this->m_DSRoomInfo[nRoomIndex].m_UserData[i].m_btTeam != btTeamIndex)
		{
			continue;
		}

		if (nUserIndex == nIndex || gObj[nUserIndex].Connected <= PLAYER_LOGGED || gObj[nUserIndex].MapNumber != this->GetMapNumber(nRoomIndex))
		{
			continue;
		}

		this->GD_Req_SaveDSNNormal_RewardInfomation_UBF(nUserIndex);
		gObjMoveGate(nUserIndex, 333);
		gObj[nUserIndex].m_Change = -1;
		gObjViewportListProtocolCreate(&gObj[nUserIndex]);

		pResult.btResult = DSN_ENTER_ERROR_NOPARTY;
		IOCP.DataSend(nUserIndex, (LPBYTE)&pResult, pResult.h.size);
	}
}

void CDevilSquareNormal::NotExistEventMapScoreZero(int nRoomIndex)	// dump 1403386F0: a team with nobody in 103..106 loses its points
{
	for (int j = 0; j < MAX_DSN_TEAM; j++)
	{
		DSN_PARTY * lpParty = &this->m_DSRoomInfo[nRoomIndex].m_PartyDataSave[j];
		BOOL bOutPlayer = TRUE;

		for (int n = 0; n < 5; n++)
		{
			int nUserIndex = lpParty->nUserIndex[n];

			if (ObjectMaxRange(nUserIndex) == true && DSN_MAP_RANGE(gObj[nUserIndex].MapNumber))
			{
				bOutPlayer = FALSE;
			}
		}

		if (bOutPlayer == TRUE)
		{
			lpParty->nPoint = 0;
		}
	}
}

int CDevilSquareNormal::GetDsnIndex(int nRoomIndex, int nUserIndex)	// dump 140338940: room -1 searches every room
{
	if (ObjectMaxRange(nUserIndex) == false)
	{
		return -1;
	}

	int nDsnIndex = -1;
	EnterCriticalSection(&this->m_critUserData);

	if (nRoomIndex >= 0 && nRoomIndex < MAX_DSN_ROOM)
	{
		for (int i = 0; i < MAX_DSN_USER; i++)
		{
			if (this->m_DSRoomInfo[nRoomIndex].m_UserData[i].m_nIndex == nUserIndex)
			{
				nDsnIndex = i;
				break;
			}
		}
	}
	else
	{
		for (int i = 0; i < MAX_DSN_ROOM; i++)
		{
			for (int j = 0; j < MAX_DSN_USER; j++)
			{
				if (this->m_DSRoomInfo[i].m_UserData[j].m_nIndex == nUserIndex)
				{
					nDsnIndex = j;
					break;
				}
			}
		}
	}

	LeaveCriticalSection(&this->m_critUserData);
	return nDsnIndex;
}

// DD:01 result to the party members in Loren Market (dump 140618F80)
int CDevilSquareNormal::SendDSNPartyResultMsg(int nPartyNumber, PMSG_ANS_DSN_ENTER * lpResult)
{
	if (gParty.IsParty(nPartyNumber) == FALSE)
	{
		return -1;
	}

	int nTempUserIndex = -1;

	for (int nPartyCnt = 0; nPartyCnt < MAX_USER_IN_PARTY; nPartyCnt++)
	{
		int nUserIndex = gParty.m_PartyS[nPartyNumber].Number[nPartyCnt];

		if (ObjectMaxRange(nUserIndex) == false || nUserIndex == nTempUserIndex || gObj[nUserIndex].MapNumber != MAP_INDEX_LORENMARKET)
		{
			continue;
		}

		IOCP.DataSend(nUserIndex, (LPBYTE)lpResult, lpResult->h.size);

		if (lpResult->btResult == DSN_ENTER_ERROR_OK)
		{
			g_Log.Add("[DevilSquareNormal][CGReqDSNEnter][%s][%s][%s][%d] Request DSN Enter Success And Ask To Party Member",
				gObj[nUserIndex].AccountID, gObj[nUserIndex].m_PlayerData->m_RealNameOfUBF, gObj[nUserIndex].Name, gObj[nUserIndex].m_PlayerData->m_nServerCodeOfHomeWorld);
		}

		nTempUserIndex = nUserIndex;
	}

	return 0;
}

BYTE CDevilSquareNormal::EnterDSNCheckUser(int nIndex, int nRoomIndex)	// dump 140619340
{
	LPOBJ lpObj = &gObj[nIndex];
	int nLevel = lpObj->Level + lpObj->m_PlayerData->MasterLevel;

	if (nLevel < this->m_DSNUnitInfo[nRoomIndex].nDSNEnterLevelMin || nLevel > this->m_DSNUnitInfo[nRoomIndex].nDSNEnterLevelMax)
	{
		return DSN_ENTER_ERROR_PARTYERROR;
	}

	if (lpObj->m_IfState.use == 1 && lpObj->m_IfState.type != 12)
	{
		return DSN_ENTER_ERROR_USINGINTERFACE;
	}

	if (lpObj->m_PK_Level >= 4)
	{
		return DSN_ENTER_ERROR_PKMAN;
	}

	if (gObjDuelCheck(lpObj) == TRUE)
	{
		return DSN_ENTER_ERROR_DUELLING;
	}

	if (lpObj->m_PlayerData->lpGuild != NULL && lpObj->m_PlayerData->lpGuild->WarState == 1)
	{
		return DSN_ENTER_ERROR_GUILDWAR;
	}

	return DSN_ENTER_ERROR_OK;
}

// C1 DD:01: the party leader (all members checked) or a solo user takes a team slot of the room; the members answer DD:02
void CDevilSquareNormal::CGReqDSNEnter(PMSG_REQ_DSN_ENTER * lpMsg, int nIndex)	// dump 140617D70
{
	if (ObjectMaxRange(nIndex) == false)
	{
		g_Log.Add("return %s %d", __FILE__, __LINE__);
		return;
	}

	int nRoomIndex = lpMsg->nRoomIndex;

	if (nRoomIndex < 0 || nRoomIndex >= MAX_DSN_ROOM)
	{
		g_Log.Add("return %s %d", __FILE__, __LINE__);
		return;
	}

	LPOBJ lpObj = &gObj[nIndex];
	DSN_ROOM_INFO * lpRoom = &this->m_DSRoomInfo[nRoomIndex];

	PMSG_ANS_DSN_ENTER pResult;
	PHeadSubSetB((LPBYTE)&pResult, 0xDD, 0x01, sizeof(pResult));
	pResult.btResult = DSN_ENTER_ERROR_OK;
	memset(pResult.Name, 0, sizeof(pResult.Name));

	BOOL bSoloPlayer = (lpObj->PartyNumber < 0) ? TRUE : FALSE;

	if (this->GetDsnIndex(nRoomIndex, nIndex) != -1)
	{
		pResult.btResult = DSN_ENTER_ERROR_ALREADYREQ;
		IOCP.DataSend(nIndex, (LPBYTE)&pResult, pResult.h.size);
		return;
	}

	if (lpRoom->btState != DSN_CUR_STATE_NONE || lpRoom->bEntrance == FALSE)
	{
		pResult.btResult = DSN_ENTER_ERROR_NOTTIMING;
		IOCP.DataSend(nIndex, (LPBYTE)&pResult, pResult.h.size);
		return;
	}

	BYTE btEmptyUserSlot = this->Find_EmptyUserSlotCount(nRoomIndex);

	if (bSoloPlayer == FALSE)
	{
		int nPartyNumber = lpObj->PartyNumber;

		if (gParty.Isleader(nPartyNumber, nIndex, lpObj->DBNumber) == FALSE)
		{
			pResult.btResult = DSN_ENTER_ERROR_ONLYPARTYLEADER;
			IOCP.DataSend(nIndex, (LPBYTE)&pResult, pResult.h.size);
			return;
		}

		if (gParty.GetCount(nPartyNumber) + btEmptyUserSlot > MAX_DSN_USER)
		{
			pResult.btResult = DSN_ENTER_ERROR_MAXOVER_LIMIT_ENTERUSER;
			IOCP.DataSend(nIndex, (LPBYTE)&pResult, pResult.h.size);
			return;
		}

		for (int nPartyCnt = 0; nPartyCnt < MAX_USER_IN_PARTY; nPartyCnt++)
		{
			int nUserIndex = gParty.m_PartyS[nPartyNumber].Number[nPartyCnt];

			if (ObjectMaxRange(nUserIndex) == false)
			{
				continue;
			}

			BYTE btResult = this->EnterDSNCheckUser(nUserIndex, nRoomIndex);

			if (btResult != DSN_ENTER_ERROR_OK)
			{
				pResult.btResult = btResult;
				memcpy(pResult.Name, gObj[nUserIndex].Name, sizeof(pResult.Name));
				this->SendDSNPartyResultMsg(nPartyNumber, &pResult);
				return;
			}
		}
	}
	else
	{
		if (lpObj->m_PK_Level >= 5)
		{
			pResult.btResult = DSN_ENTER_ERROR_PKMAN;
			IOCP.DataSend(nIndex, (LPBYTE)&pResult, pResult.h.size);
			return;
		}

		if (btEmptyUserSlot >= MAX_DSN_USER)
		{
			pResult.btResult = DSN_ENTER_ERROR_MAXOVER_LIMIT_ENTERUSER;
			IOCP.DataSend(nIndex, (LPBYTE)&pResult, pResult.h.size);
			return;
		}

		BYTE btResult = this->EnterDSNCheckUser(nIndex, nRoomIndex);

		if (btResult != DSN_ENTER_ERROR_OK)
		{
			pResult.btResult = btResult;
			IOCP.DataSend(nIndex, (LPBYTE)&pResult, pResult.h.size);
			return;
		}
	}

	BYTE btSlotNum = 0xFF;

	if (this->Find_EmptyPartySlot(nRoomIndex, btSlotNum) >= 0xFE)
	{
		pResult.btResult = DSN_ENTER_ERROR_FULLSLOT;
		memcpy(pResult.Name, lpObj->Name, sizeof(pResult.Name));

		if (bSoloPlayer == FALSE)
		{
			this->SendDSNPartyResultMsg(lpObj->PartyNumber, &pResult);
		}
		else
		{
			IOCP.DataSend(nIndex, (LPBYTE)&pResult, pResult.h.size);
		}

		return;
	}

	BYTE btUpdateOK = this->SetParty(nRoomIndex, btSlotNum, lpObj->PartyNumber, nIndex);

	if (btUpdateOK != DSN_ENTER_ERROR_OK)
	{
		pResult.btResult = DSN_ENTER_ERROR_INTERNAL;
		memcpy(pResult.Name, lpObj->Name, sizeof(pResult.Name));

		if (bSoloPlayer == FALSE)
		{
			this->SendDSNPartyResultMsg(lpObj->PartyNumber, &pResult);
		}
		else
		{
			IOCP.DataSend(nIndex, (LPBYTE)&pResult, pResult.h.size);
		}

		g_Log.Add("[DevilSquareNormal][CGReqDSFEnter]ERRORcode:%d, RequestUserName:%s", (char)btUpdateOK, lpObj->Name);
		return;
	}

	pResult.btResult = DSN_ENTER_ERROR_OK;
	memcpy(pResult.Name, lpObj->Name, sizeof(pResult.Name));

	if (bSoloPlayer == FALSE)
	{
		gParty.ClearPartyAuthDSN(lpObj->PartyNumber);
		this->SendDSNPartyResultMsg(lpObj->PartyNumber, &pResult);
	}
	else
	{
		IOCP.DataSend(nIndex, (LPBYTE)&pResult, pResult.h.size);
		g_Log.Add("[DevilSquareNormal][CGReqDSNEnter][%s][%s][%s][%d] Request DSN Enter Success And Ask To SoloPlayer",
			lpObj->AccountID, lpObj->m_PlayerData->m_RealNameOfUBF, lpObj->Name, lpObj->m_PlayerData->m_nServerCodeOfHomeWorld);
	}
}

// C1 DD:02: every party member accepts (0) or cancels; when all agreed the members enter the room (gates 483..486)
void CDevilSquareNormal::CGReqAcceptEnterDSN(PMSG_REQ_DSN_ACCEPTENTER * lpMsg, int nIndex)	// dump 140618240
{
	if (ObjectMaxRange(nIndex) == false)
	{
		g_Log.Add("return %s %d", __FILE__, __LINE__);
		return;
	}

	LPOBJ lpObj = &gObj[nIndex];

	if (gObjIsConnected(lpObj) == FALSE)
	{
		return;
	}

	PMSG_ANS_DSN_ACCEPTENTER pResult;
	PHeadSubSetB((LPBYTE)&pResult, 0xDD, 0x02, sizeof(pResult));
	pResult.btError = DSN_ENTER_ERROR_OK;
	memset(pResult.Name, 0, sizeof(pResult.Name));

	BYTE btEnterOK = lpMsg->btEnterOK;
	int nRoomIndex = this->GetRoomIndex(nIndex);
	int nPartyNumber = lpObj->PartyNumber;
	BYTE btEmptyUserSlot = this->Find_EmptyUserSlotCount(nRoomIndex);

	g_Log.Add("[DevilSquareNormal][CGReqAcceptEnterDSN][%s][%s][%s][%d] CGReqAcceptEnterDSN Func Begin... RoomIndex ==> %d",
		lpObj->AccountID, lpObj->m_PlayerData->m_RealNameOfUBF, lpObj->Name, lpObj->m_PlayerData->m_nServerCodeOfHomeWorld, nRoomIndex);

	if (gParty.IsParty(nPartyNumber) == TRUE)
	{
		if (btEnterOK != FALSE)
		{
			g_Log.Add("[DevilSquareNormal][CGReqAcceptEnterDSN][%s][%s][%s][%d] Enter Cancel...  RoomIndex ==> %d",
				lpObj->AccountID, lpObj->m_PlayerData->m_RealNameOfUBF, lpObj->Name, lpObj->m_PlayerData->m_nServerCodeOfHomeWorld, nRoomIndex);

			this->DeleteParty(nRoomIndex, nPartyNumber);
			gParty.ClearPartyAuthDSN(nPartyNumber);

			pResult.btError = DSN_ENTER_ERROR_ENTER_CANCEL;
			memcpy(pResult.Name, lpObj->Name, sizeof(pResult.Name));

			int nTempUserIndex = -1;

			for (int i = 0; i < MAX_USER_IN_PARTY; i++)
			{
				int nPartyUserIndex = -1;
				int nDBNumber = 0;
				BOOL bResult = gParty.GetIndexUser(nPartyNumber, i, nPartyUserIndex, nDBNumber);

				if (ObjectMaxRange(nPartyUserIndex) == true && bResult != FALSE && nTempUserIndex != nPartyUserIndex)
				{
					IOCP.DataSend(nPartyUserIndex, (LPBYTE)&pResult, pResult.h.size);
					nTempUserIndex = nPartyUserIndex;
				}
			}

			return;
		}

		g_Log.Add("[DevilSquareNormal][CGReqAcceptEnterDSN][%s][%s][%s][%d] Enter OK... RoomIndex ==> %d",
			lpObj->AccountID, lpObj->m_PlayerData->m_RealNameOfUBF, lpObj->Name, lpObj->m_PlayerData->m_nServerCodeOfHomeWorld, nRoomIndex);

		if (gParty.EnterDSN_PartyAuth(nPartyNumber, nIndex) == TRUE && nRoomIndex >= 0 && nRoomIndex < MAX_DSN_ROOM)	// dump: room <= 19
		{
			if (gParty.AllAgreeEnterDSN(nPartyNumber) == false)
			{
				g_Log.Add("[DSN][CGReqAcceptEnterDSN][%s][%s][%s][%d] League Enter Agree AgreeCnt:%d  RoomIndex ==> %d",
					lpObj->AccountID, lpObj->m_PlayerData->m_RealNameOfUBF, lpObj->Name, lpObj->m_PlayerData->m_nServerCodeOfHomeWorld,
					gParty.DSNReturnOKCount(nPartyNumber), nRoomIndex);
				return;
			}

			BOOL bTrouble = FALSE;

			for (int nPartyCnt = 0; nPartyCnt < MAX_USER_IN_PARTY; nPartyCnt++)
			{
				int nPartyUserIndex = gParty.m_PartyS[nPartyNumber].Number[nPartyCnt];

				if (ObjectMaxRange(nPartyUserIndex) == false || gObjIsConnected(nPartyUserIndex) == FALSE)
				{
					continue;
				}

				BYTE btCheck = this->EnterDSNCheckUser(nPartyUserIndex, nRoomIndex);

				if (btCheck != DSN_ENTER_ERROR_OK)
				{
					pResult.btError = btCheck;
					bTrouble = TRUE;
					break;
				}
			}

			if (gParty.GetCount(nPartyNumber) + btEmptyUserSlot > MAX_DSN_USER)
			{
				pResult.btError = DSN_ENTER_ERROR_MAXOVER_LIMIT_ENTERUSER;
				bTrouble = TRUE;
			}

			if (bTrouble == TRUE)
			{
				for (int i = 0; i < MAX_USER_IN_PARTY; i++)
				{
					int nPartyUserIndex = -1;
					int nDBNumber = 0;
					gParty.GetIndexUser(nPartyNumber, i, nPartyUserIndex, nDBNumber);

					if (ObjectMaxRange(nPartyUserIndex) == true)
					{
						IOCP.DataSend(nPartyUserIndex, (LPBYTE)&pResult, pResult.h.size);
					}
				}

				this->DeleteParty(nRoomIndex, nPartyNumber);
				return;
			}

			BOOL bEnterFlag = FALSE;

			for (int i = 0; i < MAX_USER_IN_PARTY; i++)
			{
				int nPartyUserIndex = -1;
				int nDBNumber = 0;
				gParty.GetIndexUser(nPartyNumber, i, nPartyUserIndex, nDBNumber);

				if (nPartyUserIndex == -1)
				{
					continue;
				}

				BYTE btSlotNum = 0xFF;
				BYTE btReturn = this->Find_PartySlot(nRoomIndex, nPartyNumber, btSlotNum);

				if (btReturn != 0)
				{
					g_Log.Add("[DevilSquareNormal][Find_ExistingPartyInfo][%s][%s][%s][%d] ERROR bReturn:%d, mapnumber:%d, btSlotNum:%d, RoomIndex ==> %d ",
						lpObj->AccountID, lpObj->m_PlayerData->m_RealNameOfUBF, lpObj->Name, lpObj->m_PlayerData->m_nServerCodeOfHomeWorld,
						(char)btReturn, lpObj->MapNumber, btSlotNum, nRoomIndex);
					return;
				}

				int nEnterOK = this->Enter_DSN(nPartyUserIndex, btSlotNum, nRoomIndex);

				if (nEnterOK != 0)
				{
					g_Log.Add("[DevilSquareNormal][CGReqAcceptEnterDSN][%s][%s][%s][%d] Enter Error bReturn:%d, mapnumber:%d, btSlotNum:%d RoomIndex ==> %d",
						lpObj->AccountID, lpObj->m_PlayerData->m_RealNameOfUBF, lpObj->Name, lpObj->m_PlayerData->m_nServerCodeOfHomeWorld,
						nEnterOK, lpObj->MapNumber, btSlotNum, nRoomIndex);
					continue;
				}

				LPOBJ lpPartyObj = &gObj[nPartyUserIndex];

				pResult.btError = DSN_ENTER_ERROR_OK;
				memcpy(pResult.Name, lpPartyObj->Name, sizeof(pResult.Name));
				IOCP.DataSend(nPartyUserIndex, (LPBYTE)&pResult, pResult.h.size);

				lpPartyObj->MapNumber = this->GetMapNumber(nRoomIndex);
				gObjMoveGate(nPartyUserIndex, this->GetGateNumber(nRoomIndex));
				gObjViewportListProtocolCreate(lpPartyObj);
				bEnterFlag = TRUE;

				g_Log.Add("[DevilSquareNormal][CGReqAcceptEnterDSN][%s][%s][%s][%d] Enter DSN - PartyNo:%d, btSlotNum:%d RoomIndex ==> %d",
					lpPartyObj->AccountID, lpPartyObj->m_PlayerData->m_RealNameOfUBF, lpPartyObj->Name, lpPartyObj->m_PlayerData->m_nServerCodeOfHomeWorld,
					lpPartyObj->PartyNumber, btSlotNum, nRoomIndex);
			}

			if (bEnterFlag == FALSE)
			{
				this->DeleteParty(nRoomIndex, nPartyNumber);
			}

			return;
		}

		g_Log.Add("[DevilSquareNormal][CGReqAcceptEnterDSN][%s][%s][%s][%d] Internal Error!!! RoomIndex ==> %d",
			lpObj->AccountID, lpObj->m_PlayerData->m_RealNameOfUBF, lpObj->Name, lpObj->m_PlayerData->m_nServerCodeOfHomeWorld, nRoomIndex);

		pResult.btError = DSN_ENTER_ERROR_INTERNAL;
	}
	else
	{
		BYTE btSlotNum = 0xFF;
		BYTE btReturn = this->Find_PartySlotForSolo(nRoomIndex, nIndex, btSlotNum);

		if (btReturn != 0)
		{
			g_Log.Add("[DevilSquareNormal][Find_ExistingPartyInfo][%s][%s][%s][%d] ERROR bReturn:%d, mapnumber:%d, btSlotNum:%d RoomIndex ==> %d ",
				lpObj->AccountID, lpObj->m_PlayerData->m_RealNameOfUBF, lpObj->Name, lpObj->m_PlayerData->m_nServerCodeOfHomeWorld,
				(char)btReturn, lpObj->MapNumber, btSlotNum, nRoomIndex);
			return;
		}

		if (btEnterOK == FALSE)
		{
			int nEnterOK = this->Enter_DSN(nIndex, btSlotNum, nRoomIndex);

			if (nEnterOK != 0)
			{
				if (nEnterOK != -5)
				{
					this->DeletePartyForPartyArray(nRoomIndex, btSlotNum);

					if (DSN_MAP_RANGE(lpObj->MapNumber))
					{
						gObjMoveGate(nIndex, 333);
						gObjViewportListProtocolCreate(lpObj);
					}
				}

				g_Log.Add("[DevilSquareNormal][CGReqAcceptEnterDSN][%s][%s][%s][%d] Enter Error bReturn:%d, mapnumber:%d, btSlotNum:%d RoomIndex ==> %d",
					lpObj->AccountID, lpObj->m_PlayerData->m_RealNameOfUBF, lpObj->Name, lpObj->m_PlayerData->m_nServerCodeOfHomeWorld,
					nEnterOK, lpObj->MapNumber, btSlotNum, nRoomIndex);
				return;
			}

			pResult.btError = DSN_ENTER_ERROR_OK;
			memcpy(pResult.Name, lpObj->Name, sizeof(pResult.Name));
			IOCP.DataSend(nIndex, (LPBYTE)&pResult, pResult.h.size);

			lpObj->MapNumber = this->GetMapNumber(nRoomIndex);
			gObjMoveGate(nIndex, this->GetGateNumber(nRoomIndex));
			gObjViewportListProtocolCreate(lpObj);

			g_Log.Add("[DevilSquareNormal][CGReqAcceptEnterDSN][%s][%s][%s][%d] Enter DSN - PartyNo:Solo, btSlotNum:%d RoomIndex ==> %d",
				lpObj->AccountID, lpObj->m_PlayerData->m_RealNameOfUBF, lpObj->Name, lpObj->m_PlayerData->m_nServerCodeOfHomeWorld, btSlotNum, nRoomIndex);
			return;
		}

		g_Log.Add("[DevilSquareNormal][CGReqAcceptEnterDSN][%s][%s][%s][%d] Enter Cancel...Slot:%d  RoomIndex ==> %d",
			lpObj->AccountID, lpObj->m_PlayerData->m_RealNameOfUBF, lpObj->Name, lpObj->m_PlayerData->m_nServerCodeOfHomeWorld, btSlotNum, nRoomIndex);

		this->DeletePartyForPartyArray(nRoomIndex, btSlotNum);
		pResult.btError = DSN_ENTER_ERROR_ENTER_CANCEL;
	}

	memcpy(pResult.Name, lpObj->Name, sizeof(pResult.Name));
	IOCP.DataSend(nIndex, (LPBYTE)&pResult, pResult.h.size);
}

// a registered user leaves the BattleCore lobby (dump 140618B40): after READY a leaving leader kicks the team, any
// other user leaves the event; before that the request of the party (or solo slot) is cancelled with DD:02 result 24
void CDevilSquareNormal::LeaveWaitingDSN(int nIndex)
{
	if (ObjectMaxRange(nIndex) == false)
	{
		g_Log.Add("return %s %d", __FILE__, __LINE__);
		return;
	}

	LPOBJ lpObj = &gObj[nIndex];

	if (gObjIsConnected(lpObj) == FALSE)
	{
		return;
	}

	int nRoomIndex = this->GetRoomIndex(nIndex);

	if (nRoomIndex < 0 || nRoomIndex >= MAX_DSN_ROOM)
	{
		return;
	}

	DSN_ROOM_INFO * lpRoom = &this->m_DSRoomInfo[nRoomIndex];

	PMSG_ANS_DSN_ACCEPTENTER pResult;
	PHeadSubSetB((LPBYTE)&pResult, 0xDD, 0x02, sizeof(pResult));
	pResult.btError = DSN_ENTER_ERROR_ENTER_CANCEL;
	memset(pResult.Name, 0, sizeof(pResult.Name));

	int nPartyNumber = lpObj->PartyNumber;
	BYTE btTeam = this->GetUserTeam(nIndex);

	if (lpRoom->m_bGameStart == TRUE && btTeam < MAX_DSN_TEAM)
	{
		DSN_PARTY * lpParty = &lpRoom->m_PartyDataSave[btTeam];

		if (lpParty->bIsParty == true && lpParty->nUserIndex[0] == nIndex)
		{
			g_Log.Add("[DevilSquareNormal][Leave_DSN][%s][%s][%s][%d] Leave PartyLeader : Kick All PartyMember, TeamIndex:[%d], PartyUserName1:%s, PartyUserName2:%s, PartyUserName3:%s,PartyUserName4:%s, PartyUserName5:%s   RoomIndex ==> %d",
				lpObj->AccountID, lpObj->m_PlayerData->m_RealNameOfUBF, lpObj->Name, lpObj->m_PlayerData->m_nServerCodeOfHomeWorld, (char)lpParty->btTeamIndex,
				lpParty->szUserRealName[0], lpParty->szUserRealName[1], lpParty->szUserRealName[2], lpParty->szUserRealName[3], lpParty->szUserRealName[4], nRoomIndex);

			this->KickPartyMember(nRoomIndex, btTeam);
		}
		else
		{
			this->Leave_DSN(nIndex, nRoomIndex);
		}

		return;
	}

	memcpy(pResult.Name, lpObj->Name, sizeof(pResult.Name));

	if (gParty.IsParty(nPartyNumber) == TRUE)
	{
		g_Log.Add("[DevilSquareNormal][CGReqAcceptEnterDSN][%s][%s][%s][%d] Enter Cancel...  RoomIndex ==> %d",
			lpObj->AccountID, lpObj->m_PlayerData->m_RealNameOfUBF, lpObj->Name, lpObj->m_PlayerData->m_nServerCodeOfHomeWorld, nRoomIndex);

		this->DeleteParty(nRoomIndex, nPartyNumber);
		gParty.ClearPartyAuthDSN(nPartyNumber);

		int nTempUserIndex = -1;

		for (int i = 0; i < MAX_USER_IN_PARTY; i++)
		{
			int nPartyUserIndex = -1;
			int nDBNumber = 0;
			BOOL bResult = gParty.GetIndexUser(nPartyNumber, i, nPartyUserIndex, nDBNumber);

			if (ObjectMaxRange(nPartyUserIndex) == true && bResult != FALSE && nTempUserIndex != nPartyUserIndex)
			{
				IOCP.DataSend(nPartyUserIndex, (LPBYTE)&pResult, pResult.h.size);
				nTempUserIndex = nPartyUserIndex;
			}
		}
	}
	else
	{
		BYTE btSlotNum = 0xFF;
		this->Find_PartySlotForSolo(nRoomIndex, nIndex, btSlotNum);

		g_Log.Add("[DevilSquareNormal][CGReqAcceptEnterDSN][%s][%s][%s][%d] Enter Cancel...Slot:%d  RoomIndex ==> %d",
			lpObj->AccountID, lpObj->m_PlayerData->m_RealNameOfUBF, lpObj->Name, lpObj->m_PlayerData->m_nServerCodeOfHomeWorld, btSlotNum, nRoomIndex);

		this->DeletePartyForPartyArray(nRoomIndex, btSlotNum);
		IOCP.DataSend(nIndex, (LPBYTE)&pResult, pResult.h.size);
	}
}

// gObjGameClose / character select / server move (dump 1406646D0, 140657B00, gObjGameClose)
void CDevilSquareNormal::UserClose(LPOBJ lpObj)
{
	if (DSN_MAP_RANGE(lpObj->MapNumber))
	{
		int nRoomIndex = this->GetRoomIndex(lpObj->m_Index);

		if (nRoomIndex >= 0 && nRoomIndex < MAX_DSN_ROOM)
		{
			this->Leave_DSN(lpObj->m_Index, nRoomIndex);
		}
	}

	if (g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE)
	{
		// lobby (map 0), or Loren Market when the user leaves a party (gObjGameClose)
		if (lpObj->MapNumber == MAP_INDEX_RORENCIA || (lpObj->MapNumber == MAP_INDEX_LORENMARKET && lpObj->PartyNumber >= 0))
		{
			this->LeaveWaitingDSN(lpObj->m_Index);
		}
	}
}
