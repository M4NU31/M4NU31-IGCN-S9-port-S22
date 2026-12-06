//////////////////////////////////////////////////////////////////////
// Sprotocol.cpp
// S22: JoinServer of the dump (CLoginServerData 140067430.., CLoginUserData 140067820.., CLoginServerProtocol
// 1400689A0..14006D467). Packets: see Sprotocol.h.
#include "stdafx.h"
#include "Sprotocol.h"
#include "giocp.h"
#include "TLog.h"
#include "winutil.h"
#include "MD5.h"
#include "md5_hash.h"
#include "ServerEngine.h"
#include "Hooks.h"
// Crypto++ 5.6.5 (SHA-256 of the dump 14006D6C0). Its global "byte" typedef is renamed while the headers are
// parsed so that it can never clash with std::byte (C++17) in this translation unit.
#define byte CryptoPP_byte
#if defined(__clang__)	// check build with clang-cl only: Crypto++ 5.6.5 rejects clang with _MSC_VER
#pragma push_macro("_MSC_VER")
#undef _MSC_VER
#endif
#include <Cryptopp/sha.h>
#if defined(__clang__)
#pragma pop_macro("_MSC_VER")
#endif
#undef byte

CLoginServerProtocol m_JSProtocol;	// 1403978E0

static int g_iJSLoginUserNumber = 0;	// 140CC2D38: UserNumber of the login answer

// Entry used where the dump indexes the server table with the -1 of a failed MuLoginFindServer
// (out of range read in the dump): no server index, no VIP, no limits.
static tagJOIN_SERVER_SERVER_DATA * GetEmptyServerData()
{
	static tagJOIN_SERVER_SERVER_DATA EmptyServer;
	static bool bInit = false;

	if ( bInit == false )
	{
		memset(&EmptyServer, 0, sizeof(EmptyServer));
		EmptyServer.m_ServerIndex = -1;
		EmptyServer.m_wServerCode = 0xFFFF;
		EmptyServer.m_VipServer = -1;
		bInit = true;
	}

	return &EmptyServer;
}

//////////////////////////////////////////////////////////////////////
// CLoginServerData
//////////////////////////////////////////////////////////////////////

// 140067430
CLoginServerData::CLoginServerData()
{
	this->m_MuLoginServerDataCount = 0;
	memset(this->m_MuLoginServerData, 0, sizeof(this->m_MuLoginServerData));
}

// 140067470 (scalar deleting destructor), 1400674B0
CLoginServerData::~CLoginServerData()
{
}

// 1400674C0
void CLoginServerData::Init()
{
	for ( int i = 0; i < MAX_LOGIN_SERVER; i++ )
	{
		memset(this->m_MuLoginServerData[i].m_szServerName, 0, sizeof(this->m_MuLoginServerData[i].m_szServerName));
		this->m_MuLoginServerData[i].m_ServerIndex = -1;
		this->m_MuLoginServerData[i].m_wServerCode = 0xFFFF;
		this->m_MuLoginServerData[i].m_wPort = 0;
		this->m_MuLoginServerData[i].m_VipServer = -1;
		this->m_MuLoginServerData[i].m_btType = 0;
		this->m_MuLoginServerData[i].m_wIPLimitGeneral = 0;
		this->m_MuLoginServerData[i].m_wIPLimitOffPlayer = 0;
		this->m_MuLoginServerData[i].m_wHWIDLimitGeneral = 0;
		this->m_MuLoginServerData[i].m_wHWIDLimitOffPlayer = 0;
	}
}

// 140067530
int CLoginServerData::MuLoginFindServer(WORD ServerCode)
{
	for ( int i = 0; i < MAX_LOGIN_SERVER; i++ )
	{
		if ( this->m_MuLoginServerData[i].m_wServerCode == ServerCode )
		{
			return i;
		}
	}

	return -1;
}

// 140067570
int CLoginServerData::MuLoginAddServer(int ServerIndex, char * ServerName, WORD ServerCode, WORD Port, short ServerVIP, BYTE btType,
	WORD IPLimitGeneral, WORD IPLimitOffPlayer, WORD HWIDLimitGeneral, WORD HWIDLimitOffPlayer)
{
	if ( this->MuLoginFindServer(ServerCode) != -1 )
	{
		g_Log.AddC(LOG_MAIN, RGB(0xFF, 0, 0), "[AccountDB] GameServer %s trying to connect with a ServerCode %d already used", ServerName, ServerCode);
		return FALSE;
	}

	for ( int i = 0; i < MAX_LOGIN_SERVER; i++ )
	{
		if ( this->m_MuLoginServerData[i].m_szServerName[0] == 0 && this->m_MuLoginServerData[i].m_szServerName[1] == 0 )
		{
			this->m_MuLoginServerData[i].m_wPort = Port;
			this->m_MuLoginServerData[i].m_VipServer = ServerVIP;
			this->m_MuLoginServerData[i].m_btType = btType;
			this->m_MuLoginServerData[i].m_wIPLimitGeneral = IPLimitGeneral;
			this->m_MuLoginServerData[i].m_wIPLimitOffPlayer = IPLimitOffPlayer;
			this->m_MuLoginServerData[i].m_wHWIDLimitGeneral = HWIDLimitGeneral;
			this->m_MuLoginServerData[i].m_wHWIDLimitOffPlayer = HWIDLimitOffPlayer;
			this->m_MuLoginServerData[i].m_ServerIndex = ServerIndex;
			this->m_MuLoginServerData[i].m_wServerCode = ServerCode;
			memcpy(this->m_MuLoginServerData[i].m_szServerName, ServerName, sizeof(this->m_MuLoginServerData[i].m_szServerName));
			this->m_MuLoginServerDataCount++;
			return TRUE;
		}
	}

	return FALSE;
}

// 1400676A0: channels of the EC:00 answer (GameServers of type Normal), at most 20
int CLoginServerData::GetChannelList(PMSG_CHANNEL_LIST_ENTRY * lpList)
{
	if ( lpList == NULL )
	{
		return -1;
	}

	int iCount = 0;

	for ( int i = 0; i < MAX_LOGIN_SERVER; i++ )
	{
		tagJOIN_SERVER_SERVER_DATA * lpServer = &this->m_MuLoginServerData[i];

		if ( lpServer->m_szServerName[0] == 0 || lpServer->m_szServerName[1] == 0 )
		{
			continue;
		}

		if ( lpServer->m_wServerCode == 0xFFFF || lpServer->m_ServerIndex == -1 )
		{
			continue;
		}

		if ( g_ServerMng.GetServer(lpServer->m_ServerIndex)->m_ServerKind != 0 )
		{
			continue;
		}

		for ( int n = 0; n < MAX_CHANNEL_LIST; n++ )
		{
			if ( lpList[n].wServerCode == 0xFFFF )
			{
				iCount++;
				lpList[n].wServerCode = g_ServerMng.GetServer(lpServer->m_ServerIndex)->m_ServerCode;
				lpList[n].btType = lpServer->m_btType;
				lpList[n].wVipType = lpServer->m_VipServer;
				lpList[n].wUserCount = lpServer->m_wCurrentUser;
				lpList[n].wMaxUserCount = lpServer->m_wMaxUser;
				break;
			}
		}

		if ( iCount >= MAX_CHANNEL_LIST )
		{
			break;
		}
	}

	return iCount;
}

// 1400677B0
void CLoginServerData::MuLoginDeleteServer(WORD ServerCode)
{
	for ( int i = 0; i < MAX_LOGIN_SERVER; i++ )
	{
		if ( this->m_MuLoginServerData[i].m_wServerCode == ServerCode )
		{
			memset(this->m_MuLoginServerData[i].m_szServerName, 0, sizeof(this->m_MuLoginServerData[i].m_szServerName));
			this->m_MuLoginServerData[i].m_wServerCode = 0xFFFF;
			this->m_MuLoginServerData[i].m_wPort = 0;
			this->m_MuLoginServerData[i].m_ServerIndex = -1;
			this->m_MuLoginServerDataCount--;
			return;
		}
	}
}

//////////////////////////////////////////////////////////////////////
// CLoginUserData
//////////////////////////////////////////////////////////////////////

// 140067820
CLoginUserData::CLoginUserData()
{
	this->m_bStopThread = false;
	this->m_MuLoginUserDataCount = 0;
	this->m_iUserNumber = 0;
	memset(this->m_MuLoginUserData, 0, sizeof(this->m_MuLoginUserData));
	InitializeCriticalSection(&this->critUserData);
	this->m_pTimeOutThread = NULL;
}

// 140067880 (scalar deleting destructor), 1400678C0
CLoginUserData::~CLoginUserData()
{
	DeleteCriticalSection(&this->critUserData);

	if ( this->m_pTimeOutThread != NULL )
	{
		this->m_bStopThread = true;
		this->m_pTimeOutThread->join();
		delete this->m_pTimeOutThread;
		this->m_pTimeOutThread = NULL;
	}
}

// 140067950
void CLoginUserData::Init()
{
	for ( int i = 0; i < MAX_LOGIN_USER; i++ )
	{
		memset(this->m_MuLoginUserData[i].m_AccoundID, 0, sizeof(this->m_MuLoginUserData[i].m_AccoundID));
		memset(this->m_MuLoginUserData[i].m_Ip, 0, sizeof(this->m_MuLoginUserData[i].m_Ip));
		this->m_MuLoginUserData[i].iUserNumber = -1;
		this->m_MuLoginUserData[i].iIndex = -1;
		this->m_MuLoginUserData[i].m_bRequestMapSvrMove = false;
		this->m_MuLoginUserData[i].dwMapSvrMoveTick = 0;
		this->m_MuLoginUserData[i].m_bOffTrade = false;
		this->m_MuLoginUserData[i].m_ServerCode = 0xFFFF;
		this->m_MuLoginUserData[i].m_ServerGroup = 0xFFFF;	// as a deleted user: a free slot left in group 0 counted in the group limits
		memset(this->m_MuLoginUserData[i].m_HWID, 0, sizeof(this->m_MuLoginUserData[i].m_HWID));
	}

	this->m_bStopThread = false;
	this->m_pTimeOutThread = new std::thread([this]() { this->MapServerMoveTimeOutProc(); });
}

// 140067A60: accounts in a map server move for more than 60 s are disconnected (checked every 30 s)
void CLoginUserData::MapServerMoveTimeOutProc()
{
	while ( this->m_bStopThread == false )
	{
		EnterCriticalSection(&this->critUserData);

		for ( int i = 0; i < MAX_LOGIN_USER; i++ )
		{
			tagJOIN_SERVER_USER_DATA * lpUser = &this->m_MuLoginUserData[i];

			if ( lpUser->iUserNumber == -1 || lpUser->m_AccoundID[0] == 0 || lpUser->m_AccoundID[1] == 0 )
			{
				continue;
			}

			if ( lpUser->m_bRequestMapSvrMove == false )
			{
				continue;
			}

			if ( GetTickCount64() - lpUser->dwMapSvrMoveTick >= 60000 )
			{
				g_Log.Add(LOG_MAIN, "[JoinServer] [MapServerTimeOut] (%s) - account has timeout - disconnect", lpUser->m_AccoundID);
				m_JSProtocol.DisconnectAccount(lpUser->m_AccoundID);
			}
		}

		LeaveCriticalSection(&this->critUserData);
		std::this_thread::sleep_for(std::chrono::milliseconds(30000));
	}
}

// 140067B60
unsigned long CLoginUserData::MakeAccountKey(char * lpszAccountID)
{
	int len = (int)strlen(lpszAccountID);

	if ( len <= 0 )
	{
		return 0;
	}

	unsigned long dwKey = 0;

	for ( int i = 0; i < len; i++ )
	{
		dwKey += lpszAccountID[i] + 17;
	}

	dwKey = (dwKey + (10 - len) * 17) % 256;
	return dwKey % 256;
}

// Local integration (no VA), used by the HWID paths of 140069400 / 140067BC0 / 140068530..140068760 / 14006BD10 /
// 14006C7A0: the HWID is a 40 byte field without terminator, both in SDHP_IDPASS (+0x24, followed by IpAddress) and in
// tagJOIN_SERVER_USER_DATA (+0x27, followed by m_Ip). The dump passes those fields straight to "%s" (MuLoginAddUser log,
// ConnectionHistory, machine ban query) and to lstrcmpi (HWID limits): when the GameServer fills the 40 bytes the string
// runs into the IP (seen in ConnectionHistory: 40 HWID bytes + "192.168.0.4", LEN 51) and the limits compare HWID + IP.
// Same defect in the dump; the port reads the HWID through a terminated 41 byte copy.
static void CopyHWID(char * szDest, const char * lpHWID)
{
	memcpy(szDest, lpHWID, MAX_LOGIN_HWID_LEN);
	szDest[MAX_LOGIN_HWID_LEN] = 0;
}

// Local integration (no VA): lstrcmpi of the HWID limits (140068530..140068760) over a terminated copy of the stored HWID
static bool HWIDMatch(const char * lpUserHWID, const char * szHWID)
{
	char szUserHWID[MAX_LOGIN_HWID_LEN + 1];

	CopyHWID(szUserHWID, lpUserHWID);

	return lstrcmpi(szUserHWID, szHWID) == 0;
}

