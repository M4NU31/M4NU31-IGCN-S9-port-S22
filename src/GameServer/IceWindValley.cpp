//////////////////////////////////////////////////////////////////////
// IceWindValley.cpp
#include "stdafx.h"
#include "CustomRankSystem.h"
#include "IceWindValley.h"
#include "user.h"
#include "protocol.h"
#include "ProtocolCodes.h"
#include "DSProtocol.h"
#include "TLog.h"
#include "TNotice.h"
#include "Lang.h"
#include "configread.h"
#include "GuildClass.h"
#include "GensSystem.h"
#include "BagManager.h"
#include "BuffEffectSlot.h"
#include "BuffEffect.h"
#include "GMMng.h"
#include "winutil.h"
#include "giocp.h"
#include "GameMain.h"

CIceWindValley g_IceWindValley;

static void IceWindReadReward(pugi::xml_node node, ICEWIND_REWARD * lpReward)
{
	lpReward->iWCoin = node.attribute("EqualWC").as_int(0);
	lpReward->iGoblinPoint = node.attribute("EqualGP").as_int(0);
	lpReward->iRuud = node.attribute("EqualRuud").as_int(0);
	lpReward->iContribution = node.attribute("EqualContribution").as_int(0);
	lpReward->iBuffId = node.attribute("BuffId").as_int(0);
	lpReward->iBuffDuration = node.attribute("BuffDuration").as_int(0);
	lpReward->iBuffEffect = node.attribute("BuffEffect").as_int(0);
	lpReward->iBuffEffectValue = node.attribute("BuffEffectValue").as_int(0);
	lpReward->bEventBag = node.attribute("EventBagReward").as_int(0) != 0;
}

// S22 IGC.GameServer_R_dump.exe sub_140338AC0: owner initialization. Local SDK battle deadline is transient seconds.
// Native minute-of-day timeout sub_14033AB40 fails at midnight; the local deadline preserves configured duration/minute precision.
CIceWindValley::CIceWindValley()
{
	this->m_bEnable = false;
	this->m_iState = ICEWIND_STATE_CLOSED;
	this->m_ui64RegisterTick = 0;
	this->m_iRegDuration = 0;
	this->m_iStartMinute = 0;
	this->m_iDuration = 0;
	this->m_tBattleEnd = 0;
	this->m_iSitTime = 0;
	this->m_iSitIndex = -1;
	this->m_iSitGuild = 0;
	this->m_iLeaveTime = 0;
	this->m_bWinner = false;
	this->m_iWinnerGuild = 0;
	this->m_iOwnerGuild = 0;
	this->m_bGuildListLoaded = false;
	this->m_bCastleDataLoaded = false;
	this->m_iPendingState = -1;
	this->m_bDataRequested = false;
	this->m_bSeatEmpty = true;
}

CIceWindValley::~CIceWindValley()
{
}

void CIceWindValley::Load(LPSTR szFile)
{
	this->m_bEnable = false;
	this->m_vtSchedule.clear();

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("Error loading %s file (%s)", szFile, res.description());
		return;
	}

	pugi::xml_node main = file.child("IceWindValley");

	this->m_bEnable = main.attribute("Enabled").as_bool(false);
	this->m_iType = main.attribute("Type").as_int(1);
	this->m_iServerCode = main.attribute("ServerCode").as_int(0);

	for (pugi::xml_node start = main.child("Schedule").child("Start"); start; start = start.next_sibling("Start"))
	{
		ICEWIND_SCHEDULE Schedule;

		Schedule.iDayOfWeek = start.attribute("DayOfWeek").as_int(0);
		Schedule.iRegHour = start.attribute("RegHour").as_int(0);
		Schedule.iRegMinute = start.attribute("RegMinute").as_int(0);
		Schedule.iRegDuration = start.attribute("RegDuration").as_int(0);
		Schedule.iHour = start.attribute("Hour").as_int(0);
		Schedule.iMinute = start.attribute("Minute").as_int(0);
		Schedule.iDuration = start.attribute("Duration").as_int(0);

		this->m_vtSchedule.push_back(Schedule);
	}

	pugi::xml_node cond = main.child("ApplicationConditions");

	this->m_iMinGuildMember = cond.attribute("MinGuildMember").as_int(1);
	this->m_iMaxGuildMember = cond.attribute("MaxGuildMember").as_int(80);
	this->m_iWCoin = cond.attribute("WCoin").as_int(0);
	this->m_iGoblinPoint = cond.attribute("GoblinPoint").as_int(0);
	this->m_iRuud = cond.attribute("Ruud").as_int(0);
	this->m_iZen = cond.attribute("Zen").as_int(0);
	this->m_iContribution = cond.attribute("Contribution").as_int(0);

	pugi::xml_node settings = main.child("Settings");

	this->m_bBlockMoveDevias3 = settings.attribute("BlockMoveDevias3").as_int(0) != 0;
	this->m_iMaxLeaveTime = settings.attribute("MaxLeaveTime").as_int(30);
	this->m_iTotalSitdownTime = settings.attribute("TotalSitdownTime").as_int(60);
	this->m_iPlayType = settings.attribute("PlayType").as_int(0);
	this->m_bGuildAssistantCanSit = settings.attribute("GuildAssistantCanSit").as_int(0) != 0;
	this->m_bGuildMemberCanSit = settings.attribute("GuildMemberCanSit").as_int(0) != 0;
	this->m_bVibrationEffect = settings.attribute("VibrationEffect").as_int(0) != 0;
	this->m_iVibrationDuration = settings.attribute("VibrationDuration").as_int(0);
	this->m_bApplyFlameEffect = settings.attribute("ApplyFlameEffect").as_int(0) != 0;
	this->m_bHideUnregisteredPlayer = settings.attribute("HideUnregisteredPlayer").as_int(0) != 0;
	this->m_bMoveToDevias = settings.attribute("EventStartMoveToDevias").as_int(0) != 0;
	this->m_iMoveGateID = settings.attribute("MoveGateID").as_int(0);

	IceWindReadReward(main.child("RewardsLeader"), &this->m_RewardLeader);
	IceWindReadReward(main.child("RewardsMember"), &this->m_RewardMember);
	IceWindReadReward(main.child("RewardsPlayer"), &this->m_RewardPlayer);

	pugi::xml_node lord = main.child("CityLord");

	this->m_bCityLordMap = lord.attribute("EnableMap").as_int(0) != 0;
	this->m_iCityLordMap = lord.attribute("Map").as_int(0);
	this->m_iCityLordNpc = lord.attribute("NPC").as_int(0);
	this->m_iCityLordNpcMap = lord.attribute("NPCMap").as_int(0);
	this->m_iCityLordNpcX = lord.attribute("NPCX").as_int(0);
	this->m_iCityLordNpcY = lord.attribute("NPCY").as_int(0);
	this->m_iCityLordGate = lord.attribute("Gate").as_int(0);

	pugi::xml_node area = main.child("CastleArea");

	this->m_iCastleStartX = area.attribute("StartX").as_int(0);
	this->m_iCastleStartY = area.attribute("StartY").as_int(0);
	this->m_iCastleEndX = area.attribute("EndX").as_int(0);
	this->m_iCastleEndY = area.attribute("EndY").as_int(0);

	for (int i = 0; i < MAX_ICEWIND_STRING; i++)
	{
		this->m_strString[i].clear();
	}

	for (pugi::xml_node str = main.child("Strings").child("String"); str; str = str.next_sibling("String"))
	{
		int iID = str.attribute("Id") ? str.attribute("Id").as_int(-1) : str.attribute("ID").as_int(-1);

		if (iID >= 0 && iID < MAX_ICEWIND_STRING)
		{
			this->m_strString[iID] = str.attribute("Text").as_string("");
		}
	}

	// dump ReadConfig_3 140338C00: a load asks the DataServer again (timer 1002)
	g_Log.AddC(TColor::DeepSkyBlue, "[IceWindCastle Event] File loaded");
	this->m_bDataRequested = false;
}

const char * CIceWindValley::GetString(int iID)
{
	return (iID >= 0 && iID < MAX_ICEWIND_STRING) ? this->m_strString[iID].c_str() : "";
}

void CIceWindValley::SendNoticeAll(LPSTR szMsg)
{
	PMSG_NOTICE pNotice;

	TNotice::MakeNoticeMsg(&pNotice, 0, szMsg);
	TNotice::SendNoticeToAllUser(&pNotice);
}

bool CIceWindValley::IsEventServer()
{
	return this->m_bEnable == true && g_ConfigRead.server.GetServerType() != SERVER_BATTLECORE &&
		g_ConfigRead.server.GetGameServerCode() == this->m_iServerCode;
}

_GUILD_INFO_STRUCT * CIceWindValley::GetGuild(int iGuildNumber)
{
	return Guild.SearchGuild_Number(iGuildNumber);
}

// dump 14033ACC0: inside the castle area of Devias
bool CIceWindValley::IsInCastle(OBJECTSTRUCT * lpObj)
{
	return lpObj->MapNumber == MAP_INDEX_DEVIAS && lpObj->X >= this->m_iCastleStartX && lpObj->X <= this->m_iCastleEndX &&
		lpObj->Y >= this->m_iCastleStartY && lpObj->Y <= this->m_iCastleEndY;
}

// the throne coordinate with the sit action (dump obj+216 / +218 and +665 == 2)
bool CIceWindValley::IsSitting(OBJECTSTRUCT * lpObj)
{
	return lpObj->MapNumber == MAP_INDEX_DEVIAS && lpObj->X == ICEWIND_THRONE_X && lpObj->Y == ICEWIND_THRONE_Y && lpObj->m_ActionNumber == 2;
}

