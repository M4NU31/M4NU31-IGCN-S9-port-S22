//////////////////////////////////////////////////////////////////////
// LastManStanding.cpp
#include "StdAfx.h"
#include "LastManStanding.h"
#include "TLog.h"
#include "TNotice.h"
#include "configread.h"
#include "GameMain.h"
#include "BagManager.h"
#include "GremoryCase.h"
#include "GensSystem.h"
#include "ResetSystem.h"
#include "winutil.h"
#include "EventSchedule.h"

CLastManStanding g_LastManStanding;

CLastManStanding::CLastManStanding()
{
	this->m_bEnable = false;
	this->m_iRoomCount = LMS_MAX_ROOMS;
	this->m_iRegNpcIndex = -1;
	this->m_bStarted = false;
	this->m_iCurrentMinute = 0;
	this->m_iStartMinute = 0;
	this->m_dwEndTick = 0;
	memset(this->m_Room, 0, sizeof(this->m_Room));
	memset(this->m_Reward, -1, sizeof(this->m_Reward));
}

CLastManStanding::~CLastManStanding()
{
}

static bool IsMaxValue(pugi::xml_attribute attr)
{
	return strcmp(attr.as_string(""), "MAX") == 0;
}

void CLastManStanding::LoadConfig(LPSTR lpszFileName)
{
	this->m_vtStartTime.clear();

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(lpszFileName);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("[PVP_LastManStanding] - Can't Load %s (%s)", lpszFileName, res.description());
		return;
	}

	pugi::xml_node main = file.child("LastManStanding");

	this->m_bEnable = main.attribute("Enable").as_bool(false);
	this->m_bAllowSameIPUser = main.attribute("AllowSameIPUser").as_bool(true);
	this->m_bAllowSameHWIDUser = main.attribute("AllowSameHWIDUser").as_bool(true);
	this->m_iDamageReductionLimit = main.attribute("DamageReductionLimit").as_int(30);
	this->m_iMinPlayers = main.attribute("MinPlayers").as_int(2);
	this->m_iMaxPlayers = main.attribute("MaxPlayers").as_int(500);

	if (this->m_iMinPlayers < 2)
	{
		this->m_iMinPlayers = 2;
		g_Log.Add("[PVP_LastManStanding] MinPlayers = 1 not valid, set MinPlayers = 2");
	}

	pugi::xml_node reward = main.child("Reward");
	this->m_bRewardOnTimeOver = reward.attribute("RewardOnTimeOver").as_bool(false);
	this->m_iMaxUsersToReward = reward.attribute("MaxUsersToReward").as_int(0);

	if (this->m_iMaxUsersToReward < 0)
	{
		this->m_iMaxUsersToReward = 0x7FFFFFFF;
	}

	this->m_bBestScoreWinner = reward.attribute("BestScoreWinner").as_bool(false);

	if (this->m_bRewardOnTimeOver == false && this->m_bBestScoreWinner == true)
	{
		this->m_bRewardOnTimeOver = true;
		g_Log.Add("[PVP_LastManStanding] RewardOnTimeOver set to 1 as BestScoreWinner is enabled");
	}

	pugi::xml_node event_cfg = main.child("Event");
	this->m_iDuration = event_cfg.attribute("Duration").as_int(0);
	this->m_iTownSpawn = event_cfg.attribute("TownSpawn").as_int(0);
	this->m_iMapNumber = event_cfg.attribute("MapNumber").as_int(0);

	pugi::xml_node registration = main.child("Registration");
	this->m_iRegTime = registration.attribute("Time").as_int(15);
	this->m_iNPCIndex = registration.attribute("NPCIndex").as_int(0);
	this->m_iRegDir = registration.attribute("Dir").as_int(0);
	this->m_iRegMapNumber = registration.attribute("MapNumber").as_int(0);
	this->m_iRegX = registration.attribute("PosX").as_int(0);
	this->m_iRegY = registration.attribute("PosY").as_int(0);
	this->m_bReqSpecialItem = registration.attribute("ReqSpecialItem").as_bool(false);
	this->m_iItemCode = ITEMGET(registration.attribute("ItemCat").as_int(-1), registration.attribute("ItemIndex").as_int(-1));

	if (this->m_iItemCode < 0 || this->m_iItemCode >= MAX_ITEMS)
	{
		this->m_bReqSpecialItem = false;
	}

	this->m_iItemLevel = registration.attribute("ItemLevel").as_int(0);
	this->m_iItemCount = registration.attribute("ItemCount").as_int(1);
	this->m_iReqMoney = registration.attribute("ReqMoney").as_int(100000);

	for (pugi::xml_node start = main.child("Schedule").child("Start"); start; start = start.next_sibling("Start"))
	{
		this->m_vtStartTime.push_back(std::pair<BYTE, BYTE>(start.attribute("Hour").as_int(0), start.attribute("Minute").as_int(0)));
	}

	memset(this->m_Room, 0, sizeof(this->m_Room));

	for (int i = 0; i < LMS_MAX_ROOMS; i++)
	{
		this->m_Room[i].iMaxLevel = -1;	// a room missing in the file takes nobody
	}

	for (pugi::xml_node room = main.child("RoomSettings").child("Room"); room; room = room.next_sibling("Room"))
	{
		int iRoom = room.attribute("ID").as_int(0);

		if (iRoom < 0 || iRoom >= LMS_MAX_ROOMS)
		{
			g_Log.Add("[PVP_LastManStanding] Invalid Room ID: %d", iRoom);
			continue;
		}

		LMS_ROOM & Room = this->m_Room[iRoom];

		Room.iKickDieCount = room.attribute("KickDieCount").as_int(3);
		Room.iDamageReduction = room.attribute("DamageReduction").as_int(5);
		Room.bDRMultiplyByKillPoint = room.attribute("DRMultiplyByKillPoint").as_bool(true);

		pugi::xml_node coord = room.child("Coordinates");
		Room.btX1 = coord.attribute("StartX").as_int(0);
		Room.btY1 = coord.attribute("StartY").as_int(0);
		Room.btX2 = coord.attribute("EndX").as_int(0);
		Room.btY2 = coord.attribute("EndY").as_int(0);
		Room.btRebornX1 = coord.attribute("RebornStartX").as_int(0);
		Room.btRebornY1 = coord.attribute("RebornStartY").as_int(0);
		Room.btRebornX2 = coord.attribute("RebornEndX").as_int(0);
		Room.btRebornY2 = coord.attribute("RebornEndY").as_int(0);

		pugi::xml_node req = room.child("Requirements");
		int iMinLevelForPK = g_ConfigRead.pk.iMinLevelForPK;

		if (strcmp(req.attribute("MinLevel").as_string(""), "MinLvlForPK") == 0)
		{
			Room.iMinLevel = iMinLevelForPK;
		}
		else
		{
			int iMinLevel = req.attribute("MinLevel").as_int(iMinLevelForPK);

			if (iMinLevel >= iMinLevelForPK)
			{
				Room.iMinLevel = iMinLevel;
			}
			else
			{
				Room.iMinLevel = 0;	// the dump keeps the old value: a new room stays at 0
				g_Log.Add("[PVP_LastManStanding] MinLevelForPK > MinLevel, iMinLevel set to MinLevelForPK (%d)", iMinLevelForPK);
			}
		}

		Room.iMaxLevel = IsMaxValue(req.attribute("MaxLevel")) ? g_ConfigRead.data.common.UserMaxLevel + g_ConfigRead.data.common.MLUserMaxLevel :
			req.attribute("MaxLevel").as_int(-1);
		Room.iMinReset = req.attribute("MinReset").as_int(0);
		Room.iMaxReset = IsMaxValue(req.attribute("MaxReset")) ? g_ResetSystem.GetMaxResets() : req.attribute("MaxReset").as_int(0x7FFFFFFF);
		Room.iMinGrandReset = req.attribute("MinGrandReset").as_int(-1);
		Room.iMaxGrandReset = req.attribute("MaxGrandReset").as_int(-1);
	}

	memset(this->m_Reward, -1, sizeof(this->m_Reward));

	for (pugi::xml_node room = main.child("RewardSettings").child("Room"); room; room = room.next_sibling("Room"))
	{
		int iRoom = room.attribute("ID").as_int(0);

		if (iRoom < 0 || iRoom >= LMS_MAX_ROOMS)
		{
			g_Log.Add("[PVP_LastManStanding] Invalid Room ID: %d", iRoom);
			continue;
		}

		int iCount = 0;

		for (pugi::xml_node reward = room.child("Reward"); reward && iCount < LMS_MAX_REWARD; reward = reward.next_sibling("Reward"), iCount++)
		{
			LMS_REWARD & Reward = this->m_Reward[iRoom][iCount];

			Reward.iMinScore = reward.attribute("MinScore").as_int(0);
			Reward.iMaxScore = IsMaxValue(reward.attribute("MaxScore")) ? 0x7FFFFFFF : reward.attribute("MaxScore").as_int(0);
			Reward.iLooserEventBagID = reward.attribute("LooserEventBagID").as_int(0);
			Reward.iWinnerEventBagID = reward.attribute("WinnerEventBagID").as_int(0);
			Reward.iLooserCP = reward.attribute("LooserCP").as_int(0);
			Reward.iWinnerCP = reward.attribute("WinnerCP").as_int(0);
		}
	}

	this->m_bStarted = false;
	this->m_iStartMinute = 0;
}