// 140067BC0
int CLoginUserData::MuLoginAddUser(WORD ServerCode, WORD ServerGroup, char * szAccountID, int UserIndex, char * szIp, char * szHWID, int iDBNumber)
{
	if ( this->MuLoginFindUser(szAccountID) != -1 )
	{
		g_Log.AddC(LOG_MAIN, RGB(0xFF, 0, 0), "[JoinServer Error] - Account already exists (%s)", szAccountID);
		return 2;
	}

	EnterCriticalSection(&this->critUserData);

	for ( int i = 0; i < MAX_LOGIN_USER; i++ )
	{
		tagJOIN_SERVER_USER_DATA * lpUser = &this->m_MuLoginUserData[i];

		if ( lpUser->m_AccoundID[0] != 0 || lpUser->m_AccoundID[1] != 0 )
		{
			continue;
		}

		memcpy(lpUser->m_AccoundID, szAccountID, sizeof(lpUser->m_AccoundID));
		memcpy(lpUser->m_Ip, szIp, sizeof(lpUser->m_Ip));
		memcpy(lpUser->m_HWID, szHWID, sizeof(lpUser->m_HWID));
		lpUser->m_AccoundID[10] = 0;
		lpUser->m_ServerCode = ServerCode;
		lpUser->iDBNumber = iDBNumber;
		lpUser->iUserNumber = this->m_iUserNumber;
		lpUser->m_ServerGroup = ServerGroup;
		lpUser->m_bRequestMapSvrMove = false;
		lpUser->m_bOffTrade = false;
		lpUser->iIndex = UserIndex;

		this->m_iUserNumber++;
		this->m_MuLoginUserDataCount++;

		LeaveCriticalSection(&this->critUserData);

		// the dump logs the raw 40 byte field (runs into the IP): terminated copy, see CopyHWID
		char szLogHWID[MAX_LOGIN_HWID_LEN + 1];

		CopyHWID(szLogHWID, szHWID);

		g_Log.Add(LOG_MAIN, "[JoinServer] Add User (%s)(Guid: %d) (ServerCode:%d) (ServerGroup:%d) (UserIndex:%d) (IP:%s) (HWID:%s)",
			szAccountID, iDBNumber, ServerCode, ServerGroup, UserIndex, szIp, szLogHWID);
		return TRUE;
	}

	LeaveCriticalSection(&this->critUserData);
	return FALSE;
}

// 140067DD0
int CLoginUserData::MuLoginFindUser(char * szAccountID)
{
	EnterCriticalSection(&this->critUserData);

	for ( int i = 0; i < MAX_LOGIN_USER; i++ )
	{
		if ( tolower(this->m_MuLoginUserData[i].m_AccoundID[0]) == tolower(szAccountID[0]) &&
			 tolower(this->m_MuLoginUserData[i].m_AccoundID[1]) == tolower(szAccountID[1]) &&
			 lstrcmpi(this->m_MuLoginUserData[i].m_AccoundID, szAccountID) == 0 )
		{
			LeaveCriticalSection(&this->critUserData);
			return i;
		}
	}

	LeaveCriticalSection(&this->critUserData);
	return -1;
}

// 140067EA0
void CLoginUserData::MuLoginDeleteUser(char * szAccountID)
{
	if ( szAccountID == NULL )
	{
		return;
	}

	EnterCriticalSection(&this->critUserData);

	for ( int i = 0; i < MAX_LOGIN_USER; i++ )
	{
		tagJOIN_SERVER_USER_DATA * lpUser = &this->m_MuLoginUserData[i];

		if ( tolower(lpUser->m_AccoundID[0]) == tolower(szAccountID[0]) &&
			 tolower(lpUser->m_AccoundID[1]) == tolower(szAccountID[1]) &&
			 lstrcmpi(lpUser->m_AccoundID, szAccountID) == 0 )
		{
			g_Log.Add(LOG_MAIN, "[JoinServer] Delete User (%s)", szAccountID);

			memset(lpUser->m_AccoundID, 0, sizeof(lpUser->m_AccoundID));
			memset(lpUser->m_Ip, 0, sizeof(lpUser->m_Ip));
			memset(lpUser->m_HWID, 0, sizeof(lpUser->m_HWID));
			lpUser->m_ServerCode = 0xFFFF;
			lpUser->m_ServerGroup = 0xFFFF;
			lpUser->m_bRequestMapSvrMove = false;
			lpUser->dwMapSvrMoveTick = 0;
			lpUser->m_bOffTrade = false;
			lpUser->iUserNumber = -1;
			lpUser->iIndex = -1;
			lpUser->iDBNumber = -1;
			this->m_MuLoginUserDataCount--;
			break;
		}
	}

	LeaveCriticalSection(&this->critUserData);
}

// 140067FF0
void CLoginUserData::MuLoginDeleteUser(WORD ServerCode, WORD ServerGroup)
{
	EnterCriticalSection(&this->critUserData);

	for ( int i = 0; i < MAX_LOGIN_USER; i++ )
	{
		tagJOIN_SERVER_USER_DATA * lpUser = &this->m_MuLoginUserData[i];

		if ( lpUser->m_ServerCode == ServerCode && lpUser->m_ServerGroup == ServerGroup )
		{
			memset(lpUser->m_AccoundID, 0, sizeof(lpUser->m_AccoundID));
			memset(lpUser->m_Ip, 0, sizeof(lpUser->m_Ip));
			lpUser->iUserNumber = -1;
			lpUser->iIndex = -1;
			lpUser->m_bRequestMapSvrMove = false;
			lpUser->dwMapSvrMoveTick = 0;
			lpUser->m_ServerCode = 0xFFFF;
			lpUser->m_ServerGroup = 0xFFFF;
			lpUser->iDBNumber = -1;
			this->m_MuLoginUserDataCount--;

			g_Log.Add(LOG_MAIN, "[JoinServer] Delete User From Server (Code:%d) (Group:%d)", ServerCode, ServerGroup);
		}
	}

	LeaveCriticalSection(&this->critUserData);
}

// 1400680E0
int CLoginUserData::CheckAccountID(char * szAccountID)
{
	EnterCriticalSection(&this->critUserData);

	for ( int i = 0; i < MAX_LOGIN_USER; i++ )
	{
		if ( tolower(this->m_MuLoginUserData[i].m_AccoundID[0]) == tolower(szAccountID[0]) &&
			 tolower(this->m_MuLoginUserData[i].m_AccoundID[1]) == tolower(szAccountID[1]) &&
			 lstrcmpi(this->m_MuLoginUserData[i].m_AccoundID, szAccountID) == 0 )
		{
			LeaveCriticalSection(&this->critUserData);
			return TRUE;
		}
	}

	LeaveCriticalSection(&this->critUserData);
	return FALSE;
}

// 1400681B0: account (memb_guid) already logged with another ID
int CLoginUserData::CheckDBNumber(int iDBNumber)
{
	EnterCriticalSection(&this->critUserData);

	for ( int i = 0; i < MAX_LOGIN_USER; i++ )
	{
		if ( this->m_MuLoginUserData[i].iDBNumber == iDBNumber )
		{
			LeaveCriticalSection(&this->critUserData);
			return TRUE;
		}
	}

	LeaveCriticalSection(&this->critUserData);
	return FALSE;
}

// 140068230
bool CLoginUserData::CheckIPLimit_Group(WORD ServerGroup, char * szIp)
{
	DWORD dwCount = 0;

	EnterCriticalSection(&this->critUserData);

	for ( int i = 0; i < MAX_LOGIN_USER; i++ )
	{
		if ( this->m_MuLoginUserData[i].m_AccoundID[0] != 0 && this->m_MuLoginUserData[i].m_ServerGroup == ServerGroup &&
			 this->m_MuLoginUserData[i].m_bOffTrade == false && lstrcmpi(this->m_MuLoginUserData[i].m_Ip, szIp) == 0 )
		{
			dwCount++;
		}
	}

	LeaveCriticalSection(&this->critUserData);
	return dwCount < (DWORD)g_Config.IPConnectionLimit_General_Group;
}

// 1400682F0: users of the server (or moving to it) with the same IP
bool CLoginUserData::CheckIPLimit_Local(WORD ServerCode, char * szIp, DWORD dwMaxUse, int iExcludeIndex)
{
	DWORD dwCount = 0;

	EnterCriticalSection(&this->critUserData);

	for ( int i = 0; i < MAX_LOGIN_USER; i++ )
	{
		if ( i == iExcludeIndex )
		{
			continue;
		}

		tagJOIN_SERVER_USER_DATA * lpUser = &this->m_MuLoginUserData[i];

		if ( lpUser->m_ServerCode != ServerCode && (lpUser->m_bRequestMapSvrMove != true || lpUser->wDstMapSvrCode != ServerCode) )
		{
			continue;
		}

		if ( lstrcmpi(lpUser->m_Ip, szIp) == 0 && lpUser->m_bOffTrade == false )
		{
			dwCount++;
		}
	}

	LeaveCriticalSection(&this->critUserData);
	return dwCount < dwMaxUse;
}

// 1400683C0
bool CLoginUserData::CheckIPLimit_OffPlayer_Group(WORD ServerGroup, char * szIp)
{
	DWORD dwCount = 0;

	EnterCriticalSection(&this->critUserData);

	for ( int i = 0; i < MAX_LOGIN_USER; i++ )
	{
		if ( this->m_MuLoginUserData[i].m_ServerGroup == ServerGroup && this->m_MuLoginUserData[i].m_bOffTrade != false &&
			 lstrcmpi(this->m_MuLoginUserData[i].m_Ip, szIp) == 0 )
		{
			dwCount++;
		}
	}

	LeaveCriticalSection(&this->critUserData);
	return dwCount < (DWORD)g_Config.IPConnectionLimit_OffPlayer_Group;
}

// 140068480
bool CLoginUserData::CheckIPLimit_OffPlayer_Local(WORD ServerCode, char * szIp, DWORD dwMaxUse)
{
	DWORD dwCount = 0;

	EnterCriticalSection(&this->critUserData);

	for ( int i = 0; i < MAX_LOGIN_USER; i++ )
	{
		if ( this->m_MuLoginUserData[i].m_ServerCode == ServerCode && lstrcmpi(this->m_MuLoginUserData[i].m_Ip, szIp) == 0 &&
			 this->m_MuLoginUserData[i].m_bOffTrade != false )
		{
			dwCount++;
		}
	}

	LeaveCriticalSection(&this->critUserData);
	return dwCount < dwMaxUse;
}

// 140068530
bool CLoginUserData::CheckHWIDLimit_Group(WORD ServerGroup, char * szHWID)
{
	DWORD dwCount = 0;
	char szCheckHWID[MAX_LOGIN_HWID_LEN + 1];

	// HWID of 40 bytes without terminator (see CopyHWID): the dump's lstrcmpi compared HWID + IP
	CopyHWID(szCheckHWID, szHWID);

	EnterCriticalSection(&this->critUserData);

	for ( int i = 0; i < MAX_LOGIN_USER; i++ )
	{
		// free slots (no account) are not users: with an empty HWID (the IGC.dll sends zeros, its getter is virtualized) every
		// free slot of the group matched and the login failed with "server full" (Machine ID Limit Reached)
		if ( this->m_MuLoginUserData[i].m_AccoundID[0] != 0 && this->m_MuLoginUserData[i].m_ServerGroup == ServerGroup &&
			 this->m_MuLoginUserData[i].m_bOffTrade == false && HWIDMatch(this->m_MuLoginUserData[i].m_HWID, szCheckHWID) == true )
		{
			dwCount++;
		}
	}

	LeaveCriticalSection(&this->critUserData);
	return dwCount < (DWORD)g_Config.HWIDConnectionLimit_General_Group;
}

// 1400685E0
bool CLoginUserData::CheckHWIDLimit_Local(WORD ServerCode, char * szHWID, DWORD dwMaxUse, int iExcludeIndex)
{
	DWORD dwCount = 0;
	char szCheckHWID[MAX_LOGIN_HWID_LEN + 1];

	// HWID of 40 bytes without terminator (see CopyHWID): the dump's lstrcmpi compared HWID + IP
	CopyHWID(szCheckHWID, szHWID);

	EnterCriticalSection(&this->critUserData);

	for ( int i = 0; i < MAX_LOGIN_USER; i++ )
	{
		if ( i == iExcludeIndex )
		{
			continue;
		}

		tagJOIN_SERVER_USER_DATA * lpUser = &this->m_MuLoginUserData[i];

		if ( lpUser->m_ServerCode != ServerCode && (lpUser->m_bRequestMapSvrMove != true || lpUser->wDstMapSvrCode != ServerCode) )
		{
			continue;
		}

		if ( HWIDMatch(lpUser->m_HWID, szCheckHWID) == true && lpUser->m_bOffTrade == false )
		{
			dwCount++;
		}
	}

	LeaveCriticalSection(&this->critUserData);
	return dwCount < dwMaxUse;
}

// 1400686B0
bool CLoginUserData::CheckHWIDLimit_OffPlayer_Group(WORD ServerGroup, char * szHWID)
{
	DWORD dwCount = 0;
	char szCheckHWID[MAX_LOGIN_HWID_LEN + 1];

	// HWID of 40 bytes without terminator (see CopyHWID): the dump's lstrcmpi compared HWID + IP
	CopyHWID(szCheckHWID, szHWID);

	EnterCriticalSection(&this->critUserData);

	for ( int i = 0; i < MAX_LOGIN_USER; i++ )
	{
		if ( this->m_MuLoginUserData[i].m_ServerGroup == ServerGroup && this->m_MuLoginUserData[i].m_bOffTrade != false &&
			 HWIDMatch(this->m_MuLoginUserData[i].m_HWID, szCheckHWID) == true )
		{
			dwCount++;
		}
	}

	LeaveCriticalSection(&this->critUserData);
	return dwCount < (DWORD)g_Config.HWIDConnectionLimit_OffPlayer_Group;
}

// 140068760
bool CLoginUserData::CheckHWIDLimit_OffPlayer_Local(WORD ServerCode, char * szHWID, DWORD dwMaxUse)
{
	DWORD dwCount = 0;
	char szCheckHWID[MAX_LOGIN_HWID_LEN + 1];

	// HWID of 40 bytes without terminator (see CopyHWID): the dump's lstrcmpi compared HWID + IP
	CopyHWID(szCheckHWID, szHWID);

	EnterCriticalSection(&this->critUserData);

	for ( int i = 0; i < MAX_LOGIN_USER; i++ )
	{
		if ( this->m_MuLoginUserData[i].m_ServerCode == ServerCode && HWIDMatch(this->m_MuLoginUserData[i].m_HWID, szCheckHWID) == true &&
			 this->m_MuLoginUserData[i].m_bOffTrade != false )
		{
			dwCount++;
		}
	}

	LeaveCriticalSection(&this->critUserData);
	return dwCount < dwMaxUse;
}

