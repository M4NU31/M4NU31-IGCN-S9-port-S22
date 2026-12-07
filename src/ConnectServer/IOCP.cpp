// Giocp.cpp
//------------------------------------------
// Decompiled by Deathway
// Date : 2007-03-09
//------------------------------------------

// GS-N 0.99.60T 0x00473020 - Status : Completed :)
//	GS-N	1.00.18	JPN	0x00489FD0	-	Completed
#include "stdafx.h"
#include "IOCP.h"
#include "TLog.h"
#include "Engine.h"
#include "protocol.h"
#include "ConnectServer.h"
#include "Config.h"
#include "ServerData.h"	// g_ServerMng (server list sent on connect)

// dump 14008BB00: the accept thread (14008BD70) on the port
bool CIOCP::CreateGIocp(int server_port)
{
	DWORD ThreadID;

	this->g_ServerPort = server_port;
	this->g_IocpThreadHandle = CreateThread(NULL, 0, IocpServerWorkerEP, this, 0, &ThreadID);

	if ( this->g_IocpThreadHandle == NULL )
	{
		g_Log.Add("CreateThread() failed with error %d", GetLastError());
		return false;
	}

	return true;
}

// dump 14008BB70 (WM_DESTROY)
void CIOCP::DestroyGIocp()
{
	closesocket(this->g_Listen);

	for ( DWORD dwCPU = 0; dwCPU < this->g_dwThreadCount; dwCPU++ )
	{
		TerminateThread(this->g_ThreadHandles[dwCPU], 0);
	}

	TerminateThread(this->g_IocpThreadHandle, 0);

	if ( this->g_CompletionPort != NULL )
	{
		CloseHandle(this->g_CompletionPort);
		this->g_CompletionPort = NULL;
	}
}

// dump 14008BC00. The bind / listen part is virtualized (14008BC72 / 14008BD00); emulated: bind to INADDR_ANY and
// the port, listen with a backlog of 5. A port in use closes the main window (14008BCD1).
bool CIOCP::CreateListenSocket()
{
	sockaddr_in InternetAddr;

	this->g_Listen = WSASocket(AF_INET, SOCK_STREAM, IPPROTO_TCP, NULL, 0, WSA_FLAG_OVERLAPPED);

	if ( this->g_Listen == INVALID_SOCKET )
	{
		g_Log.Add("WSASocket() failed with error %d", WSAGetLastError());
		return false;
	}

	InternetAddr.sin_family = AF_INET;
	InternetAddr.sin_addr.S_un.S_addr = htonl(INADDR_ANY);
	InternetAddr.sin_port = htons((u_short)this->g_ServerPort);

	if ( bind(this->g_Listen, (sockaddr*)&InternetAddr, sizeof(InternetAddr)) == SOCKET_ERROR )
	{
		g_Log.MsgBox("Bind error, TCP port [%d] already in use.", this->g_ServerPort);
		SendMessage(hWnd, WM_CLOSE, 0, 0);
		return false;
	}

	if ( listen(this->g_Listen, 5) == SOCKET_ERROR )
	{
		g_Log.Add("listen() failed with error %d", WSAGetLastError());
		return false;
	}

	return true;
}

