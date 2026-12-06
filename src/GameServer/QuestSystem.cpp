//////////////////////////////////////////////////////////////////////
// QuestSystem.cpp
#include "stdafx.h"
#include "QuestSystem.h"
#include "user.h"
#include "protocol.h"
#include "DSProtocol.h"
#include "TLog.h"
#include "configread.h"
#include "GameMain.h"
#include "GMMng.h"
#include "MonsterAttr.h"
#include "ObjCalCharacter.h"
#include "BuffEffectSlot.h"
#include "ExpManager.h"
#include "BonusEvent.h"
#include "VipSys.h"
#include "gObjMonster.h"
#include "winutil.h"

CQuestSystem g_QuestSystem;

CQuestSystem::CQuestSystem()
{
	this->Init();
	this->m_bEnable = false;
	this->m_bIndexSumRequested = false;
	this->m_iStatMultiplier = 0;
	this->m_iLvlMultiplier = 0;
	this->m_iZenMultiplier = 0;
	this->m_iMobMultiplier = 0;
	this->m_iCashMultiplier = 0;
	this->m_iBaseExperience = 0;
	this->m_iLevelLimit = 0;
	this->m_iQuestLimit = 0;
	this->m_iMaxQuest = 0;
	memset(this->m_iLimit, 0, sizeof(this->m_iLimit));
}

CQuestSystem::~CQuestSystem()
{
}

// dump 140470000
void CQuestSystem::Init()
{
	for (int i = 0; i <= MAX_QUEST_SYSTEM_QUEST; i++)
	{
		memset(&this->m_Quest[i], -1, sizeof(this->m_Quest[i]));
		this->m_Quest[i].bClassPrize = false;
		this->m_Quest[i].szHint[0] = 0;
	}

	memset(this->m_ClassPrize, -1, sizeof(this->m_ClassPrize));
	memset(this->m_iClassPrizeCount, 0, sizeof(this->m_iClassPrizeCount));
}

// dump 140383EF0 (CConfigread): Plugins\CustomQuestConfig.xml, read before Plugins\CustomQuest.xml
void CQuestSystem::LoadConfig(LPSTR szFile)
{
	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		this->m_bEnable = false;
		return;
	}

	pugi::xml_node main = file.child("QuestSystemConfig");

	this->m_bEnable = main.attribute("Enable").as_bool(false);

	pugi::xml_node settings = main.child("Settings");

	this->m_iStatMultiplier = settings.attribute("StatMultiplier").as_int(0);
	this->m_iLvlMultiplier = settings.attribute("LvlMultiplier").as_int(0);
	this->m_iZenMultiplier = settings.attribute("ZenMultiplier").as_int(0);
	this->m_iMobMultiplier = settings.attribute("MobMultiplier").as_int(0);
	this->m_iCashMultiplier = settings.attribute("CashMultiplier").as_int(0);
	this->m_iBaseExperience = settings.attribute("BaseExperience").as_int(0);
	this->m_iLevelLimit = settings.attribute("LevelLimit").as_int(0);
	this->m_iQuestLimit = settings.attribute("QuestLimit").as_int(0);

	for (pugi::xml_node limit = main.child("QuestLimits").child("Limit"); limit; limit = limit.next_sibling())
	{
		int iID = limit.attribute("ID").as_int(0);

		if (iID >= 0 && iID < MAX_QUEST_SYSTEM_LIMIT)	// the dump writes any ID
		{
			this->m_iLimit[iID] = limit.attribute("Value").as_int(0);
		}
	}

	this->m_iMaxQuest = this->m_iLimit[0];
	this->m_bIndexSumRequested = false;
}