// 140068810
int CLoginUserData::SetVIPData(char * szAccountID, int VIPType, WORD wVipLevel, char * szDate, int Minutes)
{
	int UserIndex = this->MuLoginFindUser(szAccountID);

	if ( UserIndex == -1 )
	{
		return FALSE;
	}

	EnterCriticalSection(&this->critUserData);

	tagJOIN_SERVER_USER_DATA * lpUser = &this->m_MuLoginUserData[UserIndex];

	if ( VIPType == 0 )
	{
		lpUser->iPayCode = 5;
		lpUser->iUsedTime = 0;
		lpUser->wVipType = 0xFFFF;
		lpUser->dwPlayTime = 0;
		lpUser->dwCheckTime = GetTickCount64();
		memset(lpUser->szEndDays, 0, sizeof(lpUser->szEndDays));
	}
	else if ( VIPType == 1 )
	{
		lpUser->iPayCode = 4;
		lpUser->dwPlayTime = 0;
		lpUser->iUsedTime = 0;
		lpUser->wVipType = wVipLevel;
		lpUser->dwCheckTime = GetTickCount64();
		strncpy(lpUser->szEndDays, szDate, 4);
		strncpy(lpUser->szEndDays + 4, szDate + 5, 2);
		strncpy(lpUser->szEndDays + 6, szDate + 8, 2);
	}
	else if ( VIPType == 2 )
	{
		lpUser->iPayCode = 3;
		lpUser->iUsedTime = 0;
		lpUser->wVipType = wVipLevel;
		lpUser->dwPlayTime = Minutes;
		lpUser->dwCheckTime = GetTickCount64();
		memset(lpUser->szEndDays, 0, sizeof(lpUser->szEndDays));
	}
	else
	{
		LeaveCriticalSection(&this->critUserData);
		return FALSE;
	}

	LeaveCriticalSection(&this->critUserData);
	return TRUE;
}

// 14006CE40: "Connected Users: %d" of the status bar
int CLoginUserData::GetConnectedUserCount()
{
	int iCount = 0;

	for ( int i = 0; i < MAX_LOGIN_USER; i++ )
	{
		if ( this->m_MuLoginUserData[i].m_AccoundID[0] != 0 && this->m_MuLoginUserData[i].m_AccoundID[1] != 0 &&
			 this->m_MuLoginUserData[i].iUserNumber != -1 )
		{
			iCount++;
		}
	}

	return iCount;
}

//////////////////////////////////////////////////////////////////////
// CLoginServerProtocol
//////////////////////////////////////////////////////////////////////

// 1400689A0
CLoginServerProtocol::CLoginServerProtocol()
{
	InitializeCriticalSection(&this->userCheck);
	memset(this->m_szDBVersion, 0, sizeof(this->m_szDBVersion));
}

// 140068A30 (scalar deleting destructor), 140068A70
CLoginServerProtocol::~CLoginServerProtocol()
{
	DeleteCriticalSection(&this->userCheck);
}

// 140068AF0
void CLoginServerProtocol::InsertDataMuLog(char * ServerName, WORD ServerCode, char * AccountID, char * Ip, char * State, char * HWID)
{
	this->m_LogDB.ExecQuery("INSERT INTO ConnectionHistory (AccountID, ServerCode, ServerName, IP, Date, State, HWID) Values('%s', %d, '%s', '%s', GETDATE(), '%s', '%s')",
		SQL_ESCAPE(AccountID), ServerCode, SQL_ESCAPE(ServerName), SQL_ESCAPE(Ip), SQL_ESCAPE(State), SQL_ESCAPE(HWID));
}

// 140068B40
BOOL CLoginServerProtocol::Init()
{
	if ( g_Config.UseJoinServer == false )
	{
		return TRUE;
	}

	CQuery * lpQuery[6] = { &this->m_AccountDB, &this->m_DisconnectDB, &this->m_LogDB, &this->m_VIPDB, &this->m_ConfigDB, &this->m_LuaQueryDB };

	for ( int i = 0; i < 6; i++ )
	{
		if ( lpQuery[i]->Connect((LPTSTR)g_Config.AccountDB.c_str(), (LPTSTR)g_Config.User.c_str(), (LPTSTR)g_Config.Pass.c_str(), (LPSTR)g_Config.SQLServerName.c_str()) == FALSE )
		{
			if ( i < 4 )
			{
				g_Log.AddC(LOG_MAIN, RGB(0xFF, 0, 0), "[ERROR] - JOIN SERVER CANNOT CONNECT TO MSSQL");
			}
			else
			{
				g_Log.AddC(LOG_MAIN, RGB(0xFF, 0, 0), "[ERROR] - DATA SERVER CANNOT CONNECT TO MSSQL");
			}

			return FALSE;
		}
	}

	this->m_ConfigDB.ExecQuery("SELECT param_value FROM IGC_Config WHERE param_name = 'db_version'");
	this->m_ConfigDB.Fetch();
	this->m_ConfigDB.GetAsString("param_value", this->m_szDBVersion, sizeof(this->m_szDBVersion));
	this->m_ConfigDB.Close();

	// dump 140068E58..140068EB9: one database (CharacterDB == AccountDB, MuOnline schema): 2.5.1,
	// separated account database (Me_MuOnline schema): 2.5.0
	const char * szRequiredVersion = (g_Config.CharacterDB == g_Config.AccountDB) ? "2.5.1" : "2.5.0";

	if ( strcmp(szRequiredVersion, this->m_szDBVersion) != 0 )
	{
		char szTemp[1024];

		sprintf(szTemp, "%s Database or DataServer outdated. \nPlease run the update scripts from package or replace DataServer with proper version \nYour current DATABASE version = %s Required version is %s. IGC.Server Suite must be updated in full in order to work. Program will exit",
			g_Config.AccountDB.c_str(), this->m_szDBVersion, szRequiredVersion);

		g_Log.MsgBox(szTemp);
		ExitProcess(0);
	}

	this->m_ServerData.Init();
	this->m_UserData.Init();

	g_Log.AddC(LOG_MAIN, RGB(0x90, 0xEE, 0x90), "[SUCCESS] - JOIN SERVER CONNECT MSSQL SUCCESS");
	return TRUE;
}

// 140068FD0
void CLoginServerProtocol::ProtocolCore(int aIndex, BYTE HeadCode, LPBYTE aRecv, int iSize)
{
	switch ( HeadCode )
	{
		case 0x00:
			this->JoinServerLogin(aIndex, (SDHP_JOINSERVER_LOGIN *)aRecv);
			break;
		case 0x01:
			this->JGPAccountRequest(aIndex, (SDHP_IDPASS *)aRecv);
			break;
		case 0x02:
			this->GJPAccountFail(aIndex, (SDHP_JOINFAIL *)aRecv);
			break;
		case 0x04:
			this->GJPAccountBlock(aIndex, (SDHP_COMMAND_BLOCK *)aRecv);
			break;
		case 0x05:
			this->GJPUserClose(aIndex, (SDHP_USERCLOSE_ID *)aRecv);
			break;
		case 0x06:
			this->GCJoinBillCheckSend(aIndex, (SDHP_BILLSEARCH *)aRecv);
			break;
		case 0x30:
			this->LoveHeartEventRecv(aIndex, (SDHP_LOVEHEARTEVENT *)aRecv);
			break;
		case 0x31:
			this->LoveHeartCreateSend(aIndex, (SDHP_LOVEHEARTCREATE *)aRecv);
			break;
		case 0x7A:
			this->GJReqMapSvrMove(aIndex, (PMSG_REQ_MAPSVRMOVE *)aRecv);
			break;
		case 0x7B:
			this->GJReqMapSvrAuth(aIndex, (PMSG_REQ_MAPSVRAUTH *)aRecv);
			break;
		case 0x7C:
			this->GJNotifyMaxUserCount(aIndex, (PMSG_NOTIFY_MAXUSER *)aRecv);
			break;
		case 0x80:
			this->GJReqSetOffTrade(aIndex, (PMSG_SET_OFFTRADE *)aRecv);
			break;
		case 0x90:
			this->GJReqAverageConnWaitTime(aIndex);
			break;
		case 0xD3:
			this->GJReqVipAdd(aIndex, (ISHOP_VIP_BUY *)aRecv);
			break;
		case 0xEC:
			if ( aRecv[3] == 0x00 )
			{
				this->GJReqChannelList(aIndex, (PMSG_REQ_CHANNEL_LIST *)aRecv);
			}
			else if ( aRecv[3] == 0x01 )
			{
				this->GJReqChannelChange(aIndex, (PMSG_REQ_CHANNEL_CHANGE *)aRecv);
			}
			break;
		case 0xFC:
			this->GJReqLuaQuery(aIndex, (PMSG_REQ_JS_LUAQUERY *)aRecv);
			break;
		case 0xFD:
			this->GJReqAccountBanUpdate(aIndex, (PMSG_REQ_ACCOUNT_BAN_UPDATE *)aRecv);
			break;
		case 0xFE:
			this->WJKillUser(aIndex, (SDHP_USERCLOSE_ID *)aRecv);
			break;
		case 0xFF:	// server down: the server code comes in iSize
			this->DisconnectServer((WORD)iSize);
			break;
	}
}

// S22 IGC.DataServer_dump.exe sub_140069210, with CLoginServerData::MuLoginAddServer sub_140067570.
// Local correction serializes the duplicate-code reservation and its registry metadata as one publication; the outer success log and reply remain outside scriti. MuLoginAddServer retains its existing duplicate-error log under the registry lock.
void CLoginServerProtocol::JoinServerLogin(int aIndex, SDHP_JOINSERVER_LOGIN * lpMsg)
{
	SDHP_JOINSERVER_LOGIN_RESULT pMsg{};
	PHeadSetB((LPBYTE)&pMsg, 0x00, sizeof(pMsg));
	pMsg.Result = 1;

	EnterCriticalSection(&scriti);

	BOOL bAdded = this->m_ServerData.MuLoginAddServer(aIndex, lpMsg->ServerName, lpMsg->ServerCode, lpMsg->Port, lpMsg->ServerVIP, lpMsg->btType,
		lpMsg->IPLimitGeneral, lpMsg->IPLimitOffPlayer, lpMsg->HWIDLimitGeneral, lpMsg->HWIDLimitOffPlayer);

	if (bAdded == TRUE)
	{
		tagSERVER_ENGINE* lpServer = g_ServerMng.GetServer(aIndex);
		lpServer->m_State = SS_LOGGED;
		lpServer->m_ServerCode = lpMsg->ServerCode;
		lpServer->m_ServerKind = (BYTE)lpMsg->ServerType;
	}

	LeaveCriticalSection(&scriti);

	if (bAdded == TRUE)
	{
		g_Log.Add(LOG_MAIN, "[Join Server] GameServer %s connected %s, PORT: %d, Code: %d, VIP: %d IP Limit (General: %d, OffPlayer: %d)",
			GetServerKindName(lpMsg->ServerType), lpMsg->ServerName, lpMsg->Port, lpMsg->ServerCode, lpMsg->ServerVIP, lpMsg->IPLimitGeneral, lpMsg->IPLimitOffPlayer);
	}
	else
	{
		pMsg.Result = 0;
	}

	DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
}

