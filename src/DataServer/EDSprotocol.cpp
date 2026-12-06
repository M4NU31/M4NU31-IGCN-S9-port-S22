//////////////////////////////////////////////////////////////////////
// EDSprotocol.cpp
// S22: ExDataServer protocol (CExDBProtocol, m_EXDSProtocol 1402686A0).
// Guild / union / chat / guild matching (A3) / party matching (A4) / gens (F8) handlers.
// Friend / mail / chat room handlers (heads 60..66, 70..74, A0, A2) are in Fprotocol.cpp.
// The 9.5 CExDataServerProtocol code without S22 equivalent was removed (see notes_exdb1.md).
#include "stdafx.h"
#include "EDSprotocol.h"
#include "ServerEngine.h"
#include "MapServerManager.h"
#include "TLog.h"
#include "Config.h"
#include "winutil.h"
#include "giocp.h"
#include "FriendClass.h"
#include "FriendDB.h"
#include <regex>
#include "GuildClass.h"
#include "GuildDB.h"
#include "TUnionEx.h"
#include "GensSystemDS.h"
#include "PartyMatching.h"
#include "ExDBSubsystems.h"
#include "Hooks.h"

// 14003CCF0: std::regex("'") + regex_replace with "''" (9D8E8); the escaped string is not used afterwards
static void ExDBEscapeQuotes(const char * szText)
{
	std::string strText(szText);
	std::string strEscaped = std::regex_replace(strText, std::regex("'"), "''");
	(void)strEscaped;
}

CExDBProtocol m_EXDSProtocol;	// 1402686A0

// ---------------------------------------------------------------------------------------------------

CExDBProtocol::CExDBProtocol()
{
	InitializeCriticalSection(&this->m_RelationShipLock);
	this->m_pFriendThread = NULL;
	this->m_pMailThread = NULL;
	this->m_bFriendThreadStop = false;
	this->m_bMailThreadStop = false;
	this->m_iFriendMax = MAX_FRIEND;
}

CExDBProtocol::~CExDBProtocol()
{
	this->Close();
	DeleteCriticalSection(&this->m_RelationShipLock);
}

BOOL CExDBProtocol::IsGameServer(int aIndex)
{
	if ( aIndex < 0 || aIndex >= MAX_SERVER )
	{
		return FALSE;
	}

	tagSERVER_ENGINE * lpServer = g_ServerMng.GetServer(aIndex);

	return lpServer->m_Index != -1 && lpServer->m_Type == ST_EXDATASERVER && lpServer->m_State == SS_GUILD;
}

// Local SDK send abstraction of S22 IGC.DataServer_dump.exe recipient loops
// such as sub_140038C30. Retain the cache-selected peer under registry.
// Return queue acceptance for settlement bookkeeping; TRUE is not remote receipt.
BOOL CExDBProtocol::SendToGameServer(int aIndex, LPBYTE lpMsg, int iSize)
{
	bool bRecipientRetained = false;
	EnterCriticalSection(&scriti);
	CServerConnection* lpConnection = g_ServerMng.GetConnection(aIndex);

	if (lpConnection != NULL && lpConnection->m_bOccupied == true && lpConnection->m_bClosing == false && IsGameServer(aIndex) == TRUE && g_ServerMng.RetainWork(aIndex) == true)
	{
		bRecipientRetained = true;
	}

	LeaveCriticalSection(&scriti);

	if (bRecipientRetained == false)
	{
		return FALSE;
	}

	CServerWorkGuard RecipientWork(aIndex);
	return DataSend(aIndex, lpMsg, iSize);
}

// Local lease integration of the SDK EX broadcast abstraction. S22 original
// inlined the predicate/send loops in owners such as sub_140031980.
// IsGameServer remains a snapshot predicate; this method retains under the same lock.
void CExDBProtocol::SendToAllGameServers(LPBYTE lpMsg, int iSize, int iExceptIndex)
{
	for (int i = 0; i < MAX_SERVER; i++)
	{
		if (i == iExceptIndex)
		{
			continue;
		}

		bool bRecipientRetained = false;
		EnterCriticalSection(&scriti);
		CServerConnection* lpConnection = g_ServerMng.GetConnection(i);

		if (lpConnection->m_bOccupied == true && lpConnection->m_bClosing == false && CExDBProtocol::IsGameServer(i) == TRUE && g_ServerMng.RetainWork(i) == true)
		{
			bRecipientRetained = true;
		}

		LeaveCriticalSection(&scriti);

		if (bRecipientRetained == false)
		{
			continue;
		}

		CServerWorkGuard RecipientWork(i);
		DataSend(i, lpMsg, iSize);
	}
}

int CExDBProtocol::GetServerCode(int aIndex)
{
	return g_ServerMng.GetServer(aIndex)->m_ServerCode % 20;
}

int CExDBProtocol::GetServerChannel(int aIndex)
{
	int iChannel = g_ServerMng.GetServer(aIndex)->m_ServerCode % 20;

	switch ( g_ServerMng.GetServer(aIndex)->m_ServerKind )
	{
		case 1:
			iChannel = 0xC7;
			break;
		case 2:
			iChannel = 0xC9;
			break;
		case 3:
		case 4:
		case 5:
			iChannel = 0xC8;
			break;
	}

	return iChannel;
}

// S22 IGC.DataServer_dump.exe sub_1400308D0. Snapshot-only lookup: callers
// that send must hold registry across lookup+RetainWork. No reference is acquired here.
int CExDBProtocol::GetChatServer()
{
	int iResult = -1;
	EnterCriticalSection(&scriti);

	for (int i = 0; i < MAX_SERVER; i++)
	{
		CServerConnection* lpConnection = g_ServerMng.GetConnection(i);
		tagSERVER_ENGINE* lpServer = g_ServerMng.GetServer(i);

		if (lpConnection->m_bOccupied == true && lpConnection->m_bClosing == false && lpServer->m_Index != -1 && lpServer->m_Type == ST_EXDATASERVER && lpServer->m_State == SS_CHAT)
		{
			iResult = i;
			break;
		}
	}

	LeaveCriticalSection(&scriti);
	return iResult;
}

// S22 IGC.DataServer_dump.exe sub_140030920. Retain the first selected chat
// connection before releasing registry; guard destruction only retires a counter.
void CExDBProtocol::SendToChatServer(LPBYTE lpMsg, int iSize)
{
	int iChatServer = -1;
	bool bRecipientRetained = false;
	EnterCriticalSection(&scriti);
	iChatServer = this->GetChatServer();

	if (iChatServer != -1 && g_ServerMng.RetainWork(iChatServer) == true)
	{
		bRecipientRetained = true;
	}

	LeaveCriticalSection(&scriti);

	if (bRecipientRetained == false)
	{
		g_Log.AddC(LOG_MAIN, 0xFF, "[ExDB] Error: ChatServer not found");
		return;
	}

	CServerWorkGuard RecipientWork(iChatServer);
	DataSend(iChatServer, lpMsg, iSize);
}

// ---------------------------------------------------------------------------------------------------

// 14002F700
BOOL CExDBProtocol::Init()
{
	if ( g_Config.UseExDataServer == false )
	{
		return FALSE;
	}

	this->m_iFriendMax = MAX_FRIEND;

	g_GuildClass.Init();
	g_FriendClass.Init();
	g_PartyMatching.Init();
	g_GensSystemDS.Init();

	if ( g_GuildDB.Connect() == TRUE )
	{
		g_GuildDB.LoadGuild();
	}

	g_FriendDB.Connect();
	ExDBCastleSiegeDBConnect();
	g_PartyMatchingDB.Connect();

	// the dump interleaves the inits / connections of the S22 modules (MonsterSoul, PersonalStore,
	// RealmItemDrop, PlayerTop100, ...) with the calls above; ExDB-2 groups them here
	ExDBSubsystemsInit();

	this->m_bFriendThreadStop = false;
	this->m_bMailThreadStop = false;

	this->m_pFriendThread = new std::thread(&CExDBProtocol::FriendQueueThread, this);
	this->m_pMailThread = new std::thread(&CExDBProtocol::MailQueueThread, this);

	return TRUE;
}

// 14002F900 (eDataServerClose 14002E590, before DestroyGIocp)
void CExDBProtocol::Close()
{
	if ( this->m_pFriendThread != NULL )
	{
		this->m_bFriendThreadStop = true;

		if ( this->m_pFriendThread->joinable() )
		{
			this->m_pFriendThread->join();
		}

		delete this->m_pFriendThread;
		this->m_pFriendThread = NULL;
	}

	if ( this->m_pMailThread != NULL )
	{
		this->m_bMailThreadStop = true;

		if ( this->m_pMailThread->joinable() )
		{
			this->m_pMailThread->join();
		}

		delete this->m_pMailThread;
		this->m_pMailThread = NULL;
	}
}

// S22 IGC.DataServer_dump.exe sub_1400305B0. Local accepted-work and
// cache ownership correction. Release UserDataLock before the outer close driver.
void CExDBProtocol::FriendQueueThread()
{
	BYTE RecvData[0x2000];
	unsigned int nSize;
	BYTE headcode;
	int uindex;
	int iSessionId;

	memset(RecvData, 0, sizeof(RecvData));

	while (this->m_bFriendThreadStop == false)
	{
		if (this->m_FriendQueue.GetFromQueue(RecvData, &nSize, &headcode, &uindex, &iSessionId) == TRUE)
		{
			CServerWorkGuard WorkGuard(uindex);
			base::ScopedLock UserDataLock(this->m_UserDataLock);

			switch (headcode)
			{
				case 0x02:
					this->FriendLogout((char*)RecvData, uindex);
					break;
				case 0x60:
					this->FriendLogin(uindex, (FHP_FRIENDLIST_REQ*)RecvData);
					break;
				case 0x62:
					this->FriendStateRecv((FHP_FRIEND_STATE_C*)RecvData);
					break;
				case 0x63:
					this->FriendAddRequest(uindex, (FHP_FRIEND_ADD_REQ*)RecvData);
					break;
				case 0x64:
					this->WaitFriendAddRequest(uindex, (FHP_WAITFRIEND_ADD_REQ*)RecvData);
					break;
				case 0x65:
					this->FriendDelRequest(uindex, (FHP_FRIEND_ADD_REQ*)RecvData);
					break;
			}
		}

		g_ServerMng.ProcessDeferredCloseAll();

		std::this_thread::sleep_for(std::chrono::milliseconds(1));
	}
}

// S22 IGC.DataServer_dump.exe sub_1400307A0. Local accepted-work and
// cache ownership correction. Release UserDataLock before the outer close driver.
void CExDBProtocol::MailQueueThread()
{
	BYTE RecvData[0x2000];
	unsigned int nSize;
	BYTE headcode;
	int uindex;
	int iSessionId;

	memset(RecvData, 0, sizeof(RecvData));

	while (this->m_bMailThreadStop == false)
	{
		if (this->m_MailQueue.GetFromQueue(RecvData, &nSize, &headcode, &uindex, &iSessionId) == TRUE)
		{
			CServerWorkGuard WorkGuard(uindex);
			base::ScopedLock UserDataLock(this->m_UserDataLock);

			switch (headcode)
			{
				case 0x70:
					this->FriendMemoSend(uindex, (FHP_FRIEND_MEMO_SEND*)RecvData);
					break;
				case 0x71:
					this->FriendMemoListReq(uindex, (FHP_FRIENDLIST_REQ*)RecvData);
					break;
				case 0x72:
					this->FriendMemoReadReq(uindex, (FHP_FRIEND_MEMO_RECV_REQ*)RecvData);
					break;
				case 0x73:
					this->FriendMemoDelReq(uindex, (FHP_FRIEND_MEMO_RECV_REQ*)RecvData);
					break;
			}
		}

		g_ServerMng.ProcessDeferredCloseAll();

		std::this_thread::sleep_for(std::chrono::milliseconds(1));
	}
}

// S22 IGC.DataServer_dump.exe sub_14002F950. Local ownership correction:
// serialize cache pointer lifetimes with Friend/Mail, timer and Down, not I/O locks.
void CExDBProtocol::ProtocolCore(int aIndex, BYTE HeadCode, LPBYTE aRecv, int iSize)
{
	base::ScopedLock UserDataLock(this->m_UserDataLock);

	switch ( HeadCode )
	{
		case 0x00:
			this->ExDataServerLogin(aIndex, (SDHP_EXDB_SERVERINFO *)aRecv);
			break;
		case 0x02:
			this->GDCharCloseRecv(aIndex, (SDHP_USERCLOSE *)aRecv);
			break;
		case 0x30:
			this->GDGuildCreateSend(aIndex, (SDHP_GUILDCREATE *)aRecv);
			break;
		case 0x31:
			this->GDGuildDestroyRecv(aIndex, (SDHP_GUILDDESTROY *)aRecv);
			break;
		case 0x32:
			this->GDGuildMemberAdd(aIndex, (SDHP_GUILDMEMBERADD *)aRecv);
			break;
		case 0x33:
			this->GDGuildMemberDel(aIndex, (SDHP_GUILDMEMBERDEL *)aRecv);
			break;
		case 0x35:
			this->GDGuildMemberInfoRequest(aIndex, (SDHP_GUILDMEMBER_INFO_REQUEST *)aRecv);
			break;
		case 0x37:
			this->GDGuildScoreUpdate(aIndex, (SDHP_GUILDSCOREUPDATE *)aRecv);
			break;
		case 0x38:
			this->GDGuildNoticeSave(aIndex, (SDHP_GUILDNOTICE *)aRecv);
			break;
		case 0x39:
			this->GDGuildMemberAddWithoutUserIndex(aIndex, (SDHP_GUILDMEMBERADD *)aRecv);
			break;
		case 0x42:
			{
				// 1400316B0: same body as DGGuildMasterListSend with the name of the packet
				char szGuildName[9];
				memcpy(szGuildName, ((SDHP_GUILDMASTER_LIST_REQ *)aRecv)->GuildName, 8);
				szGuildName[8] = 0;
				this->DGGuildMasterListSend(szGuildName);
			}
			break;
		case 0x50:
			this->GDGuildServerGroupChattingSend(aIndex, (EXSDHP_SERVERGROUP_CHATTING_RECV *)aRecv);
			break;
		case 0x51:
			this->GDUnionServerGroupChattingSend(aIndex, (EXSDHP_SERVERGROUP_CHATTING_RECV *)aRecv);
			break;
		case 0x52:
			this->GDGensServerGroupChattingSend(aIndex, (EXSDHP_SERVERGROUP_CHATTING_RECV *)aRecv);
			break;
		case 0x53:
			this->GDServerGroupWhisperSend(aIndex, (EXSDHP_SERVERGROUP_WHISPER_RECV *)aRecv);
			break;
		case 0x54:
			if ( aRecv[3] == 0x01 )
			{
				this->GDReqGuildPeriodBuffInsert((PMSG_REQ_GUILD_PERIODBUFF_INSERT *)aRecv);
			}
			else if ( aRecv[3] == 0x02 )
			{
				this->GDReqGuildPeriodBuffDelete((PMSG_REQ_GUILD_PERIODBUFF_DELETE *)aRecv);
			}
			break;
		case 0x60:
		case 0x62:
		case 0x63:
		case 0x64:
		case 0x65:
			this->m_FriendQueue.AddToQueue(aRecv, iSize, HeadCode, aIndex, 0);
			break;
		case 0x66:
			this->FriendChatRoomCreateReq(aIndex, (FHP_FRIEND_ADD_REQ *)aRecv);
			break;
		case 0x70:
		case 0x71:
		case 0x72:
		case 0x73:
			this->m_MailQueue.AddToQueue(aRecv, iSize, HeadCode, aIndex, 0);
			break;
		case 0x74:
			this->FriendChatRoomInvitationReq(aIndex, (FHP_FRIEND_INVITATION_REQ *)aRecv);
			break;
		case 0xA0:
			this->FCHChatRoomCreateResult((FCHP_CHATROOM_CREATE_RESULT *)aRecv);
			break;
		case 0xA2:
			this->FCHChatRoomInvitationResult((FCHP_CHATROOM_INVITATION_RESULT *)aRecv);
			break;
		case 0xA3:
			switch ( aRecv[3] )
			{
				case 0x00:
					this->GDReqGuildMatchingList(aIndex, (_stReqGuildMatchingList *)aRecv);
					break;
				case 0x01:
					this->GDReqGuildMatchingListSearchWord(aIndex, (_stReqGuildMatchingList *)aRecv);
					break;
				case 0x02:
					this->GDReqRegGuildMatchingList(aIndex, (_stReqGuildMatchingData *)aRecv);
					break;
				case 0x03:
					this->GDReqDelMatchingList(aIndex, (_stReqDelGuildMatchingList *)aRecv);
					break;
				case 0x04:
					this->GDReqJoinGuildMatchingList(aIndex, (_stRegWaitGuildMatching *)aRecv);
					break;
				case 0x05:
					this->GDReqCancelJoinGuildMatching(aIndex, (_stReqDelWaitGuildMatchingList *)aRecv);
					break;
				case 0x06:
					this->GDReqAllowJoinGuildMatching(aIndex, (_stReqAllowJoinGuildMatching *)aRecv);
					break;
				case 0x07:
					this->GDReqWaitGuildMatchingList(aIndex, (_stReqWaitGuildMatchingList *)aRecv);
					break;
				case 0x08:
					this->GDReqGetWaitStateListGuildMatching(aIndex, (_stReqWaitStateListGuildMatching *)aRecv);
					break;
			}
			break;
		case 0xA4:
			switch ( aRecv[3] )
			{
				case 0x00:
					this->GDReqRegWantedPartyMember(aIndex, (_stReqRegWantedPartyMember *)aRecv);
					break;
				case 0x01:
					this->GDReqGetPartyMatchingList(aIndex, (_stReqGetPartyMatchingList *)aRecv);
					break;
				case 0x02:
					this->GDReqJoinMemberPartyMatching(aIndex, (_stReqJoinMemberPartyMatching *)aRecv);
					break;
				case 0x03:
					this->GDReqJoinMemberStateList(aIndex, (_stReqPartyMatchingName *)aRecv);
					break;
				case 0x04:
					this->GDReqWaitListPartyMatching(aIndex, (_stReqPartyMatchingName *)aRecv);
					break;
				case 0x05:
					this->GDReqAcceptMemberJoin(aIndex, (_stReqAddPartyMember *)aRecv);
					break;
				case 0x06:
					this->GDReqCancelPartyMatching(aIndex, (_stReqCancelPartyMatching *)aRecv);
					break;
				case 0x07:
					this->GDReqDeletePartyUser(aIndex, (_stReqDelPartyUserPartyMatching *)aRecv);
					break;
				case 0x11:
					this->GDReqSendPartyMemberList((_stReqSendPartyMemberList *)aRecv);
					break;
				case 0x12:
					this->GDReqChattingPartyMatching((_stReqChattingPartyMatching *)aRecv);
					break;
				case 0x13:
					this->GDReqPartyLeaderChange(aIndex, (SDHP_REQ_PARTY_LEADER_CHANGE *)aRecv);
					break;
				case 0x15:
					this->GDReqMuHelperPartyAssist((SDHP_REQ_MUHELPER_PARTY_ASSIST *)aRecv);
					break;
				case 0x16:
					this->GDReqMuHelperPartySettings(aIndex, (SDHP_REQ_MUHELPER_PARTY_SETTINGS *)aRecv);
					break;
				case 0x17:
					this->GDSaveMuHelperPartySettings((SDHP_SAVE_MUHELPER_PARTY_SETTINGS *)aRecv);
					break;
				case 0x18:
					this->GDReqPartyMemberMove(aIndex, (SDHP_REQ_PARTY_MEMBER_MOVE *)aRecv);
					break;
				case 0x19:
					this->GDReqPartySummon((SDHP_REQ_PARTY_SUMMON *)aRecv);
					break;
				case 0x20:
					this->GDReqMuHelperPartyInvite(aIndex, (SDHP_REQ_MUHELPER_PARTY_INVITE *)aRecv);
					break;
				case 0x21:
					this->GDMuHelperPartyInviteResult((SDHP_MUHELPER_PARTY_INVITE_RESULT *)aRecv);
					break;
			}
			break;
		case 0xC3:
			if ( aRecv[3] == 0x00 || aRecv[3] == 0x01 )
			{
				this->GDSystemMessageMulticast(aIndex, (SDHP_SYSTEM_MESSAGE_MULTICAST *)aRecv);
			}
			else if ( aRecv[3] == 0x10 )
			{
				this->GDServerWhisper(aIndex, (SDHP_SERVER_WHISPER *)aRecv);
			}
			break;
		case 0xE1:
			this->GDGuildReqAssignStatus(aIndex, (EXSDHP_GUILD_ASSIGN_STATUS_REQ *)aRecv);
			break;
		case 0xE2:
			this->GDGuildReqAssignType(aIndex, (EXSDHP_GUILD_ASSIGN_TYPE_REQ *)aRecv);
			break;
		case 0xE5:
			this->GDRelationShipReqJoin(aIndex, (EXSDHP_RELATIONSHIP_REQ *)aRecv);
			break;
		case 0xE6:
			this->GDRelationShipReqBreakOff(aIndex, (EXSDHP_RELATIONSHIP_REQ *)aRecv);
			break;
		case 0xE9:
			this->GDUnionListRecv(aIndex, (EXSDHP_UNION_LIST_REQ *)aRecv);
			break;
		case 0xEB:
			if ( aRecv[3] == 0x01 )
			{
				this->GDRelationShipReqKickOutUnionMember(aIndex, (EXSDHP_KICKOUT_UNIONMEMBER_REQ *)aRecv);
			}
			break;
		case 0xF8:
			switch ( aRecv[3] )
			{
				case 0x01:
					g_GensSystemDS.GDReqGensInfo(aIndex, (_tagPMSG_REQ_ABUSING_INFO *)aRecv);			// 140035990
					break;
				case 0x03:
					g_GensSystemDS.GDReqRegGensMember(aIndex, (_tagPMSG_REQ_REG_GENS_MEMBER_EXDB *)aRecv);	// 140035970
					break;
				case 0x05:
					g_GensSystemDS.GDReqSecedeGensMember(aIndex, (_tagPMSG_REQ_SECEDE_GENS_MEMBER_EXDB *)aRecv);	// 140035980
					break;
				case 0x07:
					g_GensSystemDS.GDReqSaveContributePoint((_tagPMSG_REQ_SAVE_CONTRIBUTE_POINT_EXDB *)aRecv);	// 1400359A0
					break;
				case 0x08:
					g_GensSystemDS.GDReqSaveAbusingKillUserName((_tagPMSG_REQ_SAVE_ABUSING_KILLUSER_EXDB *)aRecv);	// 1400359B0
					break;
				case 0x09:
					g_GensSystemDS.GDReqAbusingInfo(aIndex, (_tagPMSG_REQ_ABUSING_INFO *)aRecv);		// 1400359C0
					break;
				case 0x0C:
					g_GensSystemDS.GDReqGensRewardCheck(aIndex, (_tagPMSG_REQ_GENS_REWARD_CHECK_EXDB *)aRecv);	// 1400359D0
					break;
				case 0x0E:
					g_GensSystemDS.GDReqGensRewardComplete((_tagPMSG_REQ_GENS_REWARD_COMPLETE_EXDB *)aRecv);	// 1400359E0
					break;
				case 0x0F:
					g_GensSystemDS.GDReqGensMemberCount(aIndex, (_tagPMSG_REQ_GENS_MEMBER_COUNT *)aRecv);	// 1400359F0
					break;
				case 0x12:
					g_GensSystemDS.ManualRefreshRanking(1);											// 140035A00 (Game Master)
					break;
				case 0x13:
					g_GensSystemDS.GDReqGensRewardDay(aIndex, (_tagPMSG_REQ_GENS_REWARD_DAY *)aRecv);	// 140035A10
					break;
			}
			break;
		case 0xFA:
			this->GDReqGuildBuffInfo(aIndex, (PMSG_REQ_GUILD_BUFF_INFO *)aRecv);
			break;
		case 0x4D:
		case 0x4E:
		case 0x77:
		case 0x7C:
		case 0xBD:
		case 0xBF:
		case 0xFB:
		case 0xFC:
		case 0xFD:
			ExDBSubsystemsProtocolCore(aIndex, HeadCode, aRecv, iSize);
			break;
	}
}