// dump 140470250
void CQuestSystem::Load(LPSTR szFile)
{
	this->Init();

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("Error loading %s file (%s)", szFile, res.description());
		return;
	}

	pugi::xml_node main = file.child("QuestSystem");
	pugi::xml_node rewards = main.child("Rewards");
	int iQuestIndex = 0;

	for (pugi::xml_node prize = rewards.child("DefaultReward").child("Prize"); prize; prize = prize.next_sibling())	// dump 140470880
	{
		iQuestIndex++;

		if (iQuestIndex > MAX_QUEST_SYSTEM_QUEST)	// the dump has no limit
		{
			break;
		}

		QUEST_SYSTEM_QUEST * lpQuest = &this->m_Quest[iQuestIndex];

		lpQuest->iIndex = iQuestIndex;
		lpQuest->iMonsterClass = prize.attribute("MobID").as_int(0);
		lpQuest->iMonsterCount = this->m_iMobMultiplier * prize.attribute("MobCount").as_int(0);
		lpQuest->iItemCat = prize.attribute("ItemCat").as_int(0);
		lpQuest->iItemIndex = prize.attribute("ItemID").as_int(0);
		lpQuest->iItemLevel = prize.attribute("ItemLevel").as_int(0);
		lpQuest->iZen = 1000000 * this->m_iZenMultiplier * prize.attribute("Zen").as_int(0);
		lpQuest->iLevelUp = this->m_iLvlMultiplier * prize.attribute("LvlUp").as_int(0);
		lpQuest->iStats = this->m_iStatMultiplier * prize.attribute("Stats").as_int(0);
		lpQuest->iCashPoints = this->m_iCashMultiplier * prize.attribute("CashPoints").as_int(0);
	}

	for (pugi::xml_node cls = rewards.child("SpecialReward").child("Class"); cls; cls = cls.next_sibling())	// dump 140470910
	{
		int iClass = cls.attribute("ID").as_int(0);

		if (iClass < 0 || iClass >= MAX_QUEST_SYSTEM_CLASS)	// the dump has no limit
		{
			continue;
		}

		for (pugi::xml_node prize = cls.child("Prize"); prize; prize = prize.next_sibling())
		{
			QUEST_SYSTEM_CLASS_PRIZE * lpPrize = &this->m_ClassPrize[iClass][this->m_iClassPrizeCount[iClass]];

			lpPrize->iQuestIndex = prize.attribute("QuestID").as_int(0);
			lpPrize->iItemCat = prize.attribute("ItemCat").as_int(0);
			lpPrize->iItemIndex = prize.attribute("ItemID").as_int(0);
			lpPrize->iItemLevelMin = prize.attribute("ItemLevelMin").as_int(0);
			lpPrize->iItemLevelMax = prize.attribute("ItemLevelMax").as_int(0);
			lpPrize->iItemLuck = prize.attribute("ItemLuck").as_int(0);
			lpPrize->iItemSkill = prize.attribute("ItemSkill").as_int(0);
			lpPrize->iItemOption = prize.attribute("ItemOption").as_int(0);
			lpPrize->iItemExc = prize.attribute("ItemExc").as_int(0);

			if (lpPrize->iQuestIndex >= 0 && lpPrize->iQuestIndex <= MAX_QUEST_SYSTEM_QUEST)
			{
				this->m_Quest[lpPrize->iQuestIndex].bClassPrize = true;
			}

			this->m_iClassPrizeCount[iClass]++;

			if (this->m_iClassPrizeCount[iClass] >= MAX_QUEST_SYSTEM_CLASS_PRIZE)
			{
				g_Log.MsgBox("Quest Prize attribute max over, questId: %d, class: %d", lpPrize->iQuestIndex, iClass);
				break;
			}
		}
	}

	for (pugi::xml_node hint = main.child("QuestHints").child("Hint"); hint; hint = hint.next_sibling())	// dump 1404709A0
	{
		int iIndex = hint.attribute("QuestID").as_int(0);

		if (iIndex < 0 || iIndex > MAX_QUEST_SYSTEM_QUEST)
		{
			continue;
		}

		strncpy(this->m_Quest[iIndex].szHint, hint.attribute("Description").as_string(""), MAX_QUEST_SYSTEM_HINT - 1);
		this->m_Quest[iIndex].szHint[MAX_QUEST_SYSTEM_HINT - 1] = 0;
		this->m_Quest[iIndex].iHint = 1;
	}
}