void CLastManStanding::Init()
{
}

bool CLastManStanding::IsEnable()
{
	return g_ConfigRead.server.GetStateFromEventTable(g_ConfigRead.server.GetServerType(), EV_TABLE_LMS) == true && this->m_bEnable == true;
}

// dump 1404FA710: any configured room in a state >= 1
bool CLastManStanding::IsAnyRoomActive()
{
	for (int i = 0; i < this->m_iRoomCount && i < LMS_MAX_ROOMS; i++)
	{
		if (this->m_Room[i].iState >= 1)
		{
			return true;
		}
	}

	return false;
}

void CLastManStanding::SpawnRegNPC()
{
	if (this->IsEnable() == false)
	{
		return;
	}

	if (this->m_iRegNpcIndex != -1)
	{
		gObjDel(this->m_iRegNpcIndex);
		this->m_iRegNpcIndex = -1;
	}

	int iIndex = gObjAddMonster(this->m_iRegMapNumber);

	if (iIndex == -1)
	{
		g_Log.AddC(TColor::Red, "[PVP_LastManStanding] Failed to add Registration NPC");
		return;
	}

	gObjSetMonster(iIndex, this->m_iNPCIndex);

	LPOBJ lpNpc = &gObj[iIndex];
	lpNpc->MapNumber = this->m_iRegMapNumber;
	lpNpc->X = this->m_iRegX;
	lpNpc->Y = this->m_iRegY;
	lpNpc->TX = lpNpc->X;
	lpNpc->TY = lpNpc->Y;
	lpNpc->m_OldX = lpNpc->X;
	lpNpc->m_OldY = lpNpc->Y;
	lpNpc->StartX = lpNpc->X;
	lpNpc->StartY = lpNpc->Y;
	lpNpc->Dir = this->m_iRegDir;
	lpNpc->Live = TRUE;
	lpNpc->DieRegen = 0;
	lpNpc->Type = OBJ_NPC;

	this->m_iRegNpcIndex = iIndex;
	g_Log.Add("[PVP_LastManStanding] Registration NPC Added [%d][%d][%d]", lpNpc->MapNumber, lpNpc->X, lpNpc->Y);
}

