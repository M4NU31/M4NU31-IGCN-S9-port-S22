//////////////////////////////////////////////////////////////////////
// MuQuest.cpp
#include "stdafx.h"
#include "MuQuest.h"
#include "user.h"
#include "protocol.h"
#include "DSProtocol.h"
#include "TLog.h"
#include "configread.h"
#include "GameMain.h"
#include "winutil.h"
#include "PartyClass.h"
#include "GensSystem.h"
#include "BuffEffectSlot.h"
#include "MasterLevelSkillTreeSystem.h"
#include "GuideQuest.h"
#include "BloodCastle.h"
#include "DevilSquare.h"

#include "gObjMonster.h"
CMuQuest g_MuQuest;

static const char * s_szMuQuestClass[MUQUEST_CLASS_COUNT] = { "DW", "DK", "ELF", "MG", "DL", "SU", "RF", "GL", "RW", "SLA", "GC", "LW", "LM", "IK", "AC", "CR" };

#pragma pack (1)
struct PMSG_MUQUEST_QUEST	// C1 F6:72/73/76/77/7A/7D/80 from the client
{
	PBMSG_HEAD2 h;
	WORD wChapter;	// 4
	WORD wIndex;	// 6
};

struct PMSG_MUQUEST_COMPLETE	// C1 F6:74
{
	PBMSG_HEAD2 h;
	WORD wNpcClass;	// 4
	WORD wChapter;	// 6
	WORD wIndex;	// 8
};

struct PMSG_MUQUEST_NPC	// C1 F6:71
{
	PBMSG_HEAD2 h;
	WORD wNpcClass;	// 4
};

struct PMSG_MUQUEST_RESULT	// C1 F6:72/73/74, 10 bytes
{
	PBMSG_HEAD2 h;
	WORD wChapter;
	WORD wIndex;
	BYTE btResult;
	BYTE btPad;
};

struct PMSG_MUQUEST_INFO	// C1 F6:75, 12 bytes
{
	PBMSG_HEAD2 h;
	WORD wChapter;
	WORD wIndex;
	WORD wObjective;
	BYTE btState;	// 1 in progress, 2 objective done
	BYTE btPad;
};

struct PMSG_MUQUEST_LIST	// C1 F6:70 active quests / F6:71 quests of an NPC; the entries follow, then 4 zero bytes (dump)
{
	PBMSG_HEAD2 h;
	WORD wCount;	// 4
};

struct PMSG_MUQUEST_LIST_ENTRY	// F6:70, 10 bytes
{
	WORD wChapter;	// 0
	WORD wIndex;	// 2
	WORD wReserved;	// 4
	WORD wObjective;	// 6
	BYTE btState;	// 8: 1 in progress, 2 objective done
	BYTE btFlag;	// 9: 1
};

struct PMSG_MUQUEST_NPC_ENTRY	// F6:71, 6 bytes
{
	WORD wChapter;	// 0
	WORD wIndex;	// 2
	BYTE btState;	// 4: 0 new, 1 in progress, 2 objective done
	BYTE btReserved;	// 5
};

struct PMSG_MUQUEST_START	// C1 F6:6F, 8 bytes: a level quest started
{
	PBMSG_HEAD2 h;
	WORD wChapter;	// 4
	WORD wIndex;	// 6
};

struct PMSG_MUQUEST_MOVE_FAIL	// C1 F6:81, 6 bytes
{
	PBMSG_HEAD2 h;
	WORD wMapNumber;	// 4
};

struct SDHP_REQ_MUQUEST_LOAD	// C1 F6:00, 12 bytes
{
	PBMSG_HEAD2 h;
	int aIndex;	// 4
	int iDBNumber;	// 8
};

struct SDHP_REQ_MUQUEST_SAVE	// C2 F6:01, SDHP_MUQUEST_ENTRY entries follow (only the changed ones)
{
	PWMSG_HEAD2 h;
	BYTE btReserved[3];	// 5
	int iDBNumber;	// 8
	int iCount;	// 12
};

struct SDHP_REQ_MUQUEST_DELETE	// C1 F6:02, 12 bytes
{
	PBMSG_HEAD2 h;
	int iDBNumber;	// 4
	WORD wIndex;	// 8
	WORD wReserved;	// 10
};
#pragma pack ()

static_assert(sizeof(PMSG_MUQUEST_LIST) == 6, "PMSG_MUQUEST_LIST");
static_assert(sizeof(PMSG_MUQUEST_LIST_ENTRY) == 10, "PMSG_MUQUEST_LIST_ENTRY");
static_assert(sizeof(PMSG_MUQUEST_NPC_ENTRY) == 6, "PMSG_MUQUEST_NPC_ENTRY");
static_assert(sizeof(SDHP_REQ_MUQUEST_SAVE) == 16, "SDHP_REQ_MUQUEST_SAVE");

#define MUQUEST_MAX_LIST		20
#define MUQUEST_MAX_NPC_LIST	166

CMuQuest::CMuQuest()
{
	this->m_bAllowGiveUp = true;
}

CMuQuest::~CMuQuest()
{
}

void CMuQuest::Load(LPSTR szFile)
{
	this->m_mapInfo.clear();

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("[MuQuest] File load error %s (%s)", szFile, res.description());
		return;
	}

	pugi::xml_node main = file.child("MuQuest");
	int iQuestItems = 0;
	int iMaxLevel = g_ConfigRead.data.common.UserMaxLevel + g_ConfigRead.data.common.MLUserMaxLevel;

	this->m_bAllowGiveUp = main.attribute("AllowGiveUp").as_bool(true);

	// dump 140459500: every attribute defaults to 0. The dump also stores Server, TemplateType, Category, Importance, StartItemCat /
	// StartItemIndex, the reward TemplateType and RewardCat / RewardIndex / RewardCount, which no MuQuest function reads: not kept
	for (pugi::xml_node quest = main.child("QuestInfo"); quest; quest = quest.next_sibling())
	{
		pugi::xml_node job = quest.child("Job");
		pugi::xml_node reward = quest.child("Reward");
		MUQUEST_INFO Info;
		char szAttr[32];

		Info.wIndex = quest.attribute("Index").as_int(0);
		Info.szName = quest.attribute("Name").as_string("");
		Info.btDay = quest.attribute("Day").as_int(0);
		Info.btChapter = job.attribute("Chapter").as_int(0);
		Info.btStartType = job.attribute("StartType").as_int(0);
		Info.wStartSubType = job.attribute("StartSubType").as_int(0);
		Info.wMinLevel = job.attribute("MinLevel").as_int(0);
		Info.wMaxLevel = strcmp(job.attribute("MaxLevel").as_string(""), "MAX") == 0 ? iMaxLevel : job.attribute("MaxLevel").as_int(0);	// dump 140459500: exact "MAX"
		Info.btRepeatCycle = job.attribute("RepeatCycle").as_int(0);
		Info.sPriority = job.attribute("Priority").as_int(0);
		Info.btGensCheck = job.attribute("GensCheck").as_int(0);
		Info.iZen = job.attribute("Zen").as_int(0);

		for (int i = 0; i < MUQUEST_CLASS_COUNT; i++)
		{
			Info.btClass[i] = job.attribute(s_szMuQuestClass[i]).as_int(0);
		}

		Info.btQuestKind = reward.attribute("QuestKind").as_int(0);
		Info.sQuestType = reward.attribute("QuestType").as_int(0);
		Info.sQuestSubType = reward.attribute("QuestSubType").as_int(0);
		Info.sTargetCount = reward.attribute("TargetCount").as_int(0);
		Info.sMonsterClass = reward.attribute("MonsterClass").as_int(0);
		Info.sDropRate = reward.attribute("DropRate").as_int(0);
		Info.sGateNumber = reward.attribute("GateNumber").as_int(0);
		Info.sMapNumber = reward.attribute("MapNumber").as_int(0);
		Info.btX = reward.attribute("CoordinateX").as_int(0);
		Info.btY = reward.attribute("CoordinateY").as_int(0);
		Info.iRewardExp = reward.attribute("RewardExp").as_int(0);
		Info.iRewardZen = reward.attribute("RewardZen").as_int(0);
		Info.sRewardGensPoint = reward.attribute("RewardGensPoint").as_int(0);

		for (int i = 0; i < MUQUEST_REWARD_ITEM; i++)
		{
			sprintf_s(szAttr, sizeof(szAttr), "RewardItemCat%d", i + 1);
			int iCat = reward.attribute(szAttr).as_int(0);
			sprintf_s(szAttr, sizeof(szAttr), "RewardItemIndex%d", i + 1);
			int iIndex = reward.attribute(szAttr).as_int(0);
			sprintf_s(szAttr, sizeof(szAttr), "RewardItemLevel%d", i + 1);
			Info.btRewardItemLevel[i] = reward.attribute(szAttr).as_int(0);
			sprintf_s(szAttr, sizeof(szAttr), "RewardItemCount%d", i + 1);
			Info.sRewardItemCount[i] = reward.attribute(szAttr).as_int(0);
			Info.iRewardItem[i] = (iCat < 0 || iIndex < 0) ? -1 : ITEMGET(iCat, iIndex);
		}

		if (Info.btQuestKind == MUQUEST_KIND_ITEM && Info.sQuestType >= 0 && Info.sQuestSubType >= 0 && Info.sMonsterClass != -1 && Info.sDropRate != -1)
		{
			int iItem = ITEMGET(Info.sQuestType, Info.sQuestSubType);

			if (iItem >= 0 && iItem < MAX_ITEMS)
			{
				ItemAttribute[iItem].QuestItem = true;	// dropped and picked up only for the quest
				iQuestItems++;
			}
		}

		this->m_mapInfo[Info.wIndex] = Info;
	}

	g_Log.Add("[MuQuest] Load File OK [QuestCount:%d] [QuestItem:%d]", this->m_mapInfo.size(), iQuestItems);
}