// S22 IGC.GameServer_R_dump.exe sub_14033AF70, 14033B016..14033B034: only status0/64 consult flags.
// Guild master and battle master (G_BATTLE_MASTER) remain eligible; the SDK omitted the latter. Local null/type boundary.
bool CIceWindValley::CanSit(OBJECTSTRUCT* lpObj)
{
	if (lpObj == NULL || lpObj->Type != OBJ_USER || lpObj->m_PlayerData == NULL)
	{
		return false;
	}

	switch (lpObj->m_PlayerData->GuildStatus)
	{
		case G_SUB_MASTER:
			return this->m_bGuildAssistantCanSit;
		case G_PERSON:
			return this->m_bGuildMemberCanSit;
	}

	return true;
}

// dump 14033B450: a member of a registered guild that still meets the member count
bool CIceWindValley::IsParticipant(OBJECTSTRUCT * lpObj)
{
	if (lpObj->Type != OBJ_USER || lpObj->m_PlayerData->GuildNumber <= 0 || lpObj->m_PlayerData->lpGuild == NULL)
	{
		return false;
	}

	// dump 14033B450 checks the list for every Type: in Type 0 the guilds join it when their master enters the castle
	// (RegisterGuildOnEnter, 140339F10), there is no "every guild" shortcut
	for (std::vector<ICEWIND_GUILD>::iterator It = this->m_vtGuild.begin(); It != this->m_vtGuild.end(); It++)
	{
		if (It->iGuildNumber != lpObj->m_PlayerData->GuildNumber)
		{
			continue;
		}

		int iCount = lpObj->m_PlayerData->lpGuild->TotalCount;

		if (iCount < this->m_iMinGuildMember)
		{
			MsgOutput(lpObj->m_Index, (char *)this->GetString(13), this->m_iMinGuildMember);
			return false;
		}

		if (iCount > this->m_iMaxGuildMember)
		{
			MsgOutput(lpObj->m_Index, (char *)this->GetString(17), this->m_iMaxGuildMember);
			return false;
		}

		return true;
	}

	return false;
}

bool CIceWindValley::IsCastleOwnerMaster(OBJECTSTRUCT * lpObj)
{
	return this->m_bEnable == true && this->m_iOwnerGuild > 0 && lpObj->m_PlayerData->GuildNumber == this->m_iOwnerGuild &&
		lpObj->m_PlayerData->GuildStatus == G_MASTER;
}

// S22 IGC.GameServer_R_dump.exe sub_1403399F0: master/member-count/state checks, five configured costs, announcement and C3:52 registration.
// Local cached-member boundaries precede role binding; valid costs and their native CoinCheck/CoinCharge order are preserved. Registration is fire-and-forget, with no invented ACK or rollback.
// Guild close is asynchronous: native664D95 sends02,66577E frees the slot, and later3D5745 ->4BFDC0 clears its roster index. Validate guild identity and roster name before using a recycled slot.
void CIceWindValley::RegisterGuild(OBJECTSTRUCT* lpObj)
{
	if (lpObj == NULL || ObjectMaxRange(lpObj->m_Index) == FALSE || lpObj->Connected != PLAYER_PLAYING || lpObj->Type != OBJ_USER || lpObj->m_PlayerData == NULL)
	{
		return;
	}

	_GUILD_INFO_STRUCT* lpGuild = lpObj->m_PlayerData->lpGuild;

	if (lpGuild == NULL || lpObj->m_PlayerData->GuildStatus != G_MASTER)
	{
		MsgOutput(lpObj->m_Index, (char*)this->GetString(12));
		return;
	}

	// dump 140339A35: a registered guild (IsParticipant 14033B450, with its member count messages)
	if (this->IsParticipant(lpObj) == true)
	{
		MsgOutput(lpObj->m_Index, (char*)this->GetString(16));
		return;
	}

	if (lpGuild->TotalCount < this->m_iMinGuildMember)
	{
		MsgOutput(lpObj->m_Index, (char*)this->GetString(13), this->m_iMinGuildMember);
		return;
	}

	if (lpGuild->TotalCount > this->m_iMaxGuildMember)
	{
		MsgOutput(lpObj->m_Index, (char*)this->GetString(17), this->m_iMaxGuildMember);
		return;
	}

	if (this->m_iState == ICEWIND_STATE_CLOSED)
	{
		MsgOutput(lpObj->m_Index, (char*)this->GetString(1));
		return;
	}

	if (this->m_iState != ICEWIND_STATE_REGISTRATION)
	{
		MsgOutput(lpObj->m_Index, (char*)this->GetString(14));
		return;
	}

	if (lpObj->m_PlayerData->m_WCoinC < this->m_iWCoin || lpObj->m_PlayerData->m_GoblinPoint < this->m_iGoblinPoint || lpObj->m_PlayerData->Ruud < this->m_iRuud ||
		lpObj->m_PlayerData->m_ContributePoint < this->m_iContribution || lpObj->m_PlayerData->Money < this->m_iZen)
	{
		MsgOutput(lpObj->m_Index, (char*)this->GetString(15));
		return;
	}

	// dump 140339C3A..140339C9E: WCoin / Goblin Points through the CoinMng (CoinCheck 1402D3610 with its message, then CoinCharge
	// 1402D3700 without reason text); a failed check stops the registration there
	if (this->m_iWCoin > 0)
	{
		if (cManager.CoinCheck(lpObj->m_Index, 0, this->m_iWCoin, false) == false)
		{
			return;
		}

		cManager.CoinCharge(lpObj->m_Index, 0, this->m_iWCoin, "CIceWindValley::RegisterGuild", 0);
	}

	if (this->m_iGoblinPoint > 0)
	{
		if (cManager.CoinCheck(lpObj->m_Index, 1, this->m_iGoblinPoint, false) == false)
		{
			return;
		}

		cManager.CoinCharge(lpObj->m_Index, 1, this->m_iGoblinPoint, "CIceWindValley::RegisterGuild", 0);
	}

	if (this->m_iRuud > 0)
	{
		lpObj->m_PlayerData->Ruud -= this->m_iRuud;
		GSProtocol.GCSendRuud(lpObj->m_Index, lpObj->m_PlayerData->Ruud, 0, false);
	}

	if (this->m_iContribution > 0)
	{
		lpObj->m_PlayerData->m_ContributePoint -= this->m_iContribution;
		g_GensSystem.GDReqSaveContributePoint(lpObj); // dump 140339CEB
	}

	if (this->m_iZen > 0)
	{
		lpObj->m_PlayerData->Money -= this->m_iZen;
		GSProtocol.GCMoneySend(lpObj->m_Index, lpObj->m_PlayerData->Money);
	}

	for (int n = 0; n < MAX_USER_GUILD; n++)
	{
		if (lpGuild->Use[n] == 0 || ObjectMaxRange(lpGuild->Index[n]) == FALSE)
		{
			continue;
		}

		LPOBJ lpMember = &gObj[lpGuild->Index[n]];

		if (lpMember->Connected != PLAYER_PLAYING || lpMember->Type != OBJ_USER || lpMember->m_PlayerData == NULL || lpMember->m_PlayerData->GuildNumber != lpGuild->Number || strncmp(lpMember->Name, lpGuild->Names[n], MAX_ACCOUNT_LEN + 1) != 0)
		{
			continue;
		}

		GSProtocol.GCServerMsgStringSend((char*)this->GetString(2), lpMember->m_Index, 2); // dump 140339D94: type 2
	}

	ICEWIND_GUILD Info{};

	Info.iGuildNumber = lpObj->m_PlayerData->GuildNumber;
	Info.iLeaveTime = 0;
	Info.iSitTime = 0;
	Info.bOffline = false;

	this->m_vtGuild.push_back(Info);
	g_Log.Add("[IceWindCastle Event] (%d) GuildMaster: %s Register Guild: %s", lpObj->m_Index, lpObj->Name, lpObj->m_PlayerData->GuildName);
	this->GDReqRegisterGuild(Info.iGuildNumber);
}

// S22 IGC.GameServer_R_dump.exe sub_14033A100: event-server and loaded-list gates, state callback and C3:53 save.
// Local bootstrap additionally waits for the existing50 owner/state answer; no ACK, retry or new timeout. Existing SDK callback/owner ordering is retained.
void CIceWindValley::SetState(int iState)
{
	if (this->IsEventServer() == false || this->m_bGuildListLoaded == false || this->m_bCastleDataLoaded == false)
	{
		return;
	}

	switch (iState)
	{
		case ICEWIND_STATE_CLOSED: // dump 14033A190
			g_Log.Add("[IceWindCastle Event] State Set - Closed!");

			if (this->m_vtGuild.empty() == false)
			{
				this->GDReqDeleteGuildList();
			}
			break;
		case ICEWIND_STATE_REGISTRATION:
			this->SetStateRegistration();
			break;
		case ICEWIND_STATE_PREPARE:
			g_Log.Add("[IceWindCastle Event] State Set - Preparing!");
			break;
		case ICEWIND_STATE_PLAYING:
			this->m_iState = iState;
			this->SetStatePlaying();
			this->GDReqSaveState();
			return;
		case ICEWIND_STATE_END:
			this->m_iState = iState;
			this->SetStateEnd();
			this->GDReqSaveState();
			return;
	}

	this->m_iState = iState;
	this->GDReqSaveState();
}

