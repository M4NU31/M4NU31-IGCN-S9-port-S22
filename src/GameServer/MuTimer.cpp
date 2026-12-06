//////////////////////////////////////////////////////////////////////
// MuTimer.cpp
#include "stdafx.h"
#include "LoginQueue.h"
#include "TNotice.h"
#include "ItemDropControl.h"
#include "ResetSystem.h"
#include "IceWindValley.h"
#include "RaffleEvent.h"
#include "HideAndSeek.h"
#include "CustomRankSystem.h"
#include "DailyRewards.h"
#include "IOCPAntiFlood.h"
#include "CoreMagriffi.h"
#include "Ferea.h"
#include "NixiesLake.h"
#include "InstanceSystem.h"
#include "Labyrinth.h"
#include "CAntiAFK.h"
#include "QuestSystem.h"
#include "ClassQuestZone.h"
#include "ScrambleWords.h"
#include "GodOfDarkness.h"
#include "MuHelperPlus.h"
#include "MonsterSoul.h"
#include "BlessingBoxEvent.h"
#include "ConfusionStone.h"
#include "BossBattleEvent.h"
#include "MuTimer.h"
#include "GameMain.h"
#include "GameServer.h"
#include "EDSProtocol.h"
#include "NewPVP.h"
#include "DoppelGanger.h"
#include "BloodCastle.h"
#include "DevilSquare.h"
#include "ChaosCastle.h"
#include "IllusionTempleEvent_Renewal.h"
#include "IllusionTempleLeagueEvent.h"
#include "Kanturu.h"
#include "MonsterRegenSystem.h"
#include "ChaosCastleFinal.h"
#include "DevilSquareFinal.h"
#include "DevilSquareNormal.h"
#include "ImperialGuardian.h"
#include "Weapon.h"
#include "Raklion.h"
#include "CashShop.h"
#include "NewsSystem.h"
#include "LastManStanding.h"
#include "PeriodItemEx.h"
#include "ArcaBattle.h"
#include "AcheronGuardianEvent.h"
#include "OfflineLevelling.h"
#include "TMonsterAI.h"
#include "EledoradoEvent.h"
#include "EventManagement.h"
#include "VipSys.h"
#include "ConMember.h"
#include "GensSystem.h"
#include "CastleSiegeSync.h"
#include "PersonalStore.h"
#include "EventMonSetBase.h"
#include "DSProtocol.h"
#include "configread.h"
#include "LuaPlugin.h"
#include "ObjCalCharacter.h"
#include "PathSystem.h"
#include "MovePlayers.h"
#include "CustomMapRequirements.h"
#include "EventMapPoint.h"
#include "PlayTimeEvent.h"

CMuTimer g_MuTimer;

// dump dword_140D6E690 / dword_140D6E694: the Labyrinth league ranking renew asked by the day change (timer 1003) and the
// ticks of timer 1011 counted before the request goes to the ExDataServer
static int g_bLabyrinthRankingRenew = 0;
static int g_iLabyrinthRankingRenewTimer = 0;

CMuTimer::CMuTimer()
{
	timeBeginPeriod(1);
	this->m_bTimerExpire = 0;

	this->m_MuTimer1.RegCallBack((WAITORTIMERCALLBACK)TimerProcQueue);
	this->m_MuTimer2.RegCallBack((WAITORTIMERCALLBACK)TimerProcQueue2);
}

CMuTimer::~CMuTimer()
{
	timeEndPeriod(1);
}

