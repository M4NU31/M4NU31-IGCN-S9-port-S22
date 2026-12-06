//////////////////////////////////////////////////////////////////////
// DSprotocol2_C3.cpp
// CDataServerProtocol (DS-A2): head C3 of the S22 dispatcher 1400118E0 (all subheads), the data sent after the
// character info (head 06), LuaQuery (FD) and ExtendedItemOption (E9:10..12 and helpers of DS-A1).
#include "stdafx.h"
#include "DSprotocol.h"
#include "DSprotocol2_Util.h"
#include "giocp.h"
#include "TLog.h"
#include "winutil.h"
#include "Query.h"
#include "ServerEngine.h"

#define DS2_COLOR_RED		RGB(0xFF, 0x00, 0x00)	// COLORREF 0x0000FF of the dump
#define DS2_COLOR_YELLOW	RGB(0xFF, 0xFF, 0x00)	// COLORREF 0x00FFFF
#define DS2_COLOR_ICEWIND	RGB(0x00, 0xBF, 0xFF)	// COLORREF 0xFFBF00

// S22 IGC.DataServer_dump.exe sub_1400118E0 (C3 branch): original owner; checked SQL/frame handling is a local defect correction.
bool CDataServerProtocol::ProtocolCoreC3(int aIndex, LPBYTE aRecv, int iSize)
{
	if (aRecv == NULL || iSize < sizeof(PBMSG_HEAD2))
	{
		return false;
	}

	if (aRecv[0] == 0xC1)
	{
		if (aRecv[1] != iSize || aRecv[2] != 0xC3)
		{
			return false;
		}

		switch ( aRecv[3] )
		{
			case 0x04:
				this->GDDisconnectOtherChannel(aIndex, (SDHP_DISCONNECT_OTHER_CHANNEL *)aRecv);
				break;
			case 0x11:
				this->GDReqDuelLog(aIndex, (SDHP_REQ_DUEL_LOG *)aRecv);
				break;
			case 0x12:
				this->GDReqGrandResetRewardSave(aIndex, (SDHP_GRAND_RESET_REWARD *)aRecv);
				break;
			case 0x20:
				this->GDReqServerRelayValue(aIndex, (SDHP_SERVER_RELAY_VALUE *)aRecv);
				break;
			case 0x21:
				this->GDReqServerRelayData(aIndex, (SDHP_SERVER_RELAY_DATA *)aRecv);
				break;
			case 0x30:
				this->GDReqPkClearCooldownSave(aIndex, (SDHP_PK_CLEAR_COOLDOWN *)aRecv);
				break;
			case 0x40:
				this->GDReqLimitedUseCommandLoad(aIndex, (SDHP_LIMITED_USE_COMMAND *)aRecv);
				break;
			case 0x41:
				this->GDReqLimitedUseCommandIncrease(aIndex, (SDHP_LIMITED_USE_COMMAND *)aRecv);
				break;
			case 0x43:
				this->GDReqValueLimitSave(aIndex, (SDHP_VALUE_LIMIT *)aRecv);
				break;
			case 0x50:
				this->GDReqIceWindCastleData(aIndex);
				break;
			case 0x51:
				this->GDReqIceWindGuildList(aIndex);
				break;
			case 0x52:
				if (iSize >= sizeof(SDHP_REQ_ICE_WIND_GUILD_REGISTER))
				{
					this->GDReqIceWindGuildRegister(aIndex, (SDHP_REQ_ICE_WIND_GUILD_REGISTER *)aRecv);
				}
				break;
			case 0x53:
				if (iSize >= sizeof(SDHP_ICE_WIND_CASTLE_DATA))
				{
					this->GDReqIceWindCastleDataSave(aIndex, (SDHP_ICE_WIND_CASTLE_DATA *)aRecv);
				}
				break;
			case 0x54:
				this->GDReqIceWindGuildListReset(aIndex);
				break;
			case 0x60:
				this->GDReqDivorce(aIndex, (SDHP_CHARACTER_NAME_DS *)aRecv);
				break;
			case 0x61:
				this->GDReqDivorceNotify(aIndex, (SDHP_CHARACTER_NAME_DS *)aRecv);
				break;
			case 0x70:
				if (iSize >= sizeof(SDHP_REQ_HUNT_POINT_LOAD))
				{
					this->GDReqHuntPointLoad(aIndex, (SDHP_REQ_HUNT_POINT_LOAD *)aRecv);
				}
				break;
			case 0x72:
				if (iSize >= sizeof(SDHP_REQ_HUNT_POINT_WEEK_RESET))
				{
					this->GDReqHuntPointWeekReset(aIndex, (SDHP_REQ_HUNT_POINT_WEEK_RESET *)aRecv);
				}
				break;
			case 0x73:
				this->GDReqHuntPointMonstersReset(aIndex);
				break;
			case 0x80:
				this->GDReqCustomQuestSave(aIndex, (SDHP_CUSTOM_QUEST_INFO *)aRecv);
				break;
			case 0x81:
				this->GDReqCustomQuestLoad(aIndex, (SDHP_REQ_CHARACTER_INFO_DS *)aRecv);
				break;
			case 0x90:
				this->GDReqResetInfoLoad(aIndex, (SDHP_REQ_CHARACTER_INFO_DS *)aRecv);
				break;
			case 0x91:
				this->GDReqResetInfoSave(aIndex, (SDHP_REQ_RESET_INFO_SAVE *)aRecv);
				break;
			case 0x92:
				this->GDReqResetInfoReset(aIndex, (SDHP_REQ_RESET_INFO_SAVE *)aRecv);
				break;
			case 0xA0:
				this->GDReqRestrictedItemList(aIndex, (SDHP_REQ_RESTRICTED_ITEM_LIST *)aRecv);
				break;
			case 0xA1:
				this->GDReqRestrictedItemAdd(aIndex, (SDHP_REQ_RESTRICTED_ITEM_ADD *)aRecv);
				break;
			case 0xB0:
				this->GDReqAutoStatLoad(aIndex, (SDHP_REQ_CHARACTER_INFO_DS *)aRecv);
				break;
			case 0xB1:
				this->GDReqAutoStatSave(aIndex, (SDHP_REQ_AUTO_STAT_SAVE *)aRecv);
				break;
		}
	}
	else
	{
		if (aRecv[0] != 0xC2 || iSize < sizeof(PWMSG_HEAD2) || MAKE_NUMBERW(aRecv[1], aRecv[2]) != iSize || aRecv[3] != 0xC3)
		{
			return false;
		}

		switch ( aRecv[4] )
		{
			case 0x71:
				if ( iSize != sizeof(SDHP_REQ_HUNT_POINT_SAVE) )
				{
					g_Log.AddC(LOG_MAIN, DS2_COLOR_RED, "[HuntPoint] Save packet size %d, expected %d: GameServer and DataServer builds differ", iSize, (int)sizeof(SDHP_REQ_HUNT_POINT_SAVE));
					break;
				}

				this->GDReqHuntPointSave(aIndex, (SDHP_REQ_HUNT_POINT_SAVE *)aRecv);
				break;
			case 0x91:
				this->GDReqStatsSystemSave(aIndex, (SDHP_STATS_SYSTEM *)aRecv);
				break;
		}
	}

	return true;
}

//////////////////////////////////////////////////////////////////////
// C3:04 / 11 / 12 / 20 / 21
//////////////////////////////////////////////////////////////////////

// 1400226C0: relayed to every server of the map server group (sender included)
void CDataServerProtocol::GDDisconnectOtherChannel(int aIndex, SDHP_DISCONNECT_OTHER_CHANNEL * aRecv)
{
	SDHP_DISCONNECT_OTHER_CHANNEL pMsg;
	memset(&pMsg, 0, sizeof(pMsg));

	PHeadSubSetB((LPBYTE)&pMsg, 0xC3, 0x04, sizeof(pMsg));
	memcpy(pMsg.szAccountID, aRecv->szAccountID, sizeof(pMsg.szAccountID));
	pMsg.wMapSvrGroup = aRecv->wMapSvrGroup;

	DS2SendToMapSvrGroup(aIndex, (LPBYTE)&pMsg, sizeof(pMsg), aRecv->wMapSvrGroup);
}

// 1400257F0 (CQuery [10], statement left open as in the dump)
void CDataServerProtocol::GDReqDuelLog(int aIndex, SDHP_REQ_DUEL_LOG * aRecv)
{
	this->m_CharMiscDB.ExecQuery("INSERT INTO IGC_DuelLog (Player1, Player2, Score1, Score2, Winner, Date) VALUES ('%s','%s',%d, %d, %d, GETDATE())",
		SQL_ESCAPE(aRecv->szPlayer1), SQL_ESCAPE(aRecv->szPlayer2), aRecv->btScore1, aRecv->btScore2, aRecv->btWinner);
}

