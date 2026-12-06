// Labyrinth.cpp: Labyrinth of Dimensions (see Labyrinth.h)
#include "stdafx.h"
#include "Labyrinth.h"
#include "InstanceSystem.h"
#include "winutil.h"
#include "user.h"
#include "protocol.h"
#include "GameMain.h"
#include "TLog.h"
#include "configread.h"
#include "MonsterAttr.h"
#include "MonsterSetBase.h"
#include "EventMapPoint.h"
#include "GremoryCase.h"
#include "AnniversaryEvent.h"
#include "classdef.h"
#include "MasterLevelSkillTreeSystem.h"
#include "LargeRand.h"
#include "pugixml.hpp"

Labyrinth g_Labyrinth;

// S22 IGC.GameServer_R_dump.exe sub_14007C6F0 (static initializer): one random element 1..5 for the server run
int g_iLabyrinthMonsterElement = rand() % 5 + 1;

static LabyrinthInfo * GetLabInfo(int aIndex)
{
	return &gObj[aIndex].m_PlayerData->m_LabyrinthInfo;
}

// dump 1404430B0 (aIndex, caller name, caller line of the IGC source): not connected / not a user log the caller and fail (7). The
// callers pass the name / line the dump passes (no log for a caller of the port only, szFunc NULL)
static bool CheckLabUser(int aIndex, const char * szFunc, int iLine)
{
	if (ObjectMaxRange(aIndex) == FALSE || gObjIsConnected(aIndex) == FALSE)
	{
		if (szFunc != NULL)
		{
			g_Log.Add("[LABYRINTH][ERROR] (%s)(%d) %s, not connected obj.(%d)", "Labyrinth.cpp", iLine, szFunc, aIndex);
		}

		return false;
	}

	if (gObj[aIndex].Type != OBJ_USER)
	{
		if (szFunc != NULL)
		{
			g_Log.Add("[LABYRINTH][ERROR] (%s)(%d) %s, not user.(%d)(type:%d)", "Labyrinth.cpp", iLine, szFunc, aIndex, gObj[aIndex].Type);
		}

		return false;
	}

	return gObj[aIndex].m_PlayerData != NULL;	// port guard
}

static void FillLabUser(PMSG_GD_LABYRINTH_USER &User, int aIndex, BYTE btSub, int iSize)
{
	memset(&User, 0, sizeof(User));
	User.h.set((LPBYTE)&User, 0x77, btSub, iSize);
	memcpy(User.szAccountID, gObj[aIndex].AccountID, MAX_ACCOUNT_LEN);
	memcpy(User.szName, gObj[aIndex].Name, MAX_ACCOUNT_LEN);
	User.nUserIndex = aIndex;
}

// ------------------------------------------------------------------ LabyrinthInfo

LabyrinthInfo::LabyrinthInfo()
{
	this->m_nLeaguePoint = 0;
	this->m_nTodayClear = 0;
	memset(this->m_btFloorFlag, 0, sizeof(this->m_btFloorFlag));
	this->Init();
}

void LabyrinthInfo::Init()
{
	this->m_bPlaying = false;
	this->m_nConfigNum = -1;
	this->m_nCurrentZone = -1;
	this->m_nDimensionLevel = 0;
	this->m_dwEnterTick = 0;
	this->m_nEntireKillMonCnt = 0;
	this->m_nEntireExp = 0;
	this->m_bGoblinKilled = false;
	this->m_bDBInfoLoad = false;
	this->m_vecZonePath.clear();
	this->m_mapSubMission.clear();
	this->m_vecMainMission.clear();
	this->m_nClearPoint = 0;
	this->m_nLabAttackMaxValue = 1;
	this->m_nLabAttackMinValue = 1;
	this->m_nLabDefenceValue = 1;
}

_LAB_MISSION * LabyrinthInfo::GetSubMission(int nZoneNumber)
{
	std::map<int, _LAB_MISSION>::iterator it = this->m_mapSubMission.find(nZoneNumber);

	if (it == this->m_mapSubMission.end())
	{
		return NULL;
	}

	return &it->second;
}

// dump 1404489E0: main zone -> the main mission in progress, trap zone -> its sub mission in progress
_LAB_MISSION * LabyrinthInfo::GetProgressQuestMission(int nZoneNumber, int nZoneType)
{
	if (nZoneType == LAB_ZONE_TYPE_MAIN_MISSION)
	{
		for (size_t i = 0; i < this->m_vecMainMission.size(); i++)
		{
			if (this->m_vecMainMission[i].nMissionState == LAB_MISSION_ING)
			{
				return &this->m_vecMainMission[i];
			}
		}

		return NULL;
	}

	if (nZoneType == LAB_ZONE_TYPE_TRAP)
	{
		_LAB_MISSION * lpMission = this->GetSubMission(nZoneNumber);

		if (lpMission != NULL && lpMission->nMissionState == LAB_MISSION_ING)
		{
			return lpMission;
		}
	}

	return NULL;
}

bool LabyrinthInfo::CheckClearMainMission()	// dump 140448810
{
	for (size_t i = 0; i < this->m_vecMainMission.size(); i++)
	{
		if (this->m_vecMainMission[i].nMissionState != LAB_MISSION_SUCCESS)
		{
			return false;
		}
	}

	return true;
}

bool LabyrinthInfo::CheckClearSubMission(int nZoneNumber)	// dump 140448880
{
	_LAB_MISSION * lpMission = this->GetSubMission(nZoneNumber);
	return lpMission != NULL && lpMission->nMissionState == LAB_MISSION_SUCCESS;
}

bool LabyrinthInfo::CheckMissionClear(int nZoneType, int nZoneNumber)	// dump 140449C60
{
	if (nZoneType == LAB_ZONE_TYPE_MAIN_MISSION)
	{
		return this->CheckClearMainMission();
	}

	if (nZoneType == LAB_ZONE_TYPE_TRAP)
	{
		return this->CheckClearSubMission(nZoneNumber);
	}

	return false;
}

int LabyrinthInfo::GetMiddleZonePathCount()	// dump 140449560: visited normal / trap zones
{
	int nCount = 0;

	for (size_t i = 0; i < this->m_vecZonePath.size(); i++)
	{
		_LAB_ZONE * lpZone = g_Labyrinth.GetLabyrinthZone(this->m_nConfigNum, this->m_vecZonePath[i]);

		if (lpZone != NULL && (lpZone->nZoneType == LAB_ZONE_TYPE_NORMAL || lpZone->nZoneType == LAB_ZONE_TYPE_TRAP))
		{
			nCount++;
		}
	}

	return nCount;
}

void LabyrinthInfo::AddZonePath(int nZoneNumber)	// dump 140449510
{
	for (size_t i = 0; i < this->m_vecZonePath.size(); i++)
	{
		if (this->m_vecZonePath[i] == nZoneNumber)
		{
			return;
		}
	}

	this->m_vecZonePath.push_back(nZoneNumber);
}

void LabyrinthInfo::AddLabyrinthMission(int nZoneNumber, int nMissionType, int nMissionValue, int nIsMainMission, int nMainMissionOrdering)	// dump 140449980
{
	_LAB_MISSION Mission;

	Mission.Clear();
	Mission.nZoneNumber = nZoneNumber;
	Mission.nIsMainMission = nIsMainMission;
	Mission.nMainMissionOrdering = nMainMissionOrdering;
	Mission.nMissionType = nMissionType;
	Mission.nMissionValue = nMissionValue;

	if (nIsMainMission != 0)
	{
		this->m_vecMainMission.push_back(Mission);
	}
	else
	{
		this->m_mapSubMission[nZoneNumber] = Mission;
	}
}

// dump 140448DB0: a finished main mission draws the floor box (14,403..405) by FloorClear rates, the next one starts
void LabyrinthInfo::SelectRewardInfo(int aIndex, int nMainMissionOrdering)
{
	int nRewardItem = -1;

	for (size_t i = 0; i < this->m_vecMainMission.size(); i++)
	{
		_LAB_MISSION & Mission = this->m_vecMainMission[i];

		if (Mission.nMainMissionOrdering != nMainMissionOrdering)
		{
			continue;
		}

		nRewardItem = g_Labyrinth.DrawRewardBox(this->m_nDimensionLevel);

		if (nRewardItem < 0)
		{
			g_Log.Add("[LABYRINTH_R][SelectRewardInfo] Not found reward.[%s][%s](%d)", gObj[aIndex].AccountID, gObj[aIndex].Name, gObj[aIndex].MapNumber);
			return;
		}

		Mission.nRewardItemType = nRewardItem;
		Mission.nRewardValue = 1;
		Mission.nRewardState = LAB_REWARD_STATE_SELECTED_REWARD;

		g_Log.Add("[LABYRINTH_R] [%s][%s](%d) Selected Reward.[MainMission:%d][%d]", gObj[aIndex].AccountID, gObj[aIndex].Name, gObj[aIndex].MapNumber, nMainMissionOrdering, nRewardItem);

		if (i + 1 < this->m_vecMainMission.size())
		{
			this->m_vecMainMission[i + 1].nMissionState = LAB_MISSION_ING;
		}

		return;
	}
}

// dump 140448FF0: the box of the first main mission goes to the Gremory Case, nRewardValue times, with the days of
// GremoryCase.xml Use Type 18 (14043A280 at 14044903D); the reward state is only read (the dump never sets it to 3)
void LabyrinthInfo::GiveRewardItem(int aIndex)
{
	// the empty vector check guards the dump's read of the first mission through a null pointer
	if (this->m_vecMainMission.empty() || this->m_vecMainMission[0].nRewardState == LAB_REWARD_STATE_COMPLETE_REWARD)
	{
		return;
	}

	_LAB_MISSION & Mission = this->m_vecMainMission[0];

	for (int i = 0; i < Mission.nRewardValue; i++)
	{
		_stGremoryCaseItem stItem;

		stItem.btStorageType = GC_STORAGE_CHARACTER;
		stItem.btRewardSource = GC_REWARD_LABYRINTH;
		stItem.wItemID = Mission.nRewardItemType;
		stItem.btItemDurability = 0;

		g_GremoryCase.GDReqAddItemToGremoryCase(aIndex, stItem, g_GremoryCase.GetRewardExpiryTime(GC_REWARD_LABYRINTH));
	}
}

// dump 14044A430: attack / defense the monsters are balanced with
void LabyrinthInfo::CheckLabyrinthUserAbility(LPOBJ lpObj)
{
	if (lpObj == NULL)
	{
		return;
	}

	CItem * Right = &lpObj->pInventory[0];
	CItem * Left = &lpObj->pInventory[1];
	bool bTwoHandWeapon = false;
	int nAttackMaxValue = 0;
	int nAttackMinValue = 0;

	if (lpObj->Class == CLASS_DARKLORD || lpObj->Class == CLASS_KNIGHT || lpObj->Class == CLASS_MAGUMSA ||
		lpObj->Class == CLASS_RAGEFIGHTER || lpObj->Class == CLASS_GUNCRUSHER)
	{
		if (Right->m_Type >= ITEMGET(0, 0) && Right->m_Type < ITEMGET(4, 0) && Left->m_Type >= ITEMGET(0, 0) && Left->m_Type < ITEMGET(4, 0) &&
			Right->m_IsValidItem == true && Left->m_IsValidItem == true)
		{
			bTwoHandWeapon = true;
		}
	}

	switch (lpObj->Class)
	{
		case CLASS_WIZARD:
		case CLASS_SUMMONER:
		case CLASS_RUNEWIZARD:
		case CLASS_LIGHTWIZARD:
		case CLASS_LEMURIAMAGE:
			nAttackMaxValue = lpObj->m_MagicDamageMax;
			nAttackMinValue = lpObj->m_MagicDamageMin;
			break;

		case CLASS_KNIGHT:
		case CLASS_ELF:
		case CLASS_DARKLORD:
		case CLASS_RAGEFIGHTER:
		case CLASS_GROWLANCER:
		case CLASS_SLAYER:
		case CLASS_GUNCRUSHER:
		case CLASS_MAGUMSA:
			if (lpObj->Class == CLASS_MAGUMSA && lpObj->m_AttackDamageMaxRight <= lpObj->m_MagicDamageMax && lpObj->m_AttackDamageMaxLeft <= lpObj->m_MagicDamageMax)
			{
				nAttackMaxValue = lpObj->m_MagicDamageMax;
				nAttackMinValue = lpObj->m_MagicDamageMin;
			}
			else if (bTwoHandWeapon == true)
			{
				nAttackMaxValue = lpObj->m_AttackDamageMaxLeft + lpObj->m_AttackDamageMaxRight;
				nAttackMinValue = lpObj->m_AttackDamageMinLeft + lpObj->m_AttackDamageMinRight;
			}
			else if (lpObj->m_AttackDamageMaxRight < lpObj->m_AttackDamageMaxLeft)
			{
				nAttackMaxValue = lpObj->m_AttackDamageMaxLeft;
				nAttackMinValue = lpObj->m_AttackDamageMinLeft;
			}
			else
			{
				nAttackMaxValue = lpObj->m_AttackDamageMaxRight;
				nAttackMinValue = lpObj->m_AttackDamageMinRight;
			}
			break;

		default:
			g_Log.Add("[LABYRINTH][ERROR] It's unknown class value.[%s][%s](%d), (%d)", lpObj->AccountID, lpObj->Name, lpObj->MapNumber, lpObj->Class);
			break;
	}

	this->m_nLabAttackMaxValue = (nAttackMaxValue > 1) ? nAttackMaxValue : 1;
	this->m_nLabAttackMinValue = (nAttackMinValue > 1) ? nAttackMinValue : 1;
	this->m_nLabDefenceValue = (2 * lpObj->m_Defense > 1) ? 2 * lpObj->m_Defense : 1;
}

