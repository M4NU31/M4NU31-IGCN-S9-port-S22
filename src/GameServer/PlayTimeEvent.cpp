//////////////////////////////////////////////////////////////////////
// PlayTimeEvent.cpp
#include "stdafx.h"
#include "PlayTimeEvent.h"
#include "user.h"
#include "TLog.h"
#include "configread.h"
#include "BagManager.h"
#include "AnniversaryEvent.h"
#include "DSProtocol.h"
#include "GameMain.h"
#include "giocp.h"
#include "winutil.h"

CPlayTimeEvent g_PlayTimeEvent;

#pragma pack (1)
struct PMSG_PLAYTIME_STATE	// C1 79:03, 16 bytes
{
	PBMSG_HEAD2 h;
	int iTimeLeft;	// 4: to the next round, 0 a reward waits, -1 no more rounds
	int iLevelReached;	// 8
	WORD wMinLevel;	// 12
	BYTE btReserved[2];	// 14
};

struct PMSG_PLAYTIME_REWARD_STATE	// C1 79:05, 6 bytes
{
	PBMSG_HEAD2 h;
	BYTE btCanClaim;	// 4
	BYTE btAllDone;	// 5
};

struct PMSG_PLAYTIME_INFO	// C1 79:04, 12 bytes
{
	PBMSG_HEAD2 h;
	BYTE btReceived;	// 4: received round
	BYTE btMaxRound;	// 5
	BYTE btReserved[2];	// 6
	int iPlayTime;	// 8
};
#pragma pack ()

CPlayTimeEvent::CPlayTimeEvent()
{
	this->m_bEnable = false;
	this->m_wMinLevel = 0;
	this->m_btMaxRound = 0;
}

CPlayTimeEvent::~CPlayTimeEvent()
{
}

// dump 14046EC30
void CPlayTimeEvent::Load(LPSTR szFile)
{
	this->m_bEnable = false;
	this->m_btMaxRound = 0;
	this->m_mapRound.clear();

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("[PlayTimeEvent] Error loading %s file [%s]", szFile, res.description());
		return;
	}

	pugi::xml_node main = file.child("PlayTime");
	this->m_bEnable = main.attribute("Enable").as_bool(false);
	this->m_wMinLevel = main.attribute("MinLevel").as_int(0);

	for (pugi::xml_node round = main.child("RoundSettings").child("Round"); round; round = round.next_sibling())
	{
		PLAYTIME_ROUND Round;
		Round.iNumber = round.attribute("Number").as_int(0);

		if (Round.iNumber != this->m_btMaxRound + 1)
		{
			this->m_bEnable = false;
			g_Log.MsgBox("[PlayTimeEvent] Error -> Invalid Round Order [%d - %d]", this->m_btMaxRound, Round.iNumber);
			return;
		}

		Round.iTime = round.attribute("Time").as_int(0);
		Round.iItemBagID = round.attribute("ItemBagID").as_int(0);
		this->m_mapRound[Round.iNumber] = Round;
		this->m_btMaxRound = Round.iNumber;
	}
}

bool CPlayTimeEvent::IsActive()
{
	return this->m_bEnable == true && g_ConfigRead.server.GetServerType() != SERVER_BATTLECORE;
}

PLAYTIME_ROUND * CPlayTimeEvent::GetRound(int iNumber)
{
	std::map<int, PLAYTIME_ROUND>::iterator it = this->m_mapRound.find(iNumber);
	return (it != this->m_mapRound.end()) ? &it->second : NULL;
}

void CPlayTimeEvent::GDReqLoad(LPOBJ lpObj)
{
	if (this->IsActive() == false || lpObj->Type != OBJ_USER || lpObj->m_PlayerData->m_bPlayTimeLoaded == true)
	{
		return;
	}

	SDHP_PLAYTIME_INFO pMsg;
	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0x79, 0x01, 20);
	pMsg.aIndex = lpObj->m_Index;
	memcpy(pMsg.AccountID, lpObj->AccountID, MAX_ACCOUNT_LEN);

	wsDataCli.DataSend((char *)&pMsg, 20);
}

