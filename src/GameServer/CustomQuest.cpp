//////////////////////////////////////////////////////////////////////
// CustomQuest.cpp
#include "stdafx.h"
#include "CustomQuest.h"
#include "user.h"
#include "protocol.h"
#include "DSProtocol.h"
#include "TLog.h"
#include "configread.h"
#include "GMMng.h"
#include "NoticeSystem.h"
#include "MonsterAttr.h"
#include "Lang.h"
#include "zzzitem.h"
#include "SetItemOption.h"
#include "ItemOptionTypeMng.h"
#include "MasterLevelSkillTreeSystem.h"
#include "GameMain.h"
#include "winutil.h"

CCustomQuest g_CustomQuest;

CCustomQuest::CCustomQuest()
{
	this->Clear();
}

CCustomQuest::~CCustomQuest()
{
}

void CCustomQuest::Clear()
{
	this->m_mapQuest.clear();
	this->m_bEnable = false;
	this->m_wNpcId = 0;
	this->m_btNpcMap = 0;
	this->m_btNpcX = 0;
	this->m_btNpcY = 0;
	this->m_bUseRGB = false;
	memset(this->m_btRGB, 0, sizeof(this->m_btRGB));
	this->m_bSavePoints = false;
	this->m_vtText.clear();
	this->m_vtCommand.clear();
}

void CCustomQuest::Load(LPSTR szFile)
{
	this->Clear();

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		return;
	}

	pugi::xml_node main = file.child("QuestSystem");

	this->m_bEnable = main.attribute("Enabled").as_bool(false);

	pugi::xml_node general = main.child("General");

	this->m_wNpcId = general.attribute("NPCId").as_int(0);
	this->m_btNpcMap = general.attribute("NPCMap").as_int(0);
	this->m_btNpcX = general.attribute("NPCX").as_int(0);
	this->m_btNpcY = general.attribute("NPCY").as_int(0);
	this->m_bUseRGB = general.attribute("UseRGB").as_bool(false);
	this->m_bSavePoints = general.attribute("SavePoints").as_bool(false);

	std::string strRGB = general.attribute("MsgColorRGB").as_string("");	// boost char_separator ",", empty tokens dropped
	size_t iPos = 0;
	int iColor = 0;

	while (iColor < 3 && iPos < strRGB.size())
	{
		size_t iEnd = strRGB.find(',', iPos);

		if (iEnd == std::string::npos)
		{
			iEnd = strRGB.size();
		}

		if (iEnd > iPos)
		{
			this->m_btRGB[iColor++] = (BYTE)atoi(strRGB.substr(iPos, iEnd - iPos).c_str());
		}

		iPos = iEnd + 1;
	}

	for (pugi::xml_node quest = main.child("QuestList").child("Quest"); quest; quest = quest.next_sibling())
	{
		CUSTOM_QUEST Quest;

		Quest.iID = quest.attribute("ID").as_int(0);
		Quest.bGlobalNotice = quest.attribute("GlobalNotice").as_bool(false);
		Quest.strName = quest.attribute("QuestName").as_string("");
		Quest.sStartType = quest.attribute("StartType").as_int(0);
		Quest.sQuestKind = quest.attribute("QuestKind").as_int(0);
		Quest.sMinLevel = quest.attribute("MinLevel").as_int(0);
		Quest.sMaxLevel = quest.attribute("MaxLevel").as_int(0);
		Quest.sMonsterId = quest.attribute("MonsterId").as_int(0);
		Quest.wItemType = (WORD)ITEMGET(quest.attribute("ItemCat").as_int(0), quest.attribute("ItemIndex").as_int(0));
		Quest.btItemMinLevel = quest.attribute("ItemMinLevel").as_int(0);
		Quest.btItemMaxLevel = quest.attribute("ItemMaxLevel").as_int(0);
		Quest.sCount = quest.attribute("ItemCount").as_int(0);

		pugi::xml_node reward = quest.child("Reward");

		Quest.Reward.iZen = reward.attribute("Zen").as_int(0);
		Quest.Reward.iRuud = reward.attribute("Ruud").as_int(0);
		Quest.Reward.iGoblinPoint = reward.attribute("GoblinPoint").as_int(0);
		Quest.Reward.iWCoin = reward.attribute("WCoin").as_int(0);
		Quest.Reward.iLevels = reward.attribute("Levels").as_int(0);
		Quest.Reward.iResets = reward.attribute("Resets").as_int(0);
		Quest.Reward.iLevelUpPoints = reward.attribute("LvlUpPOints").as_int(0);

		for (pugi::xml_node item = reward.child("Item"); item; item = item.next_sibling())
		{
			CUSTOM_QUEST_REWARD_ITEM Item;

			Item.wItemType = (WORD)ITEMGET(item.attribute("Cat").as_int(0), item.attribute("Index").as_int(0));
			Item.btMinLevel = item.attribute("MinLevel").as_int(0);
			Item.btMaxLevel = item.attribute("MaxLevel").as_int(0);
			Item.btExcOptCount = item.attribute("ExcOptCount").as_int(0);
			Item.btSocketSlotCount = item.attribute("SocketSlotCount").as_int(0);
			Item.btDurability = item.attribute("Durability").as_int(0);
			Item.btAncient = item.attribute("Ancient").as_int(0);
			Item.btLuck = item.attribute("Luck").as_int(0);
			Item.btSkill = item.attribute("Skill").as_int(0);
			Item.btOption = item.attribute("Option").as_int(0);
			Item.btElemental = item.attribute("Elemental").as_int(0);
			Item.iPeriod = item.attribute("Period").as_int(0);

			Quest.Reward.vtItem.push_back(Item);
		}

		this->m_mapQuest.insert(std::pair<int, CUSTOM_QUEST>(Quest.iID, Quest));	// dump 1402D73D0: the first one of an ID stays
	}

	for (pugi::xml_node parameter = main.child("Command").child("Parameter"); parameter; parameter = parameter.next_sibling())
	{
		CUSTOM_QUEST_TEXT Command;

		Command.sID = parameter.attribute("ID").as_int(0);
		Command.strText = parameter.attribute("Text").as_string("");

		this->m_vtCommand.push_back(Command);
	}

	for (pugi::xml_node text = main.child("Language").child("Text"); text; text = text.next_sibling())
	{
		CUSTOM_QUEST_TEXT Text;

		Text.sID = text.attribute("ID").as_int(0);
		Text.strText = text.attribute("Text").as_string("");

		this->m_vtText.push_back(Text);
	}
}

