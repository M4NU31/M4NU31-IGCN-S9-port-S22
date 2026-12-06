//////////////////////////////////////////////////////////////////////
// CustomRankSystem.cpp
#include "stdafx.h"
#include "IceWindValley.h"
#include "CustomRankSystem.h"
#include "user.h"
#include "TLog.h"
#include "configread.h"
#include "winutil.h"
#include "giocp.h"
#include "VipSys.h"
#include "SProtocol.h"
#include "CastleSiegeSync.h"

CustomRankSystem g_CustomRankSystem;

CustomRankSystem::CustomRankSystem()
{
	this->m_bEnable = false;
	this->m_iSiegeLordRank = -1;
	this->m_iIWCLordRank = -1;
	this->m_bDBRankPriority = false;
	this->m_iVIPRankUpType = 0;
	this->m_bVipConditionMandatory = false;
	this->m_bMeetAllConditions = false;
}

CustomRankSystem::~CustomRankSystem()
{
}

// dump 1402D7700 (reset 1402D7680)
void CustomRankSystem::Load(LPSTR szFile)
{
	this->m_bEnable = false;
	this->m_iSiegeLordRank = -1;
	this->m_iIWCLordRank = -1;
	this->m_vtRank.clear();

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("%s load fail [%s]", szFile, res.description());
		return;
	}

	pugi::xml_node main = file.child("CustomRanks");

	this->m_bEnable = main.attribute("Enabled").as_bool(false);
	this->m_bDBRankPriority = main.attribute("DBRankPriority").as_bool(false);
	this->m_iVIPRankUpType = main.attribute("VIPRankUpType").as_int(0);
	this->m_bVipConditionMandatory = main.attribute("VipConditonMandatory").as_bool(false);
	this->m_bMeetAllConditions = main.attribute("MeetAllConditions").as_bool(false);

	if (this->m_bEnable == false)
	{
		return;
	}

	int iIndex = 0;

	for (pugi::xml_node rank = main.child("Rank"); rank && iIndex < MAX_CUSTOM_RANK; rank = rank.next_sibling("Rank"), iIndex++)
	{
		CUSTOM_RANK Rank;

		Rank.iIndex = iIndex;
		Rank.iMinLevel = rank.attribute("MinLevel").as_int(0);
		Rank.iMaxLevel = rank.attribute("MaxLevel").as_int(0);
		Rank.iMinReset = rank.attribute("MinReset").as_int(0);
		Rank.iMaxReset = rank.attribute("MaxReset").as_int(0);
		Rank.iMinGR = rank.attribute("MinGR").as_int(0);
		Rank.iMaxGR = rank.attribute("MaxGR").as_int(0);
		Rank.iVipType = g_VipSystem.GetVipLevel(rank.attribute("VipType").as_int(0));	// dump 1402D7700: 1404B6630, -1 for a type not in VIPSystem.xml
		Rank.bIWCLord = rank.attribute("IWCLord").as_int(0) == 1;
		Rank.bSiegeLord = rank.attribute("SiegeLord").as_int(0) == 1;
		Rank.strImageName = rank.attribute("ImageName").as_string("");

		// S22 IGC.GameServer_R_dump.exe sub_1402D76A0: IWCLord == 1 (+0x28) marks the Ice Wind lord rank, otherwise SiegeLord == 1
		// (+0x2C) the Castle Siege lord rank; one rank is never both
		if (Rank.bIWCLord == true)
		{
			this->m_iIWCLordRank = iIndex;
		}
		else if (Rank.bSiegeLord == true)
		{
			this->m_iSiegeLordRank = iIndex;
		}

		this->m_vtRank.push_back(Rank);
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1402D7AC0, 1402D7AEA..1402D7C04, and corresponding sub_1402D7D20: DB/PCR, Ice Wind, Castle Siege, then Equality.
// Local extraction moves the existing Equality decision here from SetRank; -2 now denotes only normal fallback. All callers remain inside the same rank owner.
int CustomRankSystem::GetSpecialRank(OBJECTSTRUCT* lpObj)
{
	if (this->m_bDBRankPriority == true && lpObj->m_PlayerData->m_iPCR >= 0)
	{
		return lpObj->m_PlayerData->m_iPCR;
	}

	// dump 1402D7B43 / 1402D7BA6 also take these ranks when no rank has IWCLord / SiegeLord (-1), so a lord loses its normal rank icon
	// (original defect): without such a rank the lord keeps the rank of its VIP / resets / level
	if (this->m_iIWCLordRank >= 0 && g_IceWindValley.IsCastleOwnerMaster(lpObj) == true)
	{
		return this->m_iIWCLordRank;
	}

	// dump 1402D7BAF: every member of the castle owner guild (CCastleSiegeSync::CheckCastleOwnerMember 14032D920 compares the guild name)
	if (this->m_iSiegeLordRank >= 0 && g_CastleSiegeSync.CheckCastleOwnerMember(lpObj->m_Index) == TRUE)
	{
		return this->m_iSiegeLordRank;
	}

	if (g_VipSystem.GetServerAccessType() == VIP_ACCESS_EQUALITY)
	{
		return -1;
	}

	return -2;
}

// S22 IGC.GameServer_R_dump.exe sub_1402D7AC0 (1402D7C19..1402D7CA5, the rest is SetRank / GetSpecialRank): the first rank
// matching the VIP type of a VIP user (CVipSystem::IsVipUser 1404B65B0), else its resets or level. VipConditonMandatory only
// skips the other conditions of a VIP user whose type is not the one of the rank; a user without VIP always tries them
int CustomRankSystem::GetRankAnyCondition(OBJECTSTRUCT * lpObj)
{
	bool bVip = g_VipSystem.IsVipUser(lpObj);
	int iLevel = lpObj->Level + lpObj->m_PlayerData->MasterLevel;

	for (std::vector<CUSTOM_RANK>::iterator It = this->m_vtRank.begin(); It != this->m_vtRank.end(); It++)
	{
		if (bVip == true)
		{
			if (lpObj->m_PlayerData->VipType == It->iVipType)
			{
				return It->iIndex;
			}

			if (this->m_bVipConditionMandatory == true)
			{
				continue;
			}
		}

		if (It->iMaxReset > 0 && lpObj->m_PlayerData->m_iResets >= It->iMinReset && lpObj->m_PlayerData->m_iResets <= It->iMaxReset)
		{
			return It->iIndex;
		}

		if (It->iMaxLevel > 0 && iLevel >= It->iMinLevel && iLevel <= It->iMaxLevel)
		{
			return It->iIndex;
		}
	}

	return -1;
}

// S22 IGC.GameServer_R_dump.exe sub_1402D7D20 (1402D7E6B..1402D7EF5, the private / lord ranks and VipRankUp are in SetRank /
// GetSpecialRank): VIP type (of a VIP user, CVipSystem::IsVipUser 1404B65B0), resets and level must all match. Original defect
// not reproduced: with VipConditonMandatory the dump skips every rank for a VIP user (1402D7EB0) and never checks the VIP type of
// a user without VIP; here the VIP type of the rank is required from every user and a VIP user keeps its matching rank
int CustomRankSystem::GetRankAllConditions(OBJECTSTRUCT * lpObj)
{
	bool bVip = g_VipSystem.IsVipUser(lpObj);
	int iLevel = lpObj->Level + lpObj->m_PlayerData->MasterLevel;

	for (std::vector<CUSTOM_RANK>::iterator It = this->m_vtRank.begin(); It != this->m_vtRank.end(); It++)
	{
		if ((bVip == true || (this->m_bVipConditionMandatory == true && It->iVipType > 0)) && lpObj->m_PlayerData->VipType != It->iVipType)
		{
			continue;
		}

		if (It->iMaxReset > 0 && (lpObj->m_PlayerData->m_iResets < It->iMinReset || lpObj->m_PlayerData->m_iResets > It->iMaxReset))
		{
			continue;
		}

		if (It->iMaxLevel > 0 && (iLevel < It->iMinLevel || iLevel > It->iMaxLevel))
		{
			continue;
		}

		return It->iIndex;
	}

	return -1;
}

// dump 1402D8380: VIPRankUpType gives the VIP type of the first rank whose resets / grand resets / level range is met.
// Original defect guarded: the dump sends the 30 day VIP buy (14063FBD0, JoinServer 0xD3 IGC_VipAdd) at every SetRank, also
// with the type the user already has or with type 0, so each login / reset / bill answer adds 30 more days (or overwrites
// a bought VIP with 0); the port buys only a set type the user does not have
void CustomRankSystem::VipRankUp(OBJECTSTRUCT * lpObj)
{
	for (std::vector<CUSTOM_RANK>::iterator It = this->m_vtRank.begin(); It != this->m_vtRank.end(); It++)
	{
		bool bMeet = false;

		switch (this->m_iVIPRankUpType)
		{
			case 1:
				bMeet = lpObj->m_PlayerData->m_iResets >= It->iMinReset && lpObj->m_PlayerData->m_iResets <= It->iMaxReset;
				break;
			case 2:
				bMeet = lpObj->m_PlayerData->m_iGrandResets >= It->iMinGR && lpObj->m_PlayerData->m_iGrandResets <= It->iMaxGR;
				break;
			case 3:
				bMeet = lpObj->Level >= It->iMinLevel && lpObj->Level <= It->iMaxLevel;
				break;
		}

		if (bMeet == false)
		{
			continue;
		}

		if (It->iVipType > 0 && lpObj->m_PlayerData->VipType != It->iVipType)
		{
			GJVipBuy(lpObj->AccountID, It->iVipType, 30);
			g_VipSystem.SetVipForUser(lpObj, It->iVipType);
			g_Log.AddC(TColor::Orange, "[CustomRanks][%d][%s][%s] VIP Upgrade to Type %d", lpObj->m_Index, lpObj->AccountID, lpObj->Name, lpObj->m_PlayerData->VipType);
		}

		return;
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1402D84D0 dispatches sub_1402D7AC0 / sub_1402D7D20: precedence and final rank assignment.
// Pure selector extraction preserves VIPRankUp only for normal fallback, before Any/All selection, and retains SDK prior original-defect guards.
// Local actor validation prevents the SDK relocated PlayerData rank from being dereferenced for null/non-user handles.
void CustomRankSystem::SetRank(OBJECTSTRUCT* lpObj)
{
	if (lpObj == NULL || ObjectMaxRange(lpObj->m_Index) == FALSE || lpObj->Type != OBJ_USER || lpObj->m_PlayerData == NULL)
	{
		return;
	}

	if (this->m_bEnable == false)
	{
		lpObj->m_PlayerData->m_iCustomRank = -1;
		return;
	}

	int iRank = this->GetSpecialRank(lpObj);

	if (iRank == -2 && this->m_iVIPRankUpType > 0)
	{
		this->VipRankUp(lpObj);
	}

	iRank = this->SelectRank(lpObj, iRank);

	if (iRank != lpObj->m_PlayerData->m_iCustomRank)
	{
		g_Log.Add("[%s][%s] Set Rank Icon %d", lpObj->AccountID, lpObj->Name, iRank);
		lpObj->m_PlayerData->m_iCustomRank = iRank;
	}
}

void CustomRankSystem::GCSendViewport(OBJECTSTRUCT * lpObj)
{
	BYTE btBuffer[sizeof(PMSG_CUSTOM_RANK_VIEWPORT) + (MAX_VIEWPORT + 1) * sizeof(PMSG_CUSTOM_RANK_ENTRY)];
	PMSG_CUSTOM_RANK_VIEWPORT * lpMsg = (PMSG_CUSTOM_RANK_VIEWPORT *)btBuffer;
	PMSG_CUSTOM_RANK_ENTRY * lpEntry = (PMSG_CUSTOM_RANK_ENTRY *)&btBuffer[sizeof(PMSG_CUSTOM_RANK_VIEWPORT)];
	bool bHideRanks = lpObj->m_PlayerData->m_bCustomRankOff;	// dump obj+4925: the player turned the icons off
	int iCount = 0;

	lpEntry[iCount].wIndex = lpObj->m_Index;
	lpEntry[iCount].btRank = (bHideRanks == true) ? 0xFF : (BYTE)lpObj->m_PlayerData->m_iCustomRank;
	lpEntry[iCount].btPad = 0;
	iCount++;

	for (int n = 0; n < MAX_VIEWPORT; n++)
	{
		VIEWPORT_PLAYER_STRUCT * lpVp = &lpObj->VpPlayer2[n];

		if (lpVp->state != 2 || lpVp->type != OBJ_USER || ObjectMaxRange(lpVp->number) == false)
		{
			continue;
		}

		LPOBJ lpTarget = &gObj[lpVp->number];

		if (lpTarget->Connected < PLAYER_PLAYING || lpTarget->Type != OBJ_USER)
		{
			continue;
		}

		// dump: no icons in Chaos Castle (18..23, 53) and map 97
		if ((lpTarget->MapNumber >= 18 && lpTarget->MapNumber <= 23) || lpTarget->MapNumber == 53 || lpTarget->MapNumber == 97)
		{
			continue;
		}

		if (lpTarget->m_PlayerData->m_iCustomRank < 0 || lpTarget->m_PlayerData->m_bCustomRankHidden == true)
		{
			continue;
		}

		lpEntry[iCount].wIndex = lpTarget->m_Index;
		lpEntry[iCount].btRank = (bHideRanks == true) ? 0xFF : (BYTE)lpTarget->m_PlayerData->m_iCustomRank;
		lpEntry[iCount].btPad = 0;
		iCount++;
	}

	int iSize = sizeof(PMSG_CUSTOM_RANK_VIEWPORT) + iCount * sizeof(PMSG_CUSTOM_RANK_ENTRY);

	PHeadSubSetW((LPBYTE)lpMsg, 0xFA, 0xB2, iSize);
	lpMsg->btCount = iCount;

	IOCP.DataSend(lpObj->m_Index, btBuffer, iSize);
}

// dump 1402D7F80, called for every object (from index 0) by gObjSecondProc (140539A30) timer 101: only the FA:B2 viewport of the
// ranks. The rank itself is set by SetRank (1402D84D0) at the character load, the reset, the VIP answer of the JoinServer and the
// Ice Wind lord change, not here. A playing user not leaving (140665CD0, 1402D7FB4) that is not waiting its regen (obj+0x8FB
// RegenOk <= 0, 1402D7FCC)
void CustomRankSystem::Run(OBJECTSTRUCT * lpObj)
{
	if (this->m_bEnable == false)
	{
		return;
	}

	if (gObjIsConnectedEx(lpObj->m_Index) == FALSE || lpObj->RegenOk > 0)
	{
		return;
	}

	this->GCSendViewport(lpObj);
}

// Local ownership-change integration for the existing S22 CustomRankSystem rank precedence in sub_1402D7AC0 / sub_1402D7D20; SetRank leaf sub_1402D84D0 selects them.
// Compare the final pure selection, including normal fallbacks that reuse the lord index, DB/PCR priority and Castle Siege.
// Only a changed final icon involving Ice Wind invokes SetRank and refreshes. Pure evaluation does not run VIPRankUp, sub_1402D8380.
void CustomRankSystem::SyncIceWindRank(OBJECTSTRUCT* lpObj)
{
	if (this->m_bEnable == false || this->m_iIWCLordRank < 0 || lpObj == NULL || ObjectMaxRange(lpObj->m_Index) == FALSE || lpObj->Connected != PLAYER_PLAYING || lpObj->Type != OBJ_USER || lpObj->m_PlayerData == NULL)
	{
		return;
	}

	int iExpectedRank = this->SelectRank(lpObj, this->GetSpecialRank(lpObj));
	int iOldRank = lpObj->m_PlayerData->m_iCustomRank;

	if (iOldRank == iExpectedRank || (iOldRank != this->m_iIWCLordRank && iExpectedRank != this->m_iIWCLordRank))
	{
		return;
	}

	this->SetRank(lpObj);

	if (lpObj->m_PlayerData->m_iCustomRank != iOldRank)
	{
		gObjViewportListProtocolCreate(lpObj);
	}
}

// Local pure extraction of SetRank selection: native sub_1402D7AC0 any-condition tail / sub_1402D7D20 all-condition tail.
// GetSpecialRank has already resolved private/lord/Equality priority; this method only reads existing selectors and never upgrades VIP, writes rank, sends or buys anything.
int CustomRankSystem::SelectRank(OBJECTSTRUCT* lpObj, int iSpecialRank)
{
	if (iSpecialRank != -2)
	{
		return iSpecialRank;
	}

	return (this->m_bMeetAllConditions == true) ? this->GetRankAllConditions(lpObj) : this->GetRankAnyCondition(lpObj);
}