void CPlayTimeEvent::DGAnsLoad(SDHP_PLAYTIME_INFO * lpMsg)
{
	if (ObjectMaxRange(lpMsg->aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[lpMsg->aIndex];

	if (strncmp(lpObj->AccountID, lpMsg->AccountID, MAX_ACCOUNT_LEN) != 0)
	{
		g_Log.Add("[PlayTimeEvent][DGResLoadPlayTimeEventInfo] AccountID is MisMatch");
		return;
	}

	if (lpObj->Connected < PLAYER_LOGGED || lpObj->Type != OBJ_USER)
	{
		return;
	}

	lpObj->m_PlayerData->m_dwPlayTimeTick = GetTickCount();
	lpObj->m_PlayerData->m_btPlayTimeComplete = lpMsg->btCompleteRound;
	lpObj->m_PlayerData->m_btPlayTimeReceived = lpMsg->btReceivedRound;
	lpObj->m_PlayerData->m_iPlayTime = lpMsg->iPlayTime;
	lpObj->m_PlayerData->m_bPlayTimeLoaded = true;

	g_Log.Add("[PlayTimeEvent] PlayTime Load %s, Time : %d, Complete: %d, Recv: %d", lpObj->AccountID,
		lpObj->m_PlayerData->m_iPlayTime, lpObj->m_PlayerData->m_btPlayTimeComplete, lpObj->m_PlayerData->m_btPlayTimeReceived);

	this->GCSendState(lpObj);
	this->GCSendRewardState(lpObj);
}

void CPlayTimeEvent::GDReqSave(LPOBJ lpObj)
{
	if (this->IsActive() == false || lpObj->Type != OBJ_USER)
	{
		return;
	}

	if (lpObj->m_PlayerData->m_bPlayTimeLoaded == false)
	{
		g_Log.Add("[PlayTimeEvent] PlayTime SAVE Error. Info not recv %s", lpObj->AccountID);
		return;
	}

	SDHP_PLAYTIME_INFO pMsg;
	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0x79, 0x02, sizeof(pMsg));
	pMsg.aIndex = lpObj->m_Index;
	memcpy(pMsg.AccountID, lpObj->AccountID, MAX_ACCOUNT_LEN);
	pMsg.btCompleteRound = lpObj->m_PlayerData->m_btPlayTimeComplete;
	pMsg.btReceivedRound = lpObj->m_PlayerData->m_btPlayTimeReceived;
	pMsg.iPlayTime = lpObj->m_PlayerData->m_iPlayTime;

	wsDataCli.DataSend((char *)&pMsg, sizeof(pMsg));
}

void CPlayTimeEvent::Process(LPOBJ lpObj)
{
	if (this->IsActive() == false || lpObj->Type != OBJ_USER || lpObj->Connected != PLAYER_PLAYING || lpObj->m_bOff == true)
	{
		return;
	}

	USER_DATA * lpData = lpObj->m_PlayerData;

	if (lpData->m_bPlayTimeLoaded == false || lpObj->Level + (g_ConfigRead.calc.NotAddMasterLevelToLevel == true ? 0 : lpData->MasterLevel) < this->m_wMinLevel)	// dump 14046F2DE
	{
		return;
	}

	// the time stops while a reached round is not claimed or after the last round
	if (lpData->m_btPlayTimeComplete != lpData->m_btPlayTimeReceived || lpData->m_btPlayTimeComplete == this->m_btMaxRound)
	{
		return;
	}

	int iSeconds = (GetTickCount() - lpData->m_dwPlayTimeTick) / 1000;

	if (iSeconds >= 1)
	{
		lpData->m_dwPlayTimeTick += 1000 * iSeconds;
		lpData->m_iPlayTime += iSeconds;
	}

	if (GetTickCount() - lpData->m_dwPlayTimeSaveTick >= 60000)
	{
		lpData->m_dwPlayTimeSaveTick = GetTickCount();

		if (lpData->m_iPlayTime / 3600 > 0)
		{
			g_AnniversaryEvent.AddProgress(lpObj->m_Index, -1, ANNIVERSARY_OBJ_PLAY_TIME, lpData->m_iPlayTime / 3600);
		}

		PLAYTIME_ROUND * lpRound = this->GetRound(lpData->m_btPlayTimeComplete + 1);

		if (lpRound != NULL && lpData->m_iPlayTime >= lpRound->iTime)
		{
			lpData->m_btPlayTimeComplete = lpRound->iNumber;
		}

		this->GCSendState(lpObj);
		this->GCSendRewardState(lpObj);
		this->GDReqSave(lpObj);
	}
}

// 79:03
void CPlayTimeEvent::GCSendState(LPOBJ lpObj)
{
	if (this->IsActive() == false || lpObj->Type != OBJ_USER)
	{
		return;
	}

	PMSG_PLAYTIME_STATE pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0x79, 0x03, sizeof(pMsg));

	USER_DATA * lpData = lpObj->m_PlayerData;
	int iTimeLeft = 0;

	if (lpObj->Level + (g_ConfigRead.calc.NotAddMasterLevelToLevel == true ? 0 : lpData->MasterLevel) >= this->m_wMinLevel)	// dump 14046F510
	{
		pMsg.iLevelReached = 1;

		if (lpData->m_btPlayTimeComplete == lpData->m_btPlayTimeReceived)
		{
			PLAYTIME_ROUND * lpRound = (lpData->m_btPlayTimeReceived == this->m_btMaxRound) ? NULL : this->GetRound(lpData->m_btPlayTimeComplete + 1);
			iTimeLeft = (lpRound != NULL) ? lpRound->iTime - lpData->m_iPlayTime : -1;
		}
	}
	else
	{
		pMsg.wMinLevel = this->m_wMinLevel;
	}

	pMsg.iTimeLeft = iTimeLeft;
	IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, sizeof(pMsg));
}