// dump 14008BD70: critical section, completion port, 2 workers per processor (16 at most), listen socket, then the
// accept loop: IP limit, free index, completion port, user, first WSARecv and the C1:00 result.
DWORD CIOCP::IocpServerWorker()
{
	SYSTEM_INFO SystemInfo;
	DWORD ThreadID;
	SOCKET Accept;
	int ClientIndex;
	sockaddr_in cAddr;
	int cAddrlen = sizeof(cAddr);
	DWORD RecvBytes;
	DWORD Flags = 0;
	bool bStarted = true;

	InitializeCriticalSection(&this->criti);
	GetSystemInfo(&SystemInfo);

	this->g_dwThreadCount = SystemInfo.dwNumberOfProcessors * 2;

	if ( this->g_dwThreadCount > MAX_IO_THREAD_HANDLES )
	{
		this->g_dwThreadCount = MAX_IO_THREAD_HANDLES;
	}

	this->g_CompletionPort = CreateIoCompletionPort(INVALID_HANDLE_VALUE, NULL, 0, 0);

	if ( this->g_CompletionPort == NULL )
	{
		g_Log.Add("CreateIoCompletionPort failed with error: %d", GetLastError());
		bStarted = false;
	}

	for ( DWORD n = 0; bStarted == true && n < this->g_dwThreadCount; n++ )
	{
		HANDLE hThread = CreateThread(NULL, 0, ServerWorkerThreadEP, this, 0, &ThreadID);

		if ( hThread == NULL )
		{
			g_Log.Add("CreateThread() failed with error %d", GetLastError());
			bStarted = false;
			break;
		}

		this->g_ThreadHandles[n] = hThread;
		CloseHandle(hThread);
	}

	if ( bStarted == true && this->CreateListenSocket() == true )
	{
		while ( true )
		{
			Accept = WSAAccept(this->g_Listen, (sockaddr*)&cAddr, &cAddrlen, NULL, 0);

			if ( Accept == INVALID_SOCKET )
			{
				EnterCriticalSection(&this->criti);

				int iError = WSAGetLastError();

				if ( iError == WSAENOTSOCK )
				{
					g_Log.Add("WSAAccept() Error 10038 - ReCreateListenSocket");
					closesocket(this->g_Listen);
					this->g_Listen = Accept;

					if ( this->CreateListenSocket() == false )
					{
						g_Log.Add("WSAAccept() ReCreateListenSocket Error");
					}
				}
				else
				{
					g_Log.Add("WSAAccept() failed with error %d", iError);
				}

				LeaveCriticalSection(&this->criti);
				continue;
			}

			EnterCriticalSection(&this->criti);

			if ( g_UserMng.GetIPCount(inet_ntoa(cAddr.sin_addr)) >= (int)g_Config.MaxConnectionsPerIP &&
				 _stricmp(inet_ntoa(cAddr.sin_addr), g_Config.LauncherProxyWhiteListIP) != 0 )
			{
				g_Log.AddC(TColor::Red, "[IPCheck] Reached Maximum Allowed Connections for IP [%s]", inet_ntoa(cAddr.sin_addr));
				closesocket(Accept);
				LeaveCriticalSection(&this->criti);
				continue;
			}

			ClientIndex = g_UserMng.GetFreeIndex();

			if ( ClientIndex == -1 )
			{
				g_Log.AddC(TColor::Red, "error-L2 : ClientIndex = -1");
				closesocket(Accept);
				LeaveCriticalSection(&this->criti);
				continue;
			}

			if ( this->UpdateCompletionPort(Accept, ClientIndex) == false )
			{
				g_Log.AddC(TColor::Azure, "error-L1 : %d %d CreateIoCompletionPort failed with error %d", (int)Accept, ClientIndex, GetLastError());
				closesocket(Accept);
				LeaveCriticalSection(&this->criti);
				continue;
			}

			if ( g_UserMng.Add(Accept, ClientIndex, inet_ntoa(cAddr.sin_addr)) == -1 )
			{
				g_Log.AddC(TColor::Azure, "error-L1 : %d %d g_UserMngAdd() failed with error %d", (int)Accept, ClientIndex, GetLastError());
				LeaveCriticalSection(&this->criti);
				closesocket(Accept);
				continue;
			}

			_PER_SOCKET_CONTEXT * lpPerSocketContext = g_UserMng.GetUser(ClientIndex)->PerSocketContext;

			memset(&lpPerSocketContext->IOContext[0].Overlapped, 0, sizeof(WSAOVERLAPPED));
			memset(&lpPerSocketContext->IOContext[1].Overlapped, 0, sizeof(WSAOVERLAPPED));

			lpPerSocketContext->IOContext[0].wsabuf.buf = (char*)lpPerSocketContext->IOContext[0].Buffer;
			lpPerSocketContext->IOContext[0].wsabuf.len = MAX_IO_BUFFER_SIZE;
			lpPerSocketContext->IOContext[0].nTotalBytes = 0;
			lpPerSocketContext->IOContext[0].nSentBytes = 0;
			lpPerSocketContext->IOContext[0].nWaitIO = 0;
			lpPerSocketContext->IOContext[0].nSecondOfs = 0;
			lpPerSocketContext->IOContext[0].IOOperation = 0;
			// the dump points the send WSABUF to the send buffer (9.5: to the receive buffer)
			lpPerSocketContext->IOContext[1].wsabuf.buf = (char*)lpPerSocketContext->IOContext[1].Buffer;
			lpPerSocketContext->IOContext[1].wsabuf.len = MAX_IO_BUFFER_SIZE;
			lpPerSocketContext->IOContext[1].nTotalBytes = 0;
			lpPerSocketContext->IOContext[1].nSentBytes = 0;
			lpPerSocketContext->IOContext[1].nWaitIO = 0;
			lpPerSocketContext->IOContext[1].nSecondOfs = 0;
			lpPerSocketContext->IOContext[1].IOOperation = 1;
			lpPerSocketContext->m_socket = Accept;
			lpPerSocketContext->nIndex = ClientIndex;

			int nRet = WSARecv(Accept, &lpPerSocketContext->IOContext[0].wsabuf, 1, &RecvBytes, &Flags,
				&lpPerSocketContext->IOContext[0].Overlapped, NULL);

			if ( nRet == SOCKET_ERROR && WSAGetLastError() != WSA_IO_PENDING )
			{
				g_Log.AddC(TColor::Azure, "error-L1 : WSARecv() failed with error %d", WSAGetLastError());
				lpPerSocketContext->IOContext[0].nWaitIO = 4;
				this->CloseClient(lpPerSocketContext);
				LeaveCriticalSection(&this->criti);
				continue;
			}

			lpPerSocketContext->IOContext[0].nWaitIO = 1;
			lpPerSocketContext->dwIOCount++;

			LeaveCriticalSection(&this->criti);
			SCConnectResultSend(ClientIndex);
			// The S22 main can enter the server selection scene before it sends F4:06 (forum fix):
			// send the list right after the welcome when a GameServer is registered; later F4:06 requests still refresh it.
			if (g_ServerMng.GetConnectedServerCount() > 0)
			{
				SCSendServerList(ClientIndex);
			}
		}
	}

	if ( this->g_CompletionPort != NULL )
	{
		for ( DWORD i = 0; i < this->g_dwThreadCount; i++ )
		{
			PostQueuedCompletionStatus(this->g_CompletionPort, 0, 0, NULL);
		}

		CloseHandle(this->g_CompletionPort);
		this->g_CompletionPort = NULL;
	}

	if ( this->g_Listen != INVALID_SOCKET )
	{
		closesocket(this->g_Listen);
		this->g_Listen = INVALID_SOCKET;
	}

	return 1;
}