// ---------------------------------------------------------------------------------------------------
// 00 / 02

// S22 IGC.DataServer_dump.exe sub_140030980. Registry publication matches
// the selectors above; the original duplicate predicate and Type1/Type2 values stay.
// Only the pure map lookup is nested under registry; its private map lock has no
// current reverse registry/send path. Logs and subsystem callbacks remain outside.
void CExDBProtocol::ExDataServerLogin(int aIndex, SDHP_EXDB_SERVERINFO* lpMsg)
{
	CServerConnection* lpConnection = g_ServerMng.GetConnection(aIndex);

	if (lpConnection == NULL)
	{
		return;
	}

	tagSERVER_ENGINE* lpServer = g_ServerMng.GetServer(aIndex);
	SDHP_EXDB_SERVERINFO_RESULT pResult{};
	PHeadSetB((LPBYTE)&pResult, 0x00, sizeof(pResult));
	pResult.Result = 1;
	pResult.CanJoinPartyWhileOppositeGens = g_GensSystemDS.m_bCanJoinPartyWhileOppositeGens;
	pResult.CanJoinGuildWhileOppositeGens = g_GensSystemDS.m_bCanJoinGuildWhileOppositeGens;
	pResult.CanJoinUnionWhileOppositeGens = g_GensSystemDS.m_bCanJoinUnionWhileOppositeGens;
	pResult.PersonalStoreCoinType = g_Config.PersonalStoreCoinType;

	if (lpMsg->Type == 1)
	{
		EnterCriticalSection(&scriti);

		if (lpConnection->m_bOccupied == false)
		{
			LeaveCriticalSection(&scriti);
			return;
		}

		for (int i = 0; i < MAX_SERVER; i++)
		{
			tagSERVER_ENGINE* lpOtherServer = g_ServerMng.GetServer(i);

			if (lpOtherServer->m_Index != -1 && lpOtherServer->m_State == SS_GUILD && lpOtherServer->m_ServerCode == lpMsg->ServerCode)
			{
				pResult.Result = 0;
				break;
			}
		}

		if (pResult.Result == 1)
		{
			lpServer->m_State = SS_GUILD;
			lpServer->m_ServerCode = lpMsg->ServerCode;
			lpServer->m_ServerKind = (BYTE)lpMsg->ServerKind;
			lpServer->m_ServerGroup = (WORD)g_MapServerManager.GetMapSvrGroup(lpMsg->ServerCode);
		}

		LeaveCriticalSection(&scriti);

		if (pResult.Result == 0)
		{
			g_Log.AddC(LOG_MAIN, 0xFF, "[ExDB] GameServer with ServerCode[%d] is already connected.", lpMsg->ServerCode);
		}
		else
		{
			g_Log.Add(LOG_MAIN, "[ExDB] GameServer [%s] with ServerCode[%d] connected.", GetServerKindName(lpMsg->ServerKind), lpMsg->ServerCode);
			ExDBSubsystemsServerLogin(lpMsg->ServerCode, lpMsg->btUnk46, lpMsg->wUnk3A);
		}
	}
	else if (lpMsg->Type == 2)
	{
		EnterCriticalSection(&scriti);

		if (lpConnection->m_bOccupied == false)
		{
			LeaveCriticalSection(&scriti);
			return;
		}

		lpServer->m_State = SS_CHAT;
		LeaveCriticalSection(&scriti);
		g_Log.AddC(LOG_MAIN, 0x90EE90, "[ChatServer] Chat Server Connected");
	}

	DataSend(aIndex, (LPBYTE)&pResult, sizeof(pResult));
}

// S22 IGC.DataServer_dump.exe sub_140030BC0. Local correction: late close
// applies only to cache bindings still owned by the originating EX connection.
void CExDBProtocol::GDCharCloseRecv(int aIndex, SDHP_USERCLOSE * aRecv)
{
	char szName[11];
	char szGuildName[9];

	memset(szName, 0, sizeof(szName));
	memset(szGuildName, 0, sizeof(szGuildName));
	memcpy(szName, aRecv->CharName, 10);
	memcpy(szGuildName, aRecv->GuildName, 8);

	FRIEND_MASTER* lpUser = g_FriendClass.SearchUser(szName);

	if (lpUser != NULL && lpUser->m_sServer != aIndex)
	{
		return;
	}

	if ( g_PartyMatching.DisconnectMember(szName, aIndex) == 1 )
	{
		PARTYMATCHING_PARTYDATA * lpParty = g_PartyMatching.GetPartyDataByMember(szName);

		if ( lpParty != NULL )
		{
			g_PartyMatchingDB.DisconnectPartyMember(lpParty->m_UserData[0].szUserName, szName);
			this->SendPartyMemberList(lpParty->m_UserData[0].szUserName, FALSE);
		}
	}

	g_PartyMatchingDB.DeleteWaitPartyMatchingList(szName);

	if ( strlen(szName) >= 4 )
	{
		this->m_FriendQueue.AddToQueue((LPBYTE)szName, 11, 0x02, aIndex, 0);
	}

	if ( aRecv->Type != 1 )
	{
		g_GuildClass.ResetUserIndex(szGuildName, szName, aIndex);
		g_Log.Add(LOG_MAIN, "[ExDB] member close: [%s]", szName);
		SendToAllGameServers((LPBYTE)aRecv, aRecv->h.size, -1);
	}
}

// ---------------------------------------------------------------------------------------------------
// guild

// 140030D50
void CExDBProtocol::GDGuildCreateSend(int aIndex, SDHP_GUILDCREATE * aRecv)
{
	SDHP_GUILDCREATE_RESULT pResult;
	char szGuildName[9];
	char szMaster[11];

	memset(&pResult, 0, sizeof(pResult));
	PHeadSetB((LPBYTE)&pResult, 0x30, sizeof(pResult));

	memset(szGuildName, 0, sizeof(szGuildName));
	memset(szMaster, 0, sizeof(szMaster));
	memcpy(szGuildName, aRecv->GuildName, 8);
	memcpy(szMaster, aRecv->Master, 10);

	pResult.NumberH = aRecv->NumberH;
	pResult.NumberL = aRecv->NumberL;
	memcpy(pResult.Master, szMaster, 10);
	memcpy(pResult.GuildName, szGuildName, 8);
	memcpy(pResult.Mark, aRecv->Mark, sizeof(pResult.Mark));
	pResult.btGuildType = aRecv->btGuildType;

	if ( strlen(szGuildName) < 4 )
	{
		g_Log.AddC(LOG_MAIN, 0x2222B2, "[ExDB] GuildName is too short [%s]", szGuildName);
		pResult.Result = 2;
		pResult.Flag = 1;
		DataSend(aIndex, (LPBYTE)&pResult, sizeof(pResult));
		return;
	}

	if ( strlen(szMaster) < 3 )
	{
		g_Log.AddC(LOG_MAIN, 0x2222B2, "[ExDB] GuildMaster Name is too short [%s]", szMaster);
		pResult.Result = 2;
		pResult.Flag = 1;
		DataSend(aIndex, (LPBYTE)&pResult, sizeof(pResult));
		return;
	}

	if ( SpaceSyntexCheck(szGuildName) == FALSE )
	{
		pResult.Result = 4;
		pResult.Flag = 1;
		DataSend(aIndex, (LPBYTE)&pResult, sizeof(pResult));
		return;
	}

	if ( SQLSyntexCheck(szGuildName) == FALSE )
	{
		pResult.Result = 5;
		pResult.Flag = 1;
		DataSend(aIndex, (LPBYTE)&pResult, sizeof(pResult));
		return;
	}

	if ( PercentSyntaxCheck(szGuildName) == FALSE )
	{
		pResult.Result = 6;
		pResult.Flag = 1;
		DataSend(aIndex, (LPBYTE)&pResult, sizeof(pResult));
		return;
	}

	int iResult = g_GuildDB.CreateDBGuild(szGuildName, szMaster, aRecv->Mark);

	if ( iResult != 0 )
	{
		switch ( iResult )
		{
			case 1:
				g_Log.Add(LOG_MAIN, "[ExDB] Error: Guild create failed Guild:[%s] Master:[%s]", szGuildName, szMaster);
				break;
			case 2:
				g_Log.Add(LOG_MAIN, "[ExDB] Error: Already member Guild:[%s] Master:[%s]", szGuildName, szMaster);
				pResult.Result = 3;
				break;
			case 3:
				g_Log.Add(LOG_MAIN, "[ExDB] Error: (DB) Already member Guild:[%s] Master:[%s]", szGuildName, szMaster);
				pResult.Result = 3;
				break;
			case 4:
				g_Log.Add(LOG_MAIN, "[ExDB] Error: (DB) Guild exists :[%s] Master:[%s]", szGuildName, szMaster);
				pResult.Result = 0;
				break;
			default:
				g_Log.Add(LOG_MAIN, "[ExDB] Error: Unknown error Guild:[%s] Master:[%s]", szGuildName, szMaster);
				break;
		}

		pResult.Flag = 1;
		DataSend(aIndex, (LPBYTE)&pResult, sizeof(pResult));
		return;
	}

	int iGuildNumber = g_GuildDB.GetDBGuildNumber(szGuildName);

	pResult.GuildNumber = iGuildNumber;
	pResult.Result = 1;

	GUILD_INFO_STRUCT * lpGuild = g_GuildClass.AddGuild(iGuildNumber, szGuildName, aRecv->Mark, szMaster, NULL, -1);

	if ( lpGuild == NULL )
	{
		return;
	}

	g_UnionEx.AddUnion(iGuildNumber, lpGuild);

	if ( g_GuildDB.UpdateGuildMemberStatus(szGuildName, szMaster, 0x80) == FALSE )
	{
		g_Log.Add(LOG_MAIN, "[ExDB] Error: UpdateGuildMemberStatus :[%s] Master:[%s]", szGuildName, szMaster);
		pResult.Result = 0;
		pResult.Flag = 1;
		DataSend(aIndex, (LPBYTE)&pResult, sizeof(pResult));
		return;
	}

	if ( g_GuildDB.UpdateGuildType(szGuildName, aRecv->btGuildType) == FALSE )
	{
		g_Log.Add(LOG_MAIN, "[ExDB] Error: UpdateGuildType :[%s] Master:[%s]", szGuildName, szMaster);
		pResult.Result = 0;
		pResult.Flag = 1;
		DataSend(aIndex, (LPBYTE)&pResult, sizeof(pResult));
		return;
	}

	pResult.btGuildType = aRecv->btGuildType;

	for ( int i = 0; i < MAX_SERVER; i++ )
	{
		if ( IsGameServer(i) == TRUE )
		{
			pResult.Flag = (i == aIndex) ? 1 : 0;
			DataSend(i, (LPBYTE)&pResult, sizeof(pResult));
		}
	}

	this->DGGuildMemberInfoSend(aIndex, szMaster, GetServerCode(aIndex));
	g_Log.Add(LOG_MAIN, "[ExDB] Guild Created [%s][%s]", szGuildName, szMaster);
}

// 140031170
void CExDBProtocol::GDGuildMemberInfoRequest(int aIndex, SDHP_GUILDMEMBER_INFO_REQUEST * aRecv)
{
	char szName[11];

	memset(szName, 0, sizeof(szName));
	memcpy(szName, aRecv->MemberID, 10);

	this->DGGuildMemberInfoSend(aIndex, szName, GetServerCode(aIndex));
}

// 1400311E0
void CExDBProtocol::DGGuildMemberInfoSend(int aIndex, char * szName, int iServer)
{
	if ( strlen(szName) < 3 )
	{
		g_Log.Add(LOG_MAIN, "[ExDB] Error strlen : Guild Info send %s", szName);
		return;
	}

	GUILD_MEMBER_DB_INFO Info;
	memset(&Info, 0, sizeof(Info));

	if ( g_GuildDB.GetGuildMemberInfo(szName, &Info) != TRUE )
	{
		return;
	}

	char szGuildName[9];
	memset(szGuildName, 0, sizeof(szGuildName));
	memcpy(szGuildName, Info.szGuildName, 8);

	this->DGGuildMasterListSend(szGuildName);

	GUILD_INFO_STRUCT * lpGuild = g_GuildClass.SearchGuild(szGuildName);

	if ( lpGuild == NULL || lpGuild->m_btCount < 1 )
	{
		return;
	}

	this->DGRelationShipListSend(lpGuild, UNION_RELATIONSHIP_UNION, 1, aIndex);
	this->DGRelationShipListSend(lpGuild, UNION_RELATIONSHIP_RIVAL, 1, aIndex);

	SDHP_GUILDMEMBER_INFO pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSetB((LPBYTE)&pMsg, 0x35, sizeof(pMsg));
	memcpy(pMsg.GuildName, szGuildName, 8);
	memcpy(pMsg.MemberID, szName, 10);
	pMsg.btGuildStatus = (BYTE)Info.iStatus;
	pMsg.btGuildType = 0;
	pMsg.pServer = (short)iServer;

	g_Log.Add(LOG_MAIN, "[ExDB] DGGuildMemberInfoSend Name:%s GuildName:%s", szName, szGuildName);

	SendToAllGameServers((LPBYTE)&pMsg, sizeof(pMsg), -1);

	g_GuildClass.SetUserIndex(szGuildName, szName, iServer);
}