void CMuTimer::SetMuTimer()
{
	this->m_MuTimer1.CreateTimer(WM_SET_DATE, 60000, 0x00010000 | WT_EXECUTEINTIMERTHREAD);
	this->m_MuTimer1.CreateTimer(WM_LOG_DATE_CHANGE, 60000, 0x00010000 | WT_EXECUTEINTIMERTHREAD);
	this->m_MuTimer1.CreateTimer(WM_MATH_AUTHEN, 10000, 0x00010000 | WT_EXECUTEINTIMERTHREAD);
	this->m_MuTimer1.CreateTimer(WM_GS_CLOSE, 1000, 0x00010000 | WT_EXECUTEINTIMERTHREAD);
	this->m_MuTimer1.CreateTimer(WM_MONSTER_AND_MSG_PROC, 500, 0x00010000 | WT_EXECUTEINTIMERTHREAD);
	this->m_MuTimer1.CreateTimer(WM_MOVE_MONSTER_PROC, 300, 0x00010000 | WT_EXECUTEINTIMERTHREAD);
	this->m_MuTimer1.CreateTimer(WM_EVENT_RUN_PROC, 100, 0x00010000 | WT_EXECUTEINTIMERTHREAD);
	this->m_MuTimer1.CreateTimer(WM_AI_MONSTER_MOVE_PROC, 100, 0x00010000 | WT_EXECUTEINTIMERTHREAD);
	this->m_MuTimer1.CreateTimer(WM_AI_MONSTER_PROC, 500, 0x00010000 | WT_EXECUTEINTIMERTHREAD);
	this->m_MuTimer1.CreateTimer(WM_LABYRINTH_LEAGUE_PROC, 0, 0x00010000 | WT_EXECUTEONLYONCE);	// dump 1405389D0: timer 1009, once 1 s after the start
	this->m_MuTimer1.CreateTimer(WM_SECOND_MSG_PROCESS, 1000, 0x00010000 | WT_EXECUTEINTIMERTHREAD);
	this->m_MuTimer1.CreateTimer(WM_BATTLECORE_PROCESS, 180000, 0x00010000 | WT_EXECUTEINTIMERTHREAD);
	this->m_MuTimer1.CreateTimer(WM_EVENTSETBASE_PROCESS, 60000, 0x00010000 | WT_EXECUTEINTIMERTHREAD);
	this->m_MuTimer1.CreateTimer(WM_EFFECT_ATTACK_PROCESS, 400, 0x00010000 | WT_EXECUTEINTIMERTHREAD);
	this->m_MuTimer1.CreateTimer(WM_GUILD_BUFF_PROCESS, 300000, 0x00010000 | WT_EXECUTEINTIMERTHREAD);	// dump timer 1019 (140538B74)
	this->m_MuTimer1.CreateTimer(WM_LUA_HOUR_PROCESS, 3600000, 0x00010000 | WT_EXECUTEINTIMERTHREAD);	// dump timer 1020: onTimerProcessHour

	this->m_MuTimer2.CreateTimer(WM_FIRST_MSG_PROCESS, 1000, 0x00010000 | WT_EXECUTEINIOTHREAD);
	this->m_MuTimer2.CreateTimer(WM_VIEWPORT_PROCESS, 1000, 0x00010000 | WT_EXECUTEINIOTHREAD);
}

// Local integration (GS shutdown, WM_DESTROY): removes both timer queues waiting for the running callbacks
void CMuTimer::DeleteMuTimer()
{
	this->m_MuTimer1.DeleteQueueTimer();
	this->m_MuTimer2.DeleteQueueTimer();
}