// dump 14008C3D0: completions of the users. The completion of a user whose socket is already INVALID_SOCKET is
// skipped before taking the critical section.
DWORD CIOCP::ServerWorkerThread()
{
	DWORD dwIoSize;
	ULONG_PTR ClientIndex = 0;
	LPOVERLAPPED lpOverlapped = NULL;
	DWORD RecvBytes;
	DWORD Flags;
	_PER_SOCKET_CONTEXT * lpPerSocketContext;
	_PER_IO_CONTEXT * lpIOContext;

	while ( true )
	{
		BOOL bSuccess = GetQueuedCompletionStatus(this->g_CompletionPort, &dwIoSize, &ClientIndex, &lpOverlapped, INFINITE);

		User * lpUser = g_UserMng.GetUser((int)ClientIndex);

		if ( lpUser->socket == INVALID_SOCKET )
		{
			// original defect, guarded: the dump drops this completion without counting it, so dwIOCount of a user
			// closed with operations in flight never comes back to 0. It is counted here: the index is reused only
			// when every operation of its context came back (CUserMng::GetFreeIndex).
			if ( lpOverlapped != NULL )
			{
				EnterCriticalSection(&this->criti);
				lpUser->PerSocketContext->dwIOCount--;
				LeaveCriticalSection(&this->criti);
			}

			continue;
		}

		if ( bSuccess == FALSE && lpOverlapped != NULL )
		{
			DWORD aError = GetLastError();

			if ( aError != ERROR_NETNAME_DELETED && aError != ERROR_CONNECTION_ABORTED && aError != ERROR_OPERATION_ABORTED &&
				 aError != ERROR_SEM_TIMEOUT && aError != ERROR_HOST_UNREACHABLE )
			{
				EnterCriticalSection(&this->criti);
				g_Log.Add("Error Thread : GetQueueCompletionStatus( %d )", GetLastError());
				LeaveCriticalSection(&this->criti);
				return 0;
			}
		}

		EnterCriticalSection(&this->criti);

		lpPerSocketContext = g_UserMng.GetUser((int)ClientIndex)->PerSocketContext;
		lpPerSocketContext->dwIOCount--;

		if ( dwIoSize == 0 )
		{
			this->CloseClient(lpPerSocketContext);
			LeaveCriticalSection(&this->criti);
			continue;
		}

		lpIOContext = (_PER_IO_CONTEXT *)lpOverlapped;

		if ( lpIOContext == NULL )
		{
			g_Log.Add("lpIoContext is NULL");
			LeaveCriticalSection(&this->criti);
			continue;
		}

		if ( lpIOContext->IOOperation == 1 )
		{
			lpIOContext->nSentBytes += dwIoSize;

			if ( lpIOContext->nSentBytes >= lpIOContext->nTotalBytes )
			{
				lpIOContext->nWaitIO = 0;

				if ( lpIOContext->nSecondOfs > 0 )
				{
					this->IoSendSecond(lpPerSocketContext);
				}
			}
			else
			{
				this->IoMoreSend(lpPerSocketContext);
			}
		}
		else if ( lpIOContext->IOOperation == 0 )
		{
			RecvBytes = 0;
			lpIOContext->nSentBytes += dwIoSize;

			if ( this->RecvDataParse(lpIOContext, lpPerSocketContext->nIndex) == false )
			{
				g_Log.Add("error-L1 : Socket Header error %d, %d", WSAGetLastError(), lpPerSocketContext->nIndex);
				this->CloseClient(lpPerSocketContext);
				LeaveCriticalSection(&this->criti);
				continue;
			}

			lpIOContext->nWaitIO = 0;
			Flags = 0;
			memset(&lpIOContext->Overlapped, 0, sizeof(WSAOVERLAPPED));
			lpIOContext->wsabuf.len = MAX_IO_BUFFER_SIZE - lpIOContext->nSentBytes;
			lpIOContext->IOOperation = 0;
			lpIOContext->wsabuf.buf = (char*)&lpIOContext->Buffer[lpIOContext->nSentBytes];

			if ( WSARecv(lpPerSocketContext->m_socket, &lpIOContext->wsabuf, 1, &RecvBytes, &Flags, &lpIOContext->Overlapped, NULL) == SOCKET_ERROR &&
				 WSAGetLastError() != WSA_IO_PENDING )
			{
				g_Log.Add("WSARecv() failed with error %d", WSAGetLastError());
				this->CloseClient(lpPerSocketContext);
				LeaveCriticalSection(&this->criti);
				continue;
			}

			lpPerSocketContext->dwIOCount++;
			lpIOContext->nWaitIO = 1;
		}

		LeaveCriticalSection(&this->criti);
	}

	return 1;
}

