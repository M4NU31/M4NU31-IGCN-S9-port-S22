//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG
//////////////////////////////////////////////////////////////////////

//////////////////////////////////////////////////////////////////////
// protocol.h
// S22: protocol of IGC.ConnectServer 21.2.3.4 (dump `2. ConnectServer\IGC.ConnectServer_dump.exe`).
// Only C1/C2 packets (the dump rejects C3/C4 on receive and on send).
#ifndef PROTOCOL_H
#define PROTOCOL_H

#include "prodef.h"

// Heads client -> ConnectServer (dispatch of the dump 14008E320)
enum CS_PACKETS
{
	CS_HEAD_VERSION_CHECK	= 0x05,	// launcher: client version (14008E6A0)
	CS_HEAD_LAUNCHER_INFO	= 0x06,	// launcher license data (virtualized 14008E990, recovered by emulation)
	CS_HEAD_DASHBOARD_INFO	= 0x16,	// dashboard license data (virtualized 14008EB70, recovered by emulation)
	CS_HEAD_SERVER			= 0xF4,
};

enum CS_SUBCODES_F4
{
	CS_SERVER_SELECT	= 0x03,	// 14008E530
	CS_CLIENT_CONNECT	= 0x06,	// server list request, 14008E3B0
};

#pragma pack(push, 1)

// ConnectServer -> client C1:00 after the accept (dump 14008E380)
struct PMSG_RESULT
{
	PBMSG_HEAD h;	// +0 C1 04 00
	BYTE result;	// +3 1
};
static_assert(sizeof(PMSG_RESULT) == 4, "PMSG_RESULT");

// Client -> ConnectServer C1:F4:03
struct PMSG_SERVER_SELECT
{
	PBMSG_HEAD2 h;		// +0 C1 06 F4 03
	WORD ServerCode;	// +4
};
static_assert(sizeof(PMSG_SERVER_SELECT) == 6, "PMSG_SERVER_SELECT");

// ConnectServer -> client C1:F4:03 (22 bytes, fixed header of the dump 140091510 = C1 16 F4 03)
struct PMSG_CONNECT_INFO
{
	PBMSG_HEAD2 h;	// +0 C1 16 F4 03
	char IP[16];	// +4
	WORD Port;		// +20
};
static_assert(sizeof(PMSG_CONNECT_INFO) == 22, "PMSG_CONNECT_INFO");

// ConnectServer -> client C2:F4:06 (header of the dump 140091520) + Count x SERVERLIST_ENTRY (ServerData.h)
struct PMSG_SERVERSLIST_COUNT
{
	PWMSG_HEAD2 h;	// +0 C2 sizeH sizeL F4 06
	BYTE CountH;	// +5
	BYTE CountL;	// +6
};
static_assert(sizeof(PMSG_SERVERSLIST_COUNT) == 7, "PMSG_SERVERSLIST_COUNT");

// Launcher -> ConnectServer C1:05
struct PMSG_CLIENTVERSION
{
	PBMSG_HEAD h;			// +0 C1 06 05
	BYTE ClientMainVersion;	// +3
	BYTE ClientHeadVersion;	// +4
	BYTE ClientSubVersion;	// +5
};
static_assert(sizeof(PMSG_CLIENTVERSION) == 6, "PMSG_CLIENTVERSION");

// ConnectServer -> launcher C1:02 version is right (or UseAutoUpdate is 0)
struct PMSG_VERSIONOK
{
	PBMSG_HEAD h;	// +0 C1 04 02
	BYTE VersionOK;	// +3 1
};
static_assert(sizeof(PMSG_VERSIONOK) == 4, "PMSG_VERSIONOK");

// ConnectServer -> launcher C1:05 update data (168 bytes, texts XOR FC CF AB)
struct PMSG_AUTOUPDATE
{
	PBMSG_HEAD h;			// +0 C1 A8 05
	BYTE MainVersion;		// +3
	BYTE HeadVersion;		// +4
	BYTE SubVersion;		// +5
	char HostURL[100];		// +6
	WORD FTPPort;			// +106
	char FTPLogin[20];		// +108
	char FTPPassword[20];	// +128
	char VersionFile[20];	// +148
};
static_assert(sizeof(PMSG_AUTOUPDATE) == 168, "PMSG_AUTOUPDATE");

