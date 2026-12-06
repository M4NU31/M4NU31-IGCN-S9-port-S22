//////////////////////////////////////////////////////////////////////
// MonsterRegenSystem.cpp
#include "StdAfx.h"
#include "user.h"
#include "MonsterRegenSystem.h"
#include "TLog.h"
#include "MapClass.h"
#include "MapServerManager.h"
#include "GameMain.h"
#include "ArcaBattle.h"
#include "TNotice.h"
#include "configread.h"
#include "BagManager.h"
#include "gObjMonster.h"
#include "NoticeSystem.h"

CMonsterRegenSystem g_MonsterRegenSystem;

// Local SDK owner initialization. T4 child constructors: sub_1405475D0
// (monster row), sub_140547620 (positions), sub_1405476A0 (group/runtime).
CMonsterRegenSystem::CMonsterRegenSystem(void)
{
	#if(GAMESERVER_UPDATE>=2201)
	this->m_bLoadScript = false;
	this->m_bSendMessage = false;
	this->m_nKillRewardType = 1;
	#endif
}

CMonsterRegenSystem::~CMonsterRegenSystem(void)
{
}

// S22 IGC.GameServer_R_dump.exe sub_140547960..1405484BC: four XML sections,
// limits 255/50 and original readers/defaults. Local correction makes reload
// transactional with respect to parse failure, and releases old owned objects.
void CMonsterRegenSystem::LoadScript(char* lpFileName)
{
	#if(GAMESERVER_UPDATE>=2201)
	if (lpFileName == NULL)
	{
		g_Log.Add("[MonsterSpawnGroup] lpFileName is null!!");
		return;
	}

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(lpFileName);

	if (res.status != pugi::status_ok)
	{
		g_Log.AddC(TColor::Red, "[%s] file load error [%s]", lpFileName, res.description());
		return;
	}

	// A failed parse preserves the running definitions and their owned objects.
	this->m_bLoadScript = false;

	for (int i = 0; i < MAX_MONSTER_GROUP_INFO; i++)
	{
		this->DeleteMonster(i, false);
		this->m_stMonsterGroupInfo[i] = _stMonsterGroupInfo();
		this->m_stMonsterPosition[i] = _stMonsterPosition();
	}

	pugi::xml_node main_section = file.child("MonsterGroupRegenSystem");
	pugi::xml_node group_settings = main_section.child("GroupSettings");
	pugi::xml_node spot_settings = main_section.child("SpotSettings");
	pugi::xml_node monster_settings = main_section.child("MonsterSettings");
	pugi::xml_node spawn_settings = main_section.child("SpawnSettings");

	this->m_bSendMessage = main_section.attribute("SpawnNotice").as_int(0) != 0;
	this->m_nKillRewardType = main_section.attribute("MonsterKillRewardType").as_int(1);

	for (pugi::xml_node group = group_settings.child("Group"); group; group = group.next_sibling())
	{
		int nGroupNumber = group.attribute("Index").as_int(0);

		if (nGroupNumber < 0 || nGroupNumber >= MAX_MONSTER_GROUP_INFO)
		{
			g_Log.Add("[MonsterSpawnGroup] Invalid monster Group Number (%d)", nGroupNumber);
			continue;
		}

		_stMonsterGroupInfo* lpGroup = &this->m_stMonsterGroupInfo[nGroupNumber];

		lpGroup->m_nGroupNumber = nGroupNumber;
		lpGroup->m_bEnable = group.attribute("Enable").as_bool(true);
		lpGroup->m_nMapNumber = group.attribute("MapNumber").as_int(0);
		lpGroup->m_nBossMonsterClass = group.attribute("BossMonsterIndex").as_int(0);
		lpGroup->m_nDuration = group.attribute("Duration").as_int(-1);
		lpGroup->m_sSpawnNotice = group.attribute("SpawnNotice").as_string("");
		lpGroup->m_sDespawnNotice = group.attribute("DespawnNotice").as_string("");
		lpGroup->m_sPreNotice = group.attribute("PreNotice").as_string("");
		lpGroup->m_bAllowMove = group.attribute("AllowMove").as_int(0) != 0;
	}

	for (pugi::xml_node group = spot_settings.child("Group"); group; group = group.next_sibling())
	{
		int nGroupNumber = group.attribute("Index").as_int(0);

		if (nGroupNumber < 0 || nGroupNumber >= MAX_MONSTER_GROUP_INFO)
		{
			g_Log.Add("[MonsterSpawnGroup] Invalid Monster Group Number (%d)", nGroupNumber);
			continue;
		}

		_stMonsterPosition* lpPosition = &this->m_stMonsterPosition[nGroupNumber];
		int nAreaCnt = 0;

		for (pugi::xml_node area = group.child("Area"); area; area = area.next_sibling())
		{
			if (nAreaCnt >= MAX_REGEN_AREA)
			{
				g_Log.Add("[MonsterSpawnGroup] Max regen area count reached for Group (%d)", nGroupNumber);
				break;
			}

			lpPosition->m_nGroupNumber = nGroupNumber;
			lpPosition->m_stRegenArea[nAreaCnt].m_nBeginX = area.attribute("StartX").as_int(0);
			lpPosition->m_stRegenArea[nAreaCnt].m_nBeginY = area.attribute("StartY").as_int(0);
			lpPosition->m_stRegenArea[nAreaCnt].m_nEndX = area.attribute("EndX").as_int(0);
			lpPosition->m_stRegenArea[nAreaCnt].m_nEndY = area.attribute("EndY").as_int(0);
			nAreaCnt++;
		}

		lpPosition->m_nRegenAreaCnt = nAreaCnt;
	}

	for (pugi::xml_node group = monster_settings.child("Group"); group; group = group.next_sibling())
	{
		int nGroupNumber = group.attribute("Index").as_int(0);

		if (nGroupNumber < 0 || nGroupNumber >= MAX_MONSTER_GROUP_INFO)
		{
			g_Log.Add("[MonsterSpawnGroup] Invalid Monster Group Number(%d)", nGroupNumber);
			continue;
		}

		_stMonsterPosition* lpPosition = &this->m_stMonsterPosition[nGroupNumber];

		if (lpPosition->m_nGroupNumber < 0)
		{
			g_Log.Add("[MonsterSpawnGroup] Invalid m_nGroupNumber (%d)", nGroupNumber);
			continue;
		}

		int nArrayIndex = 0;

		for (pugi::xml_node monster = group.child("Monster"); monster; monster = monster.next_sibling())
		{
			if (nArrayIndex >= MAX_MONSTER_INDEX_INFO)
			{
				g_Log.Add("[MonsterSpawnGroup] Out of Max MonsterKindIndex");
				break;
			}

			_stMonsterIndexInf* lpInfo = &lpPosition->m_stMonsterIndexInfo[nArrayIndex];

			lpInfo->m_nMonsterIndex = monster.attribute("Index").as_int(0);
			lpInfo->m_nCnt = monster.attribute("Count").as_int(0);
			lpInfo->m_nMoveRange = monster.attribute("MoveRange").as_int(0);
			lpInfo->m_nSpawnType = monster.attribute("SpawnType").as_int(0);
			lpInfo->m_nOverrideDefaultSettings = monster.attribute("OverrideDefaultSettings").as_int(0);
			lpInfo->m_nEventId = monster.attribute("EventID").as_int(0);
			lpInfo->m_dHP = monster.attribute("HP").as_double(0.0);
			lpInfo->m_nDamageMin = monster.attribute("DamageMin").as_int(0);
			lpInfo->m_nDamageMax = monster.attribute("DamageMax").as_int(0);
			lpInfo->m_nDefense = monster.attribute("Defense").as_int(0);
			lpInfo->m_nAttackRate = monster.attribute("AttackRate").as_int(0);
			lpInfo->m_nDefenseRate = monster.attribute("DefenseRate").as_int(0);
			lpInfo->m_sKillNotice = monster.attribute("KillNotice").as_string("");
			lpInfo->m_bSendKillNotice = monster.attribute("SendKillNotice").as_bool(false);
			lpInfo->m_bEliteMark = monster.attribute("EliteMark").as_bool(false);
			nArrayIndex++;
		}
	}

	for (pugi::xml_node group = spawn_settings.child("Group"); group; group = group.next_sibling())
	{
		int nGroupNumber = group.attribute("Index").as_int(0);

		if (nGroupNumber < 0 || nGroupNumber >= MAX_MONSTER_GROUP_INFO || this->m_stMonsterGroupInfo[nGroupNumber].m_nGroupNumber < 0)
		{
			g_Log.Add("[MonsterSpawnGroup] Invalid Group Number (%d)", nGroupNumber);
			continue;
		}

		_stMonsterGroupInfo* lpGroup = &this->m_stMonsterGroupInfo[nGroupNumber];
		int nTimeArrayIndex = 0;

		lpGroup->m_nRegenType = group.attribute("RegenType").as_int(0);

		for (pugi::xml_node spawn = group.child("Spawn"); spawn && nTimeArrayIndex < MAX_REGEN_TIME_TABLE; spawn = spawn.next_sibling(), nTimeArrayIndex++)
		{
			_stRegenTimeTable* lpTime = &lpGroup->m_stRegenTimeTable[nTimeArrayIndex];

			lpTime->m_nDayOfMonth = spawn.attribute("DayOfMonth").as_int(-1);
			lpTime->m_nDayOfWeek = spawn.attribute("DayOfWeek").as_int(-1);
			lpTime->m_nHour = spawn.attribute("Hour").as_int(0);
			lpTime->m_nMinute = spawn.attribute("Minute").as_int(0);
			lpTime->m_nAppearanceRate = spawn.attribute("AppearanceRate").as_int(0);
		}
	}

	g_Log.AddC(TColor::DarkOrange, "[MonsterSpawnGroup][%s] File loaded", lpFileName);
	this->m_bLoadScript = true;
	#endif
}