// dump 14008C6A0: C1 / C2 packets of the receive buffer, anti-flood per user, then CSProtocolCore
bool CIOCP::RecvDataParse(_PER_IO_CONTEXT * lpIOContext, int uIndex)
{
	unsigned char * recvbuf;
	int lOfs;
	int size;
	BYTE headcode;

	if ( lpIOContext->nSentBytes < 3 )
	{
		return true;
	}

	lOfs = 0;
	recvbuf = lpIOContext->Buffer;

	while ( true )
	{
		// only C1 / C2 (dump 14008C709), C3 / C4 are a header error
		if ( recvbuf[lOfs] == 0xC1 )
		{
			size = recvbuf[lOfs+1];
			headcode = recvbuf[lOfs+2];
		}
		else if ( recvbuf[lOfs] == 0xC2 )
		{
			size = recvbuf[lOfs+1] * 256;
			size |= recvbuf[lOfs+2];
			headcode = recvbuf[lOfs+3];
		}
		else
		{
			g_Log.Add("error-L1 : Header error (%s %d)lOfs:%d, size:%d", "giocp.cpp", 456, lOfs, lpIOContext->nSentBytes);
			lpIOContext->nSentBytes = 0;
			return false;
		}

		if ( size == 0 )
		{
			g_Log.Add("error-L1 : size %d", size);
			return false;
		}

		if ( size <= lpIOContext->nSentBytes )
		{
			User * lpUser = g_UserMng.GetUser(uIndex);

			lpUser->PacketCount++;

			if ( lpUser->PacketCount >= (int)g_Config.MaxPacketsPerSecond && strcmp(lpUser->IP, g_Config.LauncherProxyWhiteListIP) != 0 )
			{
				// the dump prints the address of the IP with %d
				g_Log.AddC(TColor::Red, "[ANTI-FLOOD] Packets Per Second: %d / %d, IP: %d", lpUser->PacketCount, g_Config.MaxPacketsPerSecond, (int)(INT_PTR)lpUser->IP);
				this->CloseClient(uIndex);
				return false;
			}

			CSProtocolCore(headcode, &recvbuf[lOfs], size, uIndex);

			lOfs += size;
			lpIOContext->nSentBytes -= size;

			if ( lpIOContext->nSentBytes <= 0 )
			{
				return true;
			}
		}
		else if ( lOfs > 0 )
		{
			if ( lpIOContext->nSentBytes < 1 )
			{
				g_Log.Add("error-L1 : recvbuflen 1 %s %d", "giocp.cpp", 496);
				return true;
			}

			if ( lpIOContext->nSentBytes < MAX_IO_BUFFER_SIZE )
			{
				memmove(recvbuf, &recvbuf[lOfs], lpIOContext->nSentBytes);
				g_Log.Add("Message copy %d", lpIOContext->nSentBytes);
			}

			return true;
		}
		else
		{
			return true;
		}
	}
}