// ------------------------------------------------------------------ Labyrinth

Labyrinth::Labyrinth()
{
	this->m_bEnable = false;
	this->m_nGoblinType = -1;
	this->m_nGoblinRate = 0;
	this->m_nGoblinMaxZoneOpen = 0;
	memset(this->m_Schedule, 0, sizeof(this->m_Schedule));
	this->m_nKillGoblinPoint = 0;
	this->m_nFirstPlayPoint = 0;
	this->m_nFastFinishPoint = 0;
	this->m_nFastFinishMaxTime = 0;
	memset(this->m_nFloorFirstPoint, 0, sizeof(this->m_nFloorFirstPoint));
	memset(this->m_nFloorRepeatPoint, 0, sizeof(this->m_nFloorRepeatPoint));
	memset(this->m_nRewardRate, 0, sizeof(this->m_nRewardRate));
	memset(this->m_nLeagueWinnerItem, 0, sizeof(this->m_nLeagueWinnerItem));
	memset(this->m_nLeagueWinnerItemCount, 0, sizeof(this->m_nLeagueWinnerItemCount));
}

Labyrinth::~Labyrinth()
{
}

// dump 140443480
void Labyrinth::LoadScript(const char *szFileName)
{
	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFileName);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("%s file load fail %s", szFileName, res.description());
		return;
	}

	this->m_mapRebalanceValue.clear();
	this->m_vecZoneTrait.clear();
	this->m_vecEventMap.clear();

	pugi::xml_node main = file.child("LabyrinthOfDimension");

	this->m_bEnable = main.attribute("Enable").as_int(1) != 0;

	// S22 (dump 140443566): <EventMaps><Map ID Index StartX StartY EndX EndY> into Labyrinth +0x8. Nothing in the dump reads
	// the vector (only the loader and the clear at 1404433E5 touch it); kept for completeness
	for (pugi::xml_node map = main.child("EventMaps").child("Map"); map; map = map.next_sibling())
	{
		_LAB_EVENT_MAP EventMap;

		EventMap.nID = map.attribute("ID").as_int(0);
		EventMap.wIndex = map.attribute("Index").as_int(0);
		EventMap.btStartX = map.attribute("StartX").as_int(0);
		EventMap.btStartY = map.attribute("StartY").as_int(0);
		EventMap.btEndX = map.attribute("EndX").as_int(0);
		EventMap.btEndY = map.attribute("EndY").as_int(0);

		this->m_vecEventMap.push_back(EventMap);
	}

	pugi::xml_node goblin = main.child("GoblinMonster");
	this->m_nGoblinType = goblin.attribute("Type").as_int(-1);
	this->m_nGoblinRate = goblin.attribute("AppearanceRate").as_int(0);
	this->m_nGoblinMaxZoneOpen = goblin.attribute("MaxZoneOpen").as_int(0);

	for (pugi::xml_node floor = main.child("MonsterAttributes").child("Event"); floor; floor = floor.next_sibling("Event"))
	{
		_LAB_REBALANCING_CONST_VALUE Value;

		Value.fHP = floor.attribute("HP").as_float(1.0f);
		Value.fDamageMin = floor.attribute("DamageMin").as_float(1.0f);
		Value.fDamageMax = floor.attribute("DamageMax").as_float(1.0f);
		Value.fDefense = floor.attribute("Defense").as_float(1.0f);
		Value.fExpLevel = floor.attribute("ExpLevel").as_float(1.0f);

		this->m_mapRebalanceValue.insert(std::pair<int, _LAB_REBALANCING_CONST_VALUE>(floor.attribute("Floor").as_int(), Value));
	}

	for (pugi::xml_node mission = main.child("MissionSettings").child("Mission"); mission; mission = mission.next_sibling("Mission"))
	{
		_LAB_ZONE_TRAIT Trait;
		char szAttr[32];

		Trait.nZoneType = mission.attribute("AreaType").as_int();
		Trait.nZoneIndex = mission.attribute("AreaIndex").as_int();

		for (int i = 0; i < MAX_LAB_MISSION_TRAIT; i++)
		{
			sprintf(szAttr, "Type%d", i + 1);
			Trait.stMissionTrait[i].nMissionType = mission.attribute(szAttr).as_int(-1);
			sprintf(szAttr, "Value%d", i + 1);
			Trait.stMissionTrait[i].nMissionValue = mission.attribute(szAttr).as_int(-1);
		}

		for (int i = 1; i <= 3; i++)
		{
			sprintf(szAttr, "MonsterIndex%d", i);
			int nMonster = mission.attribute(szAttr).as_int(-1);
			sprintf(szAttr, "MonsterCount%d", i);
			int nCount = mission.attribute(szAttr).as_int(-1);

			if (nMonster != -1 && nCount != -1)
			{
				Trait.mapMonsterGen.insert(std::pair<int, int>(nMonster, nCount));
			}
		}

		this->m_vecZoneTrait.push_back(Trait);
	}
}

// dump 140443FE0
void Labyrinth::LoadPathScript(const char *szFileName)
{
	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFileName);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("%s file load fail %s", szFileName, res.description());
		return;
	}

	this->m_vecZoneConfig.clear();

	int nConfigNum = 1;

	for (pugi::xml_node path = file.child("LabyrinthOfDimension").child("Path"); path; path = path.next_sibling("Path"), nConfigNum++)
	{
		_LAB_ZONE_CONFIGURATION Config;

		memset(&Config, 0, sizeof(Config));

		for (int i = 0; i < MAX_LAB_ZONE; i++)
		{
			Config.stZone[i].nRow = -1;
			Config.stZone[i].nCol = -1;
			Config.stZone[i].nLabIndex = -1;
			Config.stZone[i].nZoneIndex = -1;
		}

		Config.nLabConfigNum = nConfigNum;
		Config.nRow = path.attribute("Rows").as_int();
		Config.nCol = path.attribute("Columns").as_int();

		for (pugi::xml_node move = path.child("Move"); move; move = move.next_sibling("Move"))
		{
			int nRow = move.attribute("Row").as_int();
			int nCol = move.attribute("Column").as_int();
			int nZone = nCol + Config.nCol * nRow;

			if (nZone < 0 || nZone >= MAX_LAB_ZONE)
			{
				g_Log.MsgBox("Error nZoneNumber %d", nZone);
				continue;
			}

			_LAB_ZONE & Zone = Config.stZone[nZone];

			Zone.nRow = nRow;
			Zone.nCol = nCol;
			Zone.nLabIndex = move.attribute("MapID").as_int();
			Zone.nZoneType = move.attribute("AreaType").as_int();
			Zone.nZoneIndex = move.attribute("AreaIndex").as_int();
			Zone.btGate[LAB_POS_UP] = move.attribute("Top").as_int();
			Zone.btGate[LAB_POS_DOWN] = move.attribute("Bottom").as_int();
			Zone.btGate[LAB_POS_LEFT] = move.attribute("Left").as_int();
			Zone.btGate[LAB_POS_RIGHT] = move.attribute("Right").as_int();
		}

		this->m_vecZoneConfig.push_back(Config);
	}
}

// dump 140444400
void Labyrinth::LoadLeagueScript(const char *szFileName)
{
	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFileName);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("%s file load fail %s", szFileName, res.description());
		return;
	}

	memset(this->m_Schedule, 0, sizeof(this->m_Schedule));
	pugi::xml_node main = file.child("LabyrinthOfDimension");

	for (pugi::xml_node week = main.child("Schedule").child("Week"); week; week = week.next_sibling("Week"))
	{
		int nWeek = week.attribute("Number").as_int();

		if (nWeek < 1 || nWeek > 5)
		{
			g_Log.MsgBox("[LABYRINTH][FATAL] Wrong Week Number: %d", nWeek);
			return;
		}

		for (pugi::xml_node day = week.child("Day"); day; day = day.next_sibling("Day"))
		{
			int nDay = day.attribute("Number").as_int();

			if (nDay < 1 || nDay > MAX_LAB_LEAGUE_DAY)
			{
				g_Log.MsgBox("[LABYRINTH][FATAL] Wrong Day Number: %d", nDay);
				return;
			}

			this->m_Schedule[nDay].iWeek = nWeek;
			this->m_Schedule[nDay].iDay = nDay;
			this->m_Schedule[nDay].iType = day.attribute("Type").as_int();
		}
	}

	pugi::xml_node point = main.child("WinningPoint");
	this->m_nKillGoblinPoint = point.attribute("KillGoblin").as_int();
	this->m_nFirstPlayPoint = point.attribute("FirstPlay").as_int();
	this->m_nFastFinishPoint = point.attribute("FastFinish").as_int();
	this->m_nFastFinishMaxTime = point.attribute("FastFinishMaxTime").as_int();

	for (pugi::xml_node floor = point.child("Event"); floor; floor = floor.next_sibling("Event"))
	{
		int nFloor = floor.attribute("Floor").as_int();

		if (nFloor >= 0 && nFloor <= MAX_LAB_FLOOR)
		{
			this->m_nFloorFirstPoint[nFloor] = floor.attribute("First").as_int();
			this->m_nFloorRepeatPoint[nFloor] = floor.attribute("Repeat").as_int();
		}
	}

	pugi::xml_node reward = main.child("RewardInfo");

	for (pugi::xml_node floor = reward.child("FloorClear").child("Event"); floor; floor = floor.next_sibling("Event"))
	{
		int nFloor = floor.attribute("Floor").as_int();

		if (nFloor >= 0 && nFloor <= MAX_LAB_FLOOR)
		{
			this->m_nRewardRate[0][nFloor] = floor.attribute("ProbabilityRate1").as_int();
			this->m_nRewardRate[1][nFloor] = floor.attribute("ProbabilityRate2").as_int();
			this->m_nRewardRate[2][nFloor] = floor.attribute("ProbabilityRate3").as_int();
		}
	}

	for (pugi::xml_node league = reward.child("LeagueWinner").child("League"); league; league = league.next_sibling("League"))
	{
		int nLevel = league.attribute("Level").as_int();

		if (nLevel >= 1 && nLevel <= 3)
		{
			this->m_nLeagueWinnerItem[nLevel] = ITEMGET(league.attribute("ItemCat").as_int(), league.attribute("ItemIndex").as_int());
			this->m_nLeagueWinnerItemCount[nLevel] = league.attribute("ItemCount").as_int();
		}
	}
}

// dump 140448DB0: box 14,403 / 404 / 405 by the FloorClear rates of the floor (n / 10000)
int Labyrinth::DrawRewardBox(int nFloor)
{
	if (nFloor < 0 || nFloor > MAX_LAB_FLOOR)
	{
		return -1;
	}

	int nRand = rand() % 10000 + 1;
	int nSum = 0;

	for (int i = 0; i < 3; i++)
	{
		nSum += this->m_nRewardRate[i][nFloor];

		if (nRand <= nSum)
		{
			return LABYRINTH_REWARD_BOX + i;
		}
	}

	return -1;
}

_LAB_ZONE * Labyrinth::GetLabyrinthZone(int nLabConfigNum, int nZoneNumber)	// dump 140444A50
{
	if (nLabConfigNum < 0 || nLabConfigNum >= (int)this->m_vecZoneConfig.size())
	{
		g_Log.Add("[LABYRINTH][ERROR] config num is over the MAX.(%d)", nLabConfigNum);
		return NULL;
	}

	_LAB_ZONE_CONFIGURATION & Config = this->m_vecZoneConfig[nLabConfigNum];

	if (nZoneNumber < 0 || nZoneNumber >= Config.nRow * Config.nCol || nZoneNumber >= MAX_LAB_ZONE)
	{
		g_Log.Add("[LABYRINTH][ERROR] zone num is over the MAX.(%d)(MAX:%d)", nZoneNumber, Config.nRow * Config.nCol);
		return NULL;
	}

	return &Config.stZone[nZoneNumber];
}

_LAB_ZONE_TRAIT * Labyrinth::GetZoneTrait(int nZoneType, int nZoneIndex)	// dump 140447150
{
	for (size_t i = 0; i < this->m_vecZoneTrait.size(); i++)
	{
		if (this->m_vecZoneTrait[i].nZoneType == nZoneType && this->m_vecZoneTrait[i].nZoneIndex == nZoneIndex)
		{
			return &this->m_vecZoneTrait[i];
		}
	}

	return NULL;
}