void CIceWindValley::SetStateRegistration()
{
	this->m_vtGuild.clear();
	this->SendNoticeAll((char *)this->GetString(3));
	this->m_ui64RegisterTick = GetTickCount64();
	g_Log.Add("[IceWindCastle Event] State Set - Registration!");
}

// S22 IGC.GameServer_R_dump.exe sub_14033A2D0: move/vibrate registered guild members, remove unavailable guilds and initialize battle counters.
// Local SDK member boundaries validate the cached index before one role binding, then require a connected user and PlayerData; valid members keep their original order.
// Guild close is asynchronous: native664D95 sends02,66577E frees the slot, and later3D5745 ->4BFDC0 clears its roster index. Validate guild identity and roster name before using a recycled slot.
// Local SDK safety: reject missing PlayerData in the global player loop before IsParticipant.
void CIceWindValley::SetStatePlaying()
{
	for (std::vector<ICEWIND_GUILD>::iterator It = this->m_vtGuild.begin(); It != this->m_vtGuild.end(); It++)
	{
		_GUILD_INFO_STRUCT* lpGuild = this->GetGuild(It->iGuildNumber);

		if (lpGuild == NULL)
		{
			It->bOffline = true;
			g_Log.Add("[IceWindCastle Event] Guild Not found online [%d]!", It->iGuildNumber);
			continue;
		}

		for (int n = 0; n < MAX_USER_GUILD; n++)
		{
			if (lpGuild->Use[n] == 0 || ObjectMaxRange(lpGuild->Index[n]) == FALSE)
			{
				continue;
			}

			LPOBJ lpMember = &gObj[lpGuild->Index[n]];

			if (lpMember->Connected != PLAYER_PLAYING || lpMember->Type != OBJ_USER || lpMember->m_PlayerData == NULL || lpMember->m_PlayerData->GuildNumber != lpGuild->Number || strncmp(lpMember->Name, lpGuild->Names[n], MAX_ACCOUNT_LEN + 1) != 0)
			{
				continue;
			}

			if (this->m_bMoveToDevias == true)
			{
				gObjMoveGate(lpMember->m_Index, this->m_iMoveGateID);
			}

			if (this->m_bVibrationEffect == true)
			{
				this->Vibration(lpMember);
			}
		}
	}

	for (int n = g_ConfigRead.server.GetObjectStartUserIndex(); n < g_ConfigRead.server.GetObjectMax(); n++)
	{
		LPOBJ lpUser = &gObj[n];

		if (lpUser->Connected != PLAYER_PLAYING || lpUser->Type != OBJ_USER || lpUser->m_PlayerData == NULL || lpUser->MapNumber != MAP_INDEX_DEVIAS || this->IsParticipant(lpUser) == true)
		{
			continue;
		}

		gObjMoveGate(n, this->m_iMoveGateID);

		if (this->m_bVibrationEffect == true)
		{
			this->Vibration(lpUser);
		}
	}

	this->SendNoticeAll((char*)this->GetString(4));
	g_Log.Add("[IceWindCastle Event] Move All player");
	g_Log.Add("[IceWindCastle Event] State Set - Playing!");

	for (std::vector<ICEWIND_GUILD>::iterator It = this->m_vtGuild.begin(); It != this->m_vtGuild.end();)
	{
		It = (It->bOffline == true) ? this->m_vtGuild.erase(It) : It + 1;
	}

	this->m_iSitTime = 0;
	this->m_iSitIndex = -1;
	this->m_iSitGuild = 0;
	this->m_iLeaveTime = 0;
	this->m_bWinner = false;
	this->m_bSeatEmpty = true;
}

// Local CIceWindValley wrapper for S22 IGC.GameServer_R_dump.exe sub_14061F5A0, called at 14033A3A2/14033A446.
// C1:FA:B1 duration is seconds; the original DLL sub_10D7A560 converts it to milliseconds. SDK actor boundary precedes packet emission.
void CIceWindValley::Vibration(OBJECTSTRUCT* lpObj)
{
	if (lpObj == NULL || ObjectMaxRange(lpObj->m_Index) == FALSE || lpObj->Connected != PLAYER_PLAYING || lpObj->Type != OBJ_USER)
	{
		return;
	}

	PMSG_ICEWIND_VIBRATION pMsg{};

	PHeadSubSetB((LPBYTE)&pMsg, 0xFA, 0xB1, sizeof(pMsg));
	pMsg.iDuration = this->m_iVibrationDuration;

	IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, sizeof(pMsg));
}

// S22 IGC.GameServer_R_dump.exe sub_14033A590: clear timers, winner fireworks/vibration, rewards and announcement.
// Native winner paths use the captured throne index; local validation/binding excludes disconnected or non-user handles before its fields.
// Existing SDK sets owner before GiveRewards because its rank owner uses SetRank, unlike the original direct lord-index write at14033B66F; no-winner preserves the previous owner.
void CIceWindValley::SetStateEnd()
{
	this->SendTimerToGuilds(0);

	LPOBJ lpWinner = NULL;

	if (ObjectMaxRange(this->m_iSitIndex) != FALSE)
	{
		lpWinner = &gObj[this->m_iSitIndex];
	}

	if (this->m_bWinner == true && this->m_iSitTime >= this->m_iTotalSitdownTime && lpWinner != NULL && lpWinner->Connected == PLAYER_PLAYING && lpWinner->Type == OBJ_USER && lpWinner->m_PlayerData != NULL)
	{
		PMSG_SERVERCMD ServerCmd{};

		PHeadSubSetB((LPBYTE)&ServerCmd, S2C_CHARACTER, S2C_CHARACTER_SERVER_CMD, sizeof(ServerCmd));
		ServerCmd.CmdType = 0;

		for (int i = 0; i < 15; i++)
		{
			ServerCmd.X = lpWinner->X + 2 * (rand() % 5) - 4;
			ServerCmd.Y = lpWinner->Y + 2 * (rand() % 5) - 4;
			GSProtocol.MsgSendV2(lpWinner, (LPBYTE)&ServerCmd, sizeof(ServerCmd));
			IOCP.DataSend(lpWinner->m_Index, (LPBYTE)&ServerCmd, sizeof(ServerCmd));
		}

		if (this->m_bVibrationEffect == true)
		{
			PMSG_ICEWIND_VIBRATION pMsg{};

			PHeadSubSetB((LPBYTE)&pMsg, 0xFA, 0xB1, sizeof(pMsg));
			pMsg.iDuration = this->m_iVibrationDuration;
			GSProtocol.MsgSendV2(lpWinner, (LPBYTE)&pMsg, sizeof(pMsg));
			IOCP.DataSend(lpWinner->m_Index, (LPBYTE)&pMsg, sizeof(pMsg));
		}

		this->m_iOwnerGuild = this->m_iWinnerGuild;
		this->GiveRewards();

		char szMsg[256];

		sprintf_s(szMsg, this->GetString(8), lpWinner->m_PlayerData->GuildName);
		this->SendNoticeAll(szMsg);
		g_Log.Add("[IceWindCastle Event] Winner %s ", lpWinner->m_PlayerData->GuildName);
	}
	else
	{
		this->SendNoticeAll((char*)this->GetString(5));
		g_Log.Add("[IceWindCastle Event] No Winner");
	}

	g_Log.Add("[IceWindCastle Event] State Set - End!");
}

// S22 IGC.GameServer_R_dump.exe sub_14033B290: clear/sit/leave timer broadcast to registered guilds.
// Local SDK member boundaries validate the cached index before one role binding, then require a connected user and PlayerData; valid members keep their original order.
// Guild close is asynchronous: native664D95 sends02,66577E frees the slot, and later3D5745 ->4BFDC0 clears its roster index. Validate guild identity and roster name before using a recycled slot.
void CIceWindValley::SendTimerToGuilds(int iMode)
{
	if (iMode == 2 && ObjectMaxRange(this->m_iSitIndex) == true)
	{
		GSProtocol.GCEventTimerSend(this->m_iSitIndex, 1000 * (this->m_iMaxLeaveTime - this->m_iLeaveTime), 0, 0, 0);
	}

	for (std::vector<ICEWIND_GUILD>::iterator It = this->m_vtGuild.begin(); It != this->m_vtGuild.end(); It++)
	{
		_GUILD_INFO_STRUCT* lpGuild = this->GetGuild(It->iGuildNumber);

		if (lpGuild == NULL)
		{
			continue;
		}

		for (int n = 0; n < MAX_USER_GUILD; n++)
		{
			if (lpGuild->Use[n] == 0 || ObjectMaxRange(lpGuild->Index[n]) == FALSE)
			{
				continue;
			}

			LPOBJ lpMember = &gObj[lpGuild->Index[n]];

			if (lpMember->Connected != PLAYER_PLAYING || lpMember->Type != OBJ_USER || lpMember->m_PlayerData == NULL || lpMember->m_PlayerData->GuildNumber != lpGuild->Number || strncmp(lpMember->Name, lpGuild->Names[n], MAX_ACCOUNT_LEN + 1) != 0)
			{
				continue;
			}

			if (iMode == 1)
			{
				GSProtocol.GCEventTimerSend(lpMember->m_Index, 1000 * (this->m_iTotalSitdownTime - this->m_iSitTime), 0, 1, 0);
			}
			else if (iMode == 0 || lpGuild->Index[n] != this->m_iSitIndex)
			{
				GSProtocol.GCEventTimerSend(lpMember->m_Index, 10, 0, 1, 0);
			}
		}
	}
}