// dump 14008C910: only C1 / C2 packets with a size (14008C93A), a send in flight queues the packet in BufferSecond
bool CIOCP::DataSend(int aIndex, unsigned char* lpMsg, DWORD dwSize)
{
	DWORD SendBytes;

	if ( aIndex < 0 || aIndex > MAX_USER - 1 )
	{
		return true;
	}

	EnterCriticalSection(&this->criti);

	if ( lpMsg[0] != 0xC1 && lpMsg[0] != 0xC2 )
	{
		g_Log.AddC(TColor::Red, "[ERROR] Trying to send packet without HEADER (%s)", g_UserMng.GetUser(aIndex)->IP);
		LeaveCriticalSection(&this->criti);
		return false;
	}

	User * lpUser = g_UserMng.GetUser(aIndex);

	if ( dwSize == 0 )
	{
		g_Log.AddC(TColor::Red, "[ERROR] Trying to send packet without SIZE (%s)", lpUser->IP);
		LeaveCriticalSection(&this->criti);
		return false;
	}

	if ( lpUser->Connected == false )
	{
		LeaveCriticalSection(&this->criti);
		return false;
	}

	_PER_SOCKET_CONTEXT * lpPerSocketContext = lpUser->PerSocketContext;

	if ( dwSize > MAX_IO_BUFFER_SIZE )
	{
		g_Log.Add("Error : Max msg(%d) %s %d", dwSize, "giocp.cpp", 553);
		this->CloseClient(aIndex);
		LeaveCriticalSection(&this->criti);
		return false;
	}

	_PER_IO_CONTEXT * lpIoCtxt = &lpPerSocketContext->IOContext[1];

	if ( lpIoCtxt->nWaitIO > 0 )
	{
		if ( (lpIoCtxt->nSecondOfs + dwSize) > MAX_IO_BUFFER_SIZE - 1 )
		{
			g_Log.Add("(%d)error-L2 MAX BUFFER OVER %d %d %d [%s]", aIndex, lpIoCtxt->nTotalBytes, lpIoCtxt->nSecondOfs, dwSize, lpUser->IP);
			lpIoCtxt->nWaitIO = 0;
			this->CloseClient(aIndex);
			LeaveCriticalSection(&this->criti);
			return true;
		}

		memcpy(&lpIoCtxt->BufferSecond[lpIoCtxt->nSecondOfs], lpMsg, dwSize);
		lpIoCtxt->nSecondOfs += dwSize;
		LeaveCriticalSection(&this->criti);
		return true;
	}

	lpIoCtxt->nTotalBytes = 0;

	if ( lpIoCtxt->nSecondOfs > 0 )
	{
		memcpy(lpIoCtxt->Buffer, lpIoCtxt->BufferSecond, lpIoCtxt->nSecondOfs);
		lpIoCtxt->nTotalBytes = lpIoCtxt->nSecondOfs;
		lpIoCtxt->nSecondOfs = 0;
	}

	if ( (lpIoCtxt->nTotalBytes + dwSize) > MAX_IO_BUFFER_SIZE - 1 )
	{
		g_Log.Add("(%d)error-L2 MAX BUFFER OVER %d %d [%s]", aIndex, lpIoCtxt->nTotalBytes, dwSize, lpUser->IP);
		lpIoCtxt->nWaitIO = 0;
		this->CloseClient(aIndex);
		LeaveCriticalSection(&this->criti);
		return false;
	}

	memcpy(&lpIoCtxt->Buffer[lpIoCtxt->nTotalBytes], lpMsg, dwSize);
	lpIoCtxt->nTotalBytes += dwSize;
	lpIoCtxt->wsabuf.len = lpIoCtxt->nTotalBytes;
	lpIoCtxt->wsabuf.buf = (char*)lpIoCtxt->Buffer;
	lpIoCtxt->nSentBytes = 0;
	lpIoCtxt->IOOperation = 1;

	if ( WSASend(lpUser->socket, &lpIoCtxt->wsabuf, 1, &SendBytes, 0, &lpIoCtxt->Overlapped, NULL) == SOCKET_ERROR )
	{
		if ( WSAGetLastError() != WSA_IO_PENDING )
		{
			lpIoCtxt->nWaitIO = 0;
			this->CloseClient(aIndex);
			LeaveCriticalSection(&this->criti);
			return false;
		}

		// original defect, guarded: the dump counts only the sends done at once, a pending send also comes back
		// through the completion port (see CUserMng::GetFreeIndex)
		lpPerSocketContext->dwIOCount++;
	}
	else
	{
		lpPerSocketContext->dwIOCount++;
	}

	lpIoCtxt->nWaitIO = 1;
	LeaveCriticalSection(&this->criti);
	return true;
}

