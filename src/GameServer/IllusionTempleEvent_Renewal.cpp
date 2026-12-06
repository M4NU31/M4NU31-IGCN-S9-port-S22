//////////////////////////////////////////////////////////////////////
// IllusionTempleEvent_Renewal.cpp
#include "stdafx.h"
#include "IllusionTempleEvent_Renewal.h"
#include "configread.h"
#include "TLog.h"
#include "GameMain.h"

CIllusionTempleEvent_Renewal g_IT_Event;

// Local SDK initialization for S22 IGC.GameServer_R_dump.exe sub_1404C0C70/
// sub_1404C11A0. Parse flags and empty arrays do not depend on static zero-fill.
CIllusionTempleEvent_Renewal::CIllusionTempleEvent_Renewal()
{
	this->m_nMirageIndex = -1;
	this->m_bITR_Event = false;
	this->m_bNpcLoaded = false;
	this->m_bMonsterLoaded = false;
	this->m_bScriptLoaded = false;
	this->m_iITR_NPCCount = 0;
	this->m_iITR_MonsterCount = 0;
	this->m_iEntryLevelCount = 0;
	this->m_nITROpenTime = 0;
	this->m_nITRReadyTime = 0;
	this->m_nITRPlayTime = 0;
	this->m_nITREndTime = 0;
	this->m_iITR_MinUserInParty = 0;
	this->m_iITR_StatueSpawnRateReductionPerPoint = 10;
	this->m_bITR_SaveRankingPoint = false;
	this->m_bITR_AlternativeMode = false;
	this->m_iITR_WinContributeReward = 0;
	this->m_bITR_SpawnMonster = false;
	this->m_bITR_RequireInvitation = false;
	memset(this->m_iEntryMinLevel, 0, sizeof(this->m_iEntryMinLevel));
	memset(this->m_iEntryMaxLevel, 0, sizeof(this->m_iEntryMaxLevel));
	memset(this->m_ITR_NPC, 0, sizeof(this->m_ITR_NPC));
	memset(this->m_ITR_Monster, 0, sizeof(this->m_ITR_Monster));
}

CIllusionTempleEvent_Renewal::~CIllusionTempleEvent_Renewal()
{
}

// S22 IGC.GameServer_R_dump.exe sub_1404C0C70: initialize/reset SDK owners and NPCs only after all required loads; a disabled/failed reload closes the previous rooms.
int CIllusionTempleEvent_Renewal::ITR_EventInit()
{
	if(g_ConfigRead.server.GetStateFromEventTable(g_ConfigRead.server.GetServerType(), EV_TABLE_IT) == false || this->m_bScriptLoaded == false || this->m_bNpcLoaded == false || this->m_bMonsterLoaded == false || this->IsEventEnable() == false)
	{
		this->SetEventEnable(false);
		for(int i = 0; i < 6; i++)
		{
			this->m_cITR_Proc[i].ITR_ProcessInit(i);
		}
		return FALSE;
	}

	for(int i = 0; i < 6; i++)
	{
		this->m_cITR_Proc[i].ITR_ProcessInit(i);
	}

	this->ITR_NPC_Add();
	return TRUE;
}

int CIllusionTempleEvent_Renewal::Load_ITR_EventInfo()
{
	this->Load_ITR_NPC_Position(g_ConfigRead.GetPath("\\Events\\IllusionTemple_Renewal\\IllusionTemple_Renewal_NPC.xml"));
	this->Load_ITR_Script(g_ConfigRead.GetPath("\\Events\\IllusionTemple_Renewal\\IllusionTemple_Renewal.xml"));
	this->Load_ITR_Monster_Position(g_ConfigRead.GetPath("\\Events\\IllusionTemple_Renewal\\IllusionTemple_Renewal_Monster.xml"));

	return TRUE;
}

// S22 IGC.GameServer_R_dump.exe sub_1404C0D60: original capped XML records. Clear stale data and publish parse success only after a valid root.
void CIllusionTempleEvent_Renewal::Load_ITR_NPC_Position(char* filename)
{
	this->m_bNpcLoaded = false;
	this->m_iITR_NPCCount = 0;
	memset(this->m_ITR_NPC, 0, sizeof(this->m_ITR_NPC));
	if(g_ConfigRead.server.GetStateFromEventTable(g_ConfigRead.server.GetServerType(), EV_TABLE_IT) == false)
	{
		return;
	}

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(filename);

	if(res.status != pugi::status_ok)
	{
		g_Log.MsgBox("[ ITR ] IllusionTemple_Renewal_NPC.xml File Load Fail %s (%s)", filename, res.description()); // dump 1404C0D60 text
		return;
	}

	pugi::xml_node main = file.child("IllusionTempleRenewal");
	if(main.empty())
	{
		return;
	}
	int nCount = 0;

	// dump 1404C0F1A: at most 55 entries (the port wrote past the array with a longer file)
	for(pugi::xml_node npc = main.child("NPC"); npc && nCount < MAX_ITR_NPC_POSITION; npc = npc.next_sibling())
	{
		this->m_ITR_NPC[nCount].wNpcType = npc.attribute("Index").as_int();
		this->m_ITR_NPC[nCount].wMapNumber = npc.attribute("MapNumber").as_int();
		this->m_ITR_NPC[nCount].byDistance = npc.attribute("Distance").as_int();
		this->m_ITR_NPC[nCount].byX = npc.attribute("StartX").as_int();
		this->m_ITR_NPC[nCount].byY = npc.attribute("StartY").as_int();
		this->m_ITR_NPC[nCount].byDir = npc.attribute("Dir").as_int();

		nCount++;
	}

	this->m_iITR_NPCCount = nCount;
	this->m_bNpcLoaded = true;
}