// dump 1402D71A0
bool CCustomQuest::IsQuestNpc(LPOBJ lpNpc)
{
	return lpNpc->Class == this->m_wNpcId && lpNpc->MapNumber == this->m_btNpcMap && lpNpc->X == this->m_btNpcX && lpNpc->Y == this->m_btNpcY;
}

// dump 1402D6490
CUSTOM_QUEST * CCustomQuest::GetQuest(int iIndex)
{
	std::map<int, CUSTOM_QUEST>::iterator it = this->m_mapQuest.find(iIndex);

	if (it == this->m_mapQuest.end())
	{
		return NULL;
	}

	return &it->second;
}

// dump 1402D64E0: "" when the ID is not in <Language>
const char * CCustomQuest::GetText(int iTextID)
{
	for (std::vector<CUSTOM_QUEST_TEXT>::iterator it = this->m_vtText.begin(); it != this->m_vtText.end(); it++)
	{
		if (it->sID == iTextID)
		{
			return it->strText.c_str();
		}
	}

	return "";
}

// dump 1402D65B0: UseRGB color notice (FA:10) or a normal message
void CCustomQuest::SendMsg(int aIndex, const char * szFormat, ...)
{
	char szMsg[512] = { 0 };
	va_list pArguments;

	va_start(pArguments, szFormat);
	vsprintf_s(szMsg, sizeof(szMsg), szFormat, pArguments);
	va_end(pArguments);

	if (this->m_bUseRGB == true)
	{
		g_NoticeSystem.SendColorNotice(aIndex, szMsg, this->m_btRGB);
	}
	else
	{
		MsgOutput(aIndex, "%s", szMsg);
	}
}

static const char * CustomQuestMonsterName(int iClass)
{
	LPMONSTER_ATTRIBUTE lpAttr = gMAttr.GetAttr(iClass);

	return (lpAttr != NULL) ? lpAttr->m_Name : "";
}