// 140026790 ([DataServer] NexusGRSystem, CQuery [0])
void CDataServerProtocol::GDReqGrandResetRewardSave(int aIndex, SDHP_GRAND_RESET_REWARD * aRecv)
{
	if ( g_Config.NexusGRSystem == false )
	{
		return;
	}

	this->m_CharDB.ExecQuery("UPDATE IGC_GrandResetReward SET allstats = %d, strength = %d, dexterity = %d, vitality = %d, energy = %d, bonuscoin =%d WHERE character_id = %d",
		aRecv->iAllStats, aRecv->iStrength, aRecv->iDexterity, aRecv->iVitality, aRecv->iEnergy, aRecv->iBonusCoin, aRecv->iCharacterId);

	this->m_CharDB.Close();
}

// 140026620: C3:12 after the character info (head 06)
void CDataServerProtocol::GDGrandResetRewardLoad(int aIndex, int iCharacterId, int iUserIndex)
{
	if ( g_Config.NexusGRSystem == false )
	{
		return;
	}

	this->m_CharDB.ExecQuery("SELECT * FROM IGC_GrandResetReward WHERE character_id = %d", iCharacterId);

	SDHP_GRAND_RESET_REWARD pMsg;
	memset(&pMsg, 0, sizeof(pMsg));

	PHeadSubSetB((LPBYTE)&pMsg, 0xC3, 0x12, sizeof(pMsg));

	if ( this->m_CharDB.Fetch() != SQL_NO_DATA )
	{
		pMsg.iCharacterId = iCharacterId;
		pMsg.iUserIndex = iUserIndex;
		pMsg.iAllStats = this->m_CharDB.GetAsInteger("allstats");
		pMsg.iStrength = this->m_CharDB.GetAsInteger("strength");
		pMsg.iDexterity = this->m_CharDB.GetAsInteger("dexterity");
		pMsg.iVitality = this->m_CharDB.GetAsInteger("vitality");
		pMsg.iEnergy = this->m_CharDB.GetAsInteger("energy");
		pMsg.iBonusCoin = this->m_CharDB.GetAsInteger("bonuscoin");
		this->m_CharDB.Close();

		DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
	}
	else
	{
		this->m_CharDB.Close();
		this->m_CharDB.ExecQuery("INSERT INTO IGC_GrandResetReward (character_id, allstats, strength, dexterity, vitality, energy, bonuscoin) VALUES (%d, 0, 0, 0, 0, 0, 0)", iCharacterId);
		this->m_CharDB.Close();
	}
}

// 140026800: to the first server of kind 3 of the map server group of the sender
void CDataServerProtocol::GDReqServerRelayValue(int aIndex, SDHP_SERVER_RELAY_VALUE * aRecv)
{
	SDHP_SERVER_RELAY_VALUE pMsg;

	PHeadSubSetB((LPBYTE)&pMsg, 0xC3, 0x20, sizeof(pMsg));
	pMsg.iServerCode = g_ServerMng.GetServer(aIndex)->m_ServerCode;
	pMsg.iValue = aRecv->iValue;

	for ( int i = 0; i < MAX_SERVER; i++ )
	{
		if ( g_ServerMng.GetServer(i)->m_Index != -1 &&
			g_ServerMng.GetServer(i)->m_Type == g_ServerMng.GetServer(aIndex)->m_Type &&
			g_ServerMng.GetServer(i)->m_ServerGroup == g_ServerMng.GetServer(aIndex)->m_ServerGroup &&
			g_ServerMng.GetServer(i)->m_ServerKind == 3 )
		{
			DataSend(i, (LPBYTE)&pMsg, sizeof(pMsg));
			break;
		}
	}
}

// 1400268E0: to the server iServerCode of the map server group of the sender
void CDataServerProtocol::GDReqServerRelayData(int aIndex, SDHP_SERVER_RELAY_DATA * aRecv)
{
	SDHP_SERVER_RELAY_DATA pMsg;

	PHeadSubSetB((LPBYTE)&pMsg, 0xC3, 0x21, sizeof(pMsg));
	pMsg.iServerCode = aRecv->iServerCode;
	memcpy(pMsg.dwData, aRecv->dwData, sizeof(pMsg.dwData));

	for ( int i = 0; i < MAX_SERVER; i++ )
	{
		if ( g_ServerMng.GetServer(i)->m_Index != -1 &&
			g_ServerMng.GetServer(i)->m_Type == g_ServerMng.GetServer(aIndex)->m_Type &&
			g_ServerMng.GetServer(i)->m_ServerGroup == g_ServerMng.GetServer(aIndex)->m_ServerGroup &&
			g_ServerMng.GetServer(i)->m_ServerCode == aRecv->iServerCode )
		{
			DataSend(i, (LPBYTE)&pMsg, sizeof(pMsg));
			break;
		}
	}
}

//////////////////////////////////////////////////////////////////////
// C3:30 PK clear cooldown ([DataServer] PKClearCooldown, CQuery [10])
//////////////////////////////////////////////////////////////////////

// 1400269E0
void CDataServerProtocol::GDReqPkClearCooldownSave(int aIndex, SDHP_PK_CLEAR_COOLDOWN * aRecv)
{
	if ( g_Config.PKClearCooldown == false )
	{
		return;
	}

	this->m_CharMiscDB.ExecQuery("UPDATE IGC_PkClearCooldown SET epoch = %I64d WHERE id = %d", aRecv->lEpoch, aRecv->iIndex);
	this->m_CharMiscDB.Close();
}