// S22 IGC.GameServer_R_dump.exe sub_1405484C0: route, duration and schedule.
// Local correction traverses sparse group indexes instead of stopping at a gap.
void CMonsterRegenSystem::Run()
{
	#if(GAMESERVER_UPDATE>=2201)
	if (this->m_bLoadScript == false || g_ArcaBattle.IsArcaBattleServer() != FALSE)
	{
		return;
	}

	time_t tNow = time(NULL);

	for (int i = 0; i < MAX_MONSTER_GROUP_INFO; i++)
	{
		_stMonsterGroupInfo* lpGroup = &this->m_stMonsterGroupInfo[i];

		if (lpGroup->m_nGroupNumber < 0 || lpGroup->m_bEnable == false || MAX_MAP_RANGE(lpGroup->m_nMapNumber) == FALSE || g_MapServerManager.CheckMapCanMove(lpGroup->m_nMapNumber) == FALSE)
		{
			continue;
		}

		if (this->IsDurationOver(i) == true)
		{
			this->DeleteMonster(i, true);
		}

		if (lpGroup->m_nRegenType != 0)
		{
			continue;
		}

		if (this->IsRegenTime(i, tNow) == true)
		{
			this->DeleteMonster(i, false);
			this->RegenMonster(i);
			g_Log.Add("[MonsterSpawnGroup] Regen Attempt [GROUP]: %d, RegenType: %d", i, lpGroup->m_nRegenType);
		}
	}
	#endif
}

