//////////////////////////////////////////////////////////////////////
// EventMapPointIntegrationDS.cpp
#include "stdafx.h"
#include "EventMapPointIntegrationDS.h"
#include "ExDBSubsystems.h"
#include "EDSprotocol.h"
#include "ServerEngine.h"
#include "winutil.h"

EventMapPointIntegrationDS g_EventMapPointIntegrationDS;

// 1400095B0
EventMapPointIntegrationDS::EventMapPointIntegrationDS()
{
}

// 1400095E0
EventMapPointIntegrationDS::~EventMapPointIntegrationDS()
{
}

// S22 IGC.DataServer_dump.exe sub_140009640: same SQL/schema.
// Serialize this owner's shared query for the full operation and close results;
// a failed fetch cannot publish partial/default counts as successful data.
BOOL EventMapPointIntegrationDS::Connect()
{
	std::lock_guard<std::mutex> lock(this->m_QueryLock);

	if(this->m_DBQuery.Connect((LPTSTR)g_Config.CharacterDB.c_str(), (LPTSTR)g_Config.User.c_str(), (LPTSTR)g_Config.Pass.c_str(), (LPSTR)g_Config.SQLServerName.c_str()) == FALSE)
	{
		g_Log.AddC(LOG_MAIN, RGB(0xFF, 0x00, 0x00), "[ERROR] - EXDATASERVER CANNOT CONNECT TO MSSQL (EVENTMAPPOINT)");
		return FALSE;
	}

	return TRUE;
}

// S22 IGC.DataServer_dump.exe sub_1400096E0: same SQL object and
// ten-character name. Copy to a terminated local buffer before SQL_ESCAPE;
// shared query ownership and close behavior remain in this method.
bool EventMapPointIntegrationDS::GetEnterCount(char* szName, BYTE* btBloodCastle, BYTE* btChaosCastle, BYTE* btDevilSquare, BYTE* btDoppelGanger,
											   BYTE* btImperialGuardian, BYTE* btIllusionTempleRenewal, BYTE* btBossBattle, BYTE* btLabyrinth)
{
	if(szName == NULL)
	{
		return false;
	}
	char szCharacterName[MAX_ACCOUNT_LEN + 1]{};
	memcpy(szCharacterName, szName, MAX_ACCOUNT_LEN);

	std::lock_guard<std::mutex> lock(this->m_QueryLock);

	if(this->m_DBQuery.ExecQuery("EXEC IGC_EventMapEnterCount_Get '%s'", SQL_ESCAPE(szCharacterName)) == FALSE)
	{
		this->m_DBQuery.Close();
		return false;
	}

	short sqlReturn = this->m_DBQuery.Fetch();

	if(sqlReturn != SQL_SUCCESS && sqlReturn != SQL_SUCCESS_WITH_INFO)
	{
		this->m_DBQuery.Close();
		return false;
	}

	*btBloodCastle = this->m_DBQuery.GetAsInteger("BloodCastle");
	*btChaosCastle = this->m_DBQuery.GetAsInteger("ChaosCastle");
	*btDevilSquare = this->m_DBQuery.GetAsInteger("DevilSquare");
	*btDoppelGanger = this->m_DBQuery.GetAsInteger("DoppelGanger");
	*btImperialGuardian = this->m_DBQuery.GetAsInteger("ImperialGuardian");
	*btIllusionTempleRenewal = this->m_DBQuery.GetAsInteger("IllusionTempleRenewal");
	*btBossBattle = this->m_DBQuery.GetAsInteger("BossBattle");
	*btLabyrinth = this->m_DBQuery.GetAsInteger("Labyrinth");

	this->m_DBQuery.Close();
	return true;
}

// S22 IGC.DataServer_dump.exe sub_140009810: same SQL object and
// ten-character name. Copy to a terminated local buffer before SQL_ESCAPE;
// shared query ownership and close behavior remain in this method.
void EventMapPointIntegrationDS::SetEnterCount(char* szName, BYTE btBloodCastle, BYTE btChaosCastle, BYTE btDevilSquare, BYTE btDoppelGanger,
											   BYTE btImperialGuardian, BYTE btIllusionTempleRenewal, BYTE btBossBattle, BYTE btLabyrinth)
{
	if(szName == NULL)
	{
		return;
	}
	char szCharacterName[MAX_ACCOUNT_LEN + 1]{};
	memcpy(szCharacterName, szName, MAX_ACCOUNT_LEN);

	std::lock_guard<std::mutex> lock(this->m_QueryLock);

	this->m_DBQuery.ExecQuery("EXEC IGC_EventMapEnterCount_Set '%s', %d, %d, %d, %d, %d, %d, %d, %d", SQL_ESCAPE(szCharacterName),
							  btBloodCastle, btChaosCastle, btDevilSquare, btDoppelGanger, btImperialGuardian, btIllusionTempleRenewal, btBossBattle, btLabyrinth);
	this->m_DBQuery.Close();
}

