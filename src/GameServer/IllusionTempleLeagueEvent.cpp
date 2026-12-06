//////////////////////////////////////////////////////////////////////
// IllusionTempleLeagueEvent.cpp
#include "stdafx.h"
#include "IllusionTempleLeagueEvent.h"
#include "configread.h"
#include "IniReader.h"
#include "ReadScript.h"
#include "GameMain.h"
#include "winutil.h"
#include "MapServerManager.h"
#include "DSProtocol.h"
#include "EDSProtocol.h"
#include "protocol.h"
#include "PartyClass.h"
#include "PersonalStore.h"
#include "GuildClass.h"
#include "Lang.h"

CIllusionTempleLeagueEvent g_IllusionTempleLeagueEvent;


bool CIllusionTempleLeagueEvent::m_bITL_Event_Enable;
bool CIllusionTempleLeagueEvent::m_bITL_INFO_LOAD_ALL;
bool CIllusionTempleLeagueEvent::m_bITL_EventRun;
bool CIllusionTempleLeagueEvent::m_bITL_DayFlagChange = true;
BYTE CIllusionTempleLeagueEvent::m_byITLFlagTimer;
bool CIllusionTempleLeagueEvent::m_bITL_SemiFinalEnd;
bool CIllusionTempleLeagueEvent::m_bITL_SemiFinalEnd_0;
bool CIllusionTempleLeagueEvent::m_bITL_SemiFinalEnd_1;
bool CIllusionTempleLeagueEvent::m_bITL_FinalEnd;
bool CIllusionTempleLeagueEvent::m_bSendOk_RewardRenew;
bool CIllusionTempleLeagueEvent::m_bSendGetITLRewardList;
bool CIllusionTempleLeagueEvent::m_bITL_SemiFinalEnd_Renew;
BYTE CIllusionTempleLeagueEvent::m_byITLRenewCount;
bool CIllusionTempleLeagueEvent::m_bITL_SemiFinalEnd_GetDone;
bool CIllusionTempleLeagueEvent::m_bITL_FinalEnd_Renew;
bool CIllusionTempleLeagueEvent::m_bITL_FinalEnd_GetDone;
BYTE CIllusionTempleLeagueEvent::m_byITLFinalStart;
int CIllusionTempleLeagueEvent::m_byITL_REWARDDAY;
bool CIllusionTempleLeagueEvent::m_bLoadOk_RewardList;

int CIllusionTempleLeagueEvent::m_nITLOpenTime;
int CIllusionTempleLeagueEvent::m_nITLReadyTime;
int CIllusionTempleLeagueEvent::m_nITLPlayTime;
int CIllusionTempleLeagueEvent::m_nITLEndTime;

std::list<__ITL_TIME_TABLE> CIllusionTempleLeagueEvent::m_lstALLITL_TIME;

// Local SDK initialization around S22 sub_1404C2840/sub_1404C2DB0.
// Explicit empty runtime/config data; do not depend on global zero-fill or
// replace the existing event/process owners.
CIllusionTempleLeagueEvent::CIllusionTempleLeagueEvent()
{
	this->m_bNpcLoaded = false;
	this->m_bMonsterLoaded = false;
	this->m_bScriptLoaded = false;
	this->m_iNpcCount = 0;
	this->m_nMirageIndex = -1;
	this->m_iITLMonsterCount = 0;
	this->m_iMaxGuildEnter = 6;
	this->m_iMaxPlayerEnter = 5;
	this->m_iDamageReduction = 100;
	this->m_nITL_TYPE = ITL_TYPE_NONE;
	this->m_nEnterLevelLimit = 0;
	this->m_byTournamentRankPos1 = 0;
	this->m_byTournamentRankPos2 = 0;
	this->m_byTournamentRankPos3 = 0;
	this->m_byTournamentRankPos4 = 0;
	this->m_SemiFinal = 0;
	this->m_Final = 0;
	this->m_bLoadITLGuildEntryCountDone = false;
	this->m_bGuildRankRenew = false;
	this->m_bGuildRankGetDone = false;
	memset(this->m_ITL_NPC, 0, sizeof(this->m_ITL_NPC));
	memset(this->m_ITL_Monster, 0, sizeof(this->m_ITL_Monster));
	memset(this->m_StageSetting, 0, sizeof(this->m_StageSetting));
	memset(this->m_LeagueDays, 0, sizeof(this->m_LeagueDays));
	memset(this->m_ITL_Winner_RewardList, 0, sizeof(this->m_ITL_Winner_RewardList));
	memset(this->m_GuildLeagueRank, 0, sizeof(this->m_GuildLeagueRank));
	memset(this->m_GuildTournamentRank, 0, sizeof(this->m_GuildTournamentRank));
}

CIllusionTempleLeagueEvent::~CIllusionTempleLeagueEvent()
{
}

// S22 IGC.GameServer_R_dump.exe sub_1404C2840: original stage/setup routing; local reload closes both old rooms even when disabled or no match is scheduled.
int CIllusionTempleLeagueEvent::IllusionTempleLeague_EventInit()
{
	if(CIllusionTempleLeagueEvent::m_bITL_Event_Enable == false || this->m_bNpcLoaded == false || this->m_bMonsterLoaded == false || this->m_bScriptLoaded == false)
	{
		CIllusionTempleLeagueEvent::m_bITL_EventRun = false;
		CIllusionTempleLeagueEvent::m_bITL_INFO_LOAD_ALL = false;
		for(int i = 0; i < 2; i++)
		{
			this->m_cIllusionTempleLeagueProc[i].ITL_ProcessInit(i);
		}
		return FALSE;
	}

	this->m_nITL_TYPE = this->WhatIsTodayTypeOfITL();

	if(this->m_nITL_TYPE == ITL_TYPE_LEAGUE || this->m_nITL_TYPE == ITL_TYPE_SEMIFINAL || this->m_nITL_TYPE == ITL_TYPE_FINAL)
	{
		this->SetTodaySchedule(this->m_nITL_TYPE);
	}

	for(int i = 0; i < 2; i++)
	{
		this->m_cIllusionTempleLeagueProc[i].ITL_ProcessInit(i);
	}
	CIllusionTempleLeagueEvent::m_bITL_INFO_LOAD_ALL = true;
	this->ResetPosNum();
	this->AddNpcPosNum();	  // dump 1404C28CC j_ sub_1404C34D0
	this->AddMonsterPosNum(); // dump 1404C28D4 j_ sub_1404C34E0
	return TRUE;
}
int CIllusionTempleLeagueEvent::Load_ITL_EventInfo()
{
	this->Load_ITL_Script(g_ConfigRead.GetPath("\\Events\\IllusionTemple_League\\IllusionTemple_League.xml"));
	this->Load_ITL_NPC_Position(g_ConfigRead.GetPath("\\Events\\IllusionTemple_League\\IllusionTemple_League_NPC.xml"));
	this->Load_ITL_Monster_Position(g_ConfigRead.GetPath("\\Events\\IllusionTemple_League\\IllusionTemple_League_Monster.xml"));

	return TRUE;
}

// S22 IGC.GameServer_R_dump.exe sub_1404C2970: retain capped original records; clear stale data and publish parse success only with the correct root.
void CIllusionTempleLeagueEvent::Load_ITL_NPC_Position(char* filename)
{
	this->m_bNpcLoaded = false;
	this->m_iNpcCount = 0;
	memset(this->m_ITL_NPC, 0, sizeof(this->m_ITL_NPC));
	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(filename);

	if(res.status != pugi::status_ok)
	{
		g_Log.MsgBox("[ ITL ] IllusionTemple_League_NPC.xml File Load Fail %s (%s)", filename, res.description());
		return;
	}

	int nCount = 0;

	if(file.child("IllusionTempleLeague").empty())
	{
		return;
	}

	for(pugi::xml_node npc = file.child("IllusionTempleLeague").child("NPC"); npc && nCount < 22; npc = npc.next_sibling(), nCount++)
	{
		this->m_ITL_NPC[nCount].wNpcType = npc.attribute("Index").as_int(0);
		this->m_ITL_NPC[nCount].byMapNumber = npc.attribute("MapNumber").as_int(0);
		this->m_ITL_NPC[nCount].byDistance = npc.attribute("Distance").as_int(0);
		this->m_ITL_NPC[nCount].byX = npc.attribute("StartX").as_int(0);
		this->m_ITL_NPC[nCount].byY = npc.attribute("StartY").as_int(0);
		this->m_ITL_NPC[nCount].byDir = npc.attribute("Dir").as_int(0);
	}

	this->m_iNpcCount = nCount;
	this->m_bNpcLoaded = true;
}

// S22 IGC.GameServer_R_dump.exe sub_1404C2B90: original WORD-map monster record and capped parse; one correctly declared destination pointer. First final /Zs exposed the integration identifier typo.
void CIllusionTempleLeagueEvent::Load_ITL_Monster_Position(char* filename)
{
	this->m_bMonsterLoaded = false;
	this->m_iITLMonsterCount = 0;
	memset(this->m_ITL_Monster, 0, sizeof(this->m_ITL_Monster));
	this->m_iITLMonsterCount = 0;

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(filename);

	if(res.status != pugi::status_ok)
	{
		g_Log.MsgBox("[ ITL ] IllusionTemple_League_Monster.xml File Load Fail %s (%s)", filename, res.description());
		return;
	}

	if(file.child("IllusionTempleLeague").empty())
	{
		return;
	}

	for(pugi::xml_node monster = file.child("IllusionTempleLeague").child("Monster"); monster && this->m_iITLMonsterCount < MAX_ITL_MONSTER_POSITION; monster = monster.next_sibling())
	{
		ITL_MONSTER_POSITION* lpPosition = &this->m_ITL_Monster[this->m_iITLMonsterCount++];

		lpPosition->wNpcType = monster.attribute("Index").as_int(0);
		lpPosition->wMapNumber = monster.attribute("MapNumber").as_int(0);
		lpPosition->byDistance = monster.attribute("Distance").as_int(0);
		lpPosition->byX = monster.attribute("StartX").as_int(0);
		lpPosition->byY = monster.attribute("StartY").as_int(0);
		lpPosition->byDir = monster.attribute("Dir").as_int(0);
	}

	this->m_bMonsterLoaded = true;
}

// S22 IGC.GameServer_R_dump.exe sub_1404C2DB0: original calendar/stage settings and enabled policy; a failed reload disables old runtime configuration.
void CIllusionTempleLeagueEvent::Load_ITL_Script(char* filename)
{
	this->m_bScriptLoaded = false;
	this->m_bITL_Event_Enable = false;
	this->m_bITL_EventRun = false;
	CIllusionTempleLeagueEvent::m_lstALLITL_TIME.clear();

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(filename);

	if(res.status != pugi::status_ok)
	{
		g_Log.MsgBox("[Illusion Temple League] Info file Load Fail [%s] [%s]", filename, res.description());
		return;
	}

	pugi::xml_node main = file.child("IllusionTempleLeague");
	if(main.empty())
	{
		return;
	}
	pugi::xml_node time = main.child("Time");
	pugi::xml_node rank = main.child("RankTeam");
	pugi::xml_node days = main.child("ElliminationDay");
	pugi::xml_node tournament = main.child("TournamentDay");

	CIllusionTempleLeagueEvent::m_bITL_Event_Enable = g_ConfigRead.server.GetStateFromEventTable(g_ConfigRead.server.GetServerType(), EV_TABLE_ITL) == true ? main.attribute("Enable").as_bool(false) : false;
	CIllusionTempleLeagueEvent::m_bITL_EventRun = CIllusionTempleLeagueEvent::m_bITL_Event_Enable; // dump 1404C2DB0
	this->m_nEnterLevelLimit = main.attribute("MinLevel").as_int(0);
	this->m_iMaxGuildEnter = main.attribute("MaxGuildEnter").as_int(6);
	this->m_iMaxPlayerEnter = main.attribute("MaxPlayerEnter").as_int(5);
	this->m_iDamageReduction = main.attribute("DamageReduction").as_int(100);

	CIllusionTempleLeagueEvent::m_nITLOpenTime = time.attribute("StartIn").as_int(0);
	CIllusionTempleLeagueEvent::m_nITLReadyTime = time.attribute("WaitingArea").as_int(0);
	CIllusionTempleLeagueEvent::m_nITLEndTime = time.attribute("TownSpawn").as_int(0);

	this->m_byTournamentRankPos1 = rank.attribute("One").as_int(0);
	this->m_byTournamentRankPos2 = rank.attribute("Two").as_int(0);
	this->m_byTournamentRankPos3 = rank.attribute("Three").as_int(0);
	this->m_byTournamentRankPos4 = rank.attribute("Four").as_int(0);

	const char* szDay[7] = {"One", "Two", "Three", "Four", "Five", "Six", "Seven"};

	for(int i = 0; i < 7; i++)
	{
		this->m_LeagueDays[i] = days.attribute(szDay[i]).as_int(0);
	}

	this->m_SemiFinal = tournament.attribute("SemiFinal").as_int(0);
	this->m_Final = tournament.attribute("Final").as_int(0);
	CIllusionTempleLeagueEvent::m_byITL_REWARDDAY = tournament.attribute("Reward").as_int(0);

	for(int i = 0; i < MAX_ITL_STAGE_TYPE; i++)
	{
		this->m_StageSetting[i].iPlayDuration = 15;
		this->m_StageSetting[i].bSpawnMonster = false;
		this->m_StageSetting[i].iStatueSpawnRateReductionPerPoint = 10;
	}

	for(pugi::xml_node stage = main.child("StageTypeSettings").child("Stage"); stage; stage = stage.next_sibling())
	{
		int iType = stage.attribute("Type").as_int(0);

		if(iType < 0 || iType >= MAX_ITL_STAGE_TYPE)
		{
			continue;
		}

		this->m_StageSetting[iType].iPlayDuration = stage.attribute("PlayDuration").as_int(15);
		this->m_StageSetting[iType].bSpawnMonster = stage.attribute("SpawnMonster").as_int(0) != 0;
		this->m_StageSetting[iType].iStatueSpawnRateReductionPerPoint = stage.attribute("StatueSpawnRateReductionPerPoint").as_int(10);
	}

	CIllusionTempleLeagueEvent::m_nITLPlayTime = this->m_StageSetting[1].iPlayDuration;

	for(pugi::xml_node start = main.child("EventSchedule").child("Start"); start; start = start.next_sibling())
	{
		__ITL_TIME_TABLE startTime;

		startTime.nHour = start.attribute("Hour").as_int(0);
		startTime.nMin = start.attribute("Minute").as_int(0);
		startTime.nType = start.attribute("Type").as_int(0);
		CIllusionTempleLeagueEvent::m_lstALLITL_TIME.push_back(startTime);
	}

	this->m_bScriptLoaded = true;
}

