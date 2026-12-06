//////////////////////////////////////////////////////////////////////
// AnniversaryEvent.cpp
#include "stdafx.h"
#include "AnniversaryEvent.h"
#include "user.h"
#include "TLog.h"
#include "configread.h"
#include "BuffEffect.h"
#include "BuffEffectSlot.h"
#include "GremoryCase.h"
#include "DSProtocol.h"
#include "GameMain.h"
#include "giocp.h"
#include "winutil.h"

CAnniversaryEvent g_AnniversaryEvent;

#pragma pack (1)
struct SDHP_ANNIVERSARY_REQ	// C1 7A:00 quests / 7A:02 rewards, 20 bytes
{
	PBMSG_HEAD2 h;
	int aIndex;	// 4
	char AccountID[MAX_ACCOUNT_LEN + 1];	// 8
	BYTE unk13;
};

struct SDHP_ANNIVERSARY_ENTRY	// 8 bytes: quest index + count, or reward level + state
{
	int iValue;
	int iData;
};

struct SDHP_ANNIVERSARY_ANS	// C2 7A:00 / 7A:02
{
	PWMSG_HEAD2 h;
	BYTE unk5[3];
	int aIndex;	// 8
	char AccountID[MAX_ACCOUNT_LEN + 1];	// C
	BYTE btCount;	// 17
};

struct SDHP_ANNIVERSARY_SAVE	// C2 7A:01 / 7A:03
{
	PWMSG_HEAD2 h;
	char AccountID[MAX_ACCOUNT_LEN + 1];	// 5
	BYTE btCount;	// 10
};

struct PMSG_ANNIVERSARY_QUEST_LIST	// C2 C3:40, PMSG_ANNIVERSARY_QUEST entries follow
{
	PWMSG_HEAD2 h;
	BYTE btCount;	// 5
};

struct PMSG_ANNIVERSARY_QUEST	// 12 bytes
{
	BYTE btQuest;	// 0
	BYTE btCompleted;	// 1
	BYTE btReserved[2];	// 2
	int iObjectiveType;	// 4
	int iCount;	// 8
};

struct PMSG_ANNIVERSARY_QUEST_PROGRESS	// C1 C3:24, 16 bytes
{
	PBMSG_HEAD2 h;
	BYTE btQuest;	// 4
	BYTE btReserved[3];	// 5
	int iCount;	// 8
	BYTE btReserved2[4];	// 12
};

struct PMSG_ANNIVERSARY_REWARD_LIST	// C1 C3:30, PMSG_ANNIVERSARY_REWARD entries follow
{
	PBMSG_HEAD2 h;
	BYTE btCount;	// 4
};

struct PMSG_ANNIVERSARY_REWARD	// 2 bytes
{
	BYTE btLevel;	// 0
	BYTE btState;	// 1: 0 to claim, 1 claimed, 0xFF locked
};
#pragma pack ()

static_assert(sizeof(PMSG_ANNIVERSARY_QUEST) == 12, "PMSG_ANNIVERSARY_QUEST");
static_assert(sizeof(PMSG_ANNIVERSARY_QUEST_PROGRESS) == 16, "PMSG_ANNIVERSARY_QUEST_PROGRESS");

static time_t AnniversaryReadDate(const char * szDate)
{
	int iYear = 0, iMonth = 0, iDay = 0, iHour = 0, iMinute = 0;

	if (sscanf(szDate, "%d-%d-%d %d:%d", &iYear, &iMonth, &iDay, &iHour, &iMinute) < 3)
	{
		return 0;
	}

	struct tm tmDate;
	memset(&tmDate, 0, sizeof(tmDate));
	tmDate.tm_year = iYear - 1900;
	tmDate.tm_mon = iMonth - 1;
	tmDate.tm_mday = iDay;
	tmDate.tm_hour = iHour;
	tmDate.tm_min = iMinute;
	tmDate.tm_isdst = -1;
	return mktime(&tmDate);
}

CAnniversaryEvent::CAnniversaryEvent()
{
	this->m_bEnable = false;
	this->m_iQuestCount = 0;
	this->m_tRewardStart = 0;
	this->m_tRewardEnd = 0;

	for (int i = 0; i < ANNIVERSARY_MAX_QUEST; i++)
	{
		this->m_Schedule[i].iIndex = -1;
		this->m_Quest[i].iIndex = -1;
	}

	for (int i = 0; i < ANNIVERSARY_MAX_LEVEL; i++)
	{
		this->m_Buff[i].iLevel = -1;
		this->m_Reward[i].iLevel = -1;
	}
}