// 79:05
void CPlayTimeEvent::GCSendRewardState(LPOBJ lpObj)
{
	if (this->IsActive() == false || lpObj->Type != OBJ_USER)
	{
		return;
	}

	PMSG_PLAYTIME_REWARD_STATE pMsg;

	PHeadSubSetB((LPBYTE)&pMsg, 0x79, 0x05, sizeof(pMsg));
	pMsg.btCanClaim = 0;
	pMsg.btAllDone = 0;

	if (lpObj->m_PlayerData->m_btPlayTimeComplete != lpObj->m_PlayerData->m_btPlayTimeReceived)
	{
		if (lpObj->m_PlayerData->m_btPlayTimeComplete != this->m_btMaxRound)
		{
			pMsg.btCanClaim = 1;
		}
		else
		{
			pMsg.btAllDone = 1;
		}
	}

	IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, sizeof(pMsg));
}

// 79:04 -> 79:04
void CPlayTimeEvent::CGReqInfo(int aIndex)
{
	if (ObjectMaxRange(aIndex) == false || this->IsActive() == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER || lpObj->m_PlayerData->m_bPlayTimeLoaded == false)
	{
		return;
	}

	PMSG_PLAYTIME_INFO pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0x79, 0x04, sizeof(pMsg));
	pMsg.btReceived = lpObj->m_PlayerData->m_btPlayTimeReceived;
	pMsg.btMaxRound = this->m_btMaxRound;
	pMsg.iPlayTime = lpObj->m_PlayerData->m_iPlayTime;

	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// 79:06 -> 79:06 [4] 0 ok, 3 nothing to claim, 4 all claimed, 5 no 4x4 space
void CPlayTimeEvent::CGReqReward(int aIndex)
{
	if (ObjectMaxRange(aIndex) == false || this->IsActive() == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	USER_DATA * lpData = lpObj->m_PlayerData;

	if (lpObj->Type != OBJ_USER || lpData->m_bPlayTimeLoaded == false)
	{
		return;
	}

	PLAYTIME_ROUND * lpRound = this->GetRound(lpData->m_btPlayTimeComplete);

	if (lpRound == NULL)
	{
		return;
	}

	PMSG_RESULT pMsg;

	PHeadSubSetB((LPBYTE)&pMsg, 0x79, 0x06, sizeof(pMsg));

	if (lpData->m_btPlayTimeComplete == lpData->m_btPlayTimeReceived)
	{
		pMsg.result = 3;
	}
	else if (lpData->m_btPlayTimeReceived == this->m_btMaxRound)
	{
		pMsg.result = 4;
	}
	else if (CheckInventoryEmptySpace(lpObj, 4, 4) == FALSE)
	{
		pMsg.result = 5;
	}
	else
	{
		pMsg.result = 0;
		g_BagManager.SearchAndUseBag(aIndex, BAG_EVENT, lpRound->iItemBagID, aIndex);
		lpData->m_dwPlayTimeTick = GetTickCount();
		lpData->m_dwPlayTimeSaveTick = GetTickCount();
		lpData->m_btPlayTimeReceived = lpData->m_btPlayTimeComplete;
	}

	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
	this->GCSendState(lpObj);
	this->GCSendRewardState(lpObj);
	this->GDReqSave(lpObj);
}