// dump 1402D6520
void CCustomQuest::StartQuest(int aIndex, int iIndex)
{
	if (this->GetQuest(iIndex) == NULL)
	{
		MsgOutput(aIndex, "Start failed. Contact admin. Index: %d", iIndex);
		return;
	}

	USER_DATA * lpUser = gObj[aIndex].m_PlayerData;

	lpUser->m_iCustomQuestState = CUSTOM_QUEST_STATE_PROGRESS;
	lpUser->m_iCustomQuestIndex = iIndex;
	lpUser->m_iCustomQuestCount = 0;

	this->Status(aIndex);
}

// dump 1402D6A90, command parameter 0
void CCustomQuest::Status(int aIndex)
{
	USER_DATA * lpUser = gObj[aIndex].m_PlayerData;

	if (lpUser->m_iCustomQuestState == CUSTOM_QUEST_STATE_NONE || lpUser->m_iCustomQuestState == CUSTOM_QUEST_STATE_FINISHED)
	{
		MsgOutput(aIndex, (char *)this->GetText(CUSTOM_QUEST_TEXT_NOT_STARTED));
		return;
	}

	CUSTOM_QUEST * lpQuest = this->GetQuest(lpUser->m_iCustomQuestIndex);

	if (lpQuest == NULL)
	{
		return;
	}

	this->SendMsg(aIndex, this->GetText(CUSTOM_QUEST_TEXT_NAME), lpQuest->strName.c_str());

	if (lpQuest->sQuestKind == CUSTOM_QUEST_KIND_KILL)
	{
		this->SendMsg(aIndex, this->GetText(CUSTOM_QUEST_TEXT_KILL_PROGRESS), CustomQuestMonsterName(lpQuest->sMonsterId),
			lpUser->m_iCustomQuestCount, lpQuest->sCount);
	}
	else if (lpQuest->sQuestKind == CUSTOM_QUEST_KIND_ITEM)
	{
		int iCount = gObjGetItemCountLevelRange(aIndex, lpQuest->wItemType, lpQuest->btItemMinLevel, lpQuest->btItemMaxLevel);

		this->SendMsg(aIndex, this->GetText(CUSTOM_QUEST_TEXT_ITEM_PROGRESS), ItemAttribute[lpQuest->wItemType].Name, iCount, lpQuest->sCount);
	}
}

// dump 1402D5FB0 / 1402D6860: reward, notice to every user
void CCustomQuest::FinishQuest(int aIndex, CUSTOM_QUEST * lpQuest)
{
	gObj[aIndex].m_PlayerData->m_iCustomQuestState = CUSTOM_QUEST_STATE_FINISHED;
	this->Reward(aIndex, &lpQuest->Reward);
	this->SendMsg(aIndex, this->GetText(CUSTOM_QUEST_TEXT_FINISHED));

	if (lpQuest->bGlobalNotice == true)
	{
		char szNotice[256] = { 0 };

		sprintf(szNotice, this->GetText(CUSTOM_QUEST_TEXT_GLOBAL_NOTICE), gObj[aIndex].Name);

		for (int n = g_ConfigRead.server.GetObjectStartUserIndex(); n < g_ConfigRead.server.GetObjectMax(); n++)
		{
			GSProtocol.GCServerMsgStringSend(szNotice, n, 0);
		}
	}
}

// dump 1402D6860, command parameter 1
void CCustomQuest::Finish(int aIndex)
{
	USER_DATA * lpUser = gObj[aIndex].m_PlayerData;

	if (lpUser->m_iCustomQuestState != CUSTOM_QUEST_STATE_COMPLETE)
	{
		this->Status(aIndex);
		return;
	}

	CUSTOM_QUEST * lpQuest = this->GetQuest(lpUser->m_iCustomQuestIndex);

	if (lpQuest == NULL)
	{
		return;
	}

	if (lpQuest->sQuestKind == CUSTOM_QUEST_KIND_ITEM)
	{
		int iCount = gObjGetItemCountLevelRange(aIndex, lpQuest->wItemType, lpQuest->btItemMinLevel, lpQuest->btItemMaxLevel);

		if (iCount < lpQuest->sCount)
		{
			lpUser->m_iCustomQuestState = CUSTOM_QUEST_STATE_PROGRESS;
			this->SendMsg(aIndex, this->GetText(CUSTOM_QUEST_TEXT_COLLECT), lpQuest->sCount, ItemAttribute[lpQuest->wItemType].Name);
			this->SendMsg(aIndex, this->GetText(CUSTOM_QUEST_TEXT_ITEM_PROGRESS), ItemAttribute[lpQuest->wItemType].Name, iCount, lpQuest->sCount);
			return;
		}

		gObjDeleteItemCountLevelRange(aIndex, lpQuest->wItemType, lpQuest->btItemMinLevel, lpQuest->btItemMaxLevel, lpQuest->sCount);
	}

	this->FinishQuest(aIndex, lpQuest);
}

