//////////////////////////////////////////////////////////////////////
// ExDBSubsystems.cpp
#include "stdafx.h"
#include "ExDBSubsystems.h"
#include "Hooks.h"
#include "ServerEngine.h"
#include "Query.h"
#include "CharacterItemDropDS.h"
#include "EventMapPointIntegrationDS.h"
#include "ItemBankDS.h"
#include "RankingDB.h"
#include "PlayerTop100_DS.h"
#include "RealmItemDropDS.h"
#include "MonsterSoul_DS.h"
#include "MuHelperPlusDS.h"
#include "Labyrinth_DS.h"
#include "PersonalStoreDS.h"

// ---- castle siege guild list (dump: CQuery m_EXDSProtocol+0x1D228 and its CRITICAL_SECTION at +0x7400 of it) ----

class CExDBCastleSiegeDB
{
public:
	CExDBCastleSiegeDB()
	{
		InitializeCriticalSection(&this->m_cs);
	}

	~CExDBCastleSiegeDB()
	{
		DeleteCriticalSection(&this->m_cs);
	}

	CQuery m_DBQuery;
	CRITICAL_SECTION m_cs;
};

static CExDBCastleSiegeDB g_ExDBCastleSiegeDB;

// 1400091A0
BOOL ExDBCastleSiegeDBConnect()
{
	if ( g_ExDBCastleSiegeDB.m_DBQuery.Connect((LPTSTR)g_Config.CharacterDB.c_str(), (LPTSTR)g_Config.User.c_str(), (LPTSTR)g_Config.Pass.c_str(), (LPSTR)g_Config.SQLServerName.c_str()) == FALSE )
	{
		g_Log.AddC(LOG_MAIN, RGB(0xFF, 0x00, 0x00), "[ERROR] - EXDATASERVER CANNOT CONNECT TO MSSQL (CASTLE SIEGE)");
		return FALSE;
	}

	return TRUE;
}

// 140009240: 1 also when the query fails or returns no row (as the dump)
int ExDBCheckSiegeGuildList(char * szGuildName)
{
	CQuery & Query = g_ExDBCastleSiegeDB.m_DBQuery;
	int iResult = 1;

	EnterCriticalSection(&g_ExDBCastleSiegeDB.m_cs);

	if ( Query.ExecQuery("EXEC WZ_CS_CheckSiegeGuildList '%s'", SQL_ESCAPE(szGuildName)) == TRUE )
	{
		short sqlReturn = Query.Fetch();

		if ( sqlReturn != SQL_NO_DATA && sqlReturn != SQL_ERROR )
		{
			iResult = (Query.GetAsInteger(0) != 0) ? 1 : 0;
		}
	}

	g_Log.Add(LOG_MAIN, "[ExDB][CastleDB] Check CastleSiege GuildList = %d", iResult);

	Query.Close();
	LeaveCriticalSection(&g_ExDBCastleSiegeDB.m_cs);

	return iResult;
}

// ---- helpers ----

// GameServer logged on the ExDataServer (head 00 sets SS_GUILD)
bool ExDBIsLoggedGameServer(int aIndex)
{
	tagSERVER_ENGINE * lpServer = g_ServerMng.GetServer(aIndex);

	return lpServer->m_Index != -1 && lpServer->m_Type == ST_EXDATASERVER && lpServer->m_State == SS_GUILD;
}

void ExDBSendToAllGameServers(LPBYTE lpMsg, int iSize)
{
	for ( int i = 0; i < MAX_SERVER; i++ )
	{
		if ( ExDBIsLoggedGameServer(i) == true )
		{
			DataSend(i, lpMsg, iSize);
		}
	}
}

// 140030980 (head 00): channel of the MuHelperPlus hunt areas (140058560)
void ExDBSubsystemsServerLogin(WORD wServerCode, BYTE btServerParam46, WORD wServerParam3A)
{
	g_MuHelperPlusDS.AddChannelInfo(wServerCode, btServerParam46, wServerParam3A);
}

// ---- init / hooks ----

// part of CExDBProtocol::Init 14002F700 (order of the dump)
void ExDBSubsystemsInit()
{
	g_MonsterSoulDS.Init();				// 140056CC0
	g_PersonalStoreDS.Init();			// 14005D660
	ExDBCastleSiegeDBConnect();			// 1400091A0
	g_RealmItemDropDS.Init();			// 140053560
	g_LabyrinthDS.Connect();			// 14004F1E0
	g_PlayerTop100DS.Init();			// 140052870
	g_RankingDB.Connect();				// 140009E40
	g_ItemBankDS.Connect();				// 140009C20
	g_CharacterItemDropDS.Connect();	// 140009380
	g_EventMapPointIntegrationDS.Connect();	// 140009640
}

// CConfig::ReadExternalFiles
void ExDBSubsystemsLoadFiles()
{
	g_MuHelperPlusDS.LoadFile(g_Config.MuHelperPath.c_str());			// 140057FF0
	g_MonsterSoulDS.LoadFile(g_Config.MonsterSoulPath.c_str());			// 140056D00
	g_RealmItemDropDS.LoadFile(g_Config.RealmItemDropPath.c_str());		// 1400536B0
}

