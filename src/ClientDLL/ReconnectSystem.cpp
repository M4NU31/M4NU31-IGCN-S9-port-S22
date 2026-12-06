//////////////////////////////////////////////////////////////////////
// ReconnectSystem.cpp
#include "stdafx.h"
#include "ReconnectSystem.h"
#include "ProtocolParse.h"
#include "GameProtocol.h"
#include "SessionCryptor.h"
#include "ServerInfo.h"
#include "HookManager.h"
#include "MainPatch.h"
#include "EncDec.h"
#include "Language.h"
#include "WindowProc.h"
#include "CharacterInfo.h"
#include <WS2tcpip.h>
#include <thread>
#include <chrono>

CReconnectSystem gReconnectSystem;

typedef void* (__cdecl * tMainGetHero)();
typedef void (__thiscall * tMainCharacterCall)(void* lpCharacter);
typedef BYTE (__thiscall * tMainCharacterCheck)(void* lpCharacter);
typedef void* (__cdecl * tMainGetScene)();
typedef void* (__thiscall * tMainSceneStep)(void* lpScene);
typedef void (__thiscall * tMainSceneChange)(void* lpScene, int iValue);
typedef void (__cdecl * tMainRenderBitmap)(int iBitmap, float fX, float fY, float fWidth, float fHeight);
typedef void (__cdecl * tMainRenderText)(char* lpszText, int iX, int iY, int iColor, int iBackColor, int iAlign, float fWidth, char cFlag);

static DWORD g_dwSelectServerReturn = MAIN_SELECT_SERVER_RETURN;	// dump 10EDFCA0

static void ReconnectOnServerSelect()
{
	gReconnectSystem.OnServerSelect();
}

static void ReconnectOnConnectionClosed()
{
	gReconnectSystem.OnConnectionClosed();
}

// dump 10D7E230: from 0xFFEFE8, replaces the random server of the main and replays its push
static void __declspec(naked) SelectServerStub()
{
	__asm
	{
		PUSHAD;
		PUSHFD;
		CALL ReconnectOnServerSelect;
		POPFD;
		POPAD;
		PUSH DWORD PTR DS:[MAIN_SERVER_INDEX];
		JMP DWORD PTR DS:[g_dwSelectServerReturn];
	}
}

// dump 10D7E250: from 0x1630777 ("> Connection closed."), goes on where OnConnectionClosed decides
static void __declspec(naked) ConnectionClosedStub()
{
	__asm
	{
		PUSHAD;
		PUSHFD;
		CALL ReconnectOnConnectionClosed;
		POPFD;
		POPAD;
		JMP DWORD PTR DS:[gReconnectSystem.m_dwConnectionClosedReturn];
	}
}

// dump 10D7DCF0
CReconnectSystem::CReconnectSystem()
{
	this->m_bDisabled = false;
	this->m_btState = 0;
	this->m_dwStateTime = 0;
	this->m_dwRejoinTime = 0;
	this->m_dwCloseTime = 0;
	this->m_iServerIndex = -1;
	memset(this->m_szServerIp, 0, sizeof(this->m_szServerIp));
	this->m_wServerPort = 0;
	this->m_wAutoServerCode = 0;
	this->m_bReconnecting = false;
	memset(this->m_szAccount, 0, sizeof(this->m_szAccount));
	memset(this->m_szPassword, 0, sizeof(this->m_szPassword));
	memset(this->m_btCharacterJoin, 0, sizeof(this->m_btCharacterJoin));
	this->m_bMuHelperActive = false;
	this->m_bAutoServerSelect = false;
	memset(this->m_szProxyIp, 0, sizeof(this->m_szProxyIp));
	this->m_wProxyPort = 0;
	this->m_btConnectRequest = 0;
	this->m_btReloginPending = 0;
	this->m_iNewSocket = -1;
	this->m_bProxyConnect = false;
	this->m_lpThread = NULL;
	this->m_bStop = 0;
	this->m_dwConnectionClosedReturn = 0;
	this->m_dwRenderTick = 0;
	this->m_fRenderProgress = 0.0f;
}