// the minute of the day; a start time of the schedule opens the event for every room
bool CLastManStanding::UpdateTime()
{
	SYSTEMTIME st;
	GetLocalTime(&st);

	this->m_iCurrentMinute = st.wHour * 60 + st.wMinute;

	if (this->m_bStarted == false)
	{
		for (std::vector<std::pair<BYTE, BYTE> >::iterator it = this->m_vtStartTime.begin(); it != this->m_vtStartTime.end(); it++)
		{
			if (it->first == st.wHour && it->second == st.wMinute)
			{
				this->m_bStarted = true;
				this->m_iStartMinute = it->first * 60 + it->second;
				return true;
			}
		}

		return false;
	}

	return true;
}

void CLastManStanding::Run()
{
	if (this->IsEnable() == false || this->UpdateTime() == false)
	{
		return;
	}

	for (int i = 0; i < LMS_MAX_ROOMS; i++)
	{
		switch (this->m_Room[i].iState)
		{
			case LMS_STATE_NONE:			this->ProcNone(i);			break;
			case LMS_STATE_REG_OPEN:		this->ProcRegOpen(i);		break;
			case LMS_STATE_START_NOTICE:	this->ProcStartNotice(i);	break;
			case LMS_STATE_BATTLE:			this->ProcBattle(i);		break;
			case LMS_STATE_END:				this->ProcEnd(i);			break;
		}
	}
}

void CLastManStanding::ProcNone(int iRoom)
{
	if (this->m_iCurrentMinute != this->m_iStartMinute)
	{
		return;
	}

	if (iRoom == 0)
	{
		this->SendRegNoticeToAll(357);	// dump 1404FAD50
	}

	this->KickOutOfCage();
	this->SetState(iRoom, LMS_STATE_REG_OPEN);
	g_Log.Add("[PVP_LastManStanding] Room [%d] - State = EVENT_REG_OPEN", iRoom);
}

void CLastManStanding::ProcRegOpen(int iRoom)
{
	if (this->m_iCurrentMinute != this->m_iStartMinute + this->m_iRegTime)
	{
		return;
	}

	if (iRoom == 0)
	{
		this->SendRegNoticeToAll(358);	// dump 1404FAE70
	}

	if (this->m_Room[iRoom].iRegCount < this->m_iMinPlayers)
	{
		this->EndEvent(iRoom);
		g_Log.Add("[PVP_LastManStanding] Room [%d] - NOT ENOUGH USER, State = EVENT_END", iRoom);
		return;
	}

	this->SetState(iRoom, LMS_STATE_START_NOTICE);
	this->MoveAllUser(iRoom);
	g_Log.Add("[PVP_LastManStanding] Room [%d] - State = EVENT_START_NOTICE", iRoom);
}

void CLastManStanding::ProcStartNotice(int iRoom)
{
	if (this->m_iCurrentMinute != this->m_iStartMinute + this->m_iRegTime + 1)
	{
		return;
	}

	if (iRoom == 0)
	{
		this->SendRegNoticeToAll(359);	// dump 1404FAFB0
	}

	this->SetState(iRoom, LMS_STATE_BATTLE);
	g_Log.Add("[PVP_LastManStanding] Room [%d] - State = EVENT_BATTLE", iRoom);
}

bool CLastManStanding::IsTimeOver()
{
	return this->m_iCurrentMinute >= this->m_iDuration + this->m_iRegTime + this->m_iStartMinute + 1;
}

int CLastManStanding::GetBestScoreUser(int iRoom)
{
	int iBestScore = 0;
	int iBestUser = -1;

	for (int i = 0; i < LMS_MAX_USER_PER_ROOM; i++)
	{
		if (this->m_Room[iRoom].User[i].iIndex > 0 && this->m_Room[iRoom].User[i].iScore > iBestScore)
		{
			iBestScore = this->m_Room[iRoom].User[i].iScore;
			iBestUser = this->m_Room[iRoom].User[i].iIndex;
		}
	}

	return iBestUser;
}

static bool SortLMSUserByScore(const LMS_USER & a, const LMS_USER & b)
{
	return a.iScore > b.iScore;
}

