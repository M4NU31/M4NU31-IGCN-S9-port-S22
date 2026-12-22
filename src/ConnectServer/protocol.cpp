//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG
//////////////////////////////////////////////////////////////////////

//////////////////////////////////////////////////////////////////////
// protocol.cpp
#include "stdafx.h"
#include "protocol.h"
#include "IOCP.h"
#include "ServerData.h"
#include "ConnectServer.h"
#include "Config.h"
#include "TLog.h"
#include "Engine.h"

// S22: WinMain 14008D261..14008D2BB: socket, bind to [Common] GameServerPort (a port in use stops the ConnectServer,
// 14008D283) and protocol core. The receive thread (wsUdp::Run 1400929E0) is started by the dump only from the
// license path, like the IOCP; here it is started with them.
bool UDPInit()
{
	g_UDPPort.CreateSocket();

	if ( g_UDPPort.RecvSet(g_Config.GameServerPort) == FALSE )
	{
		g_Log.MsgBox("Bind error, UDP port [%d] already in use.", g_Config.GameServerPort);
		return false;
	}

	g_UDPPort.SetProtocolCore(UDPProtocolCore);
	g_UDPPort.Run();
	return true;
}

// S22: dump 14008E320. No size check of the packet, as the dump: the handlers read at most up to +5 and the packet is
// inside the receive buffer of the socket context (a short packet at its end reads the start of BufferSecond).
void CSProtocolCore(BYTE protoNum, BYTE *aRecv, int aLen, int aIndex)
{
	switch ( protoNum )
	{
		case CS_HEAD_VERSION_CHECK:
			if ( aLen < (int)sizeof(PMSG_CLIENTVERSION) ) break;	// PHASE2 SEC-2: short packets read past the packet
			SCSendAutoUpdateData(aIndex, (PMSG_CLIENTVERSION *)aRecv);
			break;

		case CS_HEAD_LAUNCHER_INFO:
			SCSendLauncherInfo(aIndex);
			break;

		case CS_HEAD_DASHBOARD_INFO:
			SCSendDashboardInfo(aIndex, (PMSG_DASHBOARD_INFO_REQ *)aRecv);
			break;

		case CS_HEAD_SERVER:
			if ( aLen < 4 ) break;	// PHASE2 SEC-2
			switch ( aRecv[3] )
			{
				case CS_SERVER_SELECT:
					if ( aLen < (int)sizeof(PMSG_SERVER_SELECT) ) break;	// PHASE2 SEC-2
					SCSendServerInfo(aIndex, (PMSG_SERVER_SELECT *)aRecv);
					break;

				case CS_CLIENT_CONNECT:
					SCSendServerList(aIndex);
					break;
			}
			break;
	}
}

// S22: dump 14008D090, only head 01 (no size check, the datagram is in the receive buffer of wsUdp)
void UDPProtocolCore(BYTE hCode, LPBYTE aRecv, int aLen)
{
	switch ( hCode )
	{
		case 0x01:
			if ( aLen < (int)sizeof(PMSG_SERVERINFO) ) break;	// PHASE2 SEC-2: short / truncated datagrams
			UDPSetServerInfo((PMSG_SERVERINFO *)aRecv);
			break;
	}
}

// S22: dump 14008D0A0 -> CServerMng 14008F470 (AccountCount is not used)
void UDPSetServerInfo(PMSG_SERVERINFO * aRecv)
{
	g_ServerMng.SetServerInfo(aRecv->ServerCode, aRecv->UserCount, aRecv->MaxUserCount, aRecv->Percent, aRecv->PlayType);
}

// S22: dump 14008E3B0. No news before the list (S22 has no News.dat / FA:00 / FA:01).
// Without active GameServers the client is disconnected.
void SCSendServerList(int aIndex)
{
	SERVERLIST_ENTRY List[MAX_SERVER];
	BYTE cBUFF[sizeof(PMSG_SERVERSLIST_COUNT) + sizeof(List)];

	int Count = g_ServerMng.MakeServerList(List);

	if ( Count == -1 )
	{
		g_Log.AddC(TColor::Red, "[SendServerList] Error during make ServerList");
		IOCP.CloseClient(aIndex);
		return;
	}

	if ( Count == 0 )
	{
		g_Log.AddC(TColor::Orange, "[SendServerList] No active GameServers");
		IOCP.CloseClient(aIndex);
		return;
	}

	if ( Count > MAX_SERVER )
	{
		Count = MAX_SERVER;
	}

	int PacketSize = sizeof(PMSG_SERVERSLIST_COUNT) + (Count * sizeof(SERVERLIST_ENTRY));

	PMSG_SERVERSLIST_COUNT * pMsg = (PMSG_SERVERSLIST_COUNT *)cBUFF;

	pMsg->h.set(cBUFF, 0xF4, CS_CLIENT_CONNECT, PacketSize);
	pMsg->CountH = SET_NUMBERH(Count);
	pMsg->CountL = SET_NUMBERL(Count);

	memcpy(&cBUFF[sizeof(PMSG_SERVERSLIST_COUNT)], List, Count * sizeof(SERVERLIST_ENTRY));

	if (IOCP.DataSend(aIndex, cBUFF, PacketSize) == true)
	{
		g_Log.Add("[SendServerList] Send ServerList [Count: %d] ", Count);
	}
}