// dump 1402D6670, command parameter 2: next quest of the level of the character (level + master level)
void CCustomQuest::StartNext(int aIndex)
{
	LPOBJ lpObj = &gObj[aIndex];
	USER_DATA * lpUser = lpObj->m_PlayerData;

	if (lpUser->m_iCustomQuestState != CUSTOM_QUEST_STATE_NONE && lpUser->m_iCustomQuestState != CUSTOM_QUEST_STATE_FINISHED)
	{
		return;
	}

	for (int iIndex = lpUser->m_iCustomQuestIndex + 1; iIndex < (int)this->m_mapQuest.size(); iIndex++)
	{
		CUSTOM_QUEST * lpQuest = this->GetQuest(iIndex);

		if (lpQuest == NULL)
		{
			this->SendMsg(aIndex, this->GetText(CUSTOM_QUEST_TEXT_NO_QUEST));
			return;
		}

		int iLevel = lpObj->Level + lpUser->MasterLevel;

		if (lpQuest->sMinLevel > iLevel)
		{
			this->SendMsg(aIndex, this->GetText(CUSTOM_QUEST_TEXT_LEVEL), lpQuest->sMinLevel);
			return;
		}

		if (iLevel > lpQuest->sMaxLevel)
		{
			continue;
		}

		if (lpQuest->sStartType == CUSTOM_QUEST_START_COMMAND)
		{
			this->StartQuest(aIndex, iIndex);
		}
		else if (lpQuest->sStartType == CUSTOM_QUEST_START_NPC)
		{
			this->SendMsg(aIndex, this->GetText(CUSTOM_QUEST_TEXT_GO_TO_NPC), CustomQuestMonsterName(this->m_wNpcId),
				Lang.GetMap(0, this->m_btNpcMap), this->m_btNpcX, this->m_btNpcY);
		}

		return;
	}
}

// dump 1402D6820, command parameter 3 (GM)
void CCustomQuest::Cancel(int aIndex)
{
	gObj[aIndex].m_PlayerData->m_iCustomQuestState = CUSTOM_QUEST_STATE_FINISHED;
	MsgOutput(aIndex, "Quest canceled");
}

// dump ManagementProc 548: /customquest <status | finish | start | cancel name>, parameter texts of <Command> by order
void CCustomQuest::Command(LPOBJ lpObj, LPSTR szParameter, LPSTR szName)
{
	int aIndex = lpObj->m_Index;

	if (szParameter == NULL)
	{
		MsgOutput(aIndex, "Invalid command parameters");
		return;
	}

	for (int i = 0; i < MAX_CUSTOM_QUEST_COMMAND; i++)
	{
		if (i >= (int)this->m_vtCommand.size())	// std::vector::at of the dump
		{
			return;
		}

		if (strcmp(szParameter, this->m_vtCommand[i].strText.c_str()) != 0)
		{
			continue;
		}

		switch (i)
		{
			case CUSTOM_QUEST_COMMAND_STATUS:
				this->Status(aIndex);
				break;

			case CUSTOM_QUEST_COMMAND_FINISH:
				this->Finish(aIndex);
				break;

			case CUSTOM_QUEST_COMMAND_START:
				this->StartNext(aIndex);
				break;

			case CUSTOM_QUEST_COMMAND_CANCEL:
				{
					if ((lpObj->Authority & 2) != 2 && (lpObj->Authority & 0x20) != 0x20)
					{
						MsgOutput(aIndex, "No access");
						break;
					}

					if (szName == NULL)
					{
						MsgOutput(aIndex, "Invalid character name");
						break;
					}

					LPOBJ lpTargetObj = gObjFind(szName);

					if (lpTargetObj == NULL)
					{
						MsgOutput(aIndex, "[%s] Not online", szName);
						break;
					}

					this->Cancel(lpTargetObj->m_Index);
					MsgOutput(aIndex, "Quest cancelled for %s", lpTargetObj->Name);
				}
				break;
		}

		return;
	}
}