// S22 IGC.DataServer_dump.exe sub_1400098B0: same SQL/schema.
// Serialize this owner's shared query for the full operation and close results;
// a failed fetch cannot publish partial/default counts as successful data.
void EventMapPointIntegrationDS::ResetEnterLimit()
{
	std::lock_guard<std::mutex> lock(this->m_QueryLock);

	this->m_DBQuery.ExecQuery("UPDATE IGC_EventMapEnterLimit SET BloodCastle = 0, ChaosCastle = 0, DevilSquare = 0, DoppelGanger = 0, ImperialGuardian = 0, IllusionTempleRenewal = 0, BossBattle = 0, Labyrinth = 0");
	this->m_DBQuery.Close();
}

// 1400098C0: server kind (login +0x48 of the GameServer) that runs the event of FD:01
// (1 CC, 2 BC, 3 DS, 4 IG, 6 ITR, 7 DG -> 3 market; 9 Crywolf -> 1 castle; others 0)
int EventRemainTimeGetServerKind(int iEventType)
{
	switch ( iEventType )
	{
		case 1:
		case 2:
		case 3:
		case 4:
		case 6:
		case 7:
			return 3;
		case 9:
			return 1;
	}

	return 0;
}

// 14003C2B0: C2 FD:00, relayed as is to every GameServer of the server group of the sender (sender included)
void GDEventMapRelayGroup(int aIndex, LPBYTE aRecv)
{
	if ( aRecv == NULL )
	{
		return;
	}

	for ( int i = 0; i < MAX_SERVER; i++ )
	{
		if ( ExDBIsLoggedGameServer(i) == false )
		{
			continue;
		}

		if ( g_ServerMng.GetServer(i)->m_ServerGroup != g_ServerMng.GetServer(aIndex)->m_ServerGroup )
		{
			continue;
		}

		DataSend(i, aRecv, MAKEWORD(aRecv[2], aRecv[1]));
	}
}

// 14003C350: FD:01 to the first GameServer of the group that runs the event (server kind of 1400098C0)
void GDReqEventRemainTime(int aIndex, SDHP_REQ_EVENT_REMAIN_TIME * lpMsg)
{
	if ( lpMsg == NULL )
	{
		return;
	}

	SDHP_EVENT_REMAIN_TIME_QUERY pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xFD, 0x01, sizeof(pMsg));

	pMsg.iServerCode = g_ServerMng.GetServer(aIndex)->m_ServerCode;
	pMsg.aIndex = lpMsg->aIndex;
	memcpy(pMsg.szAccountID, lpMsg->szAccountID, sizeof(pMsg.szAccountID));
	memcpy(pMsg.szName, lpMsg->szName, sizeof(pMsg.szName));
	pMsg.btEventType = lpMsg->btEventType;
	pMsg.btParam = lpMsg->btParam;

	for ( int i = 0; i < MAX_SERVER; i++ )
	{
		if ( ExDBIsLoggedGameServer(i) == false )
		{
			continue;
		}

		if ( g_ServerMng.GetServer(aIndex)->m_ServerGroup != g_ServerMng.GetServer(i)->m_ServerGroup )
		{
			continue;
		}

		if ( g_ServerMng.GetServer(i)->m_ServerKind != EventRemainTimeGetServerKind(lpMsg->btEventType) )
		{
			continue;
		}

		DataSend(i, (LPBYTE)&pMsg, sizeof(pMsg));
		break;
	}
}