// dump 10D7DDE0
CReconnectSystem::~CReconnectSystem()
{
	if (this->m_lpThread == NULL)
	{
		return;
	}

	InterlockedExchange(&this->m_bStop, 1);

	int iSocket = InterlockedExchange(&this->m_iNewSocket, -1);

	if (iSocket != -1)
	{
		closesocket(iSocket);
	}

	std::thread* lpThread = (std::thread*)this->m_lpThread;

	lpThread->join();

	// A worker already connecting can publish after the pre-join exchange.
	iSocket = InterlockedExchange(&this->m_iNewSocket, -1);

	if (iSocket != -1)
	{
		closesocket(iSocket);
	}

	delete lpThread;

	this->m_lpThread = NULL;
}

// dump 10D7E260
void CReconnectSystem::Init()
{
	WSADATA wsa;

	SetOp(MAIN_SELECT_SERVER_HOOK, ASM_JMP, (DWORD)&SelectServerStub);
	SetOp(MAIN_CONNECTION_CLOSED, ASM_JMP, (DWORD)&ConnectionClosedStub);

	WSAStartup(MAKEWORD(2, 2), &wsa);

	InterlockedExchange(&this->m_bStop, 0);

	this->m_lpThread = new std::thread(&CReconnectSystem::ThreadProc, this);
}

// dump 10D7EAB0
void CReconnectSystem::ThreadProc()
{
	while (this->m_bStop == 0)
	{
		if (InterlockedExchange(&this->m_btConnectRequest, 0) == 1)
		{
			this->Connect();
		}

		std::this_thread::sleep_for(std::chrono::milliseconds(100));
	}
}

// dump 10D7E040
int CReconnectSystem::ConnectSocket(char* lpszIp, WORD wPort)
{
	SOCKET s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);

	if (s == INVALID_SOCKET)
	{
		return -1;
	}

	sockaddr_in Addr;

	Addr.sin_family = AF_INET;
	Addr.sin_addr.s_addr = inet_addr(lpszIp);
	Addr.sin_port = htons(wPort);

	if (connect(s, (sockaddr*)&Addr, sizeof(Addr)) == SOCKET_ERROR)
	{
		closesocket(s);
		return -1;
	}

	return (int)s;
}

// dump 10D7E0D0
void CReconnectSystem::Connect()
{
	// dump 10D7E0D3: with the launcher proxy the launcher is asked to start it, up to 3000 ms for its answer
	if (gWindowProc.IsLauncherProxy() == true)
	{
		DWORD dwStart = GetTickCount();

		SendMessageA(gWindowProc.GetLauncherWindow(), WM_LAUNCHER_PROXY_START, 0, 0);

		while (gWindowProc.IsLauncherProxyReady() == false)
		{
			if (GetTickCount() - dwStart > 3000)
			{
				return;
			}

			Sleep(1);
		}
	}

	WORD wPort = this->m_wProxyPort;
	bool bProxy = (wPort != 0);
	char* lpszIp = this->m_szProxyIp;

	if (bProxy == false)
	{
		wPort = this->m_wServerPort;
		lpszIp = this->m_szServerIp;
	}

	InterlockedExchange(&this->m_btReloginPending, (bProxy == false) ? 1 : 0);

	int iSocket = ConnectSocket(lpszIp, wPort);

	if (iSocket == -1)
	{
		if (bProxy == false)
		{
			InterlockedExchange(&this->m_btReloginPending, 0);
			this->SetStateTime(GetTickCount());
		}

		Sleep(10);
		return;
	}

	this->m_bProxyConnect = bProxy;

	int iOldSocket = InterlockedExchange(&this->m_iNewSocket, iSocket);

	if (iOldSocket != -1)
	{
		closesocket(iOldSocket);
	}
}