// 140026A20: C3:30 after the character info (head 06)
void CDataServerProtocol::GDPkClearCooldownLoad(int aIndex, int iCharacterId, int iUserIndex)
{
	if ( g_Config.PKClearCooldown == false )
	{
		return;
	}

	SDHP_PK_CLEAR_COOLDOWN pMsg;
	memset(&pMsg, 0, sizeof(pMsg));

	PHeadSubSetB((LPBYTE)&pMsg, 0xC3, 0x30, sizeof(pMsg));
	pMsg.iIndex = iUserIndex;

	this->m_CharMiscDB.ExecQuery("SELECT * FROM IGC_PkClearCooldown WHERE id = %d", iCharacterId);

	if ( this->m_CharMiscDB.Fetch() != SQL_NO_DATA )
	{
		pMsg.lEpoch = this->m_CharMiscDB.GetAsInteger64("epoch");
		this->m_CharMiscDB.Close();
	}
	else
	{
		this->m_CharMiscDB.Close();
		this->m_CharMiscDB.ExecQuery("INSERT INTO IGC_PkClearCooldown (id, epoch ) VALUES (%d, 0)", iCharacterId);
		this->m_CharMiscDB.Close();
		pMsg.lEpoch = 0;
	}

	DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

//////////////////////////////////////////////////////////////////////
// C3:40 / 41 limited use commands (CQuery [10])
//////////////////////////////////////////////////////////////////////

// 140026B10
void CDataServerProtocol::GDReqLimitedUseCommandLoad(int aIndex, SDHP_LIMITED_USE_COMMAND * aRecv)
{
	SDHP_LIMITED_USE_COMMAND pMsg;
	memset(&pMsg, 0, sizeof(pMsg));

	PHeadSubSetB((LPBYTE)&pMsg, 0xC3, 0x40, sizeof(pMsg));
	pMsg.iUserIndex = aRecv->iUserIndex;
	pMsg.iCmdId = aRecv->iCmdId;

	if ( aRecv->iType == 0 )
	{
		this->m_CharMiscDB.ExecQuery("SELECT usecount FROM IGC_LimitedUseCommand WHERE memb_guid = %d and cmd_id = %d", aRecv->iMembGuid, aRecv->iCmdId);
	}
	else
	{
		this->m_CharMiscDB.ExecQuery("SELECT usecount FROM IGC_LimitedUseCommand WHERE character_id = %d and cmd_id = %d", aRecv->iCharacterId, aRecv->iCmdId);
	}

	if ( this->m_CharMiscDB.Fetch() != SQL_NO_DATA )
	{
		pMsg.iUseCount = (int)this->m_CharMiscDB.GetAsInteger64("usecount");
		this->m_CharMiscDB.Close();
	}
	else
	{
		this->m_CharMiscDB.Close();
		this->m_CharMiscDB.ExecQuery("INSERT INTO IGC_LimitedUseCommand (memb_guid, character_id, lastuse, cmd_id, usecount ) VALUES (%d, %d, getdate(), %d, 0)",
			aRecv->iMembGuid, aRecv->iCharacterId, aRecv->iCmdId);
		this->m_CharMiscDB.Close();
		pMsg.iUseCount = 0;
	}

	DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// 140026C20 (statement left open as in the dump)
void CDataServerProtocol::GDReqLimitedUseCommandIncrease(int aIndex, SDHP_LIMITED_USE_COMMAND * aRecv)
{
	this->m_CharMiscDB.ExecQuery("UPDATE IGC_LimitedUseCommand SET usecount = usecount+1 WHERE memb_guid = %d and character_id = %d and cmd_id = %d",
		aRecv->iMembGuid, aRecv->iCharacterId, aRecv->iCmdId);
}

//////////////////////////////////////////////////////////////////////
// C3:42 / 43 IGC_ValueLimit ([DataServer] IsLimitSystem, CQuery [34])
//////////////////////////////////////////////////////////////////////

// 140026C50: C3:42 after the character info (head 06)
void CDataServerProtocol::GDValueLimitLoad(int aIndex, int iUserIndex, int iCharacterId)
{
	if ( g_Config.IsLimitSystem == false )
	{
		return;
	}

	SDHP_VALUE_LIMIT pMsg;
	memset(&pMsg, 0, sizeof(pMsg));

	PHeadSubSetB((LPBYTE)&pMsg, 0xC3, 0x42, sizeof(pMsg));
	pMsg.iUserIndex = iUserIndex;
	pMsg.iKind = 1;
	pMsg.iCharacterId = iCharacterId;

	EnterCriticalSection(&this->m_ValueLimitCriti);

	this->m_ValueLimitDB.ExecQuery("SELECT value FROM IGC_ValueLimit WHERE character_id = %d and kind = %d", iCharacterId, pMsg.iKind);

	if ( this->m_ValueLimitDB.Fetch() != SQL_NO_DATA )
	{
		pMsg.iValue = (int)this->m_ValueLimitDB.GetAsInteger64("value");
		this->m_ValueLimitDB.Close();
	}
	else
	{
		this->m_ValueLimitDB.Close();
		this->m_ValueLimitDB.ExecQuery("INSERT INTO IGC_ValueLimit (character_id, kind, value ) VALUES (%d, %d, 0)", iCharacterId, pMsg.iKind);
		this->m_ValueLimitDB.Close();
		pMsg.iValue = 0;
	}

	LeaveCriticalSection(&this->m_ValueLimitCriti);

	DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// 140026D70 (statement left open as in the dump)
void CDataServerProtocol::GDReqValueLimitSave(int aIndex, SDHP_VALUE_LIMIT * aRecv)
{
	if ( g_Config.IsLimitSystem == false )
	{
		return;
	}

	EnterCriticalSection(&this->m_ValueLimitCriti);
	this->m_ValueLimitDB.ExecQuery("UPDATE IGC_ValueLimit SET value = %d WHERE character_id = %d and kind = %d", aRecv->iValue, aRecv->iCharacterId, aRecv->iKind);
	LeaveCriticalSection(&this->m_ValueLimitCriti);
}

// 140026DD0 (timer 1 s): reset of the daily limits (kind 1) when the day of the month changes, C3:43 to the game servers
void CDataServerProtocol::ValueLimitDailyReset()
{
	if ( g_Config.IsLimitSystem == false || this->m_bInit2Criti == false )
	{
		return;
	}

	time_t CurrentTime;
	tm Today;

	time(&CurrentTime);
	localtime_s(&Today, &CurrentTime);

	if ( Today.tm_mday == this->m_iValueLimitLastDay )
	{
		return;
	}

	this->m_iValueLimitLastDay = Today.tm_mday;

	EnterCriticalSection(&this->m_ValueLimitCriti);
	this->m_CharMiscDB.ExecQuery("UPDATE IGC_ValueLimit SET value = 0 WHERE kind = 1");	// CQuery [10] in the dump
	LeaveCriticalSection(&this->m_ValueLimitCriti);

	BYTE btMsg[0x14];
	memset(btMsg, 0, sizeof(btMsg));

	PHeadSubSetB(btMsg, 0xC3, 0x43, 0x14);	// header size 0x14, 4 bytes sent (dump)

	for ( int i = 0; i < MAX_SERVER; i++ )
	{
		if ( g_ServerMng.GetServer(i)->m_Index != -1 && g_ServerMng.GetServer(i)->m_Type == 2 )
		{
			DataSend(i, btMsg, sizeof(PBMSG_HEAD2));
		}
	}
}

//////////////////////////////////////////////////////////////////////
// C3:50..54 Ice Wind castle (CQuery [37])
//////////////////////////////////////////////////////////////////////

// S22 IGC.DataServer_dump.exe sub_140027F30: original owner; checked SQL/frame handling is a local defect correction.
void CDataServerProtocol::GDReqIceWindCastleData(int aIndex)
{
	SDHP_ICE_WIND_CASTLE_DATA pMsg{};
	PHeadSubSetB((LPBYTE)&pMsg, 0xC3, 0x50, sizeof(pMsg));

	if (this->m_IceWindDB.ExecQuery("SELECT * FROM IGC_IceWind_Data") == FALSE)
	{
		this->m_IceWindDB.Close();
		return;
	}

	short sResult = this->m_IceWindDB.Fetch();

	if (sResult == SQL_NO_DATA)
	{
		this->m_IceWindDB.Close();

		if (this->m_IceWindDB.ExecQuery("INSERT INTO IGC_IceWind_Data (CastleState, OwnerGuildNumber, Occupied, LastSiegeDate) VALUES (0,0,0, GETDATE())") == FALSE)
		{
			this->m_IceWindDB.Close();
			return;
		}

		g_Log.AddC(LOG_MAIN, DS2_COLOR_ICEWIND, "[IceWindCastle] Ice Wind Castle Data Initialization. ");
	}
	else if (sResult == SQL_SUCCESS || sResult == SQL_SUCCESS_WITH_INFO)
	{
		pMsg.iCastleState = this->m_IceWindDB.GetAsInteger("CastleState");
		pMsg.iOwnerGuildNumber = this->m_IceWindDB.GetAsInteger("OwnerGuildNumber");
		pMsg.iOccupied = this->m_IceWindDB.GetAsInteger("Occupied");
	}
	else
	{
		this->m_IceWindDB.Close();
		g_Log.AddC(LOG_MAIN, DS2_COLOR_RED, "[IceWindCastle] Castle data fetch failed. Result: %d", sResult);
		return;
	}

	this->m_IceWindDB.Close();
	DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
	g_Log.AddC(LOG_MAIN, DS2_COLOR_ICEWIND, "[IceWindCastle] Ice Wind Castle Data Sent. Owner Guild Id: %d", pMsg.iOwnerGuildNumber);
}

// S22 IGC.DataServer_dump.exe sub_140027E20: original owner; checked SQL/frame handling is a local defect correction.
void CDataServerProtocol::GDReqIceWindGuildList(int aIndex)
{
	std::vector<BYTE> btBuffer(sizeof(SDHP_ANS_ICE_WIND_GUILD_LIST), 0);
	WORD wCount = 0;

	if (this->m_IceWindDB.ExecQuery("SELECT guildnumber FROM IGC_IceWind_RegGuildList") == FALSE)
	{
		this->m_IceWindDB.Close();
		return;
	}

	while (true)
	{
		short sResult = this->m_IceWindDB.Fetch();

		if (sResult == SQL_NO_DATA)
		{
			break;
		}

		if (sResult != SQL_SUCCESS && sResult != SQL_SUCCESS_WITH_INFO)
		{
			this->m_IceWindDB.Close();
			g_Log.AddC(LOG_MAIN, DS2_COLOR_RED, "[IceWindCastle] Guild list fetch failed. Result: %d", sResult);
			return;
		}

		if (wCount >= MAX_ICE_WIND_REG_GUILD)
		{
			this->m_IceWindDB.Close();
			g_Log.AddC(LOG_MAIN, DS2_COLOR_RED, "[IceWindCastle] Guild list exceeds the C2 packet capacity: %d", MAX_ICE_WIND_REG_GUILD);
			return;
		}

		int iGuildNumber = this->m_IceWindDB.GetAsInteger("guildnumber");
		size_t iOffset = btBuffer.size();
		btBuffer.resize(iOffset + sizeof(iGuildNumber));
		memcpy(&btBuffer[iOffset], &iGuildNumber, sizeof(iGuildNumber));
		wCount++;
	}

	this->m_IceWindDB.Close();

	SDHP_ANS_ICE_WIND_GUILD_LIST* lpMsg = (SDHP_ANS_ICE_WIND_GUILD_LIST*)&btBuffer[0];
	lpMsg->wCount = wCount;
	PHeadSubSetW((LPBYTE)lpMsg, 0xC3, 0x51, (int)btBuffer.size());

	DataSend(aIndex, &btBuffer[0], (DWORD)btBuffer.size());
	g_Log.AddC(LOG_MAIN, DS2_COLOR_ICEWIND, "[IceWindCastle] Send Guild List. Count: %d ", wCount);
}

// S22 IGC.DataServer_dump.exe sub_140027D70: original owner; checked SQL/frame handling is a local defect correction.
void CDataServerProtocol::GDReqIceWindGuildRegister(int aIndex, SDHP_REQ_ICE_WIND_GUILD_REGISTER* lpMsg)
{
	if (lpMsg == NULL || lpMsg->h.c != 0xC1 || lpMsg->h.headcode != 0xC3 || lpMsg->h.subcode != 0x52 || lpMsg->h.size < sizeof(SDHP_REQ_ICE_WIND_GUILD_REGISTER))
	{
		return;
	}

	if (this->m_IceWindDB.ExecQuery("SELECT guildnumber FROM IGC_IceWind_RegGuildList WHERE guildnumber = %d", lpMsg->iGuildNumber) == FALSE)
	{
		this->m_IceWindDB.Close();
		return;
	}

	short sResult = this->m_IceWindDB.Fetch();
	this->m_IceWindDB.Close();

	if (sResult == SQL_NO_DATA)
	{
		if (this->m_IceWindDB.ExecQuery("INSERT INTO IGC_IceWind_RegGuildList (guildnumber, status) VALUES (%d, 1)", lpMsg->iGuildNumber) == FALSE)
		{
			this->m_IceWindDB.Close();
			return;
		}

		this->m_IceWindDB.Close();
		g_Log.AddC(LOG_MAIN, DS2_COLOR_ICEWIND, "[IceWindCastle] New registration - Guild: %d ", lpMsg->iGuildNumber);
	}
	else if (sResult == SQL_SUCCESS || sResult == SQL_SUCCESS_WITH_INFO)
	{
		g_Log.AddC(LOG_MAIN, DS2_COLOR_ICEWIND, "[IceWindCastle] Guild already registered %d ", lpMsg->iGuildNumber);
	}
	else
	{
		g_Log.AddC(LOG_MAIN, DS2_COLOR_RED, "[IceWindCastle] Guild registration fetch failed. Result: %d", sResult);
	}
}

// S22 IGC.DataServer_dump.exe sub_140028080: saved state is broadcast by the existing DS2SendToSameGroup owner.
// Local SQL/frame correction suppresses invalid/failed saves; the shared helper now owns source/recipient leases.
void CDataServerProtocol::GDReqIceWindCastleDataSave(int aIndex, SDHP_ICE_WIND_CASTLE_DATA* lpMsg)
{
	if (lpMsg == NULL || lpMsg->h.c != 0xC1 || lpMsg->h.headcode != 0xC3 || lpMsg->h.subcode != 0x53 || lpMsg->h.size < sizeof(SDHP_ICE_WIND_CASTLE_DATA))
	{
		return;
	}

	if (this->m_IceWindDB.ExecQuery("UPDATE IGC_IceWind_Data SET CastleState = %d, OwnerGuildNumber =%d, Occupied =%d, LastSiegeDate=GETDATE() ", lpMsg->iCastleState, lpMsg->iOwnerGuildNumber, lpMsg->iOccupied) == FALSE)
	{
		this->m_IceWindDB.Close();
		return;
	}

	this->m_IceWindDB.Close();

	SDHP_ICE_WIND_CASTLE_DATA pMsg{};
	PHeadSubSetB((LPBYTE)&pMsg, 0xC3, 0x50, sizeof(pMsg));
	pMsg.iCastleState = lpMsg->iCastleState;
	pMsg.iOwnerGuildNumber = lpMsg->iOwnerGuildNumber;
	pMsg.iOccupied = lpMsg->iOccupied;

	DS2SendToSameGroup(aIndex, (LPBYTE)&pMsg, sizeof(pMsg), true);
}

// S22 IGC.DataServer_dump.exe sub_140028060: original owner; checked SQL/frame handling is a local defect correction.
void CDataServerProtocol::GDReqIceWindGuildListReset(int aIndex)
{
	if (this->m_IceWindDB.ExecQuery("DELETE FROM IGC_IceWind_RegGuildList") == FALSE)
	{
		this->m_IceWindDB.Close();
		return;
	}

	this->m_IceWindDB.Close();
}

//////////////////////////////////////////////////////////////////////
// C3:60 / 61 divorce
//////////////////////////////////////////////////////////////////////

// 140028170 (CQuery [38], statement left open as in the dump)
void CDataServerProtocol::GDReqDivorce(int aIndex, SDHP_CHARACTER_NAME_DS * aRecv)
{
	this->m_MarryDB.ExecQuery("UPDATE Character SET Married = 0, MarryName = NULL WHERE Name = '%s'", SQL_ESCAPE(aRecv->szName));
}

// 140028190: C3:62 to the servers of the map server group (sender included)
void CDataServerProtocol::GDReqDivorceNotify(int aIndex, SDHP_CHARACTER_NAME_DS * aRecv)
{
	SDHP_CHARACTER_NAME_DS pMsg;
	memset(&pMsg, 0, sizeof(pMsg));

	PHeadSubSetB((LPBYTE)&pMsg, 0xC3, 0x62, sizeof(pMsg));
	strncpy(pMsg.szName, aRecv->szName, MAX_ACCOUNT_LEN);

	DS2SendToSameGroup(aIndex, (LPBYTE)&pMsg, sizeof(pMsg), false);
}

//////////////////////////////////////////////////////////////////////
// C3:70..73 HuntPoint (CQuery [10])
//////////////////////////////////////////////////////////////////////

// S22 IGC.DataServer_dump.exe sub_140028260: existing HuntPoint owner.
// Local corrections: bounded names, checked query results and atomic storage; wire IDs unchanged.
void CDataServerProtocol::GDReqHuntPointLoad(int aIndex, SDHP_REQ_HUNT_POINT_LOAD* lpMsg)
{
	if (lpMsg == NULL || memchr(lpMsg->szName, 0, sizeof(lpMsg->szName)) == NULL || DS2CheckNameLength(lpMsg->szName) == false)
	{
		return;
	}

	SDHP_ANS_HUNT_POINT_LOAD pMsg{};
	char szName[MAX_ACCOUNT_LEN + 1]{};

	PHeadSubSetW((LPBYTE)&pMsg, 0xC3, 0x70, sizeof(pMsg));
	DS2CopyName(szName, lpMsg->szName);
	pMsg.iUserIndex = lpMsg->iUserIndex;
	memcpy(pMsg.szName, szName, sizeof(pMsg.szName));

	if (this->m_CharMiscDB.ExecQuery("SELECT [Name], [HuntPoint], [Monsters], [Buffs], [Inactive], [Quest], [WeekMonsters] FROM [IGC_HuntPoint] WHERE Name = '%s'", SQL_ESCAPE(szName)) == FALSE)
	{
		this->m_CharMiscDB.Close();
		return;
	}

	short sResult = this->m_CharMiscDB.Fetch();

	if (sResult == SQL_SUCCESS || sResult == SQL_SUCCESS_WITH_INFO)
	{
		pMsg.iInactive = this->m_CharMiscDB.GetAsInteger("Inactive");
		this->m_CharMiscDB.GetAsString("Buffs", pMsg.szBuffs, sizeof(pMsg.szBuffs));
		this->m_CharMiscDB.GetAsString("Quest", pMsg.szQuest, sizeof(pMsg.szQuest));
		pMsg.szBuffs[sizeof(pMsg.szBuffs) - 1] = 0;
		pMsg.szQuest[sizeof(pMsg.szQuest) - 1] = 0;
		pMsg.iMonsters = this->m_CharMiscDB.GetAsInteger("Monsters");
		pMsg.iWeekMonsters = this->m_CharMiscDB.GetAsInteger("WeekMonsters");
		pMsg.iHuntPoint = this->m_CharMiscDB.GetAsInteger("HuntPoint");
		this->m_CharMiscDB.Close();

		char szQuery[256];

		sprintf_s(szQuery, "SELECT QuestState FROM IGC_HuntPoint WHERE Name='%s'", SQL_ESCAPE(szName));

		if (this->m_CharMiscDB.GetAsBinary(szQuery, pMsg.btQuestState, sizeof(pMsg.btQuestState)) < 0)
		{
			return;
		}
	}
	else if (sResult == SQL_NO_DATA)
	{
		this->m_CharMiscDB.Close();

		if (this->m_CharMiscDB.ExecQuery("INSERT INTO IGC_HuntPoint (Name,HuntPoint,Monsters,Buffs,Inactive,Quest,WeekMonsters) VALUES ('%s',0,0,'',0,'',0)", SQL_ESCAPE(szName)) == FALSE)
		{
			this->m_CharMiscDB.Close();
			return;
		}
	}
	else
	{
		this->m_CharMiscDB.Close();
		g_Log.AddC(LOG_MAIN, DS2_COLOR_RED, "[HuntPoint] Load fetch failed: %.10s, result %d", szName, sResult);
		return;
	}

	this->m_CharMiscDB.Close();
	DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// 140071B70: the text columns must be terminated inside their 300 bytes and contain only "|0123456789=.-"
static bool DS2CheckHuntPointText(const char * szText)
{
	if ( memchr(szText, 0, HUNT_POINT_TEXT_SIZE) == NULL )
	{
		return false;
	}

	return strspn(szText, "|0123456789=.-") == strlen(szText);
}

// S22 IGC.DataServer_dump.exe sub_1400284E0: existing HuntPoint owner.
// Local corrections: bounded names, checked query results and atomic storage; wire IDs unchanged.
void CDataServerProtocol::GDReqHuntPointSave(int aIndex, SDHP_REQ_HUNT_POINT_SAVE* lpMsg)
{
	if (lpMsg == NULL)
	{
		return;
	}

	if (memchr(lpMsg->szName, 0, sizeof(lpMsg->szName)) != NULL && DS2CheckNameLength(lpMsg->szName) == true && DS2CheckHuntPointText(lpMsg->szBuffs) == true && DS2CheckHuntPointText(lpMsg->szQuest) == true)
	{
		char szQuery[1024];

		sprintf_s(szQuery, "UPDATE IGC_HuntPoint SET HuntPoint=%d,Monsters=%d,Buffs='%s',Inactive=%d,Quest='%s',WeekMonsters=%d,QuestState=? WHERE Name='%s'",
				  lpMsg->iHuntPoint, lpMsg->iMonsters, SQL_ESCAPE(lpMsg->szBuffs), lpMsg->iInactive, SQL_ESCAPE(lpMsg->szQuest), lpMsg->iWeekMonsters, SQL_ESCAPE(lpMsg->szName));
		this->m_CharMiscDB.SetAsBinary(szQuery, lpMsg->btQuestState, sizeof(lpMsg->btQuestState));
		return;
	}

	char szBuffsHex[65];
	char szQuestHex[65];

	memset(szBuffsHex, 0, sizeof(szBuffsHex));
	memset(szQuestHex, 0, sizeof(szQuestHex));

	for (int i = 0; i < 32; i++)
	{
		sprintf(&szBuffsHex[i * 2], "%02X", (BYTE)lpMsg->szBuffs[i]);
		sprintf(&szQuestHex[i * 2], "%02X", (BYTE)lpMsg->szQuest[i]);
	}

	g_Log.AddC(LOG_MAIN, DS2_COLOR_RED, "[HuntPoint] Damaged save dropped (%.10s) WeekMonsters %d Buffs %s Quest %s", lpMsg->szName, lpMsg->iWeekMonsters, szBuffsHex, szQuestHex);
}

// S22 IGC.DataServer_dump.exe sub_1400286E0: existing HuntPoint owner.
// Local corrections: bounded names, checked query results and atomic storage; wire IDs unchanged.
void CDataServerProtocol::GDReqHuntPointWeekReset(int aIndex, SDHP_REQ_HUNT_POINT_WEEK_RESET* lpMsg)
{
	if (lpMsg == NULL)
	{
		return;
	}

	this->m_CharMiscDB.ExecQuery("UPDATE IGC_HuntPoint SET HuntPoint=HuntPoint-CASE WHEN WeekMonsters<%d THEN FLOOR(CAST(HuntPoint AS decimal(20,0))*%d/100.0) ELSE 0 END,Inactive=Inactive+CASE WHEN WeekMonsters<%d THEN FLOOR(CAST(HuntPoint AS decimal(20,0))*%d/100.0) ELSE 0 END,WeekMonsters=0",
								 lpMsg->iMinWeekMonsters, lpMsg->iPercent, lpMsg->iMinWeekMonsters, lpMsg->iPercent);
	this->m_CharMiscDB.Close();
}

// 140028720
void CDataServerProtocol::GDReqHuntPointMonstersReset(int aIndex)
{
	this->m_CharMiscDB.ExecQuery("UPDATE IGC_HuntPoint SET Monsters = 0");
}

//////////////////////////////////////////////////////////////////////
// C3:80 / 81 custom quest (CQuery [36])
//////////////////////////////////////////////////////////////////////

// 140027000
void CDataServerProtocol::GDReqCustomQuestSave(int aIndex, SDHP_CUSTOM_QUEST_INFO * aRecv)
{
	this->m_CustomQuestDB.ExecQuery("UPDATE IGC_CustomQuestData SET Questid=%d, State=%d, Count=%d, SavePoints=%d where CharacterID=%d",
		aRecv->iQuestId, aRecv->iState, aRecv->iCount, aRecv->iSavePoints, aRecv->iCharacterId);

	this->m_CustomQuestDB.Close();

	g_Log.AddC(LOG_MAIN, DS2_COLOR_YELLOW, "[QUESTSYSTEM] Save Info %d, %d, %d, %d, Pts: %d - TRUE",
		aRecv->iCharacterId, aRecv->iQuestId, aRecv->iState, aRecv->iCount, aRecv->iSavePoints);
}

// 140026EC0: answer C3:80
void CDataServerProtocol::GDReqCustomQuestLoad(int aIndex, SDHP_REQ_CHARACTER_INFO_DS * aRecv)
{
	SDHP_CUSTOM_QUEST_INFO pMsg;
	memset(&pMsg, 0, sizeof(pMsg));

	PHeadSubSetB((LPBYTE)&pMsg, 0xC3, 0x80, sizeof(pMsg));
	pMsg.iUserIndex = aRecv->iUserIndex;
	pMsg.iCharacterId = aRecv->iCharacterId;

	EnterCriticalSection(&this->m_ValueLimitCriti);

	this->m_CustomQuestDB.ExecQuery("SELECT CharacterID, Questid, Count, State, SavePoints FROM IGC_CustomQuestData WHERE CharacterID = %d", aRecv->iCharacterId);

	if ( this->m_CustomQuestDB.Fetch() != SQL_NO_DATA )
	{
		pMsg.iQuestId = this->m_CustomQuestDB.GetAsInteger("Questid");
		pMsg.iState = this->m_CustomQuestDB.GetAsInteger("State");
		pMsg.iCount = this->m_CustomQuestDB.GetAsInteger("Count");
		this->m_CustomQuestDB.Close();
	}
	else
	{
		this->m_CustomQuestDB.Close();
		this->m_CustomQuestDB.ExecQuery("INSERT INTO IGC_CustomQuestData (CharacterID, Questid, Count, State, SavePoints ) VALUES (%d, 0, 0, 0, 0)", aRecv->iCharacterId);
		this->m_CustomQuestDB.Close();

		pMsg.iQuestId = 0;
		pMsg.iState = 0;
		pMsg.iCount = 0;
		pMsg.iSavePoints = 0;
	}

	LeaveCriticalSection(&this->m_ValueLimitCriti);

	DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

//////////////////////////////////////////////////////////////////////
// C3:90..92 reset info (CQuery [48])
//////////////////////////////////////////////////////////////////////

// 140028740
void CDataServerProtocol::GDReqResetInfoLoad(int aIndex, SDHP_REQ_CHARACTER_INFO_DS * aRecv)
{
	SDHP_ANS_RESET_INFO pMsg;

	PHeadSubSetB((LPBYTE)&pMsg, 0xC3, 0x90, sizeof(pMsg));

	this->m_ResetInfoDB.ExecQuery("EXEC IGC_ResetInfoLoad %d", aRecv->iCharacterId);

	if ( this->m_ResetInfoDB.Fetch() == SQL_NO_DATA )
	{
		pMsg.iResetsToday = 0;
	}
	else
	{
		pMsg.iResetsToday = this->m_ResetInfoDB.GetAsInteger("resets_today");
	}

	this->m_ResetInfoDB.Close();

	pMsg.iCharacterId = aRecv->iCharacterId;
	pMsg.iUserIndex = aRecv->iUserIndex;

	DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// 140028810 (statement left open as in the dump)
void CDataServerProtocol::GDReqResetInfoSave(int aIndex, SDHP_REQ_RESET_INFO_SAVE * aRecv)
{
	this->m_ResetInfoDB.ExecQuery("EXEC IGC_ResetInfoSave %d, %d", aRecv->iCharacterId, aRecv->iValue);
}

// 140028830 (statement left open as in the dump)
void CDataServerProtocol::GDReqResetInfoReset(int aIndex, SDHP_REQ_RESET_INFO_SAVE * aRecv)
{
	this->m_ResetInfoDB.ExecQuery("EXEC IGC_ResetInfoReset %d", aRecv->iCharacterId);
}

//////////////////////////////////////////////////////////////////////
// C3:A0 / A1 restricted items (CQuery [49])
//////////////////////////////////////////////////////////////////////

// 140028850
void CDataServerProtocol::GDReqRestrictedItemList(int aIndex, SDHP_REQ_RESTRICTED_ITEM_LIST * aRecv)
{
	BYTE btBuffer[0x2000];
	char szAccountID[MAX_ACCOUNT_LEN + 1];

	memset(btBuffer, 0, sizeof(btBuffer));
	DS2CopyName(szAccountID, aRecv->szAccountID);

	int iSize = sizeof(SDHP_ANS_RESTRICTED_ITEM_LIST);
	int iCount = 0;

	this->m_RestrictedItemDB.ExecQuery("SELECT ItemCode, ItemSerial FROM IGC_RestrictedItemInfo WHERE AccountID = '%s'", SQL_ESCAPE(szAccountID));

	short sResult = this->m_RestrictedItemDB.Fetch();

	while ( sResult != SQL_NO_DATA && sResult != SQL_ERROR )
	{
		RESTRICTED_ITEM_DS Item;
		memset(&Item, 0, sizeof(Item));

		Item.iItemCode = this->m_RestrictedItemDB.GetAsInteger("ItemCode");
		Item.ItemSerial = this->m_RestrictedItemDB.GetAsInteger64("ItemSerial");

		memcpy(&btBuffer[iSize], &Item, sizeof(Item));
		iSize += sizeof(Item);
		iCount++;

		if ( iCount >= MAX_RESTRICTED_ITEM_DS )
		{
			break;
		}

		sResult = this->m_RestrictedItemDB.Fetch();
	}

	this->m_RestrictedItemDB.Close();

	SDHP_ANS_RESTRICTED_ITEM_LIST * lpMsg = (SDHP_ANS_RESTRICTED_ITEM_LIST *)btBuffer;
	PHeadSubSetW((LPBYTE)lpMsg, 0xC3, 0xA0, iSize);
	memcpy(lpMsg->szAccountID, szAccountID, sizeof(lpMsg->szAccountID));
	lpMsg->iUserIndex = aRecv->iUserIndex;
	lpMsg->iValue = aRecv->iValue;
	lpMsg->iCount = iCount;

	DataSend(aIndex, btBuffer, iSize);
}

// 140028A00 (insert left open as in the dump)
void CDataServerProtocol::GDReqRestrictedItemAdd(int aIndex, SDHP_REQ_RESTRICTED_ITEM_ADD * aRecv)
{
	this->m_RestrictedItemDB.ExecQuery("SELECT ItemCode FROM IGC_RestrictedItemInfo WHERE ItemCode = %d AND ItemSerial = %I64d", aRecv->iItemCode, aRecv->ItemSerial);

	if ( this->m_RestrictedItemDB.Fetch() != SQL_NO_DATA )
	{
		this->m_RestrictedItemDB.Close();
		return;
	}

	this->m_RestrictedItemDB.Close();

	// the dump formats +0x1C and +4 straight as '%s': the GameServer (dump 1403CFF10) copies 0x60 bytes of the name and does
	// not clear the packet, so a name that fills the 0x60 bytes would run into the padding and past the packet; terminated copies
	char szItemName[sizeof(aRecv->szItemName) + 1];
	char szAccountID[MAX_ACCOUNT_LEN + 1];

	memcpy(szItemName, aRecv->szItemName, sizeof(aRecv->szItemName));
	szItemName[sizeof(aRecv->szItemName)] = 0;
	memcpy(szAccountID, aRecv->szAccountID, MAX_ACCOUNT_LEN);
	szAccountID[MAX_ACCOUNT_LEN] = 0;

	this->m_RestrictedItemDB.ExecQuery("INSERT INTO IGC_RestrictedItemInfo (ItemSerial, ItemCode, ItemName, AccountID) VALUES (%I64d, %d, '%s', '%s')",
		aRecv->ItemSerial, aRecv->iItemCode, SQL_ESCAPE(szItemName), SQL_ESCAPE(szAccountID));
}

//////////////////////////////////////////////////////////////////////
// C3:B0 / B1 auto stat (CQuery [10])
//////////////////////////////////////////////////////////////////////

// 14002CB10
void CDataServerProtocol::GDReqAutoStatLoad(int aIndex, SDHP_REQ_CHARACTER_INFO_DS * aRecv)
{
	SDHP_ANS_AUTO_STAT pMsg;
	memset(&pMsg, 0, sizeof(pMsg));

	PHeadSubSetB((LPBYTE)&pMsg, 0xC3, 0xB0, sizeof(pMsg));
	pMsg.iUserIndex = aRecv->iUserIndex;

	this->m_CharMiscDB.ExecQuery("EXEC IGC_LoadAutoStat %d", aRecv->iCharacterId);

	if ( this->m_CharMiscDB.Fetch() == SQL_NO_DATA )
	{
		pMsg.iFound = 0;
	}
	else
	{
		pMsg.iFound = 1;
		pMsg.btEnabled = this->m_CharMiscDB.GetAsInteger("enabled");
		pMsg.btPercentage = this->m_CharMiscDB.GetAsInteger("percentage");
		pMsg.btStopAtTarget = this->m_CharMiscDB.GetAsInteger("stop_at_target");
		pMsg.wFreePointsMin = this->m_CharMiscDB.GetAsInteger("free_points_min");
		pMsg.iStatValue[0] = this->m_CharMiscDB.GetAsInteger("strength_val");
		pMsg.iStatValue[1] = this->m_CharMiscDB.GetAsInteger("dexterity_val");
		pMsg.iStatValue[2] = this->m_CharMiscDB.GetAsInteger("vitality_val");
		pMsg.iStatValue[3] = this->m_CharMiscDB.GetAsInteger("energy_val");
		pMsg.iStatValue[4] = this->m_CharMiscDB.GetAsInteger("command_val");
		pMsg.iStatTarget[0] = this->m_CharMiscDB.GetAsInteger("strength_target");
		pMsg.iStatTarget[1] = this->m_CharMiscDB.GetAsInteger("dexterity_target");
		pMsg.iStatTarget[2] = this->m_CharMiscDB.GetAsInteger("vitality_target");
		pMsg.iStatTarget[3] = this->m_CharMiscDB.GetAsInteger("energy_target");
		pMsg.iStatTarget[4] = this->m_CharMiscDB.GetAsInteger("command_target");
	}

	this->m_CharMiscDB.Close();

	DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// 14002CD00 (statement left open as in the dump)
void CDataServerProtocol::GDReqAutoStatSave(int aIndex, SDHP_REQ_AUTO_STAT_SAVE * aRecv)
{
	this->m_CharMiscDB.ExecQuery("EXEC IGC_SaveAutoStat %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d",
		aRecv->iCharacterId, aRecv->btEnabled, aRecv->btPercentage, aRecv->btStopAtTarget, aRecv->wFreePointsMin,
		aRecv->iStatValue[0], aRecv->iStatValue[1], aRecv->iStatValue[2], aRecv->iStatValue[3], aRecv->iStatValue[4],
		aRecv->iStatTarget[0], aRecv->iStatTarget[1], aRecv->iStatTarget[2], aRecv->iStatTarget[3], aRecv->iStatTarget[4]);
}

//////////////////////////////////////////////////////////////////////
// C3:90 / C3:91 (C2) stats system (CQuery [43] load, [42] save)
//////////////////////////////////////////////////////////////////////

// 14002B230: C2 C3:90 after the character info (head 06)
void CDataServerProtocol::GDStatsSystemLoad(int aIndex, char * szName, int iUserIndex)
{
	BYTE btBuffer[0x1000];
	memset(btBuffer, 0, sizeof(btBuffer));

	SDHP_STATS_SYSTEM * lpMsg = (SDHP_STATS_SYSTEM *)btBuffer;
	int iSize = sizeof(SDHP_STATS_SYSTEM);

	this->m_StatsSystemLoadDB.ExecQuery("EXEC IGC_StatsSystemLoad '%s'", SQL_ESCAPE(szName));

	short sResult = this->m_StatsSystemLoadDB.Fetch();

	// the dump has no limit of rows (stack buffer of 0x1000 bytes)
	while ( sResult != SQL_NO_DATA && sResult != SQL_ERROR && iSize + (int)sizeof(STATS_SYSTEM_ENTRY_DS) <= (int)sizeof(btBuffer) )
	{
		STATS_SYSTEM_ENTRY_DS Entry;
		memset(&Entry, 0, sizeof(Entry));

		Entry.iId = this->m_StatsSystemLoadDB.GetAsInteger("Id");
		Entry.iSection = this->m_StatsSystemLoadDB.GetAsInteger("Section");
		Entry.btAwarded = (this->m_StatsSystemLoadDB.GetAsInteger("Awarded") != 0) ? TRUE : FALSE;
		Entry.iCount = this->m_StatsSystemLoadDB.GetAsInteger("Count");
		Entry.iGoal = 0;

		// 14002B323: the dump does inc [rsp + Id*4 + 0x48] with the column as is (no range check): an Id out of 0..7 wrote
		// past iIdCount into the stack of the function (user index, cookie). The port leaves out the rows with another Id:
		// the GameServer (14049E720) reads the sum of iIdCount entries in order, so an uncounted entry would shift the rest
		if ( Entry.iId < 0 || Entry.iId >= STATS_SYSTEM_SECTION_COUNT )
		{
			sResult = this->m_StatsSystemLoadDB.Fetch();
			continue;
		}

		lpMsg->iIdCount[Entry.iId]++;

		memcpy(&btBuffer[iSize], &Entry, sizeof(Entry));
		iSize += sizeof(Entry);

		sResult = this->m_StatsSystemLoadDB.Fetch();
	}

	this->m_StatsSystemLoadDB.Close();

	PHeadSubSetW((LPBYTE)lpMsg, 0xC3, 0x90, iSize);
	lpMsg->iUserIndex = iUserIndex;

	DataSend(aIndex, btBuffer, iSize);
}

// 14002B3E0 (inserts / updates left open as in the dump)
void CDataServerProtocol::GDReqStatsSystemSave(int aIndex, SDHP_STATS_SYSTEM * aRecv)
{
	int iCount = 0;

	for ( int i = 0; i < STATS_SYSTEM_SECTION_COUNT; i++ )
	{
		iCount += aRecv->iIdCount[i];
	}

	STATS_SYSTEM_ENTRY_DS * lpEntry = (STATS_SYSTEM_ENTRY_DS *)((LPBYTE)aRecv + sizeof(SDHP_STATS_SYSTEM));

	for ( int i = 0; i < iCount; i++ )
	{
		this->m_StatsSystemDB.ExecQuery("SELECT Count(*) as Result FROM IGC_StatsSystem WHERE Name ='%s' AND Id = %d AND Section = %d", SQL_ESCAPE(aRecv->szName), lpEntry[i].iId, lpEntry[i].iSection);

		short sResult = this->m_StatsSystemDB.Fetch();

		if ( sResult == SQL_ERROR || sResult == SQL_NO_DATA )
		{
			this->m_StatsSystemDB.Close();
			break;
		}

		if ( this->m_StatsSystemDB.GetAsInteger("Result") == 0 )
		{
			char szQuery[512];

			this->m_StatsSystemDB.Close();

			sprintf(szQuery, "INSERT INTO IGC_StatsSystem (Name, Id, Count, Awarded,Section) VALUES ('%s', %d, %d, %d, %d)", SQL_ESCAPE(aRecv->szName), lpEntry[i].iId,
				lpEntry[i].iCount, lpEntry[i].btAwarded, lpEntry[i].iSection);

			this->m_StatsSystemDB.ExecQuery("%s", szQuery);
		}
		else
		{
			this->m_StatsSystemDB.Close();
			this->m_StatsSystemDB.ExecQuery("UPDATE IGC_StatsSystem SET Id = %d, Count = %d, Awarded = %d, Section = %d WHERE Name = '%s' And Id = %d And Section = %d",
				lpEntry[i].iId, lpEntry[i].iCount, lpEntry[i].btAwarded, lpEntry[i].iSection, SQL_ESCAPE(aRecv->szName), lpEntry[i].iId, lpEntry[i].iSection);
		}
	}
}

//////////////////////////////////////////////////////////////////////
// FD LuaQuery (CQuery [56])
//////////////////////////////////////////////////////////////////////

// 14002CD90: runs the statement of the GS and returns the rows in C2:FD:00 packets of at most 0xFFE7 bytes of cells
void CDataServerProtocol::GDReqLuaQuery(int aIndex, SDHP_REQ_LUA_QUERY * aRecv)
{
	SDHP_ANS_LUA_QUERY pHead;
	memset(&pHead, 0, sizeof(pHead));

	pHead.dwParam1 = aRecv->dwParam1;
	pHead.dwParam2 = aRecv->dwParam2;

	if ( this->m_LuaQueryDB.ExecQuery("%s", aRecv->szQuery) == FALSE )
	{
		PHeadSubSetW((LPBYTE)&pHead, 0xFD, 0x00, sizeof(pHead));
		pHead.btResult = 0;
		pHead.btLast = 1;
		DataSend(aIndex, (LPBYTE)&pHead, sizeof(pHead));
		return;
	}

	int iColCount = this->m_LuaQueryDB.GetColCount();

	if ( iColCount <= 0 )
	{
		PHeadSubSetW((LPBYTE)&pHead, 0xFD, 0x00, sizeof(pHead));
		pHead.btResult = 1;
		pHead.btLast = 1;
		this->m_LuaQueryDB.Close();
		DataSend(aIndex, (LPBYTE)&pHead, sizeof(pHead));
		return;
	}

	if ( iColCount > LUA_QUERY_MAX_COLUMNS )
	{
		g_Log.AddC(LOG_MAIN, DS2_COLOR_RED, "[LuaQuery] Result ColCount > MAX_COLUMNS (%d / %d)", iColCount, LUA_QUERY_MAX_COLUMNS);
		this->m_LuaQueryDB.Close();

		PHeadSubSetW((LPBYTE)&pHead, 0xFD, 0x00, sizeof(pHead));
		pHead.btResult = 0;
		pHead.btLast = 1;
		DataSend(aIndex, (LPBYTE)&pHead, sizeof(pHead));
		return;
	}

	int iRowSize = iColCount * sizeof(LUA_QUERY_CELL);
	int iRowsPerPacket = LUA_QUERY_MAX_DATA / iRowSize;

	if ( iRowsPerPacket > LUA_QUERY_MAX_ROWS )
	{
		iRowsPerPacket = LUA_QUERY_MAX_ROWS;
	}
	else if ( iRowsPerPacket < 1 )
	{
		iRowsPerPacket = 1;
	}

	std::vector<BYTE> vRows(LUA_QUERY_MAX_ROWS * LUA_QUERY_MAX_COLUMNS * sizeof(LUA_QUERY_CELL), 0);	// 32 rows of 100 cells (0x4A380)
	std::vector<BYTE> vPacket(0x10000, 0);

	int iRows = 0;
	int iPacketIndex = 0;

	while ( this->m_LuaQueryDB.Fetch() != SQL_NO_DATA )
	{
		LUA_QUERY_CELL * lpRow = (LUA_QUERY_CELL *)&vRows[iRows * LUA_QUERY_MAX_COLUMNS * sizeof(LUA_QUERY_CELL)];

		for ( int i = 0; i < iColCount; i++ )
		{
			char szValue[64];

			this->m_LuaQueryDB.GetAsString(i, szValue, sizeof(szValue));

			strncpy(lpRow[i].szColName, this->m_LuaQueryDB.GetColName(i), sizeof(lpRow[i].szColName) - 1);
			lpRow[i].szColName[sizeof(lpRow[i].szColName) - 1] = 0;
			lpRow[i].btValueType = CQuery::GetValueType(szValue);
			strncpy(lpRow[i].szValue, szValue, sizeof(lpRow[i].szValue) - 1);
			lpRow[i].szValue[sizeof(lpRow[i].szValue) - 1] = 0;
		}

		iRows++;

		if ( iRows < iRowsPerPacket )
		{
			continue;
		}

		memset(&vPacket[0], 0, 0xFFFF);

		int iSize = sizeof(SDHP_ANS_LUA_QUERY);

		for ( int r = 0; r < iRows; r++ )
		{
			memcpy(&vPacket[iSize], &vRows[r * LUA_QUERY_MAX_COLUMNS * sizeof(LUA_QUERY_CELL)], iRowSize);
			iSize += iRowSize;
		}

		PHeadSubSetW((LPBYTE)&pHead, 0xFD, 0x00, iSize);
		pHead.btResult = 1;
		pHead.btLast = 0;
		pHead.btRowCount = iRows;
		pHead.btColCount = iColCount;
		pHead.btPacketIndex = iPacketIndex;
		memcpy(&vPacket[0], &pHead, sizeof(pHead));

		DataSend(aIndex, &vPacket[0], iSize);

		iPacketIndex++;
		memset(&vRows[0], 0, vRows.size());
		iRows = 0;
	}

	if ( iRows > 0 )
	{
		memset(&vPacket[0], 0, 0xFFFF);

		int iSize = sizeof(SDHP_ANS_LUA_QUERY);

		for ( int r = 0; r < iRows; r++ )
		{
			memcpy(&vPacket[iSize], &vRows[r * LUA_QUERY_MAX_COLUMNS * sizeof(LUA_QUERY_CELL)], iRowSize);
			iSize += iRowSize;
		}

		PHeadSubSetW((LPBYTE)&pHead, 0xFD, 0x00, iSize);
		pHead.btResult = 1;
		pHead.btLast = 1;
		pHead.btRowCount = iRows;
		pHead.btColCount = iColCount;
		pHead.btPacketIndex = iPacketIndex;
		memcpy(&vPacket[0], &pHead, sizeof(pHead));

		DataSend(aIndex, &vPacket[0], iSize);
	}
	else
	{
		PHeadSubSetW((LPBYTE)&pHead, 0xFD, 0x00, sizeof(pHead));
		pHead.btResult = 1;
		pHead.btLast = 1;
		pHead.btRowCount = 0;
		pHead.btColCount = iColCount;
		pHead.btPacketIndex = 0;

		DataSend(aIndex, (LPBYTE)&pHead, sizeof(pHead));
	}

	this->m_LuaQueryDB.Close();
}

//////////////////////////////////////////////////////////////////////
// ExtendedItemOption (CQuery [57], critical section 1402611F8)
//////////////////////////////////////////////////////////////////////

// 14002D290: options of the serials (SELECT ... IN (...)), one record per serial found
void CDataServerProtocol::ExtendedItemOptionLoad(std::vector<UINT64> & vSerials, std::vector<EXTENDED_ITEM_OPTION_DS> & vOptions)
{
	if ( vSerials.empty() == true )
	{
		return;
	}

	std::string strSerials;
	strSerials.reserve(vSerials.size() * 16);

	for ( size_t i = 0; i < vSerials.size(); i++ )
	{
		char szSerial[32];

		if ( i != 0 )
		{
			strSerials += ',';
		}

		sprintf(szSerial, "%I64u", vSerials[i]);
		strSerials += szSerial;
	}

	char szQuery[0x2000];
	_snprintf_s(szQuery, sizeof(szQuery), _TRUNCATE, "SELECT ItemSerial, OptionIndex, OptionId, Level FROM ExtendedItemOption WHERE ItemSerial IN (%s) ORDER BY ItemSerial, OptionIndex", strSerials.c_str());

	EnterCriticalSection(&this->m_ExtendedOptionCriti);

	this->m_ExtendedOptionDB.ExecQuery("%s", szQuery);

	EXTENDED_ITEM_OPTION_DS * lpLast = NULL;
	UINT64 LastSerial = 0;

	while ( this->m_ExtendedOptionDB.Fetch() != SQL_NO_DATA )
	{
		UINT64 Serial = this->m_ExtendedOptionDB.GetAsInteger64("ItemSerial");
		int iOptionIndex = this->m_ExtendedOptionDB.GetAsInteger("OptionIndex");

		if ( (unsigned int)iOptionIndex >= MAX_EXTENDED_ITEM_OPTION )
		{
			continue;
		}

		if ( lpLast == NULL || Serial != LastSerial )
		{
			EXTENDED_ITEM_OPTION_DS Record;
			memset(&Record, 0, sizeof(Record));

			vOptions.push_back(Record);
			lpLast = &vOptions.back();
			lpLast->ItemSerial = Serial;
			lpLast->btCount = 0;
			LastSerial = Serial;
		}

		lpLast->Option[iOptionIndex].OptionId = this->m_ExtendedOptionDB.GetAsInteger("OptionId");
		lpLast->Option[iOptionIndex].Level = this->m_ExtendedOptionDB.GetAsInteger("Level");

		if ( iOptionIndex + 1 > lpLast->btCount )
		{
			lpLast->btCount = iOptionIndex + 1;
		}
	}

	this->m_ExtendedOptionDB.Close();

	LeaveCriticalSection(&this->m_ExtendedOptionCriti);
}

// 14002D610: C2:E9:10 to the GS (btType 0 inventory, 2 warehouse)
void CDataServerProtocol::ExtendedItemOptionSend(int aIndex, int iUserIndex, std::vector<EXTENDED_ITEM_OPTION_DS> & vOptions, BYTE btType)
{
	BYTE btBuffer[0x4000];
	memset(btBuffer, 0, sizeof(btBuffer));

	SDHP_EXTENDED_ITEM_OPTION_LIST * lpMsg = (SDHP_EXTENDED_ITEM_OPTION_LIST *)btBuffer;
	int iSize = sizeof(SDHP_EXTENDED_ITEM_OPTION_LIST);
	WORD wCount = 0;

	lpMsg->btType = btType;
	lpMsg->iUserIndex = iUserIndex;

	for ( std::vector<EXTENDED_ITEM_OPTION_DS>::iterator it = vOptions.begin(); it != vOptions.end(); it++ )
	{
		if ( iSize + 9 + it->btCount * (int)sizeof(EXTENDED_ITEM_OPTION_VALUE) > (int)sizeof(btBuffer) )
		{
			g_Log.AddC(LOG_MAIN, DS2_COLOR_RED, "[ExtendedOpt] Packet overflow, %d items packed of %d", wCount, (int)vOptions.size());
			break;
		}

		memcpy(&btBuffer[iSize], &it->ItemSerial, sizeof(UINT64));
		btBuffer[iSize + 8] = it->btCount;
		iSize += 9;

		for ( int i = 0; i < it->btCount; i++ )
		{
			memcpy(&btBuffer[iSize], &it->Option[i], sizeof(EXTENDED_ITEM_OPTION_VALUE));
			iSize += sizeof(EXTENDED_ITEM_OPTION_VALUE);
		}

		wCount++;
		lpMsg->wCount = wCount;
	}

	PHeadSubSetW((LPBYTE)lpMsg, 0xE9, 0x10, iSize);
	DataSend(aIndex, btBuffer, iSize);
}

// 14002D980: new serial of an item (item create of DS-A1)
void CDataServerProtocol::ExtendedItemOptionChangeSerial(UINT64 OldSerial, UINT64 NewSerial)
{
	EnterCriticalSection(&this->m_ExtendedOptionCriti);
	this->m_ExtendedOptionDB.ExecQuery("UPDATE ExtendedItemOption SET ItemSerial = %I64u WHERE ItemSerial = %I64u", NewSerial, OldSerial);
	this->m_ExtendedOptionDB.Close();
	LeaveCriticalSection(&this->m_ExtendedOptionCriti);
}

// 14002D7C0: C2:E9:10 save of the options of one item (delete + one insert of every option)
void CDataServerProtocol::GDReqExtendedItemOptionSave(SDHP_EXTENDED_ITEM_OPTION_SAVE * aRecv)
{
	BYTE btCount = aRecv->btCount;

	if ( btCount > MAX_EXTENDED_ITEM_OPTION )
	{
		btCount = MAX_EXTENDED_ITEM_OPTION;
	}

	EnterCriticalSection(&this->m_ExtendedOptionCriti);

	this->m_ExtendedOptionDB.ExecQuery("DELETE FROM ExtendedItemOption WHERE ItemSerial = %I64u", aRecv->ItemSerial);

	if ( btCount != 0 )
	{
		char szQuery[0x800];
		int iLen = _snprintf_s(szQuery, sizeof(szQuery), _TRUNCATE, "INSERT INTO ExtendedItemOption (ItemSerial,OptionIndex,OptionId,Level) VALUES ");

		if ( iLen < 0 )
		{
			iLen = -1;
		}

		for ( int i = 0; i < btCount; i++ )
		{
			int iAdd = _snprintf_s(&szQuery[iLen], sizeof(szQuery) - iLen, _TRUNCATE, "%s(%I64u,%d,%d,%d)", (i == 0) ? "" : ",", aRecv->ItemSerial, i,
				aRecv->Option[i].OptionId, aRecv->Option[i].Level);

			iLen += (iAdd < 0) ? -1 : iAdd;
		}

		this->m_ExtendedOptionDB.ExecQuery("%s", szQuery);
	}

	this->m_ExtendedOptionDB.Close();

	LeaveCriticalSection(&this->m_ExtendedOptionCriti);
}

// 14002D770: C1:E9:11
void CDataServerProtocol::GDReqExtendedItemOptionDelete(SDHP_REQ_EXTENDED_ITEM_OPTION_DELETE * aRecv)
{
	EnterCriticalSection(&this->m_ExtendedOptionCriti);
	this->m_ExtendedOptionDB.ExecQuery("DELETE FROM ExtendedItemOption WHERE ItemSerial = %I64u", aRecv->ItemSerial);
	this->m_ExtendedOptionDB.Close();
	LeaveCriticalSection(&this->m_ExtendedOptionCriti);
}

// 14002D930: C1:E9:12
void CDataServerProtocol::GDReqExtendedItemOptionSerial(SDHP_REQ_EXTENDED_ITEM_OPTION_SERIAL * aRecv)
{
	EnterCriticalSection(&this->m_ExtendedOptionCriti);
	this->m_ExtendedOptionDB.ExecQuery("UPDATE ExtendedItemOption SET ItemSerial = %I64u WHERE ItemSerial = %I64u", aRecv->NewSerial, aRecv->OldSerial);
	this->m_ExtendedOptionDB.Close();
	LeaveCriticalSection(&this->m_ExtendedOptionCriti);
}