// Local SDK consolidation of the repeated notice fanout in T4
// sub_140548680/sub_140548EE0/sub_140549040/sub_140549370: online users only.
void CMonsterRegenSystem::SendNoticeAll(const char* szMsg)
{
	#if(GAMESERVER_UPDATE>=2201)
	if (szMsg == NULL || szMsg[0] == 0)
	{
		return;
	}

	PMSG_NOTICE pMsg{};
	TNotice::MakeNoticeMsg(&pMsg, 0, (char*)szMsg);

	for (int i = g_ConfigRead.server.GetObjectStartUserIndex(); i < g_ConfigRead.server.GetObjectMax(); i++)
	{
		LPOBJ lpUser = &gObj[i];

		if (lpUser->Connected == PLAYER_PLAYING && lpUser->Type == OBJ_USER && lpUser->m_bOff == false && lpUser->m_bOffLevel == false)
		{
			IOCP.DataSend(i, (LPBYTE)&pMsg, pMsg.h.size);
		}
	}
	#endif
}

// S22 IGC.GameServer_R_dump.exe sub_140548680..140548C48: area/minions,
// attributes, ownership, elite mark and both notice systems. SDK corrections
// bound failed attempts and retain each slot's exact configuration row.
void CMonsterRegenSystem::RegenMonster(int nGroupNumber)
{
	#if(GAMESERVER_UPDATE>=2201)
	if (nGroupNumber < 0 || nGroupNumber >= MAX_MONSTER_GROUP_INFO)
	{
		g_Log.AddC(TColor::Red, "[MonsterSpawnGroup] Invalid Group Number %d", nGroupNumber);
		return;
	}

	_stMonsterGroupInfo* lpGroup = &this->m_stMonsterGroupInfo[nGroupNumber];
	_stMonsterPosition* lpPosition = &this->m_stMonsterPosition[nGroupNumber];

	if (lpGroup->m_nGroupNumber < 0 || MAX_MAP_RANGE(lpGroup->m_nMapNumber) == FALSE)
	{
		return;
	}

	if (lpPosition->m_nRegenAreaCnt < 1 || lpPosition->m_nRegenAreaCnt > MAX_REGEN_AREA)
	{
		g_Log.AddC(TColor::Red, "[MonsterSpawnGroup] Invalid Regen Area Count (%d), Group: (%d)", lpPosition->m_nRegenAreaCnt, nGroupNumber);
		return;
	}

	_stRegenArea* lpArea = &lpPosition->m_stRegenArea[rand() % lpPosition->m_nRegenAreaCnt];
	int nMapNumber = lpGroup->m_nMapNumber;
	int nSlot = 0;
	bool bNoticeSent = false;

	for (int k = 0; k < MAX_MONSTER_INDEX_INFO; k++)
	{
		_stMonsterIndexInf* lpInfo = &lpPosition->m_stMonsterIndexInfo[k];
		lpInfo->m_nKillCount = 0;

		if (lpInfo->m_nCnt <= 0 || lpInfo->m_nMonsterIndex < 0)
		{
			continue;
		}

		if (nSlot >= MAX_MONSTER_ACCOUNT_NUM_INFO)
		{
			g_Log.AddC(TColor::Red, "[MonsterSpawnGroup] Monster account num info overflow at Group: %d", nGroupNumber);
			break;
		}

		int nBeginX = lpArea->m_nBeginX;
		int nBeginY = lpArea->m_nBeginY;
		int nEndX = lpArea->m_nEndX;
		int nEndY = lpArea->m_nEndY;

		if (lpInfo->m_nSpawnType > 0)
		{
			int nBossIndex = this->GetLiveBossIndex(nGroupNumber);

			if (ObjectMaxRange(nBossIndex) != FALSE)
			{
				LPOBJ lpBoss = &gObj[nBossIndex];
				nBeginX = lpBoss->X - lpInfo->m_nSpawnType;
				nBeginY = lpBoss->Y - lpInfo->m_nSpawnType;
				nEndX = lpBoss->X + lpInfo->m_nSpawnType;
				nEndY = lpBoss->Y + lpInfo->m_nSpawnType;
			}
		}

		int nCount = lpInfo->m_nCnt;

		if (nCount > MAX_MONSTER_ACCOUNT_NUM_INFO)
		{
			nCount = MAX_MONSTER_ACCOUNT_NUM_INFO;
		}

		for (int n = 0; n < nCount && nSlot < MAX_MONSTER_ACCOUNT_NUM_INFO; n++)
		{
			int nResult = gObjAddMonster(nMapNumber);

			if (ObjectMaxRange(nResult) == FALSE)
			{
				g_Log.Add("[MonsterSpawnGroup] Add Monster fail!! [GROUP]: %d, [INDEX]: %d", nGroupNumber, lpInfo->m_nMonsterIndex);
				break;
			}

			LPOBJ lpMonster = &gObj[nResult];

			if (this->SetPosMonster(nResult, nMapNumber, nBeginX, nBeginY, nEndX, nEndY) == false || gObjSetMonster(nResult, lpInfo->m_nMonsterIndex) == FALSE)
			{
				gObjDel(nResult);
				g_Log.Add("[MonsterSpawnGroup] Set Monster or Pos failed");
				continue;
			}

			if (lpInfo->m_nOverrideDefaultSettings == 1)
			{
				lpMonster->m_AttackDamageMin = lpInfo->m_nDamageMin;
				lpMonster->m_AttackDamageMax = lpInfo->m_nDamageMax;
				lpMonster->m_Defense = lpInfo->m_nDefense;
				lpMonster->Life = lpInfo->m_dHP;
				lpMonster->MaxLife = lpInfo->m_dHP;
				lpMonster->m_AttackRating = lpInfo->m_nAttackRate;
				lpMonster->m_SuccessfulBlocking = lpInfo->m_nDefenseRate;
			}

			lpMonster->m_MoveRange = lpInfo->m_nMoveRange;
			lpMonster->m_btSpawnEliteMark = (lpInfo->m_bEliteMark == true) ? 1 : 0;
			lpMonster->m_nRegenGroupSlot = nSlot;
			lpMonster->m_nRegenGroupNumber = nGroupNumber;
			lpGroup->m_nMonsterAccountNum[nSlot] = nResult;
			lpGroup->m_nMonsterInfoIndex[nSlot] = k;
			lpGroup->m_bMonsterKilled[nSlot] = false;
			nSlot++;
			lpGroup->m_nLiveCount++;

			if (lpMonster->Class == lpGroup->m_nBossMonsterClass)
			{
				lpGroup->m_nBossMonsterIndex = nResult;

				if (this->m_bSendMessage == true && bNoticeSent == false)
				{
					this->SendNoticeAll(lpGroup->m_sSpawnNotice.c_str());
					bNoticeSent = true;
				}
			}

			if (g_NoticeSystem.IsMonsterSpawnNotice(lpMonster) == true)
			{
				g_NoticeSystem.SendMonsterSpawnNotice(lpMonster);
			}

			g_Log.Add("[MonsterSpawnGroup] Group: %d, MonsterIndex: %d, Class: %d, MapNumber: %d, X: %d, Y: %d", nGroupNumber, lpInfo->m_nMonsterIndex, lpMonster->Class, nMapNumber, lpMonster->X, lpMonster->Y);
		}
	}

	lpGroup->m_ui64RegenTick = GetTickCount64();
	#endif
}