// 14003C4A0: FD:02 back to the GameServer of the user (same group, ServerCode of the answer)
void GDAnsEventRemainTime(int aIndex, SDHP_EVENT_REMAIN_TIME_INFO * lpMsg)
{
	if ( lpMsg == NULL )
	{
		return;
	}

	SDHP_ANS_EVENT_REMAIN_TIME pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xFD, 0x02, sizeof(pMsg));

	pMsg.aIndex = lpMsg->aIndex;
	memcpy(pMsg.szAccountID, lpMsg->szAccountID, sizeof(pMsg.szAccountID));
	memcpy(pMsg.szName, lpMsg->szName, sizeof(pMsg.szName));
	pMsg.btEventType = lpMsg->btEventType;
	pMsg.btParam = lpMsg->btParam;
	pMsg.btEnteredUser = lpMsg->btEnteredUser;
	pMsg.wRemainTime = lpMsg->wRemainTime;
	pMsg.btExtra = lpMsg->btExtra;

	for ( int i = 0; i < MAX_SERVER; i++ )
	{
		if ( ExDBIsLoggedGameServer(i) == false )
		{
			continue;
		}

		if ( g_ServerMng.GetServer(i)->m_ServerGroup != g_ServerMng.GetServer(aIndex)->m_ServerGroup )
		{
			continue;
		}

		if ( g_ServerMng.GetServer(i)->m_ServerCode != lpMsg->iServerCode )
		{
			continue;
		}

		DataSend(i, (LPBYTE)&pMsg, sizeof(pMsg));
	}
}

// S22 IGC.DataServer_dump.exe sub_14003C600: first market peer in the
// source group. SDK selection retains that connection before releasing registry.
// If no peer accepts the request, return existing closed2 instead of hanging.
void GDReqEventMapEnter(int aIndex, SDHP_REQ_EVENTMAP_ENTER* lpMsg)
{
	if(lpMsg == NULL || aIndex < 0 || aIndex >= MAX_SERVER)
	{
		return;
	}
	SDHP_EVENTMAP_ENTER pMsg{};
	PHeadSubSetB((LPBYTE)&pMsg, 0xFD, 0x03, sizeof(pMsg));
	pMsg.aIndex = lpMsg->aIndex;
	memcpy(pMsg.szAccountID, lpMsg->szAccountID, sizeof(pMsg.szAccountID));
	memcpy(pMsg.szName, lpMsg->szName, sizeof(pMsg.szName));
	memcpy(pMsg.btData, lpMsg->btData, sizeof(pMsg.btData));
	int iRecipient = -1;
	EnterCriticalSection(&scriti);
	tagSERVER_ENGINE* lpSource = g_ServerMng.GetServer(aIndex);
	if(ExDBIsLoggedGameServer(aIndex) == true)
	{
		pMsg.iServerCode = lpSource->m_ServerCode;
		for(int i = 0; i < MAX_SERVER; i++)
		{
			tagSERVER_ENGINE* lpTarget = g_ServerMng.GetServer(i);
			CServerConnection* lpConnection = g_ServerMng.GetConnection(i);
			if(ExDBIsLoggedGameServer(i) == true && lpTarget->m_ServerGroup == lpSource->m_ServerGroup && lpTarget->m_ServerKind == 3 && lpConnection != NULL && lpConnection->m_bOccupied && lpConnection->m_bClosing == false && g_ServerMng.RetainWork(i))
			{
				iRecipient = i;
				break;
			}
		}
	}
	LeaveCriticalSection(&scriti);
	if(iRecipient >= 0)
	{
		CServerWorkGuard RecipientWork(iRecipient);
		if(DataSend(iRecipient, (LPBYTE)&pMsg, sizeof(pMsg)) != FALSE)
		{
			return;
		}
	}
	SDHP_ANS_EVENTMAP_ENTER pResult{};
	PHeadSubSetB((LPBYTE)&pResult, 0xFD, 0x04, sizeof(pResult));
	pResult.aIndex = lpMsg->aIndex;
	memcpy(pResult.szAccountID, lpMsg->szAccountID, sizeof(pResult.szAccountID));
	memcpy(pResult.szName, lpMsg->szName, sizeof(pResult.szName));
	memcpy(pResult.btData, lpMsg->btData, sizeof(lpMsg->btData));
	pResult.btData[4] = 2;
	CExDBProtocol::SendToGameServer(aIndex, (LPBYTE)&pResult, sizeof(pResult));
}