// the players that left the map or the game are out; one player left or the time over ends the room with the rewards
void CLastManStanding::ProcBattle(int iRoom)
{
	LMS_ROOM & Room = this->m_Room[iRoom];

	for (int i = 0; i < LMS_MAX_USER_PER_ROOM; i++)
	{
		int aIndex = Room.User[i].iIndex;

		if (aIndex > 0 && (gObj[aIndex].MapNumber != this->m_iMapNumber || gObj[aIndex].Connected != PLAYER_PLAYING))
		{
			this->DelUser(aIndex);
			g_Log.Add("[PVP_LastManStanding] User %s left the map or game.", gObj[aIndex].Name);
		}
	}

	bool bTimeOver = this->IsTimeOver();

	if (Room.iLiveCount != 1 && bTimeOver == false)
	{
		return;
	}

	int iBestUser = -1;

	if (this->m_bBestScoreWinner == true)
	{
		iBestUser = this->GetBestScoreUser(iRoom);
	}

	std::stable_sort(Room.User, Room.User + LMS_MAX_USER_PER_ROOM, SortLMSUserByScore);

	int iRewarded = 0;

	for (int i = 0; i < LMS_MAX_USER_PER_ROOM; i++)
	{
		LMS_USER & User = Room.User[i];

		if (User.iIndex <= 0 || User.bRewarded == true || iRewarded > this->m_iMaxUsersToReward)
		{
			continue;
		}

		if (((bTimeOver == false && Room.iLiveCount == 1) || (this->m_bBestScoreWinner == true && User.iIndex == iBestUser)) && User.iScore > 0)
		{
			User.bWinner = true;
		}

		if (Room.iLiveCount == 1 || this->m_bRewardOnTimeOver == true)
		{
			this->RewardUser(User, iRoom);

			if (this->m_bRewardOnTimeOver == true)
			{
				iRewarded++;
			}
		}
	}

	if (bTimeOver == true && iBestUser <= 0)
	{
		this->SendNoticeToAll(348, iRoom);
		g_Log.Add("[PVP_LastManStanding] Room [%d] - State = OVER_TIME", iRoom);
	}

	this->EndEvent(iRoom);
}

void CLastManStanding::ProcEnd(int iRoom)
{
	if (GetTickCount64() - this->m_dwEndTick >= (ULONGLONG)this->m_iTownSpawn * 1000)
	{
		this->ClearRoom(iRoom);
	}
}

void CLastManStanding::EndEvent(int iRoom)
{
	this->m_dwEndTick = GetTickCount64();
	this->SetState(iRoom, LMS_STATE_END);
}

// back to town, the room is free again; the last room resets the event
void CLastManStanding::ClearRoom(int iRoom)
{
	LMS_ROOM & Room = this->m_Room[iRoom];

	for (int i = 0; i < LMS_MAX_USER_PER_ROOM; i++)
	{
		int aIndex = Room.User[i].iIndex;

		if (aIndex > 0)
		{
			if (gObjIsConnectedGP(aIndex) == TRUE && gObj[aIndex].MapNumber == this->m_iMapNumber)	// dump 1404FC840
			{
				gObjMoveGate(aIndex, LMS_GATE_TOWN);
			}

			this->DelUser(aIndex);
		}
	}

	this->SetState(iRoom, LMS_STATE_NONE);
	Room.iRegCount = 0;
	g_Log.Add("[PVP_LastManStanding] Room [%d] Event ended", iRoom);

	for (int i = 0; i < LMS_MAX_ROOMS; i++)
	{
		if (this->m_Room[i].iState != LMS_STATE_NONE)
		{
			return;
		}
	}

	for (int i = 0; i < LMS_MAX_ROOMS; i++)
	{
		memset(this->m_Room[i].User, 0, sizeof(this->m_Room[i].User));
	}

	this->m_bStarted = false;
	this->m_iStartMinute = 0;
	g_Log.Add("[PVP_LastManStanding] All rooms cleared, event reset");
}

// the registered players to a random place of the reborn area of their room
void CLastManStanding::MoveAllUser(int iRoom)
{
	LMS_ROOM & Room = this->m_Room[iRoom];

	if (Room.iState != LMS_STATE_START_NOTICE)
	{
		return;
	}

	int iRangeX = max(Room.btRebornX2 - Room.btRebornX1, 1);
	int iRangeY = max(Room.btRebornY2 - Room.btRebornY1, 1);

	for (int i = 0; i < LMS_MAX_USER_PER_ROOM; i++)
	{
		int aIndex = Room.User[i].iIndex;

		if (aIndex <= 0)
		{
			continue;
		}

		if (gObjIsConnectedGP(aIndex) == FALSE)
		{
			g_Log.Add("[PVP_LastManStanding] Room [%d] Failed to move user [%s] - User is offline", iRoom, gObj[aIndex].Name);
			this->DelUser(aIndex);
			continue;
		}

		Room.iLiveCount++;

		int x = rand() % iRangeX + Room.btRebornX1;
		int y = rand() % iRangeY + Room.btRebornY1;

		gObjTeleport(aIndex, this->m_iMapNumber, x, y);
		g_Log.Add("[PVP_LastManStanding] Room [%d] Moved user [%s] to [%d, %d]", iRoom, gObj[aIndex].Name, x, y);
	}
}

// the players on the area of a room out of the event go back to town when the registration opens
void CLastManStanding::KickOutOfCage()
{
	for (int n = g_ConfigRead.server.GetObjectStartUserIndex(); n < g_ConfigRead.server.GetObjectMax(); n++)
	{
		if (gObjIsConnectedGP(n) == FALSE || this->IsInRoomArea(n) == false)
		{
			continue;
		}

		gObjMoveGate(n, LMS_GATE_TOWN);
		g_Log.Add("[PVP_LastManStanding] Unauthorized user %d moved out of the cage", n);
		GSProtocol.GCServerMsgStringSend(Lang.GetText(gObj[n].m_iLangID, 860), n, 1);
	}
}

