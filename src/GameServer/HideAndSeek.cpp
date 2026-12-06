//////////////////////////////////////////////////////////////////////
// HideAndSeek.cpp
#include "stdafx.h"
#include "HideAndSeek.h"
#include "user.h"
#include "protocol.h"
#include "ProtocolCodes.h"
#include "TLog.h"
#include "TNotice.h"
#include "Lang.h"
#include "GameMain.h"
#include "BagManager.h"
#include "winutil.h"
#include "giocp.h"

CHideAndSeek g_HideAndSeek;

CHideAndSeek::CHideAndSeek()
{
	this->m_bEnable = false;
	this->m_bFireWorks = false;
	this->m_iMaxRounds = 0;
	this->m_iNextRoundTime = 0;
	this->m_iEndTime = 0;
	this->m_iRound = 0;
	this->m_iMapNumber = -1;
	this->m_iNpcType = -1;
	this->m_iX = 0;
	this->m_iY = 0;
	this->m_iDir = 0;
	this->m_iHintCount = 0;
	this->m_bWinner = false;
	this->m_i64RemainMSec = -100;
	this->m_ui64RoundTick = 0;
	this->m_ui64Tick = 0;
	this->m_iNotifyMinute = -1;
	this->m_iNotifyRoundMinute = -1;
	this->m_iState = HIDEANDSEEK_STATE_NONE;
	this->m_iNpcIndex = -1;
}

CHideAndSeek::~CHideAndSeek()
{
}

// dump 1402E6400 (virtualized, emulated on test files): every key defaults to 0 (the Start keys to -1); a Round Number <= 0 shows
// the MsgBox "[HideAndSeek] Invalid Round Number [%d]" and ends the load there (no later rounds, no locations)
void CHideAndSeek::Load(LPSTR szFile)
{
	this->ClearMonster();
	this->m_bEnable = false;
	this->m_vtSchedule.clear();
	this->m_mapRound.clear();
	this->m_vtLocation.clear();
	this->m_iState = HIDEANDSEEK_STATE_NONE;

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("Error loading %s file [%s]", szFile, res.description());
		return;
	}

	pugi::xml_node main = file.child("HideAndSeek");

	this->m_bEnable = main.attribute("Enable").as_bool(false);	// dump: SetEnable 1402C3100
	this->m_bFireWorks = main.attribute("FireWorks").as_bool(false);
	this->m_iMaxRounds = main.attribute("MaxRounds").as_int(0);

	pugi::xml_node schedule = main.child("Schedule");

	this->m_iNextRoundTime = schedule.attribute("NextRoundTime").as_int(0);
	this->m_iEndTime = schedule.attribute("EndTime").as_int(0);

	for (pugi::xml_node start = schedule.child("Start"); start; start = start.next_sibling("Start"))
	{
		HIDEANDSEEK_SCHEDULE Schedule;

		Schedule.iYear = start.attribute("Year").as_int(-1);
		Schedule.iMonth = start.attribute("Month").as_int(-1);
		Schedule.iDay = start.attribute("Day").as_int(-1);
		Schedule.iDayOfWeek = start.attribute("DayOfWeek").as_int(-1);
		Schedule.iHour = start.attribute("Hour").as_int(-1);
		Schedule.iMinute = start.attribute("Minute").as_int(-1);
		Schedule.iSecond = start.attribute("Second").as_int(-1);

		this->m_vtSchedule.push_back(Schedule);
	}

	for (pugi::xml_node round = main.child("Rounds").child("Round"); round; round = round.next_sibling())
	{
		int iNumber = round.attribute("Number").as_int(0);

		if (iNumber <= 0)
		{
			g_Log.MsgBox("[HideAndSeek] Invalid Round Number [%d]", iNumber);
			return;
		}

		HIDEANDSEEK_ROUND Round;

		Round.iTime = round.attribute("Time").as_int(0);
		Round.iItemBagID = round.attribute("ItemBagID").as_int(0);

		this->m_mapRound[iNumber] = Round;
	}

	for (pugi::xml_node map = main.child("Locations").child("Map"); map; map = map.next_sibling())
	{
		HIDEANDSEEK_LOCATION Location;

		Location.iMapNumber = map.attribute("Number").as_int(0);
		Location.iNpcType = map.attribute("NPCType").as_int(0);

		for (pugi::xml_node spawn = map.child("Spawn"); spawn; spawn = spawn.next_sibling("Spawn"))
		{
			HIDEANDSEEK_SPAWN Spawn;

			Spawn.iStartX = spawn.attribute("StartX").as_int(0);
			Spawn.iStartY = spawn.attribute("StartY").as_int(0);
			Spawn.iEndX = spawn.attribute("EndX").as_int(0);
			Spawn.iEndY = spawn.attribute("EndY").as_int(0);
			Spawn.iDir = spawn.attribute("Dir").as_int(0);

			for (pugi::xml_node hint = spawn.child("Hint"); hint; hint = hint.next_sibling("Hint"))
			{
				HIDEANDSEEK_HINT Hint;

				Hint.iID = hint.attribute("ID").as_int(0);
				Hint.iDisplayTime = hint.attribute("DisplayTime").as_int(0);
				Hint.strText = hint.attribute("Text").as_string("");

				Spawn.mapHint[Hint.iID] = Hint;
			}

			Location.vtSpawn.push_back(Spawn);
		}

		this->m_vtLocation.push_back(Location);
	}

	if (this->m_bEnable == true)
	{
		this->SetState(HIDEANDSEEK_STATE_IDLE);
	}
}