// S22 IGC.GameServer_R_dump.exe sub_140548C50: map, coordinates and anchors.
// Preserve the SDK correction that propagates GetBoxPosition failure; T4 ignores it.
bool CMonsterRegenSystem::SetPosMonster(int aIndex, int nMapNumber, int nBeginX, int nBeginY, int nEndX, int nEndY)
{
	#if(GAMESERVER_UPDATE>=2201)
	if (ObjectMaxRange(aIndex) == FALSE || MAX_MAP_RANGE(nMapNumber) == FALSE)
	{
		return false;
	}

	LPOBJ lpObj = &gObj[aIndex];
	lpObj->m_PosNum = -1;
	lpObj->MapNumber = nMapNumber;

	if (this->GetBoxPosition(nMapNumber, nBeginX, nBeginY, nEndX, nEndY, lpObj->X, lpObj->Y) == false)
	{
		return false;
	}

	lpObj->TX = lpObj->X;
	lpObj->TY = lpObj->Y;
	lpObj->m_OldX = lpObj->X;
	lpObj->m_OldY = lpObj->Y;
	lpObj->Dir = rand() % 8;
	lpObj->StartX = lpObj->X;
	lpObj->StartY = lpObj->Y;
	return true;
	#endif

	return false;
}

// S22 IGC.GameServer_R_dump.exe sub_140548D40: 100 tries and terrain0x0D.
// Existing SDK correction clamps nonpositive extents; reject invalid maps too.
bool CMonsterRegenSystem::GetBoxPosition(int mapnumber, int ax, int ay, int aw, int ah, short& mx, short& my)
{
	#if(GAMESERVER_UPDATE>=2201)
	if (MAX_MAP_RANGE(mapnumber) == FALSE)
	{
		return false;
	}

	int w = aw - ax;
	int h = ah - ay;

	if (w <= 0)
	{
		w = 1;
	}

	if (h <= 0)
	{
		h = 1;
	}

	for (int count = 0; count < 100; count++)
	{
		int tx = ax + rand() % w;
		int ty = ay + rand() % h;
		BYTE attr = MapC[mapnumber].GetAttr(tx, ty);

		if ((attr & 0x0D) == 0)
		{
			mx = tx;
			my = ty;
			return true;
		}
	}
	#endif

	return false;
}

