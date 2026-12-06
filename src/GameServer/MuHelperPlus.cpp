//////////////////////////////////////////////////////////////////////
// MuHelperPlus.cpp
#include "stdafx.h"
#include "IceWindValley.h"
#include "MuHelperPlus.h"
#include "user.h"
#include "protocol.h"
#include "TLog.h"
#include "configread.h"
#include "GameMain.h"
#include "Gate.h"
#include "PartyClass.h"
#include "VipSys.h"
#include "GodOfDarkness.h"
#include "Ferea.h"
#include "NixiesLake.h"
#include "Lang.h"
#include "winutil.h"
#include "EDSProtocol.h"
#include "GensSystem.h"
#include "MoveCommand.h"
#include "MapClass.h"
#include "MapAttribute.h"
#include "SProtocol.h"
#include "ProhibitedSymbols.h"
#include "AntiSwear.h"

CMuHelperPlus g_MuHelperPlus;

#pragma pack (1)
struct PMSG_REQ_MUHELPERPLUS_RUN	// C1 BF:85
{
	PBMSG_HEAD2 h;
	int iArea;	// 4 <HuntAreas> Index
	BYTE btType;	// 8
	BYTE btElement;	// 9 0 any
	BYTE btEnable;	// A
	BYTE btMaxDeaths;	// B
};

struct PMSG_REQ_MUHELPERPLUS_MOVEMAP	// C1 BF:81
{
	PBMSG_HEAD2 h;
	int iServerCode;	// 4
	int iAreaID;	// 8
	BYTE btMaxDeaths;	// C
};

struct PMSG_REQ_MUHELPERPLUS_INVITE	// C1 BF:83 (dump 140456CD0)
{
	PBMSG_HEAD2 h;
	char szName[MAX_ACCOUNT_LEN + 1];	// 4
};

struct PMSG_REQ_MUHELPERPLUS_RECRUIT	// C1 BF:84, 64 bytes (dump 140456F40)
{
	PBMSG_HEAD2 h;
	int iUnk4;	// 4
	BYTE btPartyCount;	// 8 - wanted party size
	BYTE btRecruitData[55];	// 9 - kept by the dump in USER_DATA +1088, not read by the server
};

struct PMSG_ANS_MUHELPERPLUS_RESULT	// C1 BF:83 / BF:84, 5 bytes
{
	PBMSG_HEAD2 h;
	BYTE btResult;	// 4
};

struct SDHP_MUHELPERPLUS_GROUND_STATE	// C1 BF:00 GS -> ExDataServer, 36 bytes (dump 140457D40, EDS 14003AC40)
{
	PBMSG_HEAD2 h;
	int iServerCode;	// 4
	int iGroundID;	// 8
	int aIndex;	// C
	int iCharacterDbNumber;	// 10
	char szName[MAX_ACCOUNT_LEN + 1];	// 14
	BYTE btHelper;	// 1F - 1 MuHelper Plus run, 0 user standing there
	BYTE btSet;	// 20 - 1 occupied, 0 free
	BYTE btPad21[3];
};
static_assert(sizeof(SDHP_MUHELPERPLUS_GROUND_STATE) == 36, "SDHP_MUHELPERPLUS_GROUND_STATE must be 36 bytes");

struct SDHP_REQ_MUHELPERPLUS_FIND_GROUND	// C1 BF:01 GS -> ExDataServer, 28 bytes (dump 140457E20, EDS 14003ACC0)
{
	PBMSG_HEAD2 h;
	int aIndex;	// 4
	int iCharacterDbNumber;	// 8 - the EDS reserves the ground for this character
	int iServerCode;	// C - channel asking (not searched)
	short sVipLevel;	// 10 - compared with the VIP of each channel
	BYTE btPad12[2];
	int iArea;	// 14 - <HuntAreas> Index
	BYTE btType;	// 18
	BYTE btElement;	// 19 - 0 any
	BYTE btPad1A[2];
};
static_assert(sizeof(SDHP_REQ_MUHELPERPLUS_FIND_GROUND) == 28, "SDHP_REQ_MUHELPERPLUS_FIND_GROUND must be 28 bytes");

struct SDHP_ANS_MUHELPERPLUS_FIND_GROUND	// C1 BF:01 ExDataServer -> GS, 24 bytes (EDS 14003ACC0, dump 140457EF0)
{
	PBMSG_HEAD2 h;
	BYTE btResult;	// 4 - 1 found
	BYTE btPad5[3];
	int aIndex;	// 8
	int iUnkC;	// C
	int iServerCode;	// 10 - channel of the ground
	int iGroundID;	// 14
};
static_assert(sizeof(SDHP_ANS_MUHELPERPLUS_FIND_GROUND) == 24, "SDHP_ANS_MUHELPERPLUS_FIND_GROUND must be 24 bytes");
#pragma pack ()

struct PMSG_ANS_MUHELPERPLUS_RUN	// C1 BF:80, 20 bytes
{
	PBMSG_HEAD2 h;
	int iResult;	// 4
	int iServerCode;	// 8
	int iAreaID;	// C
	BYTE btDeaths;	// 10
};

struct PMSG_ANS_MUHELPERPLUS_START	// C1 BF:82, 16 bytes
{
	PBMSG_HEAD2 h;
	BYTE btResult;	// 4
	BYTE btWaitParty;	// 5
	int iAreaID;	// 8
	int iServerCode;	// C
};

static_assert(sizeof(PMSG_ANS_MUHELPERPLUS_RUN) == 20, "PMSG_ANS_MUHELPERPLUS_RUN must be 20 bytes");
static_assert(sizeof(PMSG_ANS_MUHELPERPLUS_START) == 16, "PMSG_ANS_MUHELPERPLUS_START must be 16 bytes");

CMuHelperPlus::CMuHelperPlus()
{
	this->m_bEnable = false;
	this->m_iReqMoney = 0;
	this->m_iMinVipLevel = -1;
	this->m_bUseSafeZoneGate = true;
}

CMuHelperPlus::~CMuHelperPlus()
{
}

void CMuHelperPlus::Load(LPSTR szFile)
{
	this->m_bEnable = false;
	this->m_iReqMoney = 0;
	this->m_iMinVipLevel = -1;
	this->m_bUseSafeZoneGate = true;
	this->m_mapAreaInfo.clear();
	this->m_mapGround.clear();

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("Error loading %s file (%s)", szFile, res.description());
		return;
	}

	pugi::xml_node plus = file.child("MuHelper").child("HelperPlus");

	this->m_bEnable = plus.attribute("Enable").as_int(0) != 0;
	this->m_iReqMoney = plus.attribute("ReqMoney").as_int(0);
	this->m_iMinVipLevel = plus.attribute("MinVipLevel").as_int(-1);

	pugi::xml_node info = plus.child("HuntAreaInfo");

	this->m_bUseSafeZoneGate = info.attribute("UseSafeZoneGate").as_int(1) != 0;

	for (pugi::xml_node area = info.child("Area"); area; area = area.next_sibling())
	{
		MUHELPERPLUS_AREA_INFO Info;

		Info.iID = area.attribute("ID").as_int(-1);
		Info.iIndex = area.attribute("Index").as_int(-1);
		Info.wMapNumber = area.attribute("MapNumber").as_int(0);
		Info.btType = area.attribute("Type").as_int(0);
		Info.btElement = area.attribute("Element").as_int(0);
		Info.btStartX = area.attribute("StartX").as_int(0);
		Info.btStartY = area.attribute("StartY").as_int(0);
		Info.btEndX = area.attribute("EndX").as_int(0);
		Info.btEndY = area.attribute("EndY").as_int(0);
		Info.btBuffX = area.attribute("BuffX").as_int(0);
		Info.btBuffY = area.attribute("BuffY").as_int(0);
		Info.btHuntEntranceX = area.attribute("HuntEntranceX").as_int(0);
		Info.btHuntEntranceY = area.attribute("HuntEntranceY").as_int(0);
		Info.btHuntStartX = area.attribute("HuntStartX").as_int(0);
		Info.btHuntStartY = area.attribute("HuntStartY").as_int(0);
		Info.btChannelChangeX = area.attribute("ChannelChangeX").as_int(0);
		Info.btChannelChangeY = area.attribute("ChannelChangeY").as_int(0);
		Info.wHuntZoneGate = area.attribute("HuntZoneGate").as_int(0);
		Info.wSafeZoneGate = area.attribute("SafeZoneGate").as_int(0);

		if (Info.iID < 0 || this->m_mapAreaInfo.find(Info.iID) != this->m_mapAreaInfo.end())
		{
			g_Log.AddC(TColor::Red, "[MuHelperPlus] Invalid or duplicated hunt area ID (%d), entry skipped", Info.iID);	// shipped S22 MuHelper.xml repeats ID 329
			continue;
		}

		this->m_mapAreaInfo[Info.iID] = Info;

		MUHELPERPLUS_GROUND Ground;
		Ground.iState = -1;
		Ground.iIndex = -1;
		this->m_mapGround[Info.iID] = Ground;
	}

	g_Log.Add("[MuHelperPlus] Loaded, enabled: %d, hunting grounds: %d", this->m_bEnable, this->m_mapAreaInfo.size());
}