// dump 140446DC0: trap zones get the first mission of their area, the main zone 5 missions drawn from its 6
int Labyrinth::AddLabyrinthMissionDataSet(int aIndex, int nLabConfigNum)
{
	LabyrinthInfo * lpLabInfo = GetLabInfo(aIndex);
	_LAB_ZONE_CONFIGURATION & Config = this->m_vecZoneConfig[nLabConfigNum];

	for (int nRow = 0; nRow < Config.nRow; nRow++)
	{
		for (int nCol = 0; nCol < Config.nCol; nCol++)
		{
			int nZone = nCol + nRow * Config.nCol;
			_LAB_ZONE * lpZone = this->GetLabyrinthZone(nLabConfigNum, nZone);

			if (lpZone == NULL)
			{
				g_Log.Add("[LABYRINTH][FATAL] %s, !!!! Fatal Error. Can't play labyrinth event. [%s][%s](%d)", __FUNCTION__, gObj[aIndex].AccountID, gObj[aIndex].Name, nLabConfigNum);
				return LAB_ERROR_ACCESS_OUT_OF_RANGE;
			}

			if (lpZone->nZoneType == LAB_ZONE_TYPE_TRAP)
			{
				_LAB_ZONE_TRAIT * lpTrait = this->GetZoneTrait(LAB_ZONE_TYPE_TRAP, lpZone->nZoneIndex);

				if (lpTrait != NULL)
				{
					int nMissionType = lpTrait->stMissionTrait[0].nMissionType;
					int nMissionValue = lpTrait->stMissionTrait[0].nMissionValue;

					// dump 140446EC6: the EXP mission may be swapped, an error skips the zone
					if (this->ChangeExpMission(aIndex, LAB_ZONE_TYPE_TRAP, lpZone->nZoneIndex, nMissionType, nMissionValue) == LAB_ERROR_NONE)
					{
						lpLabInfo->AddLabyrinthMission(nZone, nMissionType, nMissionValue, 0, 0);
					}
				}
			}
			else if (lpZone->nZoneType == LAB_ZONE_TYPE_MAIN_MISSION)
			{
				int nPrev = -1;

				_LAB_ZONE_TRAIT * lpMainTrait = this->GetZoneTrait(lpZone->nZoneType, lpZone->nZoneIndex);

				// dump 140446F08: 5 missions of the 6 of the area (LegendaryRand 0..5), the previous draw is excluded.
				// Defect of the original, fixed: an empty slot (Type < 1, an area configured with fewer than 6 missions) could be
				// drawn and gave a mission that can never be cleared; it is drawn again
				for (int nOrder = 0; nOrder < MAX_LAB_MAIN_MISSION; nOrder++)
				{
					int nLoop = 0;
					int nRand = GetLargeRand() % MAX_LAB_MISSION_TRAIT;

					while (nRand == nPrev || (lpMainTrait != NULL && lpMainTrait->stMissionTrait[nRand].nMissionType <= 0))
					{
						nLoop++;

						if (nLoop % 2000 == 0)
						{
							g_Log.Add("[LABYRINTH] [%s][%s](%d) whiling over loop, Main Mission Data Set.", gObj[aIndex].AccountID, gObj[aIndex].Name, gObj[aIndex].MapNumber);
							nLoop = 0;
						}

						nRand = GetLargeRand() % MAX_LAB_MISSION_TRAIT;
					}

					nPrev = nRand;

					_LAB_ZONE_TRAIT * lpTrait = this->GetZoneTrait(lpZone->nZoneType, lpZone->nZoneIndex);

					if (lpTrait == NULL)
					{
						g_Log.Add("[LABYRINTH][FATAL] %s, Mismatching, Zone type - index. [%s][%s](%d)", __FUNCTION__, gObj[aIndex].AccountID, gObj[aIndex].Name, lpZone->nZoneIndex);
						return LAB_ERROR_MISMATCH_ZONE_TYPE_INDEX;
					}

					int nMissionType = lpTrait->stMissionTrait[nRand].nMissionType;
					int nMissionValue = lpTrait->stMissionTrait[nRand].nMissionValue;

					this->ChangeExpMission(aIndex, LAB_ZONE_TYPE_MAIN_MISSION, lpZone->nZoneIndex, nMissionType, nMissionValue);	// dump 140447029: result not checked
					lpLabInfo->AddLabyrinthMission(nZone, nMissionType, nMissionValue, 1, nOrder);
				}
			}
		}
	}

	return LAB_ERROR_NONE;
}

// dump 140445140 (name not recovered): the EXP mission (type 7) of a user at the maximum level (Level + MasterLevel = UserMaxLevel +
// MLUserMaxLevel), who cannot gain experience, is replaced. Trap zone: a random trap area whose first mission is not type 4; main
// zone: another of the 6 missions of the area that is not EXP.
// Defect of the original, fixed: 140445198 jumps out when the level is >= the maximum (jge), so it replaced the EXP mission of the
// users below the maximum, who need it, and left it to the maximum level ones, against its own log "Max level user"
int Labyrinth::ChangeExpMission(int aIndex, int nZoneType, int nZoneIndex, int &nMissionType, int &nMissionValue)
{
	LPOBJ lpObj = &gObj[aIndex];
	int nUserLevel = lpObj->m_PlayerData->MasterLevel + lpObj->Level;

	if (nUserLevel < g_ConfigRead.data.common.UserMaxLevel + g_ConfigRead.data.common.MLUserMaxLevel || nMissionType != LAB_MISSION_EXP)
	{
		return LAB_ERROR_NONE;
	}

	g_Log.Add("[LABYRINTH] [%s][%s](%d) Max level user(%d).", lpObj->AccountID, lpObj->Name, lpObj->MapNumber, nUserLevel);

	int nOldValue = nMissionValue;
	int nLoop = 0;

	if (nZoneType == LAB_ZONE_TYPE_TRAP)
	{
		while (true)
		{
			_LAB_ZONE_TRAIT & Trait = this->m_vecZoneTrait[rand() % this->m_vecZoneTrait.size()];

			if (Trait.nZoneType == LAB_ZONE_TYPE_TRAP && Trait.stMissionTrait[0].nMissionType != 4)
			{
				nMissionType = Trait.stMissionTrait[0].nMissionType;
				nMissionValue = Trait.stMissionTrait[0].nMissionValue;
				break;
			}

			nLoop++;

			if (nLoop % 2000 == 0)
			{
				g_Log.Add("[LABYRINTH] [%s][%s](%d) whiling over loop, EXP Mission change.[%d]", lpObj->AccountID, lpObj->Name, lpObj->MapNumber, LAB_ZONE_TYPE_TRAP);
				nLoop = 0;
			}
		}

		g_Log.Add("[LABYRINTH] [%s][%s](%d) EXP Mission change. [%d] Type: %d -> %d, Value: %d -> %d",
			lpObj->AccountID, lpObj->Name, lpObj->MapNumber, LAB_ZONE_TYPE_TRAP, LAB_MISSION_EXP, nMissionType, nOldValue, nMissionValue);
		return LAB_ERROR_NONE;
	}

	if (nZoneType == LAB_ZONE_TYPE_MAIN_MISSION)
	{
		_LAB_ZONE_TRAIT * lpTrait = this->GetZoneTrait(LAB_ZONE_TYPE_MAIN_MISSION, nZoneIndex);

		if (lpTrait == NULL)
		{
			g_Log.Add("[LABYRINTH][ERROR] EXP Mission change - failed find main mission zone. [%s][%s](%d)", lpObj->AccountID, lpObj->Name, lpObj->MapNumber);
			return LAB_ERROR_MISMATCH_ZONE_TYPE_INDEX;
		}

		int nRand = GetLargeRand() % MAX_LAB_MISSION_TRAIT;

		while (lpTrait->stMissionTrait[nRand].nMissionType == LAB_MISSION_EXP)
		{
			nLoop++;

			if (nLoop % 2000 == 0)
			{
				g_Log.Add("[LABYRINTH] [%s][%s](%d) whiling over loop, EXP Mission change.[%d]", lpObj->AccountID, lpObj->Name, lpObj->MapNumber, LAB_MISSION_EXP);
				nLoop = 0;
			}

			nRand = GetLargeRand() % MAX_LAB_MISSION_TRAIT;
		}

		nMissionType = lpTrait->stMissionTrait[nRand].nMissionType;
		nMissionValue = lpTrait->stMissionTrait[nRand].nMissionValue;

		g_Log.Add("[LABYRINTH] [%s][%s](%d) EXP Mission change. [%d] Type: %d -> %d, Value: %d -> %d",
			lpObj->AccountID, lpObj->Name, lpObj->MapNumber, LAB_MISSION_EXP, LAB_MISSION_EXP, nMissionType, nOldValue, nMissionValue);
	}

	return LAB_ERROR_NONE;
}

int Labyrinth::FindEntranceZone(int nLabConfigNum, int &nZoneNumber)	// dump 1404471A0
{
	if (nLabConfigNum < 0 || nLabConfigNum >= (int)this->m_vecZoneConfig.size())
	{
		return LAB_ERROR_NOT_FOUND_ENTRANCE_ZONE;
	}

	_LAB_ZONE_CONFIGURATION & Config = this->m_vecZoneConfig[nLabConfigNum];

	for (int i = 0; i < Config.nRow * Config.nCol && i < MAX_LAB_ZONE; i++)
	{
		if (Config.stZone[i].nZoneType == LAB_ZONE_TYPE_ENTRANCE)
		{
			nZoneNumber = i;
			return LAB_ERROR_NONE;
		}
	}

	return LAB_ERROR_NOT_FOUND_ENTRANCE_ZONE;
}

int Labyrinth::FindMainMissionZone(int nLabConfigNum, int &nZoneNumber)	// dump 140447270
{
	if (nLabConfigNum < 0 || nLabConfigNum >= (int)this->m_vecZoneConfig.size())
	{
		return LAB_ERROR_NOT_FOUND_ENTRANCE_ZONE;
	}

	_LAB_ZONE_CONFIGURATION & Config = this->m_vecZoneConfig[nLabConfigNum];

	for (int i = 0; i < Config.nRow * Config.nCol && i < MAX_LAB_ZONE; i++)
	{
		if (Config.stZone[i].nZoneType == LAB_ZONE_TYPE_MAIN_MISSION)
		{
			nZoneNumber = i;
			return LAB_ERROR_NONE;
		}
	}

	return LAB_ERROR_NOT_FOUND_ENTRANCE_ZONE;
}

// dump 140444E40: monster stats from the user's damage / defense and the floor multipliers
void Labyrinth::ReBalanceMonster(LPOBJ lpObj, LPOBJ lpMonsterObj)
{
	LabyrinthInfo * lpLabInfo = &lpObj->m_PlayerData->m_LabyrinthInfo;
	int nUserLevel = lpObj->m_PlayerData->MasterLevel + lpObj->Level;
	_LAB_REBALANCING_CONST_VALUE Value = { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f };

	std::map<int, _LAB_REBALANCING_CONST_VALUE>::iterator it = this->m_mapRebalanceValue.find(lpLabInfo->m_nDimensionLevel);

	if (it == this->m_mapRebalanceValue.end())
	{
		g_Log.Add("[LABYRINTH][ERROR] [%s][%s](%d) Not found, monster rebalance value.(Dimension Lv:%d)", lpObj->AccountID, lpObj->Name, lpObj->MapNumber, lpLabInfo->m_nDimensionLevel);
	}
	else
	{
		Value = it->second;
	}

	int nHalfLevel = nUserLevel / 2;
	int nDefense20 = lpLabInfo->m_nLabDefenceValue / 20;
	double dMaxLife = (double)(lpLabInfo->m_nLabAttackMinValue / 2) * lpMonsterObj->MaxLife + (double)nUserLevel * lpMonsterObj->MaxLife;

	lpMonsterObj->MaxLife = dMaxLife * Value.fHP;
	lpMonsterObj->Life = lpMonsterObj->MaxLife;

	int nAttackMin = (int)((nDefense20 * lpMonsterObj->m_AttackDamageMin + nHalfLevel) * Value.fDamageMin);
	int nAttackMax = (int)((nDefense20 * lpMonsterObj->m_AttackDamageMax + nHalfLevel) * Value.fDamageMax);
	int nPrevDefense = (lpMonsterObj->m_Defense > 0) ? (lpLabInfo->m_nLabAttackMaxValue / lpMonsterObj->m_Defense) : 0;
	int nDefense = (int)((nPrevDefense + nHalfLevel) * Value.fDefense);
	int nPrevAttackMax = nDefense20 * lpMonsterObj->m_AttackDamageMax + nHalfLevel;
	int nExpLevel = (lpMonsterObj->m_iExpLevel > 0) ? (int)(((nPrevAttackMax + nPrevDefense) / lpMonsterObj->m_iExpLevel + nUserLevel / 3) * Value.fExpLevel) : lpMonsterObj->m_iExpLevel;

	lpMonsterObj->m_AttackDamageMin = nAttackMin;
	lpMonsterObj->m_AttackDamageMax = nAttackMax;
	lpMonsterObj->m_Defense = nDefense;
	lpMonsterObj->m_iExpLevel = nExpLevel;
}

// Local SDK duration integration for the QWORD regeneration consumer sub_140683D70: preserve the existing Labyrinth DWORD result.
// This SDK helper is not identified as the original S22 instance monster producer; do not infer its extension from another owner.
void Labyrinth::AddLabyrinthMonster(LPOBJ lpObj, int nInstanceIndex, int nMonsterClass)
{
	int iIndex = gObjAddMonster(lpObj->MapNumber);

	if (iIndex < 0)
	{
		return;
	}

	LPOBJ lpMonster = &gObj[iIndex];

	gObjSetMonster(iIndex, nMonsterClass);
	lpMonster->MapNumber = lpObj->MapNumber;
	gMSetBase.GetBoxPosition(lpObj->MapNumber, 14, 7, 30, 19, lpMonster->X, lpMonster->Y);
	lpMonster->m_PosNum = -1;
	lpMonster->TX = lpMonster->X;
	lpMonster->TY = lpMonster->Y;
	lpMonster->m_OldX = lpMonster->X;
	lpMonster->m_OldY = lpMonster->Y;
	lpMonster->StartX = (BYTE)lpMonster->X;
	lpMonster->StartY = (BYTE)lpMonster->Y;

	LPMONSTER_ATTRIBUTE lpMAttr = gMAttr.GetAttr(nMonsterClass);

	if (lpMAttr == NULL)
	{
		g_Log.Add("[LABYRINTH][ERROR] Failed, get monster attribute. (%d)", nMonsterClass);
		lpMonster->MaxRegenTime = 10000;
	}
	else
	{
		lpMonster->MaxRegenTime = (DWORD)lpMAttr->m_RegenTime * 1000;
	}

	lpMonster->Dir = rand() % 8;
	lpMonster->m_MoveRange = 15;

	this->ReBalanceMonster(lpObj, lpMonster);
	g_InstanceSystemMgr->AddInstanceMonster(nInstanceIndex, iIndex);
}