// 1400313E0 (also head 42, 1400316B0)
void CExDBProtocol::DGGuildMasterListSend(char * szGuildName)
{
	GUILD_INFO_STRUCT * lpGuild = g_GuildClass.SearchGuild(szGuildName);

	if ( lpGuild == NULL || lpGuild->m_btCount < 1 || lpGuild->m_bGSHasData != 0 )
	{
		return;
	}

	BYTE SendBuff[sizeof(SDHP_GUILDALL_COUNT) + sizeof(SDHP_GUILDALL) * MAX_MEMBER_GUILD];
	SDHP_GUILDALL_COUNT * lpMsg = (SDHP_GUILDALL_COUNT *)SendBuff;
	int iSize = sizeof(SDHP_GUILDALL_COUNT);
	int iCount = 0;

	memset(SendBuff, 0, sizeof(SendBuff));

	for ( int i = 0; i < MAX_MEMBER_GUILD; i++ )
	{
		if ( lpGuild->m_btUse[i] == 0 )
		{
			continue;
		}

		SDHP_GUILDALL * lpEntry = (SDHP_GUILDALL *)&SendBuff[iSize];

		memcpy(lpEntry->MemberID, lpGuild->m_szMemberName[i], 10);
		lpEntry->MemberID[10] = 0;
		lpEntry->btGuildStatus = (BYTE)lpGuild->m_iStatus[i];
		lpEntry->pServer = lpGuild->m_sServer[i];

		iSize += sizeof(SDHP_GUILDALL);
		iCount++;

		g_Log.Add(LOG_MAIN, "[ExDB] Guild [%s] Member Send [%s]", szGuildName, lpEntry->MemberID);
	}

	PHeadSetW((LPBYTE)lpMsg, 0x36, iSize);
	lpMsg->Number = lpGuild->m_iNumber;
	memcpy(lpMsg->GuildName, lpGuild->m_szGuildName, 8);
	memcpy(lpMsg->Master, lpGuild->m_szMemberName[0], 10);
	memcpy(lpMsg->Mark, lpGuild->m_Mark, sizeof(lpMsg->Mark));
	lpMsg->score = lpGuild->m_iScore;
	lpMsg->btGuildType = lpGuild->m_btGuildType;
	lpMsg->iGuildUnion = lpGuild->m_iUnionGuild;
	lpMsg->iGuildRival = lpGuild->m_iRivalGuild;
	lpMsg->Count = iCount;

	if ( lpGuild->m_iRivalGuild != 0 )
	{
		GUILD_INFO_STRUCT * lpRival = g_GuildClass.SearchGuild_Number(lpGuild->m_iRivalGuild);

		if ( lpRival != NULL )
		{
			memcpy(lpMsg->szGuildRivalName, lpRival->m_szGuildName, 8);
		}
		else
		{
			lpMsg->szGuildRivalName[0] = 0;
		}
	}

	SendToAllGameServers(SendBuff, iSize, -1);

	lpGuild->m_bGSHasData = 1;

	if ( g_GuildDB.GetGuildMatchingRegCheck(lpGuild->m_iNumber) > 0 )
	{
		this->SendGuildMatchingRegisteredNoti(lpGuild->m_iNumber);

		if ( g_GuildDB.IsApplicantListGuildMatching(lpGuild->m_iNumber) == 1 )
		{
			this->SendGuildMatchingApplicantNoti(lpGuild->m_iNumber);
		}
	}
}

// 140031980
void CExDBProtocol::GDGuildDestroyRecv(int aIndex, SDHP_GUILDDESTROY * aRecv)
{
	SDHP_GUILDDESTROY_RESULT pResult;
	char szGuildName[9];
	char szMaster[11];

	memset(&pResult, 0, sizeof(pResult));
	PHeadSetB((LPBYTE)&pResult, 0x31, sizeof(pResult));

	memset(szGuildName, 0, sizeof(szGuildName));
	memset(szMaster, 0, sizeof(szMaster));
	memcpy(szGuildName, aRecv->GuildName, 8);
	memcpy(szMaster, aRecv->Master, 10);

	pResult.NumberH = aRecv->NumberH;
	pResult.NumberL = aRecv->NumberL;
	memcpy(pResult.GuildName, szGuildName, 8);
	memcpy(pResult.Master, szMaster, 10);

	g_Log.Add(LOG_MAIN, "[ExDB] Guild Delete: %s Master: %s", szGuildName, szMaster);

	if ( strlen(szMaster) < 3 )
	{
		pResult.Result = 3;
		g_Log.AddC(LOG_MAIN, 0x2222B2, "[ExDB] Error: szMaster Length < 3: [%s]", szMaster);
	}

	if ( pResult.Result != 3 && strlen(szGuildName) < 2 )
	{
		pResult.Result = 3;
		g_Log.AddC(LOG_MAIN, 0x2222B2, "[ExDB] Error: szGuildName Length < 2: [%s]", szGuildName);
	}

	if ( pResult.Result != 3 && ExDBCheckSiegeGuildList(szGuildName) == 1 )
	{
		pResult.Result = 3;
		g_Log.AddC(LOG_MAIN, 0x2222B2, "[ExDB] Error: Castle Siege Guild Check TRUE [%s]", szGuildName);
	}

	if ( pResult.Result != 3 )
	{
		GUILD_INFO_STRUCT * lpGuild = g_GuildClass.SearchGuild(szGuildName);

		if ( lpGuild != NULL )
		{
			if ( lpGuild->m_iUnionGuild != 0 && g_UnionEx.BreakOff(lpGuild, UNION_RELATIONSHIP_UNION) == -1 )
			{
				pResult.Result = 3;
			}

			if ( lpGuild->m_iRivalGuild != 0 && g_UnionEx.BreakOff(lpGuild, UNION_RELATIONSHIP_RIVAL) == -1 )
			{
				pResult.Result |= 3;
			}
		}
	}

	if ( pResult.Result != 3 )
	{
		pResult.Result = 2;

		if ( g_GuildDB.IsDBGuildMasterExists(szMaster) == TRUE )
		{
			if ( g_GuildDB.DelAllDBGuildMember(szGuildName) == TRUE )
			{
				if ( g_GuildDB.DelDBGuild(szGuildName) == TRUE )
				{
					pResult.Result = 4;
					g_GuildClass.DeleteGuild(szGuildName);
				}
				else
				{
					g_Log.Add(LOG_MAIN, "[ExDB][DelDBGuild] Failed to delete Guild in DB : %s", szGuildName);
				}
			}
			else
			{
				g_Log.Add(LOG_MAIN, "[ExDB][DelAllDBGuildMember] Failed to delete All GuildMember in DB : %s", szGuildName);
			}
		}
	}

	for ( int i = 0; i < MAX_SERVER; i++ )
	{
		if ( IsGameServer(i) == TRUE )
		{
			pResult.Flag = (i == aIndex) ? 1 : 0;
			DataSend(i, (LPBYTE)&pResult, sizeof(pResult));
		}
	}
}

// 140031C50
void CExDBProtocol::GDGuildMemberAdd(int aIndex, SDHP_GUILDMEMBERADD * aRecv)
{
	SDHP_GUILDMEMBERADD_RESULT pResult;
	char szGuildName[9];
	char szMember[11];

	memset(&pResult, 0, sizeof(pResult));
	PHeadSetB((LPBYTE)&pResult, 0x32, sizeof(pResult));

	memset(szGuildName, 0, sizeof(szGuildName));
	memset(szMember, 0, sizeof(szMember));
	memcpy(szGuildName, aRecv->GuildName, 8);
	memcpy(szMember, aRecv->MemberID, 10);

	pResult.NumberH = aRecv->NumberH;
	pResult.NumberL = aRecv->NumberL;
	memcpy(pResult.GuildName, szGuildName, 8);
	memcpy(pResult.MemberID, szMember, 10);
	pResult.pServer = -1;

	if ( strlen(szMember) < 3 || strlen(szGuildName) < 4 )
	{
		pResult.Result = 0;
		pResult.Flag = 1;
		DataSend(aIndex, (LPBYTE)&pResult, sizeof(pResult));
		return;
	}

	if ( g_GuildDB.IsDBGuildMemberExists(szMember) == TRUE )
	{
		g_Log.Add(LOG_MAIN, "[ExDB][CheckDBGuildMember] %s already exists in GuildMember.", szMember);
		pResult.Result = 4;
		pResult.Flag = 1;
		DataSend(aIndex, (LPBYTE)&pResult, sizeof(pResult));
		return;
	}

	int iLeaveDays = g_GuildDB.GetGuildLeaveDays(szMember);

	if ( iLeaveDays > -1 && iLeaveDays < g_Config.GuildReJoinDaysLimit )
	{
		g_Log.Add(LOG_MAIN, "[ExDB][CheckDBGuildMember] %s has Guild Join/Leave TimeLimit.", szMember);
		pResult.Result = 0x64;
		pResult.Flag = 1;
		DataSend(aIndex, (LPBYTE)&pResult, sizeof(pResult));
		return;
	}

	if ( g_GuildDB.AddDBGuildMember(szGuildName, szMember) == FALSE )
	{
		g_Log.Add(LOG_MAIN, "[ExDB][AddDBGuildMember] Failed to participate in %s Guild : %s", szGuildName, szMember);
		pResult.Result = 4;
		pResult.Flag = 1;
		DataSend(aIndex, (LPBYTE)&pResult, sizeof(pResult));
		return;
	}

	GUILD_INFO_STRUCT * lpGuild = g_GuildClass.AddMember(szGuildName, szMember, 0);

	if ( lpGuild == NULL )
	{
		g_Log.Add(LOG_MAIN, "[ExDB] Error: Guild add member failed.");
		pResult.Result = 0;
		pResult.Flag = 1;
		DataSend(aIndex, (LPBYTE)&pResult, sizeof(pResult));
		return;
	}

	pResult.Result = 1;
	pResult.pServer = (short)GetServerCode(aIndex);

	for ( int i = 0; i < MAX_SERVER; i++ )
	{
		if ( IsGameServer(i) == TRUE )
		{
			pResult.Flag = (i == aIndex) ? 1 : 0;
			DataSend(i, (LPBYTE)&pResult, sizeof(pResult));
		}
	}

	g_GuildDB.UpdateGuildMatchingMemberCount(szGuildName, lpGuild->m_btCount);
}

// 140031EC0: member added by the master while the member is on another server (no user index)
void CExDBProtocol::GDGuildMemberAddWithoutUserIndex(int aIndex, SDHP_GUILDMEMBERADD * aRecv)
{
	SDHP_GUILDMEMBERADD_RESULT_WITHOUT_USERINDEX pResult;
	char szGuildName[9];
	char szMember[11];

	memset(&pResult, 0, sizeof(pResult));
	PHeadSetB((LPBYTE)&pResult, 0x39, sizeof(pResult));

	memset(szGuildName, 0, sizeof(szGuildName));
	memset(szMember, 0, sizeof(szMember));
	memcpy(szGuildName, aRecv->GuildName, 8);
	memcpy(szMember, aRecv->MemberID, 10);

	memcpy(pResult.GuildName, szGuildName, 8);
	memcpy(pResult.MemberID, szMember, 10);
	pResult.pServer = -1;
	pResult.Number = -1;

	FRIEND_MASTER * lpUser = g_FriendClass.SearchUser(szMember);
	int iTarget = aIndex;

	if ( lpUser != NULL )
	{
		iTarget = lpUser->m_sServer;
		pResult.Number = lpUser->m_wNumber;
	}

	if ( strlen(szMember) < 3 || strlen(szGuildName) < 4 )
	{
		pResult.Result = 0;
		pResult.Flag = 1;
		DataSend(aIndex, (LPBYTE)&pResult, sizeof(pResult));
		return;
	}

	if ( g_GuildDB.IsDBGuildMemberExists(szMember) == TRUE )
	{
		g_Log.Add(LOG_MAIN, "[ExDB][CheckDBGuildMember] %s already exists in GuildMember.", szMember);
		pResult.Result = 4;
		pResult.Flag = 1;
		DataSend(aIndex, (LPBYTE)&pResult, sizeof(pResult));
		return;
	}

	int iLeaveDays = g_GuildDB.GetGuildLeaveDays(szMember);

	if ( iLeaveDays > -1 && iLeaveDays < g_Config.GuildReJoinDaysLimit )
	{
		g_Log.Add(LOG_MAIN, "[ExDB][CheckDBGuildMember] %s has Guild Join/Leave TimeLimit.", szMember);
		pResult.Result = 0x64;
		pResult.Flag = 1;
		DataSend(aIndex, (LPBYTE)&pResult, sizeof(pResult));
		return;
	}

	if ( g_GuildDB.AddDBGuildMember(szGuildName, szMember) == FALSE )
	{
		g_Log.Add(LOG_MAIN, "[ExDB][AddDBGuildMember] Failed to participate in %s Guild : %s", szGuildName, szMember);
		pResult.Result = 4;
		pResult.Flag = 1;
		DataSend(aIndex, (LPBYTE)&pResult, sizeof(pResult));
		return;
	}

	GUILD_INFO_STRUCT * lpGuild = g_GuildClass.AddMember(szGuildName, szMember, 0);

	if ( lpGuild == NULL )
	{
		g_Log.Add(LOG_MAIN, "[ExDB] Error: Guild add member failed.");
		pResult.Result = 0;
		pResult.Flag = 1;
		DataSend(aIndex, (LPBYTE)&pResult, sizeof(pResult));
		return;
	}

	pResult.Result = 1;

	if ( iTarget >= 0 && iTarget < MAX_SERVER )
	{
		pResult.pServer = (short)GetServerCode(iTarget);
	}

	for ( int i = 0; i < MAX_SERVER; i++ )
	{
		if ( IsGameServer(i) == TRUE )
		{
			pResult.Flag = (i == iTarget && lpUser != NULL) ? 1 : 0;
			DataSend(i, (LPBYTE)&pResult, sizeof(pResult));
		}
	}

	g_GuildDB.UpdateGuildMatchingMemberCount(szGuildName, lpGuild->m_btCount);
}

// 140032180
void CExDBProtocol::GDGuildMemberDel(int aIndex, SDHP_GUILDMEMBERDEL * aRecv)
{
	SDHP_GUILDMEMBERDEL_RESULT pResult;
	char szGuildName[9];
	char szMember[11];

	memset(&pResult, 0, sizeof(pResult));
	PHeadSetB((LPBYTE)&pResult, 0x33, sizeof(pResult));

	memset(szGuildName, 0, sizeof(szGuildName));
	memset(szMember, 0, sizeof(szMember));
	memcpy(szGuildName, aRecv->GuildName, 8);
	memcpy(szMember, aRecv->MemberID, 10);

	pResult.NumberH = aRecv->NumberH;
	pResult.NumberL = aRecv->NumberL;
	memcpy(pResult.GuildName, szGuildName, 8);
	memcpy(pResult.MemberID, szMember, 10);

	if ( strlen(szGuildName) < 4 || strlen(szMember) < 3 || g_GuildDB.DelDBGuildMember(szMember) == FALSE )
	{
		pResult.Result = 3;
		pResult.Flag = 1;
		DataSend(aIndex, (LPBYTE)&pResult, sizeof(pResult));
		return;
	}

	if ( g_GuildClass.DelMember(szGuildName, szMember) == FALSE )
	{
		g_Log.Add(LOG_MAIN, "[ExDB] Error: Guild delete member failed. %s %s", szGuildName, szMember);
		pResult.Result = 3;
		pResult.Flag = 1;
		DataSend(aIndex, (LPBYTE)&pResult, sizeof(pResult));
		return;
	}

	if ( g_Config.GuildReJoinDaysLimit > 0 )
	{
		g_GuildDB.SetGuildLeaveDate(szMember);
	}

	pResult.Result = 1;

	for ( int i = 0; i < MAX_SERVER; i++ )
	{
		if ( IsGameServer(i) == TRUE )
		{
			pResult.Flag = (i == aIndex) ? 1 : 0;
			DataSend(i, (LPBYTE)&pResult, sizeof(pResult));
		}
	}

	GUILD_INFO_STRUCT * lpGuild = g_GuildClass.SearchGuild(szGuildName);

	if ( lpGuild != NULL )
	{
		g_GuildDB.UpdateGuildMatchingMemberCount(szGuildName, lpGuild->m_btCount);
	}
}

// 140032360
void CExDBProtocol::GDGuildScoreUpdate(int aIndex, SDHP_GUILDSCOREUPDATE * aRecv)
{
	char szGuildName[9];

	memset(szGuildName, 0, sizeof(szGuildName));
	memcpy(szGuildName, aRecv->GuildName, 8);

	if ( strlen(szGuildName) < 2 )
	{
		return;
	}

	if ( g_GuildDB.UpdateScore(szGuildName, aRecv->Score) == TRUE )
	{
		this->DGGuildScoreUpdate(szGuildName, aRecv->Score);
	}
}

// 1400323E0
void CExDBProtocol::DGGuildScoreUpdate(char * szGuildName, int iScore)
{
	SDHP_GUILDSCOREUPDATE pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSetB((LPBYTE)&pMsg, 0x37, sizeof(pMsg));
	memcpy(pMsg.GuildName, szGuildName, 8);
	pMsg.Score = iScore;

	SendToAllGameServers((LPBYTE)&pMsg, sizeof(pMsg), -1);
}

// 140032470
void CExDBProtocol::GDGuildNoticeSave(int aIndex, SDHP_GUILDNOTICE * aRecv)
{
	char szGuildName[9];
	char szNotice[61];

	memset(szGuildName, 0, sizeof(szGuildName));
	memset(szNotice, 0, sizeof(szNotice));
	memcpy(szGuildName, aRecv->GuildName, 8);
	memcpy(szNotice, aRecv->szGuildNotice, 60);

	g_GuildDB.SaveNotice(szGuildName, szNotice);	// result ignored by the dump

	SDHP_GUILDNOTICE pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSetB((LPBYTE)&pMsg, 0x38, sizeof(pMsg));
	memcpy(pMsg.GuildName, szGuildName, 8);
	memcpy(pMsg.szGuildNotice, szNotice, 60);

	SendToAllGameServers((LPBYTE)&pMsg, sizeof(pMsg), -1);
}

// 140035670
void CExDBProtocol::GDGuildServerGroupChattingSend(int aIndex, EXSDHP_SERVERGROUP_CHATTING_RECV * aRecv)
{
	if ( g_GuildClass.SearchGuild_Number(aRecv->iNumber) == NULL )
	{
		return;
	}

	SendToAllGameServers((LPBYTE)aRecv, aRecv->h.size, aIndex);
}

// 140035700
void CExDBProtocol::GDUnionServerGroupChattingSend(int aIndex, EXSDHP_SERVERGROUP_CHATTING_RECV * aRecv)
{
	if ( g_UnionEx.SearchUnion(aRecv->iNumber) == NULL )
	{
		return;
	}

	SendToAllGameServers((LPBYTE)aRecv, aRecv->h.size, aIndex);
}

// 140035790
void CExDBProtocol::GDGensServerGroupChattingSend(int aIndex, EXSDHP_SERVERGROUP_CHATTING_RECV * aRecv)
{
	SendToAllGameServers((LPBYTE)aRecv, aRecv->h.size, aIndex);
}

// 140035800
void CExDBProtocol::GDServerGroupWhisperSend(int aIndex, EXSDHP_SERVERGROUP_WHISPER_RECV * aRecv)
{
	EXSDHP_SERVERGROUP_WHISPER_RESULT pMsg;
	char szTargetName[11];

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSetB((LPBYTE)&pMsg, 0x53, sizeof(pMsg));

	memset(szTargetName, 0, sizeof(szTargetName));
	memcpy(szTargetName, aRecv->szTargetName, 10);

	memcpy(pMsg.szName, aRecv->szName, 10);
	memcpy(pMsg.szTargetName, aRecv->szTargetName, 10);
	memcpy(pMsg.szMessage, aRecv->szMessage, sizeof(pMsg.szMessage));

	FRIEND_MASTER * lpTarget = g_FriendClass.SearchUser(szTargetName);

	if ( lpTarget != NULL )
	{
		pMsg.iResult = 1;
		DataSend(lpTarget->m_sServer, (LPBYTE)&pMsg, sizeof(pMsg));
	}
	else
	{
		pMsg.iResult = 0;
		DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
	}
}

// 1400358F0
void CExDBProtocol::GDReqGuildPeriodBuffInsert(PMSG_REQ_GUILD_PERIODBUFF_INSERT * aRecv)
{
	char szGuildName[9];

	memset(szGuildName, 0, sizeof(szGuildName));
	memcpy(szGuildName, aRecv->szGuildName, 8);

	g_GuildDB.PeriodBuffInsert(szGuildName, aRecv->wBuffIndex, aRecv->btEffectType1, aRecv->btEffectType2, aRecv->dwDuration, aRecv->lExpireDate);
}