MUHELPERPLUS_AREA_INFO * CMuHelperPlus::GetAreaInfo(int iID)
{
	std::map<int, MUHELPERPLUS_AREA_INFO>::iterator it = this->m_mapAreaInfo.find(iID);
	return it == this->m_mapAreaInfo.end() ? NULL : &it->second;
}

// S22 IGC.GameServer_R_dump.exe sub_1404585B0: only on a normal server, not in the boss zones nor on map 139
bool CMuHelperPlus::IsAllowedMap(int iMapNumber, int x, int y)
{
	if (g_ConfigRead.server.GetServerType() != SERVER_NORMAL)
	{
		return false;
	}

	// dump 1404585C0..1404585EC: the boss zones of Ferea (112) and Nixies Lake (113) are refused as the God of Darkness zone
	if (iMapNumber == MAP_INDEX_FEREA)
	{
		return g_FereaBossZone.IsFereaBossZone(x, y) == false;
	}

	if (iMapNumber == MAP_INDEX_NIXIES_LAKE)
	{
		return g_NixiesLakeBossZone.IsBossZone(x, y) == false;
	}

	if (iMapNumber == GOD_OF_DARKNESS_MAP)
	{
		return g_GodOfDarkness.IsInZone(x, y) == false;
	}

	return iMapNumber != 139;
}

bool CMuHelperPlus::IsPartyLeader(LPOBJ lpObj)
{
	return lpObj->PartyNumber < 0 || gParty.Isleader(lpObj->PartyNumber, lpObj->m_Index, lpObj->DBNumber) != FALSE;
}

int CMuHelperPlus::FindFreeGround(int aIndex, int iArea, BYTE btType, BYTE btElement)
{
	for (std::map<int, MUHELPERPLUS_AREA_INFO>::iterator it = this->m_mapAreaInfo.begin(); it != this->m_mapAreaInfo.end(); it++)
	{
		if (it->second.iIndex != iArea || it->second.btType != btType || (btElement != 0 && it->second.btElement != btElement))
		{
			continue;
		}

		MUHELPERPLUS_GROUND & Ground = this->m_mapGround[it->first];

		if (Ground.iState == -1 || (Ground.iState == 0 && Ground.iIndex == aIndex))
		{
			return it->first;
		}
	}

	return -1;
}

bool CMuHelperPlus::SetGround(int iID, int aIndex, bool bHelper)
{
	std::map<int, MUHELPERPLUS_GROUND>::iterator it = this->m_mapGround.find(iID);

	if (it == this->m_mapGround.end())
	{
		return false;
	}

	MUHELPERPLUS_GROUND & Ground = it->second;

	if (Ground.iState != -1 && (bHelper == false || Ground.iState != 0 || Ground.iIndex != aIndex))
	{
		return false;
	}

	Ground.iState = bHelper == true ? 1 : 0;
	Ground.iIndex = aIndex;
	Ground.szName = gObj[aIndex].Name;
	this->GDSetGroundState(aIndex, iID, true, bHelper);

	g_Log.Add("[MuHelperPlus][%s][%s] Hunting Ground [%d] Set to User.", gObj[aIndex].AccountID, gObj[aIndex].Name, iID);
	return true;
}

void CMuHelperPlus::ClearGround(int iID, bool bHelper)
{
	std::map<int, MUHELPERPLUS_GROUND>::iterator it = this->m_mapGround.find(iID);

	if (it == this->m_mapGround.end())
	{
		return;
	}

	int aIndex = it->second.iIndex;

	it->second.iState = -1;
	it->second.iIndex = -1;
	it->second.szName.clear();
	this->GDSetGroundState(aIndex, iID, false, bHelper);	// not sent when the user is gone, as the dump

	g_Log.Add("[MuHelperPlus] Hunting Ground [%d] Clear.", iID);
}

// BF:00: occupation of a ground of this channel, kept by the ExDataServer for the other channels (dump 140457D40)
void CMuHelperPlus::GDSetGroundState(int aIndex, int iID, bool bSet, bool bHelper)
{
	if (ObjectMaxRange(aIndex) == false || gObjIsConnected(aIndex) == FALSE)
	{
		return;
	}

	SDHP_MUHELPERPLUS_GROUND_STATE pMsg;
	memset(&pMsg, 0x00, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xBF, 0x00, sizeof(pMsg));
	pMsg.iServerCode = g_ConfigRead.server.GetGameServerCode();
	pMsg.iGroundID = iID;
	pMsg.aIndex = aIndex;
	pMsg.iCharacterDbNumber = gObj[aIndex].m_PlayerData->m_iCharacterDbNumber;
	memcpy(pMsg.szName, gObj[aIndex].Name, MAX_ACCOUNT_LEN);
	pMsg.btHelper = bHelper == true ? 1 : 0;
	pMsg.btSet = bSet == true ? 1 : 0;

	wsExDbCli.DataSend((char *)&pMsg, pMsg.h.size);
}

// BF:01: no free ground here, the ExDataServer looks for one of the area in the other channels (dump 140457E20)
void CMuHelperPlus::GDReqFindGround(int aIndex, int iArea, BYTE btType, BYTE btElement)
{
	if (ObjectMaxRange(aIndex) == false || gObjIsConnected(aIndex) == FALSE)
	{
		return;
	}

	SDHP_REQ_MUHELPERPLUS_FIND_GROUND pMsg;
	memset(&pMsg, 0x00, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xBF, 0x01, sizeof(pMsg));
	pMsg.aIndex = aIndex;
	pMsg.iCharacterDbNumber = gObj[aIndex].m_PlayerData->m_iCharacterDbNumber;
	pMsg.iServerCode = g_ConfigRead.server.GetGameServerCode();
	pMsg.sVipLevel = g_VipSystem.GetVipLevel(gObj[aIndex].m_PlayerData->VipType);	// dump 140457EA2: 1404B65F0, -1 without a VIP type
	pMsg.iArea = iArea;
	pMsg.btType = btType;
	pMsg.btElement = btElement;

	wsExDbCli.DataSend((char *)&pMsg, pMsg.h.size);
}