// dump 14008CC30: the packets queued in BufferSecond while a send was in flight
bool CIOCP::IoSendSecond(_PER_SOCKET_CONTEXT * lpPerSocketContext)
{
	DWORD SendBytes;
	int aIndex;
	_PER_IO_CONTEXT * lpIoCtxt;

	EnterCriticalSection(&this->criti);
	aIndex = lpPerSocketContext->nIndex;
	lpIoCtxt = &lpPerSocketContext->IOContext[1];

	// the client may have gone while this send was queued: its socket is closed and its slot may be free or reused
	if (g_UserMng.GetUser(aIndex)->Connected == false || g_UserMng.GetUser(aIndex)->socket != lpPerSocketContext->m_socket)
	{
		lpIoCtxt->nSecondOfs = 0;
		lpIoCtxt->nWaitIO = 0;
		LeaveCriticalSection(&this->criti);
		return false;
	}

	if ( lpIoCtxt->nWaitIO > 0 )
	{
		LeaveCriticalSection(&this->criti);
		return false;
	}

	lpIoCtxt->nTotalBytes = 0;

	if ( lpIoCtxt->nSecondOfs > 0 )
	{
		memcpy(lpIoCtxt->Buffer, lpIoCtxt->BufferSecond, lpIoCtxt->nSecondOfs);
		lpIoCtxt->nTotalBytes = lpIoCtxt->nSecondOfs;
		lpIoCtxt->nSecondOfs = 0;
	}
	else
	{
		LeaveCriticalSection(&this->criti);
		return false;
	}

	lpIoCtxt->wsabuf.len = lpIoCtxt->nTotalBytes;
	lpIoCtxt->wsabuf.buf = (char*)lpIoCtxt->Buffer;
	lpIoCtxt->nSentBytes = 0;
	lpIoCtxt->IOOperation = 1;

	if ( WSASend(g_UserMng.GetUser(aIndex)->socket, &lpIoCtxt->wsabuf, 1, &SendBytes, 0, &lpIoCtxt->Overlapped, NULL) == SOCKET_ERROR )
	{
		if ( WSAGetLastError() != WSA_IO_PENDING )
		{
			// the dump logs a fixed number (679) where 9.5 logged the index
			int iError = WSAGetLastError();

			// the peer closed the connection (the launcher checks the port every 30 s and closes at once): not an error
			if (iError != WSAECONNABORTED && iError != WSAECONNRESET)
			{
				g_Log.Add("WSASend(%d) failed with error %d %s ", 679, iError, g_UserMng.GetUser(aIndex)->IP);
			}
			this->CloseClient(aIndex);
			LeaveCriticalSection(&this->criti);
			return false;
		}

		// original defect, guarded: see DataSend
		lpPerSocketContext->dwIOCount++;
	}
	else
	{
		lpPerSocketContext->dwIOCount++;
	}

	lpIoCtxt->nWaitIO = 1;
	LeaveCriticalSection(&this->criti);
	return true;
}