// 140035930
void CExDBProtocol::GDReqGuildPeriodBuffDelete(PMSG_REQ_GUILD_PERIODBUFF_DELETE * aRecv)
{
	if ( aRecv->btGuildCnt > 5 )
	{
		g_Log.Add(LOG_MAIN, "[ExDB][PeriodBuff] Error: GuildCnt %d", aRecv->btGuildCnt);
		return;
	}

	g_GuildDB.GuildMemberBuffDelete(aRecv->wBuffIndex, aRecv->btGuildCnt);
}

// 140034810
void CExDBProtocol::GDGuildReqAssignStatus(int aIndex, EXSDHP_GUILD_ASSIGN_STATUS_REQ * aRecv)
{
	EXSDHP_GUILD_ASSIGN_STATUS_RESULT pResult;

	aRecv->szGuildName[8] = 0;
	aRecv->szTargetName[10] = 0;

	BOOL bResult = g_GuildDB.UpdateGuildMemberStatus(aRecv->szGuildName, aRecv->szTargetName, aRecv->btGuildStatus);

	memset(&pResult, 0, sizeof(pResult));
	PHeadSetB((LPBYTE)&pResult, 0xE1, sizeof(pResult));
	pResult.btFlag = 1;
	pResult.wUserIndex = aRecv->wUserIndex;
	pResult.btType = aRecv->btType;
	pResult.btResult = (bResult != FALSE) ? 1 : 0;
	pResult.btGuildStatus = aRecv->btGuildStatus;
	memcpy(pResult.szGuildName, aRecv->szGuildName, 8);
	memcpy(pResult.szTargetName, aRecv->szTargetName, 10);

	DataSend(aIndex, (LPBYTE)&pResult, sizeof(pResult));

	if ( bResult != FALSE )
	{
		pResult.btFlag = 0;
		SendToAllGameServers((LPBYTE)&pResult, sizeof(pResult), aIndex);
	}
}

// 140034940
void CExDBProtocol::GDGuildReqAssignType(int aIndex, EXSDHP_GUILD_ASSIGN_TYPE_REQ * aRecv)
{
	EXSDHP_GUILD_ASSIGN_TYPE_RESULT pResult;

	aRecv->szGuildName[8] = 0;

	BOOL bResult = g_GuildDB.UpdateGuildType(aRecv->szGuildName, aRecv->btGuildType);

	memset(&pResult, 0, sizeof(pResult));
	PHeadSetB((LPBYTE)&pResult, 0xE2, sizeof(pResult));
	pResult.btFlag = 1;
	pResult.wUserIndex = aRecv->wUserIndex;
	pResult.btGuildType = aRecv->btGuildType;
	pResult.btResult = (bResult != FALSE) ? 1 : 0;
	memcpy(pResult.szGuildName, aRecv->szGuildName, 8);

	DataSend(aIndex, (LPBYTE)&pResult, sizeof(pResult));

	if ( bResult != FALSE )
	{
		pResult.btFlag = 0;
		SendToAllGameServers((LPBYTE)&pResult, sizeof(pResult), aIndex);
	}
}

// 140034A30
void CExDBProtocol::GDRelationShipReqJoin(int aIndex, EXSDHP_RELATIONSHIP_REQ * aRecv)
{
	EXSDHP_RELATIONSHIP_JOIN_RESULT pResult;
	GUILD_INFO_STRUCT * lpReqGuild = g_GuildClass.SearchGuild_Number(aRecv->iRequestGuildNum);
	GUILD_INFO_STRUCT * lpTargGuild = g_GuildClass.SearchGuild_Number(aRecv->iTargetGuildNum);

	memset(&pResult, 0, sizeof(pResult));
	PHeadSetB((LPBYTE)&pResult, 0xE5, sizeof(pResult));
	pResult.btFlag = 1;
	pResult.wRequestUserIndex = aRecv->wRequestUserIndex;
	pResult.wTargetUserIndex = aRecv->wTargetUserIndex;
	pResult.btRelationShipType = aRecv->btRelationShipType;
	pResult.iRequestGuildNum = aRecv->iRequestGuildNum;
	pResult.iTargetGuildNum = aRecv->iTargetGuildNum;
	pResult.btResult = 0;

	if ( (lpReqGuild != NULL && ExDBCheckSiegeGuildList(lpReqGuild->m_szGuildName) == 1) ||
		(lpTargGuild != NULL && ExDBCheckSiegeGuildList(lpTargGuild->m_szGuildName) == 1) )
	{
		pResult.btResult = 0x10;
	}
	else if ( aRecv->btRelationShipType == UNION_RELATIONSHIP_UNION )
	{
		if ( g_UnionEx.SetUnionRelationShip(aRecv->iRequestGuildNum, aRecv->iTargetGuildNum, 1) == 1 )
		{
			pResult.btResult = 1;
		}
	}
	else if ( aRecv->btRelationShipType == UNION_RELATIONSHIP_RIVAL )
	{
		if ( g_UnionEx.SetRivalRelationShip(aRecv->iRequestGuildNum, aRecv->iTargetGuildNum, 1) == 1 )
		{
			pResult.btResult = 1;
		}
	}

	if ( pResult.btResult == 1 && aRecv->btRelationShipType == UNION_RELATIONSHIP_RIVAL && lpReqGuild != NULL && lpTargGuild != NULL )
	{
		memcpy(pResult.szRequestGuildName, lpReqGuild->m_szGuildName, 8);
		memcpy(pResult.szTargetGuildName, lpTargGuild->m_szGuildName, 8);
	}

	DataSend(aIndex, (LPBYTE)&pResult, sizeof(pResult));

	if ( pResult.btResult == 1 )
	{
		pResult.btFlag = 0;
		SendToAllGameServers((LPBYTE)&pResult, sizeof(pResult), aIndex);
	}
}

// 140034C60
void CExDBProtocol::GDRelationShipReqBreakOff(int aIndex, EXSDHP_RELATIONSHIP_REQ * aRecv)
{
	EXSDHP_RELATIONSHIP_BREAKOFF_RESULT pResult;
	GUILD_INFO_STRUCT * lpReqGuild = g_GuildClass.SearchGuild_Number(aRecv->iRequestGuildNum);
	GUILD_INFO_STRUCT * lpTargGuild = g_GuildClass.SearchGuild_Number(aRecv->iTargetGuildNum);

	memset(&pResult, 0, sizeof(pResult));
	PHeadSetB((LPBYTE)&pResult, 0xE6, sizeof(pResult));
	pResult.btFlag = 1;
	pResult.wRequestUserIndex = aRecv->wRequestUserIndex;
	pResult.wTargetUserIndex = aRecv->wTargetUserIndex;
	pResult.btRelationShipType = aRecv->btRelationShipType;
	pResult.iRequestGuildNum = aRecv->iRequestGuildNum;
	pResult.iTargetGuildNum = aRecv->iTargetGuildNum;
	pResult.btResult = 0;

	if ( (lpReqGuild != NULL && ExDBCheckSiegeGuildList(lpReqGuild->m_szGuildName) == 1) ||
		(lpTargGuild != NULL && ExDBCheckSiegeGuildList(lpTargGuild->m_szGuildName) == 1) )
	{
		pResult.btResult = 0x10;
	}
	else if ( aRecv->btRelationShipType == UNION_RELATIONSHIP_UNION )
	{
		if ( g_UnionEx.SetUnionRelationShip(aRecv->iRequestGuildNum, aRecv->iTargetGuildNum, 2) == 1 )
		{
			pResult.btResult = 1;
		}
	}
	else if ( aRecv->btRelationShipType == UNION_RELATIONSHIP_RIVAL )
	{
		if ( g_UnionEx.SetRivalRelationShip(aRecv->iRequestGuildNum, aRecv->iTargetGuildNum, 2) == 1 )
		{
			pResult.btResult = 1;
		}
	}

	DataSend(aIndex, (LPBYTE)&pResult, sizeof(pResult));

	if ( pResult.btResult == 1 )
	{
		pResult.btFlag = 0;
		SendToAllGameServers((LPBYTE)&pResult, sizeof(pResult), aIndex);
	}
}

// 140035040: break off decided by the ExDataServer (guild destroyed), E6 to every GameServer
void CExDBProtocol::DGRelationShipBreakOffSend(int iRequestGuild, int iTargetGuild, int iType)
{
	EXSDHP_RELATIONSHIP_BREAKOFF_RESULT pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSetB((LPBYTE)&pMsg, 0xE6, sizeof(pMsg));
	pMsg.btFlag = 0;
	pMsg.wRequestUserIndex = 0xFFFF;
	pMsg.wTargetUserIndex = 0xFFFF;
	pMsg.btResult = 1;
	pMsg.btRelationShipType = iType;
	pMsg.iRequestGuildNum = iRequestGuild;
	pMsg.iTargetGuildNum = iTargetGuild;

	SendToAllGameServers((LPBYTE)&pMsg, sizeof(pMsg), -1);
}

// 1400350E0
void CExDBProtocol::DGRelationShipNotificationSend(BYTE btUpdateFlag, int iCount, int * lpGuildList)
{
	EXSDHP_NOTIFICATION_RELATIONSHIP pMsg;

	if ( iCount < 0 )
	{
		iCount = 0;
	}

	if ( iCount > 100 )
	{
		iCount = 100;
	}

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSetW((LPBYTE)&pMsg, 0xE8, sizeof(pMsg));
	pMsg.btFlag = 0;
	pMsg.btUpdateFlag = btUpdateFlag;
	pMsg.btGuildListCount = iCount;
	memcpy(pMsg.iGuildList, lpGuildList, iCount * sizeof(int));

	SendToAllGameServers((LPBYTE)&pMsg, sizeof(pMsg), -1);
}

// 1400351A0: bSingle 1 = to aIndex, 0 = to every GameServer
void CExDBProtocol::DGRelationShipListSend(GUILD_INFO_STRUCT * lpGuild, int iType, BYTE bSingle, int aIndex)
{
	if ( lpGuild == NULL )
	{
		return;
	}

	int iUnionNumber = lpGuild->m_iUnionGuild;

	if ( iUnionNumber == 0 )
	{
		iUnionNumber = lpGuild->m_iNumber;
	}

	EXSDHP_UNION_RELATIONSHIP_LIST pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSetW((LPBYTE)&pMsg, 0xE7, sizeof(pMsg));
	pMsg.btRelationShipType = iType;
	pMsg.btRelationShipMemberCount = 0;

	if ( iType == UNION_RELATIONSHIP_UNION || iType == UNION_RELATIONSHIP_RIVAL )
	{
		TUnionExInfo * lpUnion = g_UnionEx.SearchUnion(iUnionNumber);

		if ( lpUnion == NULL )
		{
			return;
		}

		EnterCriticalSection(&this->m_RelationShipLock);

		pMsg.iUnionMasterGuildNumber = lpUnion->m_iMasterGuildNumber;

		if ( lpGuild->m_iUnionGuild != 0 )
		{
			memcpy(pMsg.szUnionMasterGuildName, lpUnion->m_szMasterGuildName, 8);
		}
		else
		{
			pMsg.szUnionMasterGuildName[0] = 0;
		}

		std::map<int, GUILD_INFO_STRUCT *> & mapMember = (iType == UNION_RELATIONSHIP_UNION) ? lpUnion->m_mapUnionMember : lpUnion->m_mapRivalMember;

		for ( std::map<int, GUILD_INFO_STRUCT *>::iterator it = mapMember.begin(); it != mapMember.end(); ++it )
		{
			if ( pMsg.btRelationShipMemberCount >= 100 )
			{
				break;
			}

			pMsg.iRelationShipMember[pMsg.btRelationShipMemberCount] = it->second->m_iNumber;
			pMsg.btRelationShipMemberCount++;
		}

		LeaveCriticalSection(&this->m_RelationShipLock);
	}

	if ( bSingle == 1 )
	{
		DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
	}
	else if ( bSingle == 0 )
	{
		SendToAllGameServers((LPBYTE)&pMsg, sizeof(pMsg), -1);
	}
}

// 140034E20
void CExDBProtocol::GDUnionListRecv(int aIndex, EXSDHP_UNION_LIST_REQ * aRecv)
{
	BYTE SendBuff[0x2000];
	EXSDHP_UNION_LIST_COUNT * lpMsg = (EXSDHP_UNION_LIST_COUNT *)SendBuff;
	int iSize = sizeof(EXSDHP_UNION_LIST_COUNT);

	memset(SendBuff, 0, sizeof(SendBuff));
	lpMsg->wRequestUserIndex = aRecv->wRequestUserIndex;
	lpMsg->btResult = 1;
	lpMsg->iTimeStamp = GetTickCount();
	lpMsg->btRivalMemberNum = 0;
	lpMsg->btUnionMemberNum = 0;
	lpMsg->btCount = 0;

	GUILD_INFO_STRUCT * lpGuild = g_GuildClass.SearchGuild_Number(aRecv->iUnionMasterGuildNumber);

	if ( lpGuild == NULL || lpGuild->m_iUnionGuild == 0 )
	{
		lpMsg->btResult = 0;
	}
	else
	{
		EnterCriticalSection(&this->m_RelationShipLock);

		TUnionExInfo * lpUnion = g_UnionEx.SearchUnion(lpGuild->m_iUnionGuild);

		if ( lpUnion == NULL )
		{
			lpMsg->btResult = 0;
		}
		else
		{
			lpMsg->btUnionMemberNum = (BYTE)lpUnion->m_mapUnionMember.size();
			lpMsg->btRivalMemberNum = (BYTE)lpUnion->m_mapRivalMember.size();

			for ( std::map<int, GUILD_INFO_STRUCT *>::iterator it = lpUnion->m_mapUnionMember.begin(); it != lpUnion->m_mapUnionMember.end(); ++it )
			{
				GUILD_INFO_STRUCT * lpMember = it->second;

				if ( lpMember == NULL )
				{
					continue;
				}

				// fix: the dump does not bound the copy (0x2000 buffer, at most 101 entries are sent)
				if ( iSize + (int)sizeof(EXSDHP_UNION_LIST) > (int)sizeof(SendBuff) )
				{
					break;
				}

				EXSDHP_UNION_LIST * lpEntry = (EXSDHP_UNION_LIST *)&SendBuff[iSize];

				lpEntry->btMemberNum = lpMember->m_btCount;
				memcpy(lpEntry->Mark, lpMember->m_Mark, sizeof(lpEntry->Mark));
				memcpy(lpEntry->szGuildName, lpMember->m_szGuildName, 8);

				iSize += sizeof(EXSDHP_UNION_LIST);
				lpMsg->btCount++;
			}
		}

		LeaveCriticalSection(&this->m_RelationShipLock);
	}

	if ( lpMsg->btCount <= 100 )
	{
		PHeadSetW((LPBYTE)lpMsg, 0xE9, iSize);
		DataSend(aIndex, SendBuff, iSize);
	}
}

// 140035460
void CExDBProtocol::GDRelationShipReqKickOutUnionMember(int aIndex, EXSDHP_KICKOUT_UNIONMEMBER_REQ * aRecv)
{
	char szMasterGuild[9];
	char szMemberGuild[9];

	memset(szMasterGuild, 0, sizeof(szMasterGuild));
	memset(szMemberGuild, 0, sizeof(szMemberGuild));
	memcpy(szMasterGuild, aRecv->szUnionMasterGuildName, 8);
	memcpy(szMemberGuild, aRecv->szUnionMemberGuildName, 8);

	GUILD_INFO_STRUCT * lpMasterGuild = g_GuildClass.SearchGuild(szMasterGuild);

	if ( lpMasterGuild == NULL )
	{
		g_Log.Add(LOG_MAIN, "[ExDB] Error:lpUnionMasterGuild is NULL MasterGuild : %s, MemberGuild : %s", szMasterGuild, szMemberGuild);
		return;
	}

	GUILD_INFO_STRUCT * lpMemberGuild = g_GuildClass.SearchGuild(szMemberGuild);

	if ( lpMemberGuild == NULL )
	{
		g_Log.Add(LOG_MAIN, "[ExDB] Error:lpUnionMemberGuild is NULL MasterGuild : %s, MemberGuild : %s", szMasterGuild, szMemberGuild);
		return;
	}

	EXSDHP_KICKOUT_UNIONMEMBER_RESULT pResult;

	memset(&pResult, 0, sizeof(pResult));
	PHeadSubSetB((LPBYTE)&pResult, 0xEB, 0x01, sizeof(pResult));
	pResult.btFlag = 1;
	pResult.wRequestUserIndex = aRecv->wRequestUserIndex;
	pResult.btRelationShipType = aRecv->btRelationShipType;
	pResult.btResult = 0;
	memcpy(pResult.szUnionMasterGuildName, szMasterGuild, 8);
	memcpy(pResult.szUnionMemberGuildName, szMemberGuild, 8);

	if ( ExDBCheckSiegeGuildList(szMasterGuild) == 1 || ExDBCheckSiegeGuildList(szMemberGuild) == 1 )
	{
		pResult.btResult = 0x10;
	}
	else if ( aRecv->btRelationShipType == UNION_RELATIONSHIP_UNION )
	{
		if ( g_UnionEx.SetUnionRelationShip(lpMemberGuild->m_iNumber, lpMasterGuild->m_iNumber, 2) == 1 )
		{
			pResult.btResult = 1;
		}
	}

	DataSend(aIndex, (LPBYTE)&pResult, sizeof(pResult));

	if ( pResult.btResult == 1 )
	{
		pResult.btFlag = 0;
		SendToAllGameServers((LPBYTE)&pResult, sizeof(pResult), aIndex);
	}
}

// 14003BB70
void CExDBProtocol::GDReqGuildBuffInfo(int aIndex, PMSG_REQ_GUILD_BUFF_INFO * aRecv)
{
	PMSG_ANS_GUILD_BUFF_INFO pResult;
	int iGuildBuff = 0;

	memset(&pResult, 0, sizeof(pResult));
	PHeadSetB((LPBYTE)&pResult, 0xFA, sizeof(pResult));

	int iResult = g_GuildDB.GetGuildBuff(aRecv->iGuildNumber, &iGuildBuff);

	pResult.btResult = (BYTE)iResult;
	pResult.wUserIndex = aRecv->sUserIndex;
	pResult.iGuildBuff = iGuildBuff;

	g_Log.Add(LOG_MAIN, "[GUILD INFO] Request GuildBuff Info [%d] %d %d %d", aRecv->sUserIndex, aRecv->iGuildNumber, iResult, iGuildBuff);

	DataSend(aIndex, (LPBYTE)&pResult, sizeof(pResult));
}

// 14003BEA0 (C3:00) / 14003BFE0 (C3:01): to the GameServers of the server group
void CExDBProtocol::GDSystemMessageMulticast(int aIndex, SDHP_SYSTEM_MESSAGE_MULTICAST * aRecv)
{
	SDHP_SYSTEM_MESSAGE_MULTICAST pMsg;

	memcpy(&pMsg, aRecv, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xC3, aRecv->h.subcode, sizeof(pMsg));

	for ( int i = 0; i < MAX_SERVER; i++ )
	{
		if ( IsGameServer(i) == TRUE && g_ServerMng.GetServer(i)->m_ServerGroup == aRecv->wServerGroup )
		{
			DataSend(i, (LPBYTE)&pMsg, sizeof(pMsg));
		}
	}
}