// dump 140447340
int Labyrinth::MoveLabyrinthZone(int aIndex, int nLabConfigNum, int nMoveZoneNumber)
{
	LPOBJ lpObj = &gObj[aIndex];
	LabyrinthInfo * lpLabInfo = GetLabInfo(aIndex);
	int nPrevZoneNum = lpLabInfo->m_nCurrentZone;
	int nInstanceIndex = -1;

	if (GetInstanceIndexFromMapNumber(lpObj->MapNumber, nInstanceIndex) != EN_INSTANCE_ERROR_NONE || g_InstanceSystemMgr == NULL)
	{
		g_Log.Add("[LABYRINTH][FATAL] %s, Failed get instance index number [%s][%s](%d)", __FUNCTION__, lpObj->AccountID, lpObj->Name, lpObj->MapNumber);
		return LAB_ERROR_INVALID_USER;
	}

	g_InstanceSystemMgr->DeleteAllInstanceMonster(nInstanceIndex);
	g_InstanceSystemMgr->DeleteAllInstanceMapItem(nInstanceIndex);

	_LAB_ZONE * lpLabZone = this->GetLabyrinthZone(nLabConfigNum, nMoveZoneNumber);

	if (lpLabZone == NULL)
	{
		g_Log.Add("[LABYRINTH][FATAL] %s, Failed get labyrinth zone info. [%s][%s](%d)(%d)", __FUNCTION__, lpObj->AccountID, lpObj->Name, nLabConfigNum, nMoveZoneNumber);
		return LAB_ERROR_ACCESS_OUT_OF_RANGE;
	}

	lpLabInfo->AddZonePath(nMoveZoneNumber);

	if (lpLabZone->nZoneType == LAB_ZONE_TYPE_TRAP || lpLabZone->nZoneType == LAB_ZONE_TYPE_MAIN_MISSION)
	{
		_LAB_ZONE_TRAIT * lpTrait = this->GetZoneTrait(lpLabZone->nZoneType, lpLabZone->nZoneIndex);

		if (lpTrait != NULL)
		{
			for (std::map<int, int>::iterator it = lpTrait->mapMonsterGen.begin(); it != lpTrait->mapMonsterGen.end(); it++)
			{
				for (int i = 0; i < it->second; i++)
				{
					this->AddLabyrinthMonster(lpObj, nInstanceIndex, it->first);
				}
			}
		}
	}

	// the goblin may wait in the main mission zone of a short walk (S22)
	if (lpLabZone->nZoneType == LAB_ZONE_TYPE_MAIN_MISSION && this->m_nGoblinType >= 0 &&
		lpLabInfo->GetMiddleZonePathCount() <= this->m_nGoblinMaxZoneOpen && (rand() % 10000) + 1 <= this->m_nGoblinRate)
	{
		this->AddLabyrinthMonster(lpObj, nInstanceIndex, this->m_nGoblinType);
	}

	lpObj->X = LABYRINTH_POS_X;
	lpObj->Y = LABYRINTH_POS_Y;
	lpObj->TX = lpObj->X;
	lpObj->TY = lpObj->Y;
	lpObj->m_OldX = lpObj->X;
	lpObj->m_OldY = lpObj->Y;
	lpObj->Dir = 3;
	lpObj->PathCount = 0;
	lpObj->Teleport = 0;

	PMSG_ANS_MOVE_LABYRINTH_ZONE pMsg;

	PHeadSubSetBE((LPBYTE)&pMsg, 0x77, 0x01, sizeof(pMsg));
	pMsg.btResult = 0;
	pMsg.btMapNumber = GetClientMapNumber(lpObj->MapNumber);
	pMsg.btX = LABYRINTH_POS_X;
	pMsg.btY = LABYRINTH_POS_Y;
	pMsg.btMaxColumn = this->m_vecZoneConfig[nLabConfigNum].nCol;
	pMsg.btMaxRow = this->m_vecZoneConfig[nLabConfigNum].nRow;
	pMsg.btColumn = lpLabZone->nCol;
	pMsg.btRow = lpLabZone->nRow;
	pMsg.btMapIndex = lpLabZone->nLabIndex;
	pMsg.btZoneType = lpLabZone->nZoneType;
	pMsg.btZoneIndex = lpLabZone->nZoneIndex;
	memcpy(pMsg.btGate, lpLabZone->btGate, MAX_LAB_GATE);

	lpLabInfo->m_nCurrentZone = nMoveZoneNumber;

	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));

	gObjViewportListProtocolDestroy(lpObj);
	gObjViewportClose(lpObj);
	gObjClearViewportOfMine(lpObj);
	gObjViewportListProtocolCreate(lpObj);

	lpObj->RegenMapNumber = lpObj->MapNumber;
	lpObj->RegenMapX = LABYRINTH_POS_X;
	lpObj->RegenMapY = LABYRINTH_POS_Y;
	lpObj->RegenOk = 1;

	g_Log.Add("[LABYRINTH] [%s][%s](%d) Move the labyrinth zone (configure num = %d). (%d) -> (%d)", lpObj->AccountID, lpObj->Name, lpObj->MapNumber,
		lpLabInfo->m_nConfigNum, nPrevZoneNum, lpLabInfo->m_nCurrentZone);
	return LAB_ERROR_NONE;
}

// dump 140444B20: the instance is freed when the user leaves the instance map (move gate, logout, death)
int Labyrinth::LeaveLabyrinth(int aIndex)
{
	if (CheckLabUser(aIndex, "Labyrinth::LeaveLabyrinth", 363) == false)	// dump 140444B3A
	{
		g_Log.Add("[LABYRINTH][ERROR] %s, Not User.", __FUNCTION__);
		return LAB_ERROR_NOT_USER;
	}

	LPOBJ lpObj = &gObj[aIndex];
	LabyrinthInfo * lpLabInfo = GetLabInfo(aIndex);
	int nInstanceIndex = -1;

	if (GetInstanceIndexFromMapNumber(lpObj->MapNumber, nInstanceIndex) != EN_INSTANCE_ERROR_NONE || g_InstanceSystemMgr == NULL)
	{
		g_Log.Add("[LABYRINTH][ERROR] %s, Can't translate instance index. [%s][%s](%d)", __FUNCTION__, lpObj->AccountID, lpObj->Name, lpObj->MapNumber);
		return LAB_ERROR_INVALID_USER;
	}

	if (lpLabInfo->m_bPlaying == false)
	{
		g_Log.Add("[LABYRINTH][WARN] user already left.[%s][%s](%d)", lpObj->AccountID, lpObj->Name, lpObj->MapNumber);
		return LAB_ERROR_NONE;
	}

	int nResult = g_InstanceSystemMgr->RequestFreeInstanceResource(nInstanceIndex, aIndex, EN_INSTANCE_CONTENTS_TYPE_LABYRINTH);

	if (nResult != EN_INSTANCE_ERROR_NONE)	// dump 140444C6E: the user stays playing
	{
		g_Log.Add("[LABYRINTH][ERROR] %s, %s %d", __FUNCTION__, __FILE__, __LINE__);
		return nResult;
	}

	_LAB_ZONE * lpZone = this->GetLabyrinthZone(lpLabInfo->m_nConfigNum, lpLabInfo->m_nCurrentZone);

	if (lpZone == NULL)	// dump 140444CF6
	{
		g_Log.Add("[LABYRINTH][ERROR] %s, Can't find Labyrinth zone info.[%s][%s](%d)(%d)", __FUNCTION__, lpObj->AccountID, lpObj->Name,
			lpLabInfo->m_nConfigNum, lpLabInfo->m_nCurrentZone);
		lpLabInfo->m_bPlaying = false;
		this->LoggingLabyrinthMissionInfo(aIndex);
		return LAB_ERROR_ACCESS_OUT_OF_RANGE;
	}

	g_Log.Add("[LABYRINTH] [%s][%s] Leave Labyrinth. (Close, OK!)", lpObj->AccountID, lpObj->Name);

	if (lpLabInfo->GetProgressQuestMission(lpLabInfo->m_nCurrentZone, lpZone->nZoneType) == NULL)	// dump 140444DAB: also outside the mission zones
	{
		g_Log.Add("[LABYRINTH] %s, Can't find Labyrinth quest mission info.(It's not mission zone) [%s][%s](%d)(%d)", __FUNCTION__, lpObj->AccountID,
			lpObj->Name, lpLabInfo->m_nConfigNum, lpLabInfo->m_nCurrentZone);
		lpLabInfo->m_bPlaying = false;
		this->LoggingLabyrinthMissionInfo(aIndex);
		return LAB_ERROR_NOT_FOUND_SUB_MISSION_INFO;
	}

	lpLabInfo->m_bPlaying = false;
	this->LoggingLabyrinthMissionInfo(aIndex);
	return LAB_ERROR_NONE;
}

// S22 IGC.GameServer_R_dump.exe sub_140447D50 (+ sub_140449110): the main missions and the sub missions of the user when he leaves
void Labyrinth::LoggingLabyrinthMissionInfo(int aIndex)
{
	if (CheckLabUser(aIndex, "Labyrinth::LoggingLabyrinthMissionInfo", 1670) == false)	// dump 140447D59
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	LabyrinthInfo * lpLabInfo = GetLabInfo(aIndex);

	for (size_t i = 0; i < lpLabInfo->m_vecMainMission.size(); i++)
	{
		_LAB_MISSION * lpMission = &lpLabInfo->m_vecMainMission[i];

		g_Log.Add("[LABYRINTH] [%s][%s](%d) [MISSION-LIST][MAIN %d](%d) MissionType(%d) State(%d) (%d / %d), RewardState(%d) RewardRuud(%d)",
			lpObj->AccountID, lpObj->Name, lpObj->MapNumber, lpMission->nMainMissionOrdering, lpMission->nZoneNumber, lpMission->nMissionType,
			lpMission->nMissionState, lpMission->nScoreValue, lpMission->nMissionValue, lpMission->nRewardState, lpMission->nRewardValue);
	}

	for (std::map<int, _LAB_MISSION>::iterator it = lpLabInfo->m_mapSubMission.begin(); it != lpLabInfo->m_mapSubMission.end(); it++)
	{
		_LAB_MISSION * lpMission = &it->second;

		g_Log.Add("[LABYRINTH] [%s][%s](%d) [MISSION-LIST][SUB](%d) MissionType(%d) State(%d) (%d / %d)", lpObj->AccountID, lpObj->Name,
			lpObj->MapNumber, lpMission->nZoneNumber, lpMission->nMissionType, lpMission->nMissionState, lpMission->nScoreValue, lpMission->nMissionValue);
	}
}

bool Labyrinth::IsLabyrinthMap(int iMapNumber)
{
	if (IsInstanceSystemServer() == FALSE || IS_INSTANCE_MAP(iMapNumber) == false || g_InstanceSystemMgr == NULL)
	{
		return false;
	}

	InstanceObject * lpInstance = g_InstanceSystemMgr->GetInstanceObject(iMapNumber - INSTANCE_MAP_BASE);
	return lpInstance != NULL && lpInstance->GetContentsType() == EN_INSTANCE_CONTENTS_TYPE_LABYRINTH;
}

// ------------------------------------------------------------------ league schedule

bool Labyrinth::IsPlayLimitTime()	// dump 140443030: no play on the league start and reward days
{
	time_t tNow = time(NULL);
	tm * lpTm = localtime(&tNow);
	_LAB_SCHEDULE_DAY & Day = this->m_Schedule[lpTm->tm_mday];

	return Day.iWeek != 0 && (Day.iType == 0 || Day.iType == 2);
}

int Labyrinth::GetScheduleWeek()	// dump 1404484E0
{
	time_t tNow = time(NULL);
	return this->m_Schedule[localtime(&tNow)->tm_mday].iWeek;
}

int Labyrinth::GetScheduleType()	// dump 140448570
{
	time_t tNow = time(NULL);
	return this->m_Schedule[localtime(&tNow)->tm_mday].iType;
}

INT64 Labyrinth::GetLeftLeagueSeconds()	// dump 140448420: time to the next league start / reward day
{
	time_t tNow = time(NULL);
	tm Now = *localtime(&tNow);

	for (int nDay = Now.tm_mday + 1; nDay <= MAX_LAB_LEAGUE_DAY; nDay++)
	{
		if (this->m_Schedule[nDay].iWeek != 0 && (this->m_Schedule[nDay].iType == 0 || this->m_Schedule[nDay].iType == 2))
		{
			tm Next = Now;

			Next.tm_mday = nDay;
			Next.tm_hour = 0;
			Next.tm_min = 0;
			Next.tm_sec = 0;
			return (INT64)(mktime(&Next) - tNow);
		}
	}

	return 0;
}

// ------------------------------------------------------------------ client