// dump 10D7E590: from the main thread (Tick), the socket of the thread becomes the socket of the main
void CReconnectSystem::GiveSocket()
{
	int iSocket = InterlockedExchange(&this->m_iNewSocket, -1);

	if (iSocket == -1)
	{
		return;
	}

	if (this->m_bReconnecting == false)
	{
		closesocket(iSocket);
		return;
	}

	int iOldSocket = CProtocolParse::GetSocket();

	gProtocolParse.CloseSessions();
	closesocket(iOldSocket);
	CProtocolParse::SetSocket(iSocket);

	*(BYTE*)(MAIN_PACKET_SERIAL_RECV) = 0;
	*(BYTE*)(MAIN_PACKET_SERIAL_SEND) = 0;
	gProtocolParse.m_bAuthorized = false;
	gProtocolParse.m_bHandshake = false;
	gProtocolParse.m_iPlatform = -1;

	g_SendSessionCryptor.Open(iSocket);
	g_RecvSessionCryptor.Open(iSocket);

	if (WSAAsyncSelect(iSocket, gWindowProc.GetWindow(), WM_USER, FD_READ | FD_WRITE) == SOCKET_ERROR)
	{
		gProtocolParse.CloseSessions();
		closesocket(iSocket);
		CProtocolParse::SetSocket(-1);
		this->ClearRejoinTime();
		this->SetStateTime(GetTickCount());
		InterlockedExchange(&this->m_btConnectRequest, 1);
		return;
	}

	this->m_btState = 0;
	*(DWORD*)(MAIN_RECONNECT_RESET) = 0;

	if (this->m_bProxyConnect == false)
	{
		this->SetStateTime(GetTickCount());
	}
}

// dump 10D7ECA0
void CReconnectSystem::Tick()
{
	if (this->m_lpThread == NULL)
	{
		return;
	}

	this->GiveSocket();

	if (this->m_bReconnecting == false)
	{
		return;
	}

	this->CheckRejoin();

	if (GetTickCount() - this->m_dwCloseTime > g_ServerInfo.GetReconnectMaxTime())
	{
		std::wstring strText = gLanguage.GetTextW(LANGUAGE_RECONNECT, 0);	// dump 10D7ECF6
		std::wstring strCaption = gLanguage.GetTextW(LANGUAGE_RECONNECT, 1);	// dump 10D7ED09

		MessageBoxW(NULL, strText.c_str(), strCaption.c_str(), MB_ICONERROR);
		ExitProcess(0);	// the import of the dump is resolved (11027EA5, the same as 10E832C4)
	}

	DWORD dwTimeout = (this->m_btState == 2) ? RECONNECT_REJOIN_TIMEOUT : RECONNECT_STATE_TIMEOUT;

	if (this->m_btState <= 2 && (DWORD)(GetTickCount() - this->m_dwStateTime) > dwTimeout)
	{
		this->Restart();
	}
}

// dump 10D7ECA0 (the same block for the states 0, 1 and 2)
void CReconnectSystem::Restart()
{
	gProtocolParse.CloseSessions();
	this->ClearRejoinTime();
	this->m_btState = 0;
	InterlockedExchange(&this->m_btConnectRequest, 1);
}

// dump 10D7E560
void CReconnectSystem::CheckRejoin()
{
	if (this->m_dwRejoinTime == 0)
	{
		return;
	}

	DWORD dwNow = GetTickCount();

	if ((int)(dwNow - this->m_dwRejoinTime) < 0)
	{
		return;
	}

	this->m_dwRejoinTime = 0;
	this->SendRejoin();
}

// dump 10D7EB30
void CReconnectSystem::ScheduleRejoin()
{
	this->m_dwRejoinTime = GetTickCount() + 500;

	if (this->m_dwRejoinTime == 0)
	{
		this->m_dwRejoinTime = 1;
	}
}

// dump 10D7EB50
void CReconnectSystem::SendRejoin()
{
	PMSG_REQ_CHARACTER_JOIN pMsg;

	pMsg.h.set((LPBYTE)&pMsg, 0xB7, 0x15, sizeof(pMsg));

	memcpy(pMsg.szName, &this->m_btCharacterJoin[0], sizeof(pMsg.szName));
	pMsg.btSlotIndex = this->m_btCharacterJoin[10];

	gProtocolParse.DataSend((BYTE*)&pMsg, sizeof(pMsg), 1, 0);

	*(DWORD*)(MAIN_REJOIN_FLAG) = 1;

	void* lpScene = ((tMainGetScene)0x0080C1A5)();
	lpScene = ((tMainSceneStep)0x0088C2B4)(lpScene);
	((tMainSceneChange)0x0097CE53)(lpScene, 0);

	this->m_btState = 2;
	this->SetStateTime(GetTickCount());
}

// dump 10D7EC10
void CReconnectSystem::SendReconnectForce()
{
	PMSG_REQ_RECONNECT_FORCE pMsg;

	pMsg.h.set((LPBYTE)&pMsg, 0xFA, 0xE3, sizeof(pMsg));

	memcpy(pMsg.szAccountID, this->m_szAccount, sizeof(pMsg.szAccountID));
	memcpy(pMsg.szPassword, this->m_szPassword, sizeof(pMsg.szPassword));

	gProtocolParse.DataSend((BYTE*)&pMsg, sizeof(pMsg), 1, 0);
}