int CLastManStanding::FindRoom(LPOBJ lpObj)
{
	int iLevel = EventGetEntryLevel(lpObj);	// level + master level
	int iGrandReset = lpObj->m_PlayerData->m_iGrandResets;
	int iReset = lpObj->m_PlayerData->m_iResets;

	for (int i = 0; i < LMS_MAX_ROOMS; i++)
	{
		LMS_ROOM & Room = this->m_Room[i];

		if ((Room.iMinGrandReset == -1 || iGrandReset >= Room.iMinGrandReset) && (Room.iMaxGrandReset == -1 || iGrandReset <= Room.iMaxGrandReset) &&
			(Room.iMinReset == -1 || iReset >= Room.iMinReset) && (Room.iMaxReset == -1 || iReset <= Room.iMaxReset) &&
			iLevel >= Room.iMinLevel && iLevel <= Room.iMaxLevel)
		{
			return i;
		}
	}

	return -1;
}

int CLastManStanding::AddUser(int aIndex)
{
	if (gObjIsConnectedGP(aIndex) == FALSE)
	{
		return -1;
	}

	int iRoom = this->FindRoom(&gObj[aIndex]);

	if (iRoom == -1)
	{
		return 0;
	}

	LMS_ROOM & Room = this->m_Room[iRoom];

	for (int i = 0; i < LMS_MAX_USER_PER_ROOM; i++)
	{
		if (Room.User[i].iIndex != 0)
		{
			continue;
		}

		memset(&Room.User[i], 0, sizeof(LMS_USER));
		Room.User[i].iIndex = aIndex;
		gObj[aIndex].m_PlayerData->RegisterdLMS = 1;
		gObj[aIndex].m_PlayerData->RegisteredLMSRoom = iRoom;
		Room.iRegCount++;

		g_Log.Add("[PVP_LastManStanding][%s][%s] Register on room [%d]", gObj[aIndex].AccountID, gObj[aIndex].Name, iRoom);
		return 1;
	}

	return 0;
}

// out of the room with the ranking of the player
void CLastManStanding::DelUser(int aIndex)
{
	if (ObjectMaxRange(aIndex) == false || gObj[aIndex].m_PlayerData == NULL)
	{
		return;
	}

	int iRoom = gObj[aIndex].m_PlayerData->RegisteredLMSRoom;

	if (iRoom < 0 || iRoom >= LMS_MAX_ROOMS)
	{
		g_Log.Add("[PVP_LastManStanding] Invalid room %d for user %d", iRoom, aIndex);
		return;
	}

	LMS_ROOM & Room = this->m_Room[iRoom];

	for (int i = 0; i < LMS_MAX_USER_PER_ROOM; i++)
	{
		if (Room.User[i].iIndex != aIndex)
		{
			continue;
		}

		this->GDReqSaveRanking(aIndex, Room.User[i].iScore, Room.User[i].iDeaths, Room.User[i].bWinner);
		memset(&Room.User[i], 0, sizeof(LMS_USER));

		if (gObjIsConnectedGP(aIndex) == TRUE)
		{
			gObj[aIndex].m_PlayerData->RegisterdLMS = 0;
			gObj[aIndex].m_PlayerData->RegisteredLMSRoom = -1;
			Room.iLiveCount--;
			g_Log.Add("[PVP_LastManStanding] Room [%d] Delete user [%s]", iRoom, gObj[aIndex].Name);

			if (Room.iState == LMS_STATE_REG_OPEN)
			{
				Room.iRegCount--;
			}
		}

		return;
	}

	g_Log.Add("[PVP_LastManStanding] DelUser() user not found: %d", aIndex);
}

void CLastManStanding::UserQuit(int aIndex)
{
	if (ObjectMaxRange(aIndex) == false)
	{
		g_Log.Add("[PVP_LastManStanding] Invalid user index %d", aIndex);
		return;
	}

	int iRoom = gObj[aIndex].m_PlayerData->RegisteredLMSRoom;

	if (iRoom < 0 || iRoom >= LMS_MAX_ROOMS)
	{
		g_Log.Add("[PVP_LastManStanding] Invalid room %d for user %d", iRoom, aIndex);
		return;
	}

	LMS_ROOM & Room = this->m_Room[iRoom];

	for (int i = 0; i < LMS_MAX_USER_PER_ROOM; i++)
	{
		if (Room.User[i].iIndex != aIndex)
		{
			continue;
		}

		memset(&Room.User[i], 0, sizeof(LMS_USER));
		gObj[aIndex].m_PlayerData->RegisterdLMS = 0;
		gObj[aIndex].m_PlayerData->RegisteredLMSRoom = -1;

		if (Room.iState >= LMS_STATE_START_NOTICE)
		{
			if (Room.iLiveCount > 0)
			{
				Room.iLiveCount--;
			}
		}
		else if (Room.iState == LMS_STATE_REG_OPEN && Room.iRegCount > 0)
		{
			Room.iRegCount--;
		}

		g_Log.Add("[PVP_LastManStanding] Room [%d] Delete user [%s]", iRoom, gObj[aIndex].Name);
		return;
	}

	g_Log.Add("[PVP_LastManStanding]  UserQuit() user not found: %d ", aIndex);
}

