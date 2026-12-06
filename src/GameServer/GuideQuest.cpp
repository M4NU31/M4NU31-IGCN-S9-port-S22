//////////////////////////////////////////////////////////////////////
// GuideQuest.cpp
#include "stdafx.h"
#include "GuideQuest.h"
#include "user.h"
#include "protocol.h"
#include "DSProtocol.h"
#include "TLog.h"
#include "configread.h"
#include "GameMain.h"
#include "winutil.h"
#include "PartyClass.h"
#include "QuestInfo.h"
#include "Lang.h"
#include "MasterLevelSkillTreeSystem.h"
#include "PentagramSystem.h"

CGuideQuest g_GuideQuest;

static const char * s_szGuideQuestClass[GUIDEQUEST_CLASS_COUNT] = { "DW", "DK", "ELF", "MG", "DL", "SU", "RF", "GL", "RW", "SLA", "GC", "LW", "LM", "IK", "AC", "CR" };

#pragma pack (1)
struct SDHP_REQ_GUIDEQUEST_LOAD	// C1 F6:10, 12 bytes
{
	PBMSG_HEAD2 h;
	int aIndex;	// 4
	int iDBNumber;	// 8
};

struct SDHP_REQ_GUIDEQUEST_SAVE	// C2 F6:11, SDHP_GUIDEQUEST_ENTRY entries follow (only the changed ones)
{
	PWMSG_HEAD2 h;
	BYTE btReserved[3];	// 5
	int iDBNumber;	// 8
	int iCount;	// 12
};

struct PMSG_GUIDEQUEST_STATE	// C1 F6:50, 8 bytes
{
	PBMSG_HEAD2 h;
	WORD wIndex;	// 4: current quest
	BYTE btCount;	// 6
	BYTE btState;	// 7: 1 when there is none
};

struct PMSG_GUIDEQUEST_RESULT	// C1 F6:51, 8 bytes
{
	PBMSG_HEAD2 h;
	WORD wIndex;	// 4
	BYTE btResult;	// 6
	BYTE btReserved;	// 7
};

struct PMSG_REQ_GUIDEQUEST	// C1 F6:xx: complete, give up, move, reach target
{
	PBMSG_HEAD2 h;
	WORD wIndex;	// 4
};
#pragma pack ()

static_assert(sizeof(SDHP_REQ_GUIDEQUEST_SAVE) == 16, "SDHP_REQ_GUIDEQUEST_SAVE");

CGuideQuest::CGuideQuest()
{
	this->m_bAllowGiveUp = true;
}

CGuideQuest::~CGuideQuest()
{
}

void CGuideQuest::Load(LPSTR szFile)
{
	this->m_mapInfo.clear();

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("[GuideQuest] File load error %s (%s)", szFile, res.description());
		return;
	}

	pugi::xml_node main = file.child("GuideQuest");

	this->m_bAllowGiveUp = main.attribute("AllowGiveUp").as_bool(true);

	for (pugi::xml_node quest = main.child("QuestInfo"); quest; quest = quest.next_sibling())
	{
		pugi::xml_node job = quest.child("Job");
		pugi::xml_node reward = quest.child("Reward");
		GUIDEQUEST_INFO Info;
		char szAttr[32];

		Info.wIndex = quest.attribute("Index").as_int(0);
		Info.szName = quest.attribute("Name").as_string("");
		Info.btChapter = job.attribute("Chapter").as_int(0);

		for (int i = 0; i < GUIDEQUEST_CLASS_COUNT; i++)
		{
			Info.btClass[i] = job.attribute(s_szGuideQuestClass[i]).as_int(0);
		}

		Info.btQuestKind = reward.attribute("QuestKind").as_int(0);
		Info.sQuestType = reward.attribute("QuestType").as_int(-1);
		Info.sQuestSubType = reward.attribute("QuestSubType").as_int(-1);
		Info.sTargetCount = reward.attribute("TargetCount").as_int(0);
		Info.sGateNumber = reward.attribute("GateNumber").as_int(-1);
		Info.sMapNumber = reward.attribute("MapNumber").as_int(-1);
		Info.btX = reward.attribute("CoordinateX").as_int(0);
		Info.btY = reward.attribute("CoordinateY").as_int(0);
		Info.iRewardExp = reward.attribute("RewardExp").as_int(0);
		Info.iRewardZen = reward.attribute("RewardZen").as_int(0);

		for (int i = 0; i < GUIDEQUEST_REWARD_ITEM; i++)
		{
			sprintf_s(szAttr, sizeof(szAttr), "RewardItemCat%d", i + 1);
			int iCat = reward.attribute(szAttr).as_int(-1);
			sprintf_s(szAttr, sizeof(szAttr), "RewardItemIndex%d", i + 1);
			int iIndex = reward.attribute(szAttr).as_int(-1);
			sprintf_s(szAttr, sizeof(szAttr), "RewardItemLevel%d", i + 1);
			Info.btRewardItemLevel[i] = reward.attribute(szAttr).as_int(0);
			sprintf_s(szAttr, sizeof(szAttr), "RewardItemCount%d", i + 1);
			Info.sRewardItemCount[i] = reward.attribute(szAttr).as_int(-1);
			Info.iRewardItem[i] = (iCat < 0 || iIndex < 0) ? -1 : ITEMGET(iCat, iIndex);
		}

		this->m_mapInfo[Info.wIndex] = Info;
	}

	g_Log.Add("[GuideQuest] Load File OK [QuestCount:%d]", this->m_mapInfo.size());
}