CAnniversaryEvent::~CAnniversaryEvent()
{
}

// dump 1402BD720
void CAnniversaryEvent::Load(LPSTR szFile)
{
	this->m_bEnable = false;
	this->m_iQuestCount = 0;

	for (int i = 0; i < ANNIVERSARY_MAX_QUEST; i++)
	{
		this->m_Schedule[i].iIndex = -1;
		this->m_Quest[i].iIndex = -1;
	}

	for (int i = 0; i < ANNIVERSARY_MAX_LEVEL; i++)
	{
		this->m_Buff[i].iLevel = -1;
		this->m_Reward[i].iLevel = -1;
	}

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("[AnniversaryEvent] Error loading %s file [%s]", szFile, res.description());
		return;
	}

	pugi::xml_node main = file.child("AnniversaryEvent");
	bool bEnable = main.attribute("Enable").as_bool(false);

	for (pugi::xml_node quest = main.child("Schedule").child("Quest"); quest; quest = quest.next_sibling())
	{
		int iIndex = quest.attribute("Index").as_int(0);

		if (iIndex < 0 || iIndex >= ANNIVERSARY_MAX_QUEST)
		{
			continue;
		}

		this->m_Schedule[iIndex].iIndex = iIndex;
		this->m_Schedule[iIndex].tStart = AnniversaryReadDate(quest.attribute("StartDate").as_string(""));
		this->m_Schedule[iIndex].tEnd = AnniversaryReadDate(quest.attribute("EndDate").as_string(""));
		this->m_Schedule[iIndex].iCharacterLevel = quest.attribute("CharacterLevel").as_int(0);
	}

	for (pugi::xml_node quest = main.child("QuestList").child("Quest"); quest; quest = quest.next_sibling())
	{
		int iIndex = quest.attribute("Index").as_int(0);

		if (iIndex < 0 || iIndex >= ANNIVERSARY_MAX_QUEST)
		{
			g_Log.MsgBox("[AnniversaryEvent] Error - Invalid Quest Index [%d]", iIndex);
			return;
		}

		ANNIVERSARY_QUEST & Quest = this->m_Quest[iIndex];
		Quest.iIndex = iIndex;
		Quest.iObjectiveType = quest.attribute("ObjectiveType").as_int(0);
		Quest.iObjectiveCount = quest.attribute("ObjectiveCount").as_int(0);

		for (int n = 0; n < 4; n++)
		{
			char szAttr[32];
			sprintf(szAttr, "ObjectiveReqType%d", n + 1);
			Quest.sReqType[n] = quest.attribute(szAttr).as_int(-1);
			sprintf(szAttr, "ObjectiveReqSubType%d", n + 1);
			Quest.sReqSubType[n] = quest.attribute(szAttr).as_int(-1);
		}

		this->m_iQuestCount++;
	}

	for (pugi::xml_node buff = main.child("BuffReward").child("Buff"); buff; buff = buff.next_sibling())
	{
		int iLevel = buff.attribute("Level").as_int(0);

		if (iLevel < 0 || iLevel >= ANNIVERSARY_MAX_LEVEL)
		{
			g_Log.MsgBox("[AnniversaryEvent] Error - Invalid Event Level [%d]", iLevel);
			continue;
		}

		this->m_Buff[iLevel].iLevel = iLevel;
		this->m_Buff[iLevel].iBuffNumber = buff.attribute("BuffNumber").as_int(0);
		this->m_Buff[iLevel].iAddExperience = buff.attribute("AddExperience").as_int(0);
	}

	pugi::xml_node reward = main.child("ItemReward");
	this->m_tRewardStart = AnniversaryReadDate(reward.attribute("ReceiveStartDate").as_string(""));
	this->m_tRewardEnd = AnniversaryReadDate(reward.attribute("ReceiveEndDate").as_string(""));

	for (pugi::xml_node item = reward.child("Reward"); item; item = item.next_sibling())
	{
		int iLevel = item.attribute("Level").as_int(0);

		if (iLevel < 0 || iLevel >= ANNIVERSARY_MAX_LEVEL)
		{
			g_Log.MsgBox("[AnniversaryEvent] Error - Invalid Event Level [%d]", iLevel);
			continue;
		}

		this->m_Reward[iLevel].iLevel = iLevel;
		this->m_Reward[iLevel].iItemNum = ITEMGET(item.attribute("ItemCat").as_int(0), item.attribute("ItemIndex").as_int(0));
	}

	this->m_bEnable = bEnable;
}