// dump 10D7E380: the account / password are sent as the main gave them (already BuxConvert'ed)
void CReconnectSystem::SendRelogin()
{
	BYTE btVersion[5];

	for (int i = 0; i < 5; i++)
	{
		btVersion[i] = *(BYTE*)(MAIN_CLIENT_VERSION + i) - (i + 1);
	}

	gGameProtocol.SendJoinIdPass(this->m_szAccount, this->m_szPassword, GetTickCount(), btVersion, (BYTE*)g_ServerInfo.GetSerial());

	this->m_btState = 1;
	this->SetStateTime(GetTickCount());
}

// dump 10D7DED0
void CReconnectSystem::SetStateTime(DWORD dwTime)
{
	InterlockedExchange(&this->m_dwStateTime, (LONG)dwTime);
}

// dump 10D7DF30
void CReconnectSystem::ClearRejoinTime()
{
	this->m_dwRejoinTime = 0;
}

// dump 10D7EA90
void CReconnectSystem::OnServerSelect()
{
	if ((unsigned int)this->m_iServerIndex <= (RECONNECT_MAX_CHARACTER - 1))
	{
		*(int*)(MAIN_SERVER_INDEX) = this->m_iServerIndex;
		this->m_iServerIndex = -1;
	}
}

// dump 10D7E700
void CReconnectSystem::OnConnectionClosed()
{
	if (this->m_bDisabled == true)
	{
		*(DWORD*)(MAIN_CONNECTION_CLOSED_FLAG) = 1;	// the instruction replaced by the hook
		this->m_dwConnectionClosedReturn = MAIN_CONNECTION_CLOSED_NEXT;
		return;
	}

	if (this->m_bReconnecting == false)
	{
		void* lpHero = ((tMainGetHero)MAIN_GET_HERO)();

		if (this->m_bMuHelperActive == true)
		{
			PMSG_MUHELPER_STATE_FAKE pMsg;

			memset(&pMsg, 0, sizeof(pMsg));
			pMsg.h.set((LPBYTE)&pMsg, 0xBF, 0x51, sizeof(pMsg));
			pMsg.btStop = 1;

			gProtocolParse.m_lpProtocolCore(0xBF, (BYTE*)&pMsg, sizeof(pMsg), 0);

			if (lpHero != NULL)
			{
				((tMainCharacterCall)0x0068EACB)(lpHero);
			}
		}
		if (lpHero != NULL)
		{
			if (((tMainCharacterCheck)0x008071A5)(lpHero) != 0)
			{
				((tMainCharacterCall)0x0068EC7B)(lpHero);
			}
		}

		this->ClearViewport(true);
		gProtocolParse.CloseSessions();
		this->ClearRejoinTime();

		this->m_bReconnecting = true;
		this->m_btState = 0;
		this->m_dwCloseTime = GetTickCount();
		this->SetStateTime(GetTickCount());
		InterlockedExchange(&this->m_btConnectRequest, 1);
	}

	this->m_dwConnectionClosedReturn = MAIN_CONNECTION_CLOSED_SKIP;
}

// dump 10D7E520
void CReconnectSystem::OnHandshake()
{
	if (InterlockedExchange(&this->m_btReloginPending, 0) != 0)
	{
		this->SendReconnectForce();
	}
}

// dump 10D7CB60 (C2 41:04)
void CReconnectSystem::OnCharacterList()
{
	this->ClearViewport(false);

	if (this->m_bReconnecting == true)
	{
		this->ScheduleRejoin();
	}
}