// S22 IGC.GameServer_R_dump.exe sub_1404C34F0: two original League process owners receive the same QWORD tick.
void CIllusionTempleLeagueEvent::ITL_Run()
{
	if(CIllusionTempleLeagueEvent::m_bITL_Event_Enable == false || CIllusionTempleLeagueEvent::m_bITL_EventRun == false)
	{
		return;
	}

	this->m_nITL_TYPE = this->WhatIsTodayTypeOfITL();

	if(this->m_nITL_TYPE == ITL_TYPE_NONE)
	{
		CIllusionTempleLeagueEvent::m_bITL_EventRun = false;
		return;
	}

	INT64 nCurTime = GetTickCount64();
	bool bCheckSync = false;

	if(this->m_cIllusionTempleLeagueProc[0].GetRealRemainTimeMin() == 10 &&
	   this->m_cIllusionTempleLeagueProc[0].GetAllCheckSync() == false)
	{
		bCheckSync = true;
		this->m_cIllusionTempleLeagueProc[0].SetAllCheckSync();
	}

	for(int i = 0; i < 2; i++)
	{
		if(bCheckSync == true)
		{
			this->m_cIllusionTempleLeagueProc[i].CheckSync();
		}

		this->m_cIllusionTempleLeagueProc[i].Proc_ITL(nCurTime);
	}
}
// S22 IGC.GameServer_R_dump.exe sub_1404C35B0: same existing owner dispatch, with exclusive room/slot bounds before indexing.
void CIllusionTempleLeagueEvent::SetRelicsInventoryPos(BYTE btMapNumber, int aIndex, BYTE btPos)
{
	if(!ITL_MAP_RANGE(btMapNumber))
	{
		return;
	}
	if(!ITL_MAP_RANGE(btMapNumber))
	{
		return;
	}

	this->m_cIllusionTempleLeagueProc[btMapNumber - 98].SetRelicsInventoryPos(aIndex, btPos);
}

// Existing SDK League object wrapper around S22 sub_1404C3790/1404C3BF0:
// null/map checks precede two-room selection; underlying owner validates roster.
// No separate native wrapper entry is claimed.
void CIllusionTempleLeagueEvent::SendRelicsUserInfo(OBJECTSTRUCT* lpObj)
{
	if(lpObj == NULL || !ITL_MAP_RANGE(lpObj->MapNumber))
	{
		return;
	}
	if(!ITL_MAP_RANGE(lpObj->MapNumber))
	{
		return;
	}

	this->m_cIllusionTempleLeagueProc[lpObj->MapNumber - 98].SendRelicsUserInfo(lpObj, 0);
}