// the dump reads the texts of Lang section 3 (1404F8FC0 type 3) in the language of the receiver
char * CHideAndSeek::GetText(int iLangID, int iTextID)
{
	return Lang.GetSectionText(iLangID, LANG_SECTION_HIDEANDSEEK, iTextID);
}

void CHideAndSeek::SendNoticeAll(LPSTR szMsg)
{
	PMSG_NOTICE pNotice;

	TNotice::MakeNoticeMsg(&pNotice, 0, szMsg);
	TNotice::SendNoticeToAllUser(&pNotice);
}

void CHideAndSeek::SendNoticeLangAll(int iTextID, ...)
{
	NOTICE_LANG Notice;

	memset(&Notice, 0, sizeof(Notice));
	Notice.btType = 0;

	va_list pArguments;
	va_start(pArguments, iTextID);

	for (int i = 0; i < MAX_NOTICE_LANG; i++)
	{
		va_list pCopy;
		va_copy(pCopy, pArguments);
		_vsnprintf_s(Notice.szNotice[i], sizeof(Notice.szNotice[i]), _TRUNCATE, this->GetText(i, iTextID), pCopy);
		va_end(pCopy);
	}

	va_end(pArguments);

	TNotice::SendNoticeLangToAllUser(&Notice);
}

void CHideAndSeek::SetState(int iState)
{
	if (iState < HIDEANDSEEK_STATE_NONE || iState > HIDEANDSEEK_STATE_PLAYEND)
	{
		return;
	}

	this->m_iState = iState;

	switch (iState)
	{
		case HIDEANDSEEK_STATE_NONE:
			this->ClearMonster();
			break;
		case HIDEANDSEEK_STATE_IDLE:
			this->SetStateIdle();
			break;
		case HIDEANDSEEK_STATE_CLOSED:
			this->SetStateClosed();
			break;
		case HIDEANDSEEK_STATE_PLAYING:
			this->SetStatePlaying();
			break;
		case HIDEANDSEEK_STATE_PLAYEND:
			this->SetStatePlayEnd();
			break;
	}
}

void CHideAndSeek::SetStateIdle()
{
	this->ClearMonster();
	g_Log.Add("[HideAndSeek] SetState IDLE");
}

void CHideAndSeek::SetStateClosed()
{
	this->ClearMonster();
	this->m_iRound = 0;
	this->m_bWinner = false;
	this->m_strWinnerName.clear();
	this->m_iNotifyMinute = -1;
	g_Log.Add("[HideAndSeek] SetState CLOSED");
}