void Labyrinth::CGReqLabyrinth(BYTE *aRecv, int aIndex)	// dump ProtocolCore case 0x77
{
	// the dump checks the user in each handler with its name and line (1404454E8 / 14044563F / 140445864 / 140445DE5 / 1404461AC)
	const char * szFunc = NULL;
	int iLine = 0;

	switch (aRecv[3])
	{
		case 0x00:	szFunc = "Labyrinth::CGReqCheckLabyrinthEntering";	iLine = 643;	break;
		case 0x01:	szFunc = "Labyrinth::CGReqEnterLabyrinth";	iLine = 724;	break;
		case 0x05:	szFunc = "Labyrinth::CGReqMoveLabyrinthZone";	iLine = 874;	break;
		case 0x18:	szFunc = "Labyrinth::CGReqGetLabyrinthLeagueInfo";	iLine = 595;	break;
		case 0x20:	szFunc = "Labyrinth::CGReqLeaveLabyrinth";	iLine = 988;	break;
		default:	return;
	}

	if (CheckLabUser(aIndex, szFunc, iLine) == false)
	{
		return;
	}

	switch (aRecv[3])
	{
		case 0x00:
			this->CGReqCheckLabyrinthEntering(aIndex, (PMSG_REQ_LABYRINTH_FLOOR *)aRecv);
			break;
		case 0x01:
			this->CGReqEnterLabyrinth(aIndex, (PMSG_REQ_LABYRINTH_FLOOR *)aRecv);
			break;
		case 0x05:
			this->CGReqMoveLabyrinthZone(aIndex, (PMSG_REQ_MOVE_LABYRINTH_ZONE *)aRecv);
			break;
		case 0x18:
			this->CGReqGetLabyrinthLeagueInfo(aIndex);
			break;
		case 0x20:
			this->CGReqLeaveLabyrinth(aIndex);
			break;
	}
}

void Labyrinth::SendRequestEnterResult(int aIndex, BYTE btFlag, BYTE btResult)	// dump 140448100
{
	PMSG_ANS_LABYRINTH_ENTER pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0x77, 0x00, sizeof(pMsg));
	pMsg.btFlag = btFlag;
	pMsg.btResult = btResult;
	pMsg.dwValue = (btResult == LAB_ENTER_TIME_LIMIT) ? 10 : 0;

	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// dump 140445620: on a normal server the user goes to the gate 533 (instance server), there an instance is reserved
void Labyrinth::CGReqCheckLabyrinthEntering(int aIndex, PMSG_REQ_LABYRINTH_FLOOR *lpMsg)
{
	LPOBJ lpObj = &gObj[aIndex];
	LabyrinthInfo * lpLabInfo = GetLabInfo(aIndex);

	if (this->m_bEnable == false)
	{
		return;
	}

	if (lpObj->Level + lpObj->m_PlayerData->MasterLevel < 400 || lpObj->m_PlayerData->ChangeUP < 2)
	{
		g_Log.Add("[LABYRINTH_R] [%s][%s] Can't enter the labyrinth. Need more the level.(%d)", lpObj->AccountID, lpObj->Name, lpObj->Level + lpObj->m_PlayerData->MasterLevel);
		this->SendRequestEnterResult(aIndex, 0, LAB_ENTER_LEVEL);
		return;
	}

	if (this->IsPlayLimitTime() == true)
	{
		g_Log.Add("[LABYRINTH_R] [%s][%s] Can't enter the labyrinth. Time to limit.", lpObj->AccountID, lpObj->Name);
		this->SendRequestEnterResult(aIndex, 0, LAB_ENTER_TIME_LIMIT);
		return;
	}

	if (lpLabInfo->m_bDBInfoLoad == false)
	{
		g_Log.Add("[LABYRINTH][ERROR] [%s][%s] Labyrinth DB info not loaded.(%d)", lpObj->AccountID, lpObj->Name, 0);
		this->GDReqLabyrinthInfo(aIndex);
		this->SendRequestEnterResult(aIndex, 0, LAB_ENTER_DB_NOT_LOADED);
		return;
	}

	if (lpObj->m_PlayerData->m_bPStoreOpen == true)
	{
		g_Log.Add("[LABYRINTH] [%s][%s](%d) Can't enter the labyrinth. pShop OpenState.", lpObj->AccountID, lpObj->Name, lpObj->MapNumber);
		return;
	}

	if (lpMsg->wFloor > MAX_LAB_FLOOR)
	{
		g_Log.Add("[LABYRINTH_R] [%s][%s](%d) Can't enter the labyrinth. Wrong Dimension Level.", lpObj->AccountID, lpObj->Name, lpObj->MapNumber);
		return;
	}

	if (IsInstanceSystemServer() == FALSE)
	{
		gObjMoveGate(aIndex, LABYRINTH_GATE);
		return;
	}

	int nRet = (g_InstanceSystemMgr != NULL) ? g_InstanceSystemMgr->RequestAllocInstanceResource(aIndex, EN_INSTANCE_CONTENTS_TYPE_LABYRINTH) : EN_INSTANCE_ERROR_LACK_OF_INSTANCE_OBJECT;

	if (nRet != EN_INSTANCE_ERROR_NONE)
	{
		g_Log.Add("[LABYRINTH] [%s][%s] Can't use instance resource.(nRet:%d)", lpObj->AccountID, lpObj->Name, nRet);
		this->SendRequestEnterResult(aIndex, 0, LAB_ENTER_INSTANCE_FAIL);
		return;
	}

	this->SendRequestEnterResult(aIndex, 1, LAB_ENTER_OK);
}

// dump 140445840: Elena's Letter, entry limit, random path of the floor, entrance zone
void Labyrinth::CGReqEnterLabyrinth(int aIndex, PMSG_REQ_LABYRINTH_FLOOR *lpMsg)
{
	LPOBJ lpObj = &gObj[aIndex];
	LabyrinthInfo * lpLabInfo = GetLabInfo(aIndex);
	int nInstanceIndex = -1;

	if (g_InstanceSystemMgr == NULL)
	{
		g_Log.Add("[LABYRINTH][ERROR] CGReqEnterLabyrinth, g_InstanceSystemMg is NULL [%s][%s]", lpObj->AccountID, lpObj->Name);
		return;
	}

	if (g_InstanceSystemMgr->FindRegistUser(lpObj->Name, nInstanceIndex, EN_INSTANCE_CONTENTS_TYPE_LABYRINTH) != EN_INSTANCE_REGIST_USER_FIND)
	{
		g_Log.Add("[LABYRINTH][ERROR] CGReqEnterLabyrinth, not find inst obj info. retry..[%s][%s]", lpObj->AccountID, lpObj->Name);
		return;
	}

	if (this->IsPlayLimitTime() == true)
	{
		g_Log.Add("[LABYRINTH] [%s][%s] Can't enter the labyrinth. (Enter Check).", lpObj->AccountID, lpObj->Name);
		this->SendRequestEnterResult(aIndex, 0, LAB_ENTER_TIME_LIMIT);
		return;
	}

	// dump 140445840: the daily entry count against the limit (the VIP one 1404B6790 (2, 7) for a VIP user), no loaded check and
	// no entry pass for the Labyrinth
	if (lpObj->m_PlayerData->m_btEventMapEnterCount[EVENTMAP_LABYRINTH] >= g_EventMapPoint.GetEnterLimit(lpObj, EVENTMAP_LABYRINTH))
	{
		g_Log.Add("[LABYRINTH] [%s][%s] Can't enter the labyrinth. (Max Entry Limit).", lpObj->AccountID, lpObj->Name);
		this->SendRequestEnterResult(aIndex, 0, LAB_ENTER_MAX_ENTRY);
		return;
	}

	if (lpObj->m_PlayerData->m_bPStoreOpen == true)
	{
		g_Log.Add("[LABYRINTH] [%s][%s](%d) Can't enter the labyrinth. pShop OpenState.", lpObj->AccountID, lpObj->Name, lpObj->MapNumber);
		return;
	}

	if (lpMsg->wFloor > MAX_LAB_FLOOR || this->m_vecZoneConfig.empty())
	{
		g_Log.Add("[LABYRINTH_R] [%s][%s](%d) Can't enter the labyrinth. Wrong Dimension Level.", lpObj->AccountID, lpObj->Name, lpObj->MapNumber);
		return;
	}

	int nItemPos = -1;

	for (int n = INVETORY_WEAR_SIZE; n < INVENTORY_SIZE; n++)
	{
		if (lpObj->pInventory[n].IsItem() == TRUE && lpObj->pInventory[n].m_Type == LABYRINTH_ENTER_ITEM && lpObj->pInventory[n].m_Durability >= 1.0f)
		{
			nItemPos = n;
			break;
		}
	}

	if (nItemPos == -1)
	{
		g_Log.Add("[LABYRINTH] [%s][%s](%d) Can't enter the labyrinth. No Enter Item Found.", lpObj->AccountID, lpObj->Name, lpObj->MapNumber);
		return;
	}

	lpObj->pInventory[nItemPos].m_Durability -= 1.0f;

	if (lpObj->pInventory[nItemPos].m_Durability < 1.0f)
	{
		gObjInventoryDeleteItem(aIndex, nItemPos);
		GSProtocol.GCInventoryItemDeleteSend(aIndex, nItemPos, 1);
	}
	else
	{
		GSProtocol.GCItemDurSend(aIndex, nItemPos, (BYTE)lpObj->pInventory[nItemPos].m_Durability, 1);
	}

	int nConfigNum = rand() % this->m_vecZoneConfig.size();
	int nEntranceZone = -1;

	lpLabInfo->Init();
	lpLabInfo->m_nDimensionLevel = lpMsg->wFloor;
	lpLabInfo->m_nConfigNum = nConfigNum;
	this->AddLabyrinthMissionDataSet(aIndex, nConfigNum);
	lpLabInfo->m_bDBInfoLoad = true;
	g_InstanceSystemMgr->SetInstanceState(nInstanceIndex, EN_INSTANCE_STATE_PLAYING);
	lpLabInfo->m_nClearPoint = 0;
	lpLabInfo->m_dwEnterTick = GetTickCount64();
	lpLabInfo->m_bPlaying = true;

	lpObj->MapNumber = GetInstanceMapNumber(nInstanceIndex);
	g_Log.Add("[LABYRINTH] [INFO] instance user mapnum [%s][%s] (%d + %d) = %d", lpObj->AccountID, lpObj->Name, INSTANCE_MAP_BASE, nInstanceIndex, lpObj->MapNumber);

	if (this->FindEntranceZone(nConfigNum, nEntranceZone) != LAB_ERROR_NONE)
	{
		g_Log.Add("[LABYRINTH][FATAL] %s, Not found Entrace Zone [%s][%s](%d)(%d)", __FUNCTION__, lpObj->AccountID, lpObj->Name, lpObj->MapNumber, nConfigNum);
		this->SendRequestEnterResult(aIndex, 0, 0xFE);
		return;
	}

	lpLabInfo->CheckLabyrinthUserAbility(lpObj);
	g_Log.Add("[LABYRINTH] [%s][%s](%d) Enter the labyrinth.", lpObj->AccountID, lpObj->Name, lpObj->MapNumber);
	this->LoggingLabyrinthInfo(aIndex);	// dump 140445CEC

	this->MoveLabyrinthZone(aIndex, nConfigNum, nEntranceZone);
	this->SendCurrentZoneMissionInfo(aIndex, nEntranceZone);

	int nMainZone = -1;

	if (this->FindMainMissionZone(nConfigNum, nMainZone) == LAB_ERROR_NONE)
	{
		lpLabInfo->AddZonePath(nMainZone);
	}

	this->SendZonePath(aIndex);
	this->SendDimensionLevel(aIndex);
	g_EventMapPoint.AddEnterCount(lpObj, EVENTMAP_LABYRINTH);
}

// S22 IGC.GameServer_R_dump.exe sub_140447B50 (with sub_140449550 = m_vecZonePath.size() and sub_140447A80 = col + row * nCol):
// one line with the configuration (+1), the dimension level, the entire exp / kill count and the zone path count, then one line
// per used zone (zone type != 0) of the 100 of the configuration (dump zone entry 0x18 bytes from +0x10 of the 0x970 config:
// row, col, lab index, type, index, 4 gates). Original defects not reproduced: the "(=%d)" zone number was computed from the
// configuration size (nCol * nRow + nCol, the same for every zone) instead of the zone row / col, and Type-Index printed the zone
// type twice; both print the real values here. The configuration number is range checked (the dump indexes the vector directly).
void Labyrinth::LoggingLabyrinthInfo(int aIndex)
{
	if (CheckLabUser(aIndex, "Labyrinth::LoggingLabyrinthInfo", 1639) == false)	// dump 140447B60
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	LabyrinthInfo * lpLabInfo = GetLabInfo(aIndex);

	g_Log.Add("[LABYRINTH] [%s][%s](%d) Labyrinth Info. Configure(%d), Dim Lv(%d) (%I64d/%I64d)(%d)", lpObj->AccountID, lpObj->Name, lpObj->MapNumber,
		lpLabInfo->m_nConfigNum + 1, lpLabInfo->m_nDimensionLevel, lpLabInfo->m_nEntireExp, lpLabInfo->m_nEntireKillMonCnt, (int)lpLabInfo->m_vecZonePath.size());

	if (lpLabInfo->m_nConfigNum < 0 || lpLabInfo->m_nConfigNum >= (int)this->m_vecZoneConfig.size())
	{
		return;
	}

	_LAB_ZONE_CONFIGURATION & Config = this->m_vecZoneConfig[lpLabInfo->m_nConfigNum];

	for (int i = 0; i < MAX_LAB_ZONE; i++)
	{
		_LAB_ZONE & Zone = Config.stZone[i];

		if (Zone.nZoneType == 0)
		{
			continue;
		}

		g_Log.Add("[LABYRINTH] [%s][%s](%d) ZoneNum [%d][%d](=%d) Type-Index(%d-%d) [%d][%d][%d][%d] (count:%d)", lpObj->AccountID, lpObj->Name, lpObj->MapNumber,
			Zone.nRow, Zone.nCol, Zone.nCol + Zone.nRow * Config.nCol, Zone.nZoneType, Zone.nZoneIndex, Zone.btGate[0], Zone.btGate[1], Zone.btGate[2], Zone.btGate[3], i);
	}
}