// dump 14008CDC0: the rest of a partial send
bool CIOCP::IoMoreSend(_PER_SOCKET_CONTEXT * lpPerSocketContext)
{
	DWORD SendBytes;
	int aIndex;
	_PER_IO_CONTEXT * lpIoCtxt;

	EnterCriticalSection(&this->criti);
	aIndex = lpPerSocketContext->nIndex;
	lpIoCtxt = &lpPerSocketContext->IOContext[1];

	// the client may have gone while this send was queued: its socket is closed and its slot may be free or reused
	if (g_UserMng.GetUser(aIndex)->Connected == false || g_UserMng.GetUser(aIndex)->socket != lpPerSocketContext->m_socket)
	{
		lpIoCtxt->nSecondOfs = 0;
		lpIoCtxt->nWaitIO = 0;
		LeaveCriticalSection(&this->criti);
		return false;
	}

	if ( (lpIoCtxt->nTotalBytes - lpIoCtxt->nSentBytes) < 0 )
	{
		LeaveCriticalSection(&this->criti);
		return false;
	}

	lpIoCtxt->wsabuf.len = lpIoCtxt->nTotalBytes - lpIoCtxt->nSentBytes;
	lpIoCtxt->wsabuf.buf = (char*)&lpIoCtxt->Buffer[lpIoCtxt->nSentBytes];
	lpIoCtxt->IOOperation = 1;

	if ( WSASend(g_UserMng.GetUser(aIndex)->socket, &lpIoCtxt->wsabuf, 1, &SendBytes, 0, &lpIoCtxt->Overlapped, NULL) == SOCKET_ERROR )
	{
		if ( WSAGetLastError() != WSA_IO_PENDING )
		{
			// the dump logs a fixed number (718) where 9.5 logged the index
			int iError = WSAGetLastError();

			// the peer closed the connection (the launcher checks the port every 30 s and closes at once): not an error
			if (iError != WSAECONNABORTED && iError != WSAECONNRESET)
			{
				g_Log.Add("WSASend(%d) failed with error %d %s ", 718, iError, g_UserMng.GetUser(aIndex)->IP);
			}
			this->CloseClient(aIndex);
			LeaveCriticalSection(&this->criti);
			return false;
		}

		// original defect, guarded: see DataSend
		lpPerSocketContext->dwIOCount++;
	}
	else
	{
		lpPerSocketContext->dwIOCount++;
	}

	lpIoCtxt->nWaitIO = 1;
	LeaveCriticalSection(&this->criti);
	return true;
}