// 140069400
// S22 IGC.DataServer_dump.exe sub_140069400: authentication, limits and account reservation.
// Local corrections: SQL execution/fetch failure cannot authenticate; the success reply owns its stored reservation identifier.
void CLoginServerProtocol::JGPAccountRequest(int aIndex, SDHP_IDPASS * aRecv)
{
	SDHP_IDPASSRESULT pResult;

	memset(&pResult, 0, sizeof(pResult));
	PHeadSetB((LPBYTE)&pResult, 0x01, sizeof(pResult));

	char szAccountID[11] = { 0 };
	char szPass[21] = { 0 };
	char szIp[16] = { 0 };

	BuxConvert(aRecv->Id, 10);
	BuxConvert(aRecv->Pass, 20);
	memcpy(szAccountID, aRecv->Id, 10);
	memcpy(szPass, aRecv->Pass, 20);
	memcpy(pResult.Id, aRecv->Id, 10);
	memcpy(szIp, aRecv->IpAddress, 15);
	pResult.Number = aRecv->Number;

	// the dump uses aRecv->HWID (40 bytes, IpAddress follows) as a string in the ban query, the logs, the limits,
	// MuLoginAddUser and ConnectionHistory: terminated copy (see CopyHWID)
	char szHWID[MAX_LOGIN_HWID_LEN + 1];

	CopyHWID(szHWID, aRecv->HWID);

	if ( SQLSyntexCheck(szAccountID) == FALSE || SQLSyntexCheck(szPass) == FALSE ||
		 SpaceSyntexCheck(szAccountID) == FALSE || SpaceSyntexCheck(szPass) == FALSE ||
		 QuoteSpaceSyntexCheck(szAccountID) == FALSE || QuoteSpaceSyntexCheck(szPass) == FALSE ||
		 PercentSyntaxCheck(szAccountID) == FALSE )
	{
		pResult.result = 2;
		DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		return;
	}

	BOOL bErrorFlag = FALSE;
	int BlocCode = 0;
	WORD wServerCode = g_ServerMng.GetServer(aIndex)->m_ServerCode;

	EnterCriticalSection(&this->userCheck);

	if ( SpaceSyntexCheck(szAccountID) != TRUE )
	{
		LeaveCriticalSection(&this->userCheck);
		DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		return;
	}

	pResult.result = 1;

	if ( this->m_AccountDB.ExecQuery("SELECT * FROM MEMB_INFO WHERE memb___id='%s'", SQL_ESCAPE(szAccountID)) == TRUE )
	{
		SQLRETURN sqlAccountResult = this->m_AccountDB.Fetch();

		if (sqlAccountResult == SQL_NO_DATA)
		{
			pResult.result = 2;
			bErrorFlag = TRUE;
			g_Log.Add(LOG_MAIN, "[MeMuOnline] Account doesn't exist - ID : %s", szAccountID);
		}

		else if (sqlAccountResult != SQL_SUCCESS && sqlAccountResult != SQL_SUCCESS_WITH_INFO)
		{
			pResult.result = 4;
			bErrorFlag = TRUE;
			g_Log.Add(LOG_MAIN, "[AccountDB] Account lookup failed - ID : %s", szAccountID);
		}

		if (bErrorFlag == FALSE && (g_Config.IsMuArwen != 0 || g_Config.IsCao4ni != 0) && (int)this->m_AccountDB.GetAsInteger("ServerCode") != g_Config.MAServerCode )
		{
			pResult.result = 2;
			bErrorFlag = TRUE;
			g_Log.Add(LOG_MAIN, "[MeMuOnline] Account doesnt belong to server code %d - ID : %s", g_Config.MAServerCode, szAccountID);
		}
		else if ( bErrorFlag == FALSE )
		{
			pResult.UserNumber = g_iJSLoginUserNumber++;
			pResult.DBNumber = this->m_AccountDB.GetAsInteger("memb_guid");
			memcpy(pResult.JoominNumber, aRecv->Pass, sizeof(pResult.JoominNumber));
			BlocCode = this->m_AccountDB.GetAsInteger("bloc_code");

			if ( g_Config.PasswordEncryptType == PWENC_NONE )
			{
				char szPassword[21] = { 0 };

				this->m_AccountDB.GetAsString("memb__pwd", szPassword, 20);

				if ( lstrcmp(szPass, szPassword) != 0 )
				{
					pResult.result = 0;
					bErrorFlag = TRUE;
					g_Log.Add(LOG_MAIN, "[MeMuOnline] Wrong Password - ID : %s", szAccountID);
				}
			}
			else
			{
				this->m_AccountDB.Close();

				if ( g_Config.PasswordEncryptType == PWENC_WZMD5 )
				{
					BYTE btBinaryPass[32] = { 0 };
					char szTemp[100];

					wsprintf(szTemp, "SELECT memb__pwd from MEMB_INFO where memb___id='%s'", SQL_ESCAPE(szAccountID));

					if ( this->m_AccountDB.GetAsBinary(szTemp, btBinaryPass, sizeof(btBinaryPass)) < 0 )
					{
						bErrorFlag = TRUE;
						pResult.result = 0;
						g_Log.Add(LOG_MAIN, "[AccountDB] Password field is blank - ID : %s", szAccountID);
					}

					DWORD dwAccKey = this->m_UserData.MakeAccountKey(szAccountID);
					WZMD5 pMD5Hash;

					if ( pMD5Hash.WZMD5_CheckValue(szPass, (char*)btBinaryPass, dwAccKey) == false )
					{
						pResult.result = 0;
						bErrorFlag = TRUE;
						g_Log.Add(LOG_MAIN, "[MeMuOnline] Wrong Password - ID : %s", szAccountID);
					}
				}
				else if ( g_Config.PasswordEncryptType == PWENC_MD5 )
				{
					char szTemp[100];
					char szPassword[33] = { 0 };

					wsprintf(szTemp, "SELECT memb__pwd from MEMB_INFO where memb___id='%s'", SQL_ESCAPE(szAccountID));

					this->m_AccountDB.ExecQuery("%s", szTemp);	// the dump passes szTemp as the format: a % of the account ID was read as a conversion
					this->m_AccountDB.Fetch();
					this->m_AccountDB.GetAsString("memb__pwd", szPassword, 32);

					if ( strlen(szPassword) == 0 )
					{
						bErrorFlag = TRUE;
						pResult.result = 0;
						g_Log.Add(LOG_MAIN, "[AccountDB] Password field is blank - ID : %s", szAccountID);
					}

					if ( md5(std::string(szPass)).compare(std::string(szPassword)) != 0 )
					{
						pResult.result = 0;
						bErrorFlag = TRUE;
						g_Log.Add(LOG_MAIN, "[AccountDB] Wrong Password - ID : %s", szAccountID);
					}
				}
				else if ( g_Config.PasswordEncryptType == PWENC_SHA256 )
				{
					BYTE btBinaryPass[32] = { 0 };
					char szTemp[100];

					wsprintf(szTemp, "SELECT memb__pwd from MEMB_INFO where memb___id='%s'", SQL_ESCAPE(szAccountID));
					this->m_AccountDB.GetAsBinary(szTemp, btBinaryPass, sizeof(btBinaryPass));

					if ( strlen(szPass) == 0 )
					{
						bErrorFlag = TRUE;
						pResult.result = 0;
						g_Log.Add(LOG_MAIN, "[AccountDB] Password field is blank - ID : %s", szAccountID);
					}

					// SHA-256 of password + account + PasswordEncryptSalt (Crypto++ 14006D6C0)
					std::string strData = szPass;
					strData += szAccountID;
					strData += g_Config.PasswordEncryptSalt;

					BYTE btDigest[CryptoPP::SHA256::DIGESTSIZE];
					CryptoPP::SHA256 Hash;

					Hash.Update((const unsigned char *)strData.data(), strData.size());
					Hash.TruncatedFinal(btDigest, Hash.DigestSize());

					if ( memcmp(btBinaryPass, btDigest, 32) != 0 )
					{
						pResult.result = 0;
						bErrorFlag = TRUE;
						g_Log.Add(LOG_MAIN, "[AccountDB] Wrong Password - ID : %s", szAccountID);
					}
				}
			}
		}

		this->m_AccountDB.Close();

		if ( g_Config.AccountVerifyEnable == true )
		{
			this->m_AccountDB.ExecQuery("SELECT %s FROM %s WHERE %s = '%s'", g_Config.AccountVerifyEmailCheckColumn.c_str(),
				g_Config.AccountVerifyEmailTable.c_str(), g_Config.AccountVerifyEmailAccNameColumn.c_str(), SQL_ESCAPE(szAccountID));
			this->m_AccountDB.Fetch();

			int iVerified = this->m_AccountDB.GetAsInteger((LPTSTR)g_Config.AccountVerifyEmailCheckColumn.c_str());

			this->m_AccountDB.Close();

			if ( iVerified == 0 )
			{
				pResult.result = 0xF1;
				bErrorFlag = TRUE;
				g_Log.Add(LOG_MAIN, "[MeMuOnline] Account e-mail not verified - ID : %s", szAccountID);
			}
		}

		if ( bErrorFlag == FALSE )
		{
			int iServerIndex = this->m_ServerData.MuLoginFindServer(wServerCode);
			tagJOIN_SERVER_SERVER_DATA * lpServer = (iServerIndex != -1) ? this->m_ServerData.GetServer(iServerIndex) : GetEmptyServerData();

			if ( lpServer->m_VipServer >= 0 )
			{
				this->m_AccountDB.ExecQuery("EXEC VIPSystem_CheckAccount '%s'", SQL_ESCAPE(szAccountID));
				this->m_AccountDB.Fetch();

				int VIP = this->m_AccountDB.GetAsInteger("Result");
				int Type = this->m_AccountDB.GetAsInteger("Type");

				this->m_AccountDB.Close();

				if ( VIP == 0 )
				{
					pResult.result = 0x40;
					bErrorFlag = TRUE;
					g_Log.Add(LOG_MAIN, "[MeMuOnline] Account is not a VIP - ID : %s", szAccountID);
				}
				else if ( g_Config.AcceptOnlyExactVIPLevel == true && lpServer->m_VipServer != Type )
				{
					pResult.result = 0x40;
					bErrorFlag = TRUE;
					g_Log.Add(LOG_MAIN, "[MeMuOnline] Account VIP Type does not match server VIP type - ID : %s", szAccountID);
				}
				else if ( Type < lpServer->m_VipServer )
				{
					pResult.result = 0x40;
					bErrorFlag = TRUE;
					g_Log.Add(LOG_MAIN, "[MeMuOnline] Account has too low VIP level - ID : %s", szAccountID);
				}
			}
		}

		if ( bErrorFlag == FALSE )
		{
			this->m_AccountDB.ExecQuery("SELECT * FROM IGC_MachineID_Banned WHERE HWID = '%s'", SQL_ESCAPE(szHWID));

			SQLRETURN sqlRet = this->m_AccountDB.Fetch();

			if ( sqlRet == SQL_SUCCESS || sqlRet == SQL_SUCCESS_WITH_INFO )
			{
				bErrorFlag = TRUE;
				pResult.result = 5;
				g_Log.Add(LOG_MAIN, "[MeMuOnline] MachineID banned: %s", szHWID);
			}

			this->m_AccountDB.Close();
		}

		if ( bErrorFlag == FALSE && g_Config.IsUseDBConnectMember != 0 && aRecv->btConnectMemberCheck != 0 )
		{
			this->m_AccountDB.ExecQuery("SELECT * FROM ConnectMemberDB WHERE AccountID = '%s' AND GSCode = %d", SQL_ESCAPE(szAccountID), wServerCode);

			if ( this->m_AccountDB.Fetch() == SQL_NO_DATA )
			{
				pResult.result = 0x40;
				bErrorFlag = TRUE;
				g_Log.Add(LOG_MAIN, "[MeMuOnline] ConnectMemberDB User not allowed to enter GS code %d: %s", wServerCode, szAccountID);
			}

			this->m_AccountDB.Close();
		}

		if ( bErrorFlag == FALSE )
		{
			this->m_AccountDB.ExecQuery("SELECT BanType, BanTimeConvert FROM IGC_AccountBan WHERE AccountID = '%s'", SQL_ESCAPE(szAccountID));

			SQLRETURN sqlRet = this->m_AccountDB.Fetch();

			if ( sqlRet == SQL_SUCCESS || sqlRet == SQL_SUCCESS_WITH_INFO )
			{
				BYTE btBanType = (BYTE)this->m_AccountDB.GetAsInteger("BanType");

				if ( btBanType == 0 )
				{
					__time64_t BanTime = this->m_AccountDB.GetAsInteger64("BanTimeConvert");

					if ( BanTime > _time64(NULL) )
					{
						struct tm BanTm;
						char szBanTime[128];

						_localtime64_s(&BanTm, &BanTime);

						if ( strftime(szBanTime, sizeof(szBanTime), "%Y-%m-%d %p%I:%M", &BanTm) == 0 )
						{
							szBanTime[0] = 0;
						}

						// 14006A51C: the dump copies the text through an ATL CStringA first; plain char keeps ATL out of the build
						pResult.result = 5;
						bErrorFlag = TRUE;
						g_Log.Add(LOG_MAIN, "[MeMuOnline] Account time-banned: %s [%s]", szAccountID, szBanTime);
					}
					else
					{
						this->m_AccountDB.Close();
						this->m_AccountDB.ExecQuery("DELETE FROM IGC_AccountBan WHERE AccountID = '%s'", SQL_ESCAPE(szAccountID));
					}
				}
				else if ( btBanType == 1 )
				{
					bErrorFlag = TRUE;
					pResult.result = 5;
					g_Log.Add(LOG_MAIN, "[MeMuOnline] Account permanently-banned: %s", szAccountID);
				}
			}

			this->m_AccountDB.Close();
		}
	}

	else
	{
		pResult.result = 4;
		bErrorFlag = TRUE;
		g_Log.Add(LOG_MAIN, "[AccountDB] Account query failed - ID : %s", szAccountID);
	}

	this->m_AccountDB.Close();

	if (bErrorFlag == TRUE)
	{
		LeaveCriticalSection(&this->userCheck);
		DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		return;
	}

	// Result15 is a successful login with item use blocked, as handled by GameServer sub_14063DED0.
	// It must pass password checks and reserve the account just like result1.
	if (BlocCode > 0 && BlocCode != 0x46)
	{
		if (BlocCode == 0x41)
		{
			pResult.result = 14;
		}
		else if (BlocCode == 0x49)
		{
			pResult.result = 17;
		}
		else
		{
			pResult.result = 5;
		}

		LeaveCriticalSection(&this->userCheck);
		DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
		return;
	}

	if (BlocCode == 0x46)
	{
		pResult.result = 15;
	}

	if ( pResult.result != 0 )
	{
		int iServerIndex = this->m_ServerData.MuLoginFindServer(wServerCode);
		tagJOIN_SERVER_SERVER_DATA * lpServer = (iServerIndex != -1) ? this->m_ServerData.GetServer(iServerIndex) : GetEmptyServerData();
		WORD wServerGroup = g_MapServerManager.GetMapSvrGroup(wServerCode);

		int iUserIndex = this->m_UserData.MuLoginFindUser(szAccountID);

		if ( iUserIndex != -1 && this->m_UserData.GetUser(iUserIndex)->m_bOffTrade != false )
		{
			this->GCUserKillSend(iUserIndex, 0);
		}

		if ( this->m_UserData.CheckAccountID(szAccountID) == TRUE || this->m_UserData.CheckDBNumber(pResult.DBNumber) == TRUE )
		{
			g_Log.Add(LOG_MAIN, "[MeMuOnline] Account already connected ID : %s", szAccountID);

			if ( iUserIndex != -1 && this->m_UserData.GetUser(iUserIndex)->m_bRequestMapSvrMove == true )
			{
				tagJOIN_SERVER_USER_DATA * lpUser = this->m_UserData.GetUser(iUserIndex);

				g_Log.Add(LOG_MAIN, "[MeMuOnline] Account %s is in a map server move (%d -> %d) for %I64u ms", szAccountID,
					lpUser->wCurMapSvrCode, lpUser->wDstMapSvrCode, GetTickCount64() - lpUser->dwMapSvrMoveTick);
			}

			this->JGOtherJoin(aIndex, szAccountID);
			pResult.result = 3;
			bErrorFlag = TRUE;
		}

		if ( this->m_UserData.CheckIPLimit_Local(wServerCode, aRecv->IpAddress, lpServer->m_wIPLimitGeneral, -1) == false )
		{
			g_Log.Add(LOG_MAIN, "[MeMuOnline] Machine IP Limit Reached (Local) (%d) ServerCode (%d) : Account:%s IP:%s",
				lpServer->m_wIPLimitGeneral, wServerCode, szAccountID, aRecv->IpAddress);
			this->JGOtherJoin(aIndex, szAccountID);
			pResult.result = 4;
			bErrorFlag = TRUE;
		}

		if ( this->m_UserData.CheckIPLimit_Group(wServerGroup, aRecv->IpAddress) == false )
		{
			g_Log.Add(LOG_MAIN, "[MeMuOnline] Machine IP Limit Reached (Group) (%d) MapSvrGroup (%d) : Account:%s IP:%s",
				g_Config.IPConnectionLimit_General_Group, wServerGroup, szAccountID, aRecv->IpAddress);
			this->JGOtherJoin(aIndex, szAccountID);
			pResult.result = 4;
			bErrorFlag = TRUE;
		}

		if ( this->m_UserData.CheckHWIDLimit_Local(wServerCode, szHWID, lpServer->m_wHWIDLimitGeneral, -1) == false )
		{
			g_Log.Add(LOG_MAIN, "[MeMuOnline] Machine ID Limit Reached (Local) (%d) ServerCode (%d) : Account:%s HWID:%s",
				lpServer->m_wHWIDLimitGeneral, wServerCode, szAccountID, szHWID);
			this->JGOtherJoin(aIndex, szAccountID);
			pResult.result = 4;
			bErrorFlag = TRUE;
		}

		if ( this->m_UserData.CheckHWIDLimit_Group(wServerGroup, szHWID) == false )
		{
			g_Log.Add(LOG_MAIN, "[MeMuOnline] Machine ID Limit Reached (Group) (%d) MapSvrGroup (%d) : Account:%s HWID:%s",
				g_Config.HWIDConnectionLimit_General_Group, wServerGroup, szAccountID, szHWID);
			this->JGOtherJoin(aIndex, szAccountID);
			pResult.result = 4;
			LeaveCriticalSection(&this->userCheck);
			DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
			return;
		}

		if ( bErrorFlag == TRUE )
		{
			LeaveCriticalSection(&this->userCheck);
			DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
			return;
		}
	}

	int iResult = this->m_UserData.MuLoginAddUser(wServerCode, g_MapServerManager.GetMapSvrGroup(wServerCode), szAccountID,
		aRecv->Number, aRecv->IpAddress, szHWID, pResult.DBNumber);

	if ( iResult == FALSE )
	{
		pResult.result = 4;
	}
	else if ( iResult == 2 )
	{
		pResult.result = 3;
	}
	else
	{
		EnterCriticalSection(&this->m_UserData.critUserData);

		int iUserIndex = this->m_UserData.MuLoginFindUser(szAccountID);

		if (iUserIndex == -1)
		{
			pResult.result = 4;
			LeaveCriticalSection(&this->m_UserData.critUserData);
			LeaveCriticalSection(&this->userCheck);
			DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
			return;
		}

		tagJOIN_SERVER_USER_DATA * lpUser = this->m_UserData.GetUser(iUserIndex);

		// Local correction: return the identity actually stored by MuLoginAddUser, not the separate attempted-login counter.
		pResult.UserNumber = lpUser->iUserNumber;
		LeaveCriticalSection(&this->m_UserData.critUserData);

		int iServerIndex = this->m_ServerData.MuLoginFindServer(wServerCode);
		char * szServerName = (iServerIndex != -1) ? this->m_ServerData.GetServer(iServerIndex)->m_szServerName : GetEmptyServerData()->m_szServerName;

		this->InsertDataMuLog(szServerName, wServerCode, szAccountID, aRecv->IpAddress, "Connect", szHWID);
		this->m_AccountDB.ExecQuery("EXEC WZ_CONNECT_MEMB '%s','%s','%s'", SQL_ESCAPE(szAccountID), SQL_ESCAPE(szServerName), SQL_ESCAPE(szIp));
	}

	LeaveCriticalSection(&this->userCheck);
	DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
}