// S22 IGC.GameServer_R_dump.exe TimerProcQueue 140538BF0: the timers of SetMuTimer (1405389D0) on the first queue
VOID WINAPI TimerProcQueue(LPVOID lpParameter, BOOL TimerOrWaitFired)
{
	if (g_MuTimer.GetTimerEnd() == TRUE)
	{
		return;
	}

	g_MuTimer.m_MuTimer1.SyncLock();

	int nEventID = (int)lpParameter;
	LONGLONG i64PassStart = (g_ConfigRead.data.common.PathPerfLog == true) ? CPathTrace::Counter() : 0;	// dump 140538C33

	switch (nEventID)
	{
		case WM_MONSTER_AND_MSG_PROC:
			MonsterAndMsgProc();
			g_NewPVP.Run();
			break;
		case WM_MOVE_MONSTER_PROC:
			MoveMonsterProc();
			break;
		case WM_EVENT_RUN_PROC:	// dump 140538DDA..140538EF5 (timer 1004, 100 ms)
			g_DoppelGanger.MoveDoppelgangerMonsterProc();
			g_BloodCastle.Run();
			g_DevilSquare.Run();
			g_RingAttackEvent.Run();
			g_XMasAttackEvent.Run();
			g_ChaosCastle.Run();

			if (g_ConfigRead.server.GetServerType() == SERVER_MARKET)
			{
				g_IT_Event.ITR_Run();
				g_IllusionTempleLeagueEvent.ITL_Run();
			}

			if (g_ConfigRead.server.GetServerType() == SERVER_CASTLE)
			{
				g_CastleSiege.Run();
				g_CastleSiege.CastleLordMixRun();
				g_CastleDeepEvent.Run();
				g_Crywolf.Run();
			}

			else
			{
				g_Kanturu.Run();
			}

			// dump 140538E48: server types 0, 1 and 3 (not the Arca Battle, Battle Core and instance servers)
			if (g_ConfigRead.server.GetServerType() == SERVER_NORMAL || g_ConfigRead.server.GetServerType() == SERVER_CASTLE ||
				g_ConfigRead.server.GetServerType() == SERVER_MARKET)
			{
				g_MonsterRegenSystem.Run();
			}

			if (g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE)
			{
				g_ChaosCastleFinal.Run();
				g_DevilSquareFinal.DSF_Run();
			}

			g_DevilSquareNormal.DSN_Run();	// dump 140538E82
			g_DoppelGanger.ProcDoppelganger();
			g_ImperialGuardian.Run();
			g_CsNPC_Weapon.WeaponAttackProc();
			g_Raklion.Run();
			g_FereaBossZone.ChkCrystalBallRegen();	// dump 140538E9B
			g_NixiesLakeBossZone.ChkPartyWaitTime();	// dump 140538EA0
			g_NixiesLakeBossZone.ChkBossDieTime();
			g_NixiesLakeBossZone.ChkBossNixRegenTimer();
			g_GodOfDarkness.Run();	// dump 140538EAF
			g_CashShop.Run();
			g_NewsSystem.Run();
			g_LastManStanding.Run();
			g_PeriodItemEx.CheckPeriodData();
			g_ArcaBattle.Run();
			g_AcheronGuardianEvent.Run();
			g_ScrambleWords.Run();	// dump 140538ED2
			g_HideAndSeek.Run();	// dump 140538ED7
			g_RaffleEvent.Run();	// dump 140538EDC
			g_MonsterSoul.Run();	// dump 140538EE1
			g_BossBattleEvent.Run();
			g_SeasonPassMng.Run();	// dump 140538EEB
			g_DailyRewards.Run();	// dump 140538EF0: the online hours (the day change is DayChange, timer 1003)
			g_OffLevel.Run();	// dump 140538EF5
			g_LuaPlugin.TimerProc();	// Plugins\LuaAPI Timer.*
			break;
		case WM_AI_MONSTER_MOVE_PROC:
			TMonsterAI::MonsterMoveProc();
			break;
		case WM_GUILD_BUFF_PROCESS:	// dump TimerProcQueue 1405398AA: the guild buff level again, or none in the Chaos Castle maps / duel room
			for (int n = g_ConfigRead.server.GetObjectStartUserIndex(); n < g_ConfigRead.server.GetObjectMax(); n++)
			{
				if (gObj[n].Connected != PLAYER_PLAYING)
				{
					continue;
				}

				USER_DATA * lpData = gObj[n].m_PlayerData;

				if (lpData->GuildStatus >= 0 && IsGuildBuffBlockedMap(gObj[n].MapNumber) == false)
				{
					GDReqGuildBuffInfo(n);
				}

				else if (lpData->m_sGuildBuffLevel != 0)	// 140539910
				{
					lpData->m_btGuildBuffExp = 0;
					lpData->m_sGuildBuffLevel = 0;
					lpData->m_btGuildBuffStatus = 0;
					gObjCalCharacter.CalcCharacter(n);
				}
			}
			break;
		case WM_AI_MONSTER_PROC:	// dump 140538C75 (timer 500): the monster AI only
			TMonsterAI::MonsterAIProc();
			break;
		case WM_EFFECT_ATTACK_PROCESS:
			for (int i = 0; i < MAX_CONTINUOUS_EFFECT_ATTACK; i++)
			{
				g_CCEffectAttackManager.EffectViewportListDestroy(i);
			}

			for (int i = 0; i < MAX_CONTINUOUS_EFFECT_ATTACK; i++)
			{
				g_CCEffectAttackManager.EffectViewportListCreate(i);
			}

			for (int i = 0; i < MAX_CONTINUOUS_EFFECT_ATTACK; i++)
			{
				g_CCEffectAttackManager.AttackCollisionEffect(i);
			}
			break;
		case WM_SECOND_MSG_PROCESS:	// dump 140538C7F..140538D63 (timer 1000, 1 s)
			for (int n = 0; n < MAX_NUMBER_MAP; n++)
			{
				MapC[n].WeatherVariationProcess();
			}

			g_LoginQueue.Run();	// dump 140538CA2
			DragonEvent->Run();
			g_EventManager.Run();
			g_VipSystem.Run();	// dump 140538CB1
			g_4thClassQuest.Run();	// dump 140538CB6
			g_5thClassQuest.Run();	// dump 140538CBB
			g_IceWindValley.Run();	// dump 140538CC0

			// dump 140538CC5: PlayerKillSystem.xml <PKLimit>, inside the [Start, End] minute of the day (wrapping midnight when
			// Start > End) players can not attack players (CObjAttack::Attack)
			if (g_ConfigRead.pk.iPKLimitEnable == 0)
			{
				g_ConfigRead.pk.bPKLimitTime = false;
			}

			else
			{
				SYSTEMTIME tmNow;
				GetLocalTime(&tmNow);

				int iNow = tmNow.wHour * 60 + tmNow.wMinute;
				int iStart = g_ConfigRead.pk.iPKLimitStartHour * 60 + g_ConfigRead.pk.iPKLimitStartMinute;
				int iEnd = g_ConfigRead.pk.iPKLimitEndHour * 60 + g_ConfigRead.pk.iPKLimitEndMinute;

				if (iStart <= iEnd)
				{
					g_ConfigRead.pk.bPKLimitTime = (iNow >= iStart && iNow <= iEnd);
				}

				else
				{
					g_ConfigRead.pk.bPKLimitTime = (iNow >= iStart || iNow <= iEnd);
				}
			}

			g_HuntPointSystem.Run();	// dump 140538D40
			g_MovePlayers.Run();	// dump 140538D45
			g_CustomMapRequirements.Run();	// dump 140538D4A

			if (g_ConfigRead.server.GetServerType() == SERVER_NORMAL)	// dump 140538D4F
			{
				g_MuHelperPlus.Run();	// dump 140538D57: recruit done / party gathered (140458060)
			}

			g_IOCPAntiFlood.Run();	// dump 140538D5C
			g_LuaPlugin.TimerProcess(0);	// onTimerProcessSecond (dump 140538D63)
			break;
		case WM_GS_CLOSE:
			if (gCloseMsg != 0)
			{
				gCloseMsgTime--;

				if (gCloseMsgTime <= 1)
				{
					if (gCloseMsgTime == 1)
					{
						TNotice::AllSendServerMsgLang(1);	// dump 140538F6F
						g_Log.AddC(TColor::Red, "GameServer closed");
					}
				}
				else
				{
					if ((gCloseMsgTime % 10) == 0)
					{
						TNotice::AllSendServerMsgLang(2, gCloseMsgTime);	// dump 140538FFF
						g_Log.AddC(TColor::Red, "Server close automatically in %d second(s)", gCloseMsgTime);
					}
				}

				if (gCloseMsgTime < 0)
				{
					gObjAllLogOut();
					gCloseMsgTime = 0;
					gCloseMsg = 0;
				}
			}
			gObjSecondProc();	// dump 140539042
			g_ConfusionStone.Run();	// the stone timeout of the dump gObjSecondProc (140687460) object loop
			ConMember.Run();
			g_AntiAFK.Run();	// dump 14053904C

			if (g_GensSystem.GetAbusingResetTime() > 0)
			{
				for (int i = g_ConfigRead.server.GetObjectStartUserIndex(); i<g_ConfigRead.server.GetObjectMax(); i++)
				{
					if (gObjIsConnected(i))
					{
						g_GensSystem.AbusingInfoReset(&gObj[i]);
					}
				}
			}

			// dump 1405390A4: the DataServer requests go only while it is connected (each one until its answer arrived)
			if (wsDataCli.GetConnect() == TRUE)
			{
				if (g_ArcaBattle.IsDataLoadWinGuild() == FALSE)
				{
					g_ArcaBattle.GDReqWinGuildInfo();
				}

				if (g_ArcaBattle.IsDataLoadProcState() == FALSE)
				{
					g_ArcaBattle.GDReqProcState();
				}

				if (g_ArcaBattle.IsArcaBattleServer() == TRUE)
				{
					if (g_ArcaBattle.IsInitABProcMultiCast() == FALSE)
					{
						g_ArcaBattle.SetArcaBattleProcMultiCast(1);
					}

					if (g_AcheronGuardianEvent.IsInitAEProcMultiCast() == FALSE)
					{
						g_AcheronGuardianEvent.SetAcheronEventProcMultiCast(1);
					}
				}

				if (g_MonsterSoul.GetWeekState() == 0)	// dump 1405390F0
				{
					g_MonsterSoul.GDReqWeekInfo();	// dump 1405390F8
				}

				if (g_BlessingBoxEvent.IsRegenRequested() == false)	// dump 1405390FD
				{
					g_BlessingBoxEvent.GDReqRegenInfo();	// dump 140539105
				}

				if (g_ConfigRead.server.GetServerType() == SERVER_CASTLE)	// dump 14053910A
				{
					if (g_CastleSiege.GetDataLoadState() == 2)
					{
						g_CastleSiege.DataRequest();
					}

					g_CastleSiege.SendCastleStateSync();
					g_Crywolf.CrywolfSecondAct();	// dump 140539126
				}

				if (g_IceWindValley.IsDataRequested() == false)	// dump 14053912B
				{
					g_IceWindValley.GDReqData();	// dump 14053913B
				}

				g_QuestSystem.GDReqIndexSum();	// dump 14053914F: once per load (m_bIndexSumRequested)
			}

			g_CastleSiegeSync.AdjustTributeMoney();	// dump 14053915B
			break;
		case WM_SET_DATE:	// dump 140539165 (timer 1001, 1 min): only the cash whisper check
			WhisperCash.TimeCheckCashDelete();
			break;
		case WM_MATH_AUTHEN:	// dump 14053916F..14053953A (timer 1011, 10 s)
			{
				g_NixiesLakeBossZone.ChkMaxBossZoneEnterTime();	// dump 14053916F

				if (g_ConfigRead.server.GetServerType() == SERVER_NORMAL)	// dump 140539174
				{
					g_MuHelperPlus.CheckGround();	// dump 14053917C: grounds whose user left (140458B90)
				}

				if (g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE)
				{
					if (wsDataCli.GetConnect() == TRUE)
					{
						BYTE CCFDay = g_ChaosCastleFinal.Check_CCF_DayType();

						if (ChaosCastleFinal::m_bCCFDayChange == true && g_ChaosCastleFinal.m_bCCF_EVENT_ENABLE == false && (CCFDay == 1 || CCFDay == 2 || CCFDay == 3))
						{
							ChaosCastleFinal::m_byCCFTimer++;

							if (ChaosCastleFinal::m_byCCFTimer == 10)
							{
								g_ChaosCastleFinal.m_bCCF_EVENT_ENABLE = true;
								ChaosCastleFinal::m_bCCFDayChange = false;
								ChaosCastleFinal::m_byCCFTimer = 0;

								g_Log.Add("[ChaosCastleFinal][End of Day] Resetting Event...");
								g_ChaosCastleFinal.Init();
							}
						}
					}
				}

				if (g_ConfigRead.server.GetServerType() == SERVER_MARKET)
				{
					g_IllusionTempleLeagueEvent.ITL_TimerProc();
				}

				// dump 1405394D7: the league ranking renew asked by the day change goes to the ExDataServer on the 10th tick (100 s),
				// with the DataServer connected and still a league start / reward day
				if (g_ConfigRead.server.GetServerType() == SERVER_INSTANCE && wsDataCli.GetConnect() == TRUE && g_bLabyrinthRankingRenew == 1 &&
					g_Labyrinth.IsPlayLimitTime() == true && ++g_iLabyrinthRankingRenewTimer == 10)
				{
					g_Labyrinth.GDReqLeagueReward();	// dump 140539529
					g_bLabyrinthRankingRenew = 0;
					g_iLabyrinthRankingRenewTimer = 0;
				}
			}
			break;
		case WM_LABYRINTH_LEAGUE_PROC:	// dump 140538D98 (timer 1009, once 1 s after the start)
			// the dump first sends C1 03 0x40 to the ExDataServer (1403D71D0, registry no_aplica: our DataServer has no request for it)
			if (g_ConfigRead.server.GetServerType() == SERVER_INSTANCE && g_Labyrinth.IsPlayLimitTime() == true)
			{
				g_Labyrinth.GDReqLeagueReward();	// dump 140538DB7
			}
			break;
		case WM_BATTLECORE_PROCESS:
			if (g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE)
			{
				g_UnityBattleField.GDObserverLogoutManager();
			}
			break;
		case WM_LOG_DATE_CHANGE:	// dump 140539556..140539857 (timer 1003, 1 min)
			if (g_Log.LogDateChange() == TRUE)
			{
				g_ItemDropControl.DayChange();	// dump 140539563: the hearts of the day
				g_SeasonPassMng.DayChange();	// dump 140539569: missions of the day, horn drops
				g_ResetSystem.DayChange();	// dump 14053956E
				g_DailyRewards.DayChange();	// dump 140539573
				g_LuaPlugin.TimerProcess(3);	// onTimerProcessDayChange (dump 14053957D)

				if (g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE)
				{
					if (g_ChaosCastleFinal.IsRankingResetDay() == true)	// S22 ResetDay (dump TimerProcQueue 140539596)
					{
						g_ChaosCastleFinal.GD_Reset_CCF_Ranking();
					}

					g_ChaosCastleFinal.GD_Renew_CCF_Ranking(g_ChaosCastleFinal.CCF_Ranking_DayType());
					g_ChaosCastleFinal.m_FirstRankingInfoLoad = false;

					if (g_ChaosCastleFinal.m_bFinalDayEnd == true)
					{
						g_ChaosCastleFinal.m_bFinalDayEnd = false;
					}

					g_ChaosCastleFinal.m_bCCF_EVENT_ENABLE = false;
					ChaosCastleFinal::m_bCCFDayChange = true;

					g_Log.Add("[ChaosCastleFinal][End of Day] Preparing for reset.");

					if (g_DevilSquareFinal.WhatIsTodayTypeOfDSF() == 0)
					{
						g_Log.Add("[DevilSquareFinal] Not a DSF Day - disable Event");	// dump TimerProcQueue timer 1003
						g_DevilSquareFinal.m_bEVENT_ENABLE = false;
					}

					else
					{
						g_Log.Add("[DevilSquareFinal] DSF Day Found - enable Event");
						g_DevilSquareFinal.m_bEVENT_ENABLE = true;
					}
				}

				if (g_ConfigRead.server.GetServerType() == SERVER_MARKET)	// dump 140539632
				{
					g_IllusionTempleLeagueEvent.ITL_DayChange();
				}

				// dump 1405396CA: on a league start / reward day the ranking renew request waits 10 ticks of timer 1011
				if (g_ConfigRead.server.GetServerType() == SERVER_INSTANCE && g_Labyrinth.IsPlayLimitTime() == true)
				{
					g_bLabyrinthRankingRenew = 1;
					g_Log.Add("[LABYRINTH_R] Preparing for Ranking Renew");
				}

				g_EventMapPoint.DayChange();	// dump 1405396FB: daily event map entry counts
			}

			// dump 14053980E: the play time event of every logged object, each minute, day change or not
			for (int n = g_ConfigRead.server.GetObjectStartUserIndex(); n < g_ConfigRead.server.GetObjectMax(); n++)
			{
				if (gObj[n].Connected >= PLAYER_LOGGED)
				{
					g_PlayTimeEvent.Process(&gObj[n]);	// dump 140539838
				}
			}
			break;
		case WM_EVENTSETBASE_PROCESS:
			gEventMSetBase.Run();
			g_LuaPlugin.TimerProcess(1);	// onTimerProcessMinute (dump timer 1015)
			break;
		case WM_LUA_HOUR_PROCESS:
			g_LuaPlugin.TimerProcess(2);	// onTimerProcessHour (dump timer 1020)
			break;
		default:
			break;
	}

	if (i64PassStart != 0)	// dump 140539984: [MonsterMove] PerfLog, 0 AI pass, 1 move pass, 2 the others
	{
		g_PathTrace.Pass((nEventID == WM_MONSTER_AND_MSG_PROC) ? 0 : ((nEventID == WM_MOVE_MONSTER_PROC) ? 1 : 2), i64PassStart);
	}

	g_MuTimer.m_MuTimer1.SyncUnlock();
}