// 14003C120 (C3:10): to the first GameServer with the server code
void CExDBProtocol::GDServerWhisper(int aIndex, SDHP_SERVER_WHISPER * aRecv)
{
	SDHP_SERVER_WHISPER pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xC3, 0x10, aRecv->h.size);
	pMsg.btServerCode = aRecv->btServerCode;
	pMsg.btUnk05 = aRecv->btUnk05;
	_snprintf(pMsg.szName, sizeof(pMsg.szName), "%s", aRecv->szName);
	pMsg.szName[10] = 0;
	_snprintf(pMsg.szTargetName, sizeof(pMsg.szTargetName), "%s", aRecv->szTargetName);
	pMsg.szTargetName[10] = 0;
	pMsg.wUnk1C = aRecv->wUnk1C;
	pMsg.btUnk1E = aRecv->btUnk1E;

	size_t iLen = strnlen(aRecv->szMessage, sizeof(aRecv->szMessage));

	if ( iLen > 62 )
	{
		iLen = 60;
	}

	memcpy(pMsg.szMessage, aRecv->szMessage, iLen);

	int iSize = aRecv->h.size;

	if ( iSize > (int)sizeof(pMsg) )
	{
		iSize = sizeof(pMsg);
	}

	for ( int i = 0; i < MAX_SERVER; i++ )
	{
		if ( IsGameServer(i) == TRUE && g_ServerMng.GetServer(i)->m_ServerCode == aRecv->btServerCode )
		{
			DataSend(i, (LPBYTE)&pMsg, iSize);
			break;
		}
	}
}

// ---------------------------------------------------------------------------------------------------
// A3 guild matching