void CHideAndSeek::SetStatePlaying()
{
	if (this->m_iRound < 1)
	{
		this->m_iRound = 1;
	}

	std::map<int, HIDEANDSEEK_ROUND>::iterator It = this->m_mapRound.find(this->m_iRound);

	if (It == this->m_mapRound.end())
	{
		this->SetState(HIDEANDSEEK_STATE_NONE);
		return;
	}

	this->m_i64RemainMSec = 60000 * (INT64)It->second.iTime;
	this->m_ui64RoundTick = GetTickCount64();
	this->m_ui64Tick = GetTickCount64();
	this->m_iHintCount = 0;
	this->m_bWinner = false;
	this->m_strWinnerName.clear();
	this->m_iNotifyRoundMinute = -1;

	if (this->SelectLocation() == false || this->SpawnNpc() == false)
	{
		this->SetState(HIDEANDSEEK_STATE_NONE);
		return;
	}

	// dump 1402E7240: texts 1 (round) and 2 (map name and time, both in the language of the text) of the 6 languages
	this->SendNoticeLangAll(1, this->m_iRound);

	NOTICE_LANG Notice;

	memset(&Notice, 0, sizeof(Notice));

	for (int i = 0; i < MAX_NOTICE_LANG; i++)
	{
		TNotice::MakeNoticeLang(&Notice, 0, i, this->GetText(i, 2), Lang.GetMap(i, this->m_iMapNumber), It->second.iTime);
	}

	TNotice::SendNoticeLangToAllUser(&Notice);

	g_Log.Add("[HideAndSeek] SetState PLAYING");
}

void CHideAndSeek::SetStatePlayEnd()
{
	this->m_iRound++;

	// dump 1402E7460: text 11 (next round minutes) or text 5 (as it is, 14064CE40) of the 6 languages
	if (this->m_iRound <= this->m_iMaxRounds)
	{
		this->SendNoticeLangAll(11, this->m_iNextRoundTime);
		this->m_i64RemainMSec = 60000 * (INT64)this->m_iNextRoundTime;
	}
	else
	{
		NOTICE_LANG Notice;

		memset(&Notice, 0, sizeof(Notice));

		for (int i = 0; i < MAX_NOTICE_LANG; i++)
		{
			TNotice::MakeNoticeLang(&Notice, 0, i, "%s", this->GetText(i, 5));
		}

		TNotice::SendNoticeLangToAllUser(&Notice);
		this->m_i64RemainMSec = 60000 * (INT64)this->m_iEndTime;
	}

	this->m_ui64Tick = GetTickCount64();
	g_Log.Add("[HideAndSeek] SetState PLAYEND");
}

// remaining time of the state, true when a second passed
bool CHideAndSeek::UpdateRemainTime()
{
	ULONGLONG ui64Elapsed = GetTickCount64() - this->m_ui64Tick;

	if (ui64Elapsed < 1000)
	{
		return false;
	}

	this->m_i64RemainMSec -= ui64Elapsed;
	this->m_ui64Tick = GetTickCount64();
	return true;
}

void CHideAndSeek::Run()
{
	if (this->m_bEnable == false)
	{
		return;
	}

	switch (this->m_iState)
	{
		case HIDEANDSEEK_STATE_IDLE:
			this->ProcStateIdle();
			break;
		case HIDEANDSEEK_STATE_CLOSED:
			this->ProcStateClosed();
			break;
		case HIDEANDSEEK_STATE_PLAYING:
			this->ProcStatePlaying();
			break;
		case HIDEANDSEEK_STATE_PLAYEND:
			this->ProcStatePlayEnd();
			break;
	}
}

// dump 1402E6F80: the next start of the schedule
void CHideAndSeek::ProcStateIdle()
{
	if (this->m_vtSchedule.empty() == true)
	{
		g_Log.AddC(TColor::Red, "[HideAndSeek] No Schedule Time Data - (m_lstEventTime.empty())");
		this->SetState(HIDEANDSEEK_STATE_NONE);
		return;
	}

	time_t tNow = time(NULL);
	time_t tBest = 0;

	for (std::vector<HIDEANDSEEK_SCHEDULE>::iterator It = this->m_vtSchedule.begin(); It != this->m_vtSchedule.end(); It++)
	{
		for (int iDay = 0; iDay <= 400; iDay++)
		{
			time_t tDay = tNow + iDay * 86400;
			tm Date;

			localtime_s(&Date, &tDay);

			if ((It->iYear != -1 && Date.tm_year + 1900 != It->iYear) || (It->iMonth != -1 && Date.tm_mon + 1 != It->iMonth) ||
				(It->iDay != -1 && Date.tm_mday != It->iDay) || (It->iDayOfWeek != -1 && Date.tm_wday + 1 != It->iDayOfWeek))
			{
				continue;
			}

			bool bFound = false;

			for (int h = (It->iHour == -1 ? 0 : It->iHour); h <= (It->iHour == -1 ? 23 : It->iHour) && bFound == false; h++)
			{
				for (int m = (It->iMinute == -1 ? 0 : It->iMinute); m <= (It->iMinute == -1 ? 59 : It->iMinute); m++)
				{
					Date.tm_hour = h;
					Date.tm_min = m;
					Date.tm_sec = (It->iSecond == -1) ? 0 : It->iSecond;
					Date.tm_isdst = -1;

					time_t tStart = mktime(&Date);

					if (tStart > tNow)
					{
						if (tBest == 0 || tStart < tBest)
						{
							tBest = tStart;
						}

						bFound = true;
						break;
					}
				}
			}

			if (bFound == true)
			{
				break;
			}
		}
	}

	if (tBest == 0)
	{
		this->m_i64RemainMSec = -100;
		return;
	}

	this->m_i64RemainMSec = 1000 * (INT64)(tBest - tNow);
	this->SetState(HIDEANDSEEK_STATE_CLOSED);
	this->m_ui64Tick = GetTickCount64();

	tm StartDate;
	localtime_s(&StartDate, &tBest);

	g_Log.Add("[HideAndSeek] Sync Start Time. [%I64d] min remain (START HOUR:%d, MIN:%d)", this->m_i64RemainMSec / 60000, StartDate.tm_hour, StartDate.tm_min);
}