// timer 0x3E8
void ExDBSubsystemsSecondProc()
{
	g_MonsterSoulDS.SecondProc();		// 1400577F0
	ExDBGensRankingTimer();				// 140046D00 (between MonsterSoul and RealmItemDrop in the timer of the dump)
	g_RealmItemDropDS.SecondProc();		// 140053B70
	g_MuHelperPlusDS.SecondProc();		// 140059550
	g_PlayerTop100DS.SecondProc();		// 140052960
}

// timer 0x102 on date change
void ExDBSubsystemsDailyProc()
{
	g_CharacterItemDropDS.DailyReset();	// 140009430
}

// CServerMng::DelServer 1400672F0
void ExDBSubsystemsServerDown(int aIndex, WORD wServerCode)
{
	g_MuHelperPlusDS.DelChannelInfo(wServerCode);	// 140058920
	g_PersonalStoreDS.ServerDown(aIndex);			// 14005F010
}

// menu "EventMapEnterLimit Reset"
void ExDBEventMapEnterLimitReset()
{
	g_EventMapPointIntegrationDS.ResetEnterLimit();	// 1400098B0
}

// menu "ItemDrop_Realm Reset"
void ExDBRealmItemDropReset()
{
	g_RealmItemDropDS.Reset();			// 140053C80
}

// ---- protocol ----