// dump 14008CF00
bool CIOCP::UpdateCompletionPort(SOCKET sd, int ClientIndex)
{
	HANDLE cp = CreateIoCompletionPort((HANDLE)sd, this->g_CompletionPort, ClientIndex, 0);

	if ( cp == NULL )
	{
		g_Log.Add("CreateIoCompletionPort: %d", GetLastError());
		return false;
	}

	g_UserMng.GetUser(ClientIndex)->PerSocketContext->dwIOCount = 0;
	return true;
}

// dump 14008CF70: the user is freed even when its socket was already closed
void CIOCP::CloseClient(_PER_SOCKET_CONTEXT * lpPerSocketContext)
{
	if ( lpPerSocketContext == NULL )
	{
		return;
	}

	int index = lpPerSocketContext->nIndex;

	if ( index < 0 || index > MAX_USER - 1 )
	{
		return;
	}

	User * lpUser = g_UserMng.GetUser(index);

	if ( lpUser->socket != INVALID_SOCKET )
	{
		if ( closesocket(lpUser->socket) == SOCKET_ERROR && WSAGetLastError() != WSAENOTSOCK )
		{
			return;
		}

		lpUser->socket = INVALID_SOCKET;
	}

	g_UserMng.Delete(index);
}

// dump 14008CFF0: closes the socket and frees the user at once, also while a WSARecv / WSASend of it is still in the
// completion port (9.5 only closed the socket and freed the user when the completion came back). The index is not
// reused before those operations come back: original defect, guarded in CUserMng::GetFreeIndex / ServerWorkerThread.
void CIOCP::CloseClient(int index)
{
	if ( index < 0 || index > MAX_USER - 1 )
	{
		g_Log.Add("error-L1 : CloseClient index error");
		return;
	}

	if ( g_UserMng.GetUser(index)->Connected == false )
	{
		g_Log.Add("error-L1 : CloseClient connect error");
		return;
	}

	EnterCriticalSection(&this->criti);

	User * lpUser = g_UserMng.GetUser(index);

	if ( lpUser->socket != INVALID_SOCKET )
	{
		closesocket(lpUser->socket);
		lpUser->socket = INVALID_SOCKET;
		g_UserMng.Delete(index);
	}

	LeaveCriticalSection(&this->criti);
}


//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