// dump 140445DC0: through a gate of the current zone (2 = needs the mission of the zone)
void Labyrinth::CGReqMoveLabyrinthZone(int aIndex, PMSG_REQ_MOVE_LABYRINTH_ZONE *lpMsg)
{
	LPOBJ lpObj = &gObj[aIndex];
	LabyrinthInfo * lpLabInfo = GetLabInfo(aIndex);

	if (lpLabInfo->m_bPlaying == false)
	{
		g_Log.Add("[LABYRINTH][ERROR] %s, Not playing user. [%s][%s](%d)", __FUNCTION__, lpObj->AccountID, lpObj->Name, lpObj->MapNumber);
		return;
	}

	if (lpObj->RegenOk > 0)
	{
		return;
	}

	_LAB_ZONE * lpZone = this->GetLabyrinthZone(lpLabInfo->m_nConfigNum, lpLabInfo->m_nCurrentZone);

	if (lpZone == NULL)
	{
		return;
	}

	BYTE btGate = lpMsg->btGatePosition;

	if (btGate >= MAX_LAB_GATE)
	{
		g_Log.Add("[LABYRINTH][ERROR] %s, invalid gate position. [%s][%s](%d), (%d)", __FUNCTION__, lpObj->AccountID, lpObj->Name, lpObj->MapNumber, btGate);
		return;
	}

	bool bOpen = lpZone->btGate[btGate] == LAB_GATE_OPENED;

	if (lpZone->btGate[btGate] == LAB_GATE_OPTIONED)
	{
		bOpen = lpLabInfo->CheckMissionClear(lpZone->nZoneType, lpLabInfo->m_nCurrentZone);
	}

	if (bOpen == false)
	{
		return;
	}

	_LAB_ZONE_CONFIGURATION & Config = this->m_vecZoneConfig[lpLabInfo->m_nConfigNum];
	int nRow = lpLabInfo->m_nCurrentZone / Config.nCol;
	int nCol = lpLabInfo->m_nCurrentZone % Config.nCol;

	switch (btGate)
	{
		case LAB_POS_UP: nRow--; break;
		case LAB_POS_DOWN: nRow++; break;
		case LAB_POS_LEFT: nCol--; break;
		case LAB_POS_RIGHT: nCol++; break;
	}

	if (nRow < 0 || nRow >= Config.nRow || nCol < 0 || nCol >= Config.nCol)
	{
		g_Log.Add("[LABYRINTH][ERROR] %s, over the Zone boundary pos [%s][%s](%d), (%d)(%d)", __FUNCTION__, lpObj->AccountID, lpObj->Name, lpObj->MapNumber, lpLabInfo->m_nCurrentZone, btGate);
		return;
	}

	int nMoveZone = nCol + nRow * Config.nCol;
	_LAB_ZONE * lpMoveZone = this->GetLabyrinthZone(lpLabInfo->m_nConfigNum, nMoveZone);

	if (lpMoveZone == NULL || lpMoveZone->nZoneType == LAB_ZONE_TYPE_NONE)
	{
		g_Log.Add("[LABYRINTH][ERROR] %s, It's Unregistered zone.[%s][%s](%d), (%d)", __FUNCTION__, lpObj->AccountID, lpObj->Name, lpObj->MapNumber, nMoveZone);
		return;
	}

	this->MoveLabyrinthZone(aIndex, lpLabInfo->m_nConfigNum, nMoveZone);
	this->SendCurrentZoneMissionInfo(aIndex, nMoveZone);
	this->SendZonePath(aIndex);
}

// dump 140446190: with all the main missions done the user goes back to the gate 533
// S22 IGC.GameServer_R_dump.exe sub_140446190: a connected user (1404430B0) whose labyrinth main mission is cleared goes to the gate 533;
// the dump has no m_bPlaying test
void Labyrinth::CGReqLeaveLabyrinth(int aIndex)
{
	if (gObjIsConnected(aIndex) == FALSE || gObj[aIndex].Type != OBJ_USER)
	{
		return;
	}

	LabyrinthInfo * lpLabInfo = GetLabInfo(aIndex);

	if (lpLabInfo == NULL)
	{
		return;
	}

	if (lpLabInfo->CheckClearMainMission() == false)
	{
		g_Log.Add("[LABYRINTH][ERROR] %s, Not complete all main mission. [%s][%s](%d)", __FUNCTION__, gObj[aIndex].AccountID, gObj[aIndex].Name, gObj[aIndex].MapNumber);
		return;
	}

	gObjMoveGate(aIndex, LABYRINTH_GATE);
}

void Labyrinth::CGReqGetLabyrinthLeagueInfo(int aIndex)	// dump 1404454D0
{
	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Level + lpObj->m_PlayerData->MasterLevel < 400 || lpObj->m_PlayerData->ChangeUP < 2)
	{
		this->SendRequestEnterResult(aIndex, 0, LAB_ENTER_LEVEL);
		return;
	}

	if (this->IsPlayLimitTime() == true)
	{
		this->SendRequestEnterResult(aIndex, 0, LAB_ENTER_TIME_LIMIT);
		return;
	}

	if (GetLabInfo(aIndex)->m_bDBInfoLoad == false)
	{
		this->SendRequestEnterResult(aIndex, 0, LAB_ENTER_DB_NOT_LOADED);
		return;
	}

	if (lpObj->m_PlayerData->m_bPStoreOpen == true)
	{
		return;
	}

	this->GDReqLabyrinthUserLeagueInfo(aIndex);
}

// dump 140449600: C2 77:04, visited zones with their gates (the done mission zones open their mission gates)
void Labyrinth::SendZonePath(int aIndex)
{
	LabyrinthInfo * lpLabInfo = GetLabInfo(aIndex);

	if (lpLabInfo->m_vecZonePath.empty())
	{
		return;
	}

	BYTE btBuf[sizeof(PMSG_LABYRINTH_ZONE_PATH_HEAD) + MAX_LAB_ZONE * sizeof(PMSG_LABYRINTH_ZONE_PATH)];
	PMSG_LABYRINTH_ZONE_PATH_HEAD * lpHead = (PMSG_LABYRINTH_ZONE_PATH_HEAD *)btBuf;
	int iOfs = sizeof(PMSG_LABYRINTH_ZONE_PATH_HEAD);
	int iCount = 0;

	for (size_t i = 0; i < lpLabInfo->m_vecZonePath.size() && iCount < MAX_LAB_ZONE; i++)
	{
		int nZone = lpLabInfo->m_vecZonePath[i];
		_LAB_ZONE * lpZone = this->GetLabyrinthZone(lpLabInfo->m_nConfigNum, nZone);

		if (lpZone == NULL)
		{
			continue;
		}

		BYTE btGate[MAX_LAB_GATE];
		bool bOpenMission = false;

		if (lpZone->nZoneType == LAB_ZONE_TYPE_MAIN_MISSION)
		{
			memset(btGate, 0, sizeof(btGate));

			if (lpLabInfo->CheckClearMainMission() == true)
			{
				memcpy(btGate, lpZone->btGate, MAX_LAB_GATE);
				bOpenMission = true;
			}
		}
		else
		{
			memcpy(btGate, lpZone->btGate, MAX_LAB_GATE);
			bOpenMission = lpZone->nZoneType == LAB_ZONE_TYPE_TRAP && lpLabInfo->CheckClearSubMission(nZone) == true;
		}

		if (bOpenMission == true)
		{
			for (int n = 0; n < MAX_LAB_GATE; n++)
			{
				if (btGate[n] == LAB_GATE_OPTIONED)
				{
					btGate[n] = LAB_GATE_OPENED;
				}
			}
		}

		PMSG_LABYRINTH_ZONE_PATH * lpPath = (PMSG_LABYRINTH_ZONE_PATH *)&btBuf[iOfs];
		lpPath->btZoneNumber = nZone;
		lpPath->btZoneType = lpZone->nZoneType;
		memcpy(lpPath->btGate, btGate, MAX_LAB_GATE);
		iOfs += sizeof(PMSG_LABYRINTH_ZONE_PATH);
		iCount++;
	}

	lpHead->h.set(btBuf, 0x77, 0x04, iOfs);
	lpHead->btCount = iCount;

	IOCP.DataSend(aIndex, btBuf, iOfs);
}

// dump 140448A90: C1 77:06 main missions (the first one not done starts), 77:14 again when all are done
void Labyrinth::SendMainMissionInfo(int aIndex)
{
	LabyrinthInfo * lpLabInfo = GetLabInfo(aIndex);
	std::vector<_LAB_MISSION> & vecMain = lpLabInfo->m_vecMainMission;
	bool bAllNone = true;
	bool bAllDone = true;

	for (size_t i = 0; i < vecMain.size(); i++)
	{
		if (vecMain[i].nMissionState != LAB_MISSION_STATE_NONE) bAllNone = false;
		if (vecMain[i].nMissionState != LAB_MISSION_SUCCESS) bAllDone = false;
	}

	if (vecMain.empty() == false)
	{
		if (bAllNone == true)
		{
			vecMain[0].nMissionState = LAB_MISSION_ING;
		}
		else if (bAllDone == false)
		{
			for (size_t i = 0; i < vecMain.size(); i++)
			{
				if (vecMain[i].nMissionState != LAB_MISSION_SUCCESS)
				{
					vecMain[i].nMissionState = LAB_MISSION_ING;
					break;
				}
			}
		}
	}

	BYTE btBuf[sizeof(PMSG_LABYRINTH_MAIN_MISSION_HEAD) + MAX_LAB_MAIN_MISSION * sizeof(PMSG_LABYRINTH_MAIN_MISSION)];
	PMSG_LABYRINTH_MAIN_MISSION_HEAD * lpHead = (PMSG_LABYRINTH_MAIN_MISSION_HEAD *)btBuf;
	int iOfs = sizeof(PMSG_LABYRINTH_MAIN_MISSION_HEAD);
	int iCount = 0;

	for (size_t i = 0; i < vecMain.size() && iCount < MAX_LAB_MAIN_MISSION; i++)
	{
		PMSG_LABYRINTH_MAIN_MISSION * lpMission = (PMSG_LABYRINTH_MAIN_MISSION *)&btBuf[iOfs];
		lpMission->btOrder = vecMain[i].nMainMissionOrdering;
		lpMission->btState = vecMain[i].nMissionState;
		lpMission->btType = vecMain[i].nMissionType;
		lpMission->btReserved = 0;
		lpMission->dwScoreValue = vecMain[i].nScoreValue;
		lpMission->dwMissionValue = vecMain[i].nMissionValue;
		iOfs += sizeof(PMSG_LABYRINTH_MAIN_MISSION);
		iCount++;
	}

	PHeadSubSetB(btBuf, 0x77, 0x06, iOfs);
	lpHead->btCount = iCount;

	IOCP.DataSend(aIndex, btBuf, iOfs);

	if (lpLabInfo->CheckClearMainMission() == true && vecMain.empty() == false && vecMain[0].nRewardState != LAB_REWARD_STATE_COMPLETE_REWARD)
	{
		PMSG_LABYRINTH_CLEAR pMsg;

		memset(&pMsg, 0, sizeof(pMsg));
		PHeadSubSetB((LPBYTE)&pMsg, 0x77, 0x14, sizeof(pMsg));
		pMsg.wFloor = lpLabInfo->m_nDimensionLevel;
		pMsg.nEntireExp = lpLabInfo->m_nEntireExp;
		pMsg.nEntireKillMonCnt = lpLabInfo->m_nEntireKillMonCnt;

		IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
	}
}

// dump 140449A00
void Labyrinth::SendCurrentZoneMissionInfo(int aIndex, int nZoneNumber)
{
	LabyrinthInfo * lpLabInfo = GetLabInfo(aIndex);
	_LAB_ZONE * lpZone = this->GetLabyrinthZone(lpLabInfo->m_nConfigNum, nZoneNumber);

	if (lpZone == NULL)
	{
		return;
	}

	if (lpZone->nZoneType == LAB_ZONE_TYPE_MAIN_MISSION)
	{
		this->SendMainMissionInfo(aIndex);
		return;
	}

	if (lpZone->nZoneType != LAB_ZONE_TYPE_TRAP)
	{
		return;
	}

	_LAB_MISSION * lpMission = lpLabInfo->GetSubMission(nZoneNumber);

	if (lpMission == NULL)
	{
		g_Log.Add("[LABYRINTH][ERROR] %s, Failed get lab mission info. [%s][%s](%d), (%d)(%d)", __FUNCTION__, gObj[aIndex].AccountID, gObj[aIndex].Name, gObj[aIndex].MapNumber, lpLabInfo->m_nConfigNum, nZoneNumber);
		return;
	}

	if (lpMission->nMissionState == LAB_MISSION_STATE_NONE)
	{
		lpMission->nMissionState = LAB_MISSION_ING;
	}

	PMSG_LABYRINTH_MISSION_INFO pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0x77, 0x03, sizeof(pMsg));
	pMsg.btData[0] = lpMission->nMissionState;
	pMsg.btData[1] = lpMission->nMissionType;
	pMsg.dwScoreValue = lpMission->nScoreValue;
	pMsg.dwMissionValue = lpMission->nMissionValue;

	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));

	if (lpMission->nMissionType == LAB_MISSION_TIME_LIMIT && lpMission->nMissionState != LAB_MISSION_SUCCESS)
	{
		PMSG_LABYRINTH_TIME_LIMIT pTime;

		PHeadSubSetB((LPBYTE)&pTime, 0x77, 0x17, sizeof(pTime));
		pTime.dwTime = 60000;

		IOCP.DataSend(aIndex, (LPBYTE)&pTime, sizeof(pTime));
		lpMission->dwStartTick = GetTickCount64();
	}
}