// S22 IGC.GameServer_R_dump.exe sub_14033B3A0: current seated guild counter broadcast in Type1.
// Local SDK member boundaries validate the cached index before one role binding, then require a connected user and PlayerData; valid members keep their original order.
// Guild close is asynchronous: native664D95 sends02,66577E frees the slot, and later3D5745 ->4BFDC0 clears its roster index. Validate guild identity and roster name before using a recycled slot.
void CIceWindValley::SendSitTimerToGuilds(int iSitTime)
{
	for (std::vector<ICEWIND_GUILD>::iterator It = this->m_vtGuild.begin(); It != this->m_vtGuild.end(); It++)
	{
		_GUILD_INFO_STRUCT* lpGuild = this->GetGuild(It->iGuildNumber);

		if (lpGuild == NULL)
		{
			continue;
		}

		for (int n = 0; n < MAX_USER_GUILD; n++)
		{
			if (lpGuild->Use[n] == 0 || ObjectMaxRange(lpGuild->Index[n]) == FALSE)
			{
				continue;
			}

			LPOBJ lpMember = &gObj[lpGuild->Index[n]];

			if (lpMember->Connected != PLAYER_PLAYING || lpMember->Type != OBJ_USER || lpMember->m_PlayerData == NULL || lpMember->m_PlayerData->GuildNumber != lpGuild->Number || strncmp(lpMember->Name, lpGuild->Names[n], MAX_ACCOUNT_LEN + 1) != 0)
			{
				continue;
			}

			GSProtocol.GCEventTimerSend(lpMember->m_Index, 1000 * (this->m_iTotalSitdownTime - iSitTime), 0, 1, 0);
		}
	}
}

// S22 IGC.GameServer_R_dump.exe sub_14033B1E0, caller140684295: map-entry timer. Type0 keeps its native global counter.
// Original Type1 reads that same global counter, although sub_14033ACF0 only updates a per-guild counter before victory.
// Local correction derives the last actually seated master in native traversal order, matching the last broadcast sub_14033B3A0; empty seat clears10ms.
// Guild close is asynchronous: native664D95 sends02,66577E frees the slot, and later3D5745 ->4BFDC0 clears its roster index. Validate guild identity and roster name before using a recycled slot.
void CIceWindValley::SendTimer(OBJECTSTRUCT* lpObj)
{
	if (lpObj == NULL || ObjectMaxRange(lpObj->m_Index) == FALSE || lpObj->Connected != PLAYER_PLAYING || lpObj->Type != OBJ_USER || lpObj->m_PlayerData == NULL)
	{
		return;
	}

	if (this->m_iState != ICEWIND_STATE_PLAYING || this->IsParticipant(lpObj) == false)
	{
		return;
	}

	if (this->m_iPlayType == 1)
	{
		ICEWIND_GUILD* lpHolderGuild = NULL;

		for (std::vector<ICEWIND_GUILD>::iterator It = this->m_vtGuild.begin(); It != this->m_vtGuild.end(); It++)
		{
			_GUILD_INFO_STRUCT* lpGuild = this->GetGuild(It->iGuildNumber);

			if (lpGuild == NULL)
			{
				continue;
			}

			for (int n = 0; n < MAX_USER_GUILD; n++)
			{
				if (lpGuild->Use[n] == 0 || ObjectMaxRange(lpGuild->Index[n]) == FALSE)
				{
					continue;
				}

				LPOBJ lpMember = &gObj[lpGuild->Index[n]];

				if (lpMember->Connected != PLAYER_PLAYING || lpMember->Type != OBJ_USER || lpMember->m_PlayerData == NULL || lpMember->m_PlayerData->GuildNumber != lpGuild->Number || strncmp(lpMember->Name, lpGuild->Names[n], MAX_ACCOUNT_LEN + 1) != 0)
				{
					continue;
				}

				if (lpMember->m_PlayerData->GuildStatus == G_MASTER)
				{
					if (this->IsSitting(lpMember) == true)
					{
						lpHolderGuild = &(*It);
					}

					break;
				}
			}
		}

		if (lpHolderGuild != NULL)
		{
			GSProtocol.GCEventTimerSend(lpObj->m_Index, 1000 * (this->m_iTotalSitdownTime - lpHolderGuild->iSitTime), 0, 1, 0);
		}
		else
		{
			GSProtocol.GCEventTimerSend(lpObj->m_Index, 10, 0, 1, 0);
		}

		return;
	}

	if (this->m_iSitIndex == -1 || this->m_iLeaveTime < 1)
	{
		GSProtocol.GCEventTimerSend(lpObj->m_Index, 1000 * (this->m_iTotalSitdownTime - this->m_iSitTime), 0, 1, 0);
	}
	else
	{
		GSProtocol.GCEventTimerSend(lpObj->m_Index, 1000 * (this->m_iMaxLeaveTime - this->m_iLeaveTime), 0, 0, 0);
	}
}

// S22 IGC.GameServer_R_dump.exe sub_14033AF70: shared sit/leave counters, eligibility and winner.
// Local SDK member boundaries validate the cached index before one role binding, then require a connected user and PlayerData; valid members keep their original order.
// Guild close is asynchronous: native664D95 sends02,66577E frees the slot, and later3D5745 ->4BFDC0 clears its roster index. Validate guild identity and roster name before using a recycled slot.
void CIceWindValley::ProcSitPlayType0()
{
	bool bSitting = false;

	for (std::vector<ICEWIND_GUILD>::iterator It = this->m_vtGuild.begin(); It != this->m_vtGuild.end() && bSitting == false; It++)
	{
		_GUILD_INFO_STRUCT* lpGuild = this->GetGuild(It->iGuildNumber);

		if (lpGuild == NULL)
		{
			continue;
		}

		for (int n = 0; n < MAX_USER_GUILD; n++)
		{
			if (lpGuild->Use[n] == 0 || ObjectMaxRange(lpGuild->Index[n]) == FALSE)
			{
				continue;
			}

			LPOBJ lpMember = &gObj[lpGuild->Index[n]];

			if (lpMember->Connected != PLAYER_PLAYING || lpMember->Type != OBJ_USER || lpMember->m_PlayerData == NULL || lpMember->m_PlayerData->GuildNumber != lpGuild->Number || strncmp(lpMember->Name, lpGuild->Names[n], MAX_ACCOUNT_LEN + 1) != 0)
			{
				continue;
			}

			if (this->CanSit(lpMember) == false || this->IsSitting(lpMember) == false)
			{
				continue;
			}

			if (this->m_iSitGuild != 0 && this->m_iSitGuild != lpMember->m_PlayerData->GuildNumber)
			{
				continue;
			}

			if (this->m_iSitGuild != lpMember->m_PlayerData->GuildNumber)
			{
				this->SendTimerToGuilds(1);
			}

			this->m_iSitTime++;
			this->m_iSitGuild = lpMember->m_PlayerData->GuildNumber;
			this->m_iSitIndex = lpMember->m_Index;

			if (this->m_iLeaveTime > 0)
			{
				this->SendTimerToGuilds(1);
			}

			this->m_iLeaveTime = 0;
			bSitting = true;

			if (this->m_iSitTime >= this->m_iTotalSitdownTime)
			{
				this->m_bWinner = true;
				this->m_iWinnerGuild = lpMember->m_PlayerData->GuildNumber;
				this->SetState(ICEWIND_STATE_END);
				return;
			}

			break;
		}
	}

	if (bSitting == true)
	{
		return;
	}

	if (this->m_iSitIndex != -1 && this->m_iLeaveTime == 1)
	{
		this->SendTimerToGuilds(0);
		this->SendTimerToGuilds(2);
	}

	this->m_iLeaveTime++;

	if (this->m_iLeaveTime >= this->m_iMaxLeaveTime && this->m_iSitIndex != -1)
	{
		this->m_iSitIndex = -1;
		this->m_iSitTime = 0;
		this->m_iSitGuild = 0;
		g_Log.Add("[IceWindCastle Event] Sit down timer reset!!");
	}
}