ANNIVERSARY_SCHEDULE * CAnniversaryEvent::GetSchedule(int iIndex)
{
	return (iIndex >= 0 && iIndex < ANNIVERSARY_MAX_QUEST && this->m_Schedule[iIndex].iIndex != -1) ? &this->m_Schedule[iIndex] : NULL;
}

ANNIVERSARY_QUEST * CAnniversaryEvent::GetQuest(int iIndex)
{
	return (iIndex >= 0 && iIndex < ANNIVERSARY_MAX_QUEST && this->m_Quest[iIndex].iIndex != -1) ? &this->m_Quest[iIndex] : NULL;
}

ANNIVERSARY_BUFF * CAnniversaryEvent::GetBuff(int iLevel)
{
	return (iLevel >= 0 && iLevel < ANNIVERSARY_MAX_LEVEL && this->m_Buff[iLevel].iLevel != -1) ? &this->m_Buff[iLevel] : NULL;
}

ANNIVERSARY_REWARD * CAnniversaryEvent::GetReward(int iLevel)
{
	return (iLevel >= 0 && iLevel < ANNIVERSARY_MAX_LEVEL && this->m_Reward[iLevel].iLevel != -1) ? &this->m_Reward[iLevel] : NULL;
}

int CAnniversaryEvent::GetEventLevel(LPOBJ lpObj)
{
	int iLevel = -1;

	for (int i = 0; i < ANNIVERSARY_MAX_QUEST; i++)
	{
		ANNIVERSARY_USER_QUEST & UserQuest = lpObj->m_PlayerData->m_AnniversaryQuest[i];
		ANNIVERSARY_QUEST * lpQuest = (UserQuest.btQuest != 0xFF) ? this->GetQuest(UserQuest.btQuest) : NULL;

		if (lpQuest != NULL && UserQuest.iCount >= lpQuest->iObjectiveCount)
		{
			iLevel++;
		}
	}

	return iLevel;
}