GUIDEQUEST_INFO * CGuideQuest::GetInfo(WORD wIndex)
{
	std::map<WORD, GUIDEQUEST_INFO>::iterator it = this->m_mapInfo.find(wIndex);
	return it == this->m_mapInfo.end() ? NULL : &it->second;
}

GUIDEQUEST_USER * CGuideQuest::GetCurrent(LPOBJ lpObj)
{
	std::map<WORD, GUIDEQUEST_USER>::iterator it = lpObj->m_PlayerData->m_mapGuideQuest.find(lpObj->m_PlayerData->m_wGuideQuestCurrent);
	return it == lpObj->m_PlayerData->m_mapGuideQuest.end() ? NULL : &it->second;
}

bool CGuideQuest::IsPlaying(int aIndex)
{
	return ObjectMaxRange(aIndex) == true && gObj[aIndex].Type == OBJ_USER && gObj[aIndex].Connected == PLAYER_PLAYING && gObj[aIndex].m_PlayerData->m_bGuideQuestLoaded == true;
}

bool CGuideQuest::IsClassAllowed(LPOBJ lpObj, GUIDEQUEST_INFO * lpInfo)
{
	if (lpObj->Class < 0 || lpObj->Class >= GUIDEQUEST_CLASS_COUNT)
	{
		return false;
	}

	BYTE btFlag = lpInfo->btClass[lpObj->Class];

	if (btFlag == 0)
	{
		return false;
	}

	return btFlag == 1 || lpObj->m_PlayerData->ChangeUP >= btFlag - 1;	// 2..5: after the 1st..4th class change
}

void CGuideQuest::SetQuest(LPOBJ lpObj, WORD wIndex)
{
	GUIDEQUEST_USER Quest;

	Quest.wIndex = wIndex;
	Quest.iCount = 0;
	Quest.btState = GUIDEQUEST_STATE_ACTIVE;
	Quest.i64Date = 0;
	Quest.bChanged = true;

	lpObj->m_PlayerData->m_wGuideQuestCurrent = wIndex;
	lpObj->m_PlayerData->m_mapGuideQuest[wIndex] = Quest;

	GUIDEQUEST_INFO * lpInfo = this->GetInfo(wIndex);

	if (lpInfo != NULL)	// objectives already met when the quest starts
	{
		if (lpInfo->btQuestKind == GUIDEQUEST_KIND_LEVEL)
		{
			this->LevelUp(lpObj->m_Index);
		}
		else if (lpInfo->btQuestKind == GUIDEQUEST_KIND_CLASSIC_QUEST)
		{
			this->ClassicQuestChange(lpObj->m_Index);
		}
	}
}

// the next quest of the class after the current one, when the current one is finished or missing
void CGuideQuest::StartNext(LPOBJ lpObj)
{
	GUIDEQUEST_USER * lpQuest = this->GetCurrent(lpObj);

	if (lpQuest != NULL && lpQuest->btState != GUIDEQUEST_STATE_FINISHED)
	{
		return;
	}

	for (std::map<WORD, GUIDEQUEST_INFO>::iterator it = this->m_mapInfo.begin(); it != this->m_mapInfo.end(); it++)
	{
		if (it->first > lpObj->m_PlayerData->m_wGuideQuestCurrent && this->IsClassAllowed(lpObj, &it->second) == true)
		{
			this->SetQuest(lpObj, it->first);
			return;
		}
	}
}