// S22 IGC.GameServer_R_dump.exe sub_140548E50. Local ownership validation
// prevents a recycled pool index from being mistaken for the live boss.
bool CMonsterRegenSystem::IsLiveBossState(int nGroupNumber)
{
	#if(GAMESERVER_UPDATE>=2201)
	return this->GetLiveBossIndex(nGroupNumber) >= 0;
	#else
	return false;
	#endif
}

// S22 IGC.GameServer_R_dump.exe sub_140548EA0 (group0); existing SDK group
// parameter retained. Local ownership/death validation rejects recycled indexes.
int CMonsterRegenSystem::GetLiveBossIndex(int nGroupNumber)
{
	#if(GAMESERVER_UPDATE>=2201)
	if (nGroupNumber < 0 || nGroupNumber >= MAX_MONSTER_GROUP_INFO)
	{
		return -1;
	}

	_stMonsterGroupInfo* lpGroup = &this->m_stMonsterGroupInfo[nGroupNumber];
	int nBossIndex = lpGroup->m_nBossMonsterIndex;

	if (ObjectMaxRange(nBossIndex) == FALSE)
	{
		return -1;
	}

	LPOBJ lpBoss = &gObj[nBossIndex];
	int nSlot = lpBoss->m_nRegenGroupSlot;

	if (this->IsOwnedMonster(nGroupNumber, nSlot, lpBoss) == false || lpGroup->m_bMonsterKilled[nSlot] == true || lpBoss->Live == FALSE)
	{
		return -1;
	}

	return nBossIndex;
	#else
	return -1;
	#endif
}

// S22 IGC.GameServer_R_dump.exe sub_1405496E0: configured AllowMove,0..254.
bool CMonsterRegenSystem::IsAllowMove(int nGroupNumber)
{
	#if(GAMESERVER_UPDATE>=2201)
	if (nGroupNumber < 0 || nGroupNumber >= MAX_MONSTER_GROUP_INFO)
	{
		return false;
	}

	return this->m_stMonsterGroupInfo[nGroupNumber].m_bAllowMove;
	#else
	return false;
	#endif
}