void CAnniversaryEvent::OnCharacterLoad(int aIndex)
{
	if (this->m_bEnable == false || g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	SDHP_ANNIVERSARY_REQ pMsg;

	if (lpObj->m_PlayerData->m_bAnniversaryQuestLoaded == false)
	{
		memset(&pMsg, 0, sizeof(pMsg));
		PHeadSubSetB((LPBYTE)&pMsg, 0x7A, 0x00, sizeof(pMsg));
		pMsg.aIndex = aIndex;
		memcpy(pMsg.AccountID, lpObj->AccountID, MAX_ACCOUNT_LEN);
		wsDataCli.DataSend((char *)&pMsg, sizeof(pMsg));
	}

	if (lpObj->m_PlayerData->m_bAnniversaryRewardLoaded == false)
	{
		memset(&pMsg, 0, sizeof(pMsg));
		PHeadSubSetB((LPBYTE)&pMsg, 0x7A, 0x02, sizeof(pMsg));
		pMsg.aIndex = aIndex;
		memcpy(pMsg.AccountID, lpObj->AccountID, MAX_ACCOUNT_LEN);
		wsDataCli.DataSend((char *)&pMsg, sizeof(pMsg));
	}
}

void CAnniversaryEvent::DGAnsQuestInfo(LPBYTE aRecv)
{
	SDHP_ANNIVERSARY_ANS * lpMsg = (SDHP_ANNIVERSARY_ANS *)aRecv;

	if (ObjectMaxRange(lpMsg->aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[lpMsg->aIndex];

	if (strncmp(lpObj->AccountID, lpMsg->AccountID, MAX_ACCOUNT_LEN) != 0)
	{
		g_Log.Add("[AnniversaryEvent][DGAnsLoadAnniversaryEventQuestInfo] AccountID is MisMatch");
		return;
	}

	if (lpObj->Connected < PLAYER_LOGGED || lpObj->Type != OBJ_USER)
	{
		return;
	}

	SDHP_ANNIVERSARY_ENTRY * lpEntry = (SDHP_ANNIVERSARY_ENTRY *)(aRecv + sizeof(SDHP_ANNIVERSARY_ANS));

	for (int i = 0; i < lpMsg->btCount; i++)
	{
		BYTE btQuest = (BYTE)lpEntry[i].iValue;

		if (btQuest >= ANNIVERSARY_MAX_QUEST)
		{
			continue;
		}

		for (int n = 0; n < ANNIVERSARY_MAX_QUEST; n++)
		{
			if (lpObj->m_PlayerData->m_AnniversaryQuest[n].btQuest == 0xFF)
			{
				lpObj->m_PlayerData->m_AnniversaryQuest[n].btQuest = btQuest;
				lpObj->m_PlayerData->m_AnniversaryQuest[n].iCount = lpEntry[i].iData;
				lpObj->m_PlayerData->m_AnniversaryQuest[n].bDirty = false;
				break;
			}
		}
	}

	if (lpMsg->btCount != this->m_iQuestCount)
	{
		this->AddMissingQuests(lpObj);
	}

	lpObj->m_PlayerData->m_bAnniversaryQuestLoaded = true;
	this->GCSendQuestList(lpObj->m_Index);
	this->ApplyBuff(lpObj);
	this->AddProgress(lpObj->m_Index, -1, ANNIVERSARY_OBJ_NONE, -1);
	this->AddProgress(lpObj->m_Index, -1, ANNIVERSARY_OBJ_LEVEL, -1);
}

void CAnniversaryEvent::AddMissingQuests(LPOBJ lpObj)
{
	for (int i = 0; i < ANNIVERSARY_MAX_QUEST; i++)
	{
		if (this->GetSchedule(i) == NULL || this->GetQuest(i) == NULL)
		{
			continue;
		}

		bool bFound = false;
		int iFree = -1;

		for (int n = 0; n < ANNIVERSARY_MAX_QUEST; n++)
		{
			if (lpObj->m_PlayerData->m_AnniversaryQuest[n].btQuest == i)
			{
				bFound = true;
				break;
			}

			if (iFree == -1 && lpObj->m_PlayerData->m_AnniversaryQuest[n].btQuest == 0xFF)
			{
				iFree = n;
			}
		}

		if (bFound == false && iFree != -1)
		{
			lpObj->m_PlayerData->m_AnniversaryQuest[iFree].btQuest = i;
			lpObj->m_PlayerData->m_AnniversaryQuest[iFree].iCount = 0;
			lpObj->m_PlayerData->m_AnniversaryQuest[iFree].bDirty = true;
		}
	}
}

void CAnniversaryEvent::DGAnsRewardInfo(LPBYTE aRecv)
{
	SDHP_ANNIVERSARY_ANS * lpMsg = (SDHP_ANNIVERSARY_ANS *)aRecv;

	if (ObjectMaxRange(lpMsg->aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[lpMsg->aIndex];

	if (strncmp(lpObj->AccountID, lpMsg->AccountID, MAX_ACCOUNT_LEN) != 0)
	{
		g_Log.Add("[AnniversaryEvent][DGAnsLoadAnniversaryEventRewardInfo] AccountID is MisMatch");
		return;
	}

	if (lpObj->Connected < PLAYER_LOGGED || lpObj->Type != OBJ_USER)
	{
		return;
	}

	SDHP_ANNIVERSARY_ENTRY * lpEntry = (SDHP_ANNIVERSARY_ENTRY *)(aRecv + sizeof(SDHP_ANNIVERSARY_ANS));

	for (int i = 0; i < lpMsg->btCount; i++)
	{
		if (lpEntry[i].iValue < 0 || lpEntry[i].iValue >= ANNIVERSARY_MAX_LEVEL)
		{
			continue;
		}

		for (int n = 0; n < ANNIVERSARY_MAX_LEVEL; n++)
		{
			if (lpObj->m_PlayerData->m_AnniversaryReward[n].iLevel == -1)
			{
				lpObj->m_PlayerData->m_AnniversaryReward[n].iLevel = lpEntry[i].iValue;
				lpObj->m_PlayerData->m_AnniversaryReward[n].btState = (BYTE)lpEntry[i].iData;
				lpObj->m_PlayerData->m_AnniversaryReward[n].bDirty = false;
				break;
			}
		}
	}

	lpObj->m_PlayerData->m_bAnniversaryRewardLoaded = true;
	this->UnlockRewards(lpObj);
}

void CAnniversaryEvent::GDReqSave(int aIndex)
{
	if (this->m_bEnable == false || g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE || ObjectMaxRange(aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER || lpObj->m_PlayerData == NULL)
	{
		return;
	}

	BYTE btBuffer[sizeof(SDHP_ANNIVERSARY_SAVE) + ANNIVERSARY_MAX_LEVEL * sizeof(SDHP_ANNIVERSARY_ENTRY)];
	SDHP_ANNIVERSARY_SAVE * lpMsg = (SDHP_ANNIVERSARY_SAVE *)btBuffer;
	SDHP_ANNIVERSARY_ENTRY * lpEntry = (SDHP_ANNIVERSARY_ENTRY *)(btBuffer + sizeof(SDHP_ANNIVERSARY_SAVE));

	if (lpObj->m_PlayerData->m_bAnniversaryQuestLoaded == true)
	{
		memset(btBuffer, 0, sizeof(btBuffer));
		memcpy(lpMsg->AccountID, lpObj->AccountID, MAX_ACCOUNT_LEN);

		for (int i = 0; i < ANNIVERSARY_MAX_QUEST; i++)
		{
			ANNIVERSARY_USER_QUEST & UserQuest = lpObj->m_PlayerData->m_AnniversaryQuest[i];

			if (UserQuest.btQuest != 0xFF && UserQuest.bDirty == true)
			{
				UserQuest.bDirty = false;
				lpEntry[lpMsg->btCount].iValue = UserQuest.btQuest;
				lpEntry[lpMsg->btCount].iData = UserQuest.iCount;
				lpMsg->btCount++;
			}
		}

		int iSize = sizeof(SDHP_ANNIVERSARY_SAVE) + lpMsg->btCount * sizeof(SDHP_ANNIVERSARY_ENTRY);
		PHeadSubSetW(btBuffer, 0x7A, 0x01, iSize);
		wsDataCli.DataSend((char *)btBuffer, iSize);
	}
	else
	{
		g_Log.Add("[AnniversaryEvent] Anniversary Quest SAVE Error. Info not recv %s", lpObj->AccountID);
	}

	if (lpObj->m_PlayerData->m_bAnniversaryRewardLoaded == true)
	{
		memset(btBuffer, 0, sizeof(btBuffer));
		memcpy(lpMsg->AccountID, lpObj->AccountID, MAX_ACCOUNT_LEN);

		for (int i = 0; i < ANNIVERSARY_MAX_LEVEL; i++)
		{
			ANNIVERSARY_USER_REWARD & UserReward = lpObj->m_PlayerData->m_AnniversaryReward[i];

			if (UserReward.iLevel != -1 && UserReward.bDirty == true)
			{
				UserReward.bDirty = false;
				lpEntry[lpMsg->btCount].iValue = UserReward.iLevel;
				lpEntry[lpMsg->btCount].iData = UserReward.btState;
				lpMsg->btCount++;
			}
		}

		int iSize = sizeof(SDHP_ANNIVERSARY_SAVE) + lpMsg->btCount * sizeof(SDHP_ANNIVERSARY_ENTRY);
		PHeadSubSetW(btBuffer, 0x7A, 0x03, iSize);
		wsDataCli.DataSend((char *)btBuffer, iSize);
	}
	else
	{
		g_Log.Add("[AnniversaryEvent] Anniversary Reward SAVE Error. Info not recv %s", lpObj->AccountID);
	}
}

bool CAnniversaryEvent::IsObjectiveMatch(ANNIVERSARY_QUEST * lpQuest, LPOBJ lpObj, int iTarget, int iValue)
{
	switch (lpQuest->iObjectiveType)
	{
		case ANNIVERSARY_OBJ_KILL_MONSTER:
			if (ObjectMaxRange(iTarget) == false)
			{
				return false;
			}

			for (int n = 0; n < 4; n++)
			{
				if (lpQuest->sReqType[n] != -1 && lpQuest->sReqType[n] == gObj[iTarget].Class)
				{
					return true;
				}
			}

			return false;

		case ANNIVERSARY_OBJ_DROP_ITEM:
		case ANNIVERSARY_OBJ_USE_ITEM:
		case ANNIVERSARY_OBJ_CARD_DECK:
			for (int n = 0; n < 4; n++)
			{
				if (lpQuest->sReqType[n] != -1 && ITEMGET(lpQuest->sReqType[n], lpQuest->sReqSubType[n]) == iValue)
				{
					return true;
				}
			}

			return false;

		case ANNIVERSARY_OBJ_CHAOS_MIX:	// dump 1402C00D0: the mix ID is one of the 4 ObjectiveReqType (WORD compare, -1 never matches)
			for (int n = 0; n < 4; n++)
			{
				if (lpQuest->sReqType[n] != -1 && lpQuest->sReqType[n] == iValue)
				{
					return true;
				}
			}

			return false;

		case ANNIVERSARY_OBJ_LEVEL:
			for (int n = 0; n < 4; n++)
			{
				if (lpQuest->sReqType[n] != -1 && lpQuest->sReqType[n] == lpObj->Class &&
					lpObj->Level + (g_ConfigRead.calc.NotAddMasterLevelToLevel == true ? 0 : lpObj->m_PlayerData->MasterLevel) >= lpQuest->sReqSubType[n])
				{
					return true;
				}
			}

			return false;

		case ANNIVERSARY_OBJ_GET_ITEM:
		case ANNIVERSARY_OBJ_EXCHANGE_ITEM:
			return false;
	}

	return true;
}

void CAnniversaryEvent::AddProgress(int aIndex, int iTarget, int iObjectiveType, int iValue)
{
	if (this->m_bEnable == false || ObjectMaxRange(aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER || lpObj->m_PlayerData == NULL || lpObj->m_PlayerData->m_bAnniversaryQuestLoaded == false)
	{
		return;
	}

	// dump 1402BFB90..1402C1610 (one per objective type): Level plus the master level unless CalcCharacter.ini NotAddMasterLevelToLevel
	int iLevel = lpObj->Level + (g_ConfigRead.calc.NotAddMasterLevelToLevel == true ? 0 : lpObj->m_PlayerData->MasterLevel);
	time_t tNow = time(NULL);

	for (int i = 0; i < ANNIVERSARY_MAX_QUEST; i++)
	{
		ANNIVERSARY_USER_QUEST & UserQuest = lpObj->m_PlayerData->m_AnniversaryQuest[i];

		if (UserQuest.btQuest == 0xFF)
		{
			continue;
		}

		ANNIVERSARY_SCHEDULE * lpSchedule = this->GetSchedule(UserQuest.btQuest);
		ANNIVERSARY_QUEST * lpQuest = this->GetQuest(UserQuest.btQuest);

		if (lpSchedule == NULL || lpQuest == NULL || lpQuest->iObjectiveType != iObjectiveType)
		{
			continue;
		}

		if (lpSchedule->tStart > tNow || lpSchedule->tEnd < tNow || iLevel < lpSchedule->iCharacterLevel)
		{
			continue;
		}

		if (UserQuest.iCount >= lpQuest->iObjectiveCount || this->IsObjectiveMatch(lpQuest, lpObj, iTarget, iValue) == false)
		{
			continue;
		}

		if (iObjectiveType == ANNIVERSARY_OBJ_PLAY_TIME)
		{
			if (iValue <= UserQuest.iCount)
			{
				continue;
			}

			UserQuest.iCount = iValue;
		}
		else
		{
			UserQuest.iCount++;
		}

		UserQuest.bDirty = true;
		this->GCSendQuestProgress(aIndex, UserQuest.btQuest, UserQuest.iCount);

		if (UserQuest.iCount >= lpQuest->iObjectiveCount)
		{
			this->ApplyBuff(lpObj);
			this->UnlockRewards(lpObj);
		}
	}
}

int CAnniversaryEvent::GetBuffExperience(LPOBJ lpObj)
{
	if (this->m_bEnable == false || lpObj->Type != OBJ_USER)
	{
		return 0;
	}

	return gObjGetTotalValueOfEffect(lpObj, EFFECTTYPE_ANNIVERSARY_EXPERIENCE);
}

void CAnniversaryEvent::ApplyBuff(LPOBJ lpObj)
{
	if (this->m_bEnable == false || lpObj->m_PlayerData->m_bAnniversaryQuestLoaded == false)
	{
		return;
	}

	ANNIVERSARY_BUFF * lpBuff = this->GetBuff(this->GetEventLevel(lpObj));

	if (lpBuff == NULL)
	{
		return;
	}

	for (int i = 0; i < ANNIVERSARY_MAX_LEVEL; i++)
	{
		if (this->m_Buff[i].iLevel != -1 && this->m_Buff[i].iBuffNumber != lpBuff->iBuffNumber)
		{
			gObjRemoveBuffEffect(lpObj, this->m_Buff[i].iBuffNumber);
		}
	}

	gObjAddBuffEffect(lpObj, lpBuff->iBuffNumber, EFFECTTYPE_ANNIVERSARY_EXPERIENCE, lpBuff->iAddExperience, 0, 0, 86400);
}

void CAnniversaryEvent::UnlockRewards(LPOBJ lpObj)
{
	if (this->m_bEnable == false || lpObj->m_PlayerData->m_bAnniversaryQuestLoaded == false || lpObj->m_PlayerData->m_bAnniversaryRewardLoaded == false)
	{
		return;
	}

	int iEventLevel = this->GetEventLevel(lpObj);

	for (int i = 0; i < ANNIVERSARY_MAX_LEVEL; i++)
	{
		if (this->m_Reward[i].iLevel == -1 || this->m_Reward[i].iLevel > iEventLevel)
		{
			continue;
		}

		int iFree = -1;
		bool bFound = false;

		for (int n = 0; n < ANNIVERSARY_MAX_LEVEL; n++)
		{
			if (lpObj->m_PlayerData->m_AnniversaryReward[n].iLevel == this->m_Reward[i].iLevel)
			{
				bFound = true;
				break;
			}

			if (iFree == -1 && lpObj->m_PlayerData->m_AnniversaryReward[n].iLevel == -1)
			{
				iFree = n;
			}
		}

		if (bFound == false && iFree != -1)
		{
			lpObj->m_PlayerData->m_AnniversaryReward[iFree].iLevel = this->m_Reward[i].iLevel;
			lpObj->m_PlayerData->m_AnniversaryReward[iFree].btState = 0;
			lpObj->m_PlayerData->m_AnniversaryReward[iFree].bDirty = true;
		}
	}
}

// C2 C3:40
void CAnniversaryEvent::GCSendQuestList(int aIndex)
{
	LPOBJ lpObj = &gObj[aIndex];
	BYTE btBuffer[sizeof(PMSG_ANNIVERSARY_QUEST_LIST) + ANNIVERSARY_MAX_QUEST * sizeof(PMSG_ANNIVERSARY_QUEST)];
	PMSG_ANNIVERSARY_QUEST_LIST * lpMsg = (PMSG_ANNIVERSARY_QUEST_LIST *)btBuffer;
	PMSG_ANNIVERSARY_QUEST * lpEntry = (PMSG_ANNIVERSARY_QUEST *)&btBuffer[sizeof(PMSG_ANNIVERSARY_QUEST_LIST)];

	memset(btBuffer, 0, sizeof(btBuffer));

	for (int i = 0; i < ANNIVERSARY_MAX_QUEST; i++)
	{
		ANNIVERSARY_USER_QUEST & UserQuest = lpObj->m_PlayerData->m_AnniversaryQuest[i];
		ANNIVERSARY_QUEST * lpQuest = (UserQuest.btQuest != 0xFF) ? this->GetQuest(UserQuest.btQuest) : NULL;

		if (lpQuest == NULL)
		{
			continue;
		}

		lpEntry[lpMsg->btCount].btQuest = UserQuest.btQuest;
		lpEntry[lpMsg->btCount].btCompleted = (UserQuest.iCount >= lpQuest->iObjectiveCount) ? 1 : 0;
		lpEntry[lpMsg->btCount].iObjectiveType = lpQuest->iObjectiveType;
		lpEntry[lpMsg->btCount].iCount = UserQuest.iCount;
		lpMsg->btCount++;
	}

	int iSize = sizeof(PMSG_ANNIVERSARY_QUEST_LIST) + lpMsg->btCount * sizeof(PMSG_ANNIVERSARY_QUEST);
	PHeadSubSetW(btBuffer, 0xC3, 0x40, iSize);
	IOCP.DataSend(aIndex, btBuffer, iSize);
}

// C3:24
void CAnniversaryEvent::GCSendQuestProgress(int aIndex, int iQuest, int iCount)
{
	PMSG_ANNIVERSARY_QUEST_PROGRESS pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xC3, 0x24, sizeof(pMsg));
	pMsg.btQuest = iQuest;
	pMsg.iCount = iCount;
	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// C3:30
void CAnniversaryEvent::GCSendRewardList(int aIndex)
{
	LPOBJ lpObj = &gObj[aIndex];
	BYTE btBuffer[sizeof(PMSG_ANNIVERSARY_REWARD_LIST) + ANNIVERSARY_MAX_LEVEL * sizeof(PMSG_ANNIVERSARY_REWARD)];
	PMSG_ANNIVERSARY_REWARD_LIST * lpMsg = (PMSG_ANNIVERSARY_REWARD_LIST *)btBuffer;
	PMSG_ANNIVERSARY_REWARD * lpEntry = (PMSG_ANNIVERSARY_REWARD *)&btBuffer[sizeof(PMSG_ANNIVERSARY_REWARD_LIST)];

	lpMsg->btCount = 0;

	for (int i = 0; i < ANNIVERSARY_MAX_LEVEL; i++)
	{
		if (this->m_Reward[i].iLevel == -1)
		{
			continue;
		}

		BYTE btState = 0xFF;

		for (int n = 0; n < ANNIVERSARY_MAX_LEVEL; n++)
		{
			if (lpObj->m_PlayerData->m_AnniversaryReward[n].iLevel == this->m_Reward[i].iLevel)
			{
				btState = lpObj->m_PlayerData->m_AnniversaryReward[n].btState;
				break;
			}
		}

		lpEntry[lpMsg->btCount].btLevel = this->m_Reward[i].iLevel;
		lpEntry[lpMsg->btCount].btState = btState;
		lpMsg->btCount++;
	}

	int iSize = sizeof(PMSG_ANNIVERSARY_REWARD_LIST) + lpMsg->btCount * sizeof(PMSG_ANNIVERSARY_REWARD);
	PHeadSubSetB(btBuffer, 0xC3, 0x30, iSize);
	IOCP.DataSend(aIndex, btBuffer, iSize);
}

void CAnniversaryEvent::CGReqRewardList(int aIndex)
{
	if (this->m_bEnable == false || ObjectMaxRange(aIndex) == false || gObj[aIndex].Type != OBJ_USER || gObj[aIndex].Connected < PLAYER_PLAYING)
	{
		return;
	}

	if (gObj[aIndex].m_PlayerData->m_bAnniversaryRewardLoaded == false)
	{
		return;
	}

	this->GCSendRewardList(aIndex);
}

// dump 1402BF580: the first user reward of the level, already taken (state != 0) ends there. No reward time window (the
// ReceiveStartDate / ReceiveEndDate of the file are loaded and not checked) and no DataServer save (the rewards are saved at the
// logout, 7A:03). The item goes to the account storage (1), type 17 with the time of GremoryCase.xml (14043A280 at 1402BF66E),
// durability 0 (1404380F0 at 1402BF6EA)
void CAnniversaryEvent::CGReqGetReward(int aIndex, int iLevel)
{
	if (this->m_bEnable == false || ObjectMaxRange(aIndex) == false || gObj[aIndex].Type != OBJ_USER || gObj[aIndex].Connected < PLAYER_PLAYING)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->m_PlayerData->m_bAnniversaryRewardLoaded == false)
	{
		return;
	}

	ANNIVERSARY_REWARD * lpReward = this->GetReward(iLevel);

	if (lpReward == NULL)
	{
		return;
	}

	for (int n = 0; n < ANNIVERSARY_MAX_LEVEL; n++)
	{
		ANNIVERSARY_USER_REWARD & UserReward = lpObj->m_PlayerData->m_AnniversaryReward[n];

		if (UserReward.iLevel != iLevel)
		{
			continue;
		}

		if (UserReward.btState != 0)
		{
			return;
		}

		UserReward.btState = 1;
		UserReward.bDirty = true;

		_stGremoryCaseItem stItem;
		stItem.btStorageType = GC_STORAGE_SERVER;
		stItem.btRewardSource = GC_REWARD_EVENT_ITEMS;
		stItem.wItemID = lpReward->iItemNum;
		g_GremoryCase.GDReqAddItemToGremoryCase(aIndex, stItem, g_GremoryCase.GetRewardExpiryTime(GC_REWARD_EVENT_ITEMS));

		g_Log.Add("[AnniversaryEvent][%s][%s] Reward Level %d Item %d", lpObj->AccountID, lpObj->Name, iLevel, lpReward->iItemNum);

		PMSG_DEFAULT2 pMsg;
		PHeadSubSetB((LPBYTE)&pMsg, 0xC3, 0x06, sizeof(pMsg));	// dump 1402BF720
		IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));

		this->GCSendRewardList(aIndex);	// dump 1402BF460
		return;
	}
}