// S22: dump 14008E530. Unknown server code -> the client is disconnected.
void SCSendServerInfo(int aIndex, PMSG_SERVER_SELECT * aRecv)
{
	PMSG_CONNECT_INFO pMsg;
	char szIP[16] = { 0 };
	WORD Port = 0;

	if ( g_ServerMng.GetServerConnectInfo(aRecv->ServerCode, szIP, &Port) == false )
	{
		g_Log.AddC(TColor::Orange, "[ServerConnect] Not found ServerInfo to connect");
		IOCP.CloseClient(aIndex);
		return;
	}

	g_Log.Add("[ServerConnect] Connect to GameServer [IP: [%s] PORT: [%d]]", szIP, Port);

	memset(&pMsg, 0, sizeof(pMsg));
	pMsg.h.set((LPBYTE)&pMsg, 0xF4, CS_SERVER_SELECT, sizeof(pMsg));
	strncpy_s(pMsg.IP, szIP, _TRUNCATE);
	pMsg.Port = Port;

	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// S22: dump 14008E380, sent right after the accept (always result 1)
void SCConnectResultSend(int aIndex)
{
	PMSG_RESULT pMsg;

	pMsg.h.set((LPBYTE)&pMsg, 0x00, sizeof(pMsg));
	pMsg.result = 1;

	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// S22: dump 14008E6A0. With [AutoUpdate] UseAutoUpdate = 0 every version is answered as correct.
void SCSendAutoUpdateData(int aIndex, PMSG_CLIENTVERSION *aRecv)
{
	unsigned int MainVersion = 0, HeadVersion = 0, SubVersion = 0;

	sscanf_s(g_Config.Version, "%u.%u.%u", &MainVersion, &HeadVersion, &SubVersion);

	if ( (aRecv->ClientMainVersion == MainVersion && aRecv->ClientHeadVersion == HeadVersion && aRecv->ClientSubVersion == SubVersion) ||
		 g_Config.UseAutoUpdate == false )
	{
		PMSG_VERSIONOK pMsg;

		pMsg.h.set((LPBYTE)&pMsg, 0x02, sizeof(pMsg));
		pMsg.VersionOK = 1;

		IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
		return;
	}

	PMSG_AUTOUPDATE pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	pMsg.h.set((LPBYTE)&pMsg, 0x05, sizeof(pMsg));

	pMsg.MainVersion = MainVersion;
	pMsg.HeadVersion = HeadVersion;
	pMsg.SubVersion = SubVersion;
	pMsg.FTPPort = g_Config.FTPPort;
	strncpy_s(pMsg.HostURL, g_Config.HostURL, _TRUNCATE);
	strncpy_s(pMsg.FTPLogin, g_Config.FTPLogin, _TRUNCATE);
	strncpy_s(pMsg.FTPPassword, g_Config.FTPPassword, _TRUNCATE);
	strncpy_s(pMsg.VersionFile, g_Config.VersionFile, _TRUNCATE);

	unsigned char Keys[3] = {0xFC, 0xCF, 0xAB};

	for ( int j = 0; j < (int)sizeof(pMsg.HostURL); ++j ) pMsg.HostURL[j] ^= Keys[j%3];
	for ( int j = 0; j < (int)sizeof(pMsg.FTPLogin); ++j ) pMsg.FTPLogin[j] ^= Keys[j%3];
	for ( int j = 0; j < (int)sizeof(pMsg.FTPPassword); ++j ) pMsg.FTPPassword[j] ^= Keys[j%3];
	for ( int j = 0; j < (int)sizeof(pMsg.VersionFile); ++j ) pMsg.VersionFile[j] ^= Keys[j%3];

	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// S22: XOR keys of the heads 0x06 / 0x16, constants of the virtualized 14008E990 / 14008EB70 (recovered by emulation)
static const BYTE LAUNCHER_INFO_KEY[10] = { 0x77, 0xAF, 0x39, 0xF1, 0xC5, 0x44, 0xEE, 0x92, 0x69, 0x11 };
static const BYTE DASHBOARD_INFO_KEY[10] = { 0x9B, 0x0D, 0x6B, 0x57, 0x8D, 0xBB, 0x08, 0x8B, 0xA9, 0x2D };

// S22: 14008E990 / 14008EB70 encrypt every text field on its own, the key restarts at the first byte of each field
static void LauncherFieldXor(char * lpField, int iSize, const BYTE * lpKey)
{
	for ( int i = 0; i < iSize; i++ )
	{
		lpField[i] ^= lpKey[i % 10];
	}
}

// S22: CAuthClient 140084630 (virtualized, emulated with every state): TRUE only when the IGC auth server licensed
// the server and its launcher (CAuthClient flags +0x19812C / +0x198150 / +0x198151), then it copies the Update URL and
// the Hash URL it received (strncpy of 200 bytes each). Not portable: the license client and those data exist only
// with the IGC auth server, so there is never a launcher license (the dump without license answers C1 03 07).
static bool GetLauncherLicenseInfo(char * lpszUpdateURL, char * lpszHashURL, int aIndex)
{
	return false;
}

// S22: CAuthClient 1400846E0 (virtualized, emulated with every state): TRUE only when the IGC auth server licensed
// the server, its launcher and its dashboard (flags +0x19812C / +0x198150 / +0x1982E2), then it copies the Link URL
// (strncpy of 200 bytes). Not portable, as GetLauncherLicenseInfo (the dump without license answers C1 03 17).
static bool GetDashboardLicenseInfo(char * lpszLinkURL, int aIndex)
{
	return false;
}

// S22: dump 14008E990 (virtualized, recovered by emulation, _port/tools/emu/t_heads.py): launcher license data or,
// without them, C1 03 07. No log; the request is not read.
void SCSendLauncherInfo(int aIndex)
{
	char szUpdateURL[200];
	char szHashURL[200];

	if ( GetLauncherLicenseInfo(szUpdateURL, szHashURL, aIndex) == false )
	{
		PMSG_LAUNCHER_NODATA pResult;

		pResult.h.set((LPBYTE)&pResult, CS_HEAD_LAUNCHER_INFO + 1, sizeof(pResult));

		IOCP.DataSend(aIndex, (LPBYTE)&pResult, sizeof(pResult));
		return;
	}

	PMSG_LAUNCHER_INFO pMsg;

	pMsg.h.set((LPBYTE)&pMsg, CS_HEAD_LAUNCHER_INFO, sizeof(pMsg));
	memcpy(pMsg.UpdateURL, szUpdateURL, sizeof(pMsg.UpdateURL));
	memcpy(pMsg.HashURL, szHashURL, sizeof(pMsg.HashURL));

	LauncherFieldXor(pMsg.UpdateURL, sizeof(pMsg.UpdateURL), LAUNCHER_INFO_KEY);
	LauncherFieldXor(pMsg.HashURL, sizeof(pMsg.HashURL), LAUNCHER_INFO_KEY);

	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// S22: dump 14008EB70 (virtualized, recovered by emulation, _port/tools/emu/t_heads.py): dashboard license data with
// [Dashboard] MemoryShareName / DiscordAppID or, without them, C1 03 17. No log.
void SCSendDashboardInfo(int aIndex, PMSG_DASHBOARD_INFO_REQ * aRecv)
{
	char szLinkURL[200] = { 0 };

	if ( GetDashboardLicenseInfo(szLinkURL, aIndex) == false )
	{
		PMSG_LAUNCHER_NODATA pResult;

		pResult.h.set((LPBYTE)&pResult, CS_HEAD_DASHBOARD_INFO + 1, sizeof(pResult));

		IOCP.DataSend(aIndex, (LPBYTE)&pResult, sizeof(pResult));
		return;
	}

	PMSG_DASHBOARD_INFO pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	pMsg.h.set((LPBYTE)&pMsg, CS_HEAD_DASHBOARD_INFO, sizeof(pMsg));
	strncpy_s(pMsg.MemoryShareName, g_Config.MemoryShareName, _TRUNCATE);
	strncpy_s(pMsg.DiscordAppID, g_Config.DiscordAppID, _TRUNCATE);
	memcpy(pMsg.LinkURL, szLinkURL, sizeof(pMsg.LinkURL));

	LauncherFieldXor(pMsg.MemoryShareName, sizeof(pMsg.MemoryShareName), DASHBOARD_INFO_KEY);
	LauncherFieldXor(pMsg.DiscordAppID, sizeof(pMsg.DiscordAppID), DASHBOARD_INFO_KEY);
	LauncherFieldXor(pMsg.LinkURL, sizeof(pMsg.LinkURL), DASHBOARD_INFO_KEY);

	// emulated with every request value: 0x000C when Value >= 0, 0x009B when it is negative
	int n = ( aRecv->Value >= 0 ) ? 1 : 0;
	pMsg.Value = (WORD)(DASHBOARD_INFO_KEY[n] ^ n);

	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG
//////////////////////////////////////////////////////////////////////