// S22 IGC.GameServer_R_dump.exe sub_1404C3620: same initial owner admission and state notification; validate actor storage and exclusive temple/team bounds.
BOOL CIllusionTempleLeagueEvent::Enter_ITL(int aIndex, BYTE byTempleIndex, BYTE bySlotNum)
{
	if(CIllusionTempleLeagueEvent::m_bITL_Event_Enable == false)
	{
		return FALSE;
	}

	if(ObjectMaxRange(aIndex) == FALSE || byTempleIndex >= 2 || bySlotNum >= 2)
	{
		return FALSE;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if(lpObj->Type != OBJ_USER || lpObj->Connected != PLAYER_PLAYING || lpObj->m_PlayerData == NULL || lpObj->pInventory == NULL)
	{
		return FALSE;
	}

	if(this->m_cIllusionTempleLeagueProc[byTempleIndex].EnterUserIllusionTempleLeague(aIndex, byTempleIndex, lpObj->m_PlayerData->GuildNumber, lpObj->PartyNumber) == TRUE)
	{
		g_Log.Add("[ ITL ] ITL index:(%d) EnterUser: (%s)(%s) class:%d",
				  byTempleIndex + 1, lpObj->AccountID, lpObj->Name, lpObj->m_PlayerData->DbClass);

		this->m_cIllusionTempleLeagueProc[byTempleIndex].SendIllusionTempleLeagueState(0, lpObj->m_Index);

		return TRUE;
	}

	else
	{
		g_Log.Add("[ ITL ] ITL index:(%d) EnterUser FAIL: (%s)(%s) class:%d",
				  byTempleIndex + 1, lpObj->AccountID, lpObj->Name, lpObj->m_PlayerData->DbClass);

		return FALSE;
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1404C3740: preserve map dispatch and report the actual retained-roster removal result.
int CIllusionTempleLeagueEvent::Leave_ITL(int aIndex, BYTE btMapNumber)
{
	if(!ITL_MAP_RANGE(btMapNumber))
	{
		return FALSE;
	}

	return this->m_cIllusionTempleLeagueProc[btMapNumber - 98].LeaveUserIllusionTempleLeague(aIndex);
}

// S22 IGC.GameServer_R_dump.exe sub_1404C3790: original four relic operations and selector order; same-map actual objects before owner dispatch.
void CIllusionTempleLeagueEvent::ActRelicsGetOrRegister(OBJECTSTRUCT* lpNpc, OBJECTSTRUCT* lpObj, BYTE byMapNumber, BYTE byPrePacket, BYTE byAct, WORD wNpcType)
{
	if(lpNpc == NULL || lpObj == NULL || !ITL_MAP_RANGE(byMapNumber) || lpNpc->MapNumber != byMapNumber || lpObj->MapNumber != byMapNumber)
	{
		return;
	}

	if(byPrePacket || byAct)
	{
		if(byPrePacket != 1 || byAct)
		{
			if(byPrePacket || byAct != 1)
			{
				if(byPrePacket == 1)
				{
					if(byAct == 1)
					{
						this->m_cIllusionTempleLeagueProc[byMapNumber - 98].RegisterRelics(lpNpc, lpObj);
					}
				}
			}

			else
			{
				this->m_cIllusionTempleLeagueProc[byMapNumber - 98].Check_RegisterRelics(lpNpc, lpObj);
			}
		}

		else
		{
			this->m_cIllusionTempleLeagueProc[byMapNumber - 98].GetRelics(lpNpc, lpObj, wNpcType);
		}
	}

	else
	{
		this->m_cIllusionTempleLeagueProc[byMapNumber - 98].Check_GetRelics(lpNpc, lpObj, wNpcType);
	}
}

void CIllusionTempleLeagueEvent::CancleStoneState(WORD wNpcType, BYTE byState, BYTE mapnumber)
{
	if (!ITL_MAP_RANGE(mapnumber))
	{
		return;
	}

	if (this->m_cIllusionTempleLeagueProc[mapnumber - 98].GetIllusionTempleLeagueState() == 2)
	{
		this->m_cIllusionTempleLeagueProc[mapnumber - 98].CancleStoneStateProcess(wNpcType, byState);
	}
}

void CIllusionTempleLeagueEvent::DropRelicsItem(BYTE btMapNumber, int nIndex)
{
	if (!ITL_MAP_RANGE(btMapNumber))
	{
		return;
	}

	this->m_cIllusionTempleLeagueProc[btMapNumber - 98].DropRelicsItem(nIndex, 1);
}

// SDK two-room state accessor around S22 League sub_1404C34F0:
// reject maps outside98/99 before indexing. No new native leaf identity claimed.
BYTE CIllusionTempleLeagueEvent::GetIllusionTempleLeagueState(BYTE btMapNumber)
{
	if(!ITL_MAP_RANGE(btMapNumber))
	{
		return 0xFF;
	}
	return this->m_cIllusionTempleLeagueProc[btMapNumber - 98].GetIllusionTempleLeagueState();
}

// S22 IGC.GameServer_R_dump.exe sub_1404C3900: same two maps98/99 and eleven process stones; walk loaded NPC records only.
void CIllusionTempleLeagueEvent::AddNpcPosNum()
{
	for(int i = 0; i < 2; i++)
	{
		this->m_cIllusionTempleLeagueProc[i].ResetITLNpcInfo();
	}

	for(int i = 0; i < this->m_iNpcCount && i < 22; i++)
	{
		if(this->m_ITL_NPC[i].byMapNumber == MAP_INDEX_ILLUSIONTEMPLE7)
		{
			this->m_cIllusionTempleLeagueProc[0].AddITLNpcInfo(this->m_ITL_NPC[i].wNpcType, this->m_ITL_NPC[i].byMapNumber,
															   this->m_ITL_NPC[i].byDistance, this->m_ITL_NPC[i].byX, this->m_ITL_NPC[i].byY, this->m_ITL_NPC[i].byDir);
		}

		else if(this->m_ITL_NPC[i].byMapNumber == MAP_INDEX_ILLUSIONTEMPLE8)
		{
			this->m_cIllusionTempleLeagueProc[1].AddITLNpcInfo(this->m_ITL_NPC[i].wNpcType, this->m_ITL_NPC[i].byMapNumber,
															   this->m_ITL_NPC[i].byDistance, this->m_ITL_NPC[i].byX, this->m_ITL_NPC[i].byY, this->m_ITL_NPC[i].byDir);
		}
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1404C39F0: distinct WORD-map monster XML record and original per-temple32 cap; NPC format stays BYTE.
void CIllusionTempleLeagueEvent::AddMonsterPosNum()
{
	int iTempleMonsterCount[2];
	int iCount = 0;

	memset(iTempleMonsterCount, 0, sizeof(iTempleMonsterCount));

	for(int i = 0; i < this->m_iITLMonsterCount; i++)
	{
		ITL_MONSTER_POSITION Pos = this->m_ITL_Monster[i];

		if(Pos.wMapNumber < MAP_INDEX_ILLUSIONTEMPLE7 || Pos.wMapNumber > MAP_INDEX_ILLUSIONTEMPLE8)
		{
			g_Log.MsgBox("[ ITL ] Monster has Wrong Map Number (%d)", Pos.wMapNumber);
			break;
		}

		int iTemple = Pos.wMapNumber - MAP_INDEX_ILLUSIONTEMPLE7;

		if(iTempleMonsterCount[iTemple] >= MAX_ITL_TEMPLE_MONSTER)
		{
			g_Log.Add("[ ITL ][AddITLMonsterInfo] Over MonsterCount :%d ", iTemple);
			continue;
		}

		iTempleMonsterCount[iTemple]++;

		g_Log.Add("[ ITL ][AddITLMonsterInfo] MonsterID:%d, Map:%d, Dis:%d, X:%d, Y:%d, Dir:%d", Pos.wNpcType, Pos.wMapNumber, Pos.byDistance,
				  Pos.byX, Pos.byY, Pos.byDir);

		this->m_ITL_Monster[iCount++] = Pos;
	}

	this->m_iITLMonsterCount = iCount;
}

void CIllusionTempleLeagueEvent::ResetPosNum()
{
	for (int i = 0; i < 2; i++)
	{
		this->m_cIllusionTempleLeagueProc[i].ResetITLPosNum();
	}
}

BYTE CIllusionTempleLeagueEvent::GetUserTeam(BYTE btMapNumber, int nIndex)
{
	if (!ITL_MAP_RANGE(btMapNumber))
	{
		return -1;
	}

	return this->m_cIllusionTempleLeagueProc[btMapNumber - 98].GetUserTeam(nIndex);
}

// S22 IGC.GameServer_R_dump.exe sub_1404C3B20 (MapClass::StateSetDestroy): maps 98..99, then sub_1404CAEE0 (regen at tick + 5000)
void CIllusionTempleLeagueEvent::SetStatusRegenTime(BYTE btMapNumber)
{
	if (!ITL_MAP_RANGE(btMapNumber))
	{
		return;
	}

	this->m_cIllusionTempleLeagueProc[btMapNumber - 98].SetStatusRegenTime();
}

// S22 IGC.GameServer_R_dump.exe sub_1404C3B50: same skill/reward/reentry/relic owner and original values; validate current user once before reads.
void CIllusionTempleLeagueEvent::ITL_UseSkill(int iIndex, WORD MagicNumber, int wTargetObjIndex, BYTE btDis)
{
	if(ObjectMaxRange(iIndex) == FALSE)
	{
		return;
	}
	LPOBJ lpUser = &gObj[iIndex];
	if(lpUser->Type != OBJ_USER || lpUser->Connected != PLAYER_PLAYING || lpUser->m_PlayerData == NULL || lpUser->pInventory == NULL)
	{
		return;
	}
	if(!ObjectMaxRange(iIndex))
	{
		g_Log.Add("ITL_UseSkill Error #1 iIndex :%d ", iIndex);
		return;
	}

	if(!ITL_MAP_RANGE(lpUser->MapNumber))
	{
		g_Log.Add("ITL_UseSkill Error #2 iIndex :%d Map:%d ", iIndex, lpUser->MapNumber);
		return;
	}

	this->m_cIllusionTempleLeagueProc[lpUser->MapNumber - 98].ITL_UseSkill(iIndex, MagicNumber, wTargetObjIndex, btDis);
}

// S22 IGC.GameServer_R_dump.exe sub_1404C3BF0: same process dispatch with a valid object/map before selecting its room.
void CIllusionTempleLeagueEvent::EventSkillProc(OBJECTSTRUCT* lpObj)
{
	if(lpObj == NULL || !ITL_MAP_RANGE(lpObj->MapNumber))
	{
		return;
	}
	return this->m_cIllusionTempleLeagueProc[lpObj->MapNumber - 98].ITLSkillProc(lpObj);
}

// S22 IGC.GameServer_R_dump.exe sub_1404C3C20: same process dispatch with a valid object/map before selecting its room.
void CIllusionTempleLeagueEvent::IllusionTempleLeagueUserDie(OBJECTSTRUCT* lpObj)
{
	if(lpObj == NULL || !ITL_MAP_RANGE(lpObj->MapNumber))
	{
		return;
	}
	this->m_cIllusionTempleLeagueProc[lpObj->MapNumber - 98].ITLUserDie(lpObj);
}

// Existing SDK League object wrapper around S22 sub_1404C3790/1404C3BF0:
// null/map checks precede two-room selection; underlying owner validates roster.
// No separate native wrapper entry is claimed.
void CIllusionTempleLeagueEvent::IllusionTempleLeagueUserDieRegen(LPOBJ lpObj)
{
	if(lpObj == NULL || !ITL_MAP_RANGE(lpObj->MapNumber))
	{
		return;
	}
	if(!ObjectMaxRange(lpObj->m_Index))
	{
		return;
	}

	if(!ITL_MAP_RANGE(lpObj->MapNumber))
	{
		return;
	}

	if(this->m_cIllusionTempleLeagueProc[lpObj->MapNumber - 98].GetIllusionTempleLeagueState() == 2)
	{
		this->m_cIllusionTempleLeagueProc[lpObj->MapNumber - 98].UseSkillProdection(lpObj);
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1404C2030: shared equipped-ring predicate called by613D40; exact original set and two inventory slots, with validated SDK storage.
BOOL CIllusionTempleLeagueEvent::CheckWearingMOPH(int nUserIndex)
{
	if(ObjectMaxRange(nUserIndex) == FALSE)
	{
		return FALSE;
	}
	LPOBJ lpUser = &gObj[nUserIndex];
	if(lpUser->Type != OBJ_USER || lpUser->Connected != PLAYER_PLAYING || lpUser->pInventory == NULL)
	{
		return FALSE;
	}
	for(int i = 10; i <= 11; i++)
	{
		CItem* lpItem = &lpUser->pInventory[i];
		if(lpItem->IsItem() == FALSE)
		{
			continue;
		}
		switch(lpItem->m_Type)
		{
		case ITEMGET(13, 10):
		case ITEMGET(13, 39):
		case ITEMGET(13, 40):
		case ITEMGET(13, 41):
		case ITEMGET(13, 68):
		case ITEMGET(13, 76):
		case ITEMGET(13, 77):
		case ITEMGET(13, 78):
		case ITEMGET(13, 122):
		case ITEMGET(13, 163):
		case ITEMGET(13, 164):
		case ITEMGET(13, 166):
		case ITEMGET(13, 169):
		case ITEMGET(13, 170):
		case ITEMGET(13, 268):
			return TRUE;
		}
	}
	return FALSE;
}

BOOL CIllusionTempleLeagueEvent::CheckChangeRing(int nType)
{
	int bRet = 0;
	switch (nType)
	{
		case ITEMGET(13,10):
		case ITEMGET(13,39):
		case ITEMGET(13,40):
		case ITEMGET(13,41):
		case ITEMGET(13,68):
		case ITEMGET(13,76):
		case ITEMGET(13,77):
		case ITEMGET(13,78):
		case ITEMGET(13,122):
		case ITEMGET(13,163):
		case ITEMGET(13,164):
		case ITEMGET(13,165):
		case ITEMGET(13,166):
		case ITEMGET(13,169):
		case ITEMGET(13,170):
		case ITEMGET(13,268):
			bRet = 1;
			break;
		default:
			return bRet;
	}
	return bRet;
}

// S22 IGC.GameServer_R_dump.exe sub_1404C3CA0: same skill/reward/reentry/relic owner and original values; validate current user once before reads.
BOOL CIllusionTempleLeagueEvent::CheckRelics(int nIndex)
{
	if(ObjectMaxRange(nIndex) == FALSE)
	{
		return FALSE;
	}
	LPOBJ lpUser = &gObj[nIndex];
	if(lpUser->Type != OBJ_USER || lpUser->Connected != PLAYER_PLAYING || lpUser->m_PlayerData == NULL || lpUser->pInventory == NULL)
	{
		return FALSE;
	}
	if(!gObjIsConnected(nIndex))
	{
		return FALSE;
	}

	if(!ObjectMaxRange(nIndex))
	{
		return FALSE;
	}

	if(!ITL_MAP_RANGE(lpUser->MapNumber))
	{
		return FALSE;
	}

	if(this->m_cIllusionTempleLeagueProc[lpUser->MapNumber - 98].GetIllusionTempleLeagueState() != 2)
	{
		return FALSE;
	}

	if(nIndex == this->m_cIllusionTempleLeagueProc[lpUser->MapNumber - 98].GetRelicsUserIndex(lpUser))
	{
		return TRUE;
	}

	return FALSE;
}

// S22 IGC.GameServer_R_dump.exe sub_1404C3D10: same skill/reward/reentry/relic owner and original values; validate current user once before reads.
void CIllusionTempleLeagueEvent::ReqEventReward(int nIndex)
{
	if(ObjectMaxRange(nIndex) == FALSE)
	{
		return;
	}
	LPOBJ lpUser = &gObj[nIndex];
	if(lpUser->Type != OBJ_USER || lpUser->Connected != PLAYER_PLAYING || lpUser->m_PlayerData == NULL || lpUser->pInventory == NULL)
	{
		return;
	}
	if(!ITL_MAP_RANGE(lpUser->MapNumber))
	{
		return;
	}

	this->m_cIllusionTempleLeagueProc[lpUser->MapNumber - 98].DropChaosGem(nIndex);
}

int CIllusionTempleLeagueEvent::GetRemainTime()
{
	if (CIllusionTempleLeagueEvent::m_bITL_Event_Enable == false)
	{
		return 0;
	}

	return this->m_cIllusionTempleLeagueProc[0].GetEnterRemainTimeMin();
}

BOOL CIllusionTempleLeagueEvent::CheckSkillProdection(int iIllusionTempleIndex, BYTE btMapNumber)
{
	if (!ITL_MAP_RANGE(btMapNumber))
	{
		return FALSE;
	}

	return this->m_cIllusionTempleLeagueProc[btMapNumber - 98].CheckSkillProdection(iIllusionTempleIndex);
}

BOOL CIllusionTempleLeagueEvent::CheckSkillRestraint(int iIllusionTempleIndex, BYTE btMapNumber)
{
	if (!ITL_MAP_RANGE(btMapNumber))
	{
		return FALSE;
	}

	return this->m_cIllusionTempleLeagueProc[btMapNumber - 98].CheckSkillRestraint(iIllusionTempleIndex);
}

bool CIllusionTempleLeagueEvent::IsCanEnterTiming()
{
	return this->m_cIllusionTempleLeagueProc[0].GetIllusionTempleLeagueState() == 0 && this->m_cIllusionTempleLeagueProc[0].GetEntrance() == true;
}

bool CIllusionTempleLeagueEvent::IsRewardDay()
{
	SYSTEMTIME time;
	GetLocalTime(&time);

	return time.wDay == CIllusionTempleLeagueEvent::m_byITL_REWARDDAY;
}

// dump 1404C3E50
BYTE CIllusionTempleLeagueEvent::WhatIsTodayTypeOfITL()
{
	SYSTEMTIME time;
	GetLocalTime(&time);

	if (time.wDay == this->m_SemiFinal)
	{
		return ITL_TYPE_SEMIFINAL;
	}

	if (time.wDay == this->m_Final)
	{
		return ITL_TYPE_FINAL;
	}

	if (time.wDay == CIllusionTempleLeagueEvent::m_byITL_REWARDDAY)
	{
		return ITL_TYPE_REWARD;
	}

	for (int i = 0; i < 7; i++)
	{
		if (time.wDay == this->m_LeagueDays[i])
		{
			return ITL_TYPE_LEAGUE;
		}
	}

	return ITL_TYPE_NONE;
}
void CIllusionTempleLeagueEvent::SetTodaySchedule(BYTE ITLType)
{
	std::list<__ITL_TIME_TABLE>::iterator it = CIllusionTempleLeagueEvent::m_lstALLITL_TIME.begin();

	for (int i = 0; i < 2; i++)
	{
		this->m_cIllusionTempleLeagueProc[i].m_lst_ITL_Today_StartTime.clear();
	}

	__ITL_TIME_TABLE itltimetable;

	while (true)
	{
		if (it == CIllusionTempleLeagueEvent::m_lstALLITL_TIME.end())
		{
			break;
		}

		if (it->nType > 0 && it->nType == ITLType)
		{
			itltimetable.nHour = it->nHour;
			itltimetable.nMin = it->nMin;
			itltimetable.nType = it->nType;

			for (int i = 0; i < 2; i++)
			{
				this->m_cIllusionTempleLeagueProc[i].m_lst_ITL_Today_StartTime.push_back(itltimetable);
			}
		}

		it++;
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1404C4100: same existing owner dispatch, with exclusive room/slot bounds before indexing.
BYTE CIllusionTempleLeagueEvent::Update_GuildInfo(int nGuildIdx, BYTE byMapNumber, BYTE bySlotNumber, int nPartyIdx, BYTE byITLType, int nUserIndex)
{
	if(byMapNumber >= 2 || bySlotNumber >= 2)
	{
		return 0xFF;
	}
	return this->m_cIllusionTempleLeagueProc[byMapNumber].SetGuild(nGuildIdx, bySlotNumber, byITLType, nPartyIdx, nUserIndex);
}

// S22 IGC.GameServer_R_dump.exe sub_1404C4130: same existing owner dispatch, with exclusive room/slot bounds before indexing.
BYTE CIllusionTempleLeagueEvent::IsEmptyITLGuildInfo(BYTE byITLIndex, BYTE byEmptySlot)
{
	if(byITLIndex >= 2 || byEmptySlot >= 2)
	{
		return 0xFF;
	}
	return this->m_cIllusionTempleLeagueProc[byITLIndex].IsEmptySlot(byEmptySlot);
}

BYTE CIllusionTempleLeagueEvent::Find_EmptySlot(int nGuildIndex, BYTE &byEmptySlot)
{
	BYTE bReturn = 0xFF;

	for (int nMapNumber = 0; nMapNumber < 2; nMapNumber++)
	{
		bReturn = this->m_cIllusionTempleLeagueProc[nMapNumber].Find_EmptyGuildSlot(nGuildIndex, byEmptySlot);

		if ((byEmptySlot == 0 || byEmptySlot == 1) && bReturn == 0)
		{
			return nMapNumber;
		}
	}

	return bReturn;
}

// S22 IGC.GameServer_R_dump.exe sub_1404C41B0: original schedule3-byte rows; bounded C2 buffer/count and deterministic packet bytes for all supplied schedule rows that fit.
void CIllusionTempleLeagueEvent::Send_ITL_Schedule(int index)
{
	PMSG_ANS_ITL_SCHEDULE pMsg{};
	__ITL_TIME_TABLE pMsgTime{};

	char sendbuf[1024];
	int lOfs;
	int Cnt;

	PHeadSubSetW((LPBYTE)&pMsg, 0xBF, S2C_EVENT_ITL_SCHEDULE, sizeof(pMsg));
	Cnt = 0;
	memset(sendbuf, 0x00, sizeof(sendbuf));
	lOfs = sizeof(PMSG_ANS_ITL_SCHEDULE);

	pMsg.LeagueDay1 = this->m_LeagueDays[0];
	pMsg.LeagueDay2 = this->m_LeagueDays[1];
	pMsg.LeagueDay3 = this->m_LeagueDays[2];
	pMsg.LeagueDay4 = this->m_LeagueDays[3];
	pMsg.LeagueDay5 = this->m_LeagueDays[4];
	pMsg.LeagueDay6 = this->m_LeagueDays[5];
	pMsg.LeagueDay7 = this->m_LeagueDays[6];
	pMsg.SemiFinal = this->m_SemiFinal;
	pMsg.Final = this->m_Final;
	pMsg.ITL_STATE = this->m_cIllusionTempleLeagueProc[0].GetIllusionTempleLeagueState();

	std::list<__ITL_TIME_TABLE>::iterator it = CIllusionTempleLeagueEvent::m_lstALLITL_TIME.begin();

	while(true)
	{
		if(it == CIllusionTempleLeagueEvent::m_lstALLITL_TIME.end() || Cnt >= 255 || lOfs + sizeof(pMsgTime) > sizeof(sendbuf))
		{
			break;
		}

		pMsgTime.nHour = it->nHour;
		pMsgTime.nMin = it->nMin;
		pMsgTime.nType = it->nType;
		Cnt++;

		memcpy(&sendbuf[lOfs], &pMsgTime, sizeof(pMsgTime));
		lOfs += sizeof(__ITL_TIME_TABLE);

		it++;
	}

	pMsg.byCount = Cnt;
	pMsg.h.sizeH = HIBYTE(lOfs);
	pMsg.h.sizeL = LOBYTE(lOfs);

	memcpy(sendbuf, (LPBYTE)&pMsg, sizeof(pMsg));
	IOCP.DataSend(index, (LPBYTE)sendbuf, lOfs);
}

BYTE CIllusionTempleLeagueEvent::FindMyEnemy(char* GuildName)
{
	for (int i = 0; i < 56; i++)
	{
		if (!strcmp(this->m_GuildLeagueRank[i].szGuildName, GuildName))
		{
			return this->m_GuildLeagueRank[i].byRank;
		}
	}

	return 0;
}

// S22 IGC.GameServer_R_dump.exe sub_1404C4310: original packet values, order and backend routing; complete initialization makes padding/empty result rows deterministic.
void CIllusionTempleLeagueEvent::Send_ITL_Tournament(int aIndex, BYTE byError)
{
	if(ObjectMaxRange(aIndex) == FALSE)
	{
		return;
	}
	LPOBJ lpUser = &gObj[aIndex];
	PMSG_ITL_GUILD_RANKINFO pMsg{};
	__ITL_GUILD_RANK pGuildInfo{};
	PHeadSubSetW((LPBYTE)&pMsg, 0xBF, 0x5E, sizeof(pMsg));

	char sendbuf[1024];
	memset(sendbuf, 0x00, sizeof(sendbuf));
	int lOfs = sizeof(pMsg);
	BYTE byGuildRankCnt = 0;

	if(byError)
	{
		pMsg.byResult = byError;
	}

	else
	{
		if(this->WhatIsTodayTypeOfITL() != 2 || CIllusionTempleLeagueEvent::m_bITL_SemiFinalEnd != 0)
		{
			pMsg.byResult = 0;

			for(int j = 0; j < 6; j++)
			{
				pGuildInfo.byRank = this->FindMyEnemy(this->m_GuildTournamentRank[j].szGuildName);
				pGuildInfo.byWin = this->m_GuildTournamentRank[j].byWin;
				pGuildInfo.byLose = this->m_GuildTournamentRank[j].byLose;
				pGuildInfo.byITLType = this->m_GuildTournamentRank[j].byITLType;
				memcpy(pGuildInfo.szGuildName, this->m_GuildTournamentRank[j].szGuildName, MAX_GUILD_LEN + 1);

				memcpy(&sendbuf[lOfs], &pGuildInfo, sizeof(pGuildInfo));
				lOfs += sizeof(pGuildInfo);
				byGuildRankCnt++;
			}
		}

		else
		{
			for(int i = 0; i < 4; i++)
			{
				pGuildInfo.byRank = this->m_GuildLeagueRank[i].byRank;
				pGuildInfo.byWin = this->m_GuildLeagueRank[i].byWin;
				pGuildInfo.byLose = this->m_GuildLeagueRank[i].byLose;
				pGuildInfo.byITLType = 1;
				memcpy(pGuildInfo.szGuildName, this->m_GuildLeagueRank[i].szGuildName, MAX_GUILD_LEN + 1);

				memcpy(&sendbuf[lOfs], &pGuildInfo, sizeof(pGuildInfo));
				lOfs += sizeof(pGuildInfo);
				byGuildRankCnt++;
			}

			pMsg.byResult = 0;
		}
	}

	pMsg.byCnt = byGuildRankCnt;
	pMsg.h.sizeH = HIBYTE(lOfs);
	pMsg.h.sizeL = LOBYTE(lOfs);
	memcpy(sendbuf, &pMsg, sizeof(pMsg));

	IOCP.DataSend(aIndex, (LPBYTE)sendbuf, lOfs);
	lpUser->m_bITL_TournamentInfoSend = true;
}

// S22 IGC.GameServer_R_dump.exe sub_1404C48E0: original packet values, order and backend routing; complete initialization makes padding/empty result rows deterministic.
void CIllusionTempleLeagueEvent::Send_ITL_GuildRankInfo(int aIndex)
{
	if(ObjectMaxRange(aIndex) == FALSE)
	{
		return;
	}
	LPOBJ lpUser = &gObj[aIndex];
	PMSG_ITL_GUILD_RANKINFO pMsg{};
	__ITL_GUILD_RANK pGuildInfo{};
	PHeadSubSetW((LPBYTE)&pMsg, 0xBF, 0x5D, sizeof(pMsg)); // dump 1404C48E0

	char sendbuf[1024];
	memset(sendbuf, 0x00, sizeof(sendbuf));
	int lOfs = sizeof(pMsg);
	BYTE byGuildRankCnt = 0;

	for(int i = 0; i < 56; i++)
	{
		pGuildInfo.byRank = this->m_GuildLeagueRank[i].byRank;
		pGuildInfo.byWin = this->m_GuildLeagueRank[i].byWin;
		pGuildInfo.byLose = this->m_GuildLeagueRank[i].byLose;
		pGuildInfo.byITLType = 0;
		memcpy(pGuildInfo.szGuildName, this->m_GuildLeagueRank[i].szGuildName, MAX_GUILD_LEN + 1);

		memcpy(&sendbuf[lOfs], &pGuildInfo, sizeof(pGuildInfo));
		lOfs += sizeof(pGuildInfo);
		byGuildRankCnt++;
	}

	pMsg.byCnt = byGuildRankCnt;
	pMsg.byResult = 0;
	pMsg.h.sizeH = HIBYTE(lOfs);
	pMsg.h.sizeL = LOBYTE(lOfs);

	memcpy(sendbuf, &pMsg, sizeof(pMsg));
	IOCP.DataSend(aIndex, (LPBYTE)sendbuf, lOfs);
	lpUser->m_bITL_GuildRankInfoSend = true;
}

bool CIllusionTempleLeagueEvent::IsRewardRenewDay()
{
	SYSTEMTIME time;
	GetLocalTime(&time);

	return time.wDay == CIllusionTempleLeagueEvent::m_byITL_REWARDDAY;
}

// S22 IGC.GameServer_R_dump.exe sub_1404C4D60: original packet values, order and backend routing; complete initialization makes padding/empty result rows deterministic.
void CIllusionTempleLeagueEvent::GD_LoadGuildCount(char* GuildName, int UserIndex)
{
	_tagPMSG_REQ_ITL_GUILDCOUNT_REQ pMsg{};

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xF0, 0xAB, sizeof(pMsg));
	pMsg.wMapSvrNum = g_MapServerManager.GetMapSvrGroup();
	pMsg.nUserIndex = UserIndex;
	memcpy(pMsg.GuildName, GuildName, MAX_GUILD_LEN + 1);

	wsDataCli.DataSend((char*)&pMsg, pMsg.h.size);
}

// S22 IGC.GameServer_R_dump.exe sub_1404C4DE0: original packet values, order and backend routing; complete initialization makes padding/empty result rows deterministic.
void CIllusionTempleLeagueEvent::GD_Load_ITLUserEnterCount(char* CharName, int UserIndex)
{
	_tagPMSG_REQ_ITL_USERCOUNT_REQ pMsg{};

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xF0, 0xAC, sizeof(pMsg));
	pMsg.nUserIndex = UserIndex;
	memcpy(pMsg.CharName, CharName, MAX_ACCOUNT_LEN + 1);

	wsDataCli.DataSend((char*)&pMsg, pMsg.h.size);
}

// S22 IGC.GameServer_R_dump.exe sub_1404C4E50: original packet values, order and backend routing; complete initialization makes padding/empty result rows deterministic.
void CIllusionTempleLeagueEvent::GD_ITL_GuildRank_Renew(BYTE byITLType)
{
	_tagPMSG_REQ_ITL_GUILDRANKRENEW pMsg{};

	pMsg.h.c = 0xC1;
	pMsg.h.size = sizeof(pMsg);
	pMsg.h.headcode = 0xF0;
	pMsg.h.subcode = 0xA5;
	pMsg.byITLType = byITLType;

	wsDataCli.DataSend((char*)&pMsg, pMsg.h.size);
}

// S22 IGC.GameServer_R_dump.exe sub_1404C4E90: original packet values, order and backend routing; complete initialization makes padding/empty result rows deterministic.
void CIllusionTempleLeagueEvent::GD_ITL_GuildRank_Get()
{
	_tagPMSG_REQ_ITL_GUILDRANK pMsg{};

	pMsg.h.c = 0xC1;
	pMsg.h.size = sizeof(pMsg);
	pMsg.h.headcode = 0xF0;
	pMsg.h.subcode = 0xA6;

	wsDataCli.DataSend((char*)&pMsg, pMsg.h.size);
}

// S22 IGC.GameServer_R_dump.exe sub_1404C4EC0: original packet values, order and backend routing; complete initialization makes padding/empty result rows deterministic.
void CIllusionTempleLeagueEvent::GD_ITL_TournamentRank_Get(BYTE byITLType)
{
	_tagPMSG_REQ_ITL_GUILD_TOURNAMENTRANK pMsg{};

	pMsg.h.c = 0xC1;
	pMsg.h.size = sizeof(pMsg);
	pMsg.h.headcode = 0xF0;
	pMsg.h.subcode = 0xA7;
	pMsg.byITLType = byITLType;

	wsDataCli.DataSend((char*)&pMsg, pMsg.h.size);
}

// S22 IGC.GameServer_R_dump.exe sub_1404C4FA0: same rank13 wire and capacity; reject truncated counts before any state change, clear all stale replacement rows and terminate guild names.
void CIllusionTempleLeagueEvent::DG_ITL_Tournament_Get(_tagPMSG_ANS_ITL_GUILDRANK* lpMsg, int iSize)
{
	if(lpMsg == NULL || iSize < sizeof(_tagPMSG_ANS_ITL_GUILDRANK) || g_ConfigRead.server.GetServerType() != SERVER_MARKET)
	{
		return;
	}
	if(lpMsg->byGuildCount > 6 || sizeof(_tagPMSG_ANS_ITL_GUILDRANK) + lpMsg->byGuildCount * sizeof(__ITL_GUILD_RANK) > iSize)
	{
		return;
	}
	__ITL_GUILD_RANK* lpRank = (__ITL_GUILD_RANK*)((LPBYTE)lpMsg + sizeof(_tagPMSG_ANS_ITL_GUILDRANK));
	memset(this->m_GuildTournamentRank, 0, sizeof(this->m_GuildTournamentRank));
	for(int i = 0; i < lpMsg->byGuildCount; i++)
	{
		if(lpRank[i].byRank == 0)
		{
			continue;
		}
		memcpy(this->m_GuildTournamentRank[i].szGuildName, lpRank[i].szGuildName, MAX_GUILD_LEN);
		this->m_GuildTournamentRank[i].byRank = lpRank[i].byRank;
		this->m_GuildTournamentRank[i].byWin = lpRank[i].byWin;
		this->m_GuildTournamentRank[i].byLose = lpRank[i].byLose;
		this->m_GuildTournamentRank[i].byITLType = lpRank[i].byITLType;
	}
}
// S22 IGC.GameServer_R_dump.exe sub_1404C5260: accept original DS at most6 rows (GS stores5); validate complete physical list before replacement, clear stale rows and terminate names.
void CIllusionTempleLeagueEvent::DG_ITL_RewardList_Get(_tagPMSG_ANS_ITL_REWARDLIST* lpMsg, int iSize)
{
	if(lpMsg == NULL || iSize < sizeof(_tagPMSG_ANS_ITL_REWARDLIST) || g_ConfigRead.server.GetServerType() != SERVER_MARKET)
	{
		return;
	}

	if(lpMsg->byCount > 6 || sizeof(_tagPMSG_ANS_ITL_REWARDLIST) + lpMsg->byCount * sizeof(_stITLRewardList) > iSize)
	{
		return;
	}
	memset(this->m_ITL_Winner_RewardList, 0, sizeof(this->m_ITL_Winner_RewardList));

	_stITLRewardList* lpList = (_stITLRewardList*)((LPBYTE)lpMsg + sizeof(_tagPMSG_ANS_ITL_REWARDLIST));

	for(int i = 0; i < lpMsg->byCount && i < 5; i++)
	{
		if(lpList[i].byRank > 0 && lpList[i].byRank < 6)
		{
			this->m_ITL_Winner_RewardList[i].byEnteredCnt = lpList[i].byEnterCount;
			this->m_ITL_Winner_RewardList[i].byPoint = lpList[i].byPoint;
			this->m_ITL_Winner_RewardList[i].byRank = lpList[i].byRank;
			this->m_ITL_Winner_RewardList[i].bGotReward = lpList[i].byGotReward;
			memcpy(this->m_ITL_Winner_RewardList[i].szCharName, lpList[i].szCharName, MAX_ACCOUNT_LEN);
			memcpy(this->m_ITL_Winner_RewardList[i].szGuildName, lpList[i].szGuildName, MAX_GUILD_LEN);

			g_Log.Add("[ ITL ] REWARD RECEIVE NAME:%s, G.NAME:%s , EnterCnt:%d, Point:%d, Rank:%d, Get:%d",
					  this->m_ITL_Winner_RewardList[i].szCharName,
					  this->m_ITL_Winner_RewardList[i].szGuildName,
					  this->m_ITL_Winner_RewardList[i].byEnteredCnt,
					  this->m_ITL_Winner_RewardList[i].byPoint,
					  this->m_ITL_Winner_RewardList[i].byRank,
					  this->m_ITL_Winner_RewardList[i].bGotReward);
		}
	}

	CIllusionTempleLeagueEvent::m_bLoadOk_RewardList = true;
}
// S22 IGC.GameServer_R_dump.exe sub_1404C5440: original count12 response with current player/index/storage validation. Wire has no name/epoch; it cannot prove historical session identity.
void CIllusionTempleLeagueEvent::DG_ITL_UserCount(_tagPMSG_ANS_ITL_USERCOUNTANS* lpMsg)
{
	if(!lpMsg)
	{
		return;
	}

	if(lpMsg == NULL)
	{
		return;
	}
	int aIndex = lpMsg->nUserIndex;

	if(ObjectMaxRange(aIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if(lpObj->Type != OBJ_USER || lpObj->Connected != PLAYER_PLAYING || lpObj->m_PlayerData == NULL)
	{
		return;
	}

	lpObj->m_byEnterITLUserCount = lpMsg->byCount;
	g_Log.Add("[ ITL ][ DG_ITL_UserCount ] Name :%s ,Cnt:%d",
			  lpObj->Name, lpObj->m_byEnterITLUserCount);
}

// S22 IGC.GameServer_R_dump.exe sub_1404C54A0: original count12 response with current player/index/storage validation. Wire has no name/epoch; it cannot prove historical session identity.
void CIllusionTempleLeagueEvent::DG_ITL_GuildCount(_tagPMSG_ANS_ITL_GUILDCOUNTANS* lpMsg)
{
	if(lpMsg == NULL)
	{
		return;
	}
	int aIndex = lpMsg->nUserIndex;

	if(ObjectMaxRange(aIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if(lpObj->Type != OBJ_USER || lpObj->Connected != PLAYER_PLAYING || lpObj->m_PlayerData == NULL)
	{
		return;
	}

	lpObj->m_bEnterCountLoad = true;
	lpObj->m_byEnterITLCount = lpMsg->byCount;
	g_Log.Add("[ ITL ][ DG_ITL_GuildCount ] Name :%s ,Cnt:%d",
			  lpObj->Name, lpMsg->byCount);
}

// S22 IGC.GameServer_R_dump.exe sub_1404C5510: same rank13 wire and capacity; reject truncated counts before any state change, clear all stale replacement rows and terminate guild names.
void CIllusionTempleLeagueEvent::DG_ITL_GuildLeagueRank_Get(_tagPMSG_ANS_ITL_GUILDRANK* lpMsg, int iSize)
{
	if(lpMsg == NULL || iSize < sizeof(_tagPMSG_ANS_ITL_GUILDRANK) || g_ConfigRead.server.GetServerType() != SERVER_MARKET)
	{
		return;
	}
	if(lpMsg->byGuildCount > 56 || sizeof(_tagPMSG_ANS_ITL_GUILDRANK) + lpMsg->byGuildCount * sizeof(__ITL_GUILD_RANK) > iSize)
	{
		return;
	}
	__ITL_GUILD_RANK* lpRank = (__ITL_GUILD_RANK*)((LPBYTE)lpMsg + sizeof(_tagPMSG_ANS_ITL_GUILDRANK));
	memset(this->m_GuildLeagueRank, 0, sizeof(this->m_GuildLeagueRank));
	for(int i = 0; i < lpMsg->byGuildCount; i++)
	{
		if(lpRank[i].byRank == 0)
		{
			continue;
		}
		memcpy(this->m_GuildLeagueRank[i].szGuildName, lpRank[i].szGuildName, MAX_GUILD_LEN);
		this->m_GuildLeagueRank[i].byRank = lpRank[i].byRank;
		this->m_GuildLeagueRank[i].byWin = lpRank[i].byWin;
		this->m_GuildLeagueRank[i].byLose = lpRank[i].byLose;
		this->m_GuildLeagueRank[i].byITLType = lpRank[i].byITLType;
	}
	this->m_bGuildRankGetDone = true;
}

// S22 IGC.GameServer_R_dump.exe sub_1404C5640 (CGReqEnter): 0xFE if the guild is registered by another user in a temple,
// 20 if it is registered by the same request user, 0 if it is not registered
BYTE CIllusionTempleLeagueEvent::Find_SameGuild_AlreadyEntered(int nGuildIdx, int &ReqUserIndex)
{
	BYTE bResult1 = this->m_cIllusionTempleLeagueProc[0].Find_SameGuild(nGuildIdx, ReqUserIndex);
	BYTE bResult2 = this->m_cIllusionTempleLeagueProc[1].Find_SameGuild(nGuildIdx, ReqUserIndex);

	if (bResult1 && bResult2)
	{
		if (bResult1 != 2 && bResult2 != 2)
		{
			return 0;
		}

		else
		{
			return 20;
		}
	}
	
	return -2;
}

BYTE CIllusionTempleLeagueEvent::Find_ExistingGuildInfo(int nGuildIdx, BYTE &byMapNum, BYTE &bySlotNum)
{
	BYTE bReturn1 = 0xFF;
	BYTE bReturn2 = 0xFF;

	for (int MapNum = 0; MapNum < 2; MapNum++)
	{
		int nTempNotUseIndex = -1;
		bReturn1 = this->m_cIllusionTempleLeagueProc[MapNum].Find_SameGuild(nGuildIdx, nTempNotUseIndex);

		if (bReturn1 == 0)
		{
			byMapNum = MapNum;
			bReturn2 = this->m_cIllusionTempleLeagueProc[MapNum].Find_GuildSlot(nGuildIdx, bySlotNum);

			if (bReturn2 == 0)
			{
				return 0;
			}
		}
	}

	return -1;
}

BYTE CIllusionTempleLeagueEvent::Delete_GuildInfo(int nGuildIdx)
{
	for (int i = 0; i < 2; i++)
	{
		if (this->m_cIllusionTempleLeagueProc[i].DeleteGuild(nGuildIdx) == 0)
		{
			return 0;
		}
	}

	return 1;
}

// S22 IGC.GameServer_R_dump.exe sub_1404C57D0 (CGReqEnter 140613546): rank of the guild among the 6 final guilds
// (type 2), 0xFE for a guild number <= 0 (1404C57E1), 0xFF if it is not a finalist
BYTE CIllusionTempleLeagueEvent::GetFinalTournament(int nGuildIdx, char *GuildName)
{
	if (nGuildIdx <= 0)
	{
		return -2;
	}

	for (int i = 0; i < 6; i++)
	{
		if (this->m_GuildTournamentRank[i].byITLType == 2 &&
			!strcmp(this->m_GuildTournamentRank[i].szGuildName, GuildName))
		{
			return this->m_GuildTournamentRank[i].byRank;
		}
	}

	return -1;
}

// S22 IGC.GameServer_R_dump.exe sub_1404C5870 (CGReqEnter): league rank of the guild among the 56 ranked guilds,
// 0xFE for a guild number <= 0 (1404C5880 jg), 0xFF if the guild is not ranked
BYTE CIllusionTempleLeagueEvent::GetMyGuildRankAtTournament(int nGuildIdx, char *GuildName)
{
	if (nGuildIdx <= 0)
	{
		return -2;
	}

	for (int i = 0; i < 56; i++)
	{
		if (!strcmp(this->m_GuildLeagueRank[i].szGuildName, GuildName))
		{
			return this->m_GuildLeagueRank[i].byRank;
		}
	}

	return -1;
}

// S22 IGC.GameServer_R_dump.exe sub_1404C58F0: same existing owner dispatch, with exclusive room/slot bounds before indexing.
BYTE CIllusionTempleLeagueEvent::Find_MyPartyAndGuildInfo(BYTE byMapNumber, BYTE byArrayOrder, int GuildIndex, BYTE& byTeamIndex, int& nPartyIdx)
{
	if(byMapNumber >= 2 || byArrayOrder >= 10)
	{
		return 0xFF;
	}
	return this->m_cIllusionTempleLeagueProc[byMapNumber].FindGuildInfo(GuildIndex, byTeamIndex, nPartyIdx);
}

// S22 IGC.GameServer_R_dump.exe sub_1404C5920 (CGReqReEnter): user slot (< 10) and temple of an already entered name, 0xFF if none
BYTE CIllusionTempleLeagueEvent::Find_AlreadyEnteredUser(char *Name, BYTE &byMapNumber)
{
	for (int i = 0; i < 2; i++)
	{
		int nArrayIdx = this->m_cIllusionTempleLeagueProc[i].FindSameNameIndex(Name);

		if (nArrayIdx != 255 && nArrayIdx < 10)
		{
			byMapNumber = i;
			return nArrayIdx;
		}
	}

	return -1;
}

// S22 IGC.GameServer_R_dump.exe sub_1404C5990: same existing owner dispatch, with exclusive room/slot bounds before indexing.
BYTE CIllusionTempleLeagueEvent::CheckCanReEnterTiming(BYTE byMapNumber, BYTE& byNowState)
{
	if(byMapNumber >= 2)
	{
		return 0xFF;
	}
	byNowState = this->m_cIllusionTempleLeagueProc[byMapNumber].GetIllusionTempleLeagueState();

	if(byNowState != 2 && byNowState != 1 && byNowState != 4)
	{
		return -1;
	}

	return 0;
}

// S22 IGC.GameServer_R_dump.exe sub_1404C59E0: same skill/reward/reentry/relic owner and original values; validate current user once before reads.
BYTE CIllusionTempleLeagueEvent::ReEnterITL(int aIndex, BYTE btTempleIndex, int nGuildIdx, int nPartyIdx, int nUserArrayNo, int nITLState, BYTE byTeamIndex)
{
	if(ObjectMaxRange(aIndex) == FALSE)
	{
		return FALSE;
	}
	if(this->m_bITL_Event_Enable == false || this->m_bITL_EventRun == false || btTempleIndex >= 2)
	{
		return FALSE;
	}

	LPOBJ lpUser = &gObj[aIndex];
	if(lpUser->Type != OBJ_USER || lpUser->Connected != PLAYER_PLAYING || lpUser->m_PlayerData == NULL || lpUser->pInventory == NULL)
	{
		return FALSE;
	}

	if(this->m_cIllusionTempleLeagueProc[btTempleIndex].ReEnterUserIllusionTempleLeague(aIndex, btTempleIndex, nGuildIdx, nPartyIdx, nUserArrayNo, byTeamIndex) == FALSE)
	{
		g_Log.Add("[ ITL ] ITL index:(%d) ReEnterUser FAIL: (%s)(%s) class:%d",
				  btTempleIndex + 1, lpUser->AccountID, lpUser->Name, lpUser->m_PlayerData->DbClass);
		return FALSE;
	}

	g_Log.Add("[ ITL ] ITL index:(%d) ReEnterUser: (%s)(%s) class:%d",
			  btTempleIndex + 1, lpUser->AccountID, lpUser->Name, lpUser->m_PlayerData->DbClass);
	return TRUE;
}

// S22 IGC.GameServer_R_dump.exe sub_1404C5AE0: original packet values, order and backend routing; complete initialization makes padding/empty result rows deterministic.
void CIllusionTempleLeagueEvent::Send_RewardList(int aIndex, BYTE byError)
{
	PMSG_ANS_REWARDLIST pMsg{};
	_tagITL_REWARDLIST ITLRewardList{};

	PHeadSubSetW((LPBYTE)&pMsg, 0xBF, 0x68, sizeof(pMsg));

	char sendbuff[1024];
	memset(sendbuff, 0x00, sizeof(sendbuff));
	int lOfs = sizeof(pMsg);

	pMsg.byCount = 0;

	if(byError != 0)
	{
		pMsg.byResult = byError;
	}

	else
	{
		int nCount = 0;

		for(int i = 0; i < 5; i++)
		{
			ITLRewardList.byRank = this->m_ITL_Winner_RewardList[i].byRank;
			ITLRewardList.bGotReward = this->m_ITL_Winner_RewardList[i].bGotReward;
			ITLRewardList.byEnteredCnt = this->m_ITL_Winner_RewardList[i].byEnteredCnt;
			ITLRewardList.byPoint = this->m_ITL_Winner_RewardList[i].byPoint;
			memcpy(ITLRewardList.szCharName, this->m_ITL_Winner_RewardList[i].szCharName, MAX_ACCOUNT_LEN + 1);
			memcpy(ITLRewardList.szGuildName, this->m_ITL_Winner_RewardList[i].szGuildName, MAX_GUILD_LEN + 1);

			memcpy(&sendbuff[lOfs], &ITLRewardList, sizeof(ITLRewardList));
			lOfs += sizeof(ITLRewardList);
			nCount++;
		}

		pMsg.byCount = nCount;
		pMsg.byResult = 0;
	}

	pMsg.h.sizeH = HIBYTE(lOfs);
	pMsg.h.sizeL = LOBYTE(lOfs);
	memcpy(sendbuff, &pMsg, sizeof(pMsg));

	IOCP.DataSend(aIndex, (LPBYTE)sendbuff, lOfs);
}

// S22 IGC.GameServer_R_dump.exe sub_1404C5E60: original packet values, order and backend routing; complete initialization makes padding/empty result rows deterministic.
void CIllusionTempleLeagueEvent::Renew_ITL_RewardList()
{
	_tagPMSG_REQ_ITL_RENEW_REWARD pMsg{};

	pMsg.h.c = 0xC1;
	pMsg.h.size = sizeof(pMsg);
	pMsg.h.headcode = 0xF0;
	pMsg.h.subcode = 0xA8;
	pMsg.wMapSvrNum = g_MapServerManager.GetMapSvrGroup();

	wsDataCli.DataSend((char*)&pMsg, pMsg.h.size);
}

// S22 IGC.GameServer_R_dump.exe sub_1404C5EB0: original packet values, order and backend routing; complete initialization makes padding/empty result rows deterministic.
void CIllusionTempleLeagueEvent::Get_ITL_RewardList()
{
	_tagPMSG_REQ_ITL_GET_REWARDLIST pMsg{};

	pMsg.h.c = 0xC1;
	pMsg.h.size = sizeof(pMsg);
	pMsg.h.headcode = 0xF0;
	pMsg.h.subcode = 0xA9;
	pMsg.wMapSvrNum = g_MapServerManager.GetMapSvrGroup();

	wsDataCli.DataSend((char*)&pMsg, pMsg.h.size);
}

// S22 IGC.GameServer_R_dump.exe sub_1404C5F00: original packet values, order and backend routing; complete initialization makes padding/empty result rows deterministic.
void CIllusionTempleLeagueEvent::Update_ITL_RewardFlag(char* Name)
{
	_tagPMSG_REQ_ITL_REWARD_GOTRECEIVED pMsg{};

	pMsg.h.c = 0xC1;
	pMsg.h.size = sizeof(pMsg);
	pMsg.h.headcode = 0xF0;
	pMsg.h.subcode = 0xAA;
	memcpy(pMsg.CharName, Name, MAX_ACCOUNT_LEN + 1);

	wsDataCli.DataSend((char*)&pMsg, sizeof(pMsg));
}

// S22 IGC.GameServer_R_dump.exe sub_1404C5F60: keep0/1/2/FF and local one-claim flag; correct original6055 premature guild rejection by finding the actual character row before checking its guild.
BYTE CIllusionTempleLeagueEvent::Check_ITLRewardList(int nUserIndex)
{
	if(ObjectMaxRange(nUserIndex) == FALSE)
	{
		return 0xFF;
	}
	LPOBJ lpUser = &gObj[nUserIndex];
	if(lpUser->Type != OBJ_USER || lpUser->Connected != PLAYER_PLAYING || lpUser->m_PlayerData == NULL)
	{
		return 0xFF;
	}
	for(int i = 0; i < 5; i++)
	{
		if(strcmp(this->m_ITL_Winner_RewardList[i].szCharName, lpUser->Name) != 0)
		{
			continue;
		}
		if(strcmp(this->m_ITL_Winner_RewardList[i].szGuildName, lpUser->m_PlayerData->GuildName) != 0)
		{
			return 2;
		}
		if(this->m_ITL_Winner_RewardList[i].bGotReward)
		{
			return 1;
		}
		this->m_ITL_Winner_RewardList[i].bGotReward = true;
		return 0;
	}
	return 0xFF;
}

// S22 IGC.GameServer_R_dump.exe sub_1404C6070: original12:266 options and2419200-second lifetime, one current actor role.
void CIllusionTempleLeagueEvent::MakeITLRewardItem_CCFWing(int iUserIndex)
{
	if(ObjectMaxRange(iUserIndex) == FALSE)
	{
		return;
	}
	LPOBJ lpUser = &gObj[iUserIndex];
	ItemSerialCreateSend(iUserIndex, lpUser->MapNumber, lpUser->X, lpUser->Y, ITEMGET(12, 266), 0, 0, 0, 1, 4, iUserIndex, 7, 0, 2419200, 0, 0);
	g_Log.Add("[ ITL ][MakeITLRewardItem_CCFWing] Index:%d, Name:%s", iUserIndex, lpUser->Name);
}

void CIllusionTempleLeagueEvent::IncreaseKillCount(int nIndex, BYTE byMapNumber, BYTE byObjectType)
{
	if (!ObjectMaxRange(nIndex))
	{
		return;
	}

	if (!ITL_MAP_RANGE(byMapNumber))
	{
		return;
	}

	if (byObjectType == OBJ_USER)
	{
		this->m_cIllusionTempleLeagueProc[byMapNumber - 98].IncUserKillCount(nIndex);
	}
}

void CIllusionTempleLeagueEvent::ReSetTimeVar()
{
	for (int i = 0; i < 2; i++)
	{
		this->m_cIllusionTempleLeagueProc[i].ResetTimeVariables();
	}
}

// day logic of the market server (dump TimerProcQueue 1011, here WM_MATH_AUTHEN)
void CIllusionTempleLeagueEvent::ITL_TimerProc()
{
	if (wsDataCli.GetConnect() == FALSE || CIllusionTempleLeagueEvent::m_bITL_Event_Enable == false || CIllusionTempleLeagueEvent::m_bITL_INFO_LOAD_ALL == false)
	{
		return;
	}

	BYTE byToday = this->WhatIsTodayTypeOfITL();

	if (CIllusionTempleLeagueEvent::m_bITL_DayFlagChange == true && CIllusionTempleLeagueEvent::m_bITL_EventRun == false &&
		byToday >= ITL_TYPE_LEAGUE && byToday <= ITL_TYPE_REWARD)
	{
		CIllusionTempleLeagueEvent::m_byITLFlagTimer++;
	}

	if (CIllusionTempleLeagueEvent::m_byITLFlagTimer == 10)
	{
		CIllusionTempleLeagueEvent::m_bITL_EventRun = true;
		this->ReSetTimeVar();
		this->IllusionTempleLeague_EventInit();
		CIllusionTempleLeagueEvent::m_bITL_DayFlagChange = false;
		CIllusionTempleLeagueEvent::m_byITLFlagTimer = 0;

		g_Log.Add("[ ITL ][End of Day] Resetting Event ITL_TYPE:%d,Timer:%d", byToday, 0);
	}

	if (byToday == ITL_TYPE_SEMIFINAL && CIllusionTempleLeagueEvent::m_bITL_SemiFinalEnd == true && CIllusionTempleLeagueEvent::m_bITL_SemiFinalEnd_0 == true &&
		CIllusionTempleLeagueEvent::m_bITL_SemiFinalEnd_1 == true && CIllusionTempleLeagueEvent::m_bITL_EventRun == true)
	{
		CIllusionTempleLeagueEvent::m_bITL_EventRun = false;
		g_Log.Add("[ ITL ] All SemiFinals End -> Event OFF");
	}

	if (byToday == ITL_TYPE_FINAL && CIllusionTempleLeagueEvent::m_bITL_FinalEnd == true && CIllusionTempleLeagueEvent::m_bITL_EventRun == true)
	{
		CIllusionTempleLeagueEvent::m_bITL_EventRun = false;
		g_Log.Add("[ ITL ] Final End -> Event OFF");
	}

	if (this->IsRewardRenewDay() == true && CIllusionTempleLeagueEvent::m_bSendOk_RewardRenew == false)
	{
		this->Renew_ITL_RewardList();
		CIllusionTempleLeagueEvent::m_bSendOk_RewardRenew = true;
	}

	if (CIllusionTempleLeagueEvent::m_bSendOk_RewardRenew == true && CIllusionTempleLeagueEvent::m_bSendGetITLRewardList == false)
	{
		this->Get_ITL_RewardList();
		CIllusionTempleLeagueEvent::m_bSendGetITLRewardList = true;
	}

	if (byToday == ITL_TYPE_FINAL && CIllusionTempleLeagueEvent::m_bITL_SemiFinalEnd == false)
	{
		CIllusionTempleLeagueEvent::m_bITL_SemiFinalEnd = true;
	}

	if (byToday == ITL_TYPE_REWARD && CIllusionTempleLeagueEvent::m_bITL_FinalEnd == false)
	{
		CIllusionTempleLeagueEvent::m_bITL_FinalEnd = true;
	}

	if (CIllusionTempleLeagueEvent::m_bITL_SemiFinalEnd == true)
	{
		if (CIllusionTempleLeagueEvent::m_bITL_SemiFinalEnd_Renew == false)
		{
			if (CIllusionTempleLeagueEvent::m_byITLRenewCount == 0)
			{
				CIllusionTempleLeagueEvent::m_byITLRenewCount = 1;
			}

			else if (CIllusionTempleLeagueEvent::m_byITLRenewCount == 1)
			{
				this->GD_ITL_GuildRank_Renew(ITL_TYPE_SEMIFINAL);
				CIllusionTempleLeagueEvent::m_bITL_SemiFinalEnd_Renew = true;
			}
		}

		if (CIllusionTempleLeagueEvent::m_bITL_SemiFinalEnd_Renew == true && CIllusionTempleLeagueEvent::m_bITL_SemiFinalEnd_GetDone == false)
		{
			this->GD_ITL_TournamentRank_Get(ITL_TYPE_SEMIFINAL);
			CIllusionTempleLeagueEvent::m_bITL_SemiFinalEnd_GetDone = true;
		}
	}

	if (CIllusionTempleLeagueEvent::m_bITL_FinalEnd == true)
	{
		if (CIllusionTempleLeagueEvent::m_bITL_FinalEnd_Renew == false)
		{
			this->GD_ITL_GuildRank_Renew(ITL_TYPE_FINAL);
			CIllusionTempleLeagueEvent::m_bITL_FinalEnd_Renew = true;
		}

		if (CIllusionTempleLeagueEvent::m_bITL_FinalEnd_GetDone == false)
		{
			this->GD_ITL_TournamentRank_Get(ITL_TYPE_FINAL);
			CIllusionTempleLeagueEvent::m_bITL_FinalEnd_GetDone = true;
		}
	}

	if (byToday >= ITL_TYPE_LEAGUE && byToday <= ITL_TYPE_REWARD)
	{
		if (this->m_bGuildRankRenew == false)
		{
			this->GD_ITL_GuildRank_Renew(ITL_TYPE_LEAGUE);
			this->m_bGuildRankRenew = true;
		}

		if (this->m_bGuildRankGetDone == false)
		{
			this->GD_ITL_GuildRank_Get();
		}
	}
}

// log date change of the market server (dump TimerProcQueue 1003)
void CIllusionTempleLeagueEvent::ITL_DayChange()
{
	BYTE byToday = this->WhatIsTodayTypeOfITL();

	CIllusionTempleLeagueEvent::m_bITL_EventRun = false;

	if (byToday != ITL_TYPE_NONE)
	{
		CIllusionTempleLeagueEvent::m_bITL_DayFlagChange = true;
		CIllusionTempleLeagueEvent::m_byITLFlagTimer = 0;
		g_Log.Add("[ ITL ][End of Day] Preparing for reset ITLType:%d", byToday);
	}

	else
	{
		g_Log.Add("[ ITL ] Not a ITL Day - disable Event");
		CIllusionTempleLeagueEvent::m_bITL_SemiFinalEnd = false;
		CIllusionTempleLeagueEvent::m_bITL_SemiFinalEnd_Renew = false;
		CIllusionTempleLeagueEvent::m_bITL_SemiFinalEnd_GetDone = false;
		CIllusionTempleLeagueEvent::m_bITL_FinalEnd = false;
		CIllusionTempleLeagueEvent::m_bITL_FinalEnd_Renew = false;
		CIllusionTempleLeagueEvent::m_bITL_FinalEnd_GetDone = false;
		CIllusionTempleLeagueEvent::m_bITL_SemiFinalEnd_0 = false;
		CIllusionTempleLeagueEvent::m_bITL_SemiFinalEnd_1 = false;
		CIllusionTempleLeagueEvent::m_byITLFinalStart = 0;
	}
}

// S22 IGC.GameServer_R_dump.exe sub_140613D40: party identity/storage before reads. Correct original leader-pet lookup613EA7 and strict-greater daily limit613F05; XML MaxPlayerEnter5 permits five, not six.
BYTE CIllusionTempleLeagueEvent::CheckEnterUser(int aIndex, int& iTroubleUser)
{
	iTroubleUser = aIndex;
	if(ObjectMaxRange(aIndex) == FALSE)
	{
		return ITL_ENTER_ERROR_PARTYERROR;
	}
	LPOBJ lpObj = &gObj[aIndex];
	if(lpObj->Type != OBJ_USER || lpObj->Connected != PLAYER_PLAYING || lpObj->m_PlayerData == NULL || lpObj->pInventory == NULL || gParty.IsParty(lpObj->PartyNumber) == FALSE)
	{
		return ITL_ENTER_ERROR_PARTYERROR;
	}

	for(int i = 0; i < MAX_USER_IN_PARTY; i++)
	{
		int iUser = -1;
		int iDbNumber = 0;
		BOOL bResult = gParty.GetIndexUser(lpObj->PartyNumber, i, iUser, iDbNumber);

		iTroubleUser = iUser;

		if(bResult == FALSE)
		{
			return ITL_ENTER_ERROR_PARTYERROR;
		}

		if(ObjectMaxRange(iUser) == false)
		{
			continue;
		}

		LPOBJ lpUser = &gObj[iUser];
		if(lpUser->Type != OBJ_USER || lpUser->Connected != PLAYER_PLAYING || lpUser->m_PlayerData == NULL || lpUser->pInventory == NULL || lpUser->DBNumber != iDbNumber)
		{
			return ITL_ENTER_ERROR_PARTYERROR;
		}

		if(lpUser->MapNumber != MAP_INDEX_LORENMARKET && ITL_MAP_RANGE(lpUser->MapNumber) == FALSE)
		{
			return ITL_ENTER_ERROR_NOTMARKETMAP;
		}

		if(lpUser->m_PlayerData->GuildNumber != lpObj->m_PlayerData->GuildNumber)
		{
			return ITL_ENTER_ERROR_NOPARTYGUILD;
		}

		if(lpUser->PartyNumber != lpObj->PartyNumber)
		{
			return ITL_ENTER_ERROR_PARTYERROR;
		}

		if(lpUser->Level + (g_ConfigRead.calc.NotAddMasterLevelToLevel == true ? 0 : lpUser->m_PlayerData->MasterLevel) < this->m_nEnterLevelLimit) // dump 140613E25
		{
			return ITL_ENTER_ERROR_LEVEL;
		}

		if(this->CheckWearingMOPH(iUser) == TRUE)
		{
			return ITL_ENTER_ERROR_NOCHANGERING;
		}

		if(lpUser->m_IfState.use == 1 && lpUser->m_IfState.type != 12)
		{
			return ITL_ENTER_ERROR_USINGINTERFACE;
		}

		if(lpUser->m_PK_Level >= 4)
		{
			return ITL_ENTER_ERROR_PKMAN;
		}

		if(gObjDuelCheck(lpUser) == TRUE)
		{
			return ITL_ENTER_ERROR_DUELLING;
		}

		if(lpUser->m_PlayerData->lpGuild != NULL && lpUser->m_PlayerData->lpGuild->WarState == 1)
		{
			return ITL_ENTER_ERROR_GUILDWAR;
		}

		int iPetType = lpUser->m_btInvenPetPos < INVENTORY_SIZE ? lpUser->pInventory[lpUser->m_btInvenPetPos].m_Type : -1;

		if(iPetType == ITEMGET(13, 2) || iPetType == ITEMGET(13, 3) || iPetType == ITEMGET(13, 37))
		{
			return ITL_ENTER_ERROR_NORIDING;
		}

		if(this->WhatIsTodayTypeOfITL() == ITL_TYPE_LEAGUE && lpUser->m_byEnterITLUserCount >= this->m_iMaxPlayerEnter)
		{
			g_Log.Add("[ ITL ] index:%d, Name:%s UserCount :%d ", iUser, lpUser->Name, lpUser->m_byEnterITLUserCount);
			return ITL_ENTER_ERROR_USERCOUNTOVER;
		}
	}

	return ITL_ENTER_OK;
}

// S22 IGC.GameServer_R_dump.exe sub_140612F50: original guild selection/calendar/leader consent. Validate current actor, positive guild, assigned rank and initialized internal BF5B; reset consent for this registration.
void CIllusionTempleLeagueEvent::CGReqEnter(int aIndex)
{
	if(ObjectMaxRange(aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	if(lpObj->Type != OBJ_USER || lpObj->Connected != PLAYER_PLAYING || lpObj->m_PlayerData == NULL || lpObj->pInventory == NULL)
	{
		return;
	}
	_ITL_AnswerEnter pResult{};

	PHeadSubSetB((LPBYTE)&pResult, 0xBF, 0x5A, sizeof(pResult));
	memset(pResult.Name, 0, sizeof(pResult.Name));

	if(this->IsCanEnterTiming() == false)
	{
		pResult.bReason = ITL_ENTER_ERROR_NOTTIMING;
		IOCP.DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		return;
	}

	if(lpObj->PartyNumber < 0)
	{
		pResult.bReason = ITL_ENTER_ERROR_NOPARTY;
		IOCP.DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		return;
	}

	if(lpObj->m_PlayerData->GuildNumber <= 0)
	{
		pResult.bReason = ITL_ENTER_ERROR_NOGUILD;
		IOCP.DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		return;
	}

	if(gParty.Isleader(lpObj->PartyNumber, aIndex, lpObj->DBNumber) == FALSE)
	{
		pResult.bReason = ITL_ENTER_ERROR_ONLYPARTYLEADER;
		IOCP.DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		return;
	}

	if(gParty.GetCount(lpObj->PartyNumber) < 5)
	{
		pResult.bReason = ITL_ENTER_ERROR_NEEDFIVE;
		IOCP.DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		return;
	}

	if(gParty.GetPKPartyPenalty(lpObj->PartyNumber) >= 5)
	{
		pResult.bReason = ITL_ENTER_ERROR_PKMAN;
		IOCP.DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		return;
	}

	int iTroubleUser = -1;
	BYTE btResult = this->CheckEnterUser(aIndex, iTroubleUser);

	if(btResult != ITL_ENTER_OK)
	{
		pResult.bReason = btResult;

		if(ObjectMaxRange(iTroubleUser) == true)
		{
			LPOBJ lpTrouble = &gObj[iTroubleUser];
			memcpy(pResult.Name, lpTrouble->Name, sizeof(pResult.Name));
		}

		IOCP.DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);

		if(iTroubleUser != aIndex && ObjectMaxRange(iTroubleUser) == true)
		{
			IOCP.DataSend(iTroubleUser, (LPBYTE)&pResult, pResult.h.size);
		}

		return;
	}

	int iGuildNumber = lpObj->m_PlayerData->GuildNumber;
	int iSameGuildUser = aIndex;
	BYTE btAlready = this->Find_SameGuild_AlreadyEntered(iGuildNumber, iSameGuildUser);

	if(btAlready != ITL_ENTER_OK)
	{
		pResult.bReason = btAlready;
		IOCP.DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		return;
	}

	BYTE byMapNumber = 0xFF;
	BYTE bySlotNum = 0xFF;
	BYTE byITLType = this->m_nITL_TYPE;

	memcpy(pResult.Name, lpObj->Name, sizeof(pResult.Name));

	if(byITLType == ITL_TYPE_LEAGUE)
	{
		if(lpObj->m_bEnterCountLoad == false)
		{
			memset(pResult.Name, 0, sizeof(pResult.Name));
			pResult.bReason = ITL_ENTER_ERROR_INTERNAL;
			IOCP.DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
			return;
		}

		if(lpObj->m_byEnterITLCount >= this->m_iMaxGuildEnter)
		{
			memset(pResult.Name, 0, sizeof(pResult.Name));
			pResult.bReason = ITL_ENTER_ERROR_GUILDCOUNTOVER;
			IOCP.DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
			return;
		}

		byMapNumber = this->Find_EmptySlot(iGuildNumber, bySlotNum);

		if(byMapNumber > 1)
		{
			pResult.bReason = ITL_ENTER_ERROR_FULLSLOT;
			IOCP.DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
			return;
		}
	}

	else if(byITLType == ITL_TYPE_SEMIFINAL)
	{
		BYTE byRank = this->GetMyGuildRankAtTournament(iGuildNumber, lpObj->m_PlayerData->GuildName);

		if(byRank == 0 || byRank > 4)
		{
			g_Log.Add("[ ITL ][No SemiFinal] NAME:%s,Rank:%d", lpObj->Name, byRank);
			pResult.bReason = ITL_ENTER_ERROR_NOSEMIFINAL;
			IOCP.DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
			return;
		}

		if(byRank == this->m_byTournamentRankPos1)
		{
			byMapNumber = 0;
			bySlotNum = 0;
		}

		else if(byRank == this->m_byTournamentRankPos2)
		{
			byMapNumber = 0;
			bySlotNum = 1;
		}

		else if(byRank == this->m_byTournamentRankPos3)
		{
			byMapNumber = 1;
			bySlotNum = 0;
		}

		else if(byRank == this->m_byTournamentRankPos4)
		{
			byMapNumber = 1;
			bySlotNum = 1;
		}

		g_Log.Add("[ ITL ][ Rank Order %d %d %d %d ] Map :%d , Slot :%d ", this->m_byTournamentRankPos1, this->m_byTournamentRankPos2,
				  this->m_byTournamentRankPos3, this->m_byTournamentRankPos4, byMapNumber, bySlotNum);
	}

	else if(byITLType == ITL_TYPE_FINAL)
	{
		BYTE byRank = this->GetFinalTournament(iGuildNumber, lpObj->m_PlayerData->GuildName);

		if(byRank == 0 || byRank > 2)
		{
			g_Log.Add("[ ITL ][No Final] NAME:%s,Rank:%d", lpObj->Name, byRank);
			pResult.bReason = ITL_ENTER_ERROR_NOFINAL;
			IOCP.DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
			return;
		}

		if(byRank == 1)
		{
			byMapNumber = 0;
			bySlotNum = 0;
		}

		else if(byRank == 2)
		{
			byMapNumber = 0;
			bySlotNum = 1;
		}
	}

	else
	{
		return;
	}

	if(byITLType != ITL_TYPE_LEAGUE)
	{
		if(byMapNumber > 1 || this->IsEmptyITLGuildInfo(byMapNumber, bySlotNum) != ITL_ENTER_OK)
		{
			g_Log.Add("[ITL][IsEmptyITLGuildInfo] NAME:%s,G.Name:%s,Map:%d,Slot:%d", lpObj->Name, lpObj->m_PlayerData->GuildName, byMapNumber, bySlotNum);
			pResult.bReason = ITL_ENTER_ERROR_SAMEGUILD;
			IOCP.DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
			return;
		}
	}

	BYTE btUpdate = this->Update_GuildInfo(iGuildNumber, byMapNumber, bySlotNum, lpObj->PartyNumber, byITLType, aIndex);

	if(btUpdate != ITL_ENTER_OK)
	{
		g_Log.Add("[ITL][Update_GuildInfo] ERRORcode:%d,NAME:%s,G.Name:%s", btUpdate, lpObj->Name, lpObj->m_PlayerData->GuildName);
		pResult.bReason = ITL_ENTER_ERROR_INTERNAL;
		IOCP.DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		return;
	}

	gParty.ClearPartyAuthITL(lpObj->PartyNumber);
	for(int i = 0; i < MAX_USER_IN_PARTY; i++)
	{
		int iUser = -1;
		int iDbNumber = 0;

		if(gParty.GetIndexUser(lpObj->PartyNumber, i, iUser, iDbNumber) == FALSE)
		{
			memset(pResult.Name, 0, sizeof(pResult.Name));
			pResult.bReason = ITL_ENTER_ERROR_PARTYERROR;
			IOCP.DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
			return;
		}

		if(ObjectMaxRange(iUser) == false)
		{
			continue;
		}

		if(iUser == aIndex) // the leader agrees by asking
		{
			PMSG_REQ_ACCEPTENTER_ITL pAccept{};
			PHeadSubSetB((LPBYTE)&pAccept, 0xBF, 0x5B, sizeof(pAccept));

			pAccept.byEnterOK = 0;
			this->CGReqAcceptEnter(&pAccept, aIndex, sizeof(pAccept));
		}

		else
		{
			pResult.bReason = ITL_ENTER_OK;
			IOCP.DataSend(iUser, (LPBYTE)&pResult, pResult.h.size);
		}
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1406136E0: original0 consent and five-person gate444/445. Revalidate registration/party, physical frame, current DB identity and gate result; gate owns MapNumber and rejected moves cancel only their row.
void CIllusionTempleLeagueEvent::CGReqAcceptEnter(PMSG_REQ_ACCEPTENTER_ITL* lpMsg, int aIndex, int iSize)
{
	if(lpMsg == NULL || iSize < sizeof(PMSG_REQ_ACCEPTENTER_ITL) || lpMsg->h.c != 0xC1 || lpMsg->h.size < sizeof(PMSG_REQ_ACCEPTENTER_ITL) || lpMsg->h.size > iSize || lpMsg->h.headcode != 0xBF || lpMsg->h.subcode != 0x5B || ObjectMaxRange(aIndex) == FALSE)
	{
		return;
	}
	LPOBJ lpObj = &gObj[aIndex];
	if(lpObj->Type != OBJ_USER || lpObj->Connected != PLAYER_PLAYING || lpObj->m_PlayerData == NULL || lpObj->pInventory == NULL || gParty.IsParty(lpObj->PartyNumber) == FALSE || this->IsCanEnterTiming() == false)
	{
		return;
	}
	int iGuild = lpObj->m_PlayerData->GuildNumber;
	BYTE btTemple = 0xFF;
	BYTE btTeam = 0xFF;
	if(iGuild <= 0 || this->Find_ExistingGuildInfo(iGuild, btTemple, btTeam) != ITL_ENTER_OK || btTemple >= 2 || btTeam >= 2 || this->m_cIllusionTempleLeagueProc[btTemple].m_GuildDataSave[btTeam].nPartyNo != lpObj->PartyNumber)
	{
		return;
	}
	_ITL_AnswerEnter pResult{};
	PHeadSubSetB((LPBYTE)&pResult, 0xBF, 0x5B, sizeof(pResult));
	memcpy(pResult.Name, lpObj->Name, sizeof(pResult.Name));
	if(lpMsg->byEnterOK != 0)
	{
		this->Delete_GuildInfo(iGuild);
		gParty.ClearPartyAuthITL(lpObj->PartyNumber);
		pResult.bReason = ITL_ENTER_ERROR_INTERNAL;
		IOCP.DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		return;
	}
	if(gParty.EnterITL_PartyAuth(lpObj->PartyNumber, aIndex) == FALSE || gParty.AllAgreeEnterITL(lpObj->PartyNumber) == false)
	{
		return;
	}
	int iTrouble = aIndex;
	BYTE btError = this->CheckEnterUser(aIndex, iTrouble);
	if(btError != ITL_ENTER_OK)
	{
		pResult.bReason = btError;
		if(ObjectMaxRange(iTrouble) != FALSE)
		{
			LPOBJ lpTrouble = &gObj[iTrouble];
			memcpy(pResult.Name, lpTrouble->Name, sizeof(pResult.Name));
		}
	}
	for(int i = 0; i < MAX_USER_IN_PARTY; i++)
	{
		int iUser = -1;
		int iDbNumber = 0;
		if(gParty.GetIndexUser(lpObj->PartyNumber, i, iUser, iDbNumber) == FALSE || ObjectMaxRange(iUser) == FALSE)
		{
			continue;
		}
		LPOBJ lpMember = &gObj[iUser];
		if(lpMember->Type != OBJ_USER || lpMember->Connected != PLAYER_PLAYING || lpMember->DBNumber != iDbNumber || lpMember->PartyNumber != lpObj->PartyNumber || lpMember->m_PlayerData == NULL)
		{
			continue;
		}
		if(btError == ITL_ENTER_OK)
		{
			pResult.bReason = ITL_ENTER_ERROR_INTERNAL;
			memcpy(pResult.Name, lpMember->Name, sizeof(pResult.Name));
			if(this->Enter_ITL(iUser, btTemple, btTeam) != FALSE)
			{
				if(gObjMoveGate(iUser, btTemple + 444) != FALSE)
				{
					pResult.bReason = ITL_ENTER_OK;
				}
				else
				{
					this->m_cIllusionTempleLeagueProc[btTemple].LeaveUserIllusionTempleLeague(iUser);
				}
			}
		}
		IOCP.DataSend(iUser, (LPBYTE)&pResult, pResult.h.size);
	}
	gParty.ClearPartyAuthITL(lpObj->PartyNumber);
	if(btError != ITL_ENTER_OK)
	{
		this->Delete_GuildInfo(iGuild);
	}
}

// S22 IGC.GameServer_R_dump.exe sub_140613B20: original UI/day policy; validate connected current SDK actor and storage before use.
void CIllusionTempleLeagueEvent::CGReqSchedule(int aIndex)
{
	if(ObjectMaxRange(aIndex) == false || gObjIsConnected(aIndex) == FALSE || g_ConfigRead.server.GetServerType() != SERVER_MARKET)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	if(lpObj->Type != OBJ_USER || lpObj->Connected != PLAYER_PLAYING || lpObj->m_PlayerData == NULL || lpObj->pInventory == NULL)
	{
		return;
	}

	if(this->WhatIsTodayTypeOfITL() == ITL_TYPE_NONE || CIllusionTempleLeagueEvent::m_bITL_Event_Enable == false ||
	   CIllusionTempleLeagueEvent::m_bITL_EventRun == false)
	{
		GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID, 826), aIndex, 1);
		return;
	}

	if(lpObj->MapNumber != MAP_INDEX_LORENMARKET)
	{
		return;
	}

	this->Send_ITL_Schedule(aIndex);

	if(lpObj->m_bEnterCountLoad == false)
	{
		this->GD_LoadGuildCount(lpObj->m_PlayerData->GuildName, aIndex);
	}
}

// S22 IGC.GameServer_R_dump.exe sub_140613CC0: original UI/day policy; validate connected current SDK actor and storage before use.
void CIllusionTempleLeagueEvent::CGReqGuildLeagueRank(int aIndex)
{
	if(ObjectMaxRange(aIndex) == false || g_ConfigRead.server.GetServerType() != SERVER_MARKET)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	if(lpObj->Type != OBJ_USER || lpObj->Connected != PLAYER_PLAYING || lpObj->m_PlayerData == NULL || lpObj->pInventory == NULL)
	{
		return;
	}

	if(lpObj->MapNumber != MAP_INDEX_LORENMARKET || lpObj->m_bITL_GuildRankInfoSend == true)
	{
		return;
	}

	BYTE byToday = this->WhatIsTodayTypeOfITL();

	if(byToday == ITL_TYPE_NONE || byToday == ITL_TYPE_REWARD)
	{
		return;
	}

	this->Send_ITL_GuildRankInfo(aIndex);
}

// S22 IGC.GameServer_R_dump.exe sub_140613C20: original UI/day policy; validate connected current SDK actor and storage before use.
void CIllusionTempleLeagueEvent::CGReqTournamentRank(int aIndex)
{
	if(ObjectMaxRange(aIndex) == false || g_ConfigRead.server.GetServerType() != SERVER_MARKET)
	{
		return;
	}
	LPOBJ lpObj = &gObj[aIndex];
	if(lpObj->Type != OBJ_USER || lpObj->Connected != PLAYER_PLAYING || lpObj->m_PlayerData == NULL || lpObj->pInventory == NULL)
	{
		return;
	}

	if(lpObj->MapNumber != MAP_INDEX_LORENMARKET)
	{
		return;
	}

	BYTE byToday = this->WhatIsTodayTypeOfITL();

	this->Send_ITL_Tournament(aIndex, (byToday == ITL_TYPE_NONE || byToday == ITL_TYPE_LEAGUE) ? TRUE : FALSE);
}

// S22 IGC.GameServer_R_dump.exe sub_140613F90: same BF5B error contract. Bound optional pet, check room timing before Add and undo this party addition when the owner rejects reentry/gate.
void CIllusionTempleLeagueEvent::CGReqReEnter(int aIndex)
{
	if(ObjectMaxRange(aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	if(lpObj->Type != OBJ_USER || lpObj->Connected != PLAYER_PLAYING || lpObj->m_PlayerData == NULL || lpObj->pInventory == NULL)
	{
		return;
	}

	if(lpObj->Type != OBJ_USER || lpObj->Connected <= PLAYER_LOGGED || g_ConfigRead.server.GetServerType() != SERVER_MARKET)
	{
		return;
	}

	PMSG_ANS_ITL_RESULT pMsg{};
	BYTE btResult = ITL_ENTER_OK;
	int iPetType = lpObj->m_btInvenPetPos < INVENTORY_SIZE ? lpObj->pInventory[lpObj->m_btInvenPetPos].m_Type : -1;

	PHeadSubSetB((LPBYTE)&pMsg, 0xBF, 0x5B, sizeof(pMsg));

	if(lpObj->MapNumber != MAP_INDEX_LORENMARKET)
	{
		btResult = ITL_ENTER_ERROR_NOTMARKETMAP;
	}

	else if(lpObj->Level + lpObj->m_PlayerData->MasterLevel < this->m_nEnterLevelLimit)
	{
		btResult = ITL_ENTER_ERROR_LEVEL;
	}

	else if(this->CheckWearingMOPH(aIndex) == TRUE)
	{
		btResult = ITL_ENTER_ERROR_NOCHANGERING;
	}

	else if(lpObj->m_IfState.use == 1 && lpObj->m_IfState.type != 12)
	{
		btResult = ITL_ENTER_ERROR_USINGINTERFACE;
	}

	else if(lpObj->m_PK_Level >= 4)
	{
		btResult = ITL_ENTER_ERROR_PKMAN;
	}

	else if(gObjDuelCheck(lpObj) == TRUE)
	{
		btResult = ITL_ENTER_ERROR_DUELLING;
	}

	else if(lpObj->m_PlayerData->lpGuild != NULL && lpObj->m_PlayerData->lpGuild->WarState == 1)
	{
		btResult = ITL_ENTER_ERROR_GUILDWAR;
	}

	else if(iPetType == ITEMGET(13, 2) || iPetType == ITEMGET(13, 3) || iPetType == ITEMGET(13, 37))
	{
		btResult = ITL_ENTER_ERROR_NORIDING;
	}

	if(btResult != ITL_ENTER_OK)
	{
		g_Log.Add("[ITL][CGReq_ITL_ReEnter][FAIL] NAME:%s,reason:%d", lpObj->Name, btResult);
		pMsg.byResult = btResult;
		IOCP.DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
		return;
	}

	if(lpObj->m_PlayerData->m_bPStoreOpen == true)
	{
		g_PersonalStore.CloseStore(aIndex);
	}

	BYTE byMapIndex = 0xFF;
	BYTE byArrayIndex = this->Find_AlreadyEnteredUser(lpObj->Name, byMapIndex);

	if(byMapIndex > 1 || byArrayIndex >= 10)
	{
		g_Log.Add("[ITL][CGReq_ITL_ReEnter][FAIL] NAME:%s,MapNum:%d, ArrNum:%d", lpObj->Name, byMapIndex, byArrayIndex);
		pMsg.byResult = ITL_ENTER_ERROR_REENTER_CANNOTFIND;
		IOCP.DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
		return;
	}

	BYTE byTeamIndex = 0xFF;
	int iPartyNumber = -1;
	BYTE btFind = this->Find_MyPartyAndGuildInfo(byMapIndex, byArrayIndex, lpObj->m_PlayerData->GuildNumber, byTeamIndex, iPartyNumber);

	if(btFind >= 2)
	{
		g_Log.Add("[ITL][CGReq_ITL_ReEnter][FAIL] NAME:%s,MapNum:%d, ArrNum:%d,ITLMap_index:%d", lpObj->Name, byMapIndex, byArrayIndex, btFind);
		pMsg.byResult = ITL_ENTER_ERROR_REENTER_CANNOTFIND;
		IOCP.DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
		return;
	}

	BYTE byNowState = 0xFF;
	if(this->CheckCanReEnterTiming(byMapIndex, byNowState) != ITL_ENTER_OK)
	{
		pMsg.byResult = ITL_ENTER_ERROR_REENTER_NOTIMING;
		IOCP.DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
		return;
	}
	if(gParty.IsParty(iPartyNumber) == FALSE || lpObj->PartyNumber >= 0)
	{
		pMsg.byResult = ITL_ENTER_ERROR_REENTER_PARTYERROR;
		IOCP.DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
		return;
	}

	if(gParty.Add(iPartyNumber, aIndex, lpObj->DBNumber, lpObj->Level) == -1)
	{
		g_Log.Add("[ITL][CGReq_ITL_ReEnter][FAIL] NAME:%s,PartyAddFail:%d, nPartyIndex:%d", lpObj->Name, -1, iPartyNumber);
		pMsg.byResult = ITL_ENTER_ERROR_REENTER_PARTYERROR;
		IOCP.DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
		return;
	}

	lpObj->PartyNumber = iPartyNumber;
	GSProtocol.CGPartyListAll(iPartyNumber);

	if(this->ReEnterITL(aIndex, byMapIndex, lpObj->m_PlayerData->GuildNumber, iPartyNumber, byArrayIndex, byNowState, byTeamIndex) == FALSE)
	{
		gParty.Delete(iPartyNumber, aIndex, lpObj->DBNumber);
		lpObj->PartyNumber = -1;
		GDReqDeletePartyUser(aIndex, lpObj->Name, 0);
		GSProtocol.CGPartyListAll(iPartyNumber);
		pMsg.byResult = ITL_ENTER_ERROR_REENTER_CANNOTFIND;
	}
	else
	{
		pMsg.byResult = ITL_ENTER_OK;
	}

	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
}

// S22 IGC.GameServer_R_dump.exe sub_1406143C0: same skill618..621 wire, with physical BF67 length before the first field read.
void CIllusionTempleLeagueEvent::CGReqUseSkill(PMSG_REQ_ITL_USE_MAGIC* lpMsg, int aIndex, int iSize)
{
	if(lpMsg == NULL || iSize < sizeof(PMSG_REQ_ITL_USE_MAGIC) || lpMsg->h.c != 0xC1 || lpMsg->h.size < sizeof(PMSG_REQ_ITL_USE_MAGIC) || lpMsg->h.size > iSize || lpMsg->h.headcode != 0xBF || lpMsg->h.subcode != 0x67 || ObjectMaxRange(aIndex) == FALSE)
	{
		return;
	}

	WORD wSkill = MAKE_NUMBERW(lpMsg->MagicNumberH, lpMsg->MagicNumberL);
	int iTarget = MAKE_NUMBERW(lpMsg->TargetIndexH, lpMsg->TargetIndexL);

	this->ITL_UseSkill(aIndex, wSkill, iTarget, lpMsg->btDis);
}

// S22 IGC.GameServer_R_dump.exe sub_140614480: original UI/day policy; validate connected current SDK actor and storage before use.
void CIllusionTempleLeagueEvent::CGReqRewardList(int aIndex)
{
	if(ObjectMaxRange(aIndex) == false)
	{
		return;
	}
	LPOBJ lpObj = &gObj[aIndex];
	if(lpObj->Type != OBJ_USER || lpObj->Connected != PLAYER_PLAYING || lpObj->m_PlayerData == NULL || lpObj->pInventory == NULL)
	{
		return;
	}

	BYTE byError = 1;

	if(this->IsRewardDay() == true)
	{
		byError = (CIllusionTempleLeagueEvent::m_bLoadOk_RewardList == true) ? 0 : 2;
	}

	this->Send_RewardList(aIndex, byError);
}

// S22 IGC.GameServer_R_dump.exe sub_1406146E0: original claim/mark/create order; require actual reward day/current user, initialize response. Durable claim ACK/atomicity is unchanged and not claimed.
void CIllusionTempleLeagueEvent::CGReqGetReward(int aIndex)
{
	if(ObjectMaxRange(aIndex) == false || gObjIsConnected(aIndex) == FALSE || CIllusionTempleLeagueEvent::m_bLoadOk_RewardList == false ||
	   g_ConfigRead.server.GetServerType() != SERVER_MARKET)
	{
		return;
	}

	LPOBJ lpUser = &gObj[aIndex];
	if(lpUser->Type != OBJ_USER || lpUser->Connected != PLAYER_PLAYING || lpUser->m_PlayerData == NULL || this->IsRewardDay() == false)
	{
		return;
	}
	PMSG_ANS_ITL_RESULT pMsg{};
	PHeadSubSetB((LPBYTE)&pMsg, 0xBF, 0x69, sizeof(pMsg));

	BYTE byResult = this->Check_ITLRewardList(aIndex);

	if(byResult == 0)
	{
		this->Update_ITL_RewardFlag(lpUser->Name);
		this->MakeITLRewardItem_CCFWing(aIndex);
		g_Log.Add("[CGReq_ITLGetReward] SUCCESS NAME:%s", lpUser->Name);
	}

	pMsg.byResult = byResult;
	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);

	g_Log.Add("[CGReq_ITLGetReward] NAME:%s, RETURN:%d", lpUser->Name, byResult);
}

// SDK dispatch for S22 DS sub_1400270B0/27260/274F0/27610/277F0/278A0
// and GS sub_1404C4FA0/5510/54A0/5260/5440/5110. Physical C1/C2
// length reaches the existing receivers before count/index fields are read.
void CIllusionTempleLeagueEvent::DGProtocol(LPBYTE aRecv, int iSize)
{
	if(aRecv == NULL || iSize < sizeof(PBMSG_HEAD2))
	{
		return;
	}
	if(aRecv[0] == 0xC1)
	{
		int iLength = aRecv[1];
		if(aRecv[2] != 0x7E || iLength < sizeof(PBMSG_HEAD2) || iLength > iSize)
		{
			return;
		}
		switch(aRecv[3])
		{
		case 0x04:
			if(iLength >= sizeof(_tagPMSG_ANS_ITL_GUILDCOUNTANS))
			{
				this->DG_ITL_GuildCount((_tagPMSG_ANS_ITL_GUILDCOUNTANS*)aRecv);
			}
			break;
		case 0x05:
			if(iLength >= sizeof(_tagPMSG_ANS_ITL_USERCOUNTANS))
			{
				this->DG_ITL_UserCount((_tagPMSG_ANS_ITL_USERCOUNTANS*)aRecv);
			}
			break;
		case 0x0A:
			this->DG_ITL_Relay((SDHP_ITL_RELAY*)aRecv, iLength);
			break;
		}
	}
	else if(aRecv[0] == 0xC2)
	{
		if(iSize < sizeof(PWMSG_HEAD2))
		{
			return;
		}
		int iLength = MAKE_NUMBERW(aRecv[1], aRecv[2]);
		if(aRecv[3] != 0x7E || iLength < sizeof(PWMSG_HEAD2) || iLength > iSize)
		{
			return;
		}
		switch(aRecv[4])
		{
		case 0x01:
			this->DG_ITL_GuildLeagueRank_Get((_tagPMSG_ANS_ITL_GUILDRANK*)aRecv, iLength);
			break;
		case 0x02:
			this->DG_ITL_Tournament_Get((_tagPMSG_ANS_ITL_GUILDRANK*)aRecv, iLength);
			break;
		case 0x09:
			this->DG_ITL_RewardList_Get((_tagPMSG_ANS_ITL_REWARDLIST*)aRecv, iLength);
			break;
		}
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1404C4F00: preserve F0FD relay; a C1 outer size is at most255 and packet relay requires a complete inner C1 prefix.
void CIllusionTempleLeagueEvent::GD_ITL_Relay(LPBYTE lpPacket, BYTE btType)
{
	BYTE btBuf[256]{};
	SDHP_ITL_RELAY pMsg{};
	int iPacketSize = (lpPacket != NULL) ? lpPacket[1] : 0;

	if(sizeof(pMsg) + iPacketSize > 255 || (btType == ITL_RELAY_PACKET && (lpPacket == NULL || lpPacket[0] != 0xC1 || iPacketSize < sizeof(PBMSG_HEAD))))
	{
		return;
	}

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xF0, 0xFD, sizeof(pMsg) + iPacketSize);
	pMsg.btType = btType;

	memcpy(btBuf, &pMsg, sizeof(pMsg));

	if(iPacketSize > 0)
	{
		memcpy(&btBuf[sizeof(pMsg)], lpPacket, iPacketSize);
	}

	wsDataCli.DataSend((char*)btBuf, sizeof(pMsg) + iPacketSize);
}

// S22 IGC.GameServer_R_dump.exe sub_1404C5110: same market92/type14 and C1 client notice recipients; bounded outer/inner payload before fanout, each actor bound once.
void CIllusionTempleLeagueEvent::DG_ITL_Relay(SDHP_ITL_RELAY* lpMsg, int iSize)
{
	if(lpMsg == NULL || iSize < sizeof(SDHP_ITL_RELAY) || lpMsg->h.size < sizeof(SDHP_ITL_RELAY) || lpMsg->h.size > iSize)
	{
		return;
	}

	if(lpMsg->btType == ITL_RELAY_BEFORE_READY)
	{
		PMSG_SET_DEVILSQUARE pMsg{};

		PHeadSetB((LPBYTE)&pMsg, 0x92, sizeof(pMsg));
		pMsg.Type = 14;

		for(int n = g_ConfigRead.server.GetObjectStartUserIndex(); n < g_ConfigRead.server.GetObjectMax(); n++)
		{
			LPOBJ lpUser = &gObj[n];
			if(lpUser->Connected == PLAYER_PLAYING && lpUser->Type == OBJ_USER && lpUser->MapNumber == MAP_INDEX_LORENMARKET)
			{
				IOCP.DataSend(n, (LPBYTE)&pMsg, pMsg.h.size);
			}
		}
	}

	else if(lpMsg->btType == ITL_RELAY_PACKET)
	{
		LPBYTE lpPacket = (LPBYTE)lpMsg + sizeof(SDHP_ITL_RELAY);

		if(lpMsg->h.size < sizeof(SDHP_ITL_RELAY) + sizeof(PBMSG_HEAD) || lpPacket[0] != 0xC1 || lpPacket[1] < sizeof(PBMSG_HEAD) || lpPacket[1] > lpMsg->h.size - sizeof(SDHP_ITL_RELAY))
		{
			return;
		}

		for(int n = g_ConfigRead.server.GetObjectStartUserIndex(); n < g_ConfigRead.server.GetObjectMax(); n++)
		{
			LPOBJ lpUser = &gObj[n];
			if(lpUser->Connected == PLAYER_PLAYING && lpUser->Type == OBJ_USER)
			{
				IOCP.DataSend(n, lpPacket, lpPacket[1]);
			}
		}
	}
}

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