// 140035A20
void CExDBProtocol::GDReqGuildMatchingList(int aIndex, _stReqGuildMatchingList * aRecv)
{
	_stAnsGuildMatchingList pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetW((LPBYTE)&pMsg, 0xA3, 0x00, sizeof(pMsg));

	int iListCount = 0;

	if ( aRecv->nPage > 0 )
	{
		iListCount = g_GuildDB.GetGuildMatchingList(aRecv->nPage, pMsg.stGuildMatchingList);
	}

	int iTotalCount = g_GuildDB.GetGuildMatchingListCount();
	int iTotalPage = 0;

	if ( iTotalCount > 0 )
	{
		iTotalPage = iTotalCount / 9;

		if ( iTotalCount % 9 > 0 )
		{
			iTotalPage++;
		}

		if ( iTotalCount < 9 )
		{
			iTotalPage = 1;
		}
	}

	pMsg.nUserIndex = aRecv->nUserIndex;
	pMsg.nPage = aRecv->nPage;
	pMsg.nTotalPage = iTotalPage;
	pMsg.nListCount = iListCount;
	pMsg.nResult = (iListCount > 0) ? 0 : -1;

	DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// 140035B30
void CExDBProtocol::GDReqGuildMatchingListSearchWord(int aIndex, _stReqGuildMatchingList * aRecv)
{
	char szSearchWord[33];

	memset(szSearchWord, 0, sizeof(szSearchWord));
	memcpy(szSearchWord, aRecv->szSearchWord, 32);

	// original defect, guarded: the dump doubles the quotes in place here (SQLSyntexCheckConvert 140071A00, FALSE only for
	// NULL), past the 32 bytes of the word for a word with quotes; GetGuildMatchingListKeyword rejects any quote anyway (-1),
	// so without the conversion the result is the same for every word.

	_stAnsGuildMatchingList pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetW((LPBYTE)&pMsg, 0xA3, 0x01, sizeof(pMsg));

	int iListCount = 0;

	if ( aRecv->nPage > 0 && szSearchWord[0] != 0 )
	{
		iListCount = g_GuildDB.GetGuildMatchingListKeyword(aRecv->nPage, szSearchWord, pMsg.stGuildMatchingList);
	}

	int iTotalCount = g_GuildDB.GetGuildMatchingListCount();
	int iTotalPage = 0;

	if ( iTotalCount > 0 )
	{
		iTotalPage = iTotalCount / 9;

		if ( iTotalCount % 9 > 0 )
		{
			iTotalPage++;
		}

		if ( iTotalCount < 9 )
		{
			iTotalPage = 1;
		}
	}

	pMsg.nUserIndex = aRecv->nUserIndex;
	pMsg.nPage = aRecv->nPage;
	pMsg.nTotalPage = iTotalPage;
	pMsg.nListCount = iListCount;
	pMsg.nResult = (iListCount > 0) ? 0 : -1;

	DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// 140035C90: the DS dump reads the older 0xDB entry (level +0x4B, identNo +0x4F, guild number +0x53, gens +0x57,
// description +0x58, ReqMin/MaxLevel +0xBD / +0xBF of the packet), which does not match the 0xE3 entry the S22
// GameServer sends (1403DC030): the port reads the GameServer layout (same struct on both sides)
void CExDBProtocol::GDReqRegGuildMatchingList(int aIndex, _stReqGuildMatchingData * aRecv)
{
	_stGuildMatchingList stList;
	char szMemo[42];
	char szDescription[102];

	memset(&stList, 0, sizeof(stList));
	memset(szMemo, 0, sizeof(szMemo));
	memset(szDescription, 0, sizeof(szDescription));
	memcpy(szMemo, aRecv->stGuildMatchingList.szMemo, 41);
	memcpy(szDescription, aRecv->stGuildMatchingList.szDescription, 101);

	// The dump escapes the quotes with std::regex_replace and discards the results (14003CCF0 / 14003CAF0)
	ExDBEscapeQuotes(szMemo);
	ExDBEscapeQuotes(szDescription);

	stList.btGuildMemberCnt = aRecv->stGuildMatchingList.btGuildMemberCnt;
	stList.nGuildMasterLevel = aRecv->stGuildMatchingList.nGuildMasterLevel;
	stList.nBoardNumber = aRecv->stGuildMatchingList.nBoardNumber;
	stList.nGuildNumber = aRecv->stGuildMatchingList.nGuildNumber;
	stList.btGensType = aRecv->stGuildMatchingList.btGensType;
	stList.wReqMinLevel = aRecv->stGuildMatchingList.wReqMinLevel;
	stList.wReqMaxLevel = aRecv->stGuildMatchingList.wReqMaxLevel;
	stList.wGuildAverageLevel = (WORD)g_GuildDB.GetGuildAverageLevel(aRecv->stGuildMatchingList.szGuildName);

	strncpy(stList.szMemo, szMemo, 41);
	strncpy(stList.szGuildName, aRecv->stGuildMatchingList.szGuildName, 8);
	strncpy(stList.szRegistrant, aRecv->stGuildMatchingList.szRegistrant, 10);
	strncpy(stList.szDescription, szDescription, 101);

	_stAnsGuildMatchingResult pResult;

	memset(&pResult, 0, sizeof(pResult));
	PHeadSubSetB((LPBYTE)&pResult, 0xA3, 0x02, sizeof(pResult));
	pResult.nUserIndex = aRecv->nUserIndex;
	pResult.nResult = (g_GuildDB.InsertGuildMatchingList(stList) != FALSE) ? 0 : -1;

	DataSend(aIndex, (LPBYTE)&pResult, sizeof(pResult));
}

// 140036190
void CExDBProtocol::GDReqDelMatchingList(int aIndex, _stReqDelGuildMatchingList * aRecv)
{
	int iResult = g_GuildDB.DeleteGuildMatchingData(aRecv->nGuildNumber);

	_stGuildMatchingAllowList stList[MAX_MEMBER_GUILD];
	memset(stList, 0, sizeof(stList));

	int iCount = g_GuildDB.GetWaitGuildMatching(aRecv->nGuildNumber, stList);

	for ( int i = 0; i < iCount && i < MAX_MEMBER_GUILD; i++ )
	{
		char szName[11];
		memset(szName, 0, sizeof(szName));
		memcpy(szName, stList[i].szName, 10);

		FRIEND_MASTER * lpUser = g_FriendClass.SearchUser(szName);

		if ( lpUser != NULL )
		{
			_stAnsNotiGuildMatching pNoti;

			memset(&pNoti, 0, sizeof(pNoti));
			PHeadSubSetB((LPBYTE)&pNoti, 0xA3, 0x09, sizeof(pNoti));
			pNoti.nUserIndex = lpUser->m_wNumber;
			pNoti.nResult = 3;

			SendToGameServer(lpUser->m_sServer, (LPBYTE)&pNoti, sizeof(pNoti));
		}
	}

	_stAnsGuildMatchingResult pResult;

	memset(&pResult, 0, sizeof(pResult));
	PHeadSubSetB((LPBYTE)&pResult, 0xA3, 0x03, sizeof(pResult));
	pResult.nUserIndex = aRecv->nUserIndex;
	pResult.nResult = iResult;

	DataSend(aIndex, (LPBYTE)&pResult, sizeof(pResult));
}

// 140036320
void CExDBProtocol::GDReqJoinGuildMatchingList(int aIndex, _stRegWaitGuildMatching * aRecv)
{
	_stAnsGuildMatchingResult pResult;
	char szName[11];

	memset(szName, 0, sizeof(szName));
	memcpy(szName, aRecv->stAllowList.szApplicantName, 10);

	memset(&pResult, 0, sizeof(pResult));
	PHeadSubSetB((LPBYTE)&pResult, 0xA3, 0x04, sizeof(pResult));
	pResult.nUserIndex = aRecv->nUserIndex;

	if ( g_GuildDB.GetGuildMatchingWaitState(szName) >= 0 )
	{
		pResult.nResult = -1;
	}
	else if ( g_GuildDB.InsertGuildMatchingWaitList(aRecv->stAllowList) == FALSE )
	{
		pResult.nResult = -4;
	}
	else
	{
		pResult.nResult = 0;
	}

	DataSend(aIndex, (LPBYTE)&pResult, sizeof(pResult));

	if ( pResult.nResult == 0 )
	{
		this->SendGuildMatchingApplicantNoti(aRecv->stAllowList.nGuildNumber);
	}
}

// 140036450
void CExDBProtocol::GDReqCancelJoinGuildMatching(int aIndex, _stReqDelWaitGuildMatchingList * aRecv)
{
	_stAnsDelWaitGuildMatchingList pResult;
	char szName[11];

	memset(szName, 0, sizeof(szName));
	memcpy(szName, aRecv->szName, 10);

	memset(&pResult, 0, sizeof(pResult));
	PHeadSubSetB((LPBYTE)&pResult, 0xA3, 0x05, sizeof(pResult));
	pResult.nUserIndex = aRecv->nUserIndex;
	pResult.nType = aRecv->nType;
	pResult.nResult = (g_GuildDB.DelGuildMatchingWaitState(szName) != FALSE) ? 0 : -1;

	DataSend(aIndex, (LPBYTE)&pResult, sizeof(pResult));
}

// 140036690
void CExDBProtocol::GDReqAllowJoinGuildMatching(int aIndex, _stReqAllowJoinGuildMatching * aRecv)
{
	_stAnsAllowJoinGuildMatching pResult;
	char szName[11];
	char szGuildName[9];
	int iState = 2;

	memset(szName, 0, sizeof(szName));
	memset(szGuildName, 0, sizeof(szGuildName));
	memcpy(szName, aRecv->szName, 10);
	memcpy(szGuildName, aRecv->szGuildName, 8);

	memset(&pResult, 0, sizeof(pResult));
	PHeadSubSetB((LPBYTE)&pResult, 0xA3, 0x06, sizeof(pResult));
	pResult.nUserIndex = aRecv->nUserIndex;
	pResult.nAllowType = aRecv->nAllowType;
	memcpy(pResult.szMemberName, szName, 10);
	memcpy(pResult.szGuildName, szGuildName, 8);
	pResult.nResult = 0;

	if ( g_GuildDB.IsDBGuildMemberExists(szName) == TRUE )
	{
		pResult.nResult = -4;
	}
	else if ( g_GuildDB.GetGuildMatchingWaitState(szName) != 0 )
	{
		pResult.nResult = -3;
	}
	else
	{
		if ( aRecv->nAllowType == 1 )
		{
			GUILD_INFO_STRUCT * lpGuild = g_GuildClass.SearchGuild(szGuildName);

			if ( lpGuild == NULL )
			{
				pResult.nResult = -6;
				iState = 2;
			}
			else
			{
				char szMaster[11];
				memset(szMaster, 0, sizeof(szMaster));
				memcpy(szMaster, lpGuild->m_szMemberName[0], 10);

				int iMasterInfluence = g_GensSystemDS.GetInfluence(szMaster);
				int iUserInfluence = g_GensSystemDS.GetInfluence(szName);

				if ( iMasterInfluence != iUserInfluence && g_GensSystemDS.m_bCanJoinGuildWhileOppositeGens == FALSE )
				{
					pResult.nResult = -5;
					iState = 2;
				}
				else
				{
					iState = 1;
				}
			}
		}
		else
		{
			iState = 2;
		}

		if ( g_GuildDB.SetGuildMatchingWaitState(szName, iState) != 0 )
		{
			pResult.nResult = -2;
		}
	}

	DataSend(aIndex, (LPBYTE)&pResult, sizeof(pResult));

	if ( pResult.nResult != -3 )
	{
		FRIEND_MASTER * lpUser = g_FriendClass.SearchUser(szName);

		if ( lpUser != NULL )
		{
			_stAnsNotiGuildMatching pNoti;

			memset(&pNoti, 0, sizeof(pNoti));
			PHeadSubSetB((LPBYTE)&pNoti, 0xA3, 0x09, sizeof(pNoti));
			pNoti.nUserIndex = lpUser->m_wNumber;
			pNoti.nResult = iState;

			SendToGameServer(lpUser->m_sServer, (LPBYTE)&pNoti, sizeof(pNoti));

			g_Log.Add(LOG_MAIN, "[ExDB][GMATCHING] %d [%s] Guild member add send to GuildMember - RESULT:[%d]", lpUser->m_sServer, szName, aRecv->nAllowType);
		}
	}
}

// 1400364E0
void CExDBProtocol::GDReqWaitGuildMatchingList(int aIndex, _stReqWaitGuildMatchingList * aRecv)
{
	_stAnsWaitGuildMatchingList pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetW((LPBYTE)&pMsg, 0xA3, 0x07, sizeof(pMsg));

	int iCount = g_GuildDB.GetWaitGuildMatching(aRecv->nGuildNumber, pMsg.stAllowList);

	pMsg.nUserIndex = aRecv->nUserIndex;
	pMsg.nListCount = iCount;
	pMsg.nResult = (iCount == 0) ? -3 : 0;

	DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// 1400365A0
void CExDBProtocol::GDReqGetWaitStateListGuildMatching(int aIndex, _stReqWaitStateListGuildMatching * aRecv)
{
	_stAnsWaitStateListGuildMatching pMsg;
	char szName[11];

	memset(szName, 0, sizeof(szName));
	memcpy(szName, aRecv->szName, 10);

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xA3, 0x08, sizeof(pMsg));
	pMsg.nUserIndex = aRecv->nUserIndex;

	if ( g_GuildDB.GetGuildMatchingWaitStateList(szName, pMsg.szGuildName, pMsg.szGuildMasterName) == TRUE )
	{
		pMsg.nResult = 0;
	}
	else
	{
		pMsg.nResult = -2;
	}

	DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// 140036920: answer of the applicant on login (head 60)
void CExDBProtocol::GuildMatchingSendAcceptAndRejectInfo(char * szUserName, int nUserIndex, int nServerIndex)
{
	int iState = g_GuildDB.GetGuildMatchingAcceptNRejectInfo(szUserName);

	if ( iState == -1 )
	{
		return;
	}

	_stAnsNotiGuildMatching pNoti;

	memset(&pNoti, 0, sizeof(pNoti));
	PHeadSubSetB((LPBYTE)&pNoti, 0xA3, 0x09, sizeof(pNoti));
	pNoti.nUserIndex = nUserIndex;
	pNoti.nResult = iState;

	SendToGameServer(nServerIndex, (LPBYTE)&pNoti, sizeof(pNoti));
}

// 1400369B0: A3:11 to the guild master (guild registered in the guild matching board)
void CExDBProtocol::SendGuildMatchingRegisteredNoti(int nGuildNumber)
{
	GUILD_INFO_STRUCT * lpGuild = g_GuildClass.SearchGuild_Number(nGuildNumber);

	if ( lpGuild == NULL )
	{
		return;
	}

	char szMaster[11];
	memset(szMaster, 0, sizeof(szMaster));
	memcpy(szMaster, lpGuild->m_szMemberName[0], 10);

	FRIEND_MASTER * lpUser = g_FriendClass.SearchUser(szMaster);

	if ( lpUser == NULL )
	{
		return;
	}

	_stAnsUseGuildMatchingGuild pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xA3, 0x11, sizeof(pMsg));
	pMsg.nUserIndex = lpUser->m_wNumber;

	SendToGameServer(lpUser->m_sServer, (LPBYTE)&pMsg, sizeof(pMsg));
}

// 140036AA0: A3:10 to the guild master (applicants waiting)
void CExDBProtocol::SendGuildMatchingApplicantNoti(int nGuildNumber)
{
	GUILD_INFO_STRUCT * lpGuild = g_GuildClass.SearchGuild_Number(nGuildNumber);

	if ( lpGuild == NULL )
	{
		return;
	}

	char szMaster[11];
	memset(szMaster, 0, sizeof(szMaster));
	memcpy(szMaster, lpGuild->m_szMemberName[0], 10);

	FRIEND_MASTER * lpUser = g_FriendClass.SearchUser(szMaster);

	if ( lpUser == NULL )
	{
		return;
	}

	_stAnsNotiGuildMatching pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xA3, 0x10, sizeof(pMsg));
	pMsg.nUserIndex = lpUser->m_wNumber;
	pMsg.nResult = 0;

	SendToGameServer(lpUser->m_sServer, (LPBYTE)&pMsg, sizeof(pMsg));
}

// ---------------------------------------------------------------------------------------------------
// A4 party matching

// 140036BB0
void CExDBProtocol::GDReqRegWantedPartyMember(int aIndex, _stReqRegWantedPartyMember * aRecv)
{
	_stAnsPartyMatchingResult pResult;
	char szName[11];
	char szTitle[42];
	char szPassword[5];
	char szWaitLeader[11];

	memset(&pResult, 0, sizeof(pResult));
	PHeadSubSetB((LPBYTE)&pResult, 0xA4, 0x00, sizeof(pResult));
	pResult.nUserIndex = aRecv->nUserIndex;

	memset(szTitle, 0, sizeof(szTitle));
	memcpy(szTitle, aRecv->szTitle, 41);

	if ( QuoteSyntexCheck(szTitle) == FALSE )
	{
		pResult.nResult = -1;
		DataSend(aIndex, (LPBYTE)&pResult, sizeof(pResult));
		return;
	}

	// The dump escapes the quotes with std::regex_replace and discards the result (14003CCF0 / 14003CAF0)
	ExDBEscapeQuotes(szTitle);

	memset(szName, 0, sizeof(szName));
	memset(szPassword, 0, sizeof(szPassword));
	memset(szWaitLeader, 0, sizeof(szWaitLeader));
	memcpy(szName, aRecv->szPartyLeaderName, 10);
	memcpy(szPassword, aRecv->szPassword, 4);

	int iChannel = GetServerChannel(aIndex);
	int iCount = aRecv->btCurrentPartyCnt;
	BOOL bAllow = (g_PartyMatchingDB.GetPartyMatchingWaitList(szName, szWaitLeader) != 0) ? TRUE : FALSE;

	PARTYMATCHING_PARTYDATA * lpParty = g_PartyMatching.GetPartyDataByMember(szName);

	if ( lpParty != NULL )
	{
		iCount = lpParty->m_UserCount;

		if ( strcmp(lpParty->m_UserData[0].szUserName, szName) != 0 )
		{
			bAllow = FALSE;
		}
	}

	if ( bAllow == FALSE )
	{
		pResult.nResult = -2;
	}
	else
	{
		int iResult = g_PartyMatchingDB.InsertPartyMatchingList(szName, szTitle, szPassword, aRecv->nMinLevel, aRecv->nMaxLevel, (BYTE)iCount,
			aRecv->btIsEnergyElfInParty, aRecv->btUsePassWord, aRecv->btAcceptType, iChannel + 1, aRecv->btGensType, aRecv->btEnergyElfRequire,
			aRecv->nLeaderLevel, aRecv->btLeaderClass);

		if ( iResult > 1 )
		{
			pResult.nResult = -1;
		}
		else
		{
			g_PartyMatching.CreateParty(iChannel, aIndex, aRecv->nUserIndex, szName, aRecv->nLeaderLevel, aRecv->btLeaderClass, aRecv->btIsEnergyElfInParty);
			g_PartyMatchingDB.CreateParty(szName, iChannel, aRecv->nLeaderLevel, aRecv->btLeaderClass, aRecv->btIsEnergyElfInParty);
			this->DGAnsAddRealPartyMember(aRecv->nUserIndex, aRecv->nUserIndex, aIndex);
			this->SendPartyMemberList(szName, FALSE);
			pResult.nResult = 0;
		}
	}

	DataSend(aIndex, (LPBYTE)&pResult, sizeof(pResult));
}

// 140037000
void CExDBProtocol::GDReqGetPartyMatchingList(int aIndex, _stReqGetPartyMatchingList * aRecv)
{
	_stAnsGetPartyMatchingList pMsg;
	char szSearchWord[11];

	memset(&pMsg, 0, sizeof(pMsg));
	memset(szSearchWord, 0, sizeof(szSearchWord));
	memcpy(szSearchWord, aRecv->szSearchWord, 10);

	int iListCount;

	if ( aRecv->nType == 1 )
	{
		iListCount = g_PartyMatchingDB.GetPartyMatchingListJoinAble(aRecv->nPage, aRecv->nLevel, aRecv->btGensType, aRecv->btEnergyElf, pMsg.stPartyInfoList);
	}
	else if ( aRecv->nType == 2 )
	{
		iListCount = g_PartyMatchingDB.GetPartyMatchingListKeyword(aRecv->nPage, szSearchWord, pMsg.stPartyInfoList);
	}
	else
	{
		iListCount = g_PartyMatchingDB.GetPartyMatchingList(aRecv->nPage, pMsg.stPartyInfoList);
	}

	int iTotalCount;

	if ( aRecv->nType == 1 )
	{
		iTotalCount = g_PartyMatchingDB.GetPartyMatchingListJoinAbleTotalCount(aRecv->nLevel, aRecv->btGensType, aRecv->btEnergyElf);
	}
	else
	{
		iTotalCount = g_PartyMatchingDB.GetPartyMatchingListCount();
	}

	int iTotalPage = 0;

	if ( iTotalCount > 0 )
	{
		iTotalPage = iTotalCount / 6;

		if ( iTotalCount % 6 > 0 )
		{
			iTotalPage++;
		}

		if ( iTotalCount < 6 )
		{
			iTotalPage = 1;
		}
	}

	pMsg.nUserIndex = aRecv->nUserIndex;
	pMsg.nListCount = iListCount;
	pMsg.nPage = aRecv->nPage;
	pMsg.nTotalPage = iTotalPage;
	pMsg.nResult = 0;

	PHeadSubSetW((LPBYTE)&pMsg, 0xA4, 0x01, sizeof(pMsg));
	DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// 140037220
void CExDBProtocol::GDReqJoinMemberPartyMatching(int aIndex, _stReqJoinMemberPartyMatching * aRecv)
{
	char szMember[11];
	char szLeader[11];
	char szPassword[5];
	char szTitle[42];
	char szWaitLeader[11];
	BYTE btUsePassword = 0;
	BYTE btAcceptType = 0;
	BYTE btGensType = 0;
	WORD wMinLevel = 0;
	WORD wMaxLevel = 0;
	int iResult = 0;

	memset(szMember, 0, sizeof(szMember));
	memset(szLeader, 0, sizeof(szLeader));
	memset(szPassword, 0, sizeof(szPassword));
	memset(szTitle, 0, sizeof(szTitle));
	memset(szWaitLeader, 0, sizeof(szWaitLeader));
	memcpy(szMember, aRecv->szMemberName, 10);
	memcpy(szLeader, aRecv->szLeaderName, 10);

	this->EnsureFriendMaster(aRecv->nUserIndex, szMember, aIndex);

	BOOL bNotWaiting = (g_PartyMatchingDB.GetPartyMatchingWaitList(szMember, szWaitLeader) != 0) ? TRUE : FALSE;
	PARTYMATCHING_PARTYDATA * lpMemberParty = g_PartyMatching.GetPartyDataByMember(szMember);
	PARTYMATCHING_PARTYDATA * lpParty = g_PartyMatching.GetPartyDataByMaster(szLeader);

	if ( lpMemberParty != NULL || bNotWaiting == FALSE )
	{
		iResult = -4;
	}
	else if ( aRecv->btRandomParty != 0 )
	{
		if ( g_PartyMatchingDB.GetRandomParty(aRecv->nLevel, aRecv->btGensType, aRecv->btEnergyElf, szLeader) != 0 )
		{
			iResult = -3;
			goto SEND_RESULT;
		}

		lpParty = g_PartyMatching.GetPartyDataByMaster(szLeader);

		g_PartyMatchingDB.GetPartyMatchingPassWordInfo(szLeader, szPassword, &btUsePassword, szTitle, &btAcceptType, &wMinLevel, &wMaxLevel, &btGensType);

		_PARTY_MEMBER_WAIT_LIST stWaitList[10];
		memset(stWaitList, 0, sizeof(stWaitList));

		if ( g_PartyMatchingDB.GetPartyMatchingWaitListForLeader(szLeader, stWaitList) >= 10 )
		{
			iResult = -7;
			goto SEND_RESULT;
		}

		goto ADD_MEMBER;
	}
	else
	{
		int iInfoResult = g_PartyMatchingDB.GetPartyMatchingPassWordInfo(szLeader, szPassword, &btUsePassword, szTitle, &btAcceptType, &wMinLevel, &wMaxLevel, &btGensType);
		int iElfCheck = g_PartyMatchingDB.CheckPartyMatchingEnergyElf(szLeader, aRecv->btEnergyElf);

		if ( strcmp(szLeader, szMember) == 0 )
		{
			iResult = -5;
		}
		else if ( iInfoResult != 0 || lpParty == NULL )
		{
			iResult = -2;
		}
		else if ( iElfCheck == 0 )
		{
			iResult = -3;
		}
		else if ( (aRecv->nLevel < wMinLevel || aRecv->nLevel > wMaxLevel) && aRecv->btJoinType == 0 )
		{
			iResult = -3;
		}
		else if ( aRecv->btGensType != 100 && aRecv->btGensType != btGensType )
		{
			iResult = -3;
		}
		else
		{
			_PARTY_MEMBER_WAIT_LIST stWaitList[10];
			memset(stWaitList, 0, sizeof(stWaitList));

			if ( g_PartyMatchingDB.GetPartyMatchingWaitListForLeader(szLeader, stWaitList) >= 10 )
			{
				iResult = -7;
				goto SEND_RESULT;
			}

			if ( btUsePassword == 1 )
			{
				char szRecvPassword[5];
				memset(szRecvPassword, 0, sizeof(szRecvPassword));
				memcpy(szRecvPassword, aRecv->szPassword, 4);

				if ( strcmp(szRecvPassword, szPassword) != 0 && aRecv->btJoinType == 0 )
				{
					iResult = -1;
					goto SEND_RESULT;
				}
			}

			goto ADD_MEMBER;
		}
	}

	goto SEND_RESULT;

ADD_MEMBER:
	if ( btAcceptType == 1 && aRecv->btJoinType == 0 )
	{
		this->AutoAddPartyMember(szLeader, szMember, aRecv->nUserIndex, aIndex, aRecv->nLevel, aRecv->btClass, aRecv->btEnergyElf, aRecv->btMuHelperAssist);
		return;
	}

	g_PartyMatchingDB.InsertWaitPartyMatching(szLeader, szMember, aRecv->btClass, aRecv->nLevel, aRecv->nUserDBNumber, aRecv->btEnergyElf, aRecv->btMuHelperAssist, aRecv->btJoinType);
	iResult = 0;

SEND_RESULT:
	if ( aRecv->btJoinType == 0 )
	{
		if ( iResult == 0 && lpParty != NULL && lpParty->m_UserData[0].iUserConnected == 1 && lpParty->m_UserData[0].iUsedInfo == 1 )
		{
			_stAnsRequestJoinPartyMatchingNoti pNoti;

			memset(&pNoti, 0, sizeof(pNoti));
			PHeadSubSetB((LPBYTE)&pNoti, 0xA4, 0x08, sizeof(pNoti));
			pNoti.nUserIndex = lpParty->m_UserData[0].iUserIndex;

			SendToGameServer(lpParty->m_UserData[0].iServerIndex, (LPBYTE)&pNoti, sizeof(pNoti));
		}

		char szLeaderTitle[42];
		memset(szLeaderTitle, 0, sizeof(szLeaderTitle));
		g_PartyMatchingDB.GetPartyMatchingLeaderTitle(szLeader, szLeaderTitle);

		_stAnsJoinMemberPartyMatching pResult;

		memset(&pResult, 0, sizeof(pResult));
		PHeadSubSetB((LPBYTE)&pResult, 0xA4, 0x02, sizeof(pResult));
		pResult.nUserIndex = aRecv->nUserIndex;
		pResult.nResult = iResult;
		pResult.btUsePassword = btUsePassword;
		pResult.btGensType = aRecv->btGensType;
		memcpy(pResult.szLeaderName, szLeader, 10);
		memcpy(pResult.szTitle, szLeaderTitle, 41);

		DataSend(aIndex, (LPBYTE)&pResult, sizeof(pResult));
	}
	else if ( aRecv->btJoinType == 1 )
	{
		if ( iResult == 0 && lpParty != NULL && lpParty->m_UserData[0].iUserConnected == 1 && lpParty->m_UserData[0].iUsedInfo == 1 )
		{
			_stAnsJoinMemberStateListPartyMatching pResult;

			memset(&pResult, 0, sizeof(pResult));
			PHeadSubSetB((LPBYTE)&pResult, 0xA4, 0x03, sizeof(pResult));
			pResult.nUserIndex = aRecv->nUserIndex;
			pResult.nResult = 0;
			pResult.btLeaderChannel = (BYTE)lpParty->m_UserData[0].iServerNumber;
			memcpy(pResult.szLeaderName, szLeader, 10);
			pResult.btUsePassword = btUsePassword;
			pResult.btGensType = aRecv->btGensType;
			memcpy(pResult.szTitle, szTitle, 41);
			pResult.btFlag = 1;

			DataSend(aIndex, (LPBYTE)&pResult, sizeof(pResult));
		}
	}
}

// 1400378A0
void CExDBProtocol::GDReqJoinMemberStateList(int aIndex, _stReqPartyMatchingName * aRecv)
{
	_stAnsJoinMemberStateListPartyMatching pResult;
	char szName[11];
	char szLeader[11];

	memset(szName, 0, sizeof(szName));
	memset(szLeader, 0, sizeof(szLeader));
	memcpy(szName, aRecv->szName, 10);

	memset(&pResult, 0, sizeof(pResult));
	PHeadSubSetB((LPBYTE)&pResult, 0xA4, 0x03, sizeof(pResult));

	int iResult = g_PartyMatchingDB.GetPartyMatchingWaitList(szName, szLeader);

	pResult.nUserIndex = aRecv->nUserIndex;

	if ( iResult != 0 )
	{
		pResult.nResult = -1;
	}
	else
	{
		memcpy(pResult.szLeaderName, szLeader, 10);
		pResult.nResult = 0;

		FRIEND_MASTER * lpLeader = g_FriendClass.SearchUser(szLeader);

		if ( lpLeader != NULL )
		{
			pResult.btLeaderChannel = lpLeader->m_btFriendState[0];
		}
		else
		{
			pResult.btLeaderChannel = 0xFF;
		}
	}

	DataSend(aIndex, (LPBYTE)&pResult, sizeof(pResult));
}

// 1400379B0
void CExDBProtocol::GDReqWaitListPartyMatching(int aIndex, _stReqPartyMatchingName * aRecv)
{
	_stAnsWaitListPartyMatching pMsg;
	char szName[11];

	memset(szName, 0, sizeof(szName));
	memcpy(szName, aRecv->szName, 10);

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetW((LPBYTE)&pMsg, 0xA4, 0x04, sizeof(pMsg));

	int iCount = g_PartyMatchingDB.GetPartyMatchingWaitListForLeader(szName, pMsg.stList);

	pMsg.nUserIndex = aRecv->nUserIndex;
	pMsg.nListCount = iCount;
	pMsg.nResult = 0;

	DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// 140037AF0
void CExDBProtocol::GDReqCancelPartyMatching(int aIndex, _stReqCancelPartyMatching * aRecv)
{
	_stAnsCancelPartyMatching pResult;
	char szName[11];

	memset(szName, 0, sizeof(szName));
	memcpy(szName, aRecv->szName, 10);

	memset(&pResult, 0, sizeof(pResult));
	PHeadSubSetB((LPBYTE)&pResult, 0xA4, 0x06, sizeof(pResult));
	pResult.btType = aRecv->btType;
	pResult.nResult = 0;

	if ( aRecv->btType != 0 )
	{
		// waiting member cancels its request
		char szLeader[11];
		memset(szLeader, 0, sizeof(szLeader));

		g_PartyMatchingDB.GetPartyMatchingWaitList(szName, szLeader);
		g_PartyMatchingDB.DeleteWaitPartyMatchingList(szName);

		PARTYMATCHING_PARTYDATA * lpParty = g_PartyMatching.GetPartyDataByMember(szName);

		if ( lpParty != NULL )
		{
			char szPartyLeader[11];
			memset(szPartyLeader, 0, sizeof(szPartyLeader));
			memcpy(szPartyLeader, lpParty->m_UserData[0].szUserName, 10);

			g_PartyMatching.DelPartyMember(szName, szPartyLeader);
			g_PartyMatchingDB.UpdatePartyMatchingMemberCount(szPartyLeader, lpParty->m_UserCount);
			g_PartyMatchingDB.UpdatePartyMatchingEnergyElfStatus(szPartyLeader, g_PartyMatching.GetEnergyElfCount(szPartyLeader));
			g_PartyMatchingDB.DelPartyMember(szPartyLeader, szName);
			this->SendPartyMemberList(szPartyLeader, FALSE);
		}
		else
		{
			PARTYMATCHING_PARTYDATA * lpLeaderParty = g_PartyMatching.GetPartyDataByMember(szLeader);

			if ( lpLeaderParty != NULL && lpLeaderParty->m_UserData[0].iUsedInfo == 1 && lpLeaderParty->m_UserData[0].iUserConnected == 1 )
			{
				_stAnsWaitListPartyMatching pMsg;

				memset(&pMsg, 0, sizeof(pMsg));
				PHeadSubSetW((LPBYTE)&pMsg, 0xA4, 0x04, sizeof(pMsg));

				int iCount = g_PartyMatchingDB.GetPartyMatchingWaitListForLeader(szLeader, pMsg.stList);

				pMsg.nUserIndex = lpLeaderParty->m_UserData[0].iUserIndex;
				pMsg.nListCount = iCount;
				pMsg.nResult = 0;

				SendToGameServer(lpLeaderParty->m_UserData[0].iServerIndex, (LPBYTE)&pMsg, sizeof(pMsg));
			}
		}
	}
	else
	{
		// leader cancels the registration of the party
		g_PartyMatchingDB.DeletePartyMatchingList(szName);

		PARTYMATCHING_PARTYDATA * lpParty = g_PartyMatching.GetPartyDataByMaster(szName);

		if ( lpParty == NULL )
		{
			pResult.nResult = -1;
		}
		else
		{
			char szPartyLeader[11];
			memset(szPartyLeader, 0, sizeof(szPartyLeader));
			memcpy(szPartyLeader, lpParty->m_UserData[0].szUserName, 10);

			if ( strcmp(szPartyLeader, szName) != 0 )
			{
				g_PartyMatching.DelPartyMember(szName, szPartyLeader);
				g_PartyMatchingDB.UpdatePartyMatchingMemberCount(szPartyLeader, lpParty->m_UserCount);
				g_PartyMatchingDB.UpdatePartyMatchingEnergyElfStatus(szPartyLeader, g_PartyMatching.GetEnergyElfCount(szPartyLeader));
				g_PartyMatchingDB.DelPartyMember(szPartyLeader, szName);
			}
			else
			{
				if ( lpParty->m_UserCount > 1 )
				{
					pResult.nResult = 2;

					for ( int i = 1; i < MAX_PARTYMATCHING_MEMBER; i++ )
					{
						PARTYMATCHING_PARTYUSERDATA * lpUser = &lpParty->m_UserData[i];

						if ( lpUser->iUsedInfo == 1 && lpUser->iUserConnected == 1 )
						{
							pResult.nUserIndex = lpUser->iUserIndex;
							SendToGameServer(lpUser->iServerIndex, (LPBYTE)&pResult, sizeof(pResult));
						}
					}
				}

				_PARTY_MEMBER_WAIT_LIST stWaitList[10];
				memset(stWaitList, 0, sizeof(stWaitList));

				int iCount = g_PartyMatchingDB.GetPartyMatchingWaitListForLeader(szName, stWaitList);

				if ( iCount > 0 && iCount < 10 )
				{
					for ( int i = 0; i < iCount; i++ )
					{
						char szWaitName[11];
						memset(szWaitName, 0, sizeof(szWaitName));
						memcpy(szWaitName, stWaitList[i].szName, 10);

						FRIEND_MASTER * lpUser = g_FriendClass.SearchUser(szWaitName);

						if ( lpUser == NULL )
						{
							continue;
						}

						pResult.nUserIndex = lpUser->m_wNumber;
						pResult.btType = aRecv->btType;
						pResult.nResult = 1;

						g_PartyMatchingDB.DeleteWaitPartyMatchingList(szWaitName);
						SendToGameServer(lpUser->m_sServer, (LPBYTE)&pResult, sizeof(pResult));
					}
				}
			}
		}
	}

	pResult.btType = aRecv->btType;
	pResult.nUserIndex = aRecv->nUserIndex;

	DataSend(aIndex, (LPBYTE)&pResult, sizeof(pResult));
}

// 140038020: accept type 1 (automatic), member added without the confirmation of the leader
void CExDBProtocol::AutoAddPartyMember(char * szLeaderName, char * szMemberName, int iUserIndex, int aIndex, int iLevel, BYTE btClass, BYTE btEnergyElf, BYTE btMuHelperAssist)
{
	if ( strlen(szLeaderName) < 1 || strlen(szMemberName) < 1 )
	{
		return;
	}

	this->EnsureFriendMaster(iUserIndex, szMemberName, aIndex);

	FRIEND_MASTER * lpMember = g_FriendClass.SearchUser(szMemberName);
	int iMemberServer = (lpMember != NULL) ? lpMember->m_sFriendServer[0] : -1;	// the dump reads the node without a NULL check

	_stAnsAddPartyMember pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xA4, 0x05, sizeof(pMsg));
	pMsg.nUserIndex = -1;
	pMsg.nMemberIndex = iUserIndex;
	memcpy(pMsg.szMemberName, szMemberName, 10);

	PARTYMATCHING_PARTYDATA * lpParty = g_PartyMatching.GetPartyDataByMaster(szLeaderName);

	if ( lpParty == NULL )
	{
		pMsg.btSendType = 1;
		SendToGameServer(iMemberServer, (LPBYTE)&pMsg, sizeof(pMsg));
		return;
	}

	int iLeaderUserIndex = lpParty->m_UserData[0].iUserIndex;
	int iLeaderServer = lpParty->m_UserData[0].iServerIndex;
	int iServerCode = GetServerCode(aIndex);

	pMsg.nUserIndex = iLeaderUserIndex;

	int iResult = g_PartyMatching.AddPartyMember(iServerCode, aIndex, iUserIndex, szMemberName, szLeaderName, iLevel, btClass, btEnergyElf, btMuHelperAssist);

	pMsg.nResult = iResult;
	pMsg.btType = 2;
	pMsg.btSendType = 0;

	if ( iResult != -2 && iResult != -1 )
	{
		PARTYMATCHING_PARTYDATA * lpParty2 = g_PartyMatching.GetPartyDataByMaster(szLeaderName);

		if ( lpParty2 != NULL )
		{
			g_PartyMatchingDB.AddPartyMember(szLeaderName, szMemberName, iLevel, btClass, btEnergyElf, btMuHelperAssist, iServerCode);
			g_PartyMatchingDB.UpdatePartyMatchingMemberCount(lpParty2->m_UserData[0].szUserName, lpParty2->m_UserCount);
			g_PartyMatchingDB.UpdatePartyMatchingEnergyElfStatus(lpParty->m_UserData[0].szUserName, g_PartyMatching.GetEnergyElfCount(lpParty->m_UserData[0].szUserName));
		}
	}

	SendToGameServer(iLeaderServer, (LPBYTE)&pMsg, sizeof(pMsg));

	pMsg.btSendType = 1;
	SendToGameServer(iMemberServer, (LPBYTE)&pMsg, sizeof(pMsg));

	if ( iLeaderServer == aIndex )
	{
		this->DGAnsAddRealPartyMember(iLeaderUserIndex, iUserIndex, iLeaderServer);
	}

	this->SendPartyMemberList(szLeaderName, FALSE);
}

// 1400383C0: answer of the leader to a join request (1 accept, 2 refuse, 3 add after the MuHelper invitation)
void CExDBProtocol::GDReqAcceptMemberJoin(int aIndex, _stReqAddPartyMember * aRecv)
{
	char szLeader[11];
	char szMember[11];

	memset(szLeader, 0, sizeof(szLeader));
	memset(szMember, 0, sizeof(szMember));
	memcpy(szLeader, aRecv->szLeaderName, 10);
	memcpy(szMember, aRecv->szMemberName, 10);

	if ( strlen(szLeader) < 1 || strlen(szMember) < 1 )
	{
		return;
	}

	this->EnsureFriendMaster(aRecv->nUserIndex, szLeader, aIndex);

	FRIEND_MASTER * lpMember = g_FriendClass.SearchUser(szMember);
	int iMemberServer = -1;
	int iMemberNumber = -1;
	int iMemberChannel = 0;
	BOOL bFound = FALSE;

	if ( lpMember != NULL )
	{
		iMemberNumber = lpMember->m_wNumber;
		bFound = TRUE;
		iMemberServer = lpMember->m_sServer;
		iMemberChannel = (char)lpMember->m_btFriendState[0];
	}
	else if ( aRecv->btAlreadyParty == 1 )
	{
		iMemberNumber = aRecv->nMemberIndex;
		bFound = TRUE;
		iMemberChannel = GetServerCode(aIndex);
		this->EnsureFriendMaster(iMemberNumber, szMember, aIndex);
	}

	_stAnsAddPartyMember pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xA4, 0x05, sizeof(pMsg));
	pMsg.nUserIndex = aRecv->nUserIndex;
	pMsg.btManualJoin = aRecv->btManualJoin;
	pMsg.nMemberIndex = iMemberNumber;
	memcpy(pMsg.szMemberName, szMember, 10);

	if ( aRecv->btAlreadyParty != 0 )
	{
		// member already in the party of the GameServer: only the party matching data is updated
		g_PartyMatching.AddPartyMember(iMemberChannel, iMemberServer, iMemberNumber, szMember, szLeader, aRecv->nMemberLevel, aRecv->btMemberClass, aRecv->btMemberEnergyElf, aRecv->btMemberMuHelperAssist);

		PARTYMATCHING_PARTYDATA * lpParty = g_PartyMatching.GetPartyDataByMaster(szLeader);

		if ( lpParty != NULL )
		{
			g_PartyMatchingDB.AddPartyMember(szLeader, szMember, aRecv->nMemberLevel, aRecv->btMemberClass, aRecv->btMemberEnergyElf, aRecv->btMemberMuHelperAssist, iMemberChannel);
			g_PartyMatchingDB.UpdatePartyMatchingMemberCount(szLeader, lpParty->m_UserCount);
			g_PartyMatchingDB.UpdatePartyMatchingEnergyElfStatus(szLeader, g_PartyMatching.GetEnergyElfCount(szLeader));
		}

		return;
	}

	if ( bFound == FALSE )
	{
		pMsg.nResult = -1;
		pMsg.btType = aRecv->btType;
		pMsg.btSendType = 0;
		DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
		g_PartyMatchingDB.DeleteWaitPartyMatchingList(szMember);
		return;
	}

	if ( aRecv->btType == 3 )
	{
		PARTYMATCHING_PARTYDATA * lpParty = g_PartyMatching.GetPartyDataByMaster(szLeader);

		if ( lpParty == NULL )
		{
			pMsg.nResult = -1;
			pMsg.btType = aRecv->btType;
			pMsg.btSendType = 0;
			DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
			return;
		}

		int iLevel = aRecv->nMemberLevel;
		BYTE btClass = aRecv->btMemberClass;
		BYTE btEnergyElf = aRecv->btMemberEnergyElf;
		BYTE btMuHelperAssist = aRecv->btMemberMuHelperAssist;

		if ( iLevel == 0 )
		{
			g_PartyMatchingDB.GetPartyMatchingWaitMemberInfo(szMember, &iLevel, &btClass, &btEnergyElf, &btMuHelperAssist);
		}

		int iResult = g_PartyMatching.AddPartyMember(iMemberChannel, iMemberServer, iMemberNumber, szMember, szLeader, iLevel, btClass, btEnergyElf, btMuHelperAssist);

		if ( iResult == -1 )
		{
			iResult = -3;	// the answer packet of the dump keeps -1 but the following check uses -3
		}
		else if ( iResult != -2 )
		{
			PARTYMATCHING_PARTYDATA * lpParty2 = g_PartyMatching.GetPartyDataByMaster(szLeader);

			if ( lpParty2 != NULL )
			{
				g_PartyMatchingDB.AddPartyMember(szLeader, szMember, iLevel, btClass, btEnergyElf, btMuHelperAssist, iMemberChannel);
				g_PartyMatchingDB.UpdatePartyMatchingMemberCount(szLeader, lpParty2->m_UserCount);
				g_PartyMatchingDB.UpdatePartyMatchingEnergyElfStatus(szLeader, g_PartyMatching.GetEnergyElfCount(szLeader));
			}
		}

		// no answer packet for the type 3
		if ( iMemberServer == aIndex && iResult == 0 )
		{
			this->DGAnsAddRealPartyMember(lpParty->m_UserData[0].iUserIndex, iMemberNumber, aIndex);
		}

		this->SendPartyMemberList(szLeader, FALSE);
		g_PartyMatchingDB.DeleteWaitPartyMatchingList(szMember);
		return;
	}

	if ( aRecv->btType == 2 )
	{
		g_PartyMatchingDB.DeleteWaitPartyMatchingList(szMember);
		return;
	}

	if ( aRecv->btType == 1 )
	{
		PARTYMATCHING_PARTYDATA * lpParty = g_PartyMatching.GetPartyDataByMaster(szLeader);

		if ( lpParty == NULL )
		{
			if ( aRecv->btManualJoin != 1 )
			{
				pMsg.nResult = -1;
				pMsg.btType = aRecv->btType;
				pMsg.btSendType = 0;
				DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
				return;
			}

			int iChannel = GetServerChannel(aIndex);

			g_PartyMatching.CreateParty(iChannel, aIndex, aRecv->nUserIndex, szLeader, aRecv->nLeaderLevel, aRecv->btLeaderClass, aRecv->btLeaderEnergyElf);
			g_PartyMatchingDB.CreateParty(szLeader, iChannel, aRecv->nLeaderLevel, aRecv->btLeaderClass, aRecv->btLeaderEnergyElf);
		}

		int iLevel = aRecv->nMemberLevel;
		BYTE btClass = aRecv->btMemberClass;
		BYTE btEnergyElf = aRecv->btMemberEnergyElf;
		BYTE btMuHelperAssist = aRecv->btMemberMuHelperAssist;
		int iResult = 0;
		BOOL bAdd = TRUE;

		if ( iLevel == 0 && g_PartyMatchingDB.GetPartyMatchingWaitMemberInfo(szMember, &iLevel, &btClass, &btEnergyElf, &btMuHelperAssist) == -1 )
		{
			iResult = -2;
			pMsg.nResult = -2;
			bAdd = FALSE;
		}

		if ( bAdd == TRUE )
		{
			iResult = g_PartyMatching.AddPartyMember(iMemberChannel, iMemberServer, iMemberNumber, szMember, szLeader, iLevel, btClass, btEnergyElf, btMuHelperAssist);
			pMsg.nResult = iResult;

			if ( iResult == -1 )
			{
				iResult = -3;
			}
			else if ( iResult != -2 )
			{
				PARTYMATCHING_PARTYDATA * lpParty2 = g_PartyMatching.GetPartyDataByMaster(szLeader);

				if ( lpParty2 != NULL )
				{
					g_PartyMatchingDB.AddPartyMember(szLeader, szMember, iLevel, btClass, btEnergyElf, btMuHelperAssist, iMemberChannel);
					g_PartyMatchingDB.UpdatePartyMatchingMemberCount(szLeader, lpParty2->m_UserCount);
					g_PartyMatchingDB.UpdatePartyMatchingEnergyElfStatus(szLeader, g_PartyMatching.GetEnergyElfCount(szLeader));
				}
			}
		}

		pMsg.btType = aRecv->btType;
		pMsg.btSendType = 0;
		DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));

		pMsg.btSendType = 1;
		SendToGameServer(iMemberServer, (LPBYTE)&pMsg, sizeof(pMsg));

		if ( iMemberServer == aIndex && iResult == 0 )
		{
			this->DGAnsAddRealPartyMember(aRecv->nUserIndex, iMemberNumber, aIndex);
		}

		this->SendPartyMemberList(szLeader, FALSE);
		g_PartyMatchingDB.DeleteWaitPartyMatchingList(szMember);
		return;
	}

	// other types: answer 0 to the leader and to the member
	pMsg.nResult = 0;
	pMsg.btType = aRecv->btType;
	pMsg.btSendType = 0;
	DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));

	if ( g_PartyMatching.GetPartyDataByMaster(szLeader) != NULL )
	{
		pMsg.btSendType = 1;
		SendToGameServer(iMemberServer, (LPBYTE)&pMsg, sizeof(pMsg));
	}

	g_PartyMatchingDB.DeleteWaitPartyMatchingList(szMember);
}