// S22 IGC.GameServer_R_dump.exe sub_1404C11A0: S22 Schedule and five entry-level rows; no legacy EventSchedule fallback or stale arrays on failed reload.
void CIllusionTempleEvent_Renewal::Load_ITR_Script(char* filename)
{
	this->m_bScriptLoaded = false;
	this->SetEventEnable(false);
	this->m_iEntryLevelCount = 0;
	memset(this->m_iEntryMinLevel, 0, sizeof(this->m_iEntryMinLevel));
	memset(this->m_iEntryMaxLevel, 0, sizeof(this->m_iEntryMaxLevel));
	this->m_lstALLITR_TIME.clear();

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(filename);

	if(res.status != pugi::status_ok)
	{
		g_Log.MsgBox("[Illusion Temple] Info file Load Fail [%s] [%s]", filename, res.description());
		return;
	}

	pugi::xml_node itr = file.child("IllusionTempleRenewal");
	if(itr.empty())
	{
		return;
	}
	pugi::xml_node time = itr.child("Time");
	pugi::xml_node schedule = itr.child("Schedule"); // S22 (9.5: EventSchedule)

	this->SetEventEnable(g_ConfigRead.server.GetStateFromEventTable(g_ConfigRead.server.GetServerType(), EV_TABLE_IT) == true ? itr.attribute("Enable").as_bool() : false);

	if(g_ConfigRead.server.GetServerEventType() == SERVER_EVENT_SPEEDSERVER) // dump 1404C11A0: no ITR on a SpeedServer
	{
		this->SetEventEnable(false);
	}
	this->m_iITR_MinUserInParty = itr.attribute("MinUserInParty").as_int();
	this->m_iITR_StatueSpawnRateReductionPerPoint = itr.attribute("StatueSpawnRateReductionPerPoint").as_int(10);
	this->m_bITR_SaveRankingPoint = itr.attribute("SaveRankingPoint").as_bool();
	this->m_bITR_AlternativeMode = itr.attribute("AlternativeMode").as_bool();
	this->m_bITR_SpawnMonster = itr.attribute("SpawnMonster").as_bool();
	this->m_bITR_RequireInvitation = itr.attribute("RequireInvitation").as_bool();

	this->m_iITR_WinContributeReward = itr.attribute("WinContributeReward").as_int(0);

	this->m_iEntryLevelCount = 0;

	for(pugi::xml_node temple = itr.child("EntryLevel").child("Temple"); temple; temple = temple.next_sibling("Temple"))
	{
		int iTemple = temple.attribute("Level").as_int(-1);

		if(iTemple >= 0 && iTemple < 5)
		{
			this->m_iEntryMinLevel[iTemple] = EventReadEntryLevel(temple, "MinLevel", 820);
			this->m_iEntryMaxLevel[iTemple] = EventReadEntryLevel(temple, "MaxLevel", 820); // S22 defaults of the dump loader (as_int 820, 1404C179B)
			this->m_iEntryLevelCount = max(this->m_iEntryLevelCount, iTemple + 1);
		}
	}

	this->m_nITROpenTime = time.attribute("StartIn").as_int();
	this->m_nITRReadyTime = time.attribute("WaitingArea").as_int();
	this->m_nITRPlayTime = time.attribute("Duration").as_int();
	this->m_nITREndTime = time.attribute("TownSpawn").as_int();

	_ITR_STARTTIME startTime;

	for(pugi::xml_node start = schedule.child("Start"); start; start = start.next_sibling())
	{
		startTime.nHour = start.attribute("Hour").as_int();
		startTime.nMin = start.attribute("Minute").as_int();
		EventScheduleReadDate(start, startTime.Date);

		this->m_lstALLITR_TIME.push_back(startTime);
	}
	this->m_bScriptLoaded = true;
}

// S22 IGC.GameServer_R_dump.exe sub_1404C0C70 (ITR_EventInit 1404C0CD5 / 1404C0CDD): the NPCs, then the monsters, go to their temple
void CIllusionTempleEvent_Renewal::ITR_NPC_Add()
{
	this->AddNpcPosNum();
	this->AddMonsterPosNum();
}