// dump 1404709E0: an index of the table not over the open quests (QuestLimits)
bool CQuestSystem::IsQuest(int iIndex)
{
	return (unsigned int)iIndex <= MAX_QUEST_SYSTEM_QUEST && this->m_Quest[iIndex].iIndex != -1 && iIndex <= this->m_iMaxQuest;
}

// dump 140470A10
int CQuestSystem::GetClassPrize(int iClass, int iQuestIndex)
{
	if (iClass < 0 || iClass >= MAX_QUEST_SYSTEM_CLASS)
	{
		return -1;
	}

	for (int n = 0; n < this->m_iClassPrizeCount[iClass]; n++)
	{
		if (this->m_ClassPrize[iClass][n].iQuestIndex == iQuestIndex)
		{
			return n;
		}
	}

	return -1;
}

// dump 140471300
void CQuestSystem::Msg(int aIndex, const char * szFormat, ...)
{
	char szMsg[1024] = { 0 };
	va_list pArguments;

	va_start(pArguments, szFormat);
	vsprintf_s(szMsg, sizeof(szMsg), szFormat, pArguments);
	va_end(pArguments);

	MsgOutput(aIndex, "%s", szMsg);
}

static const char * QuestSystemMonsterName(int iClass)
{
	LPMONSTER_ATTRIBUTE lpAttr = gMAttr.GetAttr(iClass);

	return (lpAttr != NULL) ? lpAttr->m_Name : NULL;
}