void CLastManStanding::UserDie(int aIndex, int aKillerIndex)
{
	int iRoom = gObj[aIndex].m_PlayerData->RegisteredLMSRoom;

	if (iRoom < 0 || iRoom >= LMS_MAX_ROOMS)
	{
		g_Log.Add("[PVP_LastManStanding] Invalid room %d for user %d", iRoom, aIndex);
		return;
	}

	LMS_ROOM & Room = this->m_Room[iRoom];

	if (Room.iState != LMS_STATE_BATTLE)
	{
		return;
	}

	int iFound = 0;

	for (int i = 0; i < LMS_MAX_USER_PER_ROOM && iFound < 2; i++)
	{
		if (Room.User[i].iIndex == aIndex)
		{
			Room.User[i].iDeaths++;
			g_Log.Add("[PVP_LastManStanding] Room [%d] User [%s] Killed by [%s], Deaths: [%d]", iRoom, gObj[aIndex].Name, gObj[aKillerIndex].Name, Room.User[i].iDeaths);
			iFound++;
		}
		else if (Room.User[i].iIndex == aKillerIndex)
		{
			Room.User[i].iScore++;
			MsgOutput(aKillerIndex, Lang.GetText(gObj[aKillerIndex].m_iLangID, 363), Room.User[i].iScore);
			g_Log.Add("[PVP_LastManStanding] Room [%d] User [%s] Killed [%s], Score: [%d]", iRoom, gObj[aKillerIndex].Name, gObj[aIndex].Name, Room.User[i].iScore);
			iFound++;
		}
	}
}

// KickDieCount deaths: out of the event (back to town by the respawn)
bool CLastManStanding::KickCheck(int aIndex)
{
	int iRoom = gObj[aIndex].m_PlayerData->RegisteredLMSRoom;

	if (iRoom < 0 || iRoom >= LMS_MAX_ROOMS)
	{
		g_Log.Add("[PVP_LastManStanding] Invalid room %d for user %d", iRoom, aIndex);
		return false;
	}

	LMS_ROOM & Room = this->m_Room[iRoom];

	if (Room.iState != LMS_STATE_BATTLE)
	{
		return false;
	}

	for (int i = 0; i < LMS_MAX_USER_PER_ROOM; i++)
	{
		if (Room.User[i].iIndex == aIndex)
		{
			if (Room.User[i].iDeaths >= Room.iKickDieCount)
			{
				this->DelUser(aIndex);
				GSProtocol.GCServerMsgStringSend(Lang.GetText(gObj[aIndex].m_iLangID, 361), aIndex, 1);
				return true;
			}

			return false;
		}
	}

	return false;
}

// back to a random place of the reborn area of the room
void CLastManStanding::RegenUser(int aIndex)
{
	LPOBJ lpObj = &gObj[aIndex];
	int iRoom = lpObj->m_PlayerData->RegisteredLMSRoom;

	if (iRoom < 0 || iRoom >= LMS_MAX_ROOMS)
	{
		g_Log.Add("[PVP_LastManStanding] Invalid room index %d for player %d", iRoom, aIndex);
		return;
	}

	LMS_ROOM & Room = this->m_Room[iRoom];
	bool bFound = false;

	for (int i = 0; i < Room.iRegCount && i < LMS_MAX_USER_PER_ROOM; i++)
	{
		if (Room.User[i].iIndex == aIndex)
		{
			bFound = true;
			break;
		}
	}

	if (bFound == false)
	{
		g_Log.Add("[PVP_LastManStanding] Player %d not found in room %d", aIndex, iRoom);
		return;
	}

	int iRangeX = max(Room.btRebornX2 - Room.btRebornX1, 1);
	int iRangeY = max(Room.btRebornY2 - Room.btRebornY1, 1);

	lpObj->MapNumber = this->m_iMapNumber;
	lpObj->X = rand() % iRangeX + Room.btRebornX1;
	lpObj->Y = rand() % iRangeY + Room.btRebornY1;

	GSProtocol.GCServerMsgStringSend(Lang.GetText(gObj[aIndex].m_iLangID, 413), aIndex, 1);
	g_Log.Add("[PVP_LastManStanding] Player %d regenerated to battle zone at (%d, %d)", aIndex, lpObj->X, lpObj->Y);
}

bool CLastManStanding::IsOnEventMap(int aIndex)
{
	return gObjIsConnectedGP(aIndex) == TRUE && gObj[aIndex].MapNumber == this->m_iMapNumber;
}

bool CLastManStanding::IsRegistered(int aIndex)
{
	return gObjIsConnectedGP(aIndex) == TRUE && gObj[aIndex].m_PlayerData->RegisterdLMS == 1;
}

int CLastManStanding::GetUserState(int aIndex)
{
	if (gObjIsConnectedGP(aIndex) == FALSE)
	{
		return LMS_STATE_NONE;
	}

	int iRoom = gObj[aIndex].m_PlayerData->RegisteredLMSRoom;

	return (iRoom >= 0 && iRoom < LMS_MAX_ROOMS) ? this->m_Room[iRoom].iState : LMS_STATE_NONE;
}

bool CLastManStanding::IsInRoomArea(int aIndex)
{
	if (ObjectMaxRange(aIndex) == false)
	{
		return false;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->MapNumber != this->m_iMapNumber)
	{
		return false;
	}

	for (int i = 0; i < LMS_MAX_ROOMS; i++)
	{
		const LMS_ROOM & Room = this->m_Room[i];

		if (lpObj->X >= Room.btX1 && lpObj->X <= Room.btX2 && lpObj->Y >= Room.btY1 && lpObj->Y <= Room.btY2)
		{
			return true;
		}
	}

	return false;
}