// BF:01 answer: ground reserved in another channel -> BF:80 with that channel, the client moves there with BF:81 (dump 140457EF0)
void CMuHelperPlus::DGAnsFindGround(LPBYTE aRecv)
{
	SDHP_ANS_MUHELPERPLUS_FIND_GROUND * lpMsg = (SDHP_ANS_MUHELPERPLUS_FIND_GROUND *)aRecv;
	int aIndex = lpMsg->aIndex;

	if (ObjectMaxRange(aIndex) == false || gObjIsConnected(aIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER || lpObj->Connected < PLAYER_PLAYING || lpObj->CloseCount != -1)
	{
		return;
	}

	if (lpObj->m_IfState.use != 0)
	{
		g_Log.Add("[MuHelperPlus][%s][%s] Run Error -> Interface State Use", lpObj->AccountID, lpObj->Name);
		return;
	}

	if (lpMsg->btResult == 0)
	{
		this->GCRunResult(aIndex, MUHELPERPLUS_RESULT_NO_AREA, lpMsg->iGroundID, 0, -1);
		g_Log.Add("[MuHelperPlus][%s][%s] Run Error -> No Area Available", lpObj->AccountID, lpObj->Name);
		return;
	}

	lpObj->m_PlayerData->m_iMuHelperPlusArea = lpMsg->iGroundID;
	lpObj->m_PlayerData->m_iMuHelperPlusState = MUHELPERPLUS_STATE_MOVEMAP;
	this->GCRunResult(aIndex, MUHELPERPLUS_RESULT_OK, lpMsg->iGroundID, 0, lpMsg->iServerCode);

	g_Log.Add("[MuHelperPlus][%s][%s] Enable MuHelperPlus [AreaID:%d] [Channel:%d]", lpObj->AccountID, lpObj->Name, lpMsg->iGroundID, lpMsg->iServerCode);
}

void CMuHelperPlus::ResetUser(LPOBJ lpObj)
{
	lpObj->m_PlayerData->m_iMuHelperPlusState = MUHELPERPLUS_STATE_NONE;
	lpObj->m_PlayerData->m_iMuHelperPlusArea = -1;
	lpObj->m_PlayerData->m_btMuHelperPlusDeaths = 0;
	lpObj->m_PlayerData->m_btMuHelperPlusMaxDeaths = 0;
	lpObj->m_PlayerData->m_bMuHelperPlusWaitParty = false;
	lpObj->m_PlayerData->m_iMuHelperPlusPartyCount = 0;
	lpObj->m_PlayerData->m_bMuHelperPlusRecruit = false;
}

void CMuHelperPlus::Stop(int aIndex, int iResult)
{
	LPOBJ lpObj = &gObj[aIndex];

	this->ClearGround(lpObj->m_PlayerData->m_iMuHelperPlusArea, true);
	this->ResetUser(lpObj);
	this->GCRunResult(aIndex, iResult, -1, 0, g_ConfigRead.server.GetGameServerCode());
}

void CMuHelperPlus::GCRunResult(int aIndex, int iResult, int iAreaID, BYTE btDeaths, int iServerCode)
{
	PMSG_ANS_MUHELPERPLUS_RUN pMsg;
	PHeadSubSetB((LPBYTE)&pMsg, 0xBF, 0x80, sizeof(pMsg));
	pMsg.iResult = iResult;
	pMsg.iServerCode = iServerCode;
	pMsg.iAreaID = iAreaID;
	pMsg.btDeaths = btDeaths;
	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
}

void CMuHelperPlus::GCMoveResult(int aIndex, BYTE btResult)
{
	PMSG_ANS_MUHELPERPLUS_RESULT pMsg;	// dump 1404578B8: 5 bytes, result at 4 (the 4-byte PMSG_DEFRESULT lost the subcode)
	PHeadSubSetB((LPBYTE)&pMsg, 0xBF, 0x81, sizeof(pMsg));
	pMsg.btResult = btResult;
	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
}

void CMuHelperPlus::GCStartHunt(int aIndex, BYTE btWaitParty, int iAreaID)
{
	PMSG_ANS_MUHELPERPLUS_START pMsg;
	PHeadSubSetB((LPBYTE)&pMsg, 0xBF, 0x82, sizeof(pMsg));
	pMsg.btResult = 1;
	pMsg.btWaitParty = btWaitParty;
	pMsg.iAreaID = iAreaID;
	pMsg.iServerCode = g_ConfigRead.server.GetGameServerCode();
	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
}

void CMuHelperPlus::CGReqInviteMember(BYTE * aRecv, int aIndex)	// dump 140456CD0
{
	if (ObjectMaxRange(aIndex) == false || gObjIsConnected(aIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->CloseType != -1 || lpObj->Connected < PLAYER_PLAYING || lpObj->Live == FALSE)
	{
		return;
	}

	if (lpObj->m_IfState.use != 0)
	{
		g_Log.Add("[MuHelperPlus][%s][%s] Invite Member Error -> Interface State Use", lpObj->AccountID, lpObj->Name);
		return;
	}

	if (this->IsPartyLeader(lpObj) == false)
	{
		g_Log.Add("[MuHelperPlus][%s][%s] Invite Member Error -> Not Party Leader", lpObj->AccountID, lpObj->Name);
		return;
	}

	if (this->IsAllowedMap(lpObj->MapNumber, lpObj->X, lpObj->Y) == false)
	{
		g_Log.Add("[MuHelperPlus][%s][%s] Invite Member Error -> Not Allowed MapNumber", lpObj->AccountID, lpObj->Name);
		return;
	}

	if (lpObj->m_PlayerData->m_iMuHelperPlusState != MUHELPERPLUS_STATE_NONE)
	{
		g_Log.Add("[MuHelperPlus][%s][%s] Invite Member Error -> MuHelperPlus State is not None", lpObj->AccountID, lpObj->Name);
		return;
	}

	PMSG_REQ_MUHELPERPLUS_INVITE * lpMsg = (PMSG_REQ_MUHELPERPLUS_INVITE *)aRecv;

	char szName[MAX_ACCOUNT_LEN + 1];
	memset(szName, 0x00, sizeof(szName));
	memcpy(szName, lpMsg->szName, MAX_ACCOUNT_LEN);

	// the invitation goes through the Party Matching of the ExDataServer (dump 1403E0270)
	// dump 140456E69..140456EB4: the name must pass the prohibited symbols (code page of the language, 140456E84) and the swear filter
	if (this->m_bEnable == false || szName[0] == 0 || SpaceSyntexCheck(szName) == FALSE ||
		g_prohibitedSymbols.Validate(szName, strlen(szName), TYPE_NAME, Lang.GetCodePage(lpObj->m_iLangID)) == false || SwearFilter.CompareText(szName) == true)
	{
		this->GCResult(aIndex, 0x83, 0);
		return;
	}

	this->GCResult(aIndex, 0x83, 1);
	GDReqMuHelperPartyInvite(aIndex, szName);
}

void CMuHelperPlus::CGReqRecruitParty(BYTE * aRecv, int aIndex)	// dump 140456F40
{
	if (this->m_bEnable == false || ObjectMaxRange(aIndex) == false || gObjIsConnected(aIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->CloseType != -1 || lpObj->Connected < PLAYER_PLAYING || lpObj->Live == FALSE)
	{
		return;
	}

	if (lpObj->m_IfState.use != 0)
	{
		g_Log.Add("[MuHelperPlus][%s][%s] Recruit Party Error -> Interface State Use", lpObj->AccountID, lpObj->Name);
		return;
	}

	if (this->IsPartyLeader(lpObj) == false)
	{
		g_Log.Add("[MuHelperPlus][%s][%s] Recruit Party Error -> Not Party Leader", lpObj->AccountID, lpObj->Name);
		return;
	}

	if (this->IsAllowedMap(lpObj->MapNumber, lpObj->X, lpObj->Y) == false)
	{
		g_Log.Add("[MuHelperPlus][%s][%s] Recruit Party Error -> Not Allowed MapNumber", lpObj->AccountID, lpObj->Name);
		return;
	}

	if (lpObj->m_PlayerData->m_iMuHelperPlusState != MUHELPERPLUS_STATE_NONE)
	{
		g_Log.Add("[MuHelperPlus][%s][%s] Recruit Party Error -> MuHelperPlus State is not None", lpObj->AccountID, lpObj->Name);
		return;
	}

	if (lpObj->m_PlayerData->m_bMuHelperPartySaved == false)
	{
		g_Log.Add("[MuHelperPlus][%s][%s] Recruit Party Error -> No Party Matching Data", lpObj->AccountID, lpObj->Name);
		return;
	}

	PMSG_REQ_MUHELPERPLUS_RECRUIT * lpMsg = (PMSG_REQ_MUHELPERPLUS_RECRUIT *)aRecv;

	this->RecruitParty(lpObj);

	lpObj->m_PlayerData->m_iMuHelperPlusPartyCount = lpMsg->btPartyCount;
	lpObj->m_PlayerData->m_iMuHelperPlusArea = -1;
	lpObj->m_PlayerData->m_bMuHelperPlusRecruit = true;
	lpObj->m_PlayerData->m_bMuHelperPlusWaitParty = false;
	lpObj->m_PlayerData->m_iMuHelperPlusState = MUHELPERPLUS_STATE_RECRUIT;

	g_Log.Add("[MuHelperPlus][%s][%s] Recruit Party Set [Count:%d]", lpObj->AccountID, lpObj->Name, lpMsg->btPartyCount);
}

void CMuHelperPlus::RecruitParty(LPOBJ lpObj)
{
	USER_DATA * lpData = lpObj->m_PlayerData;

	_PARTY_INFO_LISTDB stList;
	memset(&stList, 0x00, sizeof(stList));

	memcpy(stList.szLeaderName, lpObj->Name, MAX_ACCOUNT_LEN);
	memcpy(stList.szTitle, lpData->m_szMuHelperPartyTitle, sizeof(stList.szTitle));
	memcpy(stList.szPassword, lpData->m_szMuHelperPartyPassword, sizeof(stList.szPassword));
	stList.nMinLevel = lpData->m_wMuHelperPartyMinLevel;
	stList.nMaxLevel = lpData->m_wMuHelperPartyMaxLevel;
	stList.nLeaderLevel = lpObj->Level + lpData->MasterLevel;
	stList.btLeaderClass = GetPartyMatchingClass(lpObj);
	stList.btIsEnergyElfInParty = IsPartyMatchingEnergyElf(lpObj);
	stList.btCurPartyMemberCnt = lpObj->PartyNumber >= 0 ? gParty.GetCount(lpObj->PartyNumber) : 1;
	stList.btUsePassword = 0;
	stList.btGensType = g_GensSystem.GetGensInfluence(lpObj);
	stList.btAcceptType = lpData->m_btMuHelperPartyAcceptType;
	stList.btEnergyElfRequire = lpData->m_btMuHelperPartyEnergyElfRequire;

	GDReqRegWantedPartyMember(&stList, lpObj->m_Index);
}

void CMuHelperPlus::GCResult(int aIndex, BYTE btSubCode, BYTE btResult)
{
	PMSG_ANS_MUHELPERPLUS_RESULT pMsg;
	PHeadSubSetB((LPBYTE)&pMsg, 0xBF, btSubCode, sizeof(pMsg));
	pMsg.btResult = btResult;
	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
}

// dump 1406A1630: gate used to reach a position of a map
int CMuHelperPlus::GetPartyMoveGate(int iMapNumber, int x, int y)
{
	struct PARTY_MOVE_RECT
	{
		BYTE btMap;
		BYTE x1, y1, x2, y2;
		WORD wGate;
	};

	static const PARTY_MOVE_RECT s_Rect[] =
	{
		{ 1, 1, 137, 255, 255, 2 }, { 1, 1, 1, 255, 40, 9 }, { 1, 60, 43, 255, 133, 6 }, { 1, 1, 46, 50, 131, 10 },
		{ 2, 122, 0, 255, 122, 22 }, { 2, 0, 0, 122, 122, 72 }, { 2, 122, 122, 255, 255, 73 }, { 2, 0, 122, 122, 255, 74 },
		{ 4, 153, 1, 255, 145, 42 }, { 4, 158, 159, 255, 255, 31 }, { 4, 78, 161, 139, 251, 33 }, { 4, 78, 81, 139, 142, 35 },
		{ 4, 79, 2, 138, 61, 37 }, { 4, 1, 2, 60, 61, 39 }, { 4, 1, 80, 60, 160, 41 },
		{ 7, 1, 1, 92, 100, 49 }, { 7, 1, 100, 56, 135, 49 }, { 7, 92, 1, 255, 114, 75 }, { 7, 193, 114, 255, 255, 75 }, { 7, 1, 1, 255, 255, 76 },
		{ 8, 138, 0, 255, 165, 57 }, { 8, 1, 1, 138, 110, 57 }, { 8, 1, 110, 138, 255, 77 }, { 8, 138, 165, 255, 255, 77 },
		{ 33, 61, 1, 255, 30, 119 }, { 33, 120, 30, 255, 38, 119 }, { 33, 135, 38, 255, 57, 119 }, { 33, 155, 57, 255, 95, 119 }, { 33, 0, 0, 255, 255, 140 },
		{ 37, 0, 195, 50, 255, 138 }, { 37, 50, 205, 140, 255, 138 }, { 37, 30, 110, 140, 195, 334 }, { 37, 95, 76, 200, 110, 334 },
		{ 37, 140, 110, 160, 180, 334 }, { 37, 160, 110, 200, 130, 334 }, { 37, 1, 1, 104, 111, 132 }, { 37, 0, 0, 255, 255, 141 },
		{ 51, 0, 110, 144, 255, 267 }, { 51, 1, 1, 144, 110, 268 }, { 51, 144, 1, 255, 255, 269 },
		{ 56, 160, 100, 255, 255, 275 }, { 56, 100, 1, 255, 60, 278 }, { 56, 200, 60, 255, 100, 278 }, { 56, 1, 1, 78, 138, 281 },
		{ 56, 1, 156, 143, 255, 284 }, { 56, 1, 1, 255, 255, 273 },
		{ 91, 170, 55, 255, 255, 423 }, { 91, 142, 167, 170, 227, 423 }, { 91, 155, 82, 170, 129, 423 }, { 91, 188, 37, 255, 55, 423 },
		{ 91, 1, 1, 155, 155, 419 }, { 91, 100, 155, 135, 170, 419 }, { 91, 155, 130, 165, 155, 419 }, { 91, 155, 55, 170, 80, 419 },
		{ 91, 155, 1, 255, 35, 419 }, { 91, 155, 35, 187, 55, 419 }, { 91, 1, 1, 255, 255, 417 },
		{ 122, 114, 94, 154, 138, 567 }, { 122, 169, 3, 199, 33, 0xFFFF }, { 122, 100, 1, 160, 85, 577 }, { 122, 1, 117, 132, 255, 569 },
		{ 122, 132, 1, 255, 117, 573 }, { 122, 1, 1, 132, 117, 581 }, { 122, 132, 117, 255, 255, 585 },
		{ 123, 213, 74, 250, 139, 591 }, { 123, 67, 1, 249, 71, 593 }, { 123, 67, 70, 212, 139, 593 },
	};

	static const int s_RectDefault[][2] = { { 1, 2 }, { 2, 22 }, { 4, 42 }, { 7, 49 }, { 8, 57 }, { 33, 119 }, { 37, 138 }, { 51, 267 }, { 56, 275 }, { 91, 423 }, { 122, 567 }, { 123, 591 } };

	static const int s_MapGate[][2] =
	{
		{ 0, 17 }, { 3, 27 }, { 6, 50 }, { 10, 63 }, { 24, 88 }, { 25, 89 }, { 26, 90 }, { 27, 91 }, { 28, 92 }, { 29, 93 },
		{ 36, 116 }, { 38, 139 }, { 57, 287 }, { 63, 294 }, { 80, 335 }, { 81, 344 }, { 95, 436 }, { 100, 451 }, { 110, 488 },
		{ 112, 509 }, { 113, 522 }, { 116, 561 }, { 117, 562 }, { 118, 563 }, { 119, 564 }, { 120, 565 }, { 124, 601 }, { 125, 609 },
		{ 126, 597 }, { 127, 605 }, { 128, 617 }, { 129, 618 }, { 130, 619 }, { 131, 620 }, { 132, 631 }, { 133, 634 }, { 134, 643 },
		{ 135, 648 }, { 136, 659 }, { 137, 670 }, { 138, 675 }, { 140, 682 }, { 141, 694 }, { 142, 699 }, { 143, 704 }, { 144, 713 },
		{ 145, 718 }, { 146, 728 },
	};

	int iServerType = g_ConfigRead.server.GetServerType();

	if (iServerType == SERVER_CASTLE)
	{
		switch (iMapNumber)
		{
			case 30: return 104;
			case 34: return 118;
			case 41: return 256;
			case 42: return 257;
		}

		return -1;
	}

	if (iServerType == SERVER_MARKET)
	{
		if (iMapNumber != 79)
		{
			return -1;
		}

		return (x >= 150 && x <= 255 && y >= 1 && y <= 120) ? 503 : 333;
	}

	if (iServerType != SERVER_NORMAL)
	{
		return -1;
	}

	for (int i = 0; i < _countof(s_MapGate); i++)
	{
		if (s_MapGate[i][0] == iMapNumber)
		{
			return s_MapGate[i][1];
		}
	}

	for (int i = 0; i < _countof(s_Rect); i++)
	{
		if (s_Rect[i].btMap == iMapNumber && x >= s_Rect[i].x1 && x <= s_Rect[i].x2 && y >= s_Rect[i].y1 && y <= s_Rect[i].y2)
		{
			return s_Rect[i].wGate == 0xFFFF ? -1 : s_Rect[i].wGate;
		}
	}

	for (int i = 0; i < _countof(s_RectDefault); i++)
	{
		if (s_RectDefault[i][0] == iMapNumber)
		{
			return s_RectDefault[i][1];
		}
	}

	return -1;
}

// dump 14061ED10 / 1406A5660: outlaws and self defense can't warp (the self defense only on a map with
// MapAttribute.xml SelfDefenseActive, dump 1406A576A / 140508650)
// Local SDK integration of S22 IGC.GameServer_R_dump.exe sub_14066E5C0: self-defense consumers use the producer's QWORD monotonic clock.
bool CMuHelperPlus::CanPartyMove(LPOBJ lpObj)
{
	if (lpObj->m_PK_Level >= 5 && g_ConfigRead.pk.bPkCanUseMapMove == false)
	{
		GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID, 697), lpObj->m_Index, 1);
		return false;
	}

	if (GetTickCount64() - lpObj->MySelfDefenseTime < 60000 && g_MapAttr.IsSelfDefenseActive(lpObj->MapNumber) == true &&
		g_ConfigRead.pk.bSelfDefenseCanWarp == false)
	{
		GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID, 42), lpObj->m_Index, 1);
		return false;
	}

	return true;
}