// S22 IGC.GameServer_R_dump.exe sub_1404C18D0: five running temples receive one common QWORD tick; retain sync policy and market-server owner.
void CIllusionTempleEvent_Renewal::ITR_Run()
{
	if(g_IT_Event.IsEventEnable() == false)
	{
		return;
	}

	INT64 nCurTime = GetTickCount64();
	bool bCheckSync = false;

	if(this->m_cITR_Proc[0].GetRealRemainTimeMin() == 10 &&
	   this->m_cITR_Proc[0].GetAllCheckSync() == false)
	{
		bCheckSync = true;
		this->m_cITR_Proc[0].SetAllCheckSync();
	}

	for(int i = 0; i < 5; i++) // dump 1404C192A
	{
		if(bCheckSync == TRUE)
		{
			this->m_cITR_Proc[i].CheckSync();
		}

		this->m_cITR_Proc[i].Proc_ITR(nCurTime);
	}
}

// dump 1404C1970: maps 45..49 only
void CIllusionTempleEvent_Renewal::SetRelicsInventoryPos(BYTE btMapNumber, int aIndex, BYTE btPos)
{
	if (btMapNumber < 45 || btMapNumber > 49)
	{
		return;
	}

	this->m_cITR_Proc[btMapNumber - 45].SetRelicsInventoryPos(aIndex, btPos);
}

void CIllusionTempleEvent_Renewal::SendRelicsUserInfo(OBJECTSTRUCT* lpObj)
{
	if (lpObj->MapNumber < MAP_INDEX_ILLUSIONTEMPLE1 || lpObj->MapNumber > MAP_INDEX_ILLUSIONTEMPLE1 + 4)	// dump 1404C19B0: the 5 temples 45..49
	{
		return;
	}

	this->m_cITR_Proc[lpObj->MapNumber - 45].SendRelicsUserInfo(lpObj, 0);
}

// S22 IGC.GameServer_R_dump.exe sub_1404C19E0: admit only the five running S22 temples and a valid current player; retain original state reply and party routing.
BOOL CIllusionTempleEvent_Renewal::Enter_ITR(int aIndex, BYTE byTempleIndex, BYTE bySlotNum)
{
	if(g_IT_Event.IsEventEnable() == false)
	{
		return FALSE;
	}

	if(byTempleIndex >= 5 || ObjectMaxRange(aIndex) == FALSE)
	{
		return FALSE;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if(lpObj->Type != OBJ_USER || lpObj->Connected != PLAYER_PLAYING || lpObj->m_PlayerData == NULL)
	{
		return FALSE;
	}

	if(this->m_cITR_Proc[byTempleIndex].EnterUserIllusionTemple(aIndex, byTempleIndex, lpObj->PartyNumber) == TRUE)
	{
		g_Log.Add("[ ITR ] ITR index:(%d) EnterUser: (%s)(%s) class:%d",
				  byTempleIndex + 1, lpObj->AccountID, lpObj->Name, lpObj->m_PlayerData->DbClass);

		this->m_cITR_Proc[byTempleIndex].SendIllusionTempleState(0, lpObj->m_Index);

		return TRUE;
	}

	else
	{
		g_Log.Add("[ ITR ] ITR index:(%d) EnterUser FAIL: (%s)(%s) class:%d",
				  byTempleIndex + 1, lpObj->AccountID, lpObj->Name, lpObj->m_PlayerData->DbClass);

		return FALSE;
	}
}

// Local SDK boundary for S22 IGC.GameServer_R_dump.exe sub_1404C1B30/
// sub_1404C1AE0/sub_1404C2340: preserve dispatch, with the original five
// active maps checked before the process-array subscript.
int CIllusionTempleEvent_Renewal::Leave_ITR(int aIndex, BYTE btMapNumber)
{
	if(btMapNumber < MAP_INDEX_ILLUSIONTEMPLE1 || btMapNumber > MAP_INDEX_ILLUSIONTEMPLE5)
	{
		return FALSE;
	}

	this->m_cITR_Proc[btMapNumber - 45].LeaveUserIllusionTemple(aIndex);
	return TRUE;
}

// Local SDK boundary for S22 IGC.GameServer_R_dump.exe sub_1404C1B30/
// sub_1404C1AE0/sub_1404C2340: preserve dispatch, with the original five
// active maps checked before the process-array subscript.
void CIllusionTempleEvent_Renewal::ActRelicsGetOrRegister(OBJECTSTRUCT* lpNpc, OBJECTSTRUCT* lpObj, BYTE byMapNumber, BYTE byPrePacket, BYTE byAct, WORD wNpcType)
{
	if(byMapNumber < MAP_INDEX_ILLUSIONTEMPLE1 || byMapNumber > MAP_INDEX_ILLUSIONTEMPLE5)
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
						this->m_cITR_Proc[byMapNumber - 45].RegisterRelics(lpNpc, lpObj);
					}
				}
			}

			else
			{
				this->m_cITR_Proc[byMapNumber - 45].Check_RegisterRelics(lpNpc, lpObj);
			}
		}

		else
		{
			this->m_cITR_Proc[byMapNumber - 45].GetRelics(lpNpc, lpObj, wNpcType);
		}
	}

	else
	{
		this->m_cITR_Proc[byMapNumber - 45].Check_GetRelics(lpNpc, lpObj, wNpcType);
	}
}

