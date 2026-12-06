// ClassQuestZone.cpp: quest areas of the 4th / 5th class quests (dump C4thClassQuest / C5thClassQuest)
#include "stdafx.h"
#include "ClassQuestZone.h"
#include "InstanceSystem.h"
#include "QuestInfo.h"
#include "winutil.h"
#include "user.h"
#include "protocol.h"
#include "GameMain.h"
#include "TLog.h"
#include "configread.h"
#include "gate.h"
#include "BuffEffectSlot.h"
#include "TMonsterSkillManager.h"
#include "VipSys.h"
#include "pugixml.hpp"

C4thClassQuest g_4thClassQuest;
C5thClassQuest g_5thClassQuest;

void CLASSQUEST_AREA::Clear()
{
	this->iInstanceIndex = -1;
	this->iState = CLASSQUEST_AREA_STANDBY;
	this->iNpcTalkCount = 0;
	this->iQuestIndex = -1;
	this->iMapNumber = -1;

	for (int i = 0; i < CLASSQUEST_MAX_AREA_USER; i++)
	{
		this->iUser[i] = -1;
	}

	this->iUserCount = 0;
	this->ui64TimeTick = 0;
	this->i64RemainTime = 0;
	this->iKillCount = 0;
	this->bSkillFlag = false;
}

// ------------------------------------------------------------------ CClassQuestZone

CClassQuestZone::CClassQuestZone(int iContentsType, const char * szRootName, const char * szLogTag, int iNpcClass, BYTE btNpcX, BYTE btNpcY,
	int iMoveGate, int iAreaGate)
{
	this->m_iContentsType = iContentsType;
	strcpy_s(this->m_szRootName, szRootName);
	strcpy_s(this->m_szLogTag, szLogTag);
	this->m_iNpcClass = iNpcClass;
	this->m_btNpcX = btNpcX;
	this->m_btNpcY = btNpcY;
	this->m_iMoveGate = iMoveGate;
	this->m_iAreaGate = iAreaGate;
	this->m_iMinEnterLevel = 0;
	this->m_vecArea.resize(MAX_INSTANCE_MAP);

	for (size_t i = 0; i < this->m_vecArea.size(); i++)
	{
		this->m_vecArea[i].Clear();
	}
}

CClassQuestZone::~CClassQuestZone()
{
}

// dump 1400827A0 / 140097710
bool CClassQuestZone::Load(const char * szFileName)
{
	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFileName);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("%s Error loading %s -> %s", this->m_szLogTag, szFileName, res.description());
		return false;
	}

	this->m_mapQuestData.clear();
	this->m_mapBalance.clear();

	pugi::xml_node Root = file.child(this->m_szRootName);
	this->m_iMinEnterLevel = Root.attribute("MinEnterLevel").as_int(0);

	for (pugi::xml_node Quest = Root.child("QuestData").child("Quest"); Quest; Quest = Quest.next_sibling())
	{
		CLASSQUEST_DATA Data;
		pugi::xml_node Condition = Quest.child("Condition");

		Data.iQuestIndex = Quest.attribute("Index").as_int(-1);
		Data.iConditionType = Condition.attribute("Type").as_int(0);
		Data.iConditionSubType = Condition.attribute("SubType").as_int(0);
		Data.iConditionValue = Condition.attribute("Value").as_int(0);
		Data.iConditionSubValue = Condition.attribute("SubValue").as_int(-1);

		for (pugi::xml_node Spawn = Quest.child("MonsterSpawn").child("Spawn"); Spawn; Spawn = Spawn.next_sibling())
		{
			CLASSQUEST_SPAWN Info;

			Info.wClass = Spawn.attribute("Class").as_int(0);
			Info.btX = Spawn.attribute("StartX").as_int(0);
			Info.btY = Spawn.attribute("StartY").as_int(0);
			Data.vecSpawn.push_back(Info);
		}

		this->m_mapQuestData[Data.iQuestIndex] = Data;
	}

	for (pugi::xml_node Quest = Root.child("MonsterBalance").child("Quest"); Quest; Quest = Quest.next_sibling())
	{
		int iQuestIndex = Quest.attribute("Index").as_int(-1);
		std::map<int, CLASSQUEST_BALANCE> & mapMonster = this->m_mapBalance[iQuestIndex];

		for (pugi::xml_node Monster = Quest.child("Monster"); Monster; Monster = Monster.next_sibling())
		{
			CLASSQUEST_BALANCE Balance;

			Balance.fDamageMin = Monster.attribute("DamageMin").as_float(1.0f);
			Balance.fDamageMax = Monster.attribute("DamageMax").as_float(1.0f);
			Balance.fDefense = Monster.attribute("Defense").as_float(1.0f);
			mapMonster[Monster.attribute("Class").as_int(-1)] = Balance;
		}
	}

	if (this->LoadExtra(Root) == false)
	{
		return false;
	}

	g_Log.Add("%s %s loaded (MinEnterLevel:%d, Quests:%d)", this->m_szLogTag, szFileName, this->m_iMinEnterLevel, this->m_mapQuestData.size());
	return true;
}

int CClassQuestZone::GetUserLevel(LPOBJ lpObj)
{
	return lpObj->Level + lpObj->m_PlayerData->MasterLevel;
}