void CMuQuest::LoadNpcMove(LPSTR szFile)
{
	this->m_vtNpcMove.clear();

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("[MuQuest] File load error %s (%s)", szFile, res.description());
		return;
	}

	for (pugi::xml_node npc = file.child("MuQuest").child("NPC"); npc; npc = npc.next_sibling())
	{
		MUQUEST_NPC_MOVE Move;

		Move.wNpcClass = npc.attribute("Type").as_int(0);

		for (int i = 0; i < MUQUEST_CLASS_COUNT; i++)
		{
			Move.btClass[i] = npc.attribute(s_szMuQuestClass[i]).as_int(0);
		}

		Move.wMapNumber = npc.attribute("MapNumber").as_int(0);
		Move.btStartX = npc.attribute("StartX").as_int(0);
		Move.btStartY = npc.attribute("StartY").as_int(0);
		Move.btEndX = npc.attribute("EndX").as_int(0);
		Move.btEndY = npc.attribute("EndY").as_int(0);

		this->m_vtNpcMove.push_back(Move);
	}

	g_Log.Add("[MuQuest] Load GoToNPC File OK [Count:%d]", this->m_vtNpcMove.size());
}

MUQUEST_INFO * CMuQuest::GetInfo(WORD wIndex)
{
	std::map<WORD, MUQUEST_INFO>::iterator it = this->m_mapInfo.find(wIndex);
	return it == this->m_mapInfo.end() ? NULL : &it->second;
}

MUQUEST_USER * CMuQuest::GetUserQuest(LPOBJ lpObj, WORD wIndex)
{
	std::map<WORD, MUQUEST_USER>::iterator it = lpObj->m_PlayerData->m_mapMuQuest.find(wIndex);
	return it == lpObj->m_PlayerData->m_mapMuQuest.end() ? NULL : &it->second;
}

MUQUEST_USER * CMuQuest::GetUserChapterQuest(LPOBJ lpObj, BYTE btChapter)
{
	for (std::map<WORD, MUQUEST_USER>::iterator it = lpObj->m_PlayerData->m_mapMuQuest.begin(); it != lpObj->m_PlayerData->m_mapMuQuest.end(); it++)
	{
		MUQUEST_INFO * lpInfo = this->GetInfo(it->first);

		if (lpInfo != NULL && lpInfo->btChapter == btChapter && it->second.btState == MUQUEST_STATE_ACTIVE)
		{
			return &it->second;
		}
	}

	return NULL;
}

void CMuQuest::AddUserQuest(LPOBJ lpObj, WORD wIndex)
{
	MUQUEST_USER Quest;

	Quest.wIndex = wIndex;
	Quest.btState = MUQUEST_STATE_ACTIVE;
	Quest.wObjective = 0;
	Quest.i64Date = time(NULL);
	Quest.bChanged = true;

	lpObj->m_PlayerData->m_mapMuQuest[wIndex] = Quest;
}

// dump 14045F8E0 (gObjSecondProc): every 60 s a completed quest is removed (and deleted in the DB) when its info no longer exists or
// when RepeatCycle (signed: -1 at once) days passed since its date, so the repeatable quests open again
void CMuQuest::CheckRepeatCycle(LPOBJ lpObj)
{
	if (lpObj->Type != OBJ_USER || lpObj->Connected != PLAYER_PLAYING || lpObj->m_PlayerData->m_bMuQuestLoaded == false)
	{
		return;
	}

	if (GetTickCount64() - lpObj->m_PlayerData->m_i64MuQuestCheckTick < 60000)
	{
		return;
	}

	lpObj->m_PlayerData->m_i64MuQuestCheckTick = GetTickCount64();

	time_t tNow = time(NULL);
	std::map<WORD, MUQUEST_USER>::iterator it = lpObj->m_PlayerData->m_mapMuQuest.begin();

	while (it != lpObj->m_PlayerData->m_mapMuQuest.end())
	{
		if (it->second.btState != MUQUEST_STATE_COMPLETED)
		{
			it++;
			continue;
		}

		WORD wIndex = it->second.wIndex;
		MUQUEST_INFO * lpInfo = this->GetInfo(wIndex);
		bool bDelete = false;

		if (lpInfo == NULL)
		{
			bDelete = true;
		}
		else if ((char)lpInfo->btRepeatCycle != 0 && (tNow - it->second.i64Date) / 86400 >= (char)lpInfo->btRepeatCycle)
		{
			bDelete = true;
		}

		if (bDelete == false)
		{
			it++;
			continue;
		}

		it = lpObj->m_PlayerData->m_mapMuQuest.erase(it);
		this->GDReqDelete(lpObj, wIndex);
	}
}

void CMuQuest::DeleteUserQuest(LPOBJ lpObj, WORD wIndex)
{
	if (lpObj->m_PlayerData->m_mapMuQuest.erase(wIndex) != 0)
	{
		this->GDReqDelete(lpObj, wIndex);
	}
}

bool CMuQuest::IsCompleted(LPOBJ lpObj, MUQUEST_USER * lpQuest, MUQUEST_INFO * lpInfo)
{
	switch (lpInfo->btQuestKind)
	{
		case MUQUEST_KIND_ITEM:
		{
			int iCount = gObjGetItemOverlapCount(lpObj, ITEMGET(lpInfo->sQuestType, lpInfo->sQuestSubType));
			lpQuest->wObjective = iCount;
			lpQuest->bChanged = true;
			return iCount != 0 && iCount >= lpInfo->sTargetCount;
		}
		case MUQUEST_KIND_LEVEL:
		{
			int iLevel = lpObj->Level + lpObj->m_PlayerData->MasterLevel;
			lpQuest->wObjective = iLevel;
			lpQuest->bChanged = true;
			return iLevel != 0 && iLevel >= lpInfo->sQuestType;
		}
		case MUQUEST_KIND_KILL_MONSTER: case MUQUEST_KIND_REACH: case MUQUEST_KIND_TALK_NPC: case MUQUEST_KIND_KILL_ON_MAP:
		case MUQUEST_KIND_CC_CLEAR: case MUQUEST_KIND_CC_KILL_USER: case MUQUEST_KIND_BC_CLEAR: case MUQUEST_KIND_BC_DOOR:
		case MUQUEST_KIND_DS_CLEAR: case MUQUEST_KIND_DS_SCORE: case MUQUEST_KIND_CC_KILL_MONSTER:
			return lpQuest->wObjective != 0 && lpQuest->wObjective >= lpInfo->sTargetCount;
	}

	return true;
}