// S22 IGC.GameServer_R_dump.exe sub_140549610: duration in minutes while live.
bool CMonsterRegenSystem::IsDurationOver(int nGroupNumber)
{
	#if(GAMESERVER_UPDATE>=2201)
	if (nGroupNumber < 0 || nGroupNumber >= MAX_MONSTER_GROUP_INFO)
	{
		return false;
	}

	_stMonsterGroupInfo* lpGroup = &this->m_stMonsterGroupInfo[nGroupNumber];

	if (lpGroup->m_nDuration == -1 || lpGroup->m_nLiveCount <= 0)
	{
		return false;
	}

	UINT64 nElapsed = (GetTickCount64() - lpGroup->m_ui64RegenTick) / 60000;

	if (lpGroup->m_nDuration >= 0 && nElapsed < (UINT64)lpGroup->m_nDuration)
	{
		return false;
	}

	g_Log.Add("[MonsterSpawnGroup] Group:[%d] Duration over. Elapsed:[%I64u] min, Duration:[%d] min", nGroupNumber, nElapsed, lpGroup->m_nDuration);
	return true;
	#endif

	return false;
}

// S22 IGC.GameServer_R_dump.exe sub_140548EE0: remove tracked slots and notice.
// Local correction deletes only objects still owned by this group and slot.
void CMonsterRegenSystem::DeleteMonster(int nGroupNumber, bool bNotice)
{
	#if(GAMESERVER_UPDATE>=2201)
	if (nGroupNumber < 0 || nGroupNumber >= MAX_MONSTER_GROUP_INFO)
	{
		return;
	}

	_stMonsterGroupInfo* lpGroup = &this->m_stMonsterGroupInfo[nGroupNumber];

	for (int i = 0; i < MAX_MONSTER_ACCOUNT_NUM_INFO; i++)
	{
		int nMonsterIndex = lpGroup->m_nMonsterAccountNum[i];

		if (ObjectMaxRange(nMonsterIndex) != FALSE)
		{
			LPOBJ lpMonster = &gObj[nMonsterIndex];

			if (this->IsOwnedMonster(nGroupNumber, i, lpMonster) == true)
			{
				gObjDel(nMonsterIndex);
				g_Log.Add("[MonsterSpawnGroup] Delete Monster - %d", nMonsterIndex);
			}
		}

		lpGroup->m_nMonsterAccountNum[i] = -1;
		lpGroup->m_nMonsterInfoIndex[i] = -1;
		lpGroup->m_bMonsterKilled[i] = false;
	}

	lpGroup->m_nLiveCount = 0;
	lpGroup->m_nBossMonsterIndex = -1;
	lpGroup->m_ui64RegenTick = 0;

	if (bNotice == true)
	{
		this->SendNoticeAll(lpGroup->m_sDespawnNotice.c_str());
	}
	#endif
}

// S22 IGC.GameServer_R_dump.exe sub_140549040: one rate attempt per minute,
// pre-notices5..1. Local calendar correction also handles midnight/day restrictions
// and resets pre-notices after an unsuccessful appearance attempt.
bool CMonsterRegenSystem::IsRegenTime(int nGroupNumber, time_t tNow)
{
	#if(GAMESERVER_UPDATE>=2201)
	if (nGroupNumber < 0 || nGroupNumber >= MAX_MONSTER_GROUP_INFO)
	{
		return false;
	}

	tm Now{};

	if (localtime_s(&Now, &tNow) != 0)
	{
		return false;
	}

	time_t tMinute = tNow - Now.tm_sec;
	_stMonsterGroupInfo* lpGroup = &this->m_stMonsterGroupInfo[nGroupNumber];

	for (int i = 0; i < MAX_REGEN_TIME_TABLE; i++)
	{
		_stRegenTimeTable* lpTime = &lpGroup->m_stRegenTimeTable[i];
		time_t tNext = this->GetNextSpawnTime(lpTime, tNow);

		if (tNext == (time_t)-1)
		{
			continue;
		}

		if (tNext == tMinute)
		{
			if (lpTime->m_bRegen == true || lpTime->m_bFailedAppearanceRate == true)
			{
				continue;
			}

			memset(lpTime->m_bPreNoticeSent, 0, sizeof(lpTime->m_bPreNoticeSent));

			if (rand() % 100 < lpTime->m_nAppearanceRate)
			{
				lpTime->m_bRegen = true;
				return true;
			}

			lpTime->m_bFailedAppearanceRate = true;
			g_Log.Add("[MonsterRegenSystem] Invasion time has arrived but appearance rate was unsuccesful");
			return false;
		}

		lpTime->m_bRegen = false;
		lpTime->m_bFailedAppearanceRate = false;
		INT64 nLeft = (INT64)(tNext - tMinute) / 60;

		if (nLeft < 1 || nLeft > MAX_REGEN_PRE_NOTICE)
		{
			memset(lpTime->m_bPreNoticeSent, 0, sizeof(lpTime->m_bPreNoticeSent));
			continue;
		}

		int nNotice = (int)nLeft;

		if (lpTime->m_bPreNoticeSent[nNotice] == false && lpGroup->m_sPreNotice.empty() == false)
		{
			char szMsg[256]{};
			lpTime->m_bPreNoticeSent[nNotice] = true;
			_snprintf_s(szMsg, sizeof(szMsg), _TRUNCATE, lpGroup->m_sPreNotice.c_str(), nNotice);
			this->SendNoticeAll(szMsg);
		}
	}
	#endif

	return false;
}