// dump 10D7CDD0 (C1 90:02)
void CReconnectSystem::OnJoinResult(BYTE* lpMsg)
{
	gWindowProc.UpdateTitle(0, 0, 0, 0, false);	// dump 10D7CDF8

	if (this->m_bAutoServerSelect == true && this->m_bReconnecting == false)
	{
		// dump: the saved account / password are copied as strings and BuxConvert'ed before the login
		char szAccount[11];
		char szPassword[21];
		BYTE btVersion[5];

		memset(szAccount, 0, sizeof(szAccount));
		memset(szPassword, 0, sizeof(szPassword));
		strncpy(szAccount, this->m_szAccount, sizeof(this->m_szAccount));
		strncpy(szPassword, this->m_szPassword, sizeof(this->m_szPassword));
		g_EncDec.BuxConvert((BYTE*)szAccount, 10);
		g_EncDec.BuxConvert((BYTE*)szPassword, 20);

		for (int i = 0; i < 5; i++)
		{
			btVersion[i] = *(BYTE*)(MAIN_CLIENT_VERSION + i) - (i + 1);
		}

		gGameProtocol.SendJoinIdPass(szAccount, szPassword, GetTickCount(), btVersion, (BYTE*)g_ServerInfo.GetSerial());
	}

	if (this->m_bReconnecting == true && this->m_btState == 0)
	{
		this->SendRelogin();
	}
}

// dump 10D79F40 (C1 90:FE)
void CReconnectSystem::OnLoginResult(BYTE* lpMsg)
{
	if (this->m_bReconnecting == false)
	{
		return;
	}

	if (lpMsg[4] == 1)
	{
		PMSG_REQ_CHARACTER_LIST_B7 pMsg;

		pMsg.h.set((LPBYTE)&pMsg, 0xB7, 0x16, sizeof(pMsg));

		gProtocolParse.DataSend((BYTE*)&pMsg, sizeof(pMsg), 1, 0);	// dump 10D777D0
		return;
	}

	// a failed relogin ends the reconnection: Tick sees the time over MaxTime and exits
	DWORD dwNow = GetTickCount();
	this->m_dwCloseTime = dwNow + g_ServerInfo.GetReconnectMaxTime();
}

// dump 10D795E0 tail (C1 41:08)
void CReconnectSystem::OnCharacterInfo()
{
	if (this->m_bReconnecting == true)
	{
		this->m_bReconnecting = false;
		this->m_btState = 0;
	}
}

// dump 10D79D40 (FA:A6 / FA:A7)
void CReconnectSystem::Disable()
{
	this->m_bDisabled = true;
}

// dump 10D7DF40: removes every character of the main viewport with fake S2C C1 14 packets; with bSaveServer keeps the
// server index of the main for the reconnection
void CReconnectSystem::ClearViewport(bool bSaveServer)
{
	if (bSaveServer == true)
	{
		this->m_iServerIndex = *(int*)(MAIN_SERVER_INDEX);
	}

	BYTE btPacket[0x104];
	int iIndex = 0;

	while (iIndex < RECONNECT_MAX_CHARACTER)
	{
		PMSG_VIEWPORT_DESTROY_COUNT* lpHead = (PMSG_VIEWPORT_DESTROY_COUNT*)btPacket;
		int iSize = sizeof(PMSG_VIEWPORT_DESTROY_COUNT);

		lpHead->h.c = 0xC1;
		lpHead->h.headcode = 0x14;
		lpHead->btCount = 0;

		for (; iIndex < RECONNECT_MAX_CHARACTER; iIndex++)
		{
			void* lpManager = ((tMainCharacterManager)MAIN_CHARACTER_MANAGER)();
			BYTE* lpCharacter = ((tMainGetCharacter)MAIN_GET_CHARACTER)(lpManager, iIndex);

			if (lpCharacter == NULL || lpCharacter[0x325C] == 0)
			{
				continue;
			}

			if (iSize + (int)sizeof(PMSG_VIEWPORT_DESTROY) > 0x100)
			{
				break;
			}

			WORD wKey = *(WORD*)(lpCharacter + 0x46);
			PMSG_VIEWPORT_DESTROY* lpInfo = (PMSG_VIEWPORT_DESTROY*)&btPacket[iSize];

			lpInfo->NumberH = HIBYTE(wKey);
			lpInfo->NumberL = LOBYTE(wKey);
			iSize += sizeof(PMSG_VIEWPORT_DESTROY);
			lpHead->btCount++;
		}

		lpHead->h.size = (BYTE)iSize;

		gProtocolParse.m_lpProtocolCore(0x14, btPacket, iSize, 0);
	}
}