// Local SDK boundary for S22 IGC.GameServer_R_dump.exe sub_1404C1B30/
// sub_1404C1AE0/sub_1404C2340: preserve dispatch, with the original five
// active maps checked before the process-array subscript.
void CIllusionTempleEvent_Renewal::CancleStoneState(WORD wNpcType, BYTE byState, BYTE mapnumber)
{
	if(mapnumber < MAP_INDEX_ILLUSIONTEMPLE1 || mapnumber > MAP_INDEX_ILLUSIONTEMPLE5)
	{
		return;
	}

	if(this->m_cITR_Proc[mapnumber - 45].GetIllusionTempleState() == 2)
	{
		this->m_cITR_Proc[mapnumber - 45].CancleStoneStateProcess(wNpcType, byState);
	}
}

// Local SDK boundary for S22 IGC.GameServer_R_dump.exe sub_1404C1B30/
// sub_1404C1AE0/sub_1404C2340: preserve dispatch, with the original five
// active maps checked before the process-array subscript.
void CIllusionTempleEvent_Renewal::DropRelicsItem(BYTE btMapNumber, int nIndex)
{
	if(btMapNumber < MAP_INDEX_ILLUSIONTEMPLE1 || btMapNumber > MAP_INDEX_ILLUSIONTEMPLE5)
	{
		return;
	}

	this->m_cITR_Proc[btMapNumber - 45].DropRelicsItem(nIndex, 1);
}

// Local SDK map boundary around S22 IGC.GameServer_R_dump.exe
// sub_1404C1970/sub_1404CF3A0/sub_1404D49D0: only maps45..49 own a
// Renewal process; reject a missing actor before subtracting the map base.
BYTE CIllusionTempleEvent_Renewal::GetIllusionTempleState(BYTE btMapNumber)
{
	if(btMapNumber < MAP_INDEX_ILLUSIONTEMPLE1 || btMapNumber > MAP_INDEX_ILLUSIONTEMPLE5)
	{
		return 0xFF;
	}
	return this->m_cITR_Proc[btMapNumber - 45].GetIllusionTempleState();
}