bool CLastManStanding::IsBattle(LPOBJ lpObj, LPOBJ lpTargetObj)
{
	return lpObj->Type == OBJ_USER && lpTargetObj->Type == OBJ_USER && lpObj->m_PlayerData->RegisterdLMS == 1 &&
		lpTargetObj->m_PlayerData->RegisterdLMS == 1 && this->IsInRoomArea(lpObj->m_Index) == true && this->IsInRoomArea(lpTargetObj->m_Index) == true;
}

// % of the damage of the attacker that stays: DamageReduction, or 100 - DamageReduction * (kills + 1) with
// DRMultiplyByKillPoint, never below DamageReductionLimit
int CLastManStanding::GetDamageReduction(int aIndex)
{
	int iRoom = gObj[aIndex].m_PlayerData->RegisteredLMSRoom;

	if (iRoom < 0 || iRoom >= LMS_MAX_ROOMS)
	{
		g_Log.Add("[PVP_LastManStanding] Invalid room %d for user %d", iRoom, aIndex);
		return 100;
	}

	LMS_ROOM & Room = this->m_Room[iRoom];

	if (Room.iState != LMS_STATE_BATTLE)
	{
		return 100;
	}

	int iRate = 100;

	for (int i = 0; i < LMS_MAX_USER_PER_ROOM; i++)
	{
		if (Room.User[i].iIndex != aIndex)
		{
			continue;
		}

		iRate = Room.bDRMultiplyByKillPoint == true ? 100 - Room.iDamageReduction * (Room.User[i].iScore + 1) : Room.iDamageReduction;
		iRate = min(iRate, 100);
		break;
	}

	return max(iRate, this->m_iDamageReductionLimit);
}

bool CLastManStanding::NpcTalk(LPOBJ lpNpc, LPOBJ lpObj)
{
	if (this->IsEnable() == false || lpNpc->Type != OBJ_NPC)
	{
		return true;
	}

	if (this->m_Room[0].iState != LMS_STATE_REG_OPEN)
	{
		GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID, 395), lpObj->m_Index, 1);
		return false;
	}

	if (this->IsRegistered(lpObj->m_Index) == true)
	{
		GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID, 396), lpObj->m_Index, 1);
		return false;
	}

	if (lpObj->PartyNumber >= 0)
	{
		GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID, 397), lpObj->m_Index, 1);
		return false;
	}

	int iRoom = this->FindRoom(lpObj);

	if (iRoom == -1)
	{
		GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID, 356), lpObj->m_Index, 1);
		return false;
	}

	LMS_ROOM & Room = this->m_Room[iRoom];

	if (Room.iRegCount >= this->m_iMaxPlayers || Room.iRegCount >= LMS_MAX_USER_PER_ROOM)
	{
		GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID, 355), lpObj->m_Index, 1);
		return false;
	}

	for (int i = 0; i < LMS_MAX_USER_PER_ROOM; i++)
	{
		int aIndex = Room.User[i].iIndex;

		if (aIndex <= 0 || ObjectMaxRange(aIndex) == false || gObj[aIndex].m_PlayerData == NULL)
		{
			continue;
		}

		if ((this->m_bAllowSameIPUser == false && strcmp(gObj[aIndex].m_PlayerData->Ip_addr, lpObj->m_PlayerData->Ip_addr) == 0) ||
			(this->m_bAllowSameHWIDUser == false && strcmp(gObj[aIndex].m_PlayerData->HWID, lpObj->m_PlayerData->HWID) == 0))
		{
			GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID, 362), lpObj->m_Index, 1);
			return false;
		}
	}

	if (this->m_bReqSpecialItem == true &&
		gObjGetItemCountInIventory(lpObj->m_Index, ITEM_GET_TYPE(this->m_iItemCode), ITEM_GET_INDEX(this->m_iItemCode), this->m_iItemLevel) < this->m_iItemCount)
	{
		MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID, 398), this->m_iItemCount, ItemAttribute[this->m_iItemCode].Name);
		return false;
	}

	if (this->m_iReqMoney > 0 && lpObj->m_PlayerData->Money < this->m_iReqMoney)
	{
		MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID, 399), this->m_iReqMoney);
		return false;
	}

	if (this->AddUser(lpObj->m_Index) != 1)
	{
		GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID, 356), lpObj->m_Index, 1);
		return true;
	}

	if (this->m_bReqSpecialItem == true)
	{
		gObjDeleteItemCount(lpObj, this->m_iItemCode, this->m_iItemCount, "PVP_LastManStanding");	// dump 1404FC31D
	}

	if (this->m_iReqMoney > 0)
	{
		lpObj->m_PlayerData->Money -= this->m_iReqMoney;
		GSProtocol.GCMoneySend(lpObj->m_Index, lpObj->m_PlayerData->Money);
	}

	GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID, 400), lpObj->m_Index, 1);
	return true;
}