// S22 IGC.GameServer_R_dump.exe sub_14033ACF0: per-guild sit/leave counters, master eligibility, >MaxLeaveTime reset and first qualifying winner.
// Original 14033AE19 lets an absent guild erase another seated master from the global cache. Retain the last actual seated master after the traversal.
// This preserves broadcast order and existing counters/penalty/winner; local member index/type/connection boundaries precede a single role binding.
// Guild close is asynchronous: native664D95 sends02,66577E frees the slot, and later3D5745 ->4BFDC0 clears its roster index. Validate guild identity and roster name before using a recycled slot.
void CIceWindValley::ProcSitPlayType1()
{
	bool bAnySitting = false;
	int iSitIndex = -1;

	for (std::vector<ICEWIND_GUILD>::iterator It = this->m_vtGuild.begin(); It != this->m_vtGuild.end(); It++)
	{
		_GUILD_INFO_STRUCT* lpGuild = this->GetGuild(It->iGuildNumber);

		if (lpGuild == NULL)
		{
			continue;
		}

		LPOBJ lpMaster = NULL;

		for (int n = 0; n < MAX_USER_GUILD; n++)
		{
			if (lpGuild->Use[n] == 0 || ObjectMaxRange(lpGuild->Index[n]) == FALSE)
			{
				continue;
			}

			LPOBJ lpMember = &gObj[lpGuild->Index[n]];

			if (lpMember->Connected != PLAYER_PLAYING || lpMember->Type != OBJ_USER || lpMember->m_PlayerData == NULL || lpMember->m_PlayerData->GuildNumber != lpGuild->Number || strncmp(lpMember->Name, lpGuild->Names[n], MAX_ACCOUNT_LEN + 1) != 0)
			{
				continue;
			}

			if (lpMember->m_PlayerData->GuildStatus == G_MASTER)
			{
				lpMaster = lpMember;
				break;
			}
		}

		if (lpMaster == NULL || this->IsSitting(lpMaster) == false)
		{
			if (It->iSitTime > 0)
			{
				It->iLeaveTime++;

				if (lpMaster != NULL)
				{
					MsgOutput(lpMaster->m_Index, (char*)this->GetString(7), this->m_iMaxLeaveTime - It->iLeaveTime + 1);
				}

				if (It->iLeaveTime > this->m_iMaxLeaveTime)
				{
					It->iLeaveTime = 0;
					It->iSitTime = 0;
					g_Log.Add("[IceWindCastle Event] Sit down timer reset!!");
				}
			}

			continue;
		}

		bAnySitting = true;
		iSitIndex = lpMaster->m_Index;

		if (this->m_iSitIndex != lpMaster->m_Index)
		{
			It->iLeaveTime = 0;
			this->m_iSitIndex = lpMaster->m_Index;
			this->SendSitTimerToGuilds(It->iSitTime); // dump 14033AF02: all registered guilds, not only the sitting one
		}

		It->iSitTime++;

		if (It->iSitTime >= this->m_iTotalSitdownTime)
		{
			this->m_iSitTime = It->iSitTime;
			this->m_bWinner = true;
			this->m_iWinnerGuild = It->iGuildNumber;
			this->SetState(ICEWIND_STATE_END);
			return;
		}

		this->m_bSeatEmpty = false;
	}

	this->m_iSitIndex = iSitIndex;

	if (this->m_bSeatEmpty == false && bAnySitting == false)
	{
		this->SendTimerToGuilds(0);
		this->m_bSeatEmpty = true;
	}
}

// S22 IGC.GameServer_R_dump.exe sub_14033A090 dispatches 14033A8A0/14033A920/14033A970/14033AB40/14033ABD0.
// Existing SDK notice/deadline-state fixes remain. Original 14033AB8B minute subtraction never expires an overnight battle.
// Local absolute deadline = the scheduled start minute plus the existing Duration in minutes; it is not persisted. Restart still ends a saved battle.
// Bootstrap waits for both existing51 list and50 owner/state responses; a valid list alone must not start a siege with an unknown previous owner.
void CIceWindValley::Run()
{
	if (this->IsEventServer() == false || this->m_bGuildListLoaded == false || this->m_bCastleDataLoaded == false)
	{
		return;
	}

	time_t tNow = time(NULL);
	tm Now;

	localtime_s(&Now, &tNow);

	int iNowMinute = Now.tm_hour * 60 + Now.tm_min;

	switch (this->m_iState)
	{
		case ICEWIND_STATE_CLOSED: // dump 14033A8A0: the registration minute of today
			for (std::vector<ICEWIND_SCHEDULE>::iterator It = this->m_vtSchedule.begin(); It != this->m_vtSchedule.end(); It++)
			{
				if (It->iDayOfWeek == Now.tm_wday && It->iRegHour == Now.tm_hour && It->iRegMinute == Now.tm_min)
				{
					this->m_iRegDuration = It->iRegDuration;
					this->SetState(ICEWIND_STATE_REGISTRATION);
					break;
				}
			}
			break;
		case ICEWIND_STATE_REGISTRATION: // dump 14033A920
			if (GetTickCount64() - this->m_ui64RegisterTick > 60000 * (ULONGLONG)this->m_iRegDuration)
			{
				g_Log.Add("[IceWindCastle Event] Registration - END!");
				this->SetState(ICEWIND_STATE_PREPARE);
			}
			break;
		case ICEWIND_STATE_PREPARE: // dump 14033A970: notices 5..1 minutes and 30 seconds before
		{
			// S22 IGC.GameServer_R_dump.exe sub_14033C310 (14033AB03): the battle starts at the hour:minute of any schedule of the
			// day (+0x10 / +0x14), which gives the start minute and the duration (+0x18). The port took only the first schedule of
			// the day, so a second schedule of the same day started at once with the times of the first one: the nearest
			// schedule not yet started is used.
			// Original defect not reproduced: the dump gets the remaining minutes from sub_14033C2C0, which also requires the
			// exact start minute (-1 otherwise), so its 5..1 minute and 30 second notices never fire; they use that schedule here.
			ICEWIND_SCHEDULE* lpSchedule = NULL;
			int iRemain = 0;

			for (std::vector<ICEWIND_SCHEDULE>::iterator It = this->m_vtSchedule.begin(); It != this->m_vtSchedule.end(); It++)
			{
				if (It->iDayOfWeek != Now.tm_wday)
				{
					continue;
				}

				int iDiff = It->iHour * 60 + It->iMinute - iNowMinute;

				if (iDiff < 0)
				{
					continue;
				}

				if (lpSchedule == NULL || iDiff < iRemain)
				{
					lpSchedule = &(*It);
					iRemain = iDiff;
				}
			}

			if (lpSchedule == NULL)
			{
				break;
			}

			char szMsg[256];

			if (iRemain >= 1 && iRemain <= 5 && Now.tm_sec == 0)
			{
				sprintf_s(szMsg, this->GetString(9), iRemain);
				this->SendNoticeAll(szMsg);
			}

			if (iRemain == 1 && Now.tm_sec == 30)
			{
				sprintf_s(szMsg, this->GetString(10), 60 - Now.tm_sec);
				this->SendNoticeAll(szMsg);
			}

			if (iRemain == 0)
			{
				this->m_iStartMinute = lpSchedule->iHour * 60 + lpSchedule->iMinute;
				this->m_iDuration = lpSchedule->iDuration;
				this->m_tBattleEnd = tNow - Now.tm_sec + (time_t)this->m_iDuration * 60;
				this->SetState(ICEWIND_STATE_PLAYING);
			}
		}
		break;
		case ICEWIND_STATE_PLAYING: // dump 14033AB40
			if (this->m_iPlayType == 1)
			{
				this->ProcSitPlayType1();
			}
			else
			{
				this->ProcSitPlayType0();
			}

			if (this->m_iState == ICEWIND_STATE_PLAYING && tNow >= this->m_tBattleEnd)
			{
				this->m_bWinner = false;
				this->SetState(ICEWIND_STATE_END);
			}
			break;
		case ICEWIND_STATE_END: // dump 14033ABD0
			this->m_bWinner = false;
			this->m_tBattleEnd = 0;
			this->m_iSitTime = 0;
			this->m_iSitGuild = 0;
			this->m_iSitIndex = -1;
			this->m_vtGuild.clear();
			this->GDReqDeleteGuildList();
			this->SetState(ICEWIND_STATE_CLOSED);
			break;
	}
}

bool CIceWindValley::IsBattleMap(OBJECTSTRUCT * lpObj)
{
	return this->m_iState == ICEWIND_STATE_PLAYING && lpObj->MapNumber == MAP_INDEX_DEVIAS;
}

// dump CObjAttack::Attack / gObjPlayerKiller: no self defense and no PK between the guilds of the battle
bool CIceWindValley::IsBattleEnemy(OBJECTSTRUCT * lpObj, OBJECTSTRUCT * lpTargetObj)
{
	return lpObj->Type == OBJ_USER && lpTargetObj->Type == OBJ_USER && this->IsBattleMap(lpObj) == true &&
		this->IsParticipant(lpObj) == true && this->IsParticipant(lpTargetObj) == true &&
		lpObj->m_PlayerData->GuildNumber != lpTargetObj->m_PlayerData->GuildNumber;
}

// S22 IGC.GameServer_R_dump.exe sub_14033AC20 (gObjViewportListProtocol 14068B2E3 / 14068B7A4): during the battle (enabled,
// not on a Battle Core server, state playing) a participant in Devias sees the participants of the other guilds with the
// PK level 6
bool CIceWindValley::IsViewportEnemy(OBJECTSTRUCT * lpObj, OBJECTSTRUCT * lpTargetObj)
{
	if (this->m_bEnable == false || g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE || this->m_iState != ICEWIND_STATE_PLAYING)
	{
		return false;
	}

	if (lpObj->Type != OBJ_USER || lpObj->MapNumber != MAP_INDEX_DEVIAS)
	{
		return false;
	}

	if (this->IsParticipant(lpObj) == false || this->IsParticipant(lpTargetObj) == false)
	{
		return false;
	}

	return lpObj->m_PlayerData->GuildNumber != lpTargetObj->m_PlayerData->GuildNumber;
}

// dump CObjBaseAttack::PkCheck 14057A450: the members of a guild of the battle can't attack each other
bool CIceWindValley::IsBattleAlly(OBJECTSTRUCT * lpObj, OBJECTSTRUCT * lpTargetObj)
{
	return lpObj->Type == OBJ_USER && lpTargetObj->Type == OBJ_USER && this->IsBattleMap(lpObj) == true &&
		this->IsParticipant(lpObj) == true && this->IsParticipant(lpTargetObj) == true &&
		lpObj->m_PlayerData->GuildNumber == lpTargetObj->m_PlayerData->GuildNumber;
}

// dump UseSkill / 14058FBC0
bool CIceWindValley::IsHiddenPlayer(OBJECTSTRUCT * lpObj)
{
	return lpObj->Type == OBJ_USER && this->IsBattleMap(lpObj) == true && gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_INVISABLE) == true;
}