bool CMuQuest::CheckRequirements(LPOBJ lpObj, MUQUEST_INFO * lpInfo)
{
	int iLevel = lpObj->Level + lpObj->m_PlayerData->MasterLevel;

	if (iLevel < lpInfo->wMinLevel || iLevel > lpInfo->wMaxLevel)
	{
		return false;
	}

	if (lpObj->Class < 0 || lpObj->Class >= MUQUEST_CLASS_COUNT || lpInfo->btClass[lpObj->Class] == 0)
	{
		return false;
	}

	if (lpInfo->btGensCheck != -1 && g_GensSystem.GetGensInfluence(lpObj) != lpInfo->btGensCheck)
	{
		return false;
	}

	if (lpInfo->btDay != 0)
	{
		SYSTEMTIME st;
		GetLocalTime(&st);

		if (st.wDayOfWeek + 1 != lpInfo->btDay)
		{
			return false;
		}
	}

	if (lpInfo->sPriority == -1)
	{
		return true;
	}

	MUQUEST_USER * lpPrior = this->GetUserQuest(lpObj, lpInfo->sPriority);
	return lpPrior != NULL && lpPrior->btState == MUQUEST_STATE_COMPLETED;
}

bool CMuQuest::CheckNpcTalk(LPOBJ lpObj, WORD wNpcClass)
{
	int iNpc = lpObj->TargetNpcNumber;

	if (ObjectMaxRange(iNpc) == false)
	{
		g_Log.Add("[ANTI-HACK][MuQuest][%s][%s] Trying to Get NPC Quest List without NPC Talk", lpObj->AccountID, lpObj->Name);
		return false;
	}

	if (gObj[iNpc].Type != OBJ_NPC)
	{
		g_Log.Add("[MuQuest][Error][%s][%s] Target is not NPC", lpObj->AccountID, lpObj->Name);
		return false;
	}

	if (gObj[iNpc].Class != wNpcClass)
	{
		g_Log.Add("[MuQuest][Error][%s][%s] Invalid NPC Class [S:%d][C:%d]", lpObj->AccountID, lpObj->Name, gObj[iNpc].Class, wNpcClass);
		return false;
	}

	return true;
}

// the dump compares the event level (Blood Castle / Chaos Castle / Devil Square table) of the quest level range with the player's.
// S22 IGC.GameServer_R_dump.exe 14045D820 / 14045D990 (kinds 12 / 13, sub_1402F4980 Blood Castle table) and 14045DB00 / 14045DC70
// (kinds 14 / 15, sub_140399E70 Devil Square table): index(MinLevel, MaxLevel) == index(level, level), -1 == -1 also matches.
// The other event kinds keep the quest level range
bool CMuQuest::IsEventLevel(LPOBJ lpObj, MUQUEST_INFO * lpInfo)
{
	int iLevel = lpObj->Level + lpObj->m_PlayerData->MasterLevel;

	if (lpInfo->btQuestKind == MUQUEST_KIND_BC_CLEAR || lpInfo->btQuestKind == MUQUEST_KIND_BC_DOOR)
	{
		return g_BloodCastle.GetEntryLevelIndex(lpInfo->wMinLevel, lpInfo->wMaxLevel) == g_BloodCastle.GetEntryLevelIndex(iLevel, iLevel);
	}

	if (lpInfo->btQuestKind == MUQUEST_KIND_DS_CLEAR || lpInfo->btQuestKind == MUQUEST_KIND_DS_SCORE)
	{
		return g_DevilSquare.GetEntryLevelIndex(lpInfo->wMinLevel, lpInfo->wMaxLevel) == g_DevilSquare.GetEntryLevelIndex(iLevel, iLevel);
	}

	return iLevel >= lpInfo->wMinLevel && iLevel <= lpInfo->wMaxLevel;
}

void CMuQuest::GCResult(int aIndex, BYTE btSub, MUQUEST_INFO * lpInfo, BYTE btResult)
{
	PMSG_MUQUEST_RESULT pMsg;
	PHeadSubSetB((LPBYTE)&pMsg, 0xF6, btSub, sizeof(pMsg));
	pMsg.wChapter = lpInfo->btChapter;
	pMsg.wIndex = lpInfo->wIndex;
	pMsg.btResult = btResult;
	pMsg.btPad = 0;
	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
}

void CMuQuest::GCQuestInfo(int aIndex, WORD wIndex)
{
	LPOBJ lpObj = &gObj[aIndex];
	MUQUEST_USER * lpQuest = this->GetUserQuest(lpObj, wIndex);
	MUQUEST_INFO * lpInfo = this->GetInfo(wIndex);

	if (lpQuest == NULL || lpInfo == NULL)
	{
		return;
	}

	PMSG_MUQUEST_INFO pMsg;
	PHeadSubSetB((LPBYTE)&pMsg, 0xF6, 0x75, sizeof(pMsg));
	pMsg.btState = this->IsCompleted(lpObj, lpQuest, lpInfo) == true ? 2 : 1;
	pMsg.wChapter = lpInfo->btChapter;
	pMsg.wIndex = lpInfo->wIndex;
	pMsg.wObjective = lpQuest->wObjective;
	pMsg.btPad = 0;
	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
}

// C1 F6:70
void CMuQuest::GCQuestList(int aIndex)
{
	LPOBJ lpObj = &gObj[aIndex];
	BYTE btBuf[sizeof(PMSG_MUQUEST_LIST) + MUQUEST_MAX_LIST * sizeof(PMSG_MUQUEST_LIST_ENTRY) + 4];
	PMSG_MUQUEST_LIST * lpMsg = (PMSG_MUQUEST_LIST *)btBuf;
	PMSG_MUQUEST_LIST_ENTRY * lpEntry = (PMSG_MUQUEST_LIST_ENTRY *)&btBuf[sizeof(PMSG_MUQUEST_LIST)];
	int iCount = 0;

	memset(btBuf, 0, sizeof(btBuf));

	for (std::map<WORD, MUQUEST_USER>::iterator it = lpObj->m_PlayerData->m_mapMuQuest.begin(); it != lpObj->m_PlayerData->m_mapMuQuest.end() && iCount < MUQUEST_MAX_LIST; it++)
	{
		MUQUEST_INFO * lpInfo = this->GetInfo(it->first);

		if (lpInfo == NULL || it->second.btState != MUQUEST_STATE_ACTIVE)
		{
			continue;
		}

		BYTE btState = this->IsCompleted(lpObj, &it->second, lpInfo) == true ? 2 : 1;

		lpEntry[iCount].wChapter = lpInfo->btChapter;
		lpEntry[iCount].wIndex = lpInfo->wIndex;
		lpEntry[iCount].wObjective = it->second.wObjective;
		lpEntry[iCount].btState = btState;
		lpEntry[iCount].btFlag = 1;
		iCount++;
	}

	int iSize = sizeof(PMSG_MUQUEST_LIST) + iCount * sizeof(PMSG_MUQUEST_LIST_ENTRY) + 4;
	lpMsg->wCount = iCount;
	PHeadSubSetB(btBuf, 0xF6, 0x70, iSize);
	IOCP.DataSend(aIndex, btBuf, iSize);
}