// S22 IGC.GameServer_R_dump.exe sub_1404C1CA0: validated45..49 config maps before routing into each original process. Keep loaded-entry caps and order.
void CIllusionTempleEvent_Renewal::AddNpcPosNum()
{
	for(int i = 0; i < 6; i++)
	{
		this->m_cITR_Proc[i].ResetITRNpcInfo();
	}

	for(int i = 0; i < this->m_iITR_NPCCount; i++)
	{
		if(this->m_ITR_NPC[i].wMapNumber < MAP_INDEX_ILLUSIONTEMPLE1 || this->m_ITR_NPC[i].wMapNumber > MAP_INDEX_ILLUSIONTEMPLE5)
		{
			g_Log.MsgBox("[ ITR ] Npc has Wrong Map Number (%d)", this->m_ITR_NPC[i].wMapNumber);
			return;
		}

		this->m_cITR_Proc[this->m_ITR_NPC[i].wMapNumber - 45].AddITRNpcInfo(
			this->m_ITR_NPC[i].wNpcType,
			this->m_ITR_NPC[i].wMapNumber,
			this->m_ITR_NPC[i].byDistance,
			this->m_ITR_NPC[i].byX,
			this->m_ITR_NPC[i].byY,
			this->m_ITR_NPC[i].byDir);
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1404C1D70: validated45..49 config maps before routing into each original process. Keep loaded-entry caps and order.
void CIllusionTempleEvent_Renewal::AddMonsterPosNum()
{
	int iTempleMonsterCount[5];
	int iCount = 0;

	memset(iTempleMonsterCount, 0, sizeof(iTempleMonsterCount));

	for(int i = 0; i < this->m_iITR_MonsterCount; i++)
	{
		ITR_NPC_POSITION* lpPosition = &this->m_ITR_Monster[i];

		if(lpPosition->wMapNumber < MAP_INDEX_ILLUSIONTEMPLE1 || lpPosition->wMapNumber > MAP_INDEX_ILLUSIONTEMPLE5)
		{
			g_Log.MsgBox("[ ITR ] Monster has Wrong Map Number (%d)", lpPosition->wMapNumber);
			break;
		}

		int iTemple = lpPosition->wMapNumber - MAP_INDEX_ILLUSIONTEMPLE1;

		if(iTempleMonsterCount[iTemple] >= MAX_ITR_TEMPLE_MONSTER)
		{
			g_Log.Add("[ ITR ][AddITRMonsterInfo] Over MonsterCount :%d ", iTemple);
			continue;
		}

		iTempleMonsterCount[iTemple]++;

		g_Log.Add("[ ITR ][AddITRMonsterInfo] MonsterID:%d, Map:%d, Dis:%d, X:%d, Y:%d, Dir:%d", lpPosition->wNpcType, lpPosition->wMapNumber, lpPosition->byDistance,
				  lpPosition->byX, lpPosition->byY, lpPosition->byDir);

		this->m_ITR_Monster[iCount++] = *lpPosition;
	}

	this->m_iITR_MonsterCount = iCount;
}

void CIllusionTempleEvent_Renewal::ResetPosNum()
{
	for (int i = 0; i < 6; i++)
	{
		this->m_cITR_Proc[i].ResetITRPosNum();
	}
}

BYTE CIllusionTempleEvent_Renewal::GetUserTeam(BYTE btMapNumber, int nIndex)
{
	if (btMapNumber < MAP_INDEX_ILLUSIONTEMPLE1 || btMapNumber > MAP_INDEX_ILLUSIONTEMPLE1 + 4)	// dump 1404C1E70: the 5 temples 45..49 of S22
	{
		return -1;
	}

	return this->m_cITR_Proc[btMapNumber - 45].GetUserTeam(nIndex);
}

// S22 IGC.GameServer_R_dump.exe sub_1404C1EA0 (MapClass::StateSetDestroy): only maps 45..49 (the 5 renewal temples), then sub_1404D30E0 (regen at tick + 5000)
void CIllusionTempleEvent_Renewal::SetStatusRegenTime(BYTE btMapNumber)
{
	if (!IT_MAP_RANGE(btMapNumber) || btMapNumber > MAP_INDEX_ILLUSIONTEMPLE5)
	{
		return;
	}

	this->m_cITR_Proc[btMapNumber - 45].SetStatusRegenTime();
}

// Local SDK actor/map boundary for S22 IGC.GameServer_R_dump.exe
// sub_1404C1ED0/sub_1404C21D0: bind a validated world index once and route
// only to the five Renewal process owners.
void CIllusionTempleEvent_Renewal::ITR_USeSkill(int iIndex, WORD MagicNumber, int wTargetObjIndex, BYTE btDis)
{
	if(!ObjectMaxRange(iIndex))
	{
		g_Log.Add("ITR_UseSkill Error #1 iIndex :%d ", iIndex);
		return;
	}
	LPOBJ lpUser = &gObj[iIndex];

	if(lpUser->MapNumber < MAP_INDEX_ILLUSIONTEMPLE1 || lpUser->MapNumber > MAP_INDEX_ILLUSIONTEMPLE5)
	{
		g_Log.Add("ITR_UseSkill Error #2 iIndex :%d Map:%d ", iIndex, lpUser->MapNumber);
		return;
	}

	this->m_cITR_Proc[lpUser->MapNumber - 45].ITR_UseSkill(iIndex, MagicNumber, wTargetObjIndex, btDis);
}

// Local SDK map boundary around S22 IGC.GameServer_R_dump.exe
// sub_1404C1970/sub_1404CF3A0/sub_1404D49D0: only maps45..49 own a
// Renewal process; reject a missing actor before subtracting the map base.
void CIllusionTempleEvent_Renewal::EventSkillProc(OBJECTSTRUCT* lpObj)
{
	if(lpObj == NULL || lpObj->MapNumber < MAP_INDEX_ILLUSIONTEMPLE1 || lpObj->MapNumber > MAP_INDEX_ILLUSIONTEMPLE5)
	{
		return;
	}
	return this->m_cITR_Proc[lpObj->MapNumber - 45].ITRSkillProc(lpObj);
}

// Local SDK map boundary around S22 IGC.GameServer_R_dump.exe
// sub_1404C1970/sub_1404CF3A0/sub_1404D49D0: only maps45..49 own a
// Renewal process; reject a missing actor before subtracting the map base.
void CIllusionTempleEvent_Renewal::IllusionTempleUserDie(OBJECTSTRUCT* lpObj)
{
	if(lpObj == NULL || lpObj->MapNumber < MAP_INDEX_ILLUSIONTEMPLE1 || lpObj->MapNumber > MAP_INDEX_ILLUSIONTEMPLE5)
	{
		return;
	}
	this->m_cITR_Proc[lpObj->MapNumber - 45].ITRUserDie(lpObj);
}

// Local SDK revival dispatch into S22 IGC.GameServer_R_dump.exe
// sub_1404D3D80 protection: validate the actor and one of five active
// Renewal maps before selecting the existing process owner.
void CIllusionTempleEvent_Renewal::IllusionTempleUserDieRegen(LPOBJ lpObj)
{
	if(lpObj == NULL || ObjectMaxRange(lpObj->m_Index) == FALSE)
	{
		return;
	}

	if(lpObj->MapNumber < MAP_INDEX_ILLUSIONTEMPLE1 || lpObj->MapNumber > MAP_INDEX_ILLUSIONTEMPLE5)
	{
		return;
	}

	if(this->m_cITR_Proc[lpObj->MapNumber - 45].GetIllusionTempleState() == 2)
	{
		this->m_cITR_Proc[lpObj->MapNumber - 45].UseSkillProdection(lpObj);
	}
}

void CIllusionTempleEvent_Renewal::SetMirageIndex(int nIndex)
{
	this->m_nMirageIndex = nIndex;
}

BOOL CIllusionTempleEvent_Renewal::CheckWearingMOPH(int nUserIndex)
{
	if (!gObjIsConnected(nUserIndex))
		return FALSE;

	if (gObj[nUserIndex].pInventory[10].IsItem() == TRUE)
	{
		if (gObj[nUserIndex].pInventory[10].m_Type == ITEMGET(13,10))
			return TRUE;
		if (gObj[nUserIndex].pInventory[10].m_Type == ITEMGET(13,39))
			return TRUE;
		if (gObj[nUserIndex].pInventory[10].m_Type == ITEMGET(13,40))
			return TRUE;
		if (gObj[nUserIndex].pInventory[10].m_Type == ITEMGET(13,41))
			return TRUE;
		if (gObj[nUserIndex].pInventory[10].m_Type == ITEMGET(13,68))
			return TRUE;
		if (gObj[nUserIndex].pInventory[10].m_Type == ITEMGET(13,76))
			return TRUE;
		if (gObj[nUserIndex].pInventory[10].m_Type == ITEMGET(13,77))
			return TRUE;
		if (gObj[nUserIndex].pInventory[10].m_Type == ITEMGET(13,78))
			return TRUE;
		if (gObj[nUserIndex].pInventory[10].m_Type == ITEMGET(13,122))
			return TRUE;
		if (gObj[nUserIndex].pInventory[10].m_Type == ITEMGET(13,163))
			return TRUE;
		if (gObj[nUserIndex].pInventory[10].m_Type == ITEMGET(13,164))
			return TRUE;
		if (gObj[nUserIndex].pInventory[10].m_Type == ITEMGET(13,166))
			return TRUE;
		if (gObj[nUserIndex].pInventory[10].m_Type == ITEMGET(13,169))
			return TRUE;
		if (gObj[nUserIndex].pInventory[10].m_Type == ITEMGET(13,170))
			return TRUE;
		if (gObj[nUserIndex].pInventory[10].m_Type == ITEMGET(13,268))
			return TRUE;
	}

	if (gObj[nUserIndex].pInventory[11].IsItem() == TRUE)
	{
		if (gObj[nUserIndex].pInventory[11].m_Type == ITEMGET(13,10))
			return TRUE;
		if (gObj[nUserIndex].pInventory[11].m_Type == ITEMGET(13,39))
			return TRUE;
		if (gObj[nUserIndex].pInventory[11].m_Type == ITEMGET(13,40))
			return TRUE;
		if (gObj[nUserIndex].pInventory[11].m_Type == ITEMGET(13,41))
			return TRUE;
		if (gObj[nUserIndex].pInventory[11].m_Type == ITEMGET(13,68))
			return TRUE;
		if (gObj[nUserIndex].pInventory[11].m_Type == ITEMGET(13,76))
			return TRUE;
		if (gObj[nUserIndex].pInventory[11].m_Type == ITEMGET(13,77))
			return TRUE;
		if (gObj[nUserIndex].pInventory[11].m_Type == ITEMGET(13,78))
			return TRUE;
		if (gObj[nUserIndex].pInventory[11].m_Type == ITEMGET(13,122))
			return TRUE;
		if (gObj[nUserIndex].pInventory[11].m_Type == ITEMGET(13,163))
			return TRUE;
		if (gObj[nUserIndex].pInventory[11].m_Type == ITEMGET(13,164))
			return TRUE;
		if (gObj[nUserIndex].pInventory[11].m_Type == ITEMGET(13,166))
			return TRUE;
		if (gObj[nUserIndex].pInventory[11].m_Type == ITEMGET(13,169))
			return TRUE;
		if (gObj[nUserIndex].pInventory[11].m_Type == ITEMGET(13,170))
			return TRUE;
		if (gObj[nUserIndex].pInventory[11].m_Type == ITEMGET(13,268))
			return TRUE;
	}
	
	return FALSE;
}

// S22 IGC.GameServer_R_dump.exe sub_1404C2180: by ItemKindB (event / common change rings, decoration rings) and the Fenrir 13,37,
// not by a fixed item list; gObjIsItemPut uses it for the Illusion Temple maps 45..49 and 98..99
BOOL CIllusionTempleEvent_Renewal::CheckChangeRing(int nType)
{
	int iKindB = GetItemKindB(nType);

	if (iKindB == ITEM_KIND_B_EVENT_CHANGE_RING || iKindB == ITEM_KIND_B_COMMON_CHANGE_RING || iKindB == ITEM_KIND_B_DECORATION_RING)
	{
		return TRUE;
	}

	return (nType == ITEMGET(13,37)) ? TRUE : FALSE;
}

// Local SDK actor/map boundary for S22 IGC.GameServer_R_dump.exe
// sub_1404C1ED0/sub_1404C21D0: bind a validated world index once and route
// only to the five Renewal process owners.
BOOL CIllusionTempleEvent_Renewal::CheckRelics(int nIndex)
{
	if(!gObjIsConnected(nIndex))
	{
		return FALSE;
	}

	if(!ObjectMaxRange(nIndex))
	{
		return FALSE;
	}
	LPOBJ lpUser = &gObj[nIndex];

	if(lpUser->MapNumber < MAP_INDEX_ILLUSIONTEMPLE1 || lpUser->MapNumber > MAP_INDEX_ILLUSIONTEMPLE5)
	{
		return FALSE;
	}

	if(this->m_cITR_Proc[lpUser->MapNumber - 45].GetIllusionTempleState() != 2)
	{
		return FALSE;
	}

	if(nIndex == this->m_cITR_Proc[lpUser->MapNumber - 45].GetRelicsUserIndex(lpUser))
	{
		return TRUE;
	}

	return FALSE;
}

// Local SDK map boundary around S22 IGC.GameServer_R_dump.exe
// sub_1404C1970/sub_1404CF3A0/sub_1404D49D0: only maps45..49 own a
// Renewal process; reject a missing actor before subtracting the map base.
void CIllusionTempleEvent_Renewal::ReqEventReward(int nIndex)
{
	if(ObjectMaxRange(nIndex) == FALSE)
	{
		return;
	}
	LPOBJ lpUser = &gObj[nIndex];
	if(lpUser->MapNumber < MAP_INDEX_ILLUSIONTEMPLE1 || lpUser->MapNumber > MAP_INDEX_ILLUSIONTEMPLE5)
	{
		return;
	}
	if(!IT_MAP_RANGE(lpUser->MapNumber))
	{
		return;
	}

	this->m_cITR_Proc[lpUser->MapNumber - 45].DropITR_RewardBox(nIndex);
}

int CIllusionTempleEvent_Renewal::GetRemainTime()
{
	if (g_IT_Event.IsEventEnable() == false)
	{
		return 0;
	}

	return this->m_cITR_Proc[0].GetEnterRemainTimeMin();
}

// Local SDK boundary for S22 IGC.GameServer_R_dump.exe sub_1404C1B30/
// sub_1404C1AE0/sub_1404C2340: preserve dispatch, with the original five
// active maps checked before the process-array subscript.
BOOL CIllusionTempleEvent_Renewal::CheckSkillProdection(int iIllusionTempleIndex, BYTE btMapNumber)
{
	if(btMapNumber < MAP_INDEX_ILLUSIONTEMPLE1 || btMapNumber > MAP_INDEX_ILLUSIONTEMPLE5)
	{
		return FALSE;
	}

	return this->m_cITR_Proc[btMapNumber - 45].CheckSkillProdection(iIllusionTempleIndex);
}

// Local SDK boundary for S22 IGC.GameServer_R_dump.exe sub_1404C1B30/
// sub_1404C1AE0/sub_1404C2340: preserve dispatch, with the original five
// active maps checked before the process-array subscript.
BOOL CIllusionTempleEvent_Renewal::CheckSkillRestraint(int iIllusionTempleIndex, BYTE btMapNumber)
{
	if(btMapNumber < MAP_INDEX_ILLUSIONTEMPLE1 || btMapNumber > MAP_INDEX_ILLUSIONTEMPLE5)
	{
		return FALSE;
	}

	return this->m_cITR_Proc[btMapNumber - 45].CheckSkillRestraint(iIllusionTempleIndex);
}

bool CIllusionTempleEvent_Renewal::IsCanEnterTiming()
{
	return this->m_cITR_Proc[0].GetIllusionTempleState() == 0 && this->m_cITR_Proc[0].GetEntrance() == true;
}

// Local SDK boundary for S22 IGC.GameServer_R_dump.exe sub_1404C1B30/
// sub_1404C1AE0/sub_1404C2340: preserve dispatch, with the original five
// active maps checked before the process-array subscript.
void CIllusionTempleEvent_Renewal::IncreaseKillCount(int nIndex, BYTE byMapNumber, BYTE byObjectType)
{
	if(!ObjectMaxRange(nIndex))
	{
		return;
	}

	if(byMapNumber < MAP_INDEX_ILLUSIONTEMPLE1 || byMapNumber > MAP_INDEX_ILLUSIONTEMPLE5)
	{
		return;
	}

	if(byObjectType == OBJ_USER)
	{
		this->m_cITR_Proc[byMapNumber - 45].IncUserKillCount(nIndex);
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1404C2390: five original configured total-level ranges. Do not open a sixth legacy9.5 temple or dereference absent player storage.
int CIllusionTempleEvent_Renewal::CheckEnterLevel(int nIndex)
{
	if(ObjectMaxRange(nIndex) == FALSE)
	{
		return -1;
	}
	LPOBJ lpUser = &gObj[nIndex];
	if(lpUser->Type != OBJ_USER || lpUser->Connected != PLAYER_PLAYING || lpUser->m_PlayerData == NULL)
	{
		return -1;
	}
	int iLevel = EventGetEntryLevel(lpUser);
	for(int i = 0; i < this->m_iEntryLevelCount && i < 5; i++)
	{
		if(iLevel >= this->m_iEntryMinLevel[i] && iLevel <= this->m_iEntryMaxLevel[i])
		{
			return i;
		}
	}
	return -1;
}

// Local SDK bounds around S22 IGC.GameServer_R_dump.exe sub_1404C2420/
// sub_1404D58C0: validate temple0..4 and party slot0..1 before dispatch.
BYTE CIllusionTempleEvent_Renewal::Find_EmptySlot(int PartyIndex, BYTE& byEmptySlot, int nEnterIllusionIndex)
{
	if(nEnterIllusionIndex < 0 || nEnterIllusionIndex >= 5)
	{
		return 0xFF;
	}
	BYTE bReturn = this->m_cITR_Proc[nEnterIllusionIndex].FindEmptyPartySlot(PartyIndex, byEmptySlot);

	if(byEmptySlot && byEmptySlot != 1 || bReturn)
	{
		return bReturn;
	}

	else
	{
		return nEnterIllusionIndex;
	}
}

// Local SDK bounds around S22 IGC.GameServer_R_dump.exe sub_1404C2420/
// sub_1404D58C0: validate temple0..4 and party slot0..1 before dispatch.
BYTE CIllusionTempleEvent_Renewal::Update_PartyInfo(BYTE byMapNumber, BYTE bySlotNumber, int PartyIndex, int nUserIndex)
{
	if(byMapNumber >= 5 || bySlotNumber >= 2)
	{
		return 0xFD;
	}
	return this->m_cITR_Proc[byMapNumber].SetPartyTeam(bySlotNumber, PartyIndex, nUserIndex);
}

// dump 1404C24A0: the first 5 temples
BYTE CIllusionTempleEvent_Renewal::Delete_PartyInfo(int nPartyIndex)
{
	for (int i = 0; i < 5; i++)
	{
		if (!this->m_cITR_Proc[i].DeletePartyInfo(nPartyIndex))
		{
			return FALSE;
		}
	}

	return TRUE;
}

BYTE CIllusionTempleEvent_Renewal::Find_ExistingPartyInfo(int partyinfo, BYTE &byMapNum, BYTE &bySlotNum)
{
	BYTE bReturn1 = -1;
	BYTE bReturn2 = -1;

	for (int MapNum = 0; MapNum < 5; MapNum++)	// dump 1404C24E0: the first 5 temples
	{
		int nTempNotUseIndex = -1;
		bReturn1 = this->m_cITR_Proc[MapNum].Find_SameParty(partyinfo, nTempNotUseIndex);

		if (bReturn1 == 0)
		{
			byMapNum = MapNum;
			bReturn2 = this->m_cITR_Proc[MapNum].Find_PartySlot(partyinfo, bySlotNum);

			if (bReturn2 == 0)
			{
				return 0;
			}
		}
	}

	return -1;
}

// S22 IGC.GameServer_R_dump.exe sub_1404C0F80: original capped XML records. Clear stale data and publish parse success only after a valid root.
void CIllusionTempleEvent_Renewal::Load_ITR_Monster_Position(char* filename)
{
	this->m_bMonsterLoaded = false;
	this->m_iITR_MonsterCount = 0;
	memset(this->m_ITR_Monster, 0, sizeof(this->m_ITR_Monster));
	this->m_iITR_MonsterCount = 0;

	if(g_ConfigRead.server.GetStateFromEventTable(g_ConfigRead.server.GetServerType(), EV_TABLE_IT) == false)
	{
		return;
	}

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(filename);

	if(res.status != pugi::status_ok)
	{
		g_Log.MsgBox("[ ITR ] IllusionTemple_Renewal_Monster.xml File Load Fail %s (%s)", filename, res.description());
		return;
	}

	if(file.child("IllusionTempleRenewal").empty())
	{
		return;
	}

	for(pugi::xml_node monster = file.child("IllusionTempleRenewal").child("Monster"); monster && this->m_iITR_MonsterCount < MAX_ITR_MONSTER_POSITION; monster = monster.next_sibling()) // dump 1404C113A
	{
		ITR_NPC_POSITION* lpPosition = &this->m_ITR_Monster[this->m_iITR_MonsterCount++];

		lpPosition->wNpcType = monster.attribute("Index").as_int(0);
		lpPosition->wMapNumber = monster.attribute("MapNumber").as_int(0);
		lpPosition->byDistance = monster.attribute("Distance").as_int(0);
		lpPosition->byX = monster.attribute("StartX").as_int(0);
		lpPosition->byY = monster.attribute("StartY").as_int(0);
		lpPosition->byDir = monster.attribute("Dir").as_int(0);
	}
	this->m_bMonsterLoaded = true;
}