// S22 IGC.GameServer_R_dump.exe sub_140687460, 1406882CF..14068833F: enabled CityLord map ejects non-owner guilds by gate22.
// Local ownership reconciliation uses this existing one-second callback, no new timer/PD flag: death/respawn, guild leave/kick/disband and C3:50 owner changes.
// Only the exact permanent owner-flame tuple is removed; a living owner gets a missing flame without overriding another Fire buff. Rank reconciliation emits only a changed lord icon.
// Original owner0/GuildNumber0 comparison let guildless users remain in a map with no owner, contrary to owner predicate sub_14033BE90; no owner now denies access consistently.
void CIceWindValley::UserSecondProc(OBJECTSTRUCT* lpObj)
{
	if (lpObj == NULL || ObjectMaxRange(lpObj->m_Index) == FALSE || lpObj->Connected != PLAYER_PLAYING || lpObj->Type != OBJ_USER || lpObj->m_PlayerData == NULL)
	{
		return;
	}

	if (this->m_bEnable == true && this->m_bCastleDataLoaded == false)
	{
		return;
	}

	bool bOwnerFlame = this->m_bEnable == true && this->m_bApplyFlameEffect == true && this->m_iOwnerGuild > 0 && lpObj->m_PlayerData->GuildNumber == this->m_iOwnerGuild;

	if (bOwnerFlame == true)
	{
		if (lpObj->Live != FALSE && gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_DEBUFF_FIRE) == false)
		{
			gObjAddBuffEffect(lpObj, BUFFTYPE_DEBUFF_FIRE, 0, 0, 0, 0, -10);
		}
	}
	else if (this->HasOwnerFlame(lpObj) == true)
	{
		gObjRemoveBuffEffect(lpObj, BUFFTYPE_DEBUFF_FIRE);
	}

	g_CustomRankSystem.SyncIceWindRank(lpObj);

	if (this->m_bEnable == true && this->m_bCityLordMap == true && lpObj->MapNumber == this->m_iCityLordMap &&
		(this->m_iOwnerGuild <= 0 || lpObj->m_PlayerData->GuildNumber != this->m_iOwnerGuild)) // dump gObjSecondProc_2
	{
		gObjMoveGate(lpObj->m_Index, 22);
		g_Log.Add("[IceWindCastle_LORDCITY] [%s] User does not belong to Siege Owner Guild. Move To Devias.", lpObj->m_PlayerData->GuildName);
	}
}

// dump PMoveProc: during the battle the players without a registered guild are hidden inside the castle
void CIceWindValley::UserMove(OBJECTSTRUCT * lpObj)
{
	if (this->m_bEnable == false || this->m_iState != ICEWIND_STATE_PLAYING || this->IsInCastle(lpObj) == false)
	{
		if (lpObj->m_PlayerData->m_bIceWindHidden == true)
		{
			lpObj->m_PlayerData->m_bIceWindHidden = false;
			gObjRemoveBuffEffect(lpObj, BUFFTYPE_INVISABLE);
		}

		return;
	}

	if (this->IsParticipant(lpObj) == false)
	{
		// dump 1405F3544: Type 0, a guild master entering the castle registers his guild (140339F10)
		if (this->m_iType == 0 && lpObj->m_PlayerData->GuildNumber > 0 && lpObj->m_PlayerData->GuildStatus == G_MASTER)
		{
			this->RegisterGuildOnEnter(lpObj);
			return;
		}

		if (this->m_bHideUnregisteredPlayer == true && gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_INVISABLE) == false)
		{
			gObjAddBuffEffect(lpObj, BUFFTYPE_INVISABLE, 0, 0, 0, 0, -10);
			lpObj->m_PlayerData->m_bIceWindHidden = true;
		}
		else if (this->m_iType == 1)
		{
			lpObj->m_PlayerData->m_bIceWindHidden = true;
		}
	}
	else if (this->m_iType == 0 && gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_INVISABLE) == true)
	{
		gObjRemoveBuffEffect(lpObj, BUFFTYPE_INVISABLE);
	}
}

// S22 IGC.GameServer_R_dump.exe sub_140339F10, called by PMoveProc 1405F3544: Type0 guild identity joins once, no cost/DB registration.
// Original IsParticipant also checks member count; an out-of-range guild re-enters this producer on every move. Deduplicate identity without adding a new member condition.
// Guild close is asynchronous: native664D95 sends02,66577E frees the slot, and later3D5745 ->4BFDC0 clears its roster index. Validate guild identity and roster name before using a recycled slot.
void CIceWindValley::RegisterGuildOnEnter(OBJECTSTRUCT* lpObj)
{
	if (lpObj == NULL || ObjectMaxRange(lpObj->m_Index) == FALSE || lpObj->Connected != PLAYER_PLAYING || lpObj->Type != OBJ_USER || lpObj->m_PlayerData == NULL)
	{
		return;
	}

	for (std::vector<ICEWIND_GUILD>::const_iterator It = this->m_vtGuild.begin(); It != this->m_vtGuild.end(); It++)
	{
		if (It->iGuildNumber == lpObj->m_PlayerData->GuildNumber)
		{
			return;
		}
	}

	_GUILD_INFO_STRUCT* lpGuild = lpObj->m_PlayerData->lpGuild;

	if (lpGuild == NULL)
	{
		return;
	}

	for (int n = 0; n < MAX_USER_GUILD; n++)
	{
		if (lpGuild->Use[n] == 0 || ObjectMaxRange(lpGuild->Index[n]) == FALSE)
		{
			continue;
		}

		LPOBJ lpMember = &gObj[lpGuild->Index[n]];

		if (lpMember->Connected != PLAYER_PLAYING || lpMember->Type != OBJ_USER || lpMember->m_PlayerData == NULL || lpMember->m_PlayerData->GuildNumber != lpGuild->Number || strncmp(lpMember->Name, lpGuild->Names[n], MAX_ACCOUNT_LEN + 1) != 0)
		{
			continue;
		}

		GSProtocol.GCServerMsgStringSend((char*)this->GetString(2), lpMember->m_Index, 2);
	}

	ICEWIND_GUILD Info{};

	Info.iGuildNumber = lpObj->m_PlayerData->GuildNumber;
	Info.iLeaveTime = -1;
	Info.iSitTime = 0;
	Info.bOffline = false;

	this->m_vtGuild.push_back(Info);
	g_Log.AddC(TColor::DeepSkyBlue, "[IceWindCastle Event] (%d) GuildMaster: %s Register Guild: %s", lpObj->m_Index, lpObj->Name, lpObj->m_PlayerData->GuildName);
}

// dump 14033C150 (LimitedUseCommand event times)
int CIceWindValley::GetRemainMinutes(int & iDays)
{
	time_t tNow = time(NULL);
	tm Now;

	localtime_s(&Now, &tNow);

	bool bFound = false;
	int iRemain = 0x7FFFFFFF;

	for (std::vector<ICEWIND_SCHEDULE>::iterator It = this->m_vtSchedule.begin(); It != this->m_vtSchedule.end(); It++)
	{
		if (It->iDayOfWeek != Now.tm_wday)
		{
			continue;
		}

		if (this->m_iState != ICEWIND_STATE_CLOSED)
		{
			return 0;
		}

		int iDiff = It->iRegMinute + 60 * It->iRegHour - (Now.tm_min + 60 * Now.tm_hour);

		if (iDiff > 0)
		{
			bFound = true;
			iRemain = min(iRemain, iDiff);
		}
	}

	if (bFound == true)
	{
		return iRemain;
	}

	for (int iDay = 1; iDay <= 7; iDay++)
	{
		for (std::vector<ICEWIND_SCHEDULE>::iterator It = this->m_vtSchedule.begin(); It != this->m_vtSchedule.end(); It++)
		{
			if (It->iDayOfWeek == (iDay + Now.tm_wday) % 7)
			{
				iDays = iDay;
				return -1;
			}
		}
	}

	return 0;
}

// ---------------------------------------------------------------- DataServer (dump 1403CDD30..1403CE070)

void CIceWindValley::GDReqRegisterGuild(int iGuildNumber)
{
	if (this->IsEventServer() == false)
	{
		return;
	}

	SDHP_ICEWIND_REG_GUILD pMsg;
	PHeadSubSetB((LPBYTE)&pMsg, 0xC3, 0x52, sizeof(pMsg));
	pMsg.iGuildNumber = iGuildNumber;

	wsDataCli.DataSend((char *)&pMsg, pMsg.h.size);
}

// SDK integration of the existing protected S22 entry sub_140339940, timer caller14053913B; this audit does not claim a new full VM reconstruction.
// Existing Load rearms this one request sequence: guild list first, castle state next. A new request invalidates both local loaded flags until valid responses arrive.
// No automatic retry, ACK, new deadline or wire field is added; failed/incomplete loading remains blocked until an existing manual reload or restart.
void CIceWindValley::GDReqData()
{
	if (this->m_bEnable == false || this->m_bDataRequested == true)
	{
		return;
	}

	this->m_bGuildListLoaded = false;
	this->m_bCastleDataLoaded = false;
	this->m_iPendingState = -1;

	this->GDReqGuildList();
	this->GDReqCastleData();
	this->m_bDataRequested = true;
}

// S22 IGC.GameServer_R_dump.exe sub_1403CDD90: C1 C3:51, 4 bytes, only on the event server (server code 14135CFBC == 1412D767C)
void CIceWindValley::GDReqGuildList()
{
	if (this->IsEventServer() == false)
	{
		return;
	}

	PBMSG_HEAD2 pMsg;
	PHeadSubSetB((LPBYTE)&pMsg, 0xC3, 0x51, sizeof(pMsg));

	wsDataCli.DataSend((char *)&pMsg, pMsg.size);
}