void CMuQuest::GDReqLoad(int aIndex)
{
	if (g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE || ObjectMaxRange(aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER || lpObj->m_PlayerData->m_bMuQuestLoaded == true)
	{
		return;
	}

	SDHP_REQ_MUQUEST_LOAD pMsg;

	PHeadSubSetB((LPBYTE)&pMsg, 0xF6, 0x00, sizeof(pMsg));
	pMsg.aIndex = aIndex;
	pMsg.iDBNumber = lpObj->m_PlayerData->m_iCharacterDbNumber;	// S22: the procedures key on the character id, not the account (DBNumber)
	wsDataCli.DataSend((char *)&pMsg, sizeof(pMsg));
}

// S22 IGC.GameServer_R_dump.exe, sub_14045A940 (MuQuestNew.cpp): C2:F6:00 load.
// Local correction: validate the existing DS identity echo, session and rows before replacing progress.
void CMuQuest::DGAnsLoad(LPBYTE aRecv)
{
	if (aRecv == NULL || aRecv[0] != 0xC2)
	{
		return;
	}

	int iSize = MAKE_NUMBERW(aRecv[1], aRecv[2]);

	if (iSize < sizeof(SDHP_ANS_MUQUEST_LOAD))
	{
		return;
	}

	SDHP_ANS_MUQUEST_LOAD * lpMsg = (SDHP_ANS_MUQUEST_LOAD *)aRecv;
	int aIndex = lpMsg->aIndex;
	int iCount = lpMsg->iCount;

	if (lpMsg->h.headcode != 0xF6 || lpMsg->h.subcode != 0x00 || iCount < 0 || iCount > 500 ||
		iCount > (iSize - sizeof(*lpMsg)) / sizeof(SDHP_MUQUEST_ENTRY))
	{
		return;
	}

	if (g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE || ObjectMaxRange(aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER || lpObj->Connected != PLAYER_PLAYING || lpObj->m_PlayerData == NULL ||
		lpObj->m_PlayerData->m_iCharacterDbNumber != lpMsg->iDBNumber || lpObj->m_PlayerData->m_bMuQuestLoaded == true)
	{
		return;
	}

	lpObj->m_PlayerData->m_mapMuQuest.clear();

	SDHP_MUQUEST_ENTRY * lpEntry = (SDHP_MUQUEST_ENTRY *)&aRecv[sizeof(SDHP_ANS_MUQUEST_LOAD)];

	for (int i = 0; i < iCount; i++)
	{
		MUQUEST_USER Quest;

		Quest.wIndex = lpEntry[i].wIndex;
		Quest.btState = lpEntry[i].btState;
		Quest.wObjective = lpEntry[i].wObjective;
		Quest.i64Date = lpEntry[i].i64Date;
		Quest.bChanged = false;

		lpObj->m_PlayerData->m_mapMuQuest[Quest.wIndex] = Quest;
	}

	lpObj->m_PlayerData->m_bMuQuestLoaded = true;
	this->GCQuestList(aIndex);
	this->StartLevelQuests(lpObj);

	g_Log.Add("[MuQuest][%s][%s] Load Quest Info [Count:%d]", lpObj->AccountID, lpObj->Name, lpObj->m_PlayerData->m_mapMuQuest.size());
}

// C2 F6:01
void CMuQuest::GDReqSave(int aIndex)
{
	if (g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE || ObjectMaxRange(aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER || lpObj->m_PlayerData->m_bMuQuestLoaded == false)
	{
		return;
	}

	static BYTE btBuf[sizeof(SDHP_REQ_MUQUEST_SAVE) + sizeof(SDHP_MUQUEST_ENTRY) * 500];
	SDHP_REQ_MUQUEST_SAVE * lpMsg = (SDHP_REQ_MUQUEST_SAVE *)btBuf;
	SDHP_MUQUEST_ENTRY * lpEntry = (SDHP_MUQUEST_ENTRY *)&btBuf[sizeof(SDHP_REQ_MUQUEST_SAVE)];
	int iCount = 0;

	for (std::map<WORD, MUQUEST_USER>::iterator it = lpObj->m_PlayerData->m_mapMuQuest.begin(); it != lpObj->m_PlayerData->m_mapMuQuest.end() && iCount < 500; it++)
	{
		if (it->second.bChanged == false)
		{
			continue;
		}

		it->second.bChanged = false;
		lpEntry[iCount].wIndex = it->second.wIndex;
		lpEntry[iCount].btState = it->second.btState;
		lpEntry[iCount].btPad = 0;
		lpEntry[iCount].wObjective = it->second.wObjective;
		lpEntry[iCount].wPad = 0;
		lpEntry[iCount].i64Date = it->second.i64Date;
		iCount++;
	}

	if (iCount == 0)
	{
		return;
	}

	int iSize = sizeof(SDHP_REQ_MUQUEST_SAVE) + sizeof(SDHP_MUQUEST_ENTRY) * iCount;
	PHeadSubSetW(btBuf, 0xF6, 0x01, iSize);
	lpMsg->iDBNumber = lpObj->m_PlayerData->m_iCharacterDbNumber;	// S22: character id
	lpMsg->iCount = iCount;
	wsDataCli.DataSend((char *)btBuf, iSize);
}

void CMuQuest::GDReqDelete(LPOBJ lpObj, WORD wIndex)
{
	SDHP_REQ_MUQUEST_DELETE pMsg;

	PHeadSubSetB((LPBYTE)&pMsg, 0xF6, 0x02, sizeof(pMsg));
	pMsg.iDBNumber = lpObj->m_PlayerData->m_iCharacterDbNumber;	// S22: the procedures key on the character id, not the account (DBNumber)
	pMsg.wIndex = wIndex;
	pMsg.wReserved = 0;
	wsDataCli.DataSend((char *)&pMsg, sizeof(pMsg));
}

void CMuQuest::StartLevelQuests(LPOBJ lpObj)
{
	if (g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE || lpObj->m_PlayerData->m_bMuQuestLoaded == false)
	{
		return;
	}

	int iLevel = lpObj->Level + lpObj->m_PlayerData->MasterLevel;

	for (std::map<WORD, MUQUEST_INFO>::iterator it = this->m_mapInfo.begin(); it != this->m_mapInfo.end(); it++)
	{
		MUQUEST_INFO * lpInfo = &it->second;

		if (lpInfo->btStartType != 1 || iLevel < lpInfo->wStartSubType || this->GetUserQuest(lpObj, lpInfo->wIndex) != NULL)
		{
			continue;
		}

		if (this->CheckRequirements(lpObj, lpInfo) == false || this->GetUserChapterQuest(lpObj, lpInfo->btChapter) != NULL)
		{
			continue;
		}

		this->AddUserQuest(lpObj, lpInfo->wIndex);

		PMSG_MUQUEST_START pMsg;

		PHeadSubSetB((LPBYTE)&pMsg, 0xF6, 0x6F, sizeof(pMsg));
		pMsg.wChapter = lpInfo->btChapter;
		pMsg.wIndex = lpInfo->wIndex;
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, sizeof(pMsg));
	}
}

void CMuQuest::CGReqNpcTalkList(LPBYTE aRecv, int aIndex)	// dump 14045B430
{
	if (ObjectMaxRange(aIndex) == false || gObj[aIndex].Type != OBJ_USER || gObjIsConnected(aIndex) == FALSE || gObj[aIndex].CloseType != -1)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	PMSG_MUQUEST_NPC * lpMsg = (PMSG_MUQUEST_NPC *)aRecv;

	if (this->CheckNpcTalk(lpObj, lpMsg->wNpcClass) == false)
	{
		return;
	}

	BYTE btBuf[sizeof(PMSG_MUQUEST_LIST) + MUQUEST_MAX_NPC_LIST * sizeof(PMSG_MUQUEST_NPC_ENTRY) + 4];
	PMSG_MUQUEST_LIST * lpList = (PMSG_MUQUEST_LIST *)btBuf;
	PMSG_MUQUEST_NPC_ENTRY * lpEntry = (PMSG_MUQUEST_NPC_ENTRY *)&btBuf[sizeof(PMSG_MUQUEST_LIST)];
	int iCount = 0;
	int iLastChapter = -1;

	memset(btBuf, 0, sizeof(btBuf));

	for (std::map<WORD, MUQUEST_INFO>::iterator it = this->m_mapInfo.begin(); it != this->m_mapInfo.end() && iCount < MUQUEST_MAX_NPC_LIST; it++)
	{
		MUQUEST_INFO * lpInfo = &it->second;

		if (lpInfo->btStartType != 2 || lpInfo->wStartSubType != lpMsg->wNpcClass)
		{
			continue;
		}

		MUQUEST_USER * lpQuest = this->GetUserQuest(lpObj, lpInfo->wIndex);

		if (lpQuest != NULL ? lpQuest->btState != MUQUEST_STATE_ACTIVE : this->CheckRequirements(lpObj, lpInfo) == false)
		{
			continue;
		}

		if (lpInfo->btChapter == iLastChapter)	// one quest per chapter
		{
			continue;
		}

		MUQUEST_USER * lpChapter = this->GetUserChapterQuest(lpObj, lpInfo->btChapter);

		if (lpChapter != NULL && lpChapter->wIndex != lpInfo->wIndex)
		{
			continue;
		}

		lpEntry[iCount].wChapter = lpInfo->btChapter;
		lpEntry[iCount].wIndex = lpInfo->wIndex;
		lpEntry[iCount].btState = lpQuest != NULL ? (this->IsCompleted(lpObj, lpQuest, lpInfo) == true ? 2 : 1) : 0;
		lpEntry[iCount].btReserved = 0;
		iCount++;
		iLastChapter = lpInfo->btChapter;
	}

	int iSize = sizeof(PMSG_MUQUEST_LIST) + iCount * sizeof(PMSG_MUQUEST_NPC_ENTRY) + 4;
	lpList->wCount = iCount;
	PHeadSubSetB(btBuf, 0xF6, 0x71, iSize);
	IOCP.DataSend(aIndex, btBuf, iSize);

	g_Log.Add("[MuQuest][%s][%s] Send Quest NPCTalk List Count[%d]", lpObj->AccountID, lpObj->Name, iCount);
}

void CMuQuest::CGReqAccept(LPBYTE aRecv, int aIndex)	// dump 14045B7C0
{
	if (ObjectMaxRange(aIndex) == false || gObj[aIndex].Type != OBJ_USER || gObjIsConnected(aIndex) == FALSE || gObj[aIndex].CloseType != -1)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	PMSG_MUQUEST_QUEST * lpMsg = (PMSG_MUQUEST_QUEST *)aRecv;
	MUQUEST_INFO * lpInfo = this->GetInfo(lpMsg->wIndex);

	if (lpInfo == NULL)
	{
		g_Log.Add("[MuQuest][Error][%s][%s] Unknown Quest to Accept [%d-%d]", lpObj->AccountID, lpObj->Name, lpMsg->wChapter, lpMsg->wIndex);
		return;
	}

	if (lpInfo->btChapter != lpMsg->wChapter)
	{
		g_Log.Add("[MuQuest][Error][%s][%s] Accept Chapter Mismatch [%d/%d][%d]", lpObj->AccountID, lpObj->Name, lpInfo->btChapter, lpMsg->wChapter, lpMsg->wIndex);
		return;
	}

	if (this->GetUserQuest(lpObj, lpInfo->wIndex) != NULL)
	{
		g_Log.Add("[MuQuest][Error][%s][%s] User already have accepted Quest [%d-%d]", lpObj->AccountID, lpObj->Name, lpMsg->wChapter, lpMsg->wIndex);
		return;
	}

	if (this->CheckRequirements(lpObj, lpInfo) == false)
	{
		g_Log.Add("[MuQuest][Error][%s][%s] Quest requirements not meet [%d-%d]", lpObj->AccountID, lpObj->Name, lpMsg->wChapter, lpMsg->wIndex);
		return;
	}

	if (lpObj->m_PlayerData->Money < lpInfo->iZen)
	{
		g_Log.Add("[MuQuest][%s][%s] Not enough money to accept Quest [%d-%d][Money:%d]", lpObj->AccountID, lpObj->Name, lpMsg->wChapter, lpMsg->wIndex, lpInfo->iZen);
		this->GCResult(aIndex, 0x72, lpInfo, 1);
		return;
	}

	lpObj->m_PlayerData->Money -= lpInfo->iZen;
	GSProtocol.GCMoneySend(aIndex, lpObj->m_PlayerData->Money);

	this->AddUserQuest(lpObj, lpInfo->wIndex);
	this->GCResult(aIndex, 0x72, lpInfo, 0);
	this->GDReqSave(aIndex);

	g_Log.Add("[MuQuest][%s][%s] Accept Quest [%d-%d][Money:%d]", lpObj->AccountID, lpObj->Name, lpMsg->wChapter, lpMsg->wIndex, lpInfo->iZen);
}

void CMuQuest::CGReqGiveUp(LPBYTE aRecv, int aIndex)	// dump 14045BA60
{
	if (ObjectMaxRange(aIndex) == false || gObj[aIndex].Type != OBJ_USER || gObjIsConnected(aIndex) == FALSE || gObj[aIndex].CloseType != -1)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	PMSG_MUQUEST_QUEST * lpMsg = (PMSG_MUQUEST_QUEST *)aRecv;

	if (this->m_bAllowGiveUp == false)
	{
		MsgOutput(aIndex, Lang.GetText(gObj[aIndex].m_iLangID,844));
		return;
	}

	MUQUEST_INFO * lpInfo = this->GetInfo(lpMsg->wIndex);

	if (lpInfo == NULL)
	{
		g_Log.Add("[MuQuest][Error][%s][%s] Unknown Quest to GiveUp [%d-%d]", lpObj->AccountID, lpObj->Name, lpMsg->wChapter, lpMsg->wIndex);
		return;
	}

	if (lpInfo->btChapter != lpMsg->wChapter)
	{
		g_Log.Add("[MuQuest][Error][%s][%s] GiveUp Chapter Mismatch [%d/%d][%d]", lpObj->AccountID, lpObj->Name, lpInfo->btChapter, lpMsg->wChapter, lpMsg->wIndex);
		return;
	}

	MUQUEST_USER * lpQuest = this->GetUserQuest(lpObj, lpInfo->wIndex);

	if (lpQuest == NULL)
	{
		this->GCResult(aIndex, 0x73, lpInfo, 1);
		return;
	}

	if (lpQuest->btState == MUQUEST_STATE_ACTIVE)
	{
		lpQuest->btState = MUQUEST_STATE_GIVEUP;
		lpQuest->bChanged = true;

		if (lpInfo->btRepeatCycle == 0xFF)
		{
			this->DeleteUserQuest(lpObj, lpInfo->wIndex);
		}
	}

	this->GCResult(aIndex, 0x73, lpInfo, 0);
	this->GDReqSave(aIndex);
}

void CMuQuest::CGReqComplete(LPBYTE aRecv, int aIndex)	// dump 14045BC20
{
	if (ObjectMaxRange(aIndex) == false || gObj[aIndex].Type != OBJ_USER || gObjIsConnected(aIndex) == FALSE || gObj[aIndex].CloseType != -1)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	PMSG_MUQUEST_COMPLETE * lpMsg = (PMSG_MUQUEST_COMPLETE *)aRecv;
	MUQUEST_INFO * lpInfo = this->GetInfo(lpMsg->wIndex);

	if (lpInfo == NULL)
	{
		g_Log.Add("[MuQuest][Error][%s][%s] Unknown Quest to Complete [%d-%d]", lpObj->AccountID, lpObj->Name, lpMsg->wChapter, lpMsg->wIndex);
		return;
	}

	if (lpInfo->btChapter != lpMsg->wChapter)
	{
		g_Log.Add("[MuQuest][Error][%s][%s] Complete Chapter Mismatch [%d/%d][%d]", lpObj->AccountID, lpObj->Name, lpInfo->btChapter, lpMsg->wChapter, lpMsg->wIndex);
		return;
	}

	if (lpInfo->btStartType == 2 && this->CheckNpcTalk(lpObj, lpMsg->wNpcClass) == false)
	{
		g_Log.Add("[ANTI-HACK][MuQuest][%s][%s] Trying to Complete Quest without NPC Talk", lpObj->AccountID, lpObj->Name);
		return;
	}

	MUQUEST_USER * lpQuest = this->GetUserQuest(lpObj, lpInfo->wIndex);

	if (lpQuest == NULL)
	{
		g_Log.Add("[ANTI-HACK][MuQuest][%s][%s] Trying to Complete not Existing Quest [%d-%d]", lpObj->AccountID, lpObj->Name, lpMsg->wChapter, lpMsg->wIndex);
		return;
	}

	if (lpQuest->btState != MUQUEST_STATE_ACTIVE)
	{
		g_Log.Add("[ANTI-HACK][MuQuest][%s][%s] Trying to Complete not active Quest [%d-%d]", lpObj->AccountID, lpObj->Name, lpMsg->wChapter, lpMsg->wIndex);
		return;
	}

	if (this->IsCompleted(lpObj, lpQuest, lpInfo) == false)
	{
		g_Log.Add("[MuQuest][Error][%s][%s] Quest requirements not completed [%d-%d]", lpObj->AccountID, lpObj->Name, lpMsg->wChapter, lpMsg->wIndex);
		this->GCResult(aIndex, 0x74, lpInfo, 4);
		return;
	}

	int iResult = this->GiveReward(lpObj, lpInfo);

	if (iResult == 0)
	{
		if (lpInfo->btQuestKind == MUQUEST_KIND_ITEM)
		{
			gObjDeleteItemOverlapCount(lpObj, ITEMGET(lpInfo->sQuestType, lpInfo->sQuestSubType), lpInfo->sTargetCount);
		}

		if (lpInfo->btRepeatCycle == 0xFF)
		{
			this->DeleteUserQuest(lpObj, lpInfo->wIndex);
		}
		else
		{
			lpQuest->btState = MUQUEST_STATE_COMPLETED;
			lpQuest->i64Date = time(NULL);	// the repeat cycle (CheckRepeatCycle) counts from the completion
			lpQuest->bChanged = true;
		}
	}

	g_Log.Add("[MuQuest][%s][%s] Quest [%d-%d] Completed Result:[%d]", lpObj->AccountID, lpObj->Name, lpInfo->btChapter, lpInfo->wIndex, iResult);
	this->GCResult(aIndex, 0x74, lpInfo, iResult);

	if (iResult == 0)
	{
		this->StartLevelQuests(lpObj);
		this->GDReqSave(aIndex);
	}
}

// 0 ok, 1 too much zen, 2 no inventory space
int CMuQuest::GiveReward(LPOBJ lpObj, MUQUEST_INFO * lpInfo)
{
	// S22 IGC.GameServer_R_dump.exe sub_14045EFB0 / sub_14045F130: the reward items are placed together on a copy of the
	// inventory map (one cell set per item), so the rewards must fit all at once, not each one alone
	BYTE TempInventoryMap[INVENTORY_MAP_SIZE];

	memcpy(TempInventoryMap, lpObj->pInventoryMap, INVENTORY_MAP_SIZE);

	for (int i = 0; i < MUQUEST_REWARD_ITEM; i++)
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
			if (gObjLevelUp(lpObj, iExp, -1, "MuQuest") == true)
			{
				GSProtocol.GCKillPlayerMasterExpSend(lpObj->m_Index, -1, iExp, 0, 0);
			}
		}
		else
		{
			if (gObjLevelUp(lpObj, iExp, -1, "MuQuest") == true)
			{
				GSProtocol.GCKillPlayerExpSend(lpObj->m_Index, -1, iExp, 0, 0);
			}
		}

		g_Log.Add("[MuQuest] Reward Exp [%s][%s] Exp[%I64d] Chapter[%d] ID[%d]", lpObj->AccountID, lpObj->Name, iExp, lpInfo->btChapter, lpInfo->wIndex);
	}

	if (lpInfo->sRewardGensPoint > 0 && g_GensSystem.GetGensInfluence(lpObj) > 0)
	{
		g_GensSystem.AddContributePoint(lpObj, lpInfo->sRewardGensPoint);
		g_Log.Add("[MuQuest] Reward Contirbute Point [%s][%s] Point[%d]", lpObj->AccountID, lpObj->Name, lpInfo->sRewardGensPoint);
	}

	for (int i = 0; i < MUQUEST_REWARD_ITEM; i++)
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

		g_Log.Add("[MuQuest] Reward Item [%s][%s] Chapter[%d] ID[%d] Name[%s] Type[%d] Level[%d] Count[%d]", lpObj->AccountID, lpObj->Name,
			lpInfo->btChapter, lpInfo->wIndex, ItemAttribute[iItem].Name, iItem, lpInfo->btRewardItemLevel[i], iCount);
	}

	return 0;
}