// dump 10D7EC70: C1 F4:03 of the connect server (IP[16] +4, port +20), the host name is resolved (10DBA730)
void CReconnectSystem::SaveServerAddress(char* lpszIp, WORD wPort)
{
	if (lpszIp == NULL)
	{
		return;
	}

	// Both callers pass the packet IP[16] field. Terminate a bounded copy before any string API.
	char szIp[16] = { 0 };
	memcpy(szIp, lpszIp, sizeof(szIp) - 1);
	in_addr Addr;

	if (inet_pton(AF_INET, szIp, &Addr) != 1)
	{
		hostent* lpHost = gethostbyname(szIp);

		if (lpHost != NULL)
		{
			strncpy(szIp, inet_ntoa(**(in_addr**)lpHost->h_addr_list), sizeof(szIp) - 1);
			szIp[sizeof(szIp) - 1] = 0;
			memcpy(lpszIp, szIp, sizeof(szIp));
		}
	}

	strncpy(this->m_szServerIp, szIp, 15);
	this->m_szServerIp[15] = 0;
	this->m_wServerPort = wPort;
}

// dump 10D77800: C1 B7:15 sent by the main
void CReconnectSystem::SaveCharacterJoin(BYTE* lpMsg)
{
	gCharacterInfo.SetName((char*)&lpMsg[4]);	// dump 10D1B380

	memcpy(this->m_btCharacterJoin, &lpMsg[4], sizeof(this->m_btCharacterJoin));
}

// dump 10D7D0B0
void CReconnectSystem::SetAccount(const char* lpszAccount)
{
	memcpy(this->m_szAccount, lpszAccount, sizeof(this->m_szAccount));
}

// dump 10D7D1F0
void CReconnectSystem::SetPassword(const char* lpszPassword)
{
	memcpy(this->m_szPassword, lpszPassword, sizeof(this->m_szPassword));
}

// CWindowProc 10DBC9B2..10DBC9F4 / 10DBCA73..10DBCAB1 (Launcher / Runner command line: account password server).
// The dump copies 10 / 20 bytes from the arguments as they are; here the bytes after the end of each argument are 0.
void CReconnectSystem::SetAutoLogin(const char* lpszAccount, const char* lpszPassword, int iServerCode)
{
	memset(this->m_szAccount, 0, sizeof(this->m_szAccount));
	memset(this->m_szPassword, 0, sizeof(this->m_szPassword));

	strncpy(this->m_szAccount, lpszAccount, sizeof(this->m_szAccount));
	strncpy(this->m_szPassword, lpszPassword, sizeof(this->m_szPassword));

	this->m_wAutoServerCode = (WORD)iServerCode;
	this->m_bAutoServerSelect = true;
}

// dump 10D7D220 + 10D77F20 (after every login of the main)
void CReconnectSystem::ClearLoginState()
{
	this->m_bDisabled = false;
	InterlockedExchange(&this->m_btReloginPending, 0);
}

// dump 10D7E870: "reconnecting" window, drawn at the end of the UI render (10D733C0)
void CReconnectSystem::Render()
{
	if (this->m_lpThread == NULL || this->m_bReconnecting == false)
	{
		return;
	}

	glPushAttrib(0xFFFFF);
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glEnable(GL_TEXTURE_2D);
	glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
	glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
	glDepthMask(GL_FALSE);

	char szText[100];

	memset(szText, 0, sizeof(szText));

	tMainRenderBitmap lpRenderBitmap = (tMainRenderBitmap)0x00C4A185;

	lpRenderBitmap(100130, 215.5f, 72.0f, 209.0f, 80.0f);
	lpRenderBitmap(31833, 240.0f, 108.0f, 160.0f, 18.0f);

	if (GetTickCount() - this->m_dwRenderTick > 75)
	{
		this->m_fRenderProgress = (this->m_fRenderProgress < 150.0f) ? (this->m_fRenderProgress + 1.0f) : 0.0f;
		this->m_dwRenderTick = GetTickCount();
	}

	lpRenderBitmap(31834, 245.0f, 113.0f, this->m_fRenderProgress, 8.0f);

	// the text of the state: section 6, index 2 (connecting), 3 (login), 4 (rejoin), 5 (other)
	int iText = (this->m_btState <= 2) ? (this->m_btState + 2) : 5;
	std::string strText = gLanguage.GetText(LANGUAGE_RECONNECT, iText);

	strncpy(szText, strText.c_str(), sizeof(szText) - 1);

	((tMainRenderText)0x00C5AA70)(szText, 230, 97, -1, 0, 3, 160.0f, 0);

	glPopAttrib();
}