// 140038BE0 (A4:10): add the member to the real party of the GameServer
void CExDBProtocol::DGAnsAddRealPartyMember(int iLeaderUserIndex, int iMemberUserIndex, int aIndex)
{
	_stAnsAddRealPartyMember pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xA4, 0x10, sizeof(pMsg));
	pMsg.nLeaderUserIndex = iLeaderUserIndex;
	pMsg.nMemberUserIndex = iMemberUserIndex;

	DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// 140038C30 (A4:11): member list to every connected member
void CExDBProtocol::SendPartyMemberList(char * szLeaderName, BOOL bEmpty)
{
	PARTYMATCHING_PARTYDATA * lpParty = g_PartyMatching.GetPartyDataByMaster(szLeaderName);

	if ( lpParty == NULL )
	{
		return;
	}

	if ( lpParty->m_UserCount < 1 )
	{
		bEmpty = TRUE;
	}

	for ( int n = 0; n < MAX_PARTYMATCHING_MEMBER; n++ )
	{
		PARTYMATCHING_PARTYUSERDATA * lpRecv = &lpParty->m_UserData[n];

		if ( lpRecv->iUserConnected != 1 || lpRecv->iUsedInfo != 1 )
		{
			continue;
		}

		_stAnsSendPartyMemberList pMsg;

		memset(&pMsg, 0, sizeof(pMsg));
		PHeadSubSetB((LPBYTE)&pMsg, 0xA4, 0x11, sizeof(pMsg));
		pMsg.nUserIndex = lpRecv->iUserIndex;
		pMsg.nMemberCount = lpParty->m_UserCount;
		pMsg.nPartyMatchingIndex = lpParty->m_PartyMatchingIndex;

		if ( bEmpty != FALSE )
		{
			pMsg.nMemberCount = 0;
		}
		else
		{
			for ( int i = 0; i < MAX_PARTYMATCHING_MEMBER; i++ )
			{
				PARTYMATCHING_PARTYUSERDATA * lpUser = &lpParty->m_UserData[i];

				if ( lpUser->iUsedInfo == 0 )
				{
					continue;
				}

				pMsg.stList[i].bUse = lpUser->iUsedInfo;
				pMsg.stList[i].bFlag = (lpUser->iServerIndex == lpRecv->iServerIndex) ? 1 : 0;
				memcpy(pMsg.stList[i].Name, lpUser->szUserName, 10);
				pMsg.stList[i].nUserIndex = lpUser->iUserIndex;
				pMsg.stList[i].nServerChannel = lpUser->iServerNumber + 1;
				pMsg.stList[i].nMuHelperAssist = lpUser->btMuHelperAssist;
			}
		}

		SendToGameServer(lpRecv->iServerIndex, (LPBYTE)&pMsg, sizeof(pMsg));
	}
}

// 140038F00: empty member list to the user that leaves the party
void CExDBProtocol::SendEmptyPartyMemberList(char * szName)
{
	PARTYMATCHING_PARTYDATA * lpParty = g_PartyMatching.GetPartyDataByMember(szName);

	if ( lpParty == NULL )
	{
		return;
	}

	for ( int n = 0; n < MAX_PARTYMATCHING_MEMBER; n++ )
	{
		PARTYMATCHING_PARTYUSERDATA * lpUser = &lpParty->m_UserData[n];

		if ( lpUser->iUserConnected != 1 || lpUser->iUsedInfo != 1 || strcmp(lpUser->szUserName, szName) != 0 )
		{
			continue;
		}

		_stAnsSendPartyMemberList pMsg;

		memset(&pMsg, 0, sizeof(pMsg));
		PHeadSubSetB((LPBYTE)&pMsg, 0xA4, 0x11, sizeof(pMsg));
		pMsg.nUserIndex = lpUser->iUserIndex;
		pMsg.nMemberCount = 0;
		pMsg.nPartyMatchingIndex = lpParty->m_PartyMatchingIndex;

		SendToGameServer(lpUser->iServerIndex, (LPBYTE)&pMsg, sizeof(pMsg));
	}
}

// 1400390B0
void CExDBProtocol::GDReqDeletePartyUser(int aIndex, _stReqDelPartyUserPartyMatching * aRecv)
{
	char szTarget[11];

	memset(szTarget, 0, sizeof(szTarget));
	memcpy(szTarget, aRecv->szTargetName, 10);

	PARTYMATCHING_PARTYDATA * lpParty = g_PartyMatching.GetPartyDataByMember(szTarget);

	if ( lpParty == NULL )
	{
		return;
	}

	int iLeaderUserIndex = lpParty->m_UserData[0].iUserIndex;
	int iLeaderServer = lpParty->m_UserData[0].iServerIndex;
	int iTargetUserIndex = -1;
	int iTargetServer = -1;
	char szLeader[11];

	memset(szLeader, 0, sizeof(szLeader));
	memcpy(szLeader, lpParty->m_UserData[0].szUserName, 10);

	for ( int i = 0; i < MAX_PARTYMATCHING_MEMBER; i++ )
	{
		if ( strcmp(lpParty->m_UserData[i].szUserName, szTarget) == 0 )
		{
			iTargetUserIndex = lpParty->m_UserData[i].iUserIndex;
			iTargetServer = lpParty->m_UserData[i].iServerIndex;
			break;
		}
	}

	if ( strcmp(szTarget, szLeader) == 0 )
	{
		// the leader leaves: the leadership goes to the next member, or the party is removed
		char szNewLeader[11];
		BOOL bChanged = FALSE;

		memset(szNewLeader, 0, sizeof(szNewLeader));

		int iUserCount = lpParty->m_UserCount;

		if ( g_PartyMatching.ChangeLeader(szLeader, szNewLeader, FALSE) == 1 && lpParty->m_UserCount >= 2 )
		{
			bChanged = TRUE;

			this->SendEmptyPartyMemberList(szTarget);
			g_PartyMatching.DelPartyMember(szTarget, szNewLeader);
			g_PartyMatchingDB.DelPartyMember(szNewLeader, szTarget);
			this->SendPartyMemberList(szNewLeader, FALSE);

			iUserCount = lpParty->m_UserCount;
		}
		else
		{
			g_PartyMatchingDB.DeletePartyMatchingList(szLeader);
			this->SendPartyMemberList(szLeader, TRUE);
			g_PartyMatching.DeleteParty(szLeader);	// lpParty is freed here (the dump reads its member count after)
			g_PartyMatchingDB.DeleteParty(szLeader);

			_stAnsCancelPartyMatching pCancel;

			memset(&pCancel, 0, sizeof(pCancel));
			PHeadSubSetB((LPBYTE)&pCancel, 0xA4, 0x06, sizeof(pCancel));
			pCancel.btType = 0;
			pCancel.nUserIndex = iLeaderUserIndex;
			pCancel.nResult = 0;

			SendToGameServer(iLeaderServer, (LPBYTE)&pCancel, sizeof(pCancel));
		}

		if ( iUserCount <= 1 || bChanged == FALSE )
		{
			this->NotifyPartyWaitListCancel(szLeader);
		}
	}
	else
	{
		this->SendEmptyPartyMemberList(szTarget);
		g_PartyMatching.DelPartyMember(szTarget, szLeader);
		g_PartyMatchingDB.DelPartyMember(szLeader, szTarget);
		g_PartyMatchingDB.UpdatePartyMatchingMemberCount(szLeader, lpParty->m_UserCount);
		g_PartyMatchingDB.UpdatePartyMatchingEnergyElfStatus(szLeader, g_PartyMatching.GetEnergyElfCount(szLeader));
		this->SendPartyMemberList(szLeader, FALSE);
	}

	this->SendPartyMemberRemoved(szLeader, szTarget, aRecv->btDelType);

	_stAnsDelPartyUserPartyMatching pResult;

	memset(&pResult, 0, sizeof(pResult));
	PHeadSubSetB((LPBYTE)&pResult, 0xA4, 0x07, sizeof(pResult));
	pResult.nUserIndex = aRecv->nUserIndex;
	pResult.nTargetIndex = iTargetUserIndex;
	pResult.nResult = 0;

	if ( aRecv->nUserIndex == iTargetUserIndex )
	{
		DataSend(aIndex, (LPBYTE)&pResult, sizeof(pResult));
	}
	else
	{
		pResult.btType = 0;
		DataSend(aIndex, (LPBYTE)&pResult, sizeof(pResult));

		pResult.btType = 1;
		SendToGameServer(iTargetServer, (LPBYTE)&pResult, sizeof(pResult));
	}
}

