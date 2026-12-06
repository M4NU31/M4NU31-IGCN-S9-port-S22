//////////////////////////////////////////////////////////////////////
// ReconnectSystem.h
// S22 reconnection of the client, dump IGC.dll 22.1.1.0 T4: RTTI CReconnectSystem (vftable 10E8B50C), global object 10FDAEDC.
// Replaces the 9.5 ReconnectSystem (S9 main addresses).
//
// Flow:
// - The main "> Connection closed." (0x1630777) jumps here: unless the server disabled it (FA:0D / FA:A5 / FA:A6 / FA:A7) the
//   viewport is cleared (fake S2C 14), the C3/C4 sessions are closed and the reconnection starts (m_bReconnecting).
// - A thread (10D7EAB0) connects a new socket to the GS of the last C1 F4:03 (or to the launcher proxy address) when
//   m_btConnectRequest is set; the frame hook (CWindowProc 10DBBF80 -> Tick 10D7ECA0) gives the socket to the main
//   (WSAAsyncSelect on the main window), the GS answers the FB handshake, then the client relogs (F3:03 after C1 90:02, or
//   FA:E3 + server side kick when the old session still exists), asks for the character list (B7:16) and rejoins with the
//   saved C1 B7:15.
// - Every state has a timeout (5 s / 5 s / 10 s) that restarts the connection; after ServerInfo.bmd Reconnect MaxTime the
//   client shows a message and exits. The render hook (10D733C0) draws the "reconnecting" window (10D7E870).
//////////////////////////////////////////////////////////////////////

#ifndef RECONNECTSYSTEM_H
#define RECONNECTSYSTEM_H

// main.exe addresses (main_dump_SCY.exe)
#define MAIN_SERVER_INDEX			0x0733D71C	// int: server picked by the main (rand() % 400 at 0xFFEFE8)
#define MAIN_SELECT_SERVER_HOOK		0x00FFEFE8	// mov [0x733D71C], edx / push [0x733D71C]
#define MAIN_SELECT_SERVER_RETURN	0x00FFEFF4
#define MAIN_CONNECTION_CLOSED		0x01630777	// mov dword ptr [0xC139400], 1 / push "> Connection closed. "
#define MAIN_CONNECTION_CLOSED_FLAG	0x0C139400
#define MAIN_CONNECTION_CLOSED_NEXT	0x01630781	// main path of the closed connection (message box)
#define MAIN_CONNECTION_CLOSED_SKIP	0x016308AD	// end of that path (the reconnect system takes over)
#define MAIN_WINDOW					0x0733D180	// HWND of the main (stored after CreateWindow 0xFBBD12, 0xFB8916)
#define MAIN_CHARACTER_MANAGER		0x0069BD81	// returns the character manager (cdecl, no arguments)
#define MAIN_GET_CHARACTER			0x006DF2A0	// manager->GetCharacter(index) (__thiscall, index 0..399)

typedef void* (__cdecl * tMainCharacterManager)();
typedef BYTE* (__thiscall * tMainGetCharacter)(void* lpManager, int iIndex);
#define MAIN_GET_HERO				0x0069BCF4	// returns the hero character (cdecl)
#define MAIN_REJOIN_FLAG			0x0733D57C	// set to 1 by the rejoin (10D7EB50)
#define MAIN_RECONNECT_RESET		0x02091350	// cleared when the new socket is given to the main

#define RECONNECT_MAX_CHARACTER		400		// dump 10D7DF40: characters of the main manager
#define RECONNECT_STATE_TIMEOUT		5000	// dump 10D7ECA0: states 0 and 1 (ms)
#define RECONNECT_REJOIN_TIMEOUT	10000	// dump 10D7ECA0: state 2 (ms)

class CReconnectSystem
{
public:
	CReconnectSystem();				// dump 10D7DCF0
	virtual ~CReconnectSystem();	// dump 10D7DDE0

	void Init();					// dump 10D7E260
	void Tick();					// dump 10D7ECA0 (frame hook of CWindowProc 10DBBF80)
	void Render();					// dump 10D7E870 (render hook 10D733C0)

	void OnServerSelect();			// dump 10D7EA90 (hook 0xFFEFE8)
	void OnConnectionClosed();		// dump 10D7E700 (hook 0x1630777)
	void OnHandshake();				// dump 10D7E520 (FB handshake done on a new socket)
	void OnCharacterList();			// dump 10D7CB60 (C2 41:04)
	void OnJoinResult(BYTE* lpMsg);	// dump 10D7CDD0 (C1 90:02)
	void OnLoginResult(BYTE* lpMsg);	// dump 10D79F40 (C1 90:FE)
	void OnCharacterInfo();			// dump 10D795E0 tail (C1 41:08: the rejoin is done)
	void Disable();					// dump 10D79D40 (FA:A6 / FA:A7)