// S22 IGC.GameServer_R_dump.exe sub_1403CDDF0: existing C1:C3:50 request,20 zeroed bytes.
// Original restricts request to the event server, while DS login has no initial owner push. Enabled peers that start after a broadcast otherwise keep owner0.
// Local correction lets enabled non-BattleCore peers load the existing owner/state response; guild-list requests, state execution and saves stay on the event server.
void CIceWindValley::GDReqCastleData()
{
	if (this->m_bEnable == false || g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE)
	{
		return;
	}

	SDHP_ICEWIND_DATA pMsg{};
	PHeadSubSetB((LPBYTE)&pMsg, 0xC3, 0x50, sizeof(pMsg));

	wsDataCli.DataSend((char*)&pMsg, pMsg.h.size);
}

// the DS empties IGC_IceWind_RegGuildList
void CIceWindValley::GDReqDeleteGuildList()
{
	PBMSG_HEAD2 pMsg;
	PHeadSubSetB((LPBYTE)&pMsg, 0xC3, 0x54, sizeof(pMsg));

	wsDataCli.DataSend((char *)&pMsg, pMsg.size);
}

// the DS saves IGC_IceWind_Data and sends it (C3:50) to the other servers of the group
void CIceWindValley::GDReqSaveState()
{
	if (this->IsEventServer() == false)
	{
		return;
	}

	SDHP_ICEWIND_DATA pMsg;
	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xC3, 0x53, sizeof(pMsg));
	pMsg.iCastleState = this->m_iState;

	if (this->m_iOwnerGuild > 0)
	{
		pMsg.iOwnerGuildNumber = this->m_iOwnerGuild;
		pMsg.iOccupied = 1;
	}

	wsDataCli.DataSend((char *)&pMsg, pMsg.h.size);
	g_Log.Add("[IceWindCastle Event] Save State (%d)", pMsg.iCastleState);
}

// S22 IGC.GameServer_R_dump.exe sub_1403CDF90: C2:C3:51 registered guild snapshot, native countWORD+6/data+12.
// Local correction: physical WORD-size contract permits16380 rows, not the previous SDK100. Validate full frame before replacing the list.
// Reload requests repeat this snapshot (Load140338C00); original append duplicates guilds and rewards. Duplicate DB identities are accepted once, with no new retry/ACK/game cap.
void CIceWindValley::DGAnsGuildList(LPBYTE aRecv, int iSize)
{
	if (this->IsEventServer() == false || aRecv == NULL || iSize < sizeof(SDHP_ICEWIND_GUILD_LIST))
	{
		return;
	}

	SDHP_ICEWIND_GUILD_LIST* lpMsg = (SDHP_ICEWIND_GUILD_LIST*)aRecv;

	if (lpMsg->h.c != 0xC2 || lpMsg->h.headcode != 0xC3 || lpMsg->h.subcode != 0x51 || MAKE_NUMBERW(lpMsg->h.sizeH, lpMsg->h.sizeL) != iSize || lpMsg->wCount > MAX_ICEWIND_DB_GUILD)
	{
		return;
	}

	int iExpectedSize = sizeof(SDHP_ICEWIND_GUILD_LIST) + lpMsg->wCount * sizeof(int);

	if (iSize != iExpectedSize)
	{
		return;
	}

	int* lpGuildNumber = (int*)(aRecv + sizeof(SDHP_ICEWIND_GUILD_LIST));
	std::vector<ICEWIND_GUILD> vtGuild;
	std::set<int> setGuildNumber;

	vtGuild.reserve(lpMsg->wCount);

	for (int i = 0; i < lpMsg->wCount; i++)
	{
		if (setGuildNumber.insert(lpGuildNumber[i]).second == false)
		{
			continue;
		}

		ICEWIND_GUILD Info{};

		Info.iGuildNumber = lpGuildNumber[i];
		Info.iLeaveTime = 0;
		Info.iSitTime = 0;
		Info.bOffline = false;

		vtGuild.push_back(Info);
		g_Log.Add("[IceWindCastle Event] Register Guild From DB [%d]!!", Info.iGuildNumber);
	}

	this->m_vtGuild.swap(vtGuild);
	this->m_bGuildListLoaded = true;
	this->ApplyLoadedState();

	g_Log.Add("[IceWindCastle Event] Receive Guild List Count:(%d)", lpMsg->wCount);
}

// S22 IGC.GameServer_R_dump.exe sub_1403CE070: owner data for every same-group server, saved PLAYING resumes as END.
// Local frame/domain validation precedes reads. Retain this existing state until both50 and51 are loaded, rather than losing its callback if a valid50 arrives first.
// Input bytes are not mutated; local pending state and ApplyLoadedState do not add an ACK, retry or persistence field.
void CIceWindValley::DGAnsCastleData(SDHP_ICEWIND_DATA* lpMsg, int iSize)
{
	if (lpMsg == NULL || iSize != sizeof(SDHP_ICEWIND_DATA))
	{
		return;
	}

	if (lpMsg->h.c != 0xC1 || lpMsg->h.size != iSize || lpMsg->h.headcode != 0xC3 || lpMsg->h.subcode != 0x50)
	{
		return;
	}

	if (lpMsg->iCastleState < ICEWIND_STATE_CLOSED || lpMsg->iCastleState > ICEWIND_STATE_END)
	{
		return;
	}

	this->m_bCastleDataLoaded = true;
	this->m_iOwnerGuild = lpMsg->iOwnerGuildNumber;

	int iState = lpMsg->iCastleState;

	if (iState > ICEWIND_STATE_CLOSED)
	{
		g_Log.Add("[IceWindCastle Event] Resync state:(%d)", iState);

		if (iState == ICEWIND_STATE_PLAYING)
		{
			iState = ICEWIND_STATE_END;
		}
	}

	this->m_iPendingState = iState;
	this->ApplyLoadedState();
}

// S22 IGC.GameServer_R_dump.exe sub_14033B820 / sub_14033B9A0 / sub_14033BB00: the three reward blocks share this SDK helper.
// Native GiveRewards sub_14033B550 divides positive participant totals before its member/player calls; local iDivider preserves that order.
// Period buffs persist through E4:01 and need their exact effect tuple in BuffEffectManager.xml Period to restore after login; no invented DB payload.
void CIceWindValley::GiveReward(OBJECTSTRUCT* lpObj, ICEWIND_REWARD* lpReward, int iDivider, int iBagID, LPSTR szFunction)
{
	if (lpObj == NULL || ObjectMaxRange(lpObj->m_Index) == FALSE || lpObj->Connected != PLAYER_PLAYING || lpObj->Type != OBJ_USER || lpObj->m_PlayerData == NULL || lpReward == NULL || iDivider <= 0)
	{
		return;
	}

	int iWCoin = lpReward->iWCoin / iDivider;
	int iGoblinPoint = lpReward->iGoblinPoint / iDivider;
	int iRuud = lpReward->iRuud / iDivider;
	int iContribution = lpReward->iContribution / iDivider;

	if (iWCoin > 0)
	{
		cManager.CoinAdd(lpObj->m_Index, 0, iWCoin, szFunction, 0);
	}

	if (iGoblinPoint > 0)
	{
		cManager.CoinAdd(lpObj->m_Index, 1, iGoblinPoint, szFunction, 0);
	}

	if (iRuud > 0)
	{
		lpObj->m_PlayerData->Ruud = gObjAddCapped(lpObj->m_PlayerData->Ruud, iRuud, MAX_RUUD_CAP);	// [AUDITFIX-9]
		GSProtocol.GCSendRuud(lpObj->m_Index, lpObj->m_PlayerData->Ruud, iRuud, true);
	}

	if (iContribution > 0)
	{
		lpObj->m_PlayerData->m_ContributePoint += iContribution;
		g_GensSystem.GDReqSaveContributePoint(lpObj);
	}

	if (lpReward->iBuffId > 0)
	{
		_tagPeriodBuffEffectInfo PeriodBuff{};

		PeriodBuff.wBuffIndex = (WORD)lpReward->iBuffId;
		PeriodBuff.btEffectType1 = (BYTE)lpReward->iBuffEffect;
		PeriodBuff.wEffectValue1 = (WORD)lpReward->iBuffEffectValue;
		PeriodBuff.dwDuration = lpReward->iBuffDuration;

		if (gObjAddPeriodBuffEffect(lpObj, &PeriodBuff, lpReward->iBuffDuration) == true)
		{
			_tagPeriodBuffInfo BuffInfo{};

			BuffInfo.wBuffIndex = (WORD)lpReward->iBuffId;
			BuffInfo.btEffectType1 = (char)lpReward->iBuffEffect;
			BuffInfo.btEffectType2 = 0;
			BuffInfo.lDuration = lpReward->iBuffDuration;

			g_BuffEffect.RequestPeriodBuffInsert(lpObj, &BuffInfo);
		}
	}

	if (lpReward->bEventBag == true)
	{
		g_BagManager.SearchAndUseBag(lpObj->m_Index, BAG_EVENT, iBagID, lpObj->m_Index); // dump 14033B987 / 14033BAE5 / 14033BC45: bag type 3 (event bag) 77 / 78 / 79
	}
}