void CClassQuestZone::SendResult(int aIndex, BYTE btResult)	// 55:33 (dump 140084370)
{
	PMSG_RESULT pMsg;

	PHeadSubSetB((LPBYTE)&pMsg, 0x55, 0x33, sizeof(pMsg));
	pMsg.result = btResult;
	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// B1:08 / B1:22 (dump 140083290 / 1400982D0): to the lobby gate of the instance server
void CClassQuestZone::CGReqMoveZone(int aIndex)
{
	if (ObjectMaxRange(aIndex) == false || gObjIsConnected(aIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (this->GetUserLevel(lpObj) < this->m_iMinEnterLevel)
	{
		g_Log.Add("%s [%s][%s] Move to Instance Zone Fail - level not enough", this->m_szLogTag, lpObj->AccountID, lpObj->Name);
		this->SendResult(aIndex, CLASSQUEST_RESULT_LEVEL);
		return;
	}

	gObjMoveGate(aIndex, this->m_iMoveGate);
	g_Log.Add("%s [%s][%s] Move to Instance Zone", this->m_szLogTag, lpObj->AccountID, lpObj->Name);
}

// B1:34 / B1:36 (dump 140083360 / 1400983A0): an instance map for the user and the party members of the map with the level
void CClassQuestZone::CGReqEnterArea(int aIndex)
{
	if (IsInstanceSystemServer() == FALSE || ObjectMaxRange(aIndex) == false || gObjIsConnected(aIndex) == FALSE || g_InstanceSystemMgr == NULL)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (this->GetUserLevel(lpObj) < this->m_iMinEnterLevel)
	{
		g_Log.Add("%s [%s][%s] Move to Quest Area Fail - level not enough", this->m_szLogTag, lpObj->AccountID, lpObj->Name);
		this->SendResult(aIndex, CLASSQUEST_RESULT_LEVEL);
		return;
	}

	int nRet = g_InstanceSystemMgr->RequestAllocInstanceResource(aIndex, this->m_iContentsType);

	if (nRet != EN_INSTANCE_ERROR_NONE)
	{
		g_Log.Add("%s[ERROR] [%s][%s] Can't use instance resource.(nRet:%d)", this->m_szLogTag, lpObj->AccountID, lpObj->Name, nRet);
		this->SendResult(aIndex, CLASSQUEST_RESULT_INSTANCE);
		return;
	}

	int nInstanceIndex = -1;

	if (g_InstanceSystemMgr->FindRegistUser(lpObj->Name, nInstanceIndex, this->m_iContentsType) != EN_INSTANCE_REGIST_USER_FIND)
	{
		g_Log.Add("%s[ERROR] [%s][%s] not found instance obj info.(nRet:%d)", this->m_szLogTag, lpObj->AccountID, lpObj->Name, 1);
		this->SendResult(aIndex, CLASSQUEST_RESULT_INSTANCE);
		return;
	}

	CLASSQUEST_AREA * lpArea = this->GetFreeArea();

	if (lpArea == NULL)
	{
		g_Log.Add("%s[ERROR] [%s][%s] No empty space for Quest Area.", this->m_szLogTag, lpObj->AccountID, lpObj->Name);
		this->SendResult(aIndex, CLASSQUEST_RESULT_INSTANCE);
		return;
	}

	int iUsers[CLASSQUEST_MAX_AREA_USER] = { aIndex, -1, -1, -1, -1 };
	int iUserCount = 1;

	if (lpObj->PartyNumber >= 0)
	{
		for (int i = 0; i < MAX_USER_IN_PARTY && iUserCount < CLASSQUEST_MAX_AREA_USER; i++)
		{
			int iMember = gParty.m_PartyS[lpObj->PartyNumber].Number[i];

			if (ObjectMaxRange(iMember) == false || iMember == aIndex || gObj[iMember].MapNumber != lpObj->MapNumber)
			{
				continue;
			}

			if (this->GetUserLevel(&gObj[iMember]) < this->m_iMinEnterLevel)
			{
				this->SendResult(aIndex, CLASSQUEST_RESULT_LEVEL);
				continue;
			}

			iUsers[iUserCount++] = iMember;
		}
	}

	g_InstanceSystemMgr->SetInstanceState(nInstanceIndex, EN_INSTANCE_STATE_PLAYING);

	lpArea->Clear();
	lpArea->iInstanceIndex = nInstanceIndex;
	lpArea->iMapNumber = GetInstanceMapNumber(nInstanceIndex);

	short sX = 0, sY = 0, sLevel = 0;
	BYTE btMapNumber = CLASSQUEST_AREA_GATE_MAP, btDir = 0;
	bool bGate = gGateC.GetGate(this->m_iAreaGate, sX, sY, btMapNumber, btDir, sLevel) >= 0;

	for (int i = 0; i < iUserCount; i++)
	{
		lpArea->iUser[i] = iUsers[i];
		lpArea->iUserCount++;
		gObj[iUsers[i]].MapNumber = lpArea->iMapNumber;

		if (bGate == true)
		{
			gObjTeleport(iUsers[i], lpArea->iMapNumber, sX, sY);
		}
	}

	g_Log.Add("%s Move to Instance Area (%s/%s) InstanceIdx:%d MapNumber:%d PlayUserCnt:%d", this->m_szLogTag, lpObj->AccountID, lpObj->Name,
		nInstanceIndex, lpArea->iMapNumber, iUserCount);

	this->SetAreaState(lpArea, CLASSQUEST_AREA_STANDBY);
}

// B1:33 / B1:3A (dump 140083B40 / 140098BA0): the quest NPC starts the accepted quest of the area data
void CClassQuestZone::CGReqStartQuest(int aIndex)
{
	if (IsInstanceSystemServer() == FALSE)
	{
		return;
	}

	if (gObjIsConnected(aIndex) == FALSE)
	{
		g_Log.Add("%s[ERROR] not connected obj.(%d)", this->m_szLogTag, aIndex);
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER)
	{
		g_Log.Add("%s[ERROR] not user.(%d)(type:%d)", this->m_szLogTag, aIndex, lpObj->Type);
		return;
	}

	CLASSQUEST_AREA * lpArea = this->GetUserArea(aIndex);

	if (lpArea == NULL)
	{
		g_Log.Add("%s[ERROR] not instance user.(%d)", this->m_szLogTag, aIndex);
		return;
	}

	if (lpArea->iState != CLASSQUEST_AREA_STANDBY)
	{
		g_Log.Add("%s[WARN] not correct area state (%d) (%d)", this->m_szLogTag, lpArea->iState, aIndex);
		return;
	}

	for (int i = 0; i < MAX_QUEST_INFO; i++)
	{
		if (g_QuestInfo.GetQuestState(lpObj, i) != QS_ACCEPT || this->GetQuestData(i) == NULL)
		{
			continue;
		}

		lpArea->iQuestIndex = i;
		this->SetAreaState(lpArea, CLASSQUEST_AREA_PLAYING);
		g_Log.Add("%s (Instance %d) Start Quest.", this->m_szLogTag, lpArea->iInstanceIndex);
		break;
	}
}

// dump 140084DF0 / 140099D70: the members of the area with the same state of the quest change it together
void CClassQuestZone::CGSetQuestState(int aIndex, BYTE btQuestIndex)
{
	if (gObjIsConnected(aIndex) == FALSE)
	{
		g_Log.Add("%s[ERROR] not connected obj.(%d)", this->m_szLogTag, aIndex);
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER)
	{
		g_Log.Add("%s[ERROR] not user.(%d)(type:%d)", this->m_szLogTag, aIndex, lpObj->Type);
		return;
	}

	CLASSQUEST_AREA * lpArea = this->GetUserArea(aIndex);

	if (lpArea == NULL)
	{
		g_Log.Add("%s[WARN] not instance user.(%d)", this->m_szLogTag, aIndex);
		return;
	}

	if (lpArea->iUserCount <= 1)
	{
		GSProtocol.GCSetQuestStateResult(aIndex, btQuestIndex);
		return;
	}

	int iState = g_QuestInfo.GetQuestState(lpObj, btQuestIndex);

	for (int i = 0; i < CLASSQUEST_MAX_AREA_USER; i++)
	{
		int iUser = lpArea->iUser[i];

		if (ObjectMaxRange(iUser) == false || gObjIsConnected(iUser) == FALSE || this->IsQuestMap(gObj[iUser].MapNumber) == false)
		{
			continue;
		}

		if (iUser == aIndex || g_QuestInfo.GetQuestState(&gObj[iUser], btQuestIndex) == iState)
		{
			GSProtocol.GCSetQuestStateResult(iUser, btQuestIndex);
		}
	}
}

// 1 s (dump 140083A70 / 140098AD0): the time of the timed missions
void CClassQuestZone::Run()
{
	for (size_t i = 0; i < this->m_vecArea.size(); i++)
	{
		CLASSQUEST_AREA * lpArea = &this->m_vecArea[i];

		if (lpArea->iInstanceIndex == -1 || lpArea->iState != CLASSQUEST_AREA_PLAYING || lpArea->ui64TimeTick == 0)
		{
			continue;
		}

		ULONGLONG ui64Elapsed = GetTickCount64() - lpArea->ui64TimeTick;

		if (ui64Elapsed < 1000)
		{
			continue;
		}

		lpArea->i64RemainTime -= ui64Elapsed;

		if (lpArea->i64RemainTime > 0)
		{
			lpArea->ui64TimeTick = GetTickCount64();
		}
		else
		{
			this->SetAreaState(lpArea, CLASSQUEST_AREA_STANDBY);
		}
	}
}

// gObjLifeCheck (dump 140083CE0 / 140098D50): the kills of the area condition end the mission
void CClassQuestZone::MonsterDie(int aIndex, int iMonsterClass)
{
	if (gObjIsConnected(aIndex) == FALSE || gObj[aIndex].Type != OBJ_USER)
	{
		return;
	}

	CLASSQUEST_AREA * lpArea = this->GetUserArea(aIndex);

	if (lpArea == NULL || lpArea->iState != CLASSQUEST_AREA_PLAYING)
	{
		return;
	}

	CLASSQUEST_DATA * lpData = this->GetQuestData(lpArea->iQuestIndex);

	if (lpData == NULL)
	{
		g_Log.Add("%s[FATAL] wrong quest index!!!.(%d) (%d)", this->m_szLogTag, aIndex, lpArea->iQuestIndex);
		return;
	}

	if (this->IsKillTarget(lpData, iMonsterClass) == true && this->GetKillGoal(lpData) <= ++lpArea->iKillCount)
	{
		this->SetAreaState(lpArea, CLASSQUEST_AREA_STANDBY);
		g_Log.Add("%s (Instance %d) Mission end, Instance State Change.", this->m_szLogTag, lpArea->iInstanceIndex);
	}
}

// dump 140084430 / 140099490: the owner leaving closes the area and sends the others to the lobby
void CClassQuestZone::LeaveUser(int aIndex)
{
	if (gObjIsConnected(aIndex) == FALSE)
	{
		g_Log.Add("%s[ERROR] not connected obj.(%d)", this->m_szLogTag, aIndex);
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER)
	{
		return;
	}

	CLASSQUEST_AREA * lpArea = this->GetUserArea(aIndex);

	if (lpArea == NULL)
	{
		return;
	}

	int nInstanceIndex = -1;

	if (GetInstanceIndexFromMapNumber(lpObj->MapNumber, nInstanceIndex) != EN_INSTANCE_ERROR_NONE)
	{
		// dump 140084430 / 140099490: the function name of the 4th / 5th quest class
		g_Log.Add("%s[ERROR] %s, Can't translate instance index. [%s][%s](%d)", this->m_szLogTag,
			(this->m_iContentsType == EN_INSTANCE_CONTENTS_TYPE_5TH_QUEST) ? "C5thClassQuest::LeaveUser" : "C4thClassQuest::LeaveUser", lpObj->AccountID, lpObj->Name,
			lpObj->MapNumber);
		return;
	}

	int iSlot = -1;

	for (int i = 0; i < CLASSQUEST_MAX_AREA_USER; i++)
	{
		if (lpArea->iUser[i] == aIndex)
		{
			iSlot = i;
			break;
		}
	}

	if (iSlot == -1)
	{
		return;
	}

	g_Log.Add("%s[INFO] Area (%d) User (%s)(%s) Leave, UserCount: %d", this->m_szLogTag, lpArea->iInstanceIndex, lpObj->AccountID, lpObj->Name,
		lpArea->iUserCount);

	lpArea->iUser[iSlot] = -1;
	lpArea->iUserCount--;

	if (iSlot != 0)
	{
		return;
	}

	g_Log.Add("%s[INFO] Area owner (%d) leave -> delete", this->m_szLogTag, lpArea->iInstanceIndex);

	for (int i = 1; i < CLASSQUEST_MAX_AREA_USER; i++)
	{
		int iUser = lpArea->iUser[i];

		if (ObjectMaxRange(iUser) == false)
		{
			continue;
		}

		lpArea->iUser[i] = -1;
		lpArea->iUserCount--;

		if (gObjIsConnected(iUser) == TRUE && this->IsQuestMap(gObj[iUser].MapNumber) == true)
		{
			gObjMoveGate(iUser, this->m_iMoveGate);
		}
	}

	if (g_InstanceSystemMgr == NULL || g_InstanceSystemMgr->RequestFreeInstanceResource(lpArea->iInstanceIndex, aIndex, this->m_iContentsType) != EN_INSTANCE_ERROR_NONE)
	{
		g_Log.Add("%s[ERROR] %s, %s %d", this->m_szLogTag, __FUNCTION__, __FILE__, __LINE__);
	}

	lpArea->Clear();
	g_Log.Add("%s Init Quest Area", this->m_szLogTag);
}

bool CClassQuestZone::IsQuestMap(int iMapNumber)
{
	if (IsInstanceSystemServer() == FALSE || g_InstanceSystemMgr == NULL)
	{
		return false;
	}

	int nInstanceIndex = -1;

	if (GetInstanceIndexFromMapNumber(iMapNumber, nInstanceIndex) != EN_INSTANCE_ERROR_NONE)
	{
		return false;
	}

	InstanceObject * lpInstance = g_InstanceSystemMgr->GetInstanceObject(nInstanceIndex);
	return lpInstance != NULL && lpInstance->GetContentsType() == this->m_iContentsType;
}

// the Sent / Eunice block of NpcTalk (dump 14055DD46 / 14055DD90): one user at a time at the quest NPC of the area
bool CClassQuestZone::NpcTalkBegin(LPOBJ lpNpc, LPOBJ lpObj)
{
	CLASSQUEST_AREA * lpArea = this->GetMonsterArea(lpNpc->m_Index);

	if (lpArea != NULL)
	{
		if (lpArea->iNpcTalkCount > 0)
		{
			return false;
		}

		lpArea->iNpcTalkCount++;
	}

	lpObj->TargetNpcNumber = lpNpc->m_Index;
	return true;
}

void CClassQuestZone::NpcTalkEnd(int iNpcIndex)	// CGCloseWindow
{
	CLASSQUEST_AREA * lpArea = this->GetMonsterArea(iNpcIndex);

	if (lpArea != NULL && --lpArea->iNpcTalkCount < 0)
	{
		lpArea->iNpcTalkCount = 0;
	}
}

CLASSQUEST_AREA * CClassQuestZone::GetFreeArea()	// dump 1400847D0
{
	for (size_t i = 0; i < this->m_vecArea.size(); i++)
	{
		if (this->m_vecArea[i].iInstanceIndex == -1)
		{
			return &this->m_vecArea[i];
		}
	}

	return NULL;
}

CLASSQUEST_AREA * CClassQuestZone::GetUserArea(int aIndex)	// dump 140084810
{
	for (size_t i = 0; i < this->m_vecArea.size(); i++)
	{
		if (this->m_vecArea[i].iInstanceIndex == -1)
		{
			continue;
		}

		for (int n = 0; n < CLASSQUEST_MAX_AREA_USER; n++)
		{
			if (this->m_vecArea[i].iUser[n] == aIndex)
			{
				return &this->m_vecArea[i];
			}
		}
	}

	return NULL;
}

// S22 IGC.GameServer_R_dump.exe sub_140099C00 (C5thClassQuest::GetMonsterQuestArea, the 4th class zone has its own copy): the area
// of the instance of the monster map
CLASSQUEST_AREA * CClassQuestZone::GetMonsterArea(int iMonsterIndex)
{
	if (ObjectMaxRange(iMonsterIndex) == false || gObjIsConnected(iMonsterIndex) == FALSE)
	{
		return NULL;
	}

	int nInstanceIndex = -1;

	if (GetInstanceIndexFromMapNumber(gObj[iMonsterIndex].MapNumber, nInstanceIndex) != EN_INSTANCE_ERROR_NONE)
	{
		// dump 140084860 / 140099C00: the function nameof the 4th / 5th quest class
		g_Log.Add("%s[ERROR] %s, Can't translate instance index. (MonIdx:%d)", this->m_szLogTag,
			(this->m_iContentsType == EN_INSTANCE_CONTENTS_TYPE_5TH_QUEST) ? "C5thClassQuest::GetMonsterQuestArea" : "C4thClassQuest::GetMonsterQuestArea", iMonsterIndex);
		return NULL;
	}

	for (size_t i = 0; i < this->m_vecArea.size(); i++)
	{
		if (this->m_vecArea[i].iInstanceIndex == nInstanceIndex)
		{
			return &this->m_vecArea[i];
		}
	}

	return NULL;
}

CLASSQUEST_DATA * CClassQuestZone::GetQuestData(int iQuestIndex)
{
	std::map<int, CLASSQUEST_DATA>::iterator it = this->m_mapQuestData.find(iQuestIndex);
	return (it == this->m_mapQuestData.end()) ? NULL : &it->second;
}

// dump C4thClassQuest::SetAreaState / C5thClassQuest::SetAreaState
void CClassQuestZone::SetAreaState(CLASSQUEST_AREA * lpArea, int iState)
{
	if (lpArea == NULL)
	{
		g_Log.Add("%s[FATAL] %s no instance found!!!", this->m_szLogTag, __FUNCTION__);
		return;
	}

	if (iState == CLASSQUEST_AREA_STANDBY)
	{
		this->DeleteAllQuestMonsters(lpArea);
		this->OnStandby(lpArea);
		this->RegenNpc(lpArea);
		lpArea->iState = CLASSQUEST_AREA_STANDBY;
		g_Log.Add("%s [%d] STATE SET -> STANDBY", this->m_szLogTag, lpArea->iInstanceIndex);
		return;
	}

	this->DeleteAllQuestMonsters(lpArea);
	lpArea->iKillCount = 0;

	CLASSQUEST_DATA * lpData = this->GetQuestData(lpArea->iQuestIndex);

	if (lpData == NULL)
	{
		g_Log.Add("%s[FATAL] wrong quest index!!!.(instance:%d) (questidx:%d)", this->m_szLogTag, lpArea->iInstanceIndex, lpArea->iQuestIndex);
		return;
	}

	if (lpData->iConditionType == CLASSQUEST_CONDITION_TIME)
	{
		lpArea->i64RemainTime = 1000LL * lpData->iConditionValue;
		lpArea->ui64TimeTick = GetTickCount64();
		this->SendQuestTimeInfo(lpArea, 0);
	}
	else
	{
		lpArea->ui64TimeTick = 0;
	}

	this->RegenQuestMonsters(lpArea);
	this->OnPlaying(lpArea);
	lpArea->iState = CLASSQUEST_AREA_PLAYING;
	g_Log.Add("%s [%d] STATE SET -> PLAYING", this->m_szLogTag, lpArea->iInstanceIndex);
}

// dump C4thClassQuest::RegenSentNpc / C5thClassQuest::RegenEuniceNpc
void CClassQuestZone::RegenNpc(CLASSQUEST_AREA * lpArea)
{
	int iIndex = gObjAddMonster(lpArea->iMapNumber);

	if (iIndex < 0)
	{
		g_Log.Add("%s[ERROR] %s add monster error (%d)", this->m_szLogTag, __FUNCTION__, iIndex);
		return;
	}

	LPOBJ lpNpc = &gObj[iIndex];

	gObjSetMonster(iIndex, this->m_iNpcClass);
	lpNpc->MapNumber = lpArea->iMapNumber;
	lpNpc->m_PosNum = -1;
	lpNpc->X = this->m_btNpcX;
	lpNpc->Y = this->m_btNpcY;
	lpNpc->TX = lpNpc->X;
	lpNpc->TY = lpNpc->Y;
	lpNpc->MTX = lpNpc->X;
	lpNpc->MTY = lpNpc->Y;
	lpNpc->m_OldX = lpNpc->X;
	lpNpc->m_OldY = lpNpc->Y;
	lpNpc->StartX = this->m_btNpcX;
	lpNpc->StartY = this->m_btNpcY;
	lpNpc->Dir = 1;
	lpNpc->MaxRegenTime = 1000;

	lpArea->iNpcTalkCount = 0;
	g_InstanceSystemMgr->AddInstanceMonster(lpArea->iInstanceIndex, iIndex);
	g_Log.Add("%s Add Quest NPC: %d (InstanceIdx:%d)", this->m_szLogTag, this->m_iNpcClass, lpArea->iInstanceIndex);
}

// dump C4thClassQuest::RegenQuestMonsters / C5thClassQuest::RegenQuestMonsters
void CClassQuestZone::RegenQuestMonsters(CLASSQUEST_AREA * lpArea)
{
	CLASSQUEST_DATA * lpData = this->GetQuestData(lpArea->iQuestIndex);

	if (lpData == NULL)
	{
		g_Log.Add("%s[FATAL] wrong quest index!!!.(instance:%d) (questidx:%d)", this->m_szLogTag, lpArea->iInstanceIndex, lpArea->iQuestIndex);
		return;
	}

	for (size_t i = 0; i < lpData->vecSpawn.size(); i++)
	{
		int iIndex = gObjAddMonster(lpArea->iMapNumber);

		if (iIndex < 0)
		{
			g_Log.Add("%s[ERROR] %s add monster error (%d)", this->m_szLogTag, __FUNCTION__, iIndex);
			return;
		}

		LPOBJ lpMonster = &gObj[iIndex];
		CLASSQUEST_SPAWN & Spawn = lpData->vecSpawn[i];

		gObjSetMonster(iIndex, Spawn.wClass);
		lpMonster->MapNumber = lpArea->iMapNumber;
		lpMonster->m_PosNum = -1;
		lpMonster->X = Spawn.btX;
		lpMonster->Y = Spawn.btY;
		lpMonster->TX = lpMonster->X;
		lpMonster->TY = lpMonster->Y;
		lpMonster->MTX = lpMonster->X;
		lpMonster->MTY = lpMonster->Y;
		lpMonster->m_OldX = lpMonster->X;
		lpMonster->m_OldY = lpMonster->Y;
		lpMonster->StartX = Spawn.btX;
		lpMonster->StartY = Spawn.btY;
		lpMonster->Dir = 1;
		lpMonster->MaxRegenTime = 1000;

		this->RebalanceMonster(lpArea->iQuestIndex, iIndex);
		g_InstanceSystemMgr->AddInstanceMonster(lpArea->iInstanceIndex, iIndex);
	}
}

void CClassQuestZone::DeleteAllQuestMonsters(CLASSQUEST_AREA * lpArea)
{
	if (g_InstanceSystemMgr == NULL)
	{
		return;
	}

	g_InstanceSystemMgr->DeleteAllInstanceMonster(lpArea->iInstanceIndex);
	g_Log.Add("%s [%d] Delete All Monster.", this->m_szLogTag, lpArea->iInstanceIndex);
}

// MonsterBalance of the quest: multipliers of the damage and the defense
void CClassQuestZone::RebalanceMonster(int iQuestIndex, int iMonsterIndex)
{
	if (ObjectMaxRange(iMonsterIndex) == false || gObj[iMonsterIndex].Type != OBJ_MONSTER)
	{
		return;
	}

	LPOBJ lpMonster = &gObj[iMonsterIndex];
	std::map<int, std::map<int, CLASSQUEST_BALANCE> >::iterator itQuest = this->m_mapBalance.find(iQuestIndex);

	if (itQuest == this->m_mapBalance.end())
	{
		g_Log.Add("%s[ERROR] %s not found rebalance quest data (%d)", this->m_szLogTag, __FUNCTION__, iQuestIndex);
		return;
	}

	std::map<int, CLASSQUEST_BALANCE>::iterator it = itQuest->second.find(lpMonster->Class);

	if (it == itQuest->second.end())
	{
		g_Log.Add("%s[ERROR] %s not found rebalance monster data (%d)(%d)", this->m_szLogTag, __FUNCTION__, iQuestIndex, lpMonster->Class);
		return;
	}

	lpMonster->m_AttackDamageMin = (int)(lpMonster->m_AttackDamageMin * it->second.fDamageMin);
	lpMonster->m_AttackDamageMax = (int)(lpMonster->m_AttackDamageMax * it->second.fDamageMax);
	lpMonster->m_Defense = (int)(lpMonster->m_Defense * it->second.fDefense);
}

void CClassQuestZone::SendQuestTimeInfo(CLASSQUEST_AREA * lpArea, BYTE btStop)	// A5:01 event timer, type 5
{
	for (int i = 0; i < CLASSQUEST_MAX_AREA_USER; i++)
	{
		if (ObjectMaxRange(lpArea->iUser[i]) == true)
		{
			GSProtocol.GCEventTimerSend(lpArea->iUser[i], (int)lpArea->i64RemainTime, 0, 5, btStop);
		}
	}
}

// ------------------------------------------------------------------ C4thClassQuest

C4thClassQuest::C4thClassQuest() : CClassQuestZone(EN_INSTANCE_CONTENTS_TYPE_4TH_QUEST, "Zone4thQuest", "[4TH QUEST]", 766, 147, 29, 537, 540)
{
}

C4thClassQuest::~C4thClassQuest()
{
}

bool C4thClassQuest::IsKillTarget(CLASSQUEST_DATA * lpData, int iMonsterClass)	// dump 140083CE0
{
	return lpData->iConditionType == CLASSQUEST_CONDITION_KILL && lpData->iConditionSubType == iMonsterClass;
}

int C4thClassQuest::GetKillGoal(CLASSQUEST_DATA * lpData)
{
	return lpData->iConditionValue;
}

// S22 IGC.GameServer_R_dump.exe sub_140084980 (TMonsterSkillManager::FindMonsterSkillUnit): the quest of the area of Cent (763),
// SubValue 0 three skills, 1 six skills, 1 without an area or quest
int C4thClassQuest::GetCentSkillCount(LPOBJ lpMonster)
{
	CLASSQUEST_AREA * lpArea = this->GetMonsterArea(lpMonster->m_Index);

	if (lpArea == NULL)
	{
		return 1;
	}

	CLASSQUEST_DATA * lpData = this->GetQuestData(lpArea->iQuestIndex);

	if (lpData == NULL)
	{
		return 1;
	}

	if (lpData->iConditionSubValue == 0)
	{
		return 3;
	}

	return (lpData->iConditionSubValue == 1) ? 6 : 1;
}

// gObjMonster attack proc of Cent (763): the skill 6 after the element 0x2A, else any skill
void C4thClassQuest::CentAttack(LPOBJ lpMonster)
{
	CLASSQUEST_AREA * lpArea = this->GetMonsterArea(lpMonster->m_Index);

	if (lpArea == NULL)
	{
		return;
	}

	int iTarget = lpMonster->TargetNumber;

	if (iTarget < 0 || gObjIsConnected(iTarget) == FALSE)
	{
		return;
	}

	if (lpArea->bSkillFlag == true)
	{
		TMonsterSkillManager::UseMonsterSkill(lpMonster->m_Index, iTarget, 0, 6, NULL);
		lpArea->bSkillFlag = false;
	}
	else
	{
		TMonsterSkillManager::UseMonsterSkill(lpMonster->m_Index, iTarget, 0, -1, NULL);
	}
}

// gObjMonsterBaseAct: Cent out of range lands next to the target (within 2)
void C4thClassQuest::CentJump(LPOBJ lpMonster, int iTargetIndex)
{
	CLASSQUEST_AREA * lpArea = this->GetMonsterArea(lpMonster->m_Index);

	if (lpArea == NULL || iTargetIndex == -1)
	{
		return;
	}

	if (lpArea->bSkillFlag == true)
	{
		TMonsterSkillManager::UseMonsterSkill(lpMonster->m_Index, iTargetIndex, 0, 6, NULL);
		lpArea->bSkillFlag = false;
		lpMonster->NextActionTime = 400;
		return;
	}

	if (gObj[iTargetIndex].MapNumber != lpMonster->MapNumber || gObjIsConnected(iTargetIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpTargetObj = &gObj[iTargetIndex];
	short sX = 0, sY = 0;

	if (this->GetBoxPosition(lpMonster->MapNumber, lpTargetObj->X - 2, lpTargetObj->Y - 2, lpTargetObj->X + 2, lpTargetObj->Y + 2, sX, sY) == false)
	{
		return;
	}

	GSProtocol.GCMagicAttackNumberSend(lpMonster, 6, lpMonster->m_Index, 0);
	g_Log.Add("[%s] Warp [%d,%d] -> [%d,%d]", lpMonster->Name, lpMonster->X, lpMonster->Y, sX, sY);
	gObjTeleportMagicUse(lpMonster->m_Index, (BYTE)sX, (BYTE)sY);
	lpMonster->m_ActState.Attack = 0;
	lpMonster->m_ActState.Move = 0;
	lpMonster->TargetNumber = -1;
	lpMonster->NextActionTime = 400;
}

void C4thClassQuest::SetSkillFlag(int iMonsterIndex)	// monster skill element 0x2A
{
	CLASSQUEST_AREA * lpArea = this->GetMonsterArea(iMonsterIndex);

	if (lpArea != NULL)
	{
		lpArea->bSkillFlag = true;
	}
}

bool C4thClassQuest::GetBoxPosition(int iMapNumber, int iX1, int iY1, int iX2, int iY2, short & sX, short & sY)	// dump C4thClassQuest::GetBoxPosition
{
	if (MAX_MAP_RANGE(iMapNumber) == FALSE || iX2 <= iX1 || iY2 <= iY1)
	{
		return false;
	}

	for (int i = 0; i < 100; i++)
	{
		int iX = iX1 + rand() % (iX2 - iX1);
		int iY = iY1 + rand() % (iY2 - iY1);

		if ((MapC[iMapNumber].GetAttr(iX, iY) & 0x0D) == 0)
		{
			sX = iX;
			sY = iY;
			return true;
		}
	}

	return false;
}

// ------------------------------------------------------------------ C5thClassQuest

C5thClassQuest::C5thClassQuest() : CClassQuestZone(EN_INSTANCE_CONTENTS_TYPE_5TH_QUEST, "Zone5thQuest", "[5TH QUEST]", 941, 103, 29, 691, 692)
{
}

C5thClassQuest::~C5thClassQuest()
{
}

bool C5thClassQuest::LoadExtra(pugi::xml_node & Root)	// GiantTypeAwardRate
{
	this->m_mapGiantRate.clear();

	for (pugi::xml_node Giant = Root.child("GiantTypeAwardRate").child("Giant"); Giant; Giant = Giant.next_sibling())
	{
		int iType = Giant.attribute("Type").as_int(0);

		if (iType < 1 || iType > MAX_VIP_GIANT_TYPE)
		{
			g_Log.MsgBox("Error - Invalid Giant type in %s", "5thQuestArea.xml");
			continue;
		}

		this->m_mapGiantRate[iType] = Giant.attribute("Rate").as_int(0);
	}

	return true;
}

bool C5thClassQuest::IsKillTarget(CLASSQUEST_DATA * lpData, int iMonsterClass)	// dump 140098D50
{
	return lpData->iConditionSubType == iMonsterClass;
}

int C5thClassQuest::GetKillGoal(CLASSQUEST_DATA * lpData)
{
	return lpData->iConditionSubValue;
}

void C5thClassQuest::OnStandby(CLASSQUEST_AREA * lpArea)
{
	this->DelUserBuff(lpArea);
	this->SendQuestTimeInfo(lpArea, 1);
}

void C5thClassQuest::OnPlaying(CLASSQUEST_AREA * lpArea)
{
	this->SetUserBuff(lpArea);
}

int C5thClassQuest::GetQuestBuff(int iQuestIndex)	// New Power Nuke / Bolt / Wide Area
{
	switch (iQuestIndex)
	{
		case 10:	return BUFFTYPE_ADDITIONAL_NUKE_DAMAGE;
		case 11:	return BUFFTYPE_ADDITIONAL_BOLT_DAMAGE;
		case 12:	return BUFFTYPE_ADDITIONAL_WIDE_AREA_DAMAGE;
	}

	return -1;
}

void C5thClassQuest::SetUserBuff(CLASSQUEST_AREA * lpArea)	// dump C5thClassQuest::SetUserBuff
{
	int iBuff = this->GetQuestBuff(lpArea->iQuestIndex);

	if (iBuff == -1)
	{
		g_Log.Add("%s[ERROR] %s invalid BuffIndex (%d)", this->m_szLogTag, __FUNCTION__, lpArea->iInstanceIndex);
		return;
	}

	for (int i = 0; i < CLASSQUEST_MAX_AREA_USER; i++)
	{
		if (ObjectMaxRange(lpArea->iUser[i]) == true)
		{
			gObjAddBuffEffect(&gObj[lpArea->iUser[i]], iBuff, 0, 0, 0, 0, 60);
		}
	}
}

void C5thClassQuest::DelUserBuff(CLASSQUEST_AREA * lpArea)	// dump C5thClassQuest::DelUserBuff
{
	int iBuff = this->GetQuestBuff(lpArea->iQuestIndex);

	if (iBuff == -1)
	{
		return;
	}

	for (int i = 0; i < CLASSQUEST_MAX_AREA_USER; i++)
	{
		if (ObjectMaxRange(lpArea->iUser[i]) == true)
		{
			gObjRemoveBuffEffect(&gObj[lpArea->iUser[i]], iBuff);
		}
	}
}

// quest reward 208 (dump CQuestInfo::QuestClear 14062EF1A / gObjSetCharacter 14065F9D4): a VIP user draws from the VIP
// GiantTypeAwardRate only (CVipSystem::GetCharExtValue type 2 field 8 -> 1404B6B20, empty pool -> 1); any other user
// draws from 5thQuestArea.xml (S22 IGC.GameServer_R_dump.exe sub_14009A1E0, result 0 -> 1)
BYTE C5thClassQuest::GetGiantType(LPOBJ lpObj)
{
	int iRate[MAX_VIP_GIANT_TYPE + 1] = { 0 };
	int iTotal = 0;
	bool bVipUser = g_VipSystem.IsVipUser(lpObj);

	if (bVipUser == true)
	{
		for (int i = 1; i <= MAX_VIP_GIANT_TYPE; i++)
		{
			iRate[i] = g_VipSystem.GetGiantTypeAwardRate(lpObj, i);
			iTotal += iRate[i];
		}
	}
	else
	{
		for (int i = 1; i <= MAX_VIP_GIANT_TYPE; i++)
		{
			std::map<int, int>::iterator it = this->m_mapGiantRate.find(i);
			iRate[i] = (it != this->m_mapGiantRate.end()) ? it->second : 0;
			iTotal += iRate[i];
		}
	}

	if (iTotal <= 0)
	{
		return 1;
	}

	int iRand = rand() % iTotal;

	for (int i = 1; i <= MAX_VIP_GIANT_TYPE; i++)
	{
		if (iRand < iRate[i])
		{
			return i;
		}

		iRand -= iRate[i];
	}

	return 1;
}