	void ClearViewport(bool bSaveServer);			// dump 10D7DF40
	void SaveServerAddress(char* lpszIp, WORD wPort);	// dump 10D7EC70 (C1 F4:03)
	void SaveCharacterJoin(BYTE* lpMsg);			// dump 10D77800 (C1 B7:15 sent by the main)
	void SetAccount(const char* lpszAccount);		// dump 10D7D0B0
	void SetPassword(const char* lpszPassword);		// dump 10D7D1F0
	void SetAutoLogin(const char* lpszAccount, const char* lpszPassword, int iServerCode);	// CWindowProc 10DBC9B2 / 10DBCA73
	char* GetCharacterName() { return (char*)this->m_btCharacterJoin; }	// 10 bytes, read by CWindowProc 10DBCE32
	void ClearLoginState();							// dump 10D7D220 + 10D77F20

	bool IsReconnecting() { return this->m_bReconnecting; }	// dump 10D7CB30
	bool IsAutoServerSelect() { return this->m_bAutoServerSelect; }	// dump 10D7CB50 (+0x5B)
	WORD GetAutoServerCode() { return this->m_wAutoServerCode; }
	bool IsMuHelperActive() { return this->m_bMuHelperActive; }
	void SetMuHelperActive(bool bActive) { this->m_bMuHelperActive = bActive; }

private:
	void ThreadProc();				// dump 10D7EAB0
	void Connect();					// dump 10D7E0D0
	static int ConnectSocket(char* lpszIp, WORD wPort);	// dump 10D7E040
	void GiveSocket();				// dump 10D7E590
	void CheckRejoin();				// dump 10D7E560
	void ScheduleRejoin();			// dump 10D7EB30
	void SendRejoin();				// dump 10D7EB50
	void SendReconnectForce();		// dump 10D7EC10 (C1 FA:E3)
	void SendRelogin();				// dump 10D7E380 (C1 F3:03 from the saved account)
	void SetStateTime(DWORD dwTime);	// dump 10D7DED0
	void ClearRejoinTime();			// dump 10D7DF30
	void Restart();					// dump 10D7ECA0 timeout block

public:
	bool m_bDisabled;					// +0x04 (10FDAEE0) the server disabled the reconnection (FA:0D / FA:A5 / FA:A6 / FA:A7)
	BYTE m_btState;						// +0x05 (10FDAEE1) 0 connecting, 1 login sent, 2 rejoin sent
	volatile LONG m_dwStateTime;		// +0x08 (10FDAEE4) GetTickCount of the last state change
	DWORD m_dwRejoinTime;				// +0x0C GetTickCount + 500 of the scheduled rejoin, 0 none
	DWORD m_dwCloseTime;				// +0x10 (10FDAEEC) GetTickCount of the closed connection
	int m_iServerIndex;					// +0x14 (10FDAEF0) main server index saved at the disconnection, -1 none
	char m_szServerIp[16];				// +0x18 GS address of the last C1 F4:03
	WORD m_wServerPort;					// +0x28
	WORD m_wAutoServerCode;				// +0x2C (10FDAF08) server code of the automatic F4:03 (CWindowProc 10DBC9EF / 10DBCAAC)
	bool m_bReconnecting;				// +0x30 (10FDAF0C)
	char m_szAccount[10];				// +0x31 account of the last login (as the main sends it, BuxConvert'ed)
	char m_szPassword[20];				// +0x3B password of the last login (as the main sends it, BuxConvert'ed)
	BYTE m_btCharacterJoin[11];			// +0x4F body of the last C1 B7:15 (8 + 2 + 1 bytes)
	bool m_bMuHelperActive;				// +0x5A (10FDAF36) set by S2C BF:51
	bool m_bAutoServerSelect;			// +0x5B (10FDAF37) answer the server list with m_wAutoServerCode
	char m_szProxyIp[16];				// +0x5C launcher proxy address (writer not recovered in inspected source/captures; 10D7DD22 clears only the WORD port at +0x6C; retained ServerInfo runs observed no address write before error/quota stops, without proving global absence; no VM-only attribution: _port\tools\emu\t_launcher_20261028.txt)
	WORD m_wProxyPort;					// +0x6C
	volatile LONG m_btConnectRequest;	// +0x6E (10FDAF4A) the thread connects when set (dump: byte)
	volatile LONG m_btReloginPending;	// +0x6F the new socket is the saved GS: send FA:E3 after the handshake (dump: byte)
	volatile LONG m_iNewSocket;			// +0x70 socket connected by the thread, -1 none
	bool m_bProxyConnect;				// +0x74 the new socket is the proxy address
	void* m_lpThread;					// +0x78 std::thread of ThreadProc
	volatile LONG m_bStop;				// +0x7C stops the thread (dump: byte)
	DWORD m_dwConnectionClosedReturn;	// +0x80 (10FDAF5C) where the stub of 0x1630777 goes on
	DWORD m_dwRenderTick;				// +0x84 (10FDAF60)
	float m_fRenderProgress;			// +0x88 (10FDAF64) width of the progress bar, 0..150
};

extern CReconnectSystem gReconnectSystem;	// dump 10FDAEDC

#endif