// dump 1402D5FB0, NpcTalk with the NPC of <General>
void CCustomQuest::NpcTalk(int aIndex)
{
	LPOBJ lpObj = &gObj[aIndex];
	USER_DATA * lpUser = lpObj->m_PlayerData;

	while (lpUser->m_iCustomQuestState == CUSTOM_QUEST_STATE_PROGRESS)
	{
		CUSTOM_QUEST * lpQuest = this->GetQuest(lpUser->m_iCustomQuestIndex);

		if (lpQuest == NULL)
		{
			return;
		}

		this->SendMsg(aIndex, this->GetText(CUSTOM_QUEST_TEXT_NAME), lpQuest->strName.c_str());

		if (lpQuest->sQuestKind == CUSTOM_QUEST_KIND_KILL)
		{
			if (gMAttr.GetAttr(lpQuest->sMonsterId) != NULL)
			{
				this->SendMsg(aIndex, this->GetText(CUSTOM_QUEST_TEXT_KILL), lpQuest->sCount, CustomQuestMonsterName(lpQuest->sMonsterId));
			}

			return;
		}

		if (lpQuest->sQuestKind != CUSTOM_QUEST_KIND_ITEM)
		{
			return;
		}

		if (lpQuest->sCount < gObjGetItemCountLevelRange(aIndex, lpQuest->wItemType, lpQuest->btItemMinLevel, lpQuest->btItemMaxLevel))
		{
			this->SendMsg(aIndex, this->GetText(CUSTOM_QUEST_TEXT_COLLECT), lpQuest->sCount, ItemAttribute[lpQuest->wItemType].Name);	// the dump only takes the exact count
			return;
		}

		lpUser->m_iCustomQuestState = CUSTOM_QUEST_STATE_COMPLETE;
	}

	if (lpUser->m_iCustomQuestState == CUSTOM_QUEST_STATE_COMPLETE)
	{
		CUSTOM_QUEST * lpQuest = this->GetQuest(lpUser->m_iCustomQuestIndex);

		if (lpQuest == NULL)
		{
			return;
		}

		if (lpQuest->sQuestKind == CUSTOM_QUEST_KIND_ITEM)
		{
			int iCount = gObjGetItemCountLevelRange(aIndex, lpQuest->wItemType, lpQuest->btItemMinLevel, lpQuest->btItemMaxLevel);

			if (iCount < lpQuest->sCount)
			{
				lpUser->m_iCustomQuestState = CUSTOM_QUEST_STATE_PROGRESS;
				this->SendMsg(aIndex, this->GetText(CUSTOM_QUEST_TEXT_COLLECT), lpQuest->sCount, ItemAttribute[lpQuest->wItemType].Name);
				this->SendMsg(aIndex, this->GetText(CUSTOM_QUEST_TEXT_ITEM_PROGRESS), ItemAttribute[lpQuest->wItemType].Name, iCount, lpQuest->sCount);
				return;
			}

			gObjDeleteItemCountLevelRange(aIndex, lpQuest->wItemType, lpQuest->btItemMinLevel, lpQuest->btItemMaxLevel, lpQuest->sCount);
		}

		this->FinishQuest(aIndex, lpQuest);
		return;
	}

	int iIndex;

	if (lpUser->m_iCustomQuestState == CUSTOM_QUEST_STATE_FINISHED)
	{
		iIndex = lpUser->m_iCustomQuestIndex + 1;

		if (iIndex == (int)this->m_mapQuest.size())
		{
			this->SendMsg(aIndex, this->GetText(CUSTOM_QUEST_TEXT_NO_QUEST));
			return;
		}
	}
	else if (lpUser->m_iCustomQuestState == CUSTOM_QUEST_STATE_NONE)
	{
		iIndex = lpUser->m_iCustomQuestIndex;
	}
	else
	{
		return;
	}

	for (; iIndex < (int)this->m_mapQuest.size(); iIndex++)
	{
		CUSTOM_QUEST * lpQuest = this->GetQuest(iIndex);

		if (lpQuest == NULL)
		{
			this->SendMsg(aIndex, this->GetText(CUSTOM_QUEST_TEXT_NO_QUEST));
			return;
		}

		int iLevel = lpObj->Level + lpUser->MasterLevel;

		if (lpQuest->sMinLevel > iLevel)
		{
			this->SendMsg(aIndex, this->GetText(CUSTOM_QUEST_TEXT_LEVEL), lpQuest->sMinLevel);
			return;
		}

		if (iLevel > lpQuest->sMaxLevel)
		{
			continue;
		}

		if (lpQuest->sStartType == CUSTOM_QUEST_START_COMMAND)
		{
			this->SendMsg(aIndex, this->GetText(CUSTOM_QUEST_TEXT_USE_COMMAND));
		}
		else if (lpQuest->sStartType == CUSTOM_QUEST_START_NPC)
		{
			this->StartQuest(aIndex, iIndex);
		}

		return;
	}
}