// dump 140471C70: after the DataServer load, a new character (level 1, no resets) starts quest 1
void CQuestSystem::Status(int aIndex)
{
	if (this->m_bEnable == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	USER_DATA * lpUser = lpObj->m_PlayerData;
	bool bStarted = false;

	if (lpUser->m_iGrandResets == 0 && lpUser->m_iResets == 0 && lpObj->Level == 1 &&
		lpUser->m_iQuestSystemIndex == 0 && lpUser->m_iQuestSystemState == QUEST_SYSTEM_STATE_NONE)
	{
		lpUser->m_iQuestSystemIndex = 1;
		bStarted = true;
		lpUser->m_iQuestSystemState = QUEST_SYSTEM_STATE_STARTED;
	}

	int iIndex = lpUser->m_iQuestSystemIndex;

	if (iIndex <= 0)
	{
		if (iIndex == 0)
		{
			this->Msg(aIndex, "[Quest] You haven't started quest's yet!");
		}

		return;
	}

	if (lpUser->m_iQuestSystemState == QUEST_SYSTEM_STATE_STARTED || lpUser->m_iQuestSystemState == QUEST_SYSTEM_STATE_FINISHED)
	{
		if (iIndex > MAX_QUEST_SYSTEM_QUEST)	// the dump reads past its table
		{
			return;
		}

		QUEST_SYSTEM_QUEST * lpQuest = &this->m_Quest[iIndex];
		const char * szMonster = QuestSystemMonsterName(lpQuest->iMonsterClass);

		if (lpUser->m_iQuestSystemKills != 0)
		{
			if (lpUser->m_iQuestSystemKills >= lpQuest->iMonsterCount)
			{
				this->Msg(aIndex, "[Quest] You have successfully finished Quest #%d!", iIndex);
				this->Msg(aIndex, "[Quest] To get your prize talk to the Quest Master!");
			}
			else if (szMonster != NULL)
			{
				this->Msg(aIndex, "[Quest] Quest #%d ongoing!", iIndex);
				this->Msg(aIndex, "[Quest] Killed %ss [%d/%d]!", szMonster, lpUser->m_iQuestSystemKills, lpQuest->iMonsterCount);
			}
		}
		else if (szMonster != NULL)
		{
			this->Msg(aIndex, bStarted ? "[Quest] Quest #%d started!" : "[Quest] Quest #%d ongoing!", iIndex);
			this->Msg(aIndex, "[Quest] You have to kill %d %ss!", lpQuest->iMonsterCount, szMonster);

			if (lpQuest->iHint > 0)
			{
				this->Msg(aIndex, "[Quest] %s", lpQuest->szHint);
			}
		}
	}
	else if (this->IsQuest(iIndex) == true)
	{
		this->Msg(aIndex, "[Quest] There are no active quests!");
		this->Msg(aIndex, "[Quest] Please, talk to the Quest Master to get one!");
	}
	else
	{
		this->Msg(aIndex, "[Quest] There are no active quests!");
		this->Msg(aIndex, "[Quest] There are no more quest for you!");
	}
}

// dump TalkToNpc: <SpecialReward> item of the class, ItemExc 70 = random excellent option (14042C7C0)
void CQuestSystem::GiveClassPrize(int aIndex, int iPrize)
{
	LPOBJ lpObj = &gObj[aIndex];
	QUEST_SYSTEM_CLASS_PRIZE * lpPrize = &this->m_ClassPrize[lpObj->Class][iPrize];
	int iType = (lpPrize->iItemCat << 9) + lpPrize->iItemIndex;
	int iLevel = lpPrize->iItemLevelMin + rand() % (lpPrize->iItemLevelMax - lpPrize->iItemLevelMin + 1);
	int iExc = lpPrize->iItemExc;

	if (iExc == 70)
	{
		iExc = NewOptionRand(0);
	}

	this->Msg(aIndex, "[Quest] Congradulations, here is your prize!");

	ItemCreate(aIndex, GetItemCreateMapNumber(lpObj->MapNumber), lpObj->X, lpObj->Y, iType, iLevel, 0, lpPrize->iItemSkill, lpPrize->iItemLuck,
		lpPrize->iItemOption, aIndex, iExc, 0, 0, NULL, 0);

	GSProtocol.GCLevelUpMsgSend(aIndex, 0);
}

// dump TalkToNpc: <DefaultReward> item, cash points (WCoin), stat points, zen and levels
void CQuestSystem::GiveDefaultPrize(int aIndex)
{
	LPOBJ lpObj = &gObj[aIndex];
	USER_DATA * lpUser = lpObj->m_PlayerData;
	QUEST_SYSTEM_QUEST * lpQuest = &this->m_Quest[lpUser->m_iQuestSystemIndex];

	this->Msg(aIndex, "[Quest] Congradulations!");

	int iType = (lpQuest->iItemCat << 9) + lpQuest->iItemIndex;

	if (iType != 0)
	{
		this->Msg(aIndex, "[Quest] You have received prize!");
		ItemCreate(aIndex, GetItemCreateMapNumber(lpObj->MapNumber), lpObj->X, lpObj->Y, iType, lpQuest->iItemLevel, 0, 0, 0, 0, aIndex, 0, 0, 0, NULL, 0);
	}

	if (lpQuest->iCashPoints > 0)
	{
		this->Msg(aIndex, "[Quest] You have received %d Cash Points!", lpQuest->iCashPoints);
		cManager.CoinAdd(aIndex, 0, lpQuest->iCashPoints, "CQuestSystem::TalkToNpc", 0);
	}

	if (lpQuest->iStats > 0)
	{
		this->Msg(aIndex, "[Quest] You have received %d Stat Points!", lpQuest->iStats);
		this->GDReqAddStats(aIndex, lpQuest->iStats);
		lpUser->LevelUpPoint += lpQuest->iStats;
	}

	if (lpQuest->iZen > 0)
	{
		this->Msg(aIndex, "[Quest] You have received %d Zen!", lpQuest->iZen);

		unsigned int uMoney = (unsigned int)lpUser->Money + (unsigned int)lpQuest->iZen;

		if (uMoney > 2000000000)
		{
			uMoney = 2000000000;
			this->Msg(aIndex, "[Quest] You have reached the maximum amount of Zen!");
		}

		lpUser->Money = uMoney;
		GSProtocol.GCMoneySend(aIndex, lpUser->Money);
	}

	if (lpQuest->iLevelUp <= 0)
	{
		GSProtocol.GCLevelUpMsgSend(aIndex, 0);
	}
	else
	{
		this->GiveLevels(aIndex, lpQuest->iLevelUp);
	}
}

// dump 1404713B0: BaseExperience * LvlUp with the experience rate of the character (+25% for VIP), the bonus event and
// the experience options; LevelLimit levels at most
void CQuestSystem::GiveLevels(int aIndex, int iLevelUp)
{
	LPOBJ lpObj = &gObj[aIndex];
	USER_DATA * lpUser = lpObj->m_PlayerData;
	INT64 i64Exp = (INT64)this->m_iBaseExperience * iLevelUp;
	UINT64 ui64LevelExp = (DWORD)gLevelExperience[lpObj->Level];
	// dump 1403F6CE0 (level, resets, grand resets, normal exp, no bonuses, VIP type 1404B65F0)
	int iVipType = g_VipSystem.GetVipLevel(lpUser->VipType);
	int iRate = (int)((float)g_ExpManager.CalcExp(lpObj->Level, lpUser->m_iResets, lpUser->m_iGrandResets, EXP_ML_TYPE_NORMAL, 0.0, 0.0, 0.0, 0.0, false, iVipType) * 100.0f);

	if (g_VipSystem.GetCharExtRule(lpObj) != NULL)	// dump 1404B65B0: VIP, both rates of the dump are the same call
	{
		INT64 i64Part = i64Exp * iRate / 100;
		i64Exp = (INT64)((double)i64Part + (double)i64Part * 0.25);
	}
	else
	{
		i64Exp = i64Exp * iRate / 100;
	}

	float fExp = (float)i64Exp;
	UINT64 ui64Exp = (UINT64)(fExp * g_BonusEvent.GetAddExp() / 100.0f + fExp);	// dump 1404C0A40

	CheckItemOptForGetExpExRenewal(lpObj, NULL, ui64Exp, 0, TRUE);	// dump 14030A620

	int iMaxLevel = g_ConfigRead.data.common.UserMaxLevel;

	if (lpObj->Level >= iMaxLevel && lpUser->Experience >= gLevelExperience[lpObj->Level - 1])
	{
		lpUser->Experience = gLevelExperience[lpObj->Level];
		GSProtocol.GCLevelUpMsgSend(aIndex, 1);
		return;
	}

	if (lpUser->Experience + ui64Exp > 4000000000)
	{
		lpUser->Experience = 4000000000;
		g_Log.Add("[CustomExpSend] [%s][%s] Exp Overflow [Quest: %d, Level: %d, Rate: %d]", lpObj->AccountID, lpObj->Name,
			lpUser->m_iQuestSystemIndex, lpObj->Level, (int)g_ExpManager.CalcExp(lpObj->Level, lpUser->m_iResets, lpUser->m_iGrandResets, EXP_ML_TYPE_NORMAL, 0.0, 0.0, 0.0, 0.0, false, iVipType));
	}
	else
	{
		lpUser->Experience += ui64Exp;
	}

	int iLevels = 0;

	while (lpUser->Experience >= lpUser->NextExp)
	{
		if (lpObj->Level >= iMaxLevel)
		{
			lpUser->Experience = gLevelExperience[lpObj->Level];
			break;
		}

		lpObj->Level++;
		iLevels++;
		lpUser->NextExp = gLevelExperience[lpObj->Level];

		if (iLevels >= this->m_iLevelLimit)
		{
			lpUser->Experience = gLevelExperience[lpObj->Level - 1];
			break;
		}
	}

	if (iLevels > 0)
	{
		lpUser->LevelUpPoint += iLevels * g_ConfigRead.calc.LevelUpPoint[lpObj->Class];

		if (lpUser->PlusStatQuestClear != false)
		{
			lpUser->LevelUpPoint++;
		}

		gObjCalCharacter.CalcCharacter(aIndex);

		lpObj->MaxLife += iLevels * DCInfo.DefClass[lpObj->Class].LevelLife;
		lpObj->MaxMana += iLevels * DCInfo.DefClass[lpObj->Class].LevelMana;
		lpObj->Life = lpObj->MaxLife + lpObj->AddLife;
		lpObj->Mana = lpObj->MaxMana + lpObj->AddMana;

		gObjCalCharacter.CalcShieldPoint(lpObj);
		lpObj->iShield = lpObj->iMaxShield + lpObj->iAddShield;
		GSProtocol.GCReFillSend(aIndex, lpObj->Life, 0xFF, 0, lpObj->iShield);
		GJSetCharacterInfo(lpObj, aIndex, FALSE);
		gObjSetBP(aIndex);	// dump 14065AFC0: AG by CalcCharacter.lua CalcAbilityGauge
		GSProtocol.GCLevelUpMsgSend(aIndex, 1);
	}

	GSProtocol.GCKillPlayerExpSend(aIndex, -1, lpUser->Experience - ui64LevelExp, 0, 0);
	this->Msg(aIndex, "[Quest] You have received %d Level(s)!", iLevels);
}

// dump TalkToNpc LABEL_48: next quest, progress saved
void CQuestSystem::NextQuest(int aIndex)
{
	USER_DATA * lpUser = gObj[aIndex].m_PlayerData;

	lpUser->m_iQuestSystemIndex++;
	lpUser->m_iQuestSystemState = QUEST_SYSTEM_STATE_NONE;
	lpUser->m_iQuestSystemKills = 0;

	this->GDReqSave(aIndex);
}

// dump 140470A50, NpcTalk 417
void CQuestSystem::TalkToNpc(int aIndex)
{
	if (this->m_bEnable == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Connected != PLAYER_PLAYING)
	{
		return;
	}

	USER_DATA * lpUser = lpObj->m_PlayerData;

	if (lpUser->m_iQuestSystemIndex == 0)
	{
		lpUser->m_iQuestSystemIndex = 1;
	}

	int iIndex = lpUser->m_iQuestSystemIndex;
	QUEST_SYSTEM_QUEST * lpQuest = NULL;

	switch (lpUser->m_iQuestSystemState)
	{
		case QUEST_SYSTEM_STATE_NONE:
			{
				if (this->IsQuest(iIndex) == false)
				{
					this->Msg(aIndex, "[Quest] I have no more quests for you!");
					this->Msg(aIndex, "[Quest] Please, come back later!");
					return;
				}

				lpQuest = &this->m_Quest[iIndex];

				const char * szMonster = QuestSystemMonsterName(lpQuest->iMonsterClass);

				if (szMonster == NULL)
				{
					return;
				}

				this->Msg(aIndex, "[Quest] Quest #%d started!", iIndex);
				this->Msg(aIndex, "[Quest] You have to kill %d %s's!", lpQuest->iMonsterCount, szMonster);

				if (lpQuest->iHint > 0)
				{
					this->Msg(aIndex, "[Quest] %s", lpQuest->szHint);
				}

				lpUser->m_iQuestSystemState = QUEST_SYSTEM_STATE_STARTED;
				lpUser->m_iQuestSystemKills = 0;
			}
			return;

		case QUEST_SYSTEM_STATE_STARTED:
			{
				if (this->IsQuest(iIndex) == false)
				{
					this->Msg(aIndex, "[Quest] I have no more quests for you!");
					this->Msg(aIndex, "[Quest] Please, come back later!");
					return;
				}

				lpQuest = &this->m_Quest[iIndex];

				const char * szMonster = QuestSystemMonsterName(lpQuest->iMonsterClass);

				if (szMonster == NULL)
				{
					return;
				}

				if (lpUser->m_iQuestSystemKills < lpQuest->iMonsterCount)
				{
					this->Msg(aIndex, "[Quest] You haven't finished the Quest #%d yet!", iIndex);
					this->Msg(aIndex, "[Quest] Killed %ss [%d/%d]!", szMonster, lpUser->m_iQuestSystemKills, lpQuest->iMonsterCount);

					if (lpQuest->iHint > 0)
					{
						this->Msg(aIndex, "[Quest] %s", lpQuest->szHint);
					}

					return;
				}
			}
			break;

		case QUEST_SYSTEM_STATE_FINISHED:
			if (this->IsQuest(iIndex) == false || lpUser->m_iQuestSystemKills < this->m_Quest[iIndex].iMonsterCount)
			{
				return;
			}

			lpQuest = &this->m_Quest[iIndex];
			break;

		default:
			return;
	}

	if (lpQuest->bClassPrize == true)
	{
		int iPrize = this->GetClassPrize(lpObj->Class, iIndex);

		if (iPrize >= 0)
		{
			this->GiveClassPrize(aIndex, iPrize);
		}
		else
		{
			this->Msg(aIndex, (lpUser->m_iQuestSystemState == QUEST_SYSTEM_STATE_STARTED) ? "[Quest] Error1: Please contact administration." :
				"[Quest] Error2: Please contact administration.");
			g_Log.Add("[CustomExpSend] [%s][%s] GetPrize Error [Quest: %d, Level: %d, Class: %d]", lpObj->AccountID, lpObj->Name,
				lpUser->m_iQuestSystemIndex, lpObj->Level, lpObj->Class);
		}
	}
	else
	{
		this->GiveDefaultPrize(aIndex);
	}

	this->NextQuest(aIndex);
}

// dump 140471F60, gObjLifeCheck: kills of the quest monster (none in the maps 48..50)
void CQuestSystem::MonsterKill(LPOBJ lpMonsterObj, LPOBJ lpObj)
{
	if (this->m_bEnable == false || lpObj->Type != OBJ_USER)
	{
		return;
	}

	USER_DATA * lpUser = lpObj->m_PlayerData;
	int iIndex = lpUser->m_iQuestSystemIndex;

	if (lpUser->m_iQuestSystemState != QUEST_SYSTEM_STATE_STARTED && lpUser->m_iQuestSystemState != QUEST_SYSTEM_STATE_FINISHED)
	{
		return;
	}

	if (this->IsQuest(iIndex) == false || lpMonsterObj->Class != this->m_Quest[iIndex].iMonsterClass)
	{
		return;
	}

	QUEST_SYSTEM_QUEST * lpQuest = &this->m_Quest[iIndex];

	if (lpUser->m_iQuestSystemKills < lpQuest->iMonsterCount)
	{
		if (lpObj->MapNumber >= 48 && lpObj->MapNumber <= 50)
		{
			return;
		}

		lpUser->m_iQuestSystemKills++;

		const char * szMonster = QuestSystemMonsterName(lpQuest->iMonsterClass);

		if (szMonster != NULL)
		{
			this->Msg(lpObj->m_Index, "[Quest] Killed %ss [%d/%d]", szMonster, lpUser->m_iQuestSystemKills, lpQuest->iMonsterCount);
		}

		if (lpUser->m_iQuestSystemKills < lpQuest->iMonsterCount)
		{
			return;
		}
	}

	this->Msg(lpObj->m_Index, "[Quest] You have successfully finished Quest #%d!", iIndex);
	this->Msg(lpObj->m_Index, "[Quest] To get your prize talk to the Quest Master!");
	lpUser->m_iQuestSystemState = QUEST_SYSTEM_STATE_FINISHED;
}

// dump ManagementProc 544, Commands.ini QuestCMD /egquest: hint of the current quest
void CQuestSystem::CommandHint(int aIndex)
{
	int iIndex = gObj[aIndex].m_PlayerData->m_iQuestSystemIndex;

	if ((unsigned int)iIndex > MAX_QUEST_SYSTEM_QUEST)
	{
		return;
	}

	if (this->m_Quest[iIndex].iHint <= 0)
	{
		this->Msg(aIndex, "@[Quest] There are no hints for your quest.");
	}
	else
	{
		this->Msg(aIndex, "@[Quest] %s", this->m_Quest[iIndex].szHint);
	}
}

// dump 140471BF0, FF:00 sent by the DataServer with the character info (EG_QuestSystem)
void CQuestSystem::DGAnsLoad(SDHP_ANS_QUEST_SYSTEM_LOAD * lpMsg)
{
	if (ObjectMaxRange(lpMsg->aIndex) == false || gObjIsConnected(lpMsg->aIndex) == FALSE)
	{
		return;
	}

	USER_DATA * lpUser = gObj[lpMsg->aIndex].m_PlayerData;

	lpUser->m_iQuestSystemIndex = lpMsg->iQuestIndex;
	lpUser->m_iQuestSystemState = lpMsg->iQuestState;
	lpUser->m_iQuestSystemKills = lpMsg->iQuestVar;
	lpUser->m_iQuestSystemStats = lpMsg->iQuestStat;
	lpUser->m_bQuestSystemLoaded = true;

	this->Status(lpMsg->aIndex);
}

// dump 1404718C0
void CQuestSystem::GDReqSave(int aIndex)
{
	if (gObjIsConnected(aIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	// port guard (the dump 1404718C0 has none): GJSetCharacterInfo saves on every character save, so the state is not written
	// before CQuestSystem::DGAnsLoad brought it (it would overwrite the progress in the DB with zeros)
	if (lpObj->Type != OBJ_USER || lpObj->m_PlayerData->m_bQuestSystemLoaded == false)
	{
		return;
	}

	SDHP_REQ_QUEST_SYSTEM_SAVE pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xFF, 0x1A, sizeof(pMsg));
	pMsg.iCharacterId = lpObj->m_PlayerData->m_iCharacterDbNumber;
	pMsg.iQuestIndex = lpObj->m_PlayerData->m_iQuestSystemIndex;
	pMsg.btQuestState = lpObj->m_PlayerData->m_iQuestSystemState;
	pMsg.iQuestVar = lpObj->m_PlayerData->m_iQuestSystemKills;

	wsDataCli.DataSend((char *)&pMsg, sizeof(pMsg));

	g_Log.Add("[SET INFO] Information save send. Acc: %s, Name: %s", lpObj->AccountID, lpObj->Name);
}

// dump 140471A00
void CQuestSystem::GDReqAddStats(int aIndex, int iStats)
{
	if (gObjIsConnected(aIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	SDHP_REQ_QUEST_SYSTEM_ADD_STATS pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xFF, 0x1C, sizeof(pMsg));
	pMsg.iCharacterId = lpObj->m_PlayerData->m_iCharacterDbNumber;
	pMsg.iStats = iStats;

	wsDataCli.DataSend((char *)&pMsg, sizeof(pMsg));

	g_Log.Add("[SET STAT] Quest add stats send. %s %s", lpObj->AccountID, lpObj->Name);
}

// dump 1404719C0, TimerProcQueue with the DataServer connected: once after every Plugins\CustomQuestConfig.xml load
void CQuestSystem::GDReqIndexSum()
{
	if (this->m_bIndexSumRequested == true)
	{
		return;
	}

	SDHP_REQ_QUEST_SYSTEM_INDEX_SUM pMsg;

	PHeadSubSetB((LPBYTE)&pMsg, 0xFF, 0x1B, sizeof(pMsg));
	pMsg.iTop = this->m_iQuestLimit;

	wsDataCli.DataSend((char *)&pMsg, sizeof(pMsg));
	this->m_bIndexSumRequested = true;
}

// dump 140471AF0: the quests open grow with the sum of the QuestLimit highest quest indexes of the server
void CQuestSystem::DGAnsIndexSum(SDHP_ANS_QUEST_SYSTEM_INDEX_SUM * lpMsg)
{
	if (lpMsg->iResult == -1)
	{
		this->m_iMaxQuest = 1000;
		g_Log.AddC(TColor::Yellow, "[QuestIndex INFO] There was an error loading information. %d", lpMsg->iSum);
		return;
	}

	int iValue = (this->m_iQuestLimit != 0) ? lpMsg->iSum / this->m_iQuestLimit : 0;	// the dump divides without a check

	for (int i = 0; i < MAX_QUEST_SYSTEM_LIMIT - 1; i++)
	{
		if (iValue > this->m_iLimit[i])
		{
			this->m_iMaxQuest = this->m_iLimit[i + 1];
		}
	}

	g_Log.AddC(TColor::Yellow, "[QuestIndex INFO] Information LOAD - OK. %d", lpMsg->iSum);
}