// S22 IGC.DataServer_dump.exe sub_14003C750: reply to original source
// code/group. Validate market sender and retain the selected destination in
// the same registry snapshot; the original36-byte reply remains unchanged.
void GDAnsEventMapEnter(int aIndex, SDHP_EVENTMAP_ENTER_INFO* lpMsg)
{
	if(lpMsg == NULL || aIndex < 0 || aIndex >= MAX_SERVER)
	{
		return;
	}
	SDHP_ANS_EVENTMAP_ENTER pMsg{};
	PHeadSubSetB((LPBYTE)&pMsg, 0xFD, 0x04, sizeof(pMsg));
	pMsg.aIndex = lpMsg->aIndex;
	memcpy(pMsg.szAccountID, lpMsg->szAccountID, sizeof(pMsg.szAccountID));
	memcpy(pMsg.szName, lpMsg->szName, sizeof(pMsg.szName));
	memcpy(pMsg.btData, lpMsg->btData, sizeof(pMsg.btData));
	int iRecipient = -1;
	EnterCriticalSection(&scriti);
	tagSERVER_ENGINE* lpSource = g_ServerMng.GetServer(aIndex);
	if(ExDBIsLoggedGameServer(aIndex) == true && lpSource->m_ServerKind == 3)
	{
		for(int i = 0; i < MAX_SERVER; i++)
		{
			tagSERVER_ENGINE* lpTarget = g_ServerMng.GetServer(i);
			CServerConnection* lpConnection = g_ServerMng.GetConnection(i);
			if(ExDBIsLoggedGameServer(i) == true && lpTarget->m_ServerGroup == lpSource->m_ServerGroup && lpTarget->m_ServerCode == lpMsg->iServerCode && lpConnection != NULL && lpConnection->m_bOccupied && lpConnection->m_bClosing == false && g_ServerMng.RetainWork(i))
			{
				iRecipient = i;
				break;
			}
		}
	}
	LeaveCriticalSection(&scriti);
	if(iRecipient < 0)
	{
		return;
	}
	CServerWorkGuard RecipientWork(iRecipient);
	DataSend(iRecipient, (LPBYTE)&pMsg, sizeof(pMsg));
}

// S22 IGC.DataServer_dump.exe sub_14003C8A0: same get procedure and
// original28-byte reply. The real procedure creates missing rows and resets
// previous dates; failed SQL/fetch sends no successful empty result.
void GDReqEventMapEnterCount(int aIndex, PMSG_REQ_EVENTMAP_ENTERCOUNT* lpMsg)
{
	if(lpMsg == NULL)
	{
		return;
	}

	PMSG_EVENTMAP_ENTERCOUNT pMsg{};

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xFD, 0xFB, sizeof(pMsg));

	memcpy(pMsg.szName, lpMsg->szName, sizeof(pMsg.szName));
	pMsg.aIndex = lpMsg->aIndex;

	if(g_EventMapPointIntegrationDS.GetEnterCount(pMsg.szName, &pMsg.btBloodCastle, &pMsg.btChaosCastle, &pMsg.btDevilSquare, &pMsg.btDoppelGanger,
												  &pMsg.btImperialGuardian, &pMsg.btIllusionTempleRenewal, &pMsg.btBossBattle, &pMsg.btLabyrinth) == true)
	{
		CExDBProtocol::SendToGameServer(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
	}
}

// 14003C990: FD:FC save
void GDReqEventMapEnterCountSave(int aIndex, PMSG_EVENTMAP_ENTERCOUNT * lpMsg)
{
	if ( lpMsg == NULL )
	{
		return;
	}

	g_EventMapPointIntegrationDS.SetEnterCount(lpMsg->szName, lpMsg->btBloodCastle, lpMsg->btChaosCastle, lpMsg->btDevilSquare, lpMsg->btDoppelGanger,
		lpMsg->btImperialGuardian, lpMsg->btIllusionTempleRenewal, lpMsg->btBossBattle, lpMsg->btLabyrinth);
}

// 14003C9F0: FD:FE relayed as is to every GameServer of the server group of the packet (+0x06)
void GDEventMapRelayServerGroup(int aIndex, PMSG_EVENTMAP_RELAY * lpMsg)
{
	for ( int i = 0; i < MAX_SERVER; i++ )
	{
		if ( ExDBIsLoggedGameServer(i) == false )
		{
			continue;
		}

		if ( g_ServerMng.GetServer(i)->m_ServerGroup != lpMsg->wServerGroup )
		{
			continue;
		}

		DataSend(i, (LPBYTE)lpMsg, lpMsg->h.size);
	}
}