// S22 IGC.DataServer_dump.exe sub_14002F950: existing EX dispatch.
// Local FD framing checks original36/40/20/28 entry/count packets before
// passing their payloads, retaining the other event families.
bool ExDBSubsystemsProtocolCore(int aIndex, BYTE HeadCode, LPBYTE aRecv, int iSize)
{
	switch ( HeadCode )
	{
		case 0x4D:
			if ( aRecv[3] == 0x00 )
			{
				GDReqMonsterSoulWeekInfo(aIndex, (PMSG_REQ_MONSTERSOUL_WEEK_INFO *)aRecv);	// 14003B690
			}
			break;
		case 0x4E:
			if ( aRecv[0] == 0xC2 )
			{
				if ( aRecv[4] == 0x11 )
				{
					GDReqCharacterItemDropSave(aIndex, (PMSG_REQ_CHARACTER_ITEM_DROP_SAVE *)aRecv);	// 14003BE50
				}
			}
			else if ( aRecv[0] == 0xC1 )
			{
				if ( aRecv[3] == 0x00 )
				{
					GDReqRealmItemDrop(aIndex, (PMSG_REQ_REALM_ITEM_DROP *)aRecv);	// 14003B790
				}
				else if ( aRecv[3] == 0x10 )
				{
					GDReqCharacterItemDropLoad(aIndex, (PMSG_REQ_CHARACTER_ITEM_DROP_LOAD *)aRecv);	// 14003BD50
				}
			}
			break;
		case 0x77:
			switch ( aRecv[4] )
			{
				case 0x00:
					GDReqLabyrinthInfo(aIndex, (SDHP_REQ_LABYRINTH_INFO *)aRecv);	// 14003B820
					break;
				case 0x01:
					GDReqLabyrinthLeagueInfo(aIndex, (SDHP_REQ_LABYRINTH_INFO *)aRecv);	// 14003B8E0
					break;
				case 0x02:
					GDReqLabyrinthLeagueLog(aIndex, (SDHP_REQ_LABYRINTH_LEAGUE_LOG *)aRecv);	// 14003B980
					break;
				case 0x03:
					GDReqLabyrinthSavePoint(aIndex, (SDHP_REQ_LABYRINTH_SAVE_POINT *)aRecv);	// 14003B9B0
					break;
				case 0x04:
					GDReqLabyrinthLeagueUpdate(aIndex, (SDHP_REQ_LABYRINTH_LEAGUE_UPDATE *)aRecv);	// 14003B9F0
					break;
			}
			break;
		case 0x7C:
			if (aRecv != NULL && iSize >= sizeof(PWMSG_HEAD2) && aRecv[0] == 0xC2)
			{
				GDPersonalStoreProtocol(aIndex, aRecv, iSize);	// subhead +0x04, 00..16 (0E not handled)
			}
			break;
		case 0xBD:
			switch ( aRecv[3] )
			{
				case 0x00:
					GDReqSaveDevilSquareRanking(aIndex, (SDHP_SAVE_DS_RANKING *)aRecv);	// 14003A670
					break;
				case 0x01:
					GDReqSaveBloodCastleRanking(aIndex, (SDHP_SAVE_BC_RANKING *)aRecv);	// 14003A6D0
					break;
				case 0x02:
					GDReqSaveChaosCastleRanking(aIndex, (SDHP_SAVE_CC_RANKING *)aRecv);	// 14003A740
					break;
				case 0x03:
					GDReqSaveIllusionTempleRanking(aIndex, (SDHP_SAVE_IT_RANKING *)aRecv);	// 14003A7B0
					break;
				case 0x04:
					GDReqSaveLastManStandingRanking(aIndex, (SDHP_SAVE_LMS_RANKING *)aRecv);	// 14003A830
					break;
				case 0x05:
					GDReqSaveArcaBattleKillRanking(aIndex, (SDHP_SAVE_KILL_RANKING *)aRecv);	// 14003A890
					break;
				case 0x06:
					GDReqSaveCastleSiegeKillRanking(aIndex, (SDHP_SAVE_KILL_RANKING *)aRecv);	// 14003A8F0
					break;
				case 0x07:
					GDReqSaveCastleSiegeTimeRanking(aIndex, (SDHP_SAVE_CS_TIME_RANKING *)aRecv);	// 14003A950
					break;
				case 0x10:
					GDReqEventRanking(aIndex, (SDHP_REQ_EVENT_RANKING *)aRecv);	// 14003A9B0
					break;
			}
			break;
		case 0xBF:
			if ( aRecv[3] == 0x00 )
			{
				GDMuHelperPlusAreaStatus(aIndex, (SDHP_MUHELPERPLUS_AREA_STATUS *)aRecv);	// 14003AC40
			}
			else if ( aRecv[3] == 0x01 )
			{
				GDReqMuHelperPlusFindGround(aIndex, (SDHP_REQ_MUHELPERPLUS_FIND_GROUND *)aRecv);	// 14003ACC0
			}
			break;
		case 0xFB:
			if ( aRecv[3] == 0x00 )
			{
				g_PlayerTop100DS.SendRanking(aIndex);	// 140053190
			}
			else if ( aRecv[3] == 0x01 )
			{
				g_PlayerTop100DS.SendClassRanking(aIndex);	// 140053280
			}
			break;
		case 0xFC:
			if (aRecv == NULL || iSize < (int)sizeof(PBMSG_HEAD2) || aRecv[0] != 0xC1 || aRecv[1] != iSize || aRecv[2] != 0xFC)
			{
				break;
			}

			if ( aRecv[3] == 0x00 )
			{
				GDReqItemBankLoad(aIndex, (PMSG_REQ_ITEMBANK_LOAD*)aRecv, iSize);	// 14003BC20
			}
			else if ( aRecv[3] == 0x01 )
			{
				GDReqItemBankSave(aIndex, (PMSG_REQ_ITEMBANK_SAVE*)aRecv, iSize);	// 14003BD30
			}
			break;
		case 0xFD:
			if(aRecv == NULL || iSize < sizeof(PBMSG_HEAD2) || (aRecv[0] == 0xC1 && aRecv[1] != iSize) || (aRecv[0] == 0xC2 && (iSize < 8 || MAKE_NUMBERW(aRecv[1], aRecv[2]) != iSize)))
			{
				break;
			}
			if ( aRecv[0] == 0xC2 )
			{
				if ( aRecv[4] == 0x00 )
				{
					GDEventMapRelayGroup(aIndex, aRecv);	// 14003C2B0
				}
			}
			else if ( aRecv[0] == 0xC1 )
			{
				switch ( aRecv[3] )
				{
					case 0x01:
						GDReqEventRemainTime(aIndex, (SDHP_REQ_EVENT_REMAIN_TIME *)aRecv);	// 14003C350
						break;
					case 0x02:
						GDAnsEventRemainTime(aIndex, (SDHP_EVENT_REMAIN_TIME_INFO *)aRecv);	// 14003C4A0
						break;
					case 0x03:
						if(iSize == sizeof(SDHP_REQ_EVENTMAP_ENTER))
						{
							GDReqEventMapEnter(aIndex, (SDHP_REQ_EVENTMAP_ENTER *)aRecv);
						}	// 14003C600
						break;
					case 0x04:
						if(iSize == sizeof(SDHP_EVENTMAP_ENTER_INFO))
						{
							GDAnsEventMapEnter(aIndex, (SDHP_EVENTMAP_ENTER_INFO *)aRecv);
						}	// 14003C750
						break;
					case 0xFB:
						if(iSize == sizeof(PMSG_REQ_EVENTMAP_ENTERCOUNT))
						{
							GDReqEventMapEnterCount(aIndex, (PMSG_REQ_EVENTMAP_ENTERCOUNT *)aRecv);
						}	// 14003C8A0
						break;
					case 0xFC:
						if(iSize == sizeof(PMSG_EVENTMAP_ENTERCOUNT))
						{
							GDReqEventMapEnterCountSave(aIndex, (PMSG_EVENTMAP_ENTERCOUNT *)aRecv);
						}	// 14003C990
						break;
					case 0xFE:
						GDEventMapRelayServerGroup(aIndex, (PMSG_EVENTMAP_RELAY *)aRecv);	// 14003C9F0
						break;
				}
			}
			break;
		default:
			return false;
	}

	return true;
}