// dump 1402D6C10, gObjMonsterDieGiveItem: kills of the monster of a kill quest
void CCustomQuest::MonsterKill(LPOBJ lpObj, LPOBJ lpMonsterObj)
{
	if (this->m_bEnable == false || lpObj->Type != OBJ_USER || gObjIsConnected(lpObj->m_Index) == FALSE)
	{
		return;
	}

	USER_DATA * lpUser = lpObj->m_PlayerData;

	if (lpUser->m_iCustomQuestState != CUSTOM_QUEST_STATE_PROGRESS)
	{
		return;
	}

	CUSTOM_QUEST * lpQuest = this->GetQuest(lpUser->m_iCustomQuestIndex);	// the dump uses std::map::operator[]

	if (lpQuest == NULL || lpQuest->sMonsterId != lpMonsterObj->Class)
	{
		return;
	}

	lpUser->m_iCustomQuestCount++;

	if (lpUser->m_iCustomQuestCount < lpQuest->sCount)
	{
		this->SendMsg(lpObj->m_Index, this->GetText(CUSTOM_QUEST_TEXT_KILL_PROGRESS), CustomQuestMonsterName(lpQuest->sMonsterId),
			lpUser->m_iCustomQuestCount, lpQuest->sCount);
		return;
	}

	this->SendMsg(lpObj->m_Index, this->GetText(CUSTOM_QUEST_TEXT_OBJECTIVE_DONE));
	this->SendMsg(lpObj->m_Index, this->GetText(CUSTOM_QUEST_TEXT_KILL_PROGRESS), CustomQuestMonsterName(lpQuest->sMonsterId),
		lpQuest->sCount, lpQuest->sCount);
	lpUser->m_iCustomQuestState = CUSTOM_QUEST_STATE_COMPLETE;
}

// dump 1402D6F50, CGItemGetRequest: items of the quest picked up (the dump does not check the quest kind)
void CCustomQuest::ItemGet(LPOBJ lpObj, WORD wItemType, BYTE btItemLevel)
{
	if (this->m_bEnable == false)
	{
		return;
	}

	USER_DATA * lpUser = lpObj->m_PlayerData;

	if (lpUser->m_iCustomQuestState != CUSTOM_QUEST_STATE_PROGRESS)
	{
		return;
	}

	CUSTOM_QUEST * lpQuest = this->GetQuest(lpUser->m_iCustomQuestIndex);	// the dump uses std::map::operator[]

	if (lpQuest == NULL || lpQuest->wItemType != wItemType || btItemLevel < lpQuest->btItemMinLevel || btItemLevel > lpQuest->btItemMaxLevel)
	{
		return;
	}

	int iCount = gObjGetItemCountLevelRange(lpObj->m_Index, lpQuest->wItemType, lpQuest->btItemMinLevel, lpQuest->btItemMaxLevel);

	if (iCount < lpQuest->sCount)
	{
		this->SendMsg(lpObj->m_Index, this->GetText(CUSTOM_QUEST_TEXT_ITEM_PROGRESS), ItemAttribute[lpQuest->wItemType].Name, iCount, lpQuest->sCount);
		return;
	}

	this->SendMsg(lpObj->m_Index, this->GetText(CUSTOM_QUEST_TEXT_OBJECTIVE_DONE));
	this->SendMsg(lpObj->m_Index, this->GetText(CUSTOM_QUEST_TEXT_RETURN), CustomQuestMonsterName(this->m_wNpcId),
		Lang.GetMap(0, this->m_btNpcMap), this->m_btNpcX, this->m_btNpcY);
	this->SendMsg(lpObj->m_Index, this->GetText(CUSTOM_QUEST_TEXT_ITEM_PROGRESS), ItemAttribute[lpQuest->wItemType].Name, lpQuest->sCount, lpQuest->sCount);
	lpUser->m_iCustomQuestState = CUSTOM_QUEST_STATE_COMPLETE;
}