// 14006ACE0
// S22 IGC.DataServer_dump.exe sub_14006ACE0: release a failed GS login.
// Local correction: the GS/code/index and both existing identifiers must still own the reservation under its locks.
void CLoginServerProtocol::GJPAccountFail(int aIndex, SDHP_JOINFAIL * lpMsg)
{
	char szAccountID[11]{};
	char szIp[17]{};

	memcpy(szAccountID, lpMsg->Id, MAX_ACCOUNT_LEN);
	WORD wServerCode = g_ServerMng.GetServer(aIndex)->m_ServerCode;

	EnterCriticalSection(&this->userCheck);
	EnterCriticalSection(&this->m_UserData.critUserData);

	int iUserIndex = this->m_UserData.MuLoginFindUser(szAccountID);

	if (iUserIndex == -1)
	{
		LeaveCriticalSection(&this->m_UserData.critUserData);
		LeaveCriticalSection(&this->userCheck);
		return;
	}

	tagJOIN_SERVER_USER_DATA * lpUser = this->m_UserData.GetUser(iUserIndex);

	if (lpUser->m_ServerCode != wServerCode || lpUser->iIndex != lpMsg->Number || lpUser->iDBNumber != lpMsg->DBNumber || lpUser->iUserNumber != lpMsg->UserNumber)
	{
		LeaveCriticalSection(&this->m_UserData.critUserData);
		LeaveCriticalSection(&this->userCheck);
		return;
	}

	memcpy(szIp, lpUser->m_Ip, sizeof(szIp) - 1);
	this->m_UserData.MuLoginDeleteUser(szAccountID);
	LeaveCriticalSection(&this->m_UserData.critUserData);

	int iServerIndex = this->m_ServerData.MuLoginFindServer(wServerCode);
	char * szServerName = (iServerIndex != -1) ? this->m_ServerData.GetServer(iServerIndex)->m_szServerName : GetEmptyServerData()->m_szServerName;

	this->InsertDataMuLog(szServerName, wServerCode, szAccountID, szIp, "Login Fail", "N/A");
	this->m_AccountDB.ExecQuery("EXEC WZ_DISCONNECT_MEMB '%s'", SQL_ESCAPE(szAccountID));

	LeaveCriticalSection(&this->userCheck);
}

// 14006AE00
void CLoginServerProtocol::GJPAccountBlock(int aIndex, SDHP_COMMAND_BLOCK * aRecv)
{
	char szAccountID[11] = { 0 };

	memcpy(szAccountID, aRecv->Id, 10);
	this->m_UserData.MuLoginDeleteUser(szAccountID);
	this->m_AccountDB.ExecQuery("UPDATE MEMB_INFO SET bloc_code = 1 WHERE memb___id = '%s'", SQL_ESCAPE(szAccountID));
}

// 14006AE70
void CLoginServerProtocol::GJPUserClose(int aIndex, SDHP_USERCLOSE_ID * aRecv)
{
	char szAccountID[11] = { 0 };

	memcpy(szAccountID, aRecv->szId, 10);

	int UserIndex = this->m_UserData.MuLoginFindUser(szAccountID);

	if ( UserIndex == -1 )
	{
		return;
	}

	WORD wServerCode = g_ServerMng.GetServer(aIndex)->m_ServerCode;
	int iServerIndex = this->m_ServerData.MuLoginFindServer(wServerCode);
	char * szServerName = (iServerIndex != -1) ? this->m_ServerData.GetServer(iServerIndex)->m_szServerName : GetEmptyServerData()->m_szServerName;

	this->InsertDataMuLog(szServerName, wServerCode, szAccountID, this->m_UserData.GetUser(UserIndex)->m_Ip, "Disconnect", "N/A");
	this->m_UserData.MuLoginDeleteUser(szAccountID);
	this->m_AccountDB.ExecQuery("EXEC WZ_DISCONNECT_MEMB '%s'", SQL_ESCAPE(szAccountID));
}