// S22 IGC.GameServer_R_dump.exe sub_140549370: last/top hitter, kill notice
// and event bag override. Local corrections use the exact spawn row and consume
// each death once, retaining corpse ownership until cleanup.
bool CMonsterRegenSystem::MonsterKillCheck(LPOBJ lpPlayer, LPOBJ lpMonster)
{
	#if(GAMESERVER_UPDATE>=2201)
	if (this->IsGroupMonster(lpMonster) == false)
	{
		return false;
	}

	int nGroup = lpMonster->m_nRegenGroupNumber;
	int nSlot = lpMonster->m_nRegenGroupSlot;
	_stMonsterGroupInfo* lpGroup = &this->m_stMonsterGroupInfo[nGroup];
	int nInfoIndex = lpGroup->m_nMonsterInfoIndex[nSlot];

	if (nInfoIndex < 0 || nInfoIndex >= MAX_MONSTER_INDEX_INFO)
	{
		return false;
	}

	_stMonsterIndexInf* lpInfo = &this->m_stMonsterPosition[nGroup].m_stMonsterIndexInfo[nInfoIndex];
	bool bOverride = lpInfo->m_nOverrideDefaultSettings == 1;

	if (lpGroup->m_bMonsterKilled[nSlot] == true)
	{
		return bOverride;
	}

	lpGroup->m_bMonsterKilled[nSlot] = true;

	if (lpGroup->m_nLiveCount > 0)
	{
		lpGroup->m_nLiveCount--;
	}

	LPOBJ lpReward = lpPlayer;

	if (this->m_nKillRewardType == 1)
	{
		int nTopHit = gObjMonsterTopHitDamageUser(lpMonster);

		if (ObjectMaxRange(nTopHit) != FALSE)
		{
			LPOBJ lpTopHit = &gObj[nTopHit];

			if (lpTopHit->Connected == PLAYER_PLAYING && lpTopHit->Type == OBJ_USER)
			{
				lpReward = lpTopHit;
			}
		}
	}

	if (lpReward == NULL || lpReward->Connected != PLAYER_PLAYING || lpReward->Type != OBJ_USER)
	{
		return bOverride;
	}

	if (lpInfo->m_bSendKillNotice == true)
	{
		char szMsg[256]{};
		lpInfo->m_nKillCount++;
		_snprintf_s(szMsg, sizeof(szMsg), _TRUNCATE, lpInfo->m_sKillNotice.c_str(), lpReward->Name, lpInfo->m_nKillCount, lpInfo->m_nCnt);
		this->SendNoticeAll(szMsg);
	}

	if (bOverride == true)
	{
		g_BagManager.SearchAndUseBag(lpReward->m_Index, BAG_EVENT, lpInfo->m_nEventId, lpMonster->m_Index);
		return true;
	}
	#endif

	return false;
}

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG
//////////////////////////////////////////////////////////////////////

// S22 IGC.GameServer_R_dump.exe sub_140549710 (Medusa); SDK class parameter
// retained. Correct sparse groups, day constraints and zero-minute minimum.
int CMonsterRegenSystem::GetRegenRemainMinutes(int nBossClass)
{
	#if(GAMESERVER_UPDATE>=2201)
	int nGroup = -1;

	for (int i = 0; i < MAX_MONSTER_GROUP_INFO; i++)
	{
		_stMonsterGroupInfo* lpGroup = &this->m_stMonsterGroupInfo[i];

		if (lpGroup->m_nGroupNumber >= 0 && lpGroup->m_nBossMonsterClass == nBossClass)
		{
			nGroup = i;
			break;
		}
	}

	if (nGroup < 0)
	{
		return -1;
	}

	if (this->IsLiveBossState(nGroup) == true)
	{
		return 0;
	}

	time_t tNow = time(NULL);
	tm Now{};

	if (localtime_s(&Now, &tNow) != 0)
	{
		return -1;
	}

	time_t tMinute = tNow - Now.tm_sec;
	int nRemain = -1;

	for (int i = 0; i < MAX_REGEN_TIME_TABLE; i++)
	{
		_stRegenTimeTable* lpTime = &this->m_stMonsterGroupInfo[nGroup].m_stRegenTimeTable[i];
		time_t tNext = this->GetNextSpawnTime(lpTime, tNow);

		if (tNext == (time_t)-1)
		{
			continue;
		}

		int nDiff = (int)((tNext - tMinute) / 60);

		if (nRemain < 0 || nDiff < nRemain)
		{
			nRemain = nDiff;
		}
	}

	return nRemain;
	#else
	return -1;
	#endif
}