// dump 1402D5B30 CCustomQuest::Reward
void CCustomQuest::Reward(int aIndex, CUSTOM_QUEST_REWARD * lpReward)
{
	LPOBJ lpObj = &gObj[aIndex];
	USER_DATA * lpUser = lpObj->m_PlayerData;

	if (lpReward->iRuud > 0)
	{
		lpUser->Ruud = gObjAddCapped(lpUser->Ruud, lpReward->iRuud, MAX_RUUD_CAP);	// [AUDITFIX-9]
		GSProtocol.GCSendRuud(aIndex, lpUser->Ruud, lpReward->iRuud, true);
	}

	if (lpReward->iZen > 0)
	{
		lpUser->Money = gObjAddCapped(lpUser->Money, lpReward->iZen, MAX_ZEN);	// [AUDITFIX-9]
		GSProtocol.GCMoneySend(aIndex, lpUser->Money);
	}

	if (lpReward->iWCoin > 0)
	{
		cManager.CoinAdd(aIndex, 0, lpReward->iWCoin, "CCustomQuest::Reward", 796);
	}

	if (lpReward->iGoblinPoint > 0)
	{
		cManager.CoinAdd(aIndex, 1, lpReward->iGoblinPoint, "CCustomQuest::Reward", 796);
	}

	if (lpReward->iLevels > 0)
	{
		for (int i = 0; i < lpReward->iLevels; i++)
		{
			if (g_MasterLevelSkillTreeSystem.IsMasterLevelUser(lpObj) == true)	// dump 140528280: only the master levels are filled
			{
				lpUser->MasterExperience = lpUser->MasterNextExp;
			}

			gObjLevelUp(lpObj, 0, 0, "Custom Quest");
		}

		MsgOutput(aIndex, "Reward: +%d Levels", lpReward->iLevels);
	}

	if (lpReward->iResets > 0)
	{
		lpUser->m_iResets += lpReward->iResets;
		MsgOutput(aIndex, "Reward: +%d Resets", lpReward->iResets);
	}

	if (lpReward->iLevelUpPoints > 0)
	{
		lpUser->LevelUpPoint += lpReward->iLevelUpPoints;

		PMSG_LEVELUP_POINT pMsg;	// FA:90 stat 0 (PlayerData +116)

		memset(&pMsg, 0, sizeof(pMsg));
		PHeadSubSetB((LPBYTE)&pMsg, 0xFA, 0x90, sizeof(pMsg));
		pMsg.btStatType = 0;
		pMsg.wStatValue = lpUser->Strength;
		pMsg.iLevelUpPoint = lpUser->LevelUpPoint;
		IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));

		MsgOutput(aIndex, "Reward: +%d Level Up Point", lpReward->iLevelUpPoints);

		if (this->m_bSavePoints == true)
		{
			lpUser->m_iCustomQuestSavePoints += lpReward->iLevelUpPoints;
		}
	}

	for (std::vector<CUSTOM_QUEST_REWARD_ITEM>::iterator it = lpReward->vtItem.begin(); it != lpReward->vtItem.end(); it++)
	{
		BYTE btNewOption = 0;
		BYTE btSocketOption[5];

		memset(btSocketOption, 0xFF, sizeof(btSocketOption));

		if (it->btExcOptCount != 0)
		{
			if (GetItemKindA(it->wItemType) == ITEM_KIND_A_WING)	// dump 1406BE140
			{
				g_ItemOptionTypeMng.MakeWingExcOptionCount(it->wItemType, it->btExcOptCount, btNewOption, btSocketOption);
			}
			else
			{
				g_ItemOptionTypeMng.MakeExcOptionCount(it->wItemType, it->btExcOptCount, btNewOption, btSocketOption);
			}
		}

		int iLevel = it->btMinLevel;

		if (it->btMaxLevel - it->btMinLevel > 0)
		{
			iLevel += rand() % (it->btMaxLevel - it->btMinLevel);	// the dump never gives MaxLevel
		}

		BYTE btSetOption = 0;

		if (it->btAncient != 0 && gSetItemOption.IsSetItem(it->wItemType) != FALSE)
		{
			btSetOption = gSetItemOption.GenSetOption(it->wItemType);
		}

		ItemCreate(aIndex, GetItemCreateMapNumber(lpObj->MapNumber), lpObj->X, lpObj->Y, it->wItemType, iLevel, it->btDurability, it->btSkill, it->btLuck,
			it->btOption, aIndex, btNewOption, btSetOption, 60 * it->iPeriod, btSocketOption, it->btElemental);
	}

	g_Log.Add("[CustomQuest System][%s][%s] Quest reward: Zen: %d Ruud: %d GP: %d WCoin: %d Items: %d ", lpObj->AccountID, lpObj->Name,
		lpReward->iZen, lpReward->iRuud, lpReward->iGoblinPoint, lpReward->iWCoin, (int)lpReward->vtItem.size());
}