// S22 IGC.GameServer_R_dump.exe sub_14033B550: leader reward and split participant rewards; existing local owner/rank ordering remains.
// Local SDK member boundaries validate the cached index before one role binding, then require a connected user and PlayerData; valid members keep their original order.
// Native14033B748 only recalculates a loser with the lord icon; the SDK called SetRank for every loser. Pure lord reconciliation avoids unrelated VIP upgrades.
// Do not replace temporary Fire157 when granting the permanent owner visual; losing owners only remove the exact permanent tuple.
// Guild close is asynchronous: native664D95 sends02,66577E frees the slot, and later3D5745 ->4BFDC0 clears its roster index. Validate guild identity and roster name before using a recycled slot.
void CIceWindValley::GiveRewards()
{
	int iWinnerMembers = 0;
	int iOtherPlayers = 0;

	for (int iPass = 0; iPass < 2; iPass++)
	{
		for (std::vector<ICEWIND_GUILD>::iterator It = this->m_vtGuild.begin(); It != this->m_vtGuild.end(); It++)
		{
			_GUILD_INFO_STRUCT* lpGuild = this->GetGuild(It->iGuildNumber);

			if (lpGuild == NULL)
			{
				continue;
			}

			bool bWinner = (It->iGuildNumber == this->m_iWinnerGuild);

			for (int n = 0; n < MAX_USER_GUILD; n++)
			{
				if (lpGuild->Use[n] == 0 || ObjectMaxRange(lpGuild->Index[n]) == FALSE)
				{
					continue;
				}

				LPOBJ lpMember = &gObj[lpGuild->Index[n]];

				if (lpMember->Connected != PLAYER_PLAYING || lpMember->Type != OBJ_USER || lpMember->m_PlayerData == NULL || lpMember->m_PlayerData->GuildNumber != lpGuild->Number || strncmp(lpMember->Name, lpGuild->Names[n], MAX_ACCOUNT_LEN + 1) != 0)
				{
					continue;
				}

				if (iPass == 0) // dump 14033BC60 / 14033BD50: counts
				{
					if (this->IsInCastle(lpMember) == true)
					{
						if (bWinner == false)
						{
							iOtherPlayers++;
						}
						else if (lpMember->m_PlayerData->GuildStatus != G_MASTER)
						{
							iWinnerMembers++;
						}
					}

					continue;
				}

				if (bWinner == true)
				{
					if (this->m_bApplyFlameEffect == true && gObjCheckUsedBuffEffect(lpMember, BUFFTYPE_DEBUFF_FIRE) == false)
					{
						gObjAddBuffEffect(lpMember, BUFFTYPE_DEBUFF_FIRE, 0, 0, 0, 0, -10);
					}

					if (lpMember->m_PlayerData->GuildStatus == G_MASTER)
					{
						this->GiveReward(lpMember, &this->m_RewardLeader, 1, 77, "CIceWindValley::RewardGuildMaster");
						g_CustomRankSystem.SetRank(lpMember);
						gObjViewportListProtocolCreate(lpMember);
					}
					else if (this->IsInCastle(lpMember) == true)
					{
						this->GiveReward(lpMember, &this->m_RewardMember, iWinnerMembers, 78, "CIceWindValley::RewardGuildMember");
					}
				}
				else
				{
					if (this->HasOwnerFlame(lpMember) == true)
					{
						gObjRemoveBuffEffect(lpMember, BUFFTYPE_DEBUFF_FIRE);
					}

					g_CustomRankSystem.SyncIceWindRank(lpMember);

					if (this->IsInCastle(lpMember) == true)
					{
						this->GiveReward(lpMember, &this->m_RewardPlayer, iOtherPlayers, 79, "CIceWindValley::RewardOtherPlayer");
					}
				}
			}
		}
	}
}

// S22 IGC.GameServer_R_dump.exe sub_14033BEB0, caller1403D6CFE: owner-master language notice, rank refresh and permanent flame for owner members.
// The flame is transient and logout clears it; original membership login restores it, with the existing one-second reconciliation covering later membership/death changes.
void CIceWindValley::UserLogin(OBJECTSTRUCT* lpObj)
{
	if (lpObj == NULL || ObjectMaxRange(lpObj->m_Index) == FALSE || lpObj->Type != OBJ_USER || lpObj->m_PlayerData == NULL)
	{
		return;
	}

	if (this->m_bEnable == false || this->m_iOwnerGuild <= 0 || lpObj->m_PlayerData->GuildNumber != this->m_iOwnerGuild)
	{
		return;
	}

	if (lpObj->m_PlayerData->GuildStatus == G_MASTER)
	{
		// dump 14033BF47 / 14033BFAA / 14033BFBF: string 11 with the master name and the map name of each language 0..5 (1404F8FC0,
		// 14064CE80), every playing user gets the text of its language (14064CF80)
		NOTICE_LANG Notice{};

		for (int i = 0; i < MAX_NOTICE_LANG; i++)
		{
			TNotice::MakeNoticeLang(&Notice, 0, i, (LPSTR)this->GetString(11), lpObj->Name, Lang.GetMap(i, lpObj->MapNumber));
		}

		TNotice::SendNoticeLangToAllUser(&Notice);

		g_CustomRankSystem.SetRank(lpObj);
		gObjViewportListProtocolCreate(lpObj);
	}

	if (this->m_bApplyFlameEffect == true && gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_DEBUFF_FIRE) == false)
	{
		gObjAddBuffEffect(lpObj, BUFFTYPE_DEBUFF_FIRE, 0, 0, 0, 0, -10);
	}
}

// dump 14033C0A0: the CityLord warp NPC moves the castle owner guild to the lord map
bool CIceWindValley::NpcTalk(OBJECTSTRUCT * lpNpc, OBJECTSTRUCT * lpObj)
{
	if (this->m_bEnable == false || this->m_bCityLordMap == false || lpNpc->Class != this->m_iCityLordNpc || lpNpc->MapNumber != this->m_iCityLordNpcMap ||
		lpNpc->StartX != this->m_iCityLordNpcX || lpNpc->StartY != this->m_iCityLordNpcY)
	{
		return false;
	}

	if (this->m_iOwnerGuild <= 0 || lpObj->m_PlayerData->GuildNumber != this->m_iOwnerGuild)
	{
		return false;
	}

	gObjMoveGate(lpObj->m_Index, this->m_iCityLordGate);
	return true;
}

// dump gObjMoveGate: Devias 3 during the siege, the lord map for others than the owner guild
bool CIceWindValley::IsMoveBlocked(OBJECTSTRUCT * lpObj, int iGate, int iMapNumber)
{
	if (this->m_bEnable == false || lpObj->Type != OBJ_USER)
	{
		return false;
	}

	if (this->m_bBlockMoveDevias3 == true && (this->m_iState == ICEWIND_STATE_PREPARE || this->m_iState == ICEWIND_STATE_PLAYING) && iGate == ICEWIND_DEVIAS3_GATE)
	{
		return true;
	}

	if (this->m_bCityLordMap == true && iMapNumber == this->m_iCityLordMap && (this->m_iOwnerGuild <= 0 || lpObj->m_PlayerData->GuildNumber != this->m_iOwnerGuild))
	{
		return true;
	}

	return false;
}

// Local integration predicate for the exact Ice Wind owner tuple in S22 sub_14033B550 (write14033B634) / sub_14033BEB0 (write14033C01B).
// Buff157 is also a generic Fire ID: only the permanent -10 duration, zero-effect/value tuple is ownership cleanup material; temporary Fire remains untouched.
bool CIceWindValley::HasOwnerFlame(OBJECTSTRUCT* lpObj) const
{
	if (lpObj == NULL)
	{
		return false;
	}

	for (int i = 0; i < MAX_BUFFEFFECT; i++)
	{
		const EFFECTLIST* lpEffect = &lpObj->m_BuffEffectList[i];

		if (lpEffect->BuffIndex == BUFFTYPE_DEBUFF_FIRE && lpEffect->EffectDuration == -10 && lpEffect->EffectType1 == 0 && lpEffect->EffectType2 == 0 && lpEffect->EffectValue1 == 0 && lpEffect->EffectValue2 == 0)
		{
			return true;
		}
	}

	return false;
}

// Local load coordination around original S22 sub_1403CE070 -> sub_14033A100 and the existing SDK registration-list preservation.
// Both existing responses can complete the initial load; a pending state is consumed once before its callback. Other peers load ownership but never execute this event state machine.
// Packet50 does not carry a victory result. Clear the old local winner before restoring a state, so reloading END cannot pay the previous capture again.
// Repeating REG must not restart its registration clock (sub_14033A1F0); repeating END must not rerun its effects. CLOSED keeps its existing DB-list cleanup.
// Pending state is transient, -1 means none; no new protocol code, ACK, retry, epoch or database field.
void CIceWindValley::ApplyLoadedState()
{
	if (this->IsEventServer() == false)
	{
		this->m_iPendingState = -1;
		return;
	}

	if (this->m_bGuildListLoaded == false || this->m_bCastleDataLoaded == false || this->m_iPendingState < 0)
	{
		return;
	}

	int iState = this->m_iPendingState;

	this->m_iPendingState = -1;
	this->m_bWinner = false;

	if (iState == this->m_iState && (iState == ICEWIND_STATE_REGISTRATION || iState == ICEWIND_STATE_END))
	{
		return;
	}

	if (iState == ICEWIND_STATE_REGISTRATION)
	{
		std::vector<ICEWIND_GUILD> vtGuild = this->m_vtGuild;

		this->SetState(ICEWIND_STATE_REGISTRATION);
		this->m_vtGuild = vtGuild;
	}
	else
	{
		this->SetState(iState);
	}
}