// dump 1402E75D0: notice 5 minutes before the start
void CHideAndSeek::ProcStateClosed()
{
	if (this->m_i64RemainMSec == -100 || this->UpdateRemainTime() == false)
	{
		return;
	}

	// dump 1402E75D0: the notice only while enabled, text 0 of the 6 languages; at the start PLAYING, or NONE when disabled
	if (this->m_bEnable == true && this->m_i64RemainMSec > 0 && this->m_i64RemainMSec <= 300000)
	{
		int iMinute = (int)(this->m_i64RemainMSec / 60000);

		if (iMinute != this->m_iNotifyMinute)
		{
			this->m_iNotifyMinute = iMinute;

			if (iMinute == 4)
			{
				this->SendNoticeLangAll(0, iMinute + 1);
			}
		}
	}

	if (this->m_i64RemainMSec <= 0)
	{
		this->SetState((this->m_bEnable == true) ? HIDEANDSEEK_STATE_PLAYING : HIDEANDSEEK_STATE_NONE);
	}
}

// dump 1402E7740: round time notice every 5 minutes, hints at their minute, round over without winner
void CHideAndSeek::ProcStatePlaying()
{
	if (this->UpdateRemainTime() == true)
	{
		int iMinute = (int)(this->m_i64RemainMSec / 60000) + 1;

		if (iMinute % 5 == 0 && iMinute != this->m_iNotifyRoundMinute)
		{
			this->m_iNotifyRoundMinute = iMinute;

			// dump 1402E77F2..1402E7843: the round time notice in the language of each user (text 4 of the 6 languages)
			NOTICE_LANG Notice;

			memset(&Notice, 0, sizeof(Notice));

			for (int i = 0; i < MAX_NOTICE_LANG; i++)
			{
				TNotice::MakeNoticeLang(&Notice, 0, i, Lang.GetSectionText(i, LANG_SECTION_HIDEANDSEEK, 4), this->m_iRound, iMinute);
			}

			TNotice::SendNoticeLangToAllUser(&Notice);
		}

		for (std::map<int, HIDEANDSEEK_HINT>::iterator It = this->m_mapHint.begin(); It != this->m_mapHint.end(); It++)
		{
			if (It->first < this->m_iHintCount)
			{
				continue;
			}

			// Port deviation: the dump (1402E78C3) passes over a hint whose minute has not come and sends a later one already due, but
			// it only counts the hints sent, so with DisplayTime out of the ID order a hint is sent twice; the hints go in ID order
			if (GetTickCount64() - this->m_ui64RoundTick >= 60000 * (ULONGLONG)It->second.iDisplayTime)
			{
				char szMsg[256];

				strncpy_s(szMsg, It->second.strText.c_str(), _TRUNCATE);
				this->SendNoticeAll(szMsg);
				this->m_iHintCount++;
				g_Log.Add("[HideAndSeek] Hint ID[%d] Send[%s]", It->first, It->second.strText.c_str());
			}

			break;
		}
	}

	if (this->m_i64RemainMSec <= 0)
	{
		// dump 1402E79B0..1402E79E8: round over without a winner, text 10 in the language of each user
		NOTICE_LANG Notice;

		memset(&Notice, 0, sizeof(Notice));

		for (int i = 0; i < MAX_NOTICE_LANG; i++)
		{
			TNotice::MakeNoticeLang(&Notice, 0, i, "%s", Lang.GetSectionText(i, LANG_SECTION_HIDEANDSEEK, 10));
		}

		TNotice::SendNoticeLangToAllUser(&Notice);
		this->SetState(HIDEANDSEEK_STATE_PLAYEND);
	}
}