// 140039490: creates the friend node of a user that is not logged in the friend system yet
void CExDBProtocol::EnsureFriendMaster(int iUserIndex, char * szName, int aIndex)
{
	FRIEND_MASTER * lpUser = g_FriendClass.SearchUser(szName);

	if ( lpUser != NULL )
	{
		return;
	}

	if ( IsGameServer(aIndex) == FALSE )
	{
		return;
	}

	g_FriendClass.AddFriendMaster((WORD)iUserIndex, szName, (BYTE)GetServerCode(aIndex), (WORD)(short)aIndex);
}

// 140039560
void CExDBProtocol::GDReqChattingPartyMatching(_stReqChattingPartyMatching * aRecv)
{
	PARTYMATCHING_PARTYDATA * lpParty = g_PartyMatching.GetPartyDataByNumber(aRecv->nPartyIndex);

	if ( lpParty == NULL )
	{
		return;
	}

	_stAnsChattingPartyMatching pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xA4, 0x12, sizeof(pMsg));
	pMsg.nPartyIndex = aRecv->nPartyIndex;
	memcpy(pMsg.szChat, aRecv->szChat, sizeof(pMsg.szChat));
	memcpy(pMsg.szSendCharName, aRecv->szSendCharName, sizeof(pMsg.szSendCharName));

	for ( int i = 0; i < lpParty->m_UserCount && i < MAX_PARTYMATCHING_MEMBER; i++ )
	{
		PARTYMATCHING_PARTYUSERDATA * lpUser = &lpParty->m_UserData[i];

		if ( lpUser->iUserConnected != 1 || lpUser->iUsedInfo != 1 )
		{
			continue;
		}

		pMsg.nRecvUserIndex = lpUser->iUserIndex;
		pMsg.nPartyIndex = lpParty->m_PartyMatchingIndex;

		SendToGameServer(lpUser->iServerIndex, (LPBYTE)&pMsg, sizeof(pMsg));
	}
}

// 140039740
void CExDBProtocol::GDReqSendPartyMemberList(_stReqSendPartyMemberList * aRecv)
{
	char szLeader[11];

	memset(szLeader, 0, sizeof(szLeader));
	memcpy(szLeader, aRecv->szLeaderName, 10);

	this->SendPartyMemberList(szLeader, FALSE);
}

// 140039780: A4:06 (result 1) to the users waiting for the party, removed from the wait list
void CExDBProtocol::NotifyPartyWaitListCancel(char * szLeaderName)
{
	_stAnsCancelPartyMatching pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xA4, 0x06, sizeof(pMsg));
	pMsg.btType = 0;
	pMsg.nResult = 1;

	_PARTY_MEMBER_WAIT_LIST stWaitList[10];
	memset(stWaitList, 0, sizeof(stWaitList));

	int iCount = g_PartyMatchingDB.GetPartyMatchingWaitListForLeader(szLeaderName, stWaitList);

	if ( iCount <= 0 || iCount >= 10 )
	{
		return;
	}

	for ( int i = 0; i < iCount; i++ )
	{
		char szName[11];
		memset(szName, 0, sizeof(szName));
		memcpy(szName, stWaitList[i].szName, 10);

		FRIEND_MASTER * lpUser = g_FriendClass.SearchUser(szName);

		if ( lpUser == NULL )
		{
			continue;
		}

		pMsg.nUserIndex = lpUser->m_wNumber;

		g_PartyMatchingDB.DeleteWaitPartyMatchingList(szName);
		SendToGameServer(lpUser->m_sServer, (LPBYTE)&pMsg, sizeof(pMsg));
	}
}

// 1400398E0 (A4:14)
void CExDBProtocol::SendPartyMemberRemoved(char * szLeaderName, char * szTargetName, BYTE btDelType)
{
	PARTYMATCHING_PARTYDATA * lpParty = g_PartyMatching.GetPartyDataByMaster(szLeaderName);

	if ( lpParty == NULL || lpParty->m_UserCount < 1 )
	{
		return;
	}

	for ( int i = 0; i < MAX_PARTYMATCHING_MEMBER; i++ )
	{
		PARTYMATCHING_PARTYUSERDATA * lpUser = &lpParty->m_UserData[i];

		if ( lpUser->iUserConnected != 1 || lpUser->iUsedInfo != 1 )
		{
			continue;
		}

		SDHP_PARTY_MEMBER_REMOVED pMsg;

		memset(&pMsg, 0, sizeof(pMsg));
		PHeadSubSetB((LPBYTE)&pMsg, 0xA4, 0x14, sizeof(pMsg));
		pMsg.iUserIndex = lpUser->iUserIndex;
		pMsg.btDelType = btDelType;
		memcpy(pMsg.szTargetName, szTargetName, 10);

		SendToGameServer(lpUser->iServerIndex, (LPBYTE)&pMsg, sizeof(pMsg));
	}
}

// 140039A20
void CExDBProtocol::GDReqPartyLeaderChange(int aIndex, SDHP_REQ_PARTY_LEADER_CHANGE * aRecv)
{
	char szNewLeader[11];
	char szPartyLeader[11];

	memset(szNewLeader, 0, sizeof(szNewLeader));
	memcpy(szNewLeader, aRecv->szNewLeaderName, 10);

	PARTYMATCHING_PARTYDATA * lpParty = g_PartyMatching.GetPartyDataByMember(szNewLeader);

	if ( lpParty == NULL )
	{
		return;
	}

	memset(szPartyLeader, 0, sizeof(szPartyLeader));
	memcpy(szPartyLeader, lpParty->m_UserData[0].szUserName, 10);

	int iLeaderChannel = lpParty->m_UserData[0].iServerNumber;
	int iNewLeaderUserIndex = -1;
	int iNewLeaderServer = -1;
	int iNewLeaderChannel = -1;
	int iResult = 1;

	for ( int i = 0; i < MAX_PARTYMATCHING_MEMBER; i++ )
	{
		if ( strcmp(lpParty->m_UserData[i].szUserName, szNewLeader) == 0 )
		{
			iNewLeaderUserIndex = lpParty->m_UserData[i].iUserIndex;
			iNewLeaderServer = lpParty->m_UserData[i].iServerIndex;
			iNewLeaderChannel = lpParty->m_UserData[i].iServerNumber;
			break;
		}
	}

	char szRecvLeader[11];
	memset(szRecvLeader, 0, sizeof(szRecvLeader));
	memcpy(szRecvLeader, aRecv->szLeaderName, 10);

	if ( strcmp(szPartyLeader, szRecvLeader) == 0 && iNewLeaderUserIndex >= 0 &&
		g_PartyMatching.ChangeLeader(szPartyLeader, szNewLeader, TRUE) == 1 )
	{
		this->NotifyPartyWaitListCancel(szPartyLeader);
	}
	else
	{
		iResult = 0;
	}

	BOOL bOtherChannel = (iNewLeaderChannel > -1 && iLeaderChannel != iNewLeaderChannel) ? TRUE : FALSE;

	SDHP_ANS_PARTY_LEADER_CHANGE pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xA4, 0x13, sizeof(pMsg));
	pMsg.iUserIndex = aRecv->iUserIndex;
	pMsg.iNewLeaderIndex = iNewLeaderUserIndex;
	pMsg.iResult = iResult;
	pMsg.btFlag = 0;

	if ( bOtherChannel == TRUE )
	{
		pMsg.btFlag = 1;
		DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
		this->SendPartyMemberList(szNewLeader, FALSE);

		if ( iResult != 0 && IsGameServer(iNewLeaderServer) == TRUE )
		{
			pMsg.btFlag = 2;
			DataSend(iNewLeaderServer, (LPBYTE)&pMsg, sizeof(pMsg));
			this->SendPartyMemberList(szNewLeader, FALSE);
		}
	}
	else
	{
		DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
		this->SendPartyMemberList(szNewLeader, FALSE);
	}
}

// 140039CA0
void CExDBProtocol::GDReqMuHelperPartyAssist(SDHP_REQ_MUHELPER_PARTY_ASSIST * aRecv)
{
	char szName[11];

	memset(szName, 0, sizeof(szName));
	memcpy(szName, aRecv->szName, 10);

	PARTYMATCHING_PARTYDATA * lpParty = g_PartyMatching.GetPartyDataByMember(szName);

	if ( lpParty == NULL )
	{
		return;
	}

	for ( int i = 0; i < MAX_PARTYMATCHING_MEMBER; i++ )
	{
		if ( lpParty->m_UserData[i].iUsedInfo == 1 && strcmp(lpParty->m_UserData[i].szUserName, szName) == 0 )
		{
			lpParty->m_UserData[i].btMuHelperAssist = aRecv->btAssist;
			g_PartyMatchingDB.SetPartyMemberMuHelperAssist(szName, aRecv->btAssist);
			break;
		}
	}

	this->SendPartyMemberList(lpParty->m_UserData[0].szUserName, FALSE);
}

// 140039D90
void CExDBProtocol::GDReqMuHelperPartySettings(int aIndex, SDHP_REQ_MUHELPER_PARTY_SETTINGS * aRecv)
{
	SDHP_ANS_MUHELPER_PARTY_SETTINGS pMsg;
	char szName[11];

	memset(szName, 0, sizeof(szName));
	memcpy(szName, aRecv->szName, 10);

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xA4, 0x16, sizeof(pMsg));
	pMsg.aIndex = aRecv->aIndex;
	pMsg.iResult = g_PartyMatchingDB.PartyMatchingInfoLoad(szName, pMsg.szTitle, pMsg.szPassword, &pMsg.wMinLevel, &pMsg.wMaxLevel,
		&pMsg.btUsePassword, &pMsg.btAcceptType, &pMsg.btEnergyElfRequire);

	DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// 140039E70
void CExDBProtocol::GDSaveMuHelperPartySettings(SDHP_SAVE_MUHELPER_PARTY_SETTINGS * aRecv)
{
	char szName[11];
	char szTitle[42];
	char szPassword[5];

	memset(szName, 0, sizeof(szName));
	memset(szTitle, 0, sizeof(szTitle));
	memset(szPassword, 0, sizeof(szPassword));
	memcpy(szName, aRecv->szName, 10);
	memcpy(szTitle, aRecv->szTitle, 41);

	if ( SQLSyntexCheck(szTitle) == FALSE )
	{
		return;
	}

	// The dump escapes the quotes with std::regex_replace and discards the result (14003CCF0 / 14003CAF0)
	ExDBEscapeQuotes(szTitle);

	memcpy(szPassword, aRecv->szPassword, 4);

	g_PartyMatchingDB.PartyMatchingInfoSave(szName, szTitle, szPassword, aRecv->wMinLevel, aRecv->wMaxLevel, aRecv->btUsePassword,
		aRecv->btAcceptType, aRecv->btEnergyElfRequire);
}

// 14003A0C0
void CExDBProtocol::GDReqPartyMemberMove(int aIndex, SDHP_REQ_PARTY_MEMBER_MOVE * aRecv)
{
	SDHP_ANS_PARTY_MEMBER_MOVE pMsg;
	char szName[11];

	memset(szName, 0, sizeof(szName));
	memcpy(szName, aRecv->szName, 10);

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xA4, 0x18, sizeof(pMsg));
	pMsg.aIndex = aRecv->aIndex;
	pMsg.iResult = 0;
	pMsg.iSlot = aRecv->iSlot;
	pMsg.btX = aRecv->btX;
	pMsg.btY = aRecv->btY;
	pMsg.iServerCode = -1;

	PARTYMATCHING_PARTYDATA * lpParty = g_PartyMatching.GetPartyDataByMember(szName);

	if ( lpParty != NULL )
	{
		int iSlot = (aRecv->iSlot != 16) ? aRecv->iSlot : 0;

		if ( iSlot >= 0 && iSlot < MAX_PARTYMATCHING_MEMBER )
		{
			PARTYMATCHING_PARTYUSERDATA * lpUser = &lpParty->m_UserData[iSlot];

			if ( lpUser->iUsedInfo == 1 && lpUser->iUserConnected == 1 && lpUser->iServerNumber != -1 && lpUser->iServerIndex != -1 )
			{
				tagSERVER_ENGINE * lpServer = g_ServerMng.GetServer(lpUser->iServerIndex);
				int iServerCode = lpServer->m_ServerCode;

				if ( lpServer->m_ServerKind == 0 || lpServer->m_ServerKind == 1 )
				{
					memcpy(pMsg.szName, lpUser->szUserName, 10);
					pMsg.iServerCode = iServerCode;
					pMsg.iResult = 1;
				}
			}
		}
	}

	DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// 14003A1F0
void CExDBProtocol::GDReqPartySummon(SDHP_REQ_PARTY_SUMMON * aRecv)
{
	char szName[11];

	memset(szName, 0, sizeof(szName));
	memcpy(szName, aRecv->szName, 10);

	PARTYMATCHING_PARTYDATA * lpParty = g_PartyMatching.GetPartyDataByMaster(szName);

	if ( lpParty == NULL || lpParty->m_UserData[0].iUserConnected == 0 || lpParty->m_UserData[0].iServerIndex == -1 )
	{
		return;
	}

	SDHP_ANS_PARTY_SUMMON pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xA4, 0x19, sizeof(pMsg));
	memcpy(pMsg.szLeaderName, lpParty->m_UserData[0].szUserName, 10);
	pMsg.iServerCode = g_ServerMng.GetServer(lpParty->m_UserData[0].iServerIndex)->m_ServerCode;
	pMsg.wMapNumber = aRecv->wMapNumber;
	pMsg.btX = aRecv->btX;
	pMsg.btY = aRecv->btY;

	for ( int i = 1; i < MAX_PARTYMATCHING_MEMBER; i++ )
	{
		PARTYMATCHING_PARTYUSERDATA * lpUser = &lpParty->m_UserData[i];

		if ( lpUser->iUsedInfo == 0 || lpUser->iUserConnected == 0 || lpUser->iServerNumber == -1 || lpUser->iServerIndex == -1 )
		{
			continue;
		}

		BYTE btKind = g_ServerMng.GetServer(lpUser->iServerIndex)->m_ServerKind;

		if ( btKind != 0 && btKind != 1 )
		{
			continue;
		}

		if ( lpUser->btMuHelperAssist == 0 )
		{
			continue;
		}

		pMsg.aIndex = lpUser->iUserIndex;
		memcpy(pMsg.szMemberName, lpUser->szUserName, 10);

		DataSend(lpUser->iServerIndex, (LPBYTE)&pMsg, sizeof(pMsg));
	}
}

// 14003A490
void CExDBProtocol::GDReqMuHelperPartyInvite(int aIndex, SDHP_REQ_MUHELPER_PARTY_INVITE * aRecv)
{
	char szLeader[11];
	char szTarget[11];

	memset(szLeader, 0, sizeof(szLeader));
	memset(szTarget, 0, sizeof(szTarget));
	memcpy(szLeader, aRecv->szLeaderName, 10);
	memcpy(szTarget, aRecv->szTargetName, 10);

	if ( g_PartyMatching.GetPartyDataByMaster(szLeader) == NULL )
	{
		return;
	}

	FRIEND_MASTER * lpTarget = g_FriendClass.SearchUser(szTarget);

	if ( lpTarget != NULL && lpTarget->m_sServer != -1 )
	{
		SDHP_MUHELPER_PARTY_INVITE pMsg;

		memset(&pMsg, 0, sizeof(pMsg));
		PHeadSubSetB((LPBYTE)&pMsg, 0xA4, 0x21, sizeof(pMsg));
		pMsg.aIndex = lpTarget->m_wNumber;
		memcpy(pMsg.szLeaderName, szLeader, 10);
		memcpy(pMsg.szTargetName, szTarget, 10);
		pMsg.btGensType = aRecv->btGensType;

		DataSend(lpTarget->m_sServer, (LPBYTE)&pMsg, sizeof(pMsg));
	}
	else
	{
		_stAnsPartyMatchingResult pResult;

		memset(&pResult, 0, sizeof(pResult));
		PHeadSubSetB((LPBYTE)&pResult, 0xA4, 0x20, sizeof(pResult));
		pResult.nUserIndex = aRecv->aIndex;
		pResult.nResult = -1;

		DataSend(aIndex, (LPBYTE)&pResult, sizeof(pResult));
	}
}

// 14003A5D0
void CExDBProtocol::GDMuHelperPartyInviteResult(SDHP_MUHELPER_PARTY_INVITE_RESULT * aRecv)
{
	char szLeader[11];

	memset(szLeader, 0, sizeof(szLeader));
	memcpy(szLeader, aRecv->szLeaderName, 10);

	if ( g_PartyMatching.GetPartyDataByMaster(szLeader) == NULL )
	{
		return;
	}

	FRIEND_MASTER * lpLeader = g_FriendClass.SearchUser(szLeader);

	if ( lpLeader == NULL )
	{
		return;
	}

	_stAnsPartyMatchingResult pResult;

	memset(&pResult, 0, sizeof(pResult));
	PHeadSubSetB((LPBYTE)&pResult, 0xA4, 0x20, sizeof(pResult));
	pResult.nUserIndex = lpLeader->m_wNumber;
	pResult.nResult = aRecv->iResult;

	DataSend(lpLeader->m_sServer, (LPBYTE)&pResult, sizeof(pResult));
}

// ---------------------------------------------------------------------------------------------------
// hooks (Hooks.h)

void ExDBInit()
{
	if ( g_Config.UseExDataServer == false )
	{
		return;
	}

	m_EXDSProtocol.Init();
}

void ExDBClose()
{
	m_EXDSProtocol.Close();
}

void ExDBGensLoadFile(const char * szFile)
{
	g_GensSystemDS.LoadFile(szFile);
}

void ExDBGensRankingTimer()
{
	g_GensSystemDS.RankingTimer();
}

void ExDBGensRefreshRankingManual()
{
	g_GensSystemDS.ManualRefreshRanking(0);	// "System Administrator"
}

// Local SDK entry for S22 IGC.DataServer_dump.exe sub_140059BF0.
// Share ownership with EX dispatch and Down before accessing cache pointers.
void ExDBPartyMatchingProc()
{
	base::ScopedLock UserDataLock(m_EXDSProtocol.m_UserDataLock);

	g_PartyMatching.Proc();
}

// Local SDK entry for S22 IGC.DataServer_dump.exe sub_14004B380.
// Share ownership with EX dispatch and Down before accessing cache pointers.
void ExDBServerConnect(int aIndex)
{
	base::ScopedLock UserDataLock(m_EXDSProtocol.m_UserDataLock);

	g_GuildClass.ServerConnect();
}

// Local SDK Down entry from S22 IGC.DataServer_dump.exe sub_1400672F0.
// Correct original missing Party/Guild invalidation before transport slot reuse.
// The close driver enters here without registry, I/O or subsystem locks.
void ExDBServerDown(int aIndex)
{
	base::ScopedLock UserDataLock(m_EXDSProtocol.m_UserDataLock);

	g_PartyMatching.ServerDown(aIndex);
	g_GuildClass.ServerDown(aIndex);
	g_FriendClass.ServerDown(aIndex);
}