// 14006AF90: JG 0x07 to the GameServer of the user
void CLoginServerProtocol::GCUserKillSend(int MuLoginIndex, int iReason)
{
	SDHP_BILLKILLUSER pMsg;
	tagJOIN_SERVER_USER_DATA * lpUser = this->m_UserData.GetUser(MuLoginIndex);

	memset(&pMsg, 0, sizeof(pMsg));
	pMsg.h.c = 0xC1;
	pMsg.h.size = sizeof(pMsg);
	pMsg.h.headcode = 0x07;
	memcpy(pMsg.Id, lpUser->m_AccoundID, sizeof(pMsg.Id));
	pMsg.Number = (short)lpUser->iIndex;

	int iServerIndex = this->m_ServerData.MuLoginFindServer(lpUser->m_ServerCode);

	if ( iServerIndex == -1 )
	{
		return;
	}

	int aIndex = this->m_ServerData.GetServer(iServerIndex)->m_ServerIndex;

	if ( aIndex < 0 || aIndex > MAX_SERVER - 1 )
	{
		return;
	}

	pMsg.ForceDisconnect = iReason;
	DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// Common part of 14006B040 / 14006B260: VIPSystem_CheckAccount, VIP data of the user and JG 0x06
void CLoginServerProtocol::SendBillCheck(CQuery & Query, int aIndex, char * szAccountID, short Number)
{
	SDHP_BILLSEARCH_RESULT pResult;
	char szDate[20] = { 0 };
	int VIPType = 0;

	memset(&pResult, 0, sizeof(pResult));
	PHeadSetB((LPBYTE)&pResult, 0x06, sizeof(pResult));
	pResult.cCertifyType = 0;
	pResult.PayCode = 5;
	pResult.wVipType = 0;
	pResult.EndTime = 0;

	Query.ExecQuery("EXEC VIPSystem_CheckAccount '%s'", SQL_ESCAPE(szAccountID));

	if ( Query.Fetch() != SQL_NO_DATA )
	{
		VIPType = Query.GetAsInteger("Result");
		pResult.wVipType = (WORD)Query.GetAsInteger("Type");
		this->m_UserData.MuLoginFindUser(szAccountID);

		if ( VIPType == 1 )
		{
			pResult.cCertifyType = 0;
			pResult.PayCode = 4;

			Query.GetAsString("DateTime", szDate, 20);

			strncpy(pResult.EndsDays, szDate, 4);
			strncpy(pResult.EndsDays + 4, szDate + 5, 2);
			strncpy(pResult.EndsDays + 6, szDate + 8, 2);

			this->m_UserData.SetVIPData(szAccountID, VIPType, pResult.wVipType, szDate, 0);
		}
		else if ( VIPType == 2 )
		{
			int Minutes = Query.GetAsInteger("Minutes");

			pResult.EndTime = Minutes;
			pResult.cCertifyType = 0;
			pResult.PayCode = 3;

			this->m_UserData.SetVIPData(szAccountID, VIPType, pResult.wVipType, NULL, Minutes);
		}
		else
		{
			pResult.cCertifyType = 0;
			pResult.PayCode = 5;
			pResult.wVipType = 0;

			this->m_UserData.SetVIPData(szAccountID, VIPType, 0, NULL, 0);
		}
	}
	else
	{
		this->m_UserData.SetVIPData(szAccountID, VIPType, 0, NULL, 0);
	}

	Query.Close();

	pResult.Number = Number;
	memcpy(pResult.Id, szAccountID, sizeof(pResult.Id));

	DataSend(aIndex, (LPBYTE)&pResult, sizeof(pResult));
}

// 14006B040
void CLoginServerProtocol::GCJoinBillCheckSend(int aIndex, SDHP_BILLSEARCH * aRecv)
{
	char szAccountID[11] = { 0 };

	memcpy(szAccountID, aRecv->Id, 10);
	this->SendBillCheck(this->m_AccountDB, aIndex, szAccountID, aRecv->Number);
}

// 14006B260 (VIP timer: the user became VIP / changed of VIP type)
void CLoginServerProtocol::GCJoinBillCheckSend(int aIndex, char * szAccountID, short Number)
{
	char szID[11] = { 0 };

	memcpy(szID, szAccountID, 10);
	this->SendBillCheck(this->m_VIPDB, aIndex, szID, Number);
}

// 14006B460
void CLoginServerProtocol::JGOtherJoin(int aIndex, char * szAccountID)
{
	SDHP_OTHERJOINMSG pMsg;

	PHeadSetB((LPBYTE)&pMsg, 0x08, sizeof(pMsg));
	memcpy(pMsg.AccountID, szAccountID, sizeof(pMsg.AccountID));

	DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
}

// 14006B4C0
void CLoginServerProtocol::LoveHeartEventRecv(int aIndex, SDHP_LOVEHEARTEVENT * aRecv)
{
	char szAccountID[11] = { 0 };
	char szName[11] = { 0 };
	DWORD dwHeartCount = 0;
	SDHP_LOVEHEARTEVENT_RESULT pResult;

	memcpy(szAccountID, aRecv->Account, 10);
	memcpy(szName, aRecv->Name, 10);

	memset(&pResult, 0, sizeof(pResult));
	PHeadSetB((LPBYTE)&pResult, 0x30, sizeof(pResult));
	pResult.Result = 0;
	memcpy(pResult.Name, aRecv->Name, sizeof(pResult.Name));

	if ( this->m_AccountDB.ExecQuery("SELECT heart_count FROM LoveHeartCount WHERE Number=0") == TRUE )
	{
		if ( this->m_AccountDB.Fetch() == SQL_NO_DATA )
		{
			this->m_AccountDB.Close();
			this->m_AccountDB.ExecQuery("UPDATE LoveHeartCount SET heart_count=0 WHERE Number=0");
			this->m_AccountDB.Close();
			dwHeartCount = 1;
			goto UPDATE_COUNT;
		}

		dwHeartCount = this->m_AccountDB.GetAsInteger("heart_count");
	}

	this->m_AccountDB.Close();
	dwHeartCount++;

	if ( dwHeartCount > 217000 )
	{
		this->m_AccountDB.ExecQuery("UPDATE LoveHeartCount SET heart_count=0 WHERE Number=0");
		this->m_AccountDB.Close();
	}

UPDATE_COUNT:
	this->m_AccountDB.ExecQuery("UPDATE LoveHeartCount SET heart_count= %d where Number=0", dwHeartCount);

	WORD wServerCode = g_ServerMng.GetServer(aIndex)->m_ServerCode;
	int iServerIndex = this->m_ServerData.MuLoginFindServer(wServerCode);
	char * szServerName = (iServerIndex != -1) ? this->m_ServerData.GetServer(iServerIndex)->m_szServerName : GetEmptyServerData()->m_szServerName;

	this->m_AccountDB.ExecQuery("INSERT INTO LoveHeartAll ( Number, Id, Server, Name ) Values (%d, '%s','%s','%s')",
		dwHeartCount, SQL_ESCAPE(szAccountID), SQL_ESCAPE(szServerName), SQL_ESCAPE(szName));

	int iIndex = this->m_UserData.MuLoginFindUser(szAccountID);

	if ( iIndex >= 0 && (rand() % 217000) == iIndex )
	{
		this->m_AccountDB.ExecQuery("INSERT INTO LoveHeart ( Number, Id, Server, Name ) Values (%d, '%s','%s','%s')",
			dwHeartCount, SQL_ESCAPE(szAccountID), SQL_ESCAPE(szServerName), SQL_ESCAPE(szName));
		pResult.Result = 1;

		g_Log.AddC(LOG_MAIN, RGB(0xFF, 0, 0), "[AccountDB] [LOVE HEART] Event Winner : %s:%s - Server : %s", szAccountID, szName, szServerName);
	}

	pResult.Number = dwHeartCount;
	DataSend(aIndex, (LPBYTE)&pResult, sizeof(pResult));
}

// 14006B770
void CLoginServerProtocol::LoveHeartCreateSend(int aIndex, SDHP_LOVEHEARTCREATE * aRecv)
{
	this->m_AccountDB.ExecQuery("UPDATE LoveHeartCount SET heart_count=heart_count+1  where Number=1");
}

// 14006B790
void CLoginServerProtocol::GJReqMapSvrMove(int aIndex, PMSG_REQ_MAPSVRMOVE * aRecv)
{
	char szAccoundID[11] = { 0 };
	int fResult = 0;

	memcpy(szAccoundID, aRecv->szAccountID, 10);

	int iAccountLen = lstrlen(szAccoundID);
	int iOldServerIndex = this->m_ServerData.MuLoginFindServer(aRecv->wCurMapSvrCode);
	int iNewServerIndex = this->m_ServerData.MuLoginFindServer(aRecv->wDstMapSvrCode);

	PMSG_ANS_MAPSVRMOVE pResult;

	memset(&pResult, 0, sizeof(pResult));
	PHeadSetB((LPBYTE)&pResult, 0x7A, sizeof(pResult));

	pResult.iIndex = aRecv->iIndex;
	memcpy(pResult.szAccountID, aRecv->szAccountID, 10);
	memcpy(pResult.szCharName, aRecv->szCharName, 10);
	pResult.btX = aRecv->btX;
	pResult.btY = aRecv->btY;
	pResult.btMoveType = aRecv->btMoveType;
	pResult.wMapNumber = aRecv->wMapNumber;
	pResult.wMapSvrMoveData = aRecv->wMapSvrMoveData;
	pResult.wCurMapSvrCode = aRecv->wCurMapSvrCode;
	pResult.wDstMapSvrCode = aRecv->wDstMapSvrCode;
	pResult.iJoinAuthCode1 = (int)GetTickCount64();
	pResult.iJoinAuthCode2 = rand() % 10000 + (int)GetTickCount64();
	pResult.iJoinAuthCode3 = rand() % 777 + (int)GetTickCount64();
	pResult.iJoinAuthCode4 = rand() % 8911 + (int)GetTickCount64();
	memcpy(pResult.btSessionData, aRecv->btSessionData, sizeof(pResult.btSessionData));

	if ( iOldServerIndex == -1 || iNewServerIndex == -1 )
	{
		fResult = 2;
		g_Log.Add(LOG_MAIN, "[JoinServer] GJReqMapSvrMove() -> ServerIndex = -1 ( cur:%d | dest: %d) Account:(%s)",
			aRecv->wCurMapSvrCode, aRecv->wDstMapSvrCode, aRecv->szAccountID);
	}
	else if ( this->m_ServerData.GetServer(iNewServerIndex)->m_wCurrentUser >= this->m_ServerData.GetServer(iNewServerIndex)->m_wMaxUser )
	{
		fResult = 3;
		g_Log.Add(LOG_MAIN, "[JoinServer] GJReqMapSvrMove -> Server(%d) UserLimit reached (cur:%d | max:%d)", aRecv->wDstMapSvrCode,
			this->m_ServerData.GetServer(iNewServerIndex)->m_wCurrentUser, this->m_ServerData.GetServer(iNewServerIndex)->m_wMaxUser);
	}
	else
	{
		tagJOIN_SERVER_SERVER_DATA * lpNewServer = this->m_ServerData.GetServer(iNewServerIndex);

		EnterCriticalSection(&this->m_UserData.critUserData);

		int iUserIndex = this->m_UserData.MuLoginFindUser(szAccoundID);

		if ( iUserIndex == -1 )
		{
			fResult = 1;
			g_Log.Add(LOG_MAIN, "[JoinServer] GJReqMapSvrMove -> iUserIndex == -1 (%s)(%s)", aRecv->szAccountID, aRecv->szCharName);
		}
		else
		{
			tagJOIN_SERVER_USER_DATA * lpUser = this->m_UserData.GetUser(iUserIndex);

			if ( lpUser->m_bOffTrade != false )
			{
				fResult = 1;
				g_Log.Add(LOG_MAIN, "[JoinServer] GJReqMapSvrMove -> m_bOffTrade == true (%s)(%s)", aRecv->szAccountID, aRecv->szCharName);
			}
			else if ( this->m_UserData.CheckIPLimit_Local(aRecv->wDstMapSvrCode, lpUser->m_Ip, lpNewServer->m_wIPLimitGeneral, iUserIndex) == false )
			{
				fResult = 3;
				g_Log.Add(LOG_MAIN, "[JoinServer] GJReqMapSvrMove -> Server(%d) IP limit reached (max:%d)", aRecv->wDstMapSvrCode, lpNewServer->m_wIPLimitGeneral);
			}
			else if ( this->m_UserData.CheckHWIDLimit_Local(aRecv->wDstMapSvrCode, lpUser->m_HWID, lpNewServer->m_wHWIDLimitGeneral, iUserIndex) == false )
			{
				fResult = 3;
				g_Log.Add(LOG_MAIN, "[JoinServer] GJReqMapSvrMove -> Server(%d) HWID limit reached (max:%d)", aRecv->wDstMapSvrCode, lpNewServer->m_wHWIDLimitGeneral);
			}
			else if ( lpUser->m_bRequestMapSvrMove == true )
			{
				fResult = 4;
				g_Log.Add(LOG_MAIN, "[JoinServer] GJReqMapSvrMove -> bIsReqMapSvrMove == TRUE (%s)(%s)", aRecv->szAccountID, aRecv->szCharName);
			}
			else
			{
				lpUser->m_bRequestMapSvrMove = true;
				lpUser->dwMapSvrMoveTick = GetTickCount64();
				lpUser->wCurMapSvrCode = aRecv->wCurMapSvrCode;
				lpUser->wDstMapSvrCode = aRecv->wDstMapSvrCode;
				lpUser->wMapSvrMoveData = aRecv->wMapSvrMoveData;
				lpUser->wMapNumber = aRecv->wMapNumber;
				lpUser->btX = aRecv->btX;
				lpUser->btY = aRecv->btY;
				lpUser->wChannelMoveArea = aRecv->wChannelMoveArea;
				lpUser->btChannelMoveX = aRecv->btChannelMoveX;
				lpUser->btChannelMoveY = aRecv->btChannelMoveY;
				lpUser->iChannelMoveData = aRecv->iChannelMoveData;
				lpUser->iJoinAuthCode[0] = pResult.iJoinAuthCode1;
				lpUser->iJoinAuthCode[1] = pResult.iJoinAuthCode2;
				lpUser->iJoinAuthCode[2] = pResult.iJoinAuthCode3;
				lpUser->iJoinAuthCode[3] = pResult.iJoinAuthCode4;
				lpUser->btSecurityLock = aRecv->btSecurityLock;
				lpUser->dwSecurityCode = aRecv->dwSecurityCode;
				lpUser->btItemLockCheck = aRecv->btItemLockCheck;
				lpUser->dwItemLockCode = aRecv->dwItemLockCode;
				memcpy(lpUser->m_szPassword, aRecv->szPassword, sizeof(lpUser->m_szPassword));

				g_Log.Add(LOG_MAIN, "[JoinServer] GJReqMapSvrMove -> fResult == SUCCESS, (%s)(%s) dest:(%d) map(%d) A1(%d) A2(%d) A3(%d) A4(%d)",
					aRecv->szAccountID, aRecv->szCharName, aRecv->wDstMapSvrCode, aRecv->wMapNumber,
					pResult.iJoinAuthCode1, pResult.iJoinAuthCode2, pResult.iJoinAuthCode3, pResult.iJoinAuthCode4);

				fResult = (iAccountLen < 1) ? 1 : 0;
			}
		}

		LeaveCriticalSection(&this->m_UserData.critUserData);
	}

	pResult.iResult = fResult;
	DataSend(aIndex, (LPBYTE)&pResult, sizeof(pResult));
}

// 14006BD10
void CLoginServerProtocol::GJReqMapSvrAuth(int aIndex, PMSG_REQ_MAPSVRAUTH * aRecv)
{
	char szAccoundID[11] = { 0 };
	char * szReason = "";
	bool bDisconnect = false;
	int fResult;

	memcpy(szAccoundID, aRecv->szAccountID, 10);

	int iAccountLen = lstrlen(szAccoundID);
	fResult = (iAccountLen < 1) ? 1 : 0;

	PMSG_ANS_MAPSVRAUTH pResult;

	memset(&pResult, 0, sizeof(pResult));
	PHeadSetB((LPBYTE)&pResult, 0x7B, sizeof(pResult));
	memcpy(pResult.szAccountID, aRecv->szAccountID, 10);
	memcpy(pResult.szCharName, aRecv->szCharName, 10);
	memcpy(pResult.btSessionData, aRecv->btSessionData, sizeof(pResult.btSessionData));
	pResult.iIndex = aRecv->iIndex;

	EnterCriticalSection(&this->m_UserData.critUserData);

	if ( iAccountLen >= 1 )
	{
		int iUserIndex = this->m_UserData.MuLoginFindUser(szAccoundID);
		int iDstServerIndex = this->m_ServerData.MuLoginFindServer(aRecv->wDstMapSvrCode);

		if ( iUserIndex == -1 )
		{
			fResult = 1;
			szReason = "account not logged in";
		}
		else if ( iDstServerIndex == -1 )
		{
			fResult = 1;
			szReason = "destination server not found";
		}
		else
		{
			tagJOIN_SERVER_USER_DATA * lpUser = this->m_UserData.GetUser(iUserIndex);
			tagJOIN_SERVER_SERVER_DATA * lpDstServer = this->m_ServerData.GetServer(iDstServerIndex);

			if ( lpUser->m_bRequestMapSvrMove == false )
			{
				fResult = 4;
				szReason = "no map server move pending";
			}
			else if ( lpUser->m_bOffTrade != false )
			{
				fResult = 4;
				szReason = "offline mode";
			}
			else if ( lpUser->wCurMapSvrCode > 1000 || lpUser->wDstMapSvrCode > 1000 )
			{
				fResult = 4;
				szReason = "server code out of range";
			}
			else if ( aRecv->wDstMapSvrCode != lpUser->wDstMapSvrCode )
			{
				fResult = 4;
				szReason = "different destination server";
			}
			else if ( this->m_UserData.CheckIPLimit_Local(aRecv->wDstMapSvrCode, lpUser->m_Ip, lpDstServer->m_wIPLimitGeneral, iUserIndex) == false )
			{
				fResult = 4;
				szReason = "IP limit reached";
				bDisconnect = true;
			}
			else if ( this->m_UserData.CheckHWIDLimit_Local(aRecv->wDstMapSvrCode, lpUser->m_HWID, lpDstServer->m_wHWIDLimitGeneral, iUserIndex) == false )
			{
				fResult = 4;
				szReason = "HWID limit reached";
				bDisconnect = true;
			}
			else if ( aRecv->iJoinAuthCode1 != lpUser->iJoinAuthCode[0] || aRecv->iJoinAuthCode2 != lpUser->iJoinAuthCode[1] ||
					  aRecv->iJoinAuthCode3 != lpUser->iJoinAuthCode[2] || aRecv->iJoinAuthCode4 != lpUser->iJoinAuthCode[3] )
			{
				fResult = 4;
				szReason = "wrong join auth code";
			}
			else
			{
				if ( this->m_AccountDB.ExecQuery("SELECT * FROM MEMB_INFO WHERE memb___id='%s'", SQL_ESCAPE(szAccoundID)) == FALSE )
				{
					fResult = 2;
				}

				SQLRETURN sqlRet = this->m_AccountDB.Fetch();

				if ( sqlRet == SQL_ERROR || sqlRet == SQL_NO_DATA )
				{
					this->m_AccountDB.Close();
					fResult = 2;
				}
				else
				{
					pResult.iDBNumber = this->m_AccountDB.GetAsInteger("memb_guid");
					pResult.btBlockCode = (BYTE)this->m_AccountDB.GetAsInteger("bloc_code");
					this->m_AccountDB.Close();

					memcpy(pResult.szPassword, lpUser->m_szPassword, sizeof(pResult.szPassword));
					memcpy(pResult.szHWID, lpUser->m_HWID, sizeof(pResult.szHWID));
					pResult.wPrevMapSvrCode = lpUser->wCurMapSvrCode;
					pResult.wMapSvrMoveData = lpUser->wMapSvrMoveData;
					pResult.wMapNumber = lpUser->wMapNumber;
					pResult.btX = lpUser->btX;
					pResult.btY = lpUser->btY;
					pResult.wChannelMoveArea = lpUser->wChannelMoveArea;
					pResult.btChannelMoveX = lpUser->btChannelMoveX;
					pResult.btChannelMoveY = lpUser->btChannelMoveY;
					pResult.iChannelMoveData = lpUser->iChannelMoveData;
					pResult.btSecurityLock = lpUser->btSecurityLock;
					pResult.dwSecurityCode = lpUser->dwSecurityCode;
					pResult.btItemLockCheck = lpUser->btItemLockCheck;
					pResult.dwItemLockCode = lpUser->dwItemLockCode;
					pResult.iUserNumber = lpUser->iUserNumber;

					lpUser->m_ServerCode = lpUser->wDstMapSvrCode;
					lpUser->iIndex = aRecv->iIndex;
					lpUser->m_bRequestMapSvrMove = false;
					lpUser->dwMapSvrMoveTick = 0;
					lpUser->wCurMapSvrCode = 0xFFFF;
					lpUser->wDstMapSvrCode = 0xFFFF;
					lpUser->wMapNumber = 0;
					lpUser->btX = 0;
					lpUser->btY = 0;
					lpUser->wChannelMoveArea = 0xFFFF;
					lpUser->btChannelMoveX = 0xFF;
					lpUser->btChannelMoveY = 0xFF;
					lpUser->iChannelMoveData = -1;
					memset(lpUser->iJoinAuthCode, 0, sizeof(lpUser->iJoinAuthCode));

					WORD wServerCode = g_ServerMng.GetServer(aIndex)->m_ServerCode;
					int iServerIndex = this->m_ServerData.MuLoginFindServer(wServerCode);
					char * szServerName = (iServerIndex != -1) ? this->m_ServerData.GetServer(iServerIndex)->m_szServerName : GetEmptyServerData()->m_szServerName;

					// m_HWID has no terminator (see CopyHWID)
					char szHWID[MAX_LOGIN_HWID_LEN + 1];

					CopyHWID(szHWID, lpUser->m_HWID);

					this->InsertDataMuLog(szServerName, wServerCode, szAccoundID, lpUser->m_Ip, "ChangeServer", szHWID);
					this->m_AccountDB.ExecQuery("EXEC WZ_CONNECT_MEMB '%s','%s','%s'", SQL_ESCAPE(szAccoundID), SQL_ESCAPE(szServerName), SQL_ESCAPE(lpUser->m_Ip));
				}
			}
		}
	}

	LeaveCriticalSection(&this->m_UserData.critUserData);

	pResult.iResult = fResult;
	DataSend(aIndex, (LPBYTE)&pResult, sizeof(pResult));

	g_Log.Add(LOG_MAIN, "[JoinServer] GJReqMapSvrAuth() -> User(%s) Character(%s) fResult(%d) %s",
		pResult.szAccountID, pResult.szCharName, pResult.iResult, szReason);

	if ( bDisconnect == true )
	{
		this->DisconnectAccount(szAccoundID);
	}
}

// 14006C300
void CLoginServerProtocol::GJNotifyMaxUserCount(int aIndex, PMSG_NOTIFY_MAXUSER * aRecv)
{
	int iIndex = this->m_ServerData.MuLoginFindServer((WORD)aRecv->iSvrCode);

	if ( iIndex != -1 )
	{
		this->m_ServerData.GetServer(iIndex)->m_wCurrentUser = (WORD)aRecv->iCurUserCount;
		this->m_ServerData.GetServer(iIndex)->m_wMaxUser = (WORD)aRecv->iMaxUserCount;
	}
}

// 14006C350
int CLoginServerProtocol::DisconnectAccount(char * szAccountID)
{
	int iUserIndex = this->m_UserData.MuLoginFindUser(szAccountID);

	if ( iUserIndex == -1 )
	{
		return FALSE;
	}

	this->GCUserKillSend(iUserIndex, 0);
	this->m_UserData.MuLoginDeleteUser(szAccountID);
	this->m_DisconnectDB.ExecQuery("EXEC WZ_DISCONNECT_MEMB '%s'", SQL_ESCAPE(szAccountID));
	return TRUE;
}

// S22 IGC.DataServer_dump.exe sub_14006C3C0. Keep the original type-only
// notice audience and unconditional TRUE return. Retain each current recipient
// across selection/send; do not invent a logged-only rule for this notice.
int CLoginServerProtocol::SendNoticeAll(char* szMessage)
{
	SDHP_NOTICE pMsg{};
	PHeadSetB((LPBYTE)&pMsg, 0x40, sizeof(pMsg));
	memcpy(pMsg.Notice, szMessage, sizeof(pMsg.Notice));

	for (int i = 0; i < MAX_SERVER; i++)
	{
		bool bRecipientRetained = false;
		EnterCriticalSection(&scriti);
		CServerConnection* lpConnection = g_ServerMng.GetConnection(i);
		tagSERVER_ENGINE* lpServer = g_ServerMng.GetServer(i);

		if (lpConnection->m_bOccupied == true && lpConnection->m_bClosing == false && lpServer->m_Index != -1 && lpServer->m_Type == ST_JOINSERVER && g_ServerMng.RetainWork(i) == true)
		{
			bRecipientRetained = true;
		}

		LeaveCriticalSection(&scriti);

		if (bRecipientRetained == false)
		{
			continue;
		}

		CServerWorkGuard RecipientWork(i);
		DataSend(i, (LPBYTE)&pMsg, pMsg.h.size);
	}

	return TRUE;
}

// S22 IGC.DataServer_dump.exe sub_14006C490 calls MuLoginDeleteServer sub_1400677B0.
// Local correction keeps the existing user-before-server cleanup order and serializes only final table removal with new login/publication; no user cleanup runs under scriti.
void CLoginServerProtocol::DisconnectServer(WORD ServerCode)
{
	this->m_UserData.MuLoginDeleteUser(ServerCode, g_MapServerManager.GetMapSvrGroup(ServerCode));

	EnterCriticalSection(&scriti);
	this->m_ServerData.MuLoginDeleteServer(ServerCode);
	LeaveCriticalSection(&scriti);
}

// 14006C4D0
void CLoginServerProtocol::WJKillUser(int aIndex, SDHP_USERCLOSE_ID * aRecv)
{
	char szAccountID[11] = { 0 };

	memcpy(szAccountID, aRecv->szId, 10);
	this->DisconnectAccount(szAccountID);
}

// 14006C520: VIP state of the logged accounts, every 5 minutes per account
void CLoginServerProtocol::CheckVIPTimeProc()
{
	for ( int i = 0; i < MAX_LOGIN_USER; i++ )
	{
		tagJOIN_SERVER_USER_DATA * lpUser = this->m_UserData.GetUser(i);

		if ( lpUser->m_AccoundID[0] == 0 || lpUser->m_AccoundID[1] == 0 || lpUser->iUserNumber == -1 )
		{
			continue;
		}

		if ( GetTickCount64() - lpUser->dwCheckTime < 300000 )
		{
			continue;
		}

		if ( lpUser->iPayCode == 5 )	// free account: became VIP?
		{
			this->m_VIPDB.ExecQuery("EXEC VIPSystem_CheckAccount '%s'", SQL_ESCAPE(lpUser->m_AccoundID));
			this->m_VIPDB.Fetch();

			int VIP = this->m_VIPDB.GetAsInteger("Result");
			this->m_VIPDB.GetAsInteger("Type");
			this->m_VIPDB.Close();

			int iServerIndex = this->m_ServerData.MuLoginFindServer(lpUser->m_ServerCode);
			int aIndex = (iServerIndex != -1) ? this->m_ServerData.GetServer(iServerIndex)->m_ServerIndex : -1;

			if ( aIndex != -1 && VIP == 1 )
			{
				this->GCJoinBillCheckSend(aIndex, lpUser->m_AccoundID, (short)lpUser->iIndex);
			}

			lpUser->dwCheckTime = GetTickCount64();
		}
		else if ( lpUser->iPayCode == 3 || lpUser->iPayCode == 4 )	// VIP by minutes / by date
		{
			this->m_VIPDB.ExecQuery("EXEC VIPSystem_CheckAccount '%s'", SQL_ESCAPE(lpUser->m_AccoundID));
			this->m_VIPDB.Fetch();

			int VIP = this->m_VIPDB.GetAsInteger("Result");
			int Type = this->m_VIPDB.GetAsInteger("Type");

			this->m_VIPDB.Close();

			WORD wServerCode = lpUser->m_ServerCode;
			int iServerIndex = this->m_ServerData.MuLoginFindServer(wServerCode);

			if ( iServerIndex == -1 )
			{
				continue;
			}

			int aIndex = this->m_ServerData.GetServer(iServerIndex)->m_ServerIndex;

			if ( aIndex == -1 )
			{
				continue;
			}

			int iServerVIP = this->m_ServerData.GetServer(iServerIndex)->m_VipServer;

			if ( VIP == 0 )
			{
				if ( iServerVIP >= 0 )
				{
					g_Log.Add(LOG_MAIN, "[VIP] Account expired - ID : %s VIP: %d", lpUser->m_AccoundID, Type);
					this->GCUserKillSend(i, 1);
					continue;
				}
			}
			else if ( Type < iServerVIP )
			{
				g_Log.Add(LOG_MAIN, "[VIP] Not enough VIP Level - ID: %s Type: %d ServerCode: %d Needed VIPLevel: %d",
					lpUser->m_AccoundID, Type, wServerCode, iServerVIP);
				this->GCUserKillSend(i, 2);
				continue;
			}

			lpUser->dwCheckTime = GetTickCount64();

			if ( (short)lpUser->wVipType != Type )
			{
				this->GCJoinBillCheckSend(aIndex, lpUser->m_AccoundID, (short)lpUser->iIndex);
			}
		}
	}
}

// 14006C7A0
void CLoginServerProtocol::GJReqSetOffTrade(int aIndex, PMSG_SET_OFFTRADE * aRecv)
{
	int iUserIndex = this->m_UserData.MuLoginFindUser(aRecv->szAccountID);

	if ( iUserIndex == -1 )
	{
		return;
	}

	tagJOIN_SERVER_USER_DATA * lpUser = this->m_UserData.GetUser(iUserIndex);
	PMSG_ANS_SET_OFFTRADE pResult;

	memset(&pResult, 0, sizeof(pResult));
	PHeadSetB((LPBYTE)&pResult, 0x80, sizeof(pResult));
	memcpy(pResult.szAccountID, aRecv->szAccountID, sizeof(pResult.szAccountID));
	memcpy(pResult.szName, aRecv->szName, sizeof(pResult.szName));
	pResult.m_bState = aRecv->m_bState;
	pResult.iResult = 1;

	if ( lpUser->m_bRequestMapSvrMove == true )
	{
		g_Log.AddC(LOG_MAIN, RGB(0xFF, 0, 0), "[ANTI-HACK][JoinServer] (%s)(%s) Trying to set OffTrade State during MapServerMove", aRecv->szAccountID, aRecv->szName);
		this->GCUserKillSend(iUserIndex, 0);
		return;
	}

	if ( aRecv->m_bState != 0 )
	{
		WORD wServerCode = g_ServerMng.GetServer(aIndex)->m_ServerCode;
		WORD wServerGroup = g_MapServerManager.GetMapSvrGroup(wServerCode);
		int iServerIndex = this->m_ServerData.MuLoginFindServer(wServerCode);
		tagJOIN_SERVER_SERVER_DATA * lpServer = (iServerIndex != -1) ? this->m_ServerData.GetServer(iServerIndex) : GetEmptyServerData();

		// m_HWID has no terminator (see CopyHWID)
		char szHWID[MAX_LOGIN_HWID_LEN + 1];

		CopyHWID(szHWID, lpUser->m_HWID);

		if ( this->m_UserData.CheckIPLimit_OffPlayer_Local(wServerCode, lpUser->m_Ip, lpServer->m_wIPLimitOffPlayer) == false )
		{
			g_Log.Add(LOG_MAIN, "[MeMuOnline] OffPlayer (Local) IP Limit Reached: %d, ServerCode: %d, Account: %s, IP: %s",
				lpServer->m_wIPLimitOffPlayer, wServerCode, lpUser->m_AccoundID, lpUser->m_Ip);
			pResult.iResult = 0;
		}

		if ( this->m_UserData.CheckIPLimit_OffPlayer_Group(wServerGroup, lpUser->m_Ip) == false )
		{
			g_Log.Add(LOG_MAIN, "[MeMuOnline] OffPlayer (Group) IP Limit Reached: %d, MapSvrGroup: %d, Account: %s, IP: %s",
				g_Config.IPConnectionLimit_OffPlayer_Group, wServerGroup, lpUser->m_AccoundID, lpUser->m_Ip);
			pResult.iResult = 0;
		}

		if ( this->m_UserData.CheckHWIDLimit_OffPlayer_Local(wServerCode, lpUser->m_HWID, lpServer->m_wHWIDLimitOffPlayer) == false )
		{
			g_Log.Add(LOG_MAIN, "[MeMuOnline] OffPlayer (Local) HWID Limit Reached: %d, ServerCode: %d, Account: %s, HWID: %s",
				lpServer->m_wHWIDLimitOffPlayer, wServerCode, lpUser->m_AccoundID, szHWID);
			pResult.iResult = 0;
		}

		if ( this->m_UserData.CheckHWIDLimit_OffPlayer_Group(wServerGroup, lpUser->m_HWID) == false )
		{
			// the dump logs the IP limit of the group here
			g_Log.Add(LOG_MAIN, "[MeMuOnline] OffPlayer (Group) HWID Limit Reached: %d, MapSvrGroup: %d, Account: %s, HWID: %s",
				g_Config.IPConnectionLimit_OffPlayer_Group, wServerGroup, lpUser->m_AccoundID, szHWID);
			pResult.iResult = 0;
		}
		else if ( pResult.iResult == 1 )
		{
			lpUser->m_bOffTrade = aRecv->m_bState != 0;
		}
	}
	else
	{
		lpUser->m_bOffTrade = false;
	}

	g_Log.Add(LOG_MAIN, "[JoinServer] (%s)(%s) Set Off-Player State: %d", aRecv->szAccountID, aRecv->szName, (char)aRecv->m_bState);
	DataSend(aIndex, (LPBYTE)&pResult, sizeof(pResult));
}

// 14006CB90
void CLoginServerProtocol::GJReqVipAdd(int aIndex, ISHOP_VIP_BUY * aRecv)
{
	this->m_AccountDB.ExecQuery("EXEC IGC_VipAdd '%s', %d, %d", SQL_ESCAPE(aRecv->AccountID), aRecv->Days, aRecv->Type);
	this->m_AccountDB.Close();
}

// 14006CBD0
void CLoginServerProtocol::GJReqChannelList(int aIndex, PMSG_REQ_CHANNEL_LIST * aRecv)
{
	PMSG_ANS_CHANNEL_LIST pResult;

	memset(&pResult, 0, sizeof(pResult));

	for ( int i = 0; i < MAX_CHANNEL_LIST; i++ )
	{
		pResult.Channel[i].wServerCode = 0xFFFF;
		pResult.Channel[i].wMaxUserCount = 0;
		pResult.Channel[i].wUserCount = 0;
		pResult.Channel[i].btType = 0;
		pResult.Channel[i].wVipType = -1;
	}

	PHeadSubSetW((LPBYTE)&pResult, 0xEC, 0x00, sizeof(pResult));

	if ( this->m_UserData.MuLoginFindUser(aRecv->szAccountID) == -1 )
	{
		return;
	}

	pResult.iIndex = aRecv->iIndex;
	pResult.btCount = (BYTE)this->m_ServerData.GetChannelList(pResult.Channel);

	DataSend(aIndex, (LPBYTE)&pResult, sizeof(pResult));
}

// 14006CCB0
void CLoginServerProtocol::GJReqChannelChange(int aIndex, PMSG_REQ_CHANNEL_CHANGE * aRecv)
{
	PMSG_ANS_CHANNEL_CHANGE pResult;

	memset(&pResult, 0, sizeof(pResult));
	PHeadSubSetB((LPBYTE)&pResult, 0xEC, 0x01, sizeof(pResult));

	pResult.iIndex = aRecv->iIndex;
	pResult.wChannelMoveArea = aRecv->wChannelMoveArea;
	pResult.btChannelMoveX = aRecv->btChannelMoveX;
	pResult.btChannelMoveY = aRecv->btChannelMoveY;
	pResult.wServerCode = aRecv->wServerCode;
	pResult.btResult = 1;

	int iServerIndex = this->m_ServerData.MuLoginFindServer(aRecv->wServerCode);

	if ( iServerIndex == -1 )
	{
		pResult.btResult = 0;
	}

	int iUserIndex = this->m_UserData.MuLoginFindUser(aRecv->szAccountID);

	if ( iUserIndex < 0 || iUserIndex > MAX_LOGIN_USER - 1 )
	{
		pResult.btResult = 0;
	}

	// 14006CD37..14006CDED: the dump reads the user entry (imul 0xD0) and the server entry (imul 0x4C) also with the -1 index
	// of a failed search (out of the arrays) and can turn the result 0 into 2 / 3 with those bytes; the port skips them and
	// answers 0 (defect of the dump, the result of the valid case is the same)
	if ( iServerIndex != -1 && iUserIndex >= 0 && iUserIndex < MAX_LOGIN_USER )
	{
		tagJOIN_SERVER_USER_DATA * lpUser = this->m_UserData.GetUser(iUserIndex);
		tagJOIN_SERVER_SERVER_DATA * lpServer = this->m_ServerData.GetServer(iServerIndex);

		if ( g_MapServerManager.GetMapSvrGroup(aRecv->wServerCode) != g_MapServerManager.GetMapSvrGroup(lpUser->m_ServerCode) )
		{
			pResult.btResult = 0;
		}

		if ( g_Config.AcceptOnlyExactVIPLevel == true && (short)lpUser->wVipType != lpServer->m_VipServer )
		{
			pResult.btResult = 2;
		}
		else if ( (short)lpUser->wVipType < lpServer->m_VipServer )
		{
			pResult.btResult = 2;
		}

		if ( lpServer->m_wCurrentUser >= lpServer->m_wMaxUser )
		{
			pResult.btResult = 3;
		}

		pResult.btServerType = lpServer->m_btType;
	}

	DataSend(aIndex, (LPBYTE)&pResult, sizeof(pResult));
}

// 14006CE80
void CLoginServerProtocol::GJReqAccountBanUpdate(int aIndex, PMSG_REQ_ACCOUNT_BAN_UPDATE * aRecv)
{
	__time64_t CurrentTime = _time64(NULL);

	// the dump uses the 10 bytes of the account as a string (followed by btBanType)
	this->m_AccountDB.ExecQuery("EXEC IGC_AccountBanUpdate '%s', %d, %d, %I64d", SQL_ESCAPE(aRecv->szAccountID), aRecv->btBanType, aRecv->btBanReason,
		CurrentTime + aRecv->iBanSeconds);

	if ( this->m_UserData.CheckAccountID(aRecv->szAccountID) == TRUE )
	{
		this->DisconnectAccount(aRecv->szAccountID);
	}
}

// 14006CEF0
void CLoginServerProtocol::GJReqAverageConnWaitTime(int aIndex)
{
	PMSG_ANS_CONN_WAIT_TIME pResult;

	PHeadSetB((LPBYTE)&pResult, 0x90, sizeof(pResult));
	pResult.btPad3 = 0;

	this->m_LogDB.ExecQuery("EXEC IGC_GetAverageConnWaitTime %d", g_ServerMng.GetServer(aIndex)->m_ServerCode);
	this->m_LogDB.Fetch();
	pResult.fResult = this->m_LogDB.GetAsFloat("Result");
	this->m_LogDB.Close();

	DataSend(aIndex, (LPBYTE)&pResult, sizeof(pResult));
}

// 14006CF80: query of the GameServer LuaPlugin (DB.QueryJS), rows of 95 bytes per column, at most
// 32 rows per C2 FC:00 packet
void CLoginServerProtocol::GJReqLuaQuery(int aIndex, PMSG_REQ_JS_LUAQUERY * aRecv)
{
	PMSG_ANS_JS_LUAQUERY_HEAD pHead;

	memset(&pHead, 0, sizeof(pHead));
	pHead.dwQueryId1 = aRecv->dwQueryId1;
	pHead.dwQueryId2 = aRecv->dwQueryId2;

	// The dump (14006CFC7) passes the statement as the format of ExecQuery: a % of the query (LIKE 'a%') was read as a
	// conversion (garbage or crash). The statement of the GS is run as it comes, as in the DataServer head (GDReqLuaQuery).
	if ( this->m_LuaQueryDB.ExecQuery("%s", aRecv->szQuery) == FALSE )
	{
		PHeadSubSetW((LPBYTE)&pHead, 0xFC, 0x00, sizeof(pHead));
		pHead.btSuccess = 0;
		pHead.btLastPacket = 1;
		pHead.btPacketIndex = 0;
		DataSend(aIndex, (LPBYTE)&pHead, sizeof(pHead));
		return;
	}

	int iColCount = this->m_LuaQueryDB.GetColCount();

	if ( iColCount <= 0 )
	{
		PHeadSubSetW((LPBYTE)&pHead, 0xFC, 0x00, sizeof(pHead));
		pHead.btSuccess = 1;
		pHead.btLastPacket = 1;
		pHead.btPacketIndex = 0;
		this->m_LuaQueryDB.Close();
		DataSend(aIndex, (LPBYTE)&pHead, sizeof(pHead));
		return;
	}

	if ( iColCount > MAX_COLUMNS )
	{
		g_Log.AddC(LOG_MAIN, RGB(0xFF, 0, 0), "[LuaQuery] Result ColCount > MAX_COLUMNS (%d / %d)", iColCount, MAX_COLUMNS);
		this->m_LuaQueryDB.Close();

		PHeadSubSetW((LPBYTE)&pHead, 0xFC, 0x00, sizeof(pHead));
		pHead.btSuccess = 0;
		pHead.btLastPacket = 1;
		pHead.btPacketIndex = 0;
		DataSend(aIndex, (LPBYTE)&pHead, sizeof(pHead));
		return;
	}

	int iRowSize = iColCount * JS_LUAQUERY_COLUMN_SIZE;
	int iMaxRows = 0xFFE7 / iRowSize;

	if ( iMaxRows > MAX_JS_LUAQUERY_ROWS )
	{
		iMaxRows = MAX_JS_LUAQUERY_ROWS;
	}
	else if ( iMaxRows < 1 )
	{
		iMaxRows = 1;
	}

	// rows: MAX_COLUMNS columns of 95 bytes each (0x251C), the send buffer of 0xFFFF bytes
	std::vector<BYTE> vtRows((size_t)MAX_JS_LUAQUERY_ROWS * MAX_COLUMNS * JS_LUAQUERY_COLUMN_SIZE, 0);
	std::vector<BYTE> vtSend(0xFFFF, 0);
	char szValue[64];
	int iRowCount = 0;
	int iPacketIndex = 0;

	while ( this->m_LuaQueryDB.Fetch() != SQL_NO_DATA )
	{
		JS_LUAQUERY_COLUMN * lpColumn = (JS_LUAQUERY_COLUMN *)&vtRows[(size_t)iRowCount * MAX_COLUMNS * JS_LUAQUERY_COLUMN_SIZE];

		for ( int n = 0; n < iColCount; n++ )
		{
			this->m_LuaQueryDB.GetAsString(n, szValue, sizeof(szValue));
			strncpy(lpColumn[n].szName, this->m_LuaQueryDB.GetColName(n), sizeof(lpColumn[n].szName) - 1);
			lpColumn[n].szName[sizeof(lpColumn[n].szName) - 1] = 0;
			lpColumn[n].btType = (BYTE)CQuery::GetValueType(szValue);
			strncpy(lpColumn[n].szValue, szValue, sizeof(lpColumn[n].szValue) - 1);
			lpColumn[n].szValue[sizeof(lpColumn[n].szValue) - 1] = 0;
		}

		iRowCount++;

		if ( iRowCount < iMaxRows )
		{
			continue;
		}

		memset(&vtSend[0], 0, vtSend.size());

		pHead.btSuccess = 1;
		pHead.btLastPacket = 0;
		pHead.btRowCount = (BYTE)iRowCount;
		pHead.btColCount = (BYTE)iColCount;
		pHead.btPacketIndex = (BYTE)iPacketIndex;

		int iSize = sizeof(pHead);

		for ( int r = 0; r < iRowCount; r++ )
		{
			memcpy(&vtSend[iSize], &vtRows[(size_t)r * MAX_COLUMNS * JS_LUAQUERY_COLUMN_SIZE], iRowSize);
			iSize += iRowSize;
		}

		PHeadSubSetW((LPBYTE)&pHead, 0xFC, 0x00, iSize);
		memcpy(&vtSend[0], &pHead, sizeof(pHead));
		DataSend(aIndex, &vtSend[0], iSize);

		iPacketIndex++;
		memset(&vtRows[0], 0, vtRows.size());
		iRowCount = 0;
	}

	if ( iRowCount > 0 )
	{
		memset(&vtSend[0], 0, vtSend.size());

		pHead.btSuccess = 1;
		pHead.btLastPacket = 1;
		pHead.btRowCount = (BYTE)iRowCount;
		pHead.btColCount = (BYTE)iColCount;
		pHead.btPacketIndex = (BYTE)iPacketIndex;

		int iSize = sizeof(pHead);

		for ( int r = 0; r < iRowCount; r++ )
		{
			memcpy(&vtSend[iSize], &vtRows[(size_t)r * MAX_COLUMNS * JS_LUAQUERY_COLUMN_SIZE], iRowSize);
			iSize += iRowSize;
		}

		PHeadSubSetW((LPBYTE)&pHead, 0xFC, 0x00, iSize);
		memcpy(&vtSend[0], &pHead, sizeof(pHead));
		DataSend(aIndex, &vtSend[0], iSize);
	}
	else
	{
		PHeadSubSetW((LPBYTE)&pHead, 0xFC, 0x00, sizeof(pHead));
		pHead.btSuccess = 1;
		pHead.btLastPacket = 1;
		pHead.btRowCount = 0;
		pHead.btColCount = (BYTE)iColCount;
		pHead.btPacketIndex = 0;
		DataSend(aIndex, (LPBYTE)&pHead, sizeof(pHead));
	}

	this->m_LuaQueryDB.Close();
}

//////////////////////////////////////////////////////////////////////
// Hooks.h (JoinServer)
//////////////////////////////////////////////////////////////////////

void JSInit()
{
	m_JSProtocol.Init();	// 140068B40 (returns at once without UseJoinServer)
}

void JSSecondProc()
{
	m_JSProtocol.CheckVIPTimeProc();	// 14006C520
}

void JSServerDown(WORD wServerCode)
{
	m_JSProtocol.DisconnectServer(wServerCode);	// 14006C490
}

int JSDisconnectAccount(char * szAccountID)
{
	return m_JSProtocol.DisconnectAccount(szAccountID);	// 14006C350
}

int JSSendNoticeAll(char * szMessage)
{
	return m_JSProtocol.SendNoticeAll(szMessage);	// 14006C3C0
}

int JSGetConnectedUserCount()
{
	return m_JSProtocol.m_UserData.GetConnectedUserCount();	// 14006CE40
}

static_assert(sizeof(CLoginServerData) == 0x12938, "CLoginServerData size");
static_assert(sizeof(CLoginUserData) == 0x8ED2D0, "CLoginUserData size");
static_assert(sizeof(CLoginServerProtocol) == 0x92B470, "CLoginServerProtocol size");