void CMuQuest::CGReqReachTarget(LPBYTE aRecv, int aIndex)	// dump 14045C010
{
	if (ObjectMaxRange(aIndex) == false || gObj[aIndex].Type != OBJ_USER || gObjIsConnected(aIndex) == FALSE || gObj[aIndex].CloseType != -1)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	PMSG_MUQUEST_QUEST * lpMsg = (PMSG_MUQUEST_QUEST *)aRecv;
	MUQUEST_INFO * lpInfo = this->GetInfo(lpMsg->wIndex);

	if (lpInfo == NULL || lpInfo->btChapter != lpMsg->wChapter)
	{
		g_Log.Add("[MuQuest][Error][%s][%s] Unknown Quest to ReachTarget [%d-%d]", lpObj->AccountID, lpObj->Name, lpMsg->wChapter, lpMsg->wIndex);
		return;
	}

	MUQUEST_USER * lpQuest = this->GetUserQuest(lpObj, lpInfo->wIndex);

	if (lpQuest == NULL || lpQuest->btState != MUQUEST_STATE_ACTIVE)
	{
		g_Log.Add("[ANTI-HACK][MuQuest][%s][%s] Trying to ReachTarget not active Quest [%d-%d]", lpObj->AccountID, lpObj->Name, lpMsg->wChapter, lpMsg->wIndex);
		return;
	}

	if (lpInfo->btQuestKind != MUQUEST_KIND_REACH)
	{
		g_Log.Add("[MuQuest][Error][%s][%s] Invalid Quest Objective to ReachTarget [%d-%d][%d]", lpObj->AccountID, lpObj->Name, lpMsg->wChapter, lpMsg->wIndex, lpInfo->btQuestKind);
		return;
	}

	if (lpInfo->sMapNumber != lpObj->MapNumber || lpInfo->btX != lpObj->X || lpInfo->btY != lpObj->Y)
	{
		g_Log.Add("[ANTI-HACK][MuQuest][%s][%s] Trying to ReachTarget on Invalid Position [%d-%d]", lpObj->AccountID, lpObj->Name, lpMsg->wChapter, lpMsg->wIndex);
		return;
	}

	g_Log.Add("[MuQuest][%s][%s] Reach Quest Target [%d-%d]", lpObj->AccountID, lpObj->Name, lpMsg->wChapter, lpMsg->wIndex);
	this->Event(aIndex, -1, MUQUEST_KIND_REACH, 0);
}