// C1 F6:50
void CGuideQuest::GCState(int aIndex)
{
	LPOBJ lpObj = &gObj[aIndex];
	GUIDEQUEST_USER * lpQuest = this->GetCurrent(lpObj);
	PMSG_GUIDEQUEST_STATE pMsg;

	PHeadSubSetB((LPBYTE)&pMsg, 0xF6, 0x50, sizeof(pMsg));
	pMsg.wIndex = lpObj->m_PlayerData->m_wGuideQuestCurrent;
	pMsg.btCount = lpQuest != NULL ? (BYTE)lpQuest->iCount : 0;
	pMsg.btState = lpQuest != NULL ? lpQuest->btState : 1;
	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

void CGuideQuest::GCResult(int aIndex, WORD wIndex, BYTE btResult)
{
	PMSG_GUIDEQUEST_RESULT pMsg;

	PHeadSubSetB((LPBYTE)&pMsg, 0xF6, 0x51, sizeof(pMsg));
	pMsg.wIndex = wIndex;
	pMsg.btResult = btResult;
	pMsg.btReserved = 0;
	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

void CGuideQuest::GDReqLoad(int aIndex)
{
	if (g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE || ObjectMaxRange(aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER || lpObj->m_PlayerData->m_bGuideQuestLoaded == true)
	{
		return;
	}

	SDHP_REQ_GUIDEQUEST_LOAD pMsg;

	PHeadSubSetB((LPBYTE)&pMsg, 0xF6, 0x10, sizeof(pMsg));
	pMsg.aIndex = aIndex;
	pMsg.iDBNumber = lpObj->m_PlayerData->m_iCharacterDbNumber;	// S22: the procedures key on the character id, not the account (DBNumber)
	wsDataCli.DataSend((char *)&pMsg, sizeof(pMsg));
}

// S22 IGC.GameServer_R_dump.exe, sub_1402E3890 (GuideQuestNew.cpp): C2:F6:10 load.
// Local correction: validate the existing DS identity echo, session and rows before replacing progress.
void CGuideQuest::DGAnsLoad(LPBYTE aRecv)
{
	if (aRecv == NULL || aRecv[0] != 0xC2)
	{
		return;
	}

	int iSize = MAKE_NUMBERW(aRecv[1], aRecv[2]);

	if (iSize < sizeof(SDHP_ANS_GUIDEQUEST_LOAD))
	{
		return;
	}

	SDHP_ANS_GUIDEQUEST_LOAD * lpMsg = (SDHP_ANS_GUIDEQUEST_LOAD *)aRecv;
	int aIndex = lpMsg->aIndex;
	int iCount = lpMsg->iCount;

	if (lpMsg->h.headcode != 0xF6 || lpMsg->h.subcode != 0x10 || iCount < 0 || iCount > 500 ||
		iCount > (iSize - sizeof(*lpMsg)) / sizeof(SDHP_GUIDEQUEST_ENTRY))
	{
		return;
	}

	if (g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE || ObjectMaxRange(aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER || lpObj->Connected != PLAYER_PLAYING || lpObj->m_PlayerData == NULL ||
		lpObj->m_PlayerData->m_iCharacterDbNumber != lpMsg->iDBNumber || lpObj->m_PlayerData->m_bGuideQuestLoaded == true)
	{
		return;
	}

	lpObj->m_PlayerData->m_mapGuideQuest.clear();
	lpObj->m_PlayerData->m_wGuideQuestCurrent = 0;

	SDHP_GUIDEQUEST_ENTRY * lpEntry = (SDHP_GUIDEQUEST_ENTRY *)&aRecv[sizeof(SDHP_ANS_GUIDEQUEST_LOAD)];

	for (int i = 0; i < iCount; i++)
	{
		GUIDEQUEST_USER Quest;

		Quest.wIndex = lpEntry[i].wIndex;
		Quest.iCount = lpEntry[i].iCount;
		Quest.btState = lpEntry[i].btState;
		Quest.i64Date = lpEntry[i].i64Date;
		Quest.bChanged = false;

		lpObj->m_PlayerData->m_mapGuideQuest[Quest.wIndex] = Quest;

		if (lpObj->m_PlayerData->m_wGuideQuestCurrent < Quest.wIndex)
		{
			lpObj->m_PlayerData->m_wGuideQuestCurrent = Quest.wIndex;
		}
	}

	lpObj->m_PlayerData->m_bGuideQuestLoaded = true;
	this->StartNext(lpObj);
	this->GCState(aIndex);

	g_Log.Add("[GuideQuest][%s][%s] Load Quest Info [Count:%d]", lpObj->AccountID, lpObj->Name, lpObj->m_PlayerData->m_mapGuideQuest.size());
}

// C2 F6:11
void CGuideQuest::GDReqSave(int aIndex)
{
	if (g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE || ObjectMaxRange(aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER || lpObj->m_PlayerData->m_bGuideQuestLoaded == false)
	{
		return;
	}

	static BYTE btBuf[sizeof(SDHP_REQ_GUIDEQUEST_SAVE) + sizeof(SDHP_GUIDEQUEST_ENTRY) * 500];
	SDHP_REQ_GUIDEQUEST_SAVE * lpMsg = (SDHP_REQ_GUIDEQUEST_SAVE *)btBuf;
	SDHP_GUIDEQUEST_ENTRY * lpEntry = (SDHP_GUIDEQUEST_ENTRY *)&btBuf[sizeof(SDHP_REQ_GUIDEQUEST_SAVE)];
	int iCount = 0;

	for (std::map<WORD, GUIDEQUEST_USER>::iterator it = lpObj->m_PlayerData->m_mapGuideQuest.begin(); it != lpObj->m_PlayerData->m_mapGuideQuest.end() && iCount < 500; it++)
	{
		if (it->second.bChanged == false)
		{
			continue;
		}

		it->second.bChanged = false;
		memset(&lpEntry[iCount], 0, sizeof(SDHP_GUIDEQUEST_ENTRY));
		lpEntry[iCount].wIndex = it->second.wIndex;
		lpEntry[iCount].iCount = it->second.iCount;
		lpEntry[iCount].btState = it->second.btState;
		lpEntry[iCount].i64Date = it->second.i64Date;
		iCount++;
	}

	if (iCount == 0)
	{
		return;
	}

	int iSize = sizeof(SDHP_REQ_GUIDEQUEST_SAVE) + sizeof(SDHP_GUIDEQUEST_ENTRY) * iCount;
	PHeadSubSetW(btBuf, 0xF6, 0x11, iSize);
	lpMsg->iDBNumber = lpObj->m_PlayerData->m_iCharacterDbNumber;	// S22: character id
	lpMsg->iCount = iCount;
	wsDataCli.DataSend((char *)btBuf, iSize);
}

void CGuideQuest::SetDone(LPOBJ lpObj, GUIDEQUEST_USER * lpQuest)
{
	lpQuest->btState = GUIDEQUEST_STATE_DONE;
	lpQuest->bChanged = true;
	this->GCState(lpObj->m_Index);
}

void CGuideQuest::AddCount(LPOBJ lpObj, int iMonsterClass)
{
	GUIDEQUEST_USER * lpQuest = this->GetCurrent(lpObj);

	if (lpQuest == NULL || lpQuest->btState != GUIDEQUEST_STATE_ACTIVE)
	{
		return;
	}

	GUIDEQUEST_INFO * lpInfo = this->GetInfo(lpQuest->wIndex);

	if (lpInfo == NULL || lpInfo->btQuestKind != GUIDEQUEST_KIND_KILL_MONSTER || lpInfo->sQuestType != iMonsterClass || lpQuest->iCount >= lpInfo->sTargetCount)
	{
		return;
	}

	lpQuest->iCount++;
	lpQuest->bChanged = true;

	if (lpQuest->iCount >= lpInfo->sTargetCount)
	{
		lpQuest->btState = GUIDEQUEST_STATE_DONE;
	}

	this->GCState(lpObj->m_Index);
}

void CGuideQuest::MonsterKill(int aIndex, int iMonster)
{
	if (this->IsPlaying(aIndex) == false || ObjectMaxRange(iMonster) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	int iClass = gObj[iMonster].Class;

	if (lpObj->PartyNumber < 0)
	{
		this->AddCount(lpObj, iClass);
		return;
	}

	for (int i = 0; i < MAX_USER_IN_PARTY; i++)	// party members on the map within 9 tiles
	{
		int iMember = gParty.m_PartyS[lpObj->PartyNumber].Number[i];

		if (iMember >= 0 && this->IsPlaying(iMember) == true && gObj[iMember].MapNumber == lpObj->MapNumber && gObjCalDistance(lpObj, &gObj[iMember]) <= 9)
		{
			this->AddCount(&gObj[iMember], iClass);
		}
	}
}

void CGuideQuest::LevelUp(int aIndex)
{
	if (this->IsPlaying(aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	GUIDEQUEST_USER * lpQuest = this->GetCurrent(lpObj);
	GUIDEQUEST_INFO * lpInfo = lpQuest != NULL ? this->GetInfo(lpQuest->wIndex) : NULL;

	if (lpInfo != NULL && lpQuest->btState == GUIDEQUEST_STATE_ACTIVE && lpInfo->btQuestKind == GUIDEQUEST_KIND_LEVEL &&
		lpObj->Level + lpObj->m_PlayerData->MasterLevel >= lpInfo->sQuestType)
	{
		this->SetDone(lpObj, lpQuest);
	}
}

void CGuideQuest::ClassicQuestChange(int aIndex)
{
	if (this->IsPlaying(aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	GUIDEQUEST_USER * lpQuest = this->GetCurrent(lpObj);
	GUIDEQUEST_INFO * lpInfo = lpQuest != NULL ? this->GetInfo(lpQuest->wIndex) : NULL;

	if (lpInfo != NULL && lpQuest->btState == GUIDEQUEST_STATE_ACTIVE && lpInfo->btQuestKind == GUIDEQUEST_KIND_CLASSIC_QUEST &&
		g_QuestInfo.GetQuestState(lpObj, lpInfo->sQuestType) == 2)
	{
		this->SetDone(lpObj, lpQuest);
	}
}

void CGuideQuest::ItemChange(int aIndex)
{
	if (this->IsPlaying(aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	GUIDEQUEST_USER * lpQuest = this->GetCurrent(lpObj);
	GUIDEQUEST_INFO * lpInfo = lpQuest != NULL ? this->GetInfo(lpQuest->wIndex) : NULL;

	if (lpInfo == NULL || lpQuest->btState != GUIDEQUEST_STATE_ACTIVE || lpInfo->btQuestKind != GUIDEQUEST_KIND_ITEM)
	{
		return;
	}

	// dump 1402E46D5: 1406925F0 (any level, slots 0..203, stacks by their count) and the state sent at every call
	int iCount = gObjGetItemCountInIventory(aIndex, lpInfo->sQuestType, lpInfo->sQuestSubType, -1);

	if (iCount >= lpInfo->sTargetCount)
	{
		iCount = lpInfo->sTargetCount;
		lpQuest->btState = GUIDEQUEST_STATE_DONE;
	}

	lpQuest->iCount = iCount;
	lpQuest->bChanged = true;
	this->GCState(aIndex);
}

// 0 ok, 1 too much zen, 2 no inventory space
int CGuideQuest::GiveReward(LPOBJ lpObj, GUIDEQUEST_INFO * lpInfo)
{
	// S22 IGC.GameServer_R_dump.exe sub_1402E5620 / sub_1402E57A0: the reward items are placed together on a copy of the
	// inventory map (one cell set per item), so the rewards must fit all at once, not each one alone
	BYTE TempInventoryMap[INVENTORY_MAP_SIZE];

	memcpy(TempInventoryMap, lpObj->pInventoryMap, INVENTORY_MAP_SIZE);

	for (int i = 0; i < GUIDEQUEST_REWARD_ITEM; i++)
	{
		int iItem = lpInfo->iRewardItem[i];

		if (lpInfo->sRewardItemCount[i] <= 0 || iItem == -1)
		{
			continue;
		}

		CItem Item;

		Item.m_Type = iItem;

		if (gObjTempInventoryInsertItem(lpObj, Item, TempInventoryMap) == 255)
		{
			return 2;
		}
	}

	if (lpInfo->iRewardZen > 0)
	{
		if ((INT64)lpObj->m_PlayerData->Money + lpInfo->iRewardZen > 2000000000)
		{
			return 1;
		}

		lpObj->m_PlayerData->Money += lpInfo->iRewardZen;
		GSProtocol.GCMoneySend(lpObj->m_Index, lpObj->m_PlayerData->Money);
	}

	if (lpInfo->iRewardExp > 0)
	{
		UINT64 iExp = lpInfo->iRewardExp;

		if (g_MasterLevelSkillTreeSystem.IsMasterLevelUser(lpObj) == true)
		{
			// the experience is added by gObjLevelUp / MasterLevelUp (dump 14066884B / 140527C9D)
			if (gObjLevelUp(lpObj, iExp, -1, "GuideQuest") == true)
			{
				GSProtocol.GCKillPlayerMasterExpSend(lpObj->m_Index, -1, iExp, 0, 0);
			}
		}
		else
		{
			if (gObjLevelUp(lpObj, iExp, -1, "GuideQuest") == true)
			{
				GSProtocol.GCKillPlayerExpSend(lpObj->m_Index, -1, iExp, 0, 0);
			}
		}

		g_Log.Add("[GuideQuest] Reward Exp [%s][%s] Exp[%I64d] Chapter[%d] ID[%d]", lpObj->AccountID, lpObj->Name, iExp, lpInfo->btChapter, lpInfo->wIndex);
	}

	for (int i = 0; i < GUIDEQUEST_REWARD_ITEM; i++)
	{
		int iItem = lpInfo->iRewardItem[i];
		int iCount = lpInfo->sRewardItemCount[i];

		if (iCount <= 0 || iItem == -1)
		{
			continue;
		}

		if (ItemAttribute[iItem].ItemOverlap > 0)
		{
			GuideQuestRewardItemCreate(lpObj->m_Index, iItem, lpInfo->btRewardItemLevel[i], iCount);	// 1402E5BD0
		}
		else
		{
			for (int n = 0; n < iCount; n++)
			{
				GuideQuestRewardItemCreate(lpObj->m_Index, iItem, lpInfo->btRewardItemLevel[i], 0);
			}
		}

		g_Log.Add("[GuideQuest] Reward Item [%s][%s] Chapter[%d] ID[%d] Name[%s] Type[%d] Level[%d] Count[%d]", lpObj->AccountID, lpObj->Name,
			lpInfo->btChapter, lpInfo->wIndex, ItemAttribute[iItem].Name, iItem, lpInfo->btRewardItemLevel[i], iCount);
	}

	return 0;
}

void CGuideQuest::CGReqComplete(LPBYTE aRecv, int aIndex)	// dump 1402E4710
{
	if (this->IsPlaying(aIndex) == false)
	{
		return;
	}

	if (GSProtocol.PacketCheckTime(aIndex) == false)	// dump 1402E4754
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	WORD wIndex = ((PMSG_REQ_GUIDEQUEST *)aRecv)->wIndex;

	if (lpObj->m_PlayerData->m_wGuideQuestCurrent != wIndex)
	{
		g_Log.Add("[GuideQuest][Error][%s][%s] Invalid Quest to Complete [%d]", lpObj->AccountID, lpObj->Name, wIndex);
		this->GCResult(aIndex, wIndex, 1);
		return;
	}

	GUIDEQUEST_USER * lpQuest = this->GetCurrent(lpObj);
	GUIDEQUEST_INFO * lpInfo = this->GetInfo(wIndex);

	if (lpQuest == NULL || lpInfo == NULL)
	{
		g_Log.Add("[ANTI-HACK][GuideQuest][Error][%s][%s] Trying to Complete not Existing Quest [%d]", lpObj->AccountID, lpObj->Name, wIndex);
		this->GCResult(aIndex, wIndex, 1);
		return;
	}

	if (lpQuest->btState != GUIDEQUEST_STATE_DONE)
	{
		g_Log.Add("[ANTI-HACK][GuideQuest][Error][%s][%s] Trying to Complete not Finished Quest [%d]", lpObj->AccountID, lpObj->Name, wIndex);
		this->GCResult(aIndex, wIndex, 1);
		return;
	}

	int iResult = this->GiveReward(lpObj, lpInfo);

	if (iResult != 0)
	{
		this->GCResult(aIndex, wIndex, iResult);
		return;
	}

	g_Log.Add("[GuideQuest][%s][%s] Quest [%d] Completed", lpObj->AccountID, lpObj->Name, wIndex);

	lpQuest->btState = GUIDEQUEST_STATE_FINISHED;
	lpQuest->i64Date = time(NULL);
	lpQuest->bChanged = true;

	this->GCResult(aIndex, wIndex, 0);
	this->StartNext(lpObj);
	this->GCState(aIndex);
	this->GDReqSave(aIndex);
}

void CGuideQuest::CGReqGiveUp(LPBYTE aRecv, int aIndex)	// dump 1402E48A0
{
	if (this->IsPlaying(aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	WORD wIndex = ((PMSG_REQ_GUIDEQUEST *)aRecv)->wIndex;

	if (this->m_bAllowGiveUp == false)
	{
		MsgOutput(aIndex, Lang.GetText(gObj[aIndex].m_iLangID,844));
		return;
	}

	if (lpObj->m_PlayerData->m_wGuideQuestCurrent != wIndex)
	{
		g_Log.Add("[GuideQuest][Error][%s][%s] Invalid Quest to GiveUp [%d]", lpObj->AccountID, lpObj->Name, wIndex);
		return;
	}

	GUIDEQUEST_USER * lpQuest = this->GetCurrent(lpObj);

	if (lpQuest == NULL || lpQuest->btState != GUIDEQUEST_STATE_ACTIVE)
	{
		g_Log.Add("[ANTI-HACK][GuideQuest][Error][%s][%s] Trying to GiveUp not Active Quest [%d]", lpObj->AccountID, lpObj->Name, wIndex);
		return;
	}

	g_Log.Add("[GuideQuest][%s][%s] Quest [%d] GiveUp", lpObj->AccountID, lpObj->Name, wIndex);

	lpQuest->btState = GUIDEQUEST_STATE_FINISHED;
	lpQuest->bChanged = true;

	this->StartNext(lpObj);
	this->GCState(aIndex);
	this->GDReqSave(aIndex);
}

// gives up every quest of the current chapter and goes to the first quest of the next chapter
void CGuideQuest::CGReqGiveUpChapter(LPBYTE aRecv, int aIndex)	// dump 1402E49F0
{
	if (this->IsPlaying(aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (this->m_bAllowGiveUp == false)
	{
		MsgOutput(aIndex, Lang.GetText(gObj[aIndex].m_iLangID,844));
		return;
	}

	GUIDEQUEST_USER * lpQuest = this->GetCurrent(lpObj);

	if (lpQuest == NULL || lpQuest->btState != GUIDEQUEST_STATE_ACTIVE)
	{
		g_Log.Add("[ANTI-HACK][GuideQuest][Error][%s][%s] Trying to GiveUpChapter not Active Quest [%d]", lpObj->AccountID, lpObj->Name, ((PMSG_REQ_GUIDEQUEST *)aRecv)->wIndex);
		return;
	}

	GUIDEQUEST_INFO * lpInfo = this->GetInfo(lpQuest->wIndex);

	if (lpInfo == NULL)
	{
		g_Log.Add("[GuideQuest][Error][%s][%s] Unknown Quest to GiveUpChapter [%d]", lpObj->AccountID, lpObj->Name, ((PMSG_REQ_GUIDEQUEST *)aRecv)->wIndex);
		return;
	}

	g_Log.Add("[GuideQuest][%s][%s] Quest [%d] GiveUpChapter", lpObj->AccountID, lpObj->Name, lpQuest->wIndex);

	lpQuest->btState = GUIDEQUEST_STATE_FINISHED;
	lpQuest->bChanged = true;

	BYTE btChapter = lpInfo->btChapter;

	for (std::map<WORD, GUIDEQUEST_INFO>::iterator it = this->m_mapInfo.begin(); it != this->m_mapInfo.end(); it++)
	{
		if (it->first <= lpObj->m_PlayerData->m_wGuideQuestCurrent || this->IsClassAllowed(lpObj, &it->second) == false)
		{
			continue;
		}

		this->SetQuest(lpObj, it->first);

		if (it->second.btChapter != btChapter)
		{
			break;
		}

		GUIDEQUEST_USER * lpSkip = this->GetCurrent(lpObj);	// same chapter: skipped too
		lpSkip->btState = GUIDEQUEST_STATE_FINISHED;
	}

	this->GCState(aIndex);
	this->GDReqSave(aIndex);
}

void CGuideQuest::CGReqMove(LPBYTE aRecv, int aIndex)	// dump 1402E4CD0
{
	if (this->IsPlaying(aIndex) == false)
	{
		return;
	}

	if (GSProtocol.PacketCheckTime(aIndex) == false)	// dump 1402E4D12
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	WORD wIndex = ((PMSG_REQ_GUIDEQUEST *)aRecv)->wIndex;

	if (lpObj->Teleport != 0 || lpObj->m_bMapSvrMoveReq == true || lpObj->Live == FALSE)
	{
		return;
	}

	if (lpObj->m_PlayerData->m_wGuideQuestCurrent != wIndex)
	{
		g_Log.Add("[GuideQuest][Error][%s][%s] Invalid Quest to use Move [%d]", lpObj->AccountID, lpObj->Name, wIndex);
		return;
	}

	GUIDEQUEST_USER * lpQuest = this->GetCurrent(lpObj);

	if (lpQuest == NULL || lpQuest->btState != GUIDEQUEST_STATE_ACTIVE)
	{
		g_Log.Add("[ANTI-HACK][GuideQuest][Error][%s][%s] Trying to use Move for not Active Quest [%d]", lpObj->AccountID, lpObj->Name, wIndex);
		return;
	}

	GUIDEQUEST_INFO * lpInfo = this->GetInfo(wIndex);

	if (lpInfo == NULL)
	{
		g_Log.Add("[GuideQuest][Error][%s][%s] Unknown Quest to use Move [%d]", lpObj->AccountID, lpObj->Name, wIndex);
		return;
	}

	g_Log.Add("[GuideQuest][%s][%s] Quest [%d] Move", lpObj->AccountID, lpObj->Name, wIndex);

	if (gObjMoveGate(aIndex, lpInfo->sGateNumber) == TRUE)
	{
		lpObj->m_PlayerData->m_bGuideQuestMove = true;	// dump 1402E4E68: F6:56 at the arrival (gObjSetState)
	}
}

void CGuideQuest::CGReqReachTarget(LPBYTE aRecv, int aIndex)	// dump 1402E4E90
{
	if (this->IsPlaying(aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	WORD wIndex = ((PMSG_REQ_GUIDEQUEST *)aRecv)->wIndex;

	if (lpObj->m_PlayerData->m_wGuideQuestCurrent != wIndex)
	{
		g_Log.Add("[GuideQuest][Error][%s][%s] Invalid Quest to ReachTarget [%d]", lpObj->AccountID, lpObj->Name, wIndex);
		return;
	}

	GUIDEQUEST_USER * lpQuest = this->GetCurrent(lpObj);
	GUIDEQUEST_INFO * lpInfo = this->GetInfo(wIndex);

	if (lpQuest != NULL && lpInfo != NULL && lpQuest->btState == GUIDEQUEST_STATE_ACTIVE && lpInfo->btQuestKind == GUIDEQUEST_KIND_REACH &&
		lpObj->MapNumber == lpInfo->sMapNumber && lpObj->X == lpInfo->btX && lpObj->Y == lpInfo->btY)
	{
		this->SetDone(lpObj, lpQuest);
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1402E5BD0: one reward item of CGuideQuest::GiveReward (1402E4F10) / CMuQuest::GiveReward
// (14045E950) to the DataServer (1403B7980). Event inventory items (KindA 11) go to the event inventory (226), Muun items
// (KindA 12) to the Muun inventory, the rest to the inventory with the quest reward message (233). Errtels get a random
// element 1..5 and the rank 1 option 1, mithril a random element.
// Port deviation: the dump sends the Muun items as 220, whose ItemSerialCreateRecv case is the Mu Rummy reward (needs the Mu Rummy
// info, sends the Mu Rummy end packets, clears the game and deletes its score); 224 is the plain Muun inventory insert
void GuideQuestRewardItemCreate(int aIndex, int iItem, BYTE btLevel, BYTE btDur)
{
	LPOBJ lpObj = &gObj[aIndex];
	BYTE btSocketOption[5] = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };
	BYTE btMainAttribute = 0xFF;
	BYTE btMapNumber = 233;

	if (g_PentagramSystem.IsErrtel(iItem) == true)	// 1405BC610
	{
		btMainAttribute = ((rand() % 5) + 1) | 0x10;
		btSocketOption[0] = 1;
	}
	else if (g_PentagramSystem.IsMithril(iItem) == true)	// 1405BC740
	{
		btMainAttribute = ((rand() % 5) + 1) | 0x10;
	}

	if (GetItemKindA(iItem) == ITEM_KIND_A_EVENT_INVENTORY_ITEM)
	{
		btMapNumber = 226;
	}
	else if (GetItemKindA(iItem) == ITEM_KIND_A_MUUN_INVENTORY_ITEM)
	{
		btMapNumber = 224;	// dump 220 (see above)
	}

	ItemSerialCreateSend(aIndex, btMapNumber, lpObj->X, lpObj->Y, iItem, btLevel, btDur, 0, 0, 0, aIndex, 0, 0, 0, btSocketOption, btMainAttribute);
}