// Local integration for original sub_140548EE0/sub_140549370: validate both
// directions of ownership before deleting or rewarding a reused object index.
bool CMonsterRegenSystem::IsOwnedMonster(int nGroupNumber, int nSlot, LPOBJ lpMonster)
{
	#if(GAMESERVER_UPDATE>=2201)
	if (nGroupNumber < 0 || nGroupNumber >= MAX_MONSTER_GROUP_INFO || nSlot < 0 || nSlot >= MAX_MONSTER_ACCOUNT_NUM_INFO || lpMonster == NULL)
	{
		return false;
	}

	_stMonsterGroupInfo* lpGroup = &this->m_stMonsterGroupInfo[nGroupNumber];

	return lpGroup->m_nGroupNumber == nGroupNumber && lpGroup->m_nMonsterAccountNum[nSlot] == lpMonster->m_Index && lpMonster->m_nRegenGroupNumber == nGroupNumber && lpMonster->m_nRegenGroupSlot == nSlot && lpMonster->Connected != PLAYER_EMPTY && (lpMonster->Type == OBJ_MONSTER || lpMonster->Type == OBJ_NPC);
	#else
	return false;
	#endif
}

// Local movement integration for original sub_140427210/sub_1405496E0.
bool CMonsterRegenSystem::IsGroupMonster(LPOBJ lpMonster)
{
	#if(GAMESERVER_UPDATE>=2201)
	if (lpMonster == NULL)
	{
		return false;
	}

	return this->IsOwnedMonster(lpMonster->m_nRegenGroupNumber, lpMonster->m_nRegenGroupSlot, lpMonster);
	#else
	return false;
	#endif
}

// Local calendar correction for original sub_140549040/sub_140549710. Both
// consumers use the same earliest matching minute and the same local clock.
time_t CMonsterRegenSystem::GetNextSpawnTime(const _stRegenTimeTable* lpTime, time_t tNow)
{
	#if(GAMESERVER_UPDATE>=2201)
	if (lpTime->m_nHour < 0 || lpTime->m_nHour > 23 || lpTime->m_nMinute < 0 || lpTime->m_nMinute > 59 || (lpTime->m_nDayOfMonth != -1 && (lpTime->m_nDayOfMonth < 1 || lpTime->m_nDayOfMonth > 31)) || (lpTime->m_nDayOfWeek != -1 && (lpTime->m_nDayOfWeek < 1 || lpTime->m_nDayOfWeek > 7)))
	{
		return (time_t)-1;
	}

	tm Now{};

	if (localtime_s(&Now, &tNow) != 0)
	{
		return (time_t)-1;
	}

	time_t tMinute = tNow - Now.tm_sec;
	// Gregorian month/weekday patterns repeat every400years. Monthly search only
	// tests the requested day, so no valid combination is dropped by a day budget.
	int nLimit = (lpTime->m_nDayOfMonth == -1) ? 8 : 4800;

	for (int i = 0; i < nLimit; i++)
	{
		tm Start = Now;
		Start.tm_hour = lpTime->m_nHour;
		Start.tm_min = lpTime->m_nMinute;
		Start.tm_sec = 0;
		Start.tm_isdst = -1;
		int nMonth = Now.tm_mon;

		if (lpTime->m_nDayOfMonth == -1)
		{
			Start.tm_mday += i;
		}
		else
		{
			int nMonths = Now.tm_mon + i;
			Start.tm_year = Now.tm_year + nMonths / 12;
			Start.tm_mon = nMonths % 12;
			Start.tm_mday = lpTime->m_nDayOfMonth;
			nMonth = Start.tm_mon;
		}

		time_t tStart = mktime(&Start);

		if (tStart == (time_t)-1 || tStart < tMinute)
		{
			continue;
		}

		if (Start.tm_hour != lpTime->m_nHour || Start.tm_min != lpTime->m_nMinute)
		{
			continue;
		}

		if (lpTime->m_nDayOfMonth != -1 && (Start.tm_mon != nMonth || Start.tm_mday != lpTime->m_nDayOfMonth))
		{
			continue;
		}

		if (lpTime->m_nDayOfWeek != -1 && Start.tm_wday + 1 != lpTime->m_nDayOfWeek)
		{
			continue;
		}

		return tStart;
	}
	#endif

	return (time_t)-1;
}

// Local lifecycle integration of S22 IGC.GameServer_R_dump.exe sub_140548EE0:
// end owned spawns before the global reload deletes/reuses the object pool.
void CMonsterRegenSystem::ClearMonsters()
{
	#if(GAMESERVER_UPDATE>=2201)
	for (int i = 0; i < MAX_MONSTER_GROUP_INFO; i++)
	{
		this->DeleteMonster(i, false);
	}
	#endif
}