// dump 1402E7A30: next round or back to the schedule
void CHideAndSeek::ProcStatePlayEnd()
{
	this->UpdateRemainTime();

	if (this->m_i64RemainMSec <= 0)
	{
		this->SetState((this->m_iRound > this->m_iMaxRounds) ? HIDEANDSEEK_STATE_IDLE : HIDEANDSEEK_STATE_PLAYING);
	}
}

// dump 1402E7AC0: a random location (another map than the last round), a random spawn and a free coordinate
bool CHideAndSeek::SelectLocation()
{
	if (this->m_vtLocation.empty() == true)
	{
		g_Log.AddC(TColor::Red, "[HideAndSeek] Error -> No available locations to spawn NPC");
		return false;
	}

	int iLocation = rand() % this->m_vtLocation.size();

	if (this->m_iRound > 1 && this->m_vtLocation.size() > 1)
	{
		while (this->m_vtLocation[iLocation].iMapNumber == this->m_iMapNumber)
		{
			iLocation = rand() % this->m_vtLocation.size();
		}
	}

	HIDEANDSEEK_LOCATION & Location = this->m_vtLocation[iLocation];

	if (Location.vtSpawn.empty() == true || MAX_MAP_RANGE(Location.iMapNumber) == FALSE)
	{
		g_Log.AddC(TColor::Red, "[HideAndSeek] Error -> No available spawn on map %d to spawn NPC", Location.iMapNumber);
		return false;
	}

	HIDEANDSEEK_SPAWN & Spawn = Location.vtSpawn[rand() % Location.vtSpawn.size()];

	for (int i = 0; i < 100; i++)
	{
		int iX = Spawn.iStartX + ((Spawn.iEndX > Spawn.iStartX) ? rand() % (Spawn.iEndX - Spawn.iStartX) : 0);
		int iY = Spawn.iStartY + ((Spawn.iEndY > Spawn.iStartY) ? rand() % (Spawn.iEndY - Spawn.iStartY) : 0);

		if ((MapC[Location.iMapNumber].GetAttr(iX, iY) & 0x0C) != 0)
		{
			continue;
		}

		this->m_iMapNumber = Location.iMapNumber;
		this->m_iNpcType = Location.iNpcType;
		this->m_iX = iX;
		this->m_iY = iY;
		this->m_iDir = Spawn.iDir;
		this->m_mapHint = Spawn.mapHint;

		g_Log.Add("[HideAndSeek][%d] Hide NPC Position Info: [%s/%d/%d]", this->m_iRound, Lang.GetMap(0, this->m_iMapNumber), iX, iY);
		return true;
	}

	g_Log.AddC(TColor::Red, "[HideAndSeek] Error -> Failed to select coordinates [%s] [%d/%d %d/%d]", Lang.GetMap(0, Location.iMapNumber),
		Spawn.iStartX, Spawn.iStartY, Spawn.iEndX, Spawn.iEndY);
	return false;
}

// dump 1402E7D90
bool CHideAndSeek::SpawnNpc()
{
	this->ClearMonster();

	if (this->m_iNpcType < 0)
	{
		return false;
	}

	int iIndex = gObjAddMonster(this->m_iMapNumber);

	if (iIndex < 0)
	{
		return false;
	}

	LPOBJ lpNpc = &gObj[iIndex];

	lpNpc->m_PosNum = -1;
	lpNpc->MapNumber = this->m_iMapNumber;
	lpNpc->X = this->m_iX;
	lpNpc->Y = this->m_iY;
	lpNpc->TX = this->m_iX;
	lpNpc->TY = this->m_iY;
	lpNpc->m_OldX = this->m_iX;
	lpNpc->m_OldY = this->m_iY;
	lpNpc->StartX = this->m_iX;
	lpNpc->StartY = this->m_iY;
	lpNpc->Dir = (this->m_iDir == -1) ? rand() % 8 : this->m_iDir;

	if (gObjSetMonster(iIndex, this->m_iNpcType) == FALSE)
	{
		gObjDel(iIndex);
		return false;
	}

	lpNpc->Live = TRUE;
	lpNpc->m_btNpcType = 0;
	this->m_iNpcIndex = iIndex;

	g_Log.Add("[HideAndSeek] Set Hide NPC [%d]", iIndex);
	return true;
}