// S22 IGC.GameServer_R_dump.exe sub_140539A30: timers 101 (stores and custom ranks of each object, unions; the ManualPlay
// time and the FA:A5 disconnect check run in gObjSecondProc) and 1012 (viewport)
VOID WINAPI TimerProcQueue2(LPVOID lpParameter, BOOL TimerOrWaitFired)
{
	if (g_MuTimer.GetTimerEnd() == TRUE)
	{
		return;
	}

	g_MuTimer.m_MuTimer2.SyncLock();

	int nEventID = (int)lpParameter;

	switch (nEventID)
	{
		case WM_FIRST_MSG_PROCESS:
			// dump 140539B16..140539B55: one loop over every object from index 0, the stores (14046E320, 140539B32) and the FA:B2
			// rank viewport of the same object (1402D7F80, 140539B48), only with the config byte 14135D21A = g_ConfigRead+0x29A,
			// Common.ini [PersonalStore] Enable (CPersonalStore::LoadConfig)
			if (g_PersonalStore.IsEnabled() == true)
			{
				for (int n = 0; n < g_ConfigRead.server.GetObjectMax(); n++)
				{
					g_PersonalStore.SendViewportStores(n);
					g_CustomRankSystem.Run(&gObj[n]);
				}
			}

			for (int n = g_ConfigRead.server.GetObjectStartUserIndex(); n < g_ConfigRead.server.GetObjectMax(); n++)
			{
				gObjUnionUpdateProc(n);
			}
			break;
		case WM_VIEWPORT_PROCESS:
			for (int n = 0; n < g_ConfigRead.server.GetObjectMax(); n++)
			{
				gObjStateSetCreate(n);
			}
			for (int n = 0; n < g_ConfigRead.server.GetObjectMax(); n++)
			{
				gObjViewportListDestroy(n);
			}
			for (int n = 0; n < g_ConfigRead.server.GetObjectMax(); n++)
			{
				gObjViewportListCreate(n);
			}
			for (int n = 0; n < g_ConfigRead.server.GetObjectMax(); n++)
			{
				gObjViewportListProtocol(n);
			}

			gObjSetState();
			break;

		default:
			break;
	}

	g_MuTimer.m_MuTimer2.SyncUnlock();
}

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