// warp to the gate of the target: 50.000 zen to another map, or inside the map when the gate of the area changes.
// On failure btResult is the result to send and iText the message (741 can't move, 875 VIP of the map, 0 none)
bool CMuHelperPlus::MoveToGate(LPOBJ lpObj, LPOBJ lpTarget, int iGate, BYTE btFail, BYTE btNoZen, int iNoZenText, BYTE & btResult, int & iText)
{
	int iTargetMap = lpTarget->MapNumber;
	iText = 0;

	if (lpObj->MapNumber != iTargetMap)
	{
		if (g_MapAttr.IsPartyUserMove(iTargetMap) == false)	// MapAttribute.xml PartyUserMove (dump 140508280)
		{
			btResult = btFail;
			iText = 741;
			return false;
		}

		if (g_MapAttr.CheckVIP(iTargetMap) > g_VipSystem.GetVipLevel(lpObj->m_PlayerData->VipType))	// VipLevel of the map (dump 140508170) against 1404B65F0
		{
			btResult = btFail;
			iText = 875;
			return false;
		}

		if (gMoveCommand.CheckEquipmentToMove(lpObj, iTargetMap, false) == FALSE)	// wings / pets for Icarus (dump: maps 10 and 132); own text 741 below
		{
			btResult = btFail;
			iText = 741;
			return false;
		}

		if (lpObj->m_PlayerData->Money < 50000)
		{
			btResult = btNoZen;
			return false;
		}

		if (gObjMoveGate(lpObj->m_Index, iGate) == FALSE)
		{
			btResult = btFail;
			return false;
		}

		lpObj->m_PlayerData->Money -= 50000;
		GSProtocol.GCMoneySend(lpObj->m_Index, lpObj->m_PlayerData->Money);
		return true;
	}

	if (g_MapAttr.IsPartyUserMove(iTargetMap) == false)
	{
		btResult = 5;
		iText = 741;
		return false;
	}

	int iMyGate = this->GetPartyMoveGate(lpObj->MapNumber, lpObj->X, lpObj->Y);

	if (iMyGate >= 0 && iMyGate != iGate)
	{
		if (lpObj->m_PlayerData->Money < 50000)
		{
			MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID,iNoZenText));	// dump 1406A58C9 / 1406A5E2E: MsgOutput (140697750)
		}

		else if (gObjMoveGate(lpObj->m_Index, iGate) == TRUE)
		{
			lpObj->m_PlayerData->Money -= 50000;
			GSProtocol.GCMoneySend(lpObj->m_Index, lpObj->m_PlayerData->Money);
		}
	}

	return true;
}