void CHideAndSeek::ClearMonster()
{
	if (this->m_iNpcIndex >= 0)
	{
		g_Log.Add("[HideAndSeek] Del Hide NPC [%d]", this->m_iNpcIndex);
		gObjDel(this->m_iNpcIndex);
		this->m_iNpcIndex = -1;
	}
}

// Local integration of S22 IGC.GameServer_R_dump.exe sub_14042B660, 14042BBD0..14042BBE3: pure event-NPC identity check.
// The owner at 141298FD0 is CHideAndSeek (RTTI); this query has no reward, state or talk side effects.
bool CHideAndSeek::IsEventNpc(int aIndex) const
{
	return this->m_bEnable == true && this->m_iNpcIndex == aIndex;
}

// dump 1402E8060: the first player of the round wins the round bag
bool CHideAndSeek::NpcTalk(OBJECTSTRUCT * lpNpc, OBJECTSTRUCT * lpObj)
{
	if ((this->m_iState != HIDEANDSEEK_STATE_PLAYING && this->m_iState != HIDEANDSEEK_STATE_PLAYEND) || lpNpc->m_Index != this->m_iNpcIndex)
	{
		return false;
	}

	if (lpObj->Type != OBJ_USER)
	{
		return true;
	}

	char szMsg[256];

	// dump 1402E8060: the NPC texts in the language of the user, the winner notice (text 3) of the 6 languages
	if (this->m_iState == HIDEANDSEEK_STATE_PLAYING && this->m_bWinner == false)
	{
		this->m_strWinnerName = lpObj->Name;
		this->m_bWinner = true;

		GSProtocol.ChatTargetSend(lpNpc, this->GetText(lpObj->m_iLangID, 8), lpObj->m_Index);

		this->SendNoticeLangAll(3, lpObj->Name);

		if (this->m_bFireWorks == true)
		{
			PMSG_SERVERCMD ServerCmd;

			PHeadSubSetB((LPBYTE)&ServerCmd, S2C_CHARACTER, S2C_CHARACTER_SERVER_CMD, sizeof(ServerCmd));
			ServerCmd.CmdType = 0;
			ServerCmd.X = lpObj->X;
			ServerCmd.Y = lpObj->Y;

			GSProtocol.MsgSendV2(lpObj, (LPBYTE)&ServerCmd, sizeof(ServerCmd));
			IOCP.DataSend(lpObj->m_Index, (LPBYTE)&ServerCmd, sizeof(ServerCmd));
		}

		g_Log.Add("[HideAndSeek][%s][%s][%d] Is Event Winner, Reward Give", lpObj->AccountID, lpObj->Name, this->m_iRound);

		std::map<int, HIDEANDSEEK_ROUND>::iterator It = this->m_mapRound.find(this->m_iRound);

		if (It != this->m_mapRound.end())	// dump 1402E8060: SearchAndUseBag 1402EF9C0 with the round bag, whatever its ID
		{
			g_BagManager.SearchAndUseBag(lpObj->m_Index, BAG_EVENT, It->second.iItemBagID, lpObj->m_Index);	// dump 1402E834E: bag type 3 (event bag)
		}

		this->SetState(HIDEANDSEEK_STATE_PLAYEND);
		return true;
	}

	if (this->m_bWinner == false)
	{
		GSProtocol.ChatTargetSend(lpNpc, this->GetText(lpObj->m_iLangID, 6), lpObj->m_Index);
	}
	else if (this->m_strWinnerName.compare(lpObj->Name) == 0)
	{
		GSProtocol.ChatTargetSend(lpNpc, this->GetText(lpObj->m_iLangID, 9), lpObj->m_Index);
	}
	else
	{
		sprintf_s(szMsg, this->GetText(lpObj->m_iLangID, 7), this->m_strWinnerName.c_str());
		GSProtocol.ChatTargetSend(lpNpc, szMsg, lpObj->m_Index);
	}

	return true;
}