void CMuQuest::CGReqInfo(LPBYTE aRecv, int aIndex)	// dump 14045C230
{
	if (ObjectMaxRange(aIndex) == false || gObj[aIndex].Type != OBJ_USER || gObjIsConnected(aIndex) == FALSE || gObj[aIndex].CloseType != -1)
	{
		return;
	}

	PMSG_MUQUEST_QUEST * lpMsg = (PMSG_MUQUEST_QUEST *)aRecv;
	MUQUEST_INFO * lpInfo = this->GetInfo(lpMsg->wIndex);

	if (lpInfo == NULL || lpInfo->btChapter != lpMsg->wChapter)
	{
		g_Log.Add("[MuQuest][Error][%s][%s] Unknown Quest to GetInfo [%d-%d]", gObj[aIndex].AccountID, gObj[aIndex].Name, lpMsg->wChapter, lpMsg->wIndex);
		return;
	}

	this->GCQuestInfo(aIndex, lpInfo->wIndex);
}

void CMuQuest::CGReqMove(LPBYTE aRecv, int aIndex)	// dump 14045C350
{
	if (ObjectMaxRange(aIndex) == false || gObj[aIndex].Type != OBJ_USER || gObjIsConnected(aIndex) == FALSE || gObj[aIndex].CloseType != -1)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	PMSG_MUQUEST_QUEST * lpMsg = (PMSG_MUQUEST_QUEST *)aRecv;
	MUQUEST_INFO * lpInfo = this->GetInfo(lpMsg->wIndex);

	if (lpInfo == NULL || lpInfo->btChapter != lpMsg->wChapter)
	{
		g_Log.Add("[MuQuest][Error][%s][%s] Unknown Quest to Move [%d-%d]", lpObj->AccountID, lpObj->Name, lpMsg->wChapter, lpMsg->wIndex);
		return;
	}

	MUQUEST_USER * lpQuest = this->GetUserQuest(lpObj, lpInfo->wIndex);

	if (lpQuest == NULL || lpQuest->btState != MUQUEST_STATE_ACTIVE)
	{
		g_Log.Add("[ANTI-HACK][MuQuest][%s][%s] Trying to Move not active Quest [%d-%d]", lpObj->AccountID, lpObj->Name, lpMsg->wChapter, lpMsg->wIndex);
		return;
	}

	if (lpObj->Teleport != 0 || lpObj->m_bMapSvrMoveReq == true)
	{
		return;
	}

	if (gObjMoveGate(aIndex, lpInfo->sGateNumber) == TRUE)
	{
		lpObj->m_PlayerData->m_wMuQuestMove = lpInfo->wIndex;
		return;
	}

	PMSG_MUQUEST_MOVE_FAIL pMsg;

	PHeadSubSetB((LPBYTE)&pMsg, 0xF6, 0x81, sizeof(pMsg));
	pMsg.wMapNumber = lpInfo->sMapNumber;
	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

void CMuQuest::CGReqGoToNpc(LPBYTE aRecv, int aIndex)	// dump 14045C550
{
	if (ObjectMaxRange(aIndex) == false || gObj[aIndex].Type != OBJ_USER || gObjIsConnected(aIndex) == FALSE || gObj[aIndex].CloseType != -1)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	PMSG_MUQUEST_QUEST * lpMsg = (PMSG_MUQUEST_QUEST *)aRecv;
	MUQUEST_INFO * lpInfo = this->GetInfo(lpMsg->wIndex);

	if (lpInfo == NULL || lpInfo->btChapter != lpMsg->wChapter)
	{
		g_Log.Add("[MuQuest][Error][%s][%s] Unknown Quest to GoToNPC [%d-%d]", lpObj->AccountID, lpObj->Name, lpMsg->wChapter, lpMsg->wIndex);
		return;
	}

	MUQUEST_USER * lpQuest = this->GetUserQuest(lpObj, lpInfo->wIndex);

	if (lpQuest == NULL || lpQuest->btState != MUQUEST_STATE_ACTIVE)
	{
		g_Log.Add("[ANTI-HACK][MuQuest][%s][%s] Trying to GoToNPC not active Quest [%d-%d]", lpObj->AccountID, lpObj->Name, lpMsg->wChapter, lpMsg->wIndex);
		return;
	}

	if (lpQuest->wObjective < lpInfo->sTargetCount)
	{
		g_Log.Add("[ANTI-HACK][MuQuest][%s][%s] GoToNPC Objective not finished [%d-%d]", lpObj->AccountID, lpObj->Name, lpMsg->wChapter, lpMsg->wIndex);
		return;
	}

	for (std::vector<MUQUEST_NPC_MOVE>::iterator it = this->m_vtNpcMove.begin(); it != this->m_vtNpcMove.end(); it++)
	{
		if (it->wNpcClass != lpInfo->wStartSubType || lpObj->Class < 0 || lpObj->Class >= MUQUEST_CLASS_COUNT || it->btClass[lpObj->Class] == 0)
		{
			continue;
		}

		// dump 14045F71C..14045F737: for Zyro (568) only the entries of the map where Zyro is now (14046FFC0); no position at all
		// ends the search
		if (it->wNpcClass == 568)
		{
			QuestNPCTeleportPos Pos;
			Pos.mapnum = -1;

			if (gQuestExpNpcTeleport.GetCurrentPos(Pos) == false)
			{
				break;
			}

			if (Pos.mapnum != it->wMapNumber)
			{
				continue;
			}
		}

		for (int n = 0; n < 100; n++)
		{
			int x = it->btStartX + (it->btEndX > it->btStartX ? rand() % (it->btEndX - it->btStartX) : 0);
			int y = it->btStartY + (it->btEndY > it->btStartY ? rand() % (it->btEndY - it->btStartY) : 0);

			if ((MapC[it->wMapNumber].GetAttr(x, y) & 0x0C) == 0)
			{
				g_Log.Add("[MuQuest][%s][%s] Use GoToNPC Function [%d-%d]", lpObj->AccountID, lpObj->Name, lpInfo->btChapter, lpInfo->wIndex);
				gObjTeleport(aIndex, it->wMapNumber, x, y);
				return;
			}
		}
	}

	g_Log.Add("[MuQuest][Error][%s][%s] GoToNPC Position Not Found [%d-%d][%d][%d]", lpObj->AccountID, lpObj->Name, lpMsg->wChapter, lpMsg->wIndex, lpInfo->wStartSubType, lpObj->Class);
}

void CMuQuest::CGReqItemUpdate(LPBYTE aRecv, int aIndex)	// dump 14045C800
{
	if (ObjectMaxRange(aIndex) == false || gObj[aIndex].Type != OBJ_USER || gObjIsConnected(aIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	PMSG_MUQUEST_QUEST * lpMsg = (PMSG_MUQUEST_QUEST *)aRecv;

	if (lpMsg->wChapter == 0xFFFF)
	{
		g_Log.Add("[MuQuest][Error][%s][%s] ObjectiveItemUpdate Chapter Invalid [%d]", lpObj->AccountID, lpObj->Name, 0xFFFF);
		return;
	}

	for (std::map<WORD, MUQUEST_USER>::iterator it = lpObj->m_PlayerData->m_mapMuQuest.begin(); it != lpObj->m_PlayerData->m_mapMuQuest.end(); it++)
	{
		MUQUEST_INFO * lpInfo = this->GetInfo(it->first);

		if (lpInfo == NULL || it->second.btState != MUQUEST_STATE_ACTIVE || lpInfo->btChapter != lpMsg->wChapter || lpInfo->btQuestKind != MUQUEST_KIND_ITEM)
		{
			continue;
		}

		int iCount = gObjGetItemOverlapCount(lpObj, ITEMGET(lpInfo->sQuestType, lpInfo->sQuestSubType));
		it->second.wObjective = iCount > lpInfo->sTargetCount ? lpInfo->sTargetCount : iCount;
		it->second.bChanged = true;
		this->GCQuestInfo(aIndex, it->first);
	}
}

bool CMuQuest::CanPickUpQuestItem(int aIndex, int iItemCode)
{
	LPOBJ lpObj = &gObj[aIndex];

	for (std::map<WORD, MUQUEST_USER>::iterator it = lpObj->m_PlayerData->m_mapMuQuest.begin(); it != lpObj->m_PlayerData->m_mapMuQuest.end(); it++)
	{
		MUQUEST_INFO * lpInfo = this->GetInfo(it->first);

		if (lpInfo != NULL && it->second.btState == MUQUEST_STATE_ACTIVE && lpInfo->btQuestKind == MUQUEST_KIND_ITEM &&
			ITEMGET(lpInfo->sQuestType, lpInfo->sQuestSubType) == iItemCode && gObjGetItemOverlapCount(lpObj, iItemCode) < lpInfo->sTargetCount)
		{
			g_Log.Add("[MuQuest] QuestItem Get:[%s] [%s][%s] ItemNum[%d]", ItemAttribute[iItemCode].Name, lpObj->AccountID, lpObj->Name, iItemCode);
			return true;
		}
	}

	return false;
}

// S22 IGC.GameServer_R_dump.exe sub_14045E1A0: every active item objective (QuestKind 1) of that item takes the count in the
// inventory (gObjGetItemOverlapCount, at most TargetCount), is marked to save and is sent (F6:75). Callers: CGItemDropRequest
// 1405D6E7F, CGItemGetRequest and CGInventoryItemMove
void CMuQuest::InventoryItemChange(int aIndex, int iItemCode)
{
	if (ObjectMaxRange(aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER)
	{
		return;
	}

	for (std::map<WORD, MUQUEST_USER>::iterator it = lpObj->m_PlayerData->m_mapMuQuest.begin(); it != lpObj->m_PlayerData->m_mapMuQuest.end(); it++)
	{
		if (it->second.btState != MUQUEST_STATE_ACTIVE)
		{
			continue;
		}

		MUQUEST_INFO * lpInfo = this->GetInfo(it->first);

		if (lpInfo == NULL || lpInfo->btQuestKind != MUQUEST_KIND_ITEM || ITEMGET(lpInfo->sQuestType, lpInfo->sQuestSubType) != iItemCode)
		{
			continue;
		}

		int iCount = gObjGetItemOverlapCount(lpObj, iItemCode);

		it->second.wObjective = iCount > lpInfo->sTargetCount ? lpInfo->sTargetCount : iCount;
		it->second.bChanged = true;
		this->GCQuestInfo(aIndex, lpInfo->wIndex);
	}
}

// S22 IGC.GameServer_R_dump.exe sub_14045DF70 (gObjMonsterStateProc 1404289E5): the MuQuest item drop of the killed monster
// Local port correction: 14045E126/14045E13B/14045E147 use the requesting user map/X/Y, not the monster position.
bool CMuQuest::MonsterItemDrop(LPOBJ lpUser, LPOBJ lpMonster)
{
	if (lpUser->Type != OBJ_USER)
	{
		return false;
	}

	int iOwner = gObjMonsterTopHitDamageUser(lpMonster);

	if (iOwner == -1)
	{
		return false;
	}

	for (std::map<WORD, MUQUEST_USER>::iterator it = lpUser->m_PlayerData->m_mapMuQuest.begin(); it != lpUser->m_PlayerData->m_mapMuQuest.end(); it++)
	{
		MUQUEST_INFO * lpInfo = this->GetInfo(it->first);

		if (lpInfo == NULL || it->second.btState != MUQUEST_STATE_ACTIVE || lpInfo->btQuestKind != MUQUEST_KIND_ITEM || lpInfo->sMonsterClass == -1)
		{
			continue;
		}

		if ((lpInfo->sMapNumber == -1 || lpInfo->sMapNumber == lpMonster->MapNumber) && lpInfo->sMonsterClass == lpMonster->Class && (rand() % 10000) + 1 <= lpInfo->sDropRate)
		{
			int iItem = ITEMGET(lpInfo->sQuestType, lpInfo->sQuestSubType);

			ItemSerialCreateSend(lpUser->m_Index, GetItemCreateMapNumber(lpUser->MapNumber), lpUser->X, lpUser->Y, iItem, 0, 0, 0, 0, 0, iOwner, 0, 0, 0, 0, 0);
			g_Log.Add("[MuQuest] Monster Kill MuQuest Item Drop - MonsterName[%s]: [%s][%s] ItemNum[%d]", lpMonster->Name, lpUser->AccountID, lpUser->Name, iItem);
			return true;
		}
	}

	return false;
}

void CMuQuest::GensLeave(int aIndex)
{
	if (ObjectMaxRange(aIndex) == false || gObj[aIndex].Type != OBJ_USER)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	std::map<WORD, MUQUEST_USER>::iterator it = lpObj->m_PlayerData->m_mapMuQuest.begin();

	while (it != lpObj->m_PlayerData->m_mapMuQuest.end())
	{
		MUQUEST_INFO * lpInfo = this->GetInfo(it->first);

		if (lpInfo != NULL && it->second.btState == MUQUEST_STATE_ACTIVE && lpInfo->btGensCheck != -1)
		{
			WORD wIndex = it->first;

			it = lpObj->m_PlayerData->m_mapMuQuest.erase(it);
			this->GDReqDelete(lpObj, wIndex);
			this->GCResult(aIndex, 0x73, lpInfo, 0);
			continue;
		}

		it++;
	}
}

void CMuQuest::LevelUp(int aIndex)
{
	if (ObjectMaxRange(aIndex) == false || gObj[aIndex].Type != OBJ_USER)
	{
		return;
	}

	this->Event(aIndex, -1, MUQUEST_KIND_LEVEL, 0);
	this->StartLevelQuests(&gObj[aIndex]);
}

void CMuQuest::Event(int aIndex, int iTarget, int iKind, int iValue)
{
	if (ObjectMaxRange(aIndex) == false || gObj[aIndex].Type != OBJ_USER)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if ((iKind == MUQUEST_KIND_KILL_MONSTER || iKind == MUQUEST_KIND_KILL_ON_MAP) && lpObj->PartyNumber >= 0)	// party shares the kill
	{
		for (int i = 0; i < MAX_USER_IN_PARTY; i++)
		{
			int iMember = gParty.m_PartyS[lpObj->PartyNumber].Number[i];

			if (ObjectMaxRange(iMember) == true && gObj[iMember].Connected >= PLAYER_PLAYING && gObj[iMember].Live != FALSE && gObj[iMember].MapNumber == lpObj->MapNumber &&
				gObjCalDistance(lpObj, &gObj[iMember]) <= 9)	// dump 14045CA3C: alive members only
			{
				this->EventUser(iMember, iTarget, iKind, iValue);
			}
		}

		return;
	}

	this->EventUser(aIndex, iTarget, iKind, iValue);
}

void CMuQuest::EventUser(int aIndex, int iTarget, int iKind, int iValue)
{
	LPOBJ lpObj = &gObj[aIndex];

	for (std::map<WORD, MUQUEST_USER>::iterator it = lpObj->m_PlayerData->m_mapMuQuest.begin(); it != lpObj->m_PlayerData->m_mapMuQuest.end(); it++)
	{
		MUQUEST_USER & Quest = it->second;
		MUQUEST_INFO * lpInfo = this->GetInfo(it->first);

		if (lpInfo == NULL || Quest.btState != MUQUEST_STATE_ACTIVE || lpInfo->btQuestKind != iKind)
		{
			continue;
		}

		int iObjective = Quest.wObjective;

		switch (iKind)
		{
			case MUQUEST_KIND_KILL_MONSTER:
				if (ObjectMaxRange(iTarget) == false || gObj[iTarget].Class != lpInfo->sQuestType || iObjective >= lpInfo->sTargetCount) continue;
				iObjective++;
				break;
			case MUQUEST_KIND_KILL_ON_MAP:
				if (ObjectMaxRange(iTarget) == false || gObj[iTarget].MapNumber != lpInfo->sMapNumber || iObjective >= lpInfo->sTargetCount) continue;
				iObjective++;
				break;
			case MUQUEST_KIND_LEVEL:
			{
				int iLevel = lpObj->Level + lpObj->m_PlayerData->MasterLevel;
				if (iObjective >= lpInfo->sQuestType) continue;
				iObjective = iLevel > lpInfo->sQuestType ? lpInfo->sQuestType : iLevel;
				break;
			}
			case MUQUEST_KIND_REACH:
				if (lpInfo->sMapNumber != lpObj->MapNumber || lpInfo->btX != lpObj->X || lpInfo->btY != lpObj->Y || iObjective != 0) continue;
				iObjective = 1;
				break;
			case MUQUEST_KIND_TALK_NPC:
			{
				if (ObjectMaxRange(iTarget) == false || iObjective != 0) continue;

				int iNpc = gObj[iTarget].Class;
				bool bMatch = false;

				switch (lpInfo->btChapter)
				{
					case 1: case 2: bMatch = iNpc == 257; break;
					case 3: bMatch = iNpc == 719 || iNpc == 233; break;
					case 4: bMatch = iNpc == 720 || iNpc == 237; break;
					default: bMatch = iNpc == lpInfo->wStartSubType; break;
				}

				if (bMatch == false) continue;
				iObjective = 1;
				break;
			}
			case MUQUEST_KIND_DS_SCORE:
				if (iObjective >= lpInfo->sTargetCount || this->IsEventLevel(lpObj, lpInfo) == false) continue;
				iObjective += iValue;
				if (iObjective > lpInfo->sTargetCount) iObjective = lpInfo->sTargetCount;
				break;
			default:	// event objectives
				if (iObjective >= lpInfo->sTargetCount || this->IsEventLevel(lpObj, lpInfo) == false) continue;
				iObjective++;
				break;
		}

		Quest.wObjective = iObjective;
		Quest.bChanged = true;
		this->GCQuestInfo(aIndex, it->first);
	}
}