// S22 IGC.GameServer_R_dump.exe sub_1404FBB60: one item of the EventBag of the score range (winner or looser) in the character
// Gremory Case and the Gens contribution; the winner notice to the registered users
void CLastManStanding::RewardUser(const LMS_USER & User, int iRoom)
{
	if (ObjectMaxRange(User.iIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[User.iIndex];

	for (int i = 0; i < LMS_MAX_REWARD; i++)
	{
		const LMS_REWARD & Reward = this->m_Reward[iRoom][i];

		if (Reward.iMinScore <= -1 || Reward.iMaxScore <= -1 || User.iScore < Reward.iMinScore || User.iScore > Reward.iMaxScore)
		{
			continue;
		}

		int iEventBagID = User.bWinner == true ? Reward.iWinnerEventBagID : Reward.iLooserEventBagID;
		int iContributePoint = User.bWinner == true ? Reward.iWinnerCP : Reward.iLooserCP;

		if (iEventBagID > -1)
		{
			CItem Item;
			time_t Duration = 0;

			// dump 1404FBC83: the item of the bag type 3 (BAG_EVENT), no Zen; only an item goes on
			if (g_BagManager.GetItemFromBag(lpObj->m_Index, BAG_EVENT, iEventBagID, lpObj->m_Index, false, Item, Duration) == 1)
			{
				// dump 1404FBCAD / 1404FBD55: character storage, Use Type 17 with its GremoryCase.xml days
				_stGremoryCaseItem stItem;
				stItem.btStorageType = GC_STORAGE_CHARACTER;
				stItem.btRewardSource = GC_REWARD_EVENT_ITEMS;
				stItem.wItemID = Item.m_Type;
				stItem.btItemLevel = Item.m_Level;
				stItem.btItemDurability = Item.m_Durability;
				stItem.btItemSkill = Item.m_Option1;
				stItem.btItemLuck = Item.m_Option2;
				stItem.btItemOption = Item.m_Option3;
				stItem.btItemExcOption = Item.m_NewOption;
				stItem.btItemSetOption = Item.m_SetOption;
				stItem.btItemMainAttribute = Item.m_BonusSocketOption;
				g_GremoryCase.GDReqAddItemToGremoryCase(lpObj->m_Index, stItem, g_GremoryCase.GetRewardExpiryTime(GC_REWARD_EVENT_ITEMS));

				g_Log.Add("[PVP_LastManStanding] GC Reward Item [%s][%s] Room[%d] Score[%d] : Item: [(%s)%d] Level:[%d] Skill:[%d] Luck:[%d] Option[%d], Set:[%d], Exc:[%d], Duration:[%I64d]",
					lpObj->AccountID, lpObj->Name, iRoom + 1, User.iScore, ItemAttribute[Item.m_Type].Name, Item.m_Type, Item.m_Level,
					Item.m_Option1, Item.m_Option2, Item.m_Option3, Item.m_SetOption, Item.m_NewOption, (__int64)Duration);
				MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID,780), Lang.GetText(lpObj->m_iLangID,781));	// dump 1404FBE2B
			}
		}

		if (iContributePoint > 0)
		{
			g_GensSystem.AddContributePoint(lpObj, iContributePoint);
		}

		break;
	}

	if (User.bWinner == true)
	{
		NOTICE_LANG Notice;

		for (int i = 0; i < MAX_NOTICE_LANG; i++)
		{
			TNotice::MakeNoticeLang(&Notice, 0, i, Lang.GetText(i, 360), lpObj->Name, iRoom + 1, User.iScore);
		}

		for (int n = g_ConfigRead.server.GetObjectStartUserIndex(); n < g_ConfigRead.server.GetObjectMax(); n++)
		{
			if (gObj[n].Connected == PLAYER_PLAYING && gObj[n].Type == OBJ_USER && gObj[n].m_PlayerData->RegisterdLMS == 1)
			{
				TNotice::SendNoticeLangToUser(n, &Notice);
			}
		}
	}
}

// dump 1404FAD50 / 1404FAE70 / 1404FAFB0: the text of each language with the registration time and the registration map name of
// that language (1404F8FC0 type 1), 14064CE80 x6 + 14064CF80
void CLastManStanding::SendRegNoticeToAll(int iTextID)
{
	NOTICE_LANG Notice;

	memset(&Notice, 0, sizeof(Notice));

	for (int i = 0; i < MAX_NOTICE_LANG; i++)
	{
		TNotice::MakeNoticeLang(&Notice, 0, i, Lang.GetText(i, iTextID), this->m_iRegTime, Lang.GetMap(i, this->m_iRegMapNumber));
	}

	TNotice::SendNoticeLangToAllUser(&Notice);
}

void CLastManStanding::SendNoticeToAll(int iTextID, ...)
{
	NOTICE_LANG Notice;

	va_list pArguments;
	va_start(pArguments, iTextID);
	TNotice::MakeNoticeLangV(&Notice, 0, iTextID, pArguments);
	va_end(pArguments);

	TNotice::SendNoticeLangToAllUser(&Notice);
}

void CLastManStanding::GDReqSaveRanking(int aIndex, int iScore, int iDeaths, int iWinner)
{
	if (ObjectMaxRange(aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	PMSG_REQ_LMS_RANKING_SAVE pMsg;
	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xBD, 0x04, sizeof(pMsg));
	memcpy(pMsg.szAccountID, lpObj->AccountID, MAX_ACCOUNT_LEN);
	memcpy(pMsg.szName, lpObj->Name, MAX_ACCOUNT_LEN);
	pMsg.iServerCode = g_ConfigRead.server.GetGameServerCode();
	pMsg.iDbClass = lpObj->Class << 4;
	pMsg.iScore = iScore;
	pMsg.iDeaths = iDeaths;
	pMsg.iWinner = iWinner;

	wsExDbCli.DataSend((char *)&pMsg, pMsg.h.size);
}