void Labyrinth::SendDimensionLevel(int aIndex)	// dump 140448180: C1 77:15
{
	PMSG_LABYRINTH_DIMENSION_LEVEL pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0x77, 0x15, sizeof(pMsg));
	pMsg.btFloor = GetLabInfo(aIndex)->m_nDimensionLevel;

	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

void Labyrinth::SendVisitedFloor(int aIndex)	// dump 140448230: C1 77:21 floors cleared in the league
{
	LabyrinthInfo * lpLabInfo = GetLabInfo(aIndex);
	BYTE btBuf[sizeof(PMSG_LABYRINTH_VISITED_FLOOR_HEAD) + MAX_LAB_FLOOR_FLAG];
	BYTE * lpFloor = &btBuf[sizeof(PMSG_LABYRINTH_VISITED_FLOOR_HEAD)];
	int iCount = 0;

	for (int i = 0; i < MAX_LAB_FLOOR_FLAG; i++)
	{
		if (lpLabInfo->m_btFloorFlag[i] == 1)
		{
			lpFloor[iCount++] = i;
		}
	}

	if (iCount == 0)
	{
		return;
	}

	int iSize = sizeof(PMSG_LABYRINTH_VISITED_FLOOR_HEAD) + iCount;

	PHeadSubSetB(btBuf, 0x77, 0x21, iSize);
	IOCP.DataSend(aIndex, btBuf, iSize);
}

void Labyrinth::SendGoblinKill(int aIndex)	// dump 140448200: C1 77:19
{
	PMSG_LABYRINTH_GOBLIN_KILL pMsg;

	PHeadSubSetB((LPBYTE)&pMsg, 0x77, 0x19, sizeof(pMsg));
	pMsg.btResult = 1;
	pMsg.btValue = 0xFF;

	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// ------------------------------------------------------------------ missions

// dump 140449CA0 (type: 1 kill, 2 time check, 3 damage, 4 helper second, 5 / 6 potion used, 7 EXP)
void Labyrinth::CheckPlayMission(int aIndex, int nObtainValue, int nMissionType)
{
	if (CheckLabUser(aIndex, "LabyrinthInfo::CheckPlayMission", 2589) == false || this->IsLabyrinthMap(gObj[aIndex].MapNumber) == false)	// dump 140449CD5
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	LabyrinthInfo * lpLabInfo = GetLabInfo(aIndex);

	if (lpLabInfo->m_bPlaying == false)
	{
		return;
	}

	_LAB_ZONE * lpZone = this->GetLabyrinthZone(lpLabInfo->m_nConfigNum, lpLabInfo->m_nCurrentZone);

	if (lpZone == NULL)
	{
		return;
	}

	_LAB_MISSION * lpMission = lpLabInfo->GetProgressQuestMission(lpLabInfo->m_nCurrentZone, lpZone->nZoneType);

	if (lpMission == NULL)
	{
		return;
	}

	bool bFail = false;
	bool bChanged = false;

	if (lpMission->nMissionType == nMissionType)
	{
		switch (nMissionType)
		{
			case LAB_MISSION_MONSTER_KILL:
			case LAB_MISSION_DAMAGE:
			case LAB_MISSION_HELPER_TIME:
			case LAB_MISSION_EXP:
				lpMission->nScoreValue += nObtainValue;
				bChanged = true;
				break;

			case LAB_MISSION_TIME_LIMIT:
				if (lpMission->nMissionState != LAB_MISSION_SUCCESS && lpMission->dwStartTick != 0 && GetTickCount64() - lpMission->dwStartTick >= 60000)
				{
					lpMission->nScoreValue = 0;
					bFail = true;
					g_Log.Add("[LABYRINTH] [%s][%s](%d) Mission Fail. (Time over) [Zone:%d] [MissionType:%d]", lpObj->AccountID, lpObj->Name, lpObj->MapNumber, lpLabInfo->m_nCurrentZone, lpMission->nMissionType);
				}
				break;

			case LAB_MISSION_NOT_USE_HEALTH_POTION:
			case LAB_MISSION_NOT_USE_MANA_POTION:
				if (lpMission->nMissionState != LAB_MISSION_SUCCESS)
				{
					lpMission->nScoreValue = 0;
					bFail = true;
					g_Log.Add("[LABYRINTH] [%s][%s](%d) Mission Fail. (Using healthy / mana potion) [Zone:%d] [MissionType:%d]", lpObj->AccountID, lpObj->Name, lpObj->MapNumber, lpLabInfo->m_nCurrentZone, lpMission->nMissionType);
				}
				break;
		}
	}
	else if ((lpMission->nMissionType == LAB_MISSION_TIME_LIMIT || lpMission->nMissionType == LAB_MISSION_NOT_USE_HEALTH_POTION ||
		lpMission->nMissionType == LAB_MISSION_NOT_USE_MANA_POTION) && nMissionType == LAB_MISSION_MONSTER_KILL)
	{
		lpMission->nScoreValue += nObtainValue;	// these missions count kills too
		bChanged = true;
	}

	if (bChanged == true)
	{
		if (lpMission->nScoreValue >= lpMission->nMissionValue)
		{
			lpMission->nScoreValue = lpMission->nMissionValue;
			lpMission->nMissionState = LAB_MISSION_SUCCESS;
		}
	}

	if (bChanged == false && bFail == false)
	{
		return;
	}

	if (lpZone->nZoneType == LAB_ZONE_TYPE_TRAP)
	{
		PMSG_LABYRINTH_MISSION_INFO pMsg;

		memset(&pMsg, 0, sizeof(pMsg));
		PHeadSubSetB((LPBYTE)&pMsg, 0x77, 0x03, sizeof(pMsg));
		pMsg.btData[0] = lpMission->nMissionState;
		pMsg.btData[1] = lpMission->nMissionType;
		pMsg.dwScoreValue = lpMission->nScoreValue;
		pMsg.dwMissionValue = lpMission->nMissionValue;

		IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
	}
	else if (lpZone->nZoneType == LAB_ZONE_TYPE_MAIN_MISSION)
	{
		int nOrder = lpMission->nMainMissionOrdering;

		if (lpMission->nMissionState == LAB_MISSION_SUCCESS)
		{
			lpLabInfo->SelectRewardInfo(aIndex, nOrder);
		}

		PMSG_LABYRINTH_MISSION_INFO pMsg;

		memset(&pMsg, 0, sizeof(pMsg));
		PHeadSubSetB((LPBYTE)&pMsg, 0x77, 0x07, sizeof(pMsg));
		pMsg.btData[0] = nOrder;
		pMsg.btData[1] = lpMission->nMissionState;
		pMsg.btData[2] = lpMission->nMissionType;
		pMsg.dwScoreValue = lpMission->nScoreValue;
		pMsg.dwMissionValue = lpMission->nMissionValue;

		IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));

		if (lpLabInfo->CheckClearMainMission() == true)
		{
			this->ClearLabyrinth(aIndex);
		}
	}

	if (bFail == true)	// back to the entrance (77:16)
	{
		int nEntranceZone = -1;

		if (this->FindEntranceZone(lpLabInfo->m_nConfigNum, nEntranceZone) == LAB_ERROR_NONE)
		{
			this->MoveLabyrinthZone(aIndex, lpLabInfo->m_nConfigNum, nEntranceZone);
			this->SendCurrentZoneMissionInfo(aIndex, nEntranceZone);
			this->SendZonePath(aIndex);

			PMSG_LABYRINTH_MISSION_FAIL pFail;

			PHeadSubSetB((LPBYTE)&pFail, 0x77, 0x16, sizeof(pFail));
			IOCP.DataSend(aIndex, (LPBYTE)&pFail, sizeof(pFail));
		}
	}
}

// dump 140449CA0 (all main missions done): floor points, goblin / first play / fast finish points, box to the Gremory Case;
// /labtestclear (dump 140447DB0) gives no floor point, keeps the floor flag and counts no anniversary progress
void Labyrinth::ClearLabyrinth(int aIndex, bool bGMCheat)
{
	LPOBJ lpObj = &gObj[aIndex];
	LabyrinthInfo * lpLabInfo = GetLabInfo(aIndex);
	int nFloor = lpLabInfo->m_nDimensionLevel;
	PMSG_LABYRINTH_CLEAR pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0x77, 0x14, sizeof(pMsg));
	pMsg.wFloor = nFloor;
	pMsg.nEntireExp = lpLabInfo->m_nEntireExp;
	pMsg.nEntireKillMonCnt = lpLabInfo->m_nEntireKillMonCnt;
	pMsg.wRewardItem = lpLabInfo->m_vecMainMission.empty() ? 0 : lpLabInfo->m_vecMainMission[0].nRewardItemType;

	if (bGMCheat == false && nFloor >= 0 && nFloor <= MAX_LAB_FLOOR)
	{
		if (lpLabInfo->m_btFloorFlag[nFloor] != 0)
		{
			pMsg.wFloorPoint = this->m_nFloorRepeatPoint[nFloor];
		}
		else
		{
			lpLabInfo->m_btFloorFlag[nFloor] = 1;
			pMsg.wFloorPoint = this->m_nFloorFirstPoint[nFloor];
		}
	}

	DWORD dwSeconds = (DWORD)((GetTickCount64() - lpLabInfo->m_dwEnterTick) / 1000);

	if (this->m_nFastFinishMaxTime > 0 && (int)dwSeconds < this->m_nFastFinishMaxTime)
	{
		pMsg.dwClearSeconds = dwSeconds;
		pMsg.wFastFinishPoint = this->m_nFastFinishPoint - this->m_nFastFinishPoint * (int)(100 * dwSeconds / this->m_nFastFinishMaxTime) / 100;
	}

	if (lpLabInfo->m_nTodayClear == 0)
	{
		pMsg.wFirstPlayPoint = this->m_nFirstPlayPoint;
		pMsg.wFastFinishPoint = 0;
		pMsg.dwClearSeconds = 0;
	}

	if (lpLabInfo->m_bGoblinKilled == true)
	{
		pMsg.wGoblinPoint = this->m_nKillGoblinPoint;
		pMsg.wFirstPlayPoint = 0;
		pMsg.wFastFinishPoint = 0;
		pMsg.dwClearSeconds = 0;
	}

	g_Log.Add(bGMCheat ? "[LABYRINTH][GM_CHEAT] [%s][%s](%d) Clear Dimension Level(%d). [%d] (Exp: %I64d)(Kill: %I64d)" :
		"[LABYRINTH] [%s][%s](%d) Clear Labyrinth Dimension Level(%d). [%d] (Exp: %I64d)(Kill: %I64d)", lpObj->AccountID, lpObj->Name, lpObj->MapNumber,
		nFloor, lpLabInfo->m_nCurrentZone, lpLabInfo->m_nEntireExp, lpLabInfo->m_nEntireKillMonCnt);

	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));

	lpLabInfo->m_nTodayClear = 1;
	lpLabInfo->m_nClearPoint = pMsg.wFloorPoint + pMsg.wFastFinishPoint + pMsg.wFirstPlayPoint + pMsg.wGoblinPoint;
	lpLabInfo->GiveRewardItem(aIndex);

	this->GDReqLeagueLogSave(aIndex, nFloor, lpLabInfo->m_nClearPoint);
	this->GDReqLeagueSavePoint(aIndex, lpLabInfo->m_nClearPoint);

	if (bGMCheat == false)
	{
		g_AnniversaryEvent.AddProgress(aIndex, -1, ANNIVERSARY_OBJ_LABYRINTH, -1);
	}
}

// dump 140447DB0, Commands.ini /labtestclear 529: the mission of the current zone done
void Labyrinth::CheatClearMission(int aIndex)
{
	if (IsInstanceSystemServer() == FALSE || this->IsLabyrinthMap(gObj[aIndex].MapNumber) == false)
	{
		return;
	}

	LabyrinthInfo * lpLabInfo = GetLabInfo(aIndex);

	if (lpLabInfo->m_bPlaying == false)
	{
		return;
	}

	_LAB_ZONE * lpZone = this->GetLabyrinthZone(lpLabInfo->m_nConfigNum, lpLabInfo->m_nCurrentZone);

	if (lpZone == NULL)
	{
		GSProtocol.GCServerMsgStringSend("error - wrong lab zone", aIndex, 1);
		return;
	}

	_LAB_MISSION * lpMission = lpLabInfo->GetProgressQuestMission(lpLabInfo->m_nCurrentZone, lpZone->nZoneType);

	if (lpMission == NULL)
	{
		GSProtocol.GCServerMsgStringSend("error - no mission", aIndex, 1);
		return;
	}

	lpMission->nScoreValue = lpMission->nMissionValue;
	lpMission->nMissionState = LAB_MISSION_SUCCESS;

	this->SendCurrentZoneMissionInfo(aIndex, lpLabInfo->m_nCurrentZone);

	if (lpZone->nZoneType != LAB_ZONE_TYPE_MAIN_MISSION)
	{
		return;
	}

	if (lpMission->nMissionState == LAB_MISSION_SUCCESS)
	{
		lpLabInfo->SelectRewardInfo(aIndex, lpMission->nMainMissionOrdering);
	}

	PMSG_LABYRINTH_MISSION_INFO pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0x77, 0x07, sizeof(pMsg));
	pMsg.btData[0] = lpMission->nMainMissionOrdering;
	pMsg.btData[1] = lpMission->nMissionState;
	pMsg.btData[2] = lpMission->nMissionType;
	pMsg.dwScoreValue = lpMission->nScoreValue;
	pMsg.dwMissionValue = lpMission->nMissionValue;

	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));

	if (lpLabInfo->CheckClearMainMission() == true)
	{
		this->ClearLabyrinth(aIndex, true);
	}
}