void CMuHelperPlus::SendMoveText(int aIndex, int iText, int iMapNumber)
{
	if (iText == 875)
	{
		MsgOutput(aIndex, Lang.GetText(gObj[aIndex].m_iLangID,875), g_VipSystem.GetVipName(gObj[aIndex].m_iLangID, g_MapAttr.CheckVIP(iMapNumber)));
	}

	else if (iText != 0)
	{
		MsgOutput(aIndex, Lang.GetText(gObj[aIndex].m_iLangID,iText));
	}
}

// the party move is done: the channel move data that brought the user here is spent (dump 1406A5660 / 1406A5C00)
void CMuHelperPlus::ClearChannelMove(LPOBJ lpObj)
{
	lpObj->m_PlayerData->m_dwChannelChangeTick = GetTickCount64();
	lpObj->m_PlayerData->m_wChannelMoveArea = 0xFFFF;
	lpObj->m_PlayerData->m_btChannelMoveX = 0xFF;
	lpObj->m_PlayerData->m_btChannelMoveY = 0xFF;
}

// dump 1406A5660: move to a party member of this channel
void CMuHelperPlus::PartyMemberMove(int aIndex, char * szTargetName)
{
	if (ObjectMaxRange(aIndex) == false || gObjIsConnected(aIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	LPOBJ lpTarget = gObjFind(szTargetName);

	if (lpTarget == NULL || gObjIsConnectedEx(lpTarget->m_Index) == FALSE || lpTarget->Type != OBJ_USER)	// dump 1406A5660: 140665CD0
	{
		return;
	}

	PMSG_ANS_PARTY_MEMBER_MOVE pMsg;
	memset(&pMsg, 0x00, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xBF, 0x56, sizeof(pMsg));

	if (this->CanPartyMove(lpObj) == false)
	{
		return;
	}

	if (g_IceWindValley.IsBattleMap(lpTarget) == true)	// dump 1406A5660
	{
		MsgOutput(aIndex, Lang.GetText(gObj[aIndex].m_iLangID,741));	// dump sub_140697750
		return;
	}

	int iGate = this->GetPartyMoveGate(lpTarget->MapNumber, lpTarget->X, lpTarget->Y);

	if (iGate == -1 || lpObj->Level + lpObj->m_PlayerData->MasterLevel < gGateC.GetLevel(iGate))
	{
		pMsg.btResult = 5;
		IOCP.DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
		return;
	}

	if (gGateC.IsGate(iGate) == FALSE && lpObj->MapNumber != lpTarget->MapNumber)
	{
		pMsg.btResult = 5;
		IOCP.DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
		MsgOutput(aIndex, Lang.GetText(gObj[aIndex].m_iLangID,741));
		return;
	}

	int iText = 0;

	if (this->MoveToGate(lpObj, lpTarget, iGate, 5, 3, 742, pMsg.btResult, iText) == false)
	{
		IOCP.DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
		this->SendMoveText(aIndex, iText, lpTarget->MapNumber);
		return;
	}

	if (lpObj->m_PlayerData->m_MuBotEnable == true)
	{
		PMSG_MUBOT_SWITCH pMuBot;
		pMuBot.Status = 1;
		GSProtocol.CGReqMuBotUse(aIndex, &pMuBot);
	}

	short x = lpTarget->X;
	short y = lpTarget->Y;
	MapC[lpTarget->MapNumber].GetRandomLengthPos(x, y, 1);

	pMsg.wX = x;
	pMsg.wY = y;
	pMsg.btMapNumber = lpTarget->MapNumber;
	pMsg.btResult = 0;
	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);

	this->ClearChannelMove(lpObj);
}

// dump 1406A5C00: the leader of this channel called the party to (x, y)
void CMuHelperPlus::PartySummonMove(int aIndex, char * szLeaderName, BYTE btX, BYTE btY)
{
	if (ObjectMaxRange(aIndex) == false || gObjIsConnected(aIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	LPOBJ lpLeader = gObjFind(szLeaderName);

	if (lpLeader == NULL || gObjIsConnectedEx(lpLeader->m_Index) == FALSE || lpLeader->Type != OBJ_USER)	// dump 1406A5C00: 140665CD0
	{
		return;
	}

	PMSG_ANS_PARTY_SUMMON pMsg;
	memset(&pMsg, 0x00, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xBF, 0x54, sizeof(pMsg));

	int iGate = this->GetPartyMoveGate(lpLeader->MapNumber, lpLeader->X, lpLeader->Y);

	if (iGate == -1)
	{
		pMsg.btResult = 6;
		IOCP.DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
		MsgOutput(aIndex, Lang.GetText(gObj[aIndex].m_iLangID,739));	// dump sub_140697750
		return;
	}

	if (lpObj->m_PK_Level >= 5 && g_ConfigRead.pk.bPkCanUseMapMove == false)
	{
		GSProtocol.GCServerMsgStringSend(Lang.GetText(gObj[aIndex].m_iLangID,697), aIndex, 1);
		return;
	}

	if (g_IceWindValley.IsBattleMap(lpObj) == true)	// dump 1406A5C00
	{
		MsgOutput(aIndex, Lang.GetText(gObj[aIndex].m_iLangID,741));	// dump sub_140697750
		return;
	}

	if (gGateC.IsGate(iGate) == FALSE && lpObj->MapNumber != lpLeader->MapNumber)
	{
		pMsg.btResult = 6;
		IOCP.DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
		MsgOutput(aIndex, Lang.GetText(gObj[aIndex].m_iLangID,739));
		return;
	}

	int iText = 0;

	if (this->MoveToGate(lpObj, lpLeader, iGate, 6, 4, 740, pMsg.btResult, iText) == false)
	{
		IOCP.DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
		this->SendMoveText(aIndex, iText, lpLeader->MapNumber);
		return;
	}

	if (lpObj->m_PlayerData->m_MuBotEnable == true)
	{
		PMSG_MUBOT_SWITCH pMuBot;
		pMuBot.Status = 1;
		GSProtocol.CGReqMuBotUse(aIndex, &pMuBot);
	}

	short x = btX;
	short y = btY;
	MapC[lpObj->MapNumber].GetRandomLengthPos(x, y, 1);

	pMsg.wX = x;
	pMsg.wY = y;
	pMsg.btMapNumber = lpLeader->MapNumber;
	pMsg.btResult = 1;
	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);

	this->ClearChannelMove(lpObj);
}


void CMuHelperPlus::CGReqRun(BYTE * aRecv, int aIndex)	// dump 1404571B0
{
	if (ObjectMaxRange(aIndex) == false || gObjIsConnected(aIndex) == FALSE)
	{
		return;
	}

	PMSG_REQ_MUHELPERPLUS_RUN * lpMsg = (PMSG_REQ_MUHELPERPLUS_RUN *)aRecv;
	LPOBJ lpObj = &gObj[aIndex];

	if (this->m_bEnable == false)
	{
		this->GCRunResult(aIndex, MUHELPERPLUS_RESULT_VIP, -1, 0, g_ConfigRead.server.GetGameServerCode());
		return;
	}

	// dump 14045725D: a VIP user (1404B65B0), or any user with MinVipLevel below 0, whose VIP type (1404B65F0) reaches MinVipLevel
	if ((g_VipSystem.IsVipUser(lpObj) == false && this->m_iMinVipLevel >= 0) || g_VipSystem.GetVipLevel(lpObj->m_PlayerData->VipType) < this->m_iMinVipLevel)
	{
		this->GCRunResult(aIndex, MUHELPERPLUS_RESULT_VIP, -1, 0, g_ConfigRead.server.GetGameServerCode());
		MsgOutput(aIndex, Lang.GetText(gObj[aIndex].m_iLangID,836), g_VipSystem.GetVipName(gObj[aIndex].m_iLangID, this->m_iMinVipLevel));
		return;
	}

	if (lpObj->m_IfState.use != 0)
	{
		g_Log.Add("[MuHelperPlus][%s][%s] Run Error -> Interface State Use", lpObj->AccountID, lpObj->Name);
		return;
	}

	if (this->IsPartyLeader(lpObj) == false)
	{
		g_Log.Add("[MuHelperPlus][%s][%s] Run Error -> Not Party Leader", lpObj->AccountID, lpObj->Name);
		return;
	}

	if (this->IsAllowedMap(lpObj->MapNumber, lpObj->X, lpObj->Y) == false)
	{
		g_Log.Add("[MuHelperPlus][%s][%s] Run Error -> Not Allowed MapNumber", lpObj->AccountID, lpObj->Name);
		return;
	}

	int iState = lpObj->m_PlayerData->m_iMuHelperPlusState;

	if (lpMsg->btEnable != 0)
	{
		if (iState != MUHELPERPLUS_STATE_NONE && iState != MUHELPERPLUS_STATE_RECRUITED)
		{
			g_Log.Add("[MuHelperPlus][%s][%s] Run (Enable) Error -> MuHelperPlus State is invalid", lpObj->AccountID, lpObj->Name);
			return;
		}

		int iAreaID = this->FindFreeGround(aIndex, lpMsg->iArea, lpMsg->btType, lpMsg->btElement);

		if (iAreaID == -1)	// ground of another channel (BF:01 to the ExDataServer, answer DGAnsFindGround)
		{
			this->GDReqFindGround(aIndex, lpMsg->iArea, lpMsg->btType, lpMsg->btElement);
			return;
		}

		this->SetGround(iAreaID, aIndex, true);
		lpObj->m_PlayerData->m_iMuHelperPlusArea = iAreaID;
		lpObj->m_PlayerData->m_btMuHelperPlusDeaths = 0;
		lpObj->m_PlayerData->m_btMuHelperPlusMaxDeaths = lpMsg->btMaxDeaths;
		lpObj->m_PlayerData->m_iMuHelperPlusState = MUHELPERPLUS_STATE_MOVEMAP;

		this->GCRunResult(aIndex, MUHELPERPLUS_RESULT_OK, iAreaID, 0, g_ConfigRead.server.GetGameServerCode());
		g_Log.Add("[MuHelperPlus][%s][%s] Enable MuHelperPlus [AreaID:%d]", lpObj->AccountID, lpObj->Name, iAreaID);
	}
	else if (iState != MUHELPERPLUS_STATE_NONE)
	{
		this->ClearGround(lpObj->m_PlayerData->m_iMuHelperPlusArea, true);
		this->ResetUser(lpObj);
		this->GCRunResult(aIndex, MUHELPERPLUS_RESULT_DISABLED, -1, 0, g_ConfigRead.server.GetGameServerCode());
		g_Log.Add("[MuHelperPlus][%s][%s] Disable MuHelperPlus.", lpObj->AccountID, lpObj->Name);

		this->UserPositionSet(aIndex, lpObj->MapNumber, lpObj->X, lpObj->Y);
	}
	else
	{
		g_Log.Add("[MuHelperPlus][%s][%s] Run (Disable) Error -> MuHelperPlus State is invalid", lpObj->AccountID, lpObj->Name);
	}
}

void CMuHelperPlus::CGReqMoveHuntingMap(BYTE * aRecv, int aIndex)	// dump 1404575E0
{
	if (ObjectMaxRange(aIndex) == false || gObjIsConnected(aIndex) == FALSE)
	{
		return;
	}

	PMSG_REQ_MUHELPERPLUS_MOVEMAP * lpMsg = (PMSG_REQ_MUHELPERPLUS_MOVEMAP *)aRecv;
	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->m_IfState.use != 0)
	{
		g_Log.Add("[MuHelperPlus][%s][%s] Move To Hunting Map Error -> Interface State Use", lpObj->AccountID, lpObj->Name);
		return;
	}

	if (lpObj->m_PlayerData->m_iMuHelperPlusState != MUHELPERPLUS_STATE_MOVEMAP)
	{
		g_Log.Add("[MuHelperPlus][%s][%s] Move To Hunting Map Error -> MuHelperPlus is not MoveMap State", lpObj->AccountID, lpObj->Name);
		return;
	}

	if (lpObj->m_PlayerData->m_iMuHelperPlusArea != lpMsg->iAreaID)
	{
		g_Log.Add("[MuHelperPlus][%s][%s] Move To Hunting Map Error -> Area ID Mismatch", lpObj->AccountID, lpObj->Name);
		return;
	}

	if (lpObj->m_PlayerData->Money < this->m_iReqMoney)
	{
		this->GCMoveResult(aIndex, 6);
		MsgOutput(aIndex, Lang.GetText(gObj[aIndex].m_iLangID,838), this->m_iReqMoney);
		return;
	}

	// the dump charges before validating the ground of the other channel
	lpObj->m_PlayerData->Money -= this->m_iReqMoney;
	GSProtocol.GCMoneySend(aIndex, lpObj->m_PlayerData->Money);

	MUHELPERPLUS_AREA_INFO * lpInfo = this->GetAreaInfo(lpMsg->iAreaID);

	if (lpMsg->iServerCode == g_ConfigRead.server.GetGameServerCode())
	{
		if (lpObj->PartyNumber >= 0 && gParty.GetMuHelperAssistCount(lpObj->PartyNumber) >= 1)	// dump 1405A9930
		{
			lpObj->m_PlayerData->m_bMuHelperPlusWaitParty = true;
		}

		lpObj->m_PlayerData->m_btMuHelperPlusMaxDeaths = lpMsg->btMaxDeaths;
		lpObj->m_PlayerData->m_iMuHelperPlusState = MUHELPERPLUS_STATE_RUNNING;

		if (lpInfo != NULL)	// dump 140458620
		{
			gObjMoveGate(aIndex, lpInfo->wHuntZoneGate);
		}

		this->GCStartHunt(aIndex, lpObj->m_PlayerData->m_bMuHelperPlusWaitParty, lpMsg->iAreaID);
	}

	else
	{
		if (lpInfo == NULL)
		{
			g_Log.Add("[MuHelperPlus][%s][%s] Move To Hunting Map (Channel Change) Error -> Area ID Invalid", lpObj->AccountID, lpObj->Name);
			return;
		}

		// channel change to the ChannelChange point of the ground; the new channel starts the run with the ground
		// (iChannelMoveData) and the death limit (btChannelMoveY) after the MuHelper data load, RunAfterChannelMove
		GJReqMapSvrMove(aIndex, lpMsg->iServerCode, lpInfo->wMapNumber, lpInfo->btChannelChangeX, lpInfo->btChannelChangeY, 1, 0xFFFF, 0xFF, lpMsg->btMaxDeaths, lpMsg->iAreaID);
	}

	this->GCMoveResult(aIndex, 1);
}

void CMuHelperPlus::CGReqMoveArea(int aIndex)
{
	if (ObjectMaxRange(aIndex) == false || gObjIsConnected(aIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->m_IfState.use != 0)
	{
		g_Log.Add("[MuHelperPlus][%s][%s] Move To Area Error -> Interface State Use", lpObj->AccountID, lpObj->Name);
		return;
	}

	if (lpObj->m_PlayerData->m_iMuHelperPlusState != MUHELPERPLUS_STATE_RUNNING)
	{
		g_Log.Add("[MuHelperPlus][%s][%s] Move To Area Error -> MuHelperPlus is not Running", lpObj->AccountID, lpObj->Name);
		return;
	}

	PMSG_ANS_MUHELPERPLUS_RESULT pMsg;	// dump 1404579E5: 5 bytes, result at 4
	PHeadSubSetB((LPBYTE)&pMsg, 0xBF, 0x88, sizeof(pMsg));
	pMsg.btResult = 0;
	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);

	g_Log.Add("[MuHelperPlus][%s][%s] Move To Area [Map:%d][AreaID:%d]", lpObj->AccountID, lpObj->Name, lpObj->MapNumber, lpObj->m_PlayerData->m_iMuHelperPlusArea);
}

void CMuHelperPlus::UserPositionSet(int aIndex, int iMapNumber, int x, int y)
{
	if (ObjectMaxRange(aIndex) == false || gObj[aIndex].Type != OBJ_USER || gObj[aIndex].Connected < PLAYER_PLAYING)
	{
		return;
	}

	for (std::map<int, MUHELPERPLUS_AREA_INFO>::iterator it = this->m_mapAreaInfo.begin(); it != this->m_mapAreaInfo.end(); it++)
	{
		MUHELPERPLUS_AREA_INFO & Info = it->second;

		if (Info.wMapNumber == iMapNumber && x >= Info.btStartX && x <= Info.btEndX && y >= Info.btStartY && y <= Info.btEndY)
		{
			this->SetGround(it->first, aIndex, false);
		}
	}
}

bool CMuHelperPlus::UserRegen(LPOBJ lpObj)
{
	if (lpObj->Type != OBJ_USER || lpObj->m_PlayerData->m_iMuHelperPlusState != MUHELPERPLUS_STATE_RUNNING)
	{
		return false;
	}

	lpObj->m_PlayerData->m_btMuHelperPlusDeaths++;

	if (lpObj->m_PlayerData->m_btMuHelperPlusDeaths < lpObj->m_PlayerData->m_btMuHelperPlusMaxDeaths)
	{
		lpObj->m_PlayerData->m_iMuHelperPlusState = MUHELPERPLUS_STATE_MOVEMAP;
		this->GCRunResult(lpObj->m_Index, MUHELPERPLUS_RESULT_OK, lpObj->m_PlayerData->m_iMuHelperPlusArea, lpObj->m_PlayerData->m_btMuHelperPlusDeaths, g_ConfigRead.server.GetGameServerCode());
		return false;
	}

	MUHELPERPLUS_AREA_INFO * lpInfo = this->GetAreaInfo(lpObj->m_PlayerData->m_iMuHelperPlusArea);
	int iSafeGate = lpInfo != NULL ? lpInfo->wSafeZoneGate : -1;

	this->Stop(lpObj->m_Index, MUHELPERPLUS_RESULT_DEATH_LIMIT);

	if (this->m_bUseSafeZoneGate == false || iSafeGate < 0)
	{
		return false;
	}

	short x, y, level;
	BYTE map = lpObj->MapNumber, dir;

	if (gGateC.GetGate(iSafeGate, x, y, map, dir, level) < 0)
	{
		return false;
	}

	lpObj->MapNumber = map;
	lpObj->X = x;
	lpObj->Y = y;
	return true;
}

// S22 IGC.GameServer_R_dump.exe sub_140458060 (TimerProcQueue timer 1000, every second, SERVER_NORMAL only): one pass over the
// logged users; the recruit is done when the party has the wanted size, then the members gathered around the leader at the
// hunting ground start the run
void CMuHelperPlus::Run()
{
	for (int n = g_ConfigRead.server.GetObjectStartUserIndex(); n < g_ConfigRead.server.GetObjectMax(); n++)
	{
		LPOBJ lpObj = &gObj[n];

		if (lpObj->Connected < PLAYER_LOGGED || lpObj->Type != OBJ_USER)
		{
			continue;
		}

		if (lpObj->m_PlayerData->m_iMuHelperPlusState == MUHELPERPLUS_STATE_RECRUIT && lpObj->m_PlayerData->m_bMuHelperPlusRecruit == true)
		{
			if (lpObj->PartyNumber < 0 || (gParty.Isleader(lpObj->PartyNumber, n, lpObj->DBNumber) != FALSE &&
				lpObj->m_PlayerData->m_iMuHelperPlusPartyCount <= gParty.GetCount(lpObj->PartyNumber)))
			{
				lpObj->m_PlayerData->m_iMuHelperPlusState = MUHELPERPLUS_STATE_RECRUITED;
				this->GCResult(n, 0x84, 1);
			}
		}

		// dump 140458175: the members within 10 tiles (the leader counts) reach the party size wanted by the recruit
		if (lpObj->m_PlayerData->m_iMuHelperPlusState != MUHELPERPLUS_STATE_RUNNING || lpObj->m_PlayerData->m_bMuHelperPlusWaitParty == false)
		{
			continue;
		}

		int iNear = 0;

		if (lpObj->PartyNumber >= 0)
		{
			for (int i = 0; i < MAX_USER_IN_PARTY; i++)
			{
				int iMember = gParty.m_PartyS[lpObj->PartyNumber].Number[i];

				if (iMember < 0)
				{
					continue;
				}

				if (gObj[iMember].Connected == PLAYER_PLAYING && gObj[iMember].MapNumber == lpObj->MapNumber && gObjCalDistance(lpObj, &gObj[iMember]) <= 10)
				{
					iNear++;
				}
			}
		}

		if (iNear >= lpObj->m_PlayerData->m_iMuHelperPlusPartyCount)
		{
			lpObj->m_PlayerData->m_bMuHelperPlusWaitParty = false;
			this->GCStartHunt(n, 0, lpObj->m_PlayerData->m_iMuHelperPlusArea);
		}
	}
}

// S22 IGC.GameServer_R_dump.exe sub_140458B90 (TimerProcQueue timer 1011, every 10 s, SERVER_NORMAL only): a held ground is
// freed when its user is not connected / out of range, leaving (CloseCount), not playing or dead; a ground held by a user
// standing there (state 0) also when the user left its area. A MuHelper Plus ground (state 1) is freed by Stop
// (dump 140457C80); here only with the user's MuHelper Plus state -1
void CMuHelperPlus::CheckGround()
{
	for (std::map<int, MUHELPERPLUS_GROUND>::iterator it = this->m_mapGround.begin(); it != this->m_mapGround.end(); it++)
	{
		MUHELPERPLUS_GROUND & Ground = it->second;

		if (Ground.iState == -1)
		{
			continue;
		}

		int aIndex = Ground.iIndex;

		// guard: the dump reads the object fields before the range check (an index out of range only reads past gObj)
		if (gObjIsConnected(aIndex) == FALSE || ObjectMaxRange(aIndex) == false)
		{
			this->ClearGround(it->first, false);
			continue;
		}

		LPOBJ lpObj = &gObj[aIndex];
		MUHELPERPLUS_AREA_INFO * lpInfo = this->GetAreaInfo(it->first);
		bool bClear = lpObj->CloseCount != -1 || lpObj->Connected < PLAYER_PLAYING || lpObj->Live == 0 || lpInfo == NULL;	// dump 140458C11..140458C73

		if (Ground.iState == 0)	// dump 140458C7B
		{
			if (bClear == false)
			{
				bClear = lpObj->MapNumber != lpInfo->wMapNumber || lpObj->X < lpInfo->btStartX || lpObj->X > lpInfo->btEndX ||
					lpObj->Y < lpInfo->btStartY || lpObj->Y > lpInfo->btEndY;
			}
		}
		else if (Ground.iState == 1 && lpObj->m_PlayerData->m_iMuHelperPlusState == -1)	// dump 140458CCA
		{
			bClear = true;
		}

		if (bClear == true)
		{
			this->ClearGround(it->first, false);	// dump 140458CEA
		}
	}
}

// dump 1404586C0: called after the MuHelper data load when the character came from another channel with a
// MuHelper Plus run (PD+75292 hunting ground, PD+75291 max deaths, filled by JGAnsMapSvrAuth). The port keeps
// those two in USER_DATA::m_iChannelMoveData / m_btChannelMoveY.
void CMuHelperPlus::RunAfterChannelMove(int aIndex, int iAreaID, BYTE btMaxDeaths)
{
	if (ObjectMaxRange(aIndex) == false || gObjIsConnected(aIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	// dump 140458708..140458720: not leaving (CloseCount -1), playing and alive
	if (lpObj->Type != OBJ_USER || lpObj->Connected < PLAYER_PLAYING || lpObj->CloseCount != -1 || lpObj->Live == 0)
	{
		return;
	}

	if (lpObj->m_IfState.use != 0)
	{
		g_Log.Add("[MuHelperPlus][%s][%s] Channel Change Run Error -> Interface State Use", lpObj->AccountID, lpObj->Name);
		return;
	}

	if (lpObj->PartyNumber >= 0 && gParty.GetMuHelperAssistCount(lpObj->PartyNumber) >= 1)	// dump 1405A9930
	{
		lpObj->m_PlayerData->m_bMuHelperPlusWaitParty = true;
	}

	this->SetGround(iAreaID, aIndex, true);
	lpObj->m_PlayerData->m_iMuHelperPlusArea = iAreaID;
	lpObj->m_PlayerData->m_btMuHelperPlusDeaths = 0;
	lpObj->m_PlayerData->m_btMuHelperPlusMaxDeaths = btMaxDeaths;
	lpObj->m_PlayerData->m_iMuHelperPlusState = MUHELPERPLUS_STATE_RUNNING;
	this->GCStartHunt(aIndex, lpObj->m_PlayerData->m_bMuHelperPlusWaitParty, iAreaID);

	lpObj->m_PlayerData->m_iChannelMoveData = -1;
	lpObj->m_PlayerData->m_btChannelMoveY = 0xFF;
}