// Heads 0x06 / 0x16 (14008E990 / 14008EB70, virtualized, recovered by emulation with _port/tools/emu/t_heads.py):
// the data come from the CAuthClient getters 140084630 / 1400846E0, filled only by the IGC license server. Without
// them the answer is PMSG_LAUNCHER_NODATA (request head + 1). The text fields are XOR-encrypted field by field with
// a 10 byte key from the first byte of each field (LAUNCHER_INFO_KEY / DASHBOARD_INFO_KEY, protocol.cpp).

// Launcher -> ConnectServer C1:06 (14008E990 does not read it)

// ConnectServer -> launcher C2:06 (launcher license: "[Auth][%d] Update URL: %s" / "Hash URL: %s")
struct PMSG_LAUNCHER_INFO
{
	PWMSG_HEAD h;			// +0 C2 01 94 06
	char UpdateURL[200];	// +4 XOR LAUNCHER_INFO_KEY
	char HashURL[200];		// +204 XOR LAUNCHER_INFO_KEY
};
static_assert(sizeof(PMSG_LAUNCHER_INFO) == 404, "PMSG_LAUNCHER_INFO");

// Launcher -> ConnectServer C1:16 (14008EB70 reads only +4)
struct PMSG_DASHBOARD_INFO_REQ
{
	PBMSG_HEAD h;	// +0 C1 xx 16
	BYTE Pad;		// +3
	short Value;	// +4 only its sign is used
};
static_assert(sizeof(PMSG_DASHBOARD_INFO_REQ) == 6, "PMSG_DASHBOARD_INFO_REQ");

// ConnectServer -> launcher C2:16 (dashboard license: "[Auth][%d] Link URL: %s")
struct PMSG_DASHBOARD_INFO
{
	PWMSG_HEAD h;				// +0 C2 01 2E 16
	char MemoryShareName[64];	// +4 [Dashboard] MemoryShareName, XOR DASHBOARD_INFO_KEY
	char DiscordAppID[32];		// +68 [Dashboard] DiscordAppID, XOR DASHBOARD_INFO_KEY
	char LinkURL[200];			// +100 XOR DASHBOARD_INFO_KEY
	WORD Value;					// +300 DASHBOARD_INFO_KEY[n] ^ n, n = 1 when the request Value is >= 0, else 0
};
static_assert(sizeof(PMSG_DASHBOARD_INFO) == 302, "PMSG_DASHBOARD_INFO");

// ConnectServer -> launcher C1:07 / C1:17: answer of the heads 0x06 / 0x16 without IGC license data
struct PMSG_LAUNCHER_NODATA
{
	PBMSG_HEAD h;	// +0 C1 03 07 (head 0x06) / C1 03 17 (head 0x16)
};
static_assert(sizeof(PMSG_LAUNCHER_NODATA) == 3, "PMSG_LAUNCHER_NODATA");

// GameServer -> ConnectServer by UDP, head 01 (GameMain.cpp GameServerInfoSend; the dump 14008D0A0 reads +4/+6/+7/+8/+C)
struct PMSG_SERVERINFO
{
	PBMSG_HEAD h;		// +0 C1 0E 01
	BYTE Pad;			// +3
	short ServerCode;	// +4
	BYTE Percent;		// +6
	BYTE PlayType;		// +7
	short UserCount;	// +8
	short AccountCount;	// +A (not used by the S22 ConnectServer)
	short MaxUserCount;	// +C
};
static_assert(sizeof(PMSG_SERVERINFO) == 14, "PMSG_SERVERINFO");

#pragma pack(pop)

void CSProtocolCore(BYTE protoNum, BYTE *aRecv, int aLen, int aIndex);	// dump 14008E320
void UDPProtocolCore(BYTE hCode, LPBYTE aRecv, int aLen);				// dump 14008D090
void UDPSetServerInfo(PMSG_SERVERINFO * aRecv);							// dump 14008D0A0
void SCConnectResultSend(int aIndex);									// dump 14008E380
void SCSendServerList(int aIndex);										// dump 14008E3B0
void SCSendServerInfo(int aIndex, PMSG_SERVER_SELECT * aRecv);			// dump 14008E530
void SCSendAutoUpdateData(int aIndex, PMSG_CLIENTVERSION * aRecv);		// dump 14008E6A0
void SCSendLauncherInfo(int aIndex);									// dump 14008E990
void SCSendDashboardInfo(int aIndex, PMSG_DASHBOARD_INFO_REQ * aRecv);	// dump 14008EB70
bool UDPInit();

#endif

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG
//////////////////////////////////////////////////////////////////////