// dump 1403CE220, character join (DataServer character info)
void CCustomQuest::GDReqLoad(int aIndex)
{
	if (this->m_bEnable == false)
	{
		return;
	}

	SDHP_REQ_CUSTOM_QUEST_LOAD pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xC3, 0x81, sizeof(pMsg));
	pMsg.aIndex = aIndex;
	pMsg.iCharacterId = gObj[aIndex].m_PlayerData->m_iCharacterDbNumber;

	wsDataCli.DataSend((char *)&pMsg, sizeof(pMsg));
}

// dump 1403CE2B0
void CCustomQuest::DGAnsLoad(SDHP_ANS_CUSTOM_QUEST_LOAD * lpMsg)
{
	if (this->m_bEnable == false || ObjectMaxRange(lpMsg->aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[lpMsg->aIndex];

	if (lpObj->Type != OBJ_USER || lpObj->m_PlayerData == NULL)
	{
		return;
	}

	USER_DATA * lpUser = lpObj->m_PlayerData;

	if (lpUser->m_iCharacterDbNumber != lpMsg->iCharacterId)
	{
		g_Log.Add("[CustomQuest] DB_ID [%d][%s] dont match RECV Id [%d]", lpUser->m_iCharacterDbNumber, lpObj->Name, lpMsg->iCharacterId);
		return;
	}

	lpUser->m_iCustomQuestIndex = lpMsg->iQuestIndex;
	lpUser->m_iCustomQuestState = lpMsg->iState;
	lpUser->m_iCustomQuestCount = lpMsg->iCount;
	lpUser->m_iCustomQuestSavePoints = lpMsg->iSavePoints;

	g_Log.Add("[CustomQuest][%s][%s] Quest Data Set. Index[%d]State[%d] Count [%d]", lpObj->AccountID, lpObj->Name,
		lpMsg->iQuestIndex, lpMsg->iState, lpMsg->iCount);

	this->Status(lpObj->m_Index);
	lpUser->m_bCustomQuestLoaded = true;
}

// dump 1403CE3C0 (caller virtualized), character save
void CCustomQuest::GDReqSave(int aIndex)
{
	if (this->m_bEnable == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	USER_DATA * lpUser = lpObj->m_PlayerData;

	if (lpUser->m_bCustomQuestLoaded == false)
	{
		return;
	}

	SDHP_REQ_CUSTOM_QUEST_SAVE pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xC3, 0x80, sizeof(pMsg));
	pMsg.iCharacterId = lpUser->m_iCharacterDbNumber;
	pMsg.iQuestIndex = lpUser->m_iCustomQuestIndex;
	pMsg.iState = lpUser->m_iCustomQuestState;
	pMsg.iCount = lpUser->m_iCustomQuestCount;
	pMsg.iSavePoints = lpUser->m_iCustomQuestSavePoints;

	wsDataCli.DataSend((char *)&pMsg, sizeof(pMsg));

	g_Log.Add("[CustomQuest][%s][%s] Quest Data Save. Index[%d]State[%d] Count [%d]", lpObj->AccountID, lpObj->Name,
		lpUser->m_iCustomQuestIndex, lpUser->m_iCustomQuestState, lpUser->m_iCustomQuestCount);
}