void Labyrinth::MonsterDie(LPOBJ lpMonsterObj, LPOBJ lpObj)	// dump gObjLifeCheck
{
	if (lpObj->Type != OBJ_USER || this->IsLabyrinthMap(lpObj->MapNumber) == false)
	{
		return;
	}

	LabyrinthInfo * lpLabInfo = GetLabInfo(lpObj->m_Index);

	this->CheckPlayMission(lpObj->m_Index, 1, LAB_MISSION_MONSTER_KILL);
	lpLabInfo->m_nEntireKillMonCnt++;

	if (lpMonsterObj->Class == this->m_nGoblinType)	// dump 140671DC6 (the goblin flag is set by the hit, 140670D62)
	{
		this->SendGoblinKill(lpObj->m_Index);
	}
}

// dump 14066FAE5 / 14066FB92: a level up sends no exp packet, the labyrinth gets the exp up to the next level
void Labyrinth::LevelUpExp(LPOBJ lpObj, UINT64 ui64Exp)
{
	if (lpObj->Type != OBJ_USER)
	{
		return;
	}

	UINT64 ui64Current, ui64Next;

	if (g_MasterLevelSkillTreeSystem.IsMasterLevelUser(lpObj))
	{
		ui64Current = lpObj->m_PlayerData->MasterExperience;
		ui64Next = lpObj->m_PlayerData->MasterNextExp;
	}
	else
	{
		ui64Current = lpObj->m_PlayerData->Experience;
		ui64Next = lpObj->m_PlayerData->NextExp;
	}

	if (ui64Next > ui64Current + ui64Exp)
	{
		return;
	}

	this->AddExp(lpObj->m_Index, (INT64)(ui64Next - ui64Current));
}

void Labyrinth::AddExp(int aIndex, INT64 i64Exp)	// dump 1405F43B3 / 14066FAE5
{
	if (i64Exp <= 0 || this->IsLabyrinthMap(gObj[aIndex].MapNumber) == false)
	{
		return;
	}

	GetLabInfo(aIndex)->m_nEntireExp += i64Exp;
	this->CheckPlayMission(aIndex, (int)i64Exp, LAB_MISSION_EXP);
}

// ------------------------------------------------------------------ ExDataServer

void Labyrinth::GDReqLabyrinthInfo(int aIndex)	// dump 140446310: C2 77:00
{
	if (CheckLabUser(aIndex, "Labyrinth::GDReqLabyrinthInfo", 1028) == false)	// dump 140446328 / 140446353
	{
		g_Log.Add("[LABYRINTH][ERROR] GDReqLabyrinthInfo, Not User.(%d)", aIndex);
		return;
	}

	PMSG_GD_LABYRINTH_USER pMsg;

	FillLabUser(pMsg, aIndex, 0x00, sizeof(pMsg));
	wsExDbCli.DataSend((char *)&pMsg, sizeof(pMsg));
}

void Labyrinth::GDReqLabyrinthUserLeagueInfo(int aIndex)	// dump 140446680: C2 77:01
{
	if (CheckLabUser(aIndex, "Labyrinth::GDReqLabyrinthUserLeagueInfo", 1092) == false)	// dump 140446698
	{
		g_Log.Add("[LABYRINTH][ERROR] GDReqLabyrinthUserLeagueInfo, Not User.(%d)", aIndex);
		return;
	}

	PMSG_GD_LABYRINTH_LEAGUE_INFO pMsg;

	FillLabUser(pMsg.User, aIndex, 0x01, sizeof(pMsg));
	pMsg.btClass = (BYTE)gObj[aIndex].Class;
	memset(pMsg.btReserved, 0, sizeof(pMsg.btReserved));
	wsExDbCli.DataSend((char *)&pMsg, sizeof(pMsg));
}

void Labyrinth::GDReqLeagueLogSave(int aIndex, int nFloor, int nPoint)	// dump 1404469F0: C2 77:02
{
	PMSG_GD_LABYRINTH_LEAGUE_LOG pMsg;

	FillLabUser(pMsg.User, aIndex, 0x02, sizeof(pMsg));
	pMsg.nFloor = nFloor;
	pMsg.nPoint = nPoint;
	wsExDbCli.DataSend((char *)&pMsg, sizeof(pMsg));
}

void Labyrinth::GDReqLeagueSavePoint(int aIndex, int nPoint)	// dump 140446AB0: C2 77:03
{
	PMSG_GD_LABYRINTH_LEAGUE_POINT pMsg;

	FillLabUser(pMsg.User, aIndex, 0x03, sizeof(pMsg));
	pMsg.nPoint = nPoint;
	memcpy(pMsg.btVisitedFloor, GetLabInfo(aIndex)->m_btFloorFlag, MAX_LAB_FLOOR_FLAG);
	memset(pMsg.btReserved, 0, sizeof(pMsg.btReserved));
	pMsg.tTime = time(NULL);
	wsExDbCli.DataSend((char *)&pMsg, sizeof(pMsg));
}

// dump 140446BA0: C2 77:04, the ExDataServer answers 77:05 per winner. Sent by TimerProcQueue (MuTimer.cpp): once at the start
// (timer 1009) and 10 ticks of timer 1011 after the day change of a league start / reward day; the time limit missions of the
// players run in gObjSecondProc
void Labyrinth::GDReqLeagueReward()
{
	PMSG_GD_LABYRINTH_LEAGUE_REWARD pMsg;
	time_t tNow = time(NULL);

	memset(&pMsg, 0, sizeof(pMsg));
	pMsg.h.set((LPBYTE)&pMsg, 0x77, 0x04, sizeof(pMsg));
	pMsg.nMonth = localtime(&tNow)->tm_mon + 1;
	pMsg.bRewardDay = this->GetScheduleType() == 2;
	wsExDbCli.DataSend((char *)&pMsg, sizeof(pMsg));
}

void Labyrinth::DGLabyrinthProtocol(BYTE *aRecv)
{
	switch (aRecv[4])
	{
		case 0x00:
			this->DGAnsLabyrinthInfo((PMSG_DG_LABYRINTH_INFO *)aRecv);
			break;
		case 0x01:
			this->DGAnsLabyrinthUserLeagueInfo((PMSG_DG_LABYRINTH_LEAGUE_INFO *)aRecv);
			break;
		case 0x05:
			this->DGAnsLeagueWinner((PMSG_DG_LABYRINTH_LEAGUE_WINNER *)aRecv);
			break;
	}
}

void Labyrinth::DGAnsLabyrinthInfo(PMSG_DG_LABYRINTH_INFO *lpMsg)	// dump 140446410
{
	if (CheckLabUser(lpMsg->nUserIndex, "Labyrinth::DGAnsLabyrinthInfo", 1052) == false)	// dump 140446419 / 140446439: the GDReq text
	{
		g_Log.Add("[LABYRINTH][ERROR] GDReqLabyrinthInfo, Not User.(%d)", lpMsg->nUserIndex);
		return;
	}

	LabyrinthInfo * lpLabInfo = GetLabInfo(lpMsg->nUserIndex);

	lpLabInfo->Init();

	if (lpMsg->btResult == 0)
	{
		lpLabInfo->m_nLeaguePoint = lpMsg->nPoint;
		lpLabInfo->m_nTodayClear = lpMsg->nTodayClear;
		memcpy(lpLabInfo->m_btFloorFlag, lpMsg->btVisitedFloor, MAX_LAB_FLOOR_FLAG);
		lpLabInfo->m_bDBInfoLoad = true;
	}
	else
	{
		lpLabInfo->m_nLeaguePoint = 0;
		lpLabInfo->m_nTodayClear = 0;
		memset(lpLabInfo->m_btFloorFlag, 0, MAX_LAB_FLOOR_FLAG);
		lpLabInfo->m_bDBInfoLoad = lpMsg->btResult == 1;	// 1 = no data yet

		if (lpMsg->btResult == 2)
		{
			g_Log.Add("[LABYRINTH][ERROR] DGAnsLabyrinthInfo, DB data is abnormal. [%s][%s]", gObj[lpMsg->nUserIndex].AccountID, gObj[lpMsg->nUserIndex].Name);
		}
	}
}

// dump 140446780: C1 77:18 league group, 5 best players, then 77:21 the visited floors
void Labyrinth::DGAnsLabyrinthUserLeagueInfo(PMSG_DG_LABYRINTH_LEAGUE_INFO *lpMsg)
{
	int aIndex = lpMsg->nUserIndex;

	if (CheckLabUser(aIndex, "Labyrinth::DGAnsLabyrinthUserLeagueInfo", 1116) == false)	// dump 1404467B4 / 1404467D6
	{
		g_Log.Add("[LABYRINTH][ERROR] DGAnsLabyrinthUserLeagueInfo, Not User.(%d)", aIndex);
		return;
	}

	this->SendVisitedFloor(aIndex);

	PMSG_LABYRINTH_LEAGUE_INFO pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0x77, 0x18, sizeof(pMsg));
	pMsg.dwGroupNum = lpMsg->nGroupNum;
	pMsg.wGroupLevel = lpMsg->nGroupLevel;
	pMsg.wWeek = this->GetScheduleWeek();
	pMsg.dwTopLevelGroup = lpMsg->nTopLevelGroup;
	pMsg.nLeftSeconds = this->GetLeftLeagueSeconds();

	for (int i = 0; i < MAX_LAB_LEAGUE_RANK; i++)
	{
		memcpy(pMsg.Rank[i].szName, lpMsg->Rank[i].szName, MAX_ACCOUNT_LEN);
		pMsg.Rank[i].nPoint = lpMsg->Rank[i].nPoint;
		pMsg.Rank[i].wReserved = lpMsg->Rank[i].wReserved;
		pMsg.Rank[i].btClass = lpMsg->Rank[i].btClass;
	}

	pMsg.dwValue = g_iLabyrinthMonsterElement;	// dump 14044688B

	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// dump 140446C40: league winners get LeagueWinner items of their league level in the Gremory Case (storage 2, source 18,
// durability 1, time of GremoryCase.xml type 18); a winner that is not connected (bOffline 1) gets them by account / name
// (sub_1404382B0)
void Labyrinth::DGAnsLeagueWinner(PMSG_DG_LABYRINTH_LEAGUE_WINNER *lpMsg)
{
	if (lpMsg->nLevel < 0 || lpMsg->nLevel > 3 || this->m_nLeagueWinnerItemCount[lpMsg->nLevel] <= 0)
	{
		return;
	}

	char szAccountID[MAX_ACCOUNT_LEN + 1];
	char szName[MAX_ACCOUNT_LEN + 1];

	memcpy(szAccountID, lpMsg->szAccountID, MAX_ACCOUNT_LEN);
	szAccountID[MAX_ACCOUNT_LEN] = 0;
	memcpy(szName, lpMsg->szName, MAX_ACCOUNT_LEN);
	szName[MAX_ACCOUNT_LEN] = 0;

	_stGremoryCaseItem stItem;

	stItem.btStorageType = GC_STORAGE_CHARACTER;
	stItem.btRewardSource = GC_REWARD_LABYRINTH;
	stItem.wItemID = this->m_nLeagueWinnerItem[lpMsg->nLevel];
	stItem.btItemDurability = 1;

	if (lpMsg->bOffline == 1)
	{
		for (int i = 0; i < this->m_nLeagueWinnerItemCount[lpMsg->nLevel]; i++)
		{
			// dump 140446CCC: the days of GremoryCase.xml Use Type 18, read for each item
			g_GremoryCase.GDReqAddItemToGremoryCaseOffline(szAccountID, szName, stItem, g_GremoryCase.GetRewardExpiryTime(GC_REWARD_LABYRINTH));
		}

		g_Log.Add("[LABYRINTH] League winner [%s][%s] level %d reward given (offline)", szAccountID, szName, lpMsg->nLevel);
		return;
	}

	int aIndex = (lpMsg->bOffline == 0) ? gObjGetIndex(szName) : -1;

	if (aIndex < 0 || CheckLabUser(aIndex, NULL, 0) == false)
	{
		g_Log.Add("[LABYRINTH] League winner %s (level %d) is not online, reward not given", szName, lpMsg->nLevel);
		return;
	}

	for (int i = 0; i < this->m_nLeagueWinnerItemCount[lpMsg->nLevel]; i++)
	{
		// dump 140446D0C: the days of GremoryCase.xml Use Type 18, read for each item
		g_GremoryCase.GDReqAddItemToGremoryCase(aIndex, stItem, g_GremoryCase.GetRewardExpiryTime(GC_REWARD_LABYRINTH));
	}

	g_Log.Add("[LABYRINTH] League winner [%s] level %d reward given", szName, lpMsg->nLevel);
}
