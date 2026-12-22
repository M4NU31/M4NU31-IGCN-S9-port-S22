//////////////////////////////////////////////////////////////////////
// giocp.cpp
// S22: IOCP server of the dump (file name "giocp.cpp" in the dump strings, 1400490B0..14004B151).
// 9.5 code removed: the g_DSMode branch, the send completion (IoSendSecond / IoMoreSend, the S22 send
// completion is ignored by the original worker), ResponErrorCloseClient and the per slot m_ProtocolCore pointer
// (the queue threads call the protocol of their server type).
// Local SDK correction now owns queued sends and drains request/work lifetimes before slot reuse.
#include "stdafx.h"
#include "giocp.h"
#include "TLog.h"
#include "DataServer.h"
#include "ServerEngine.h"
#include "DelayHandler.h"
#include "AllowedIPList.h"
#include "Sprotocol.h"
#include "Hooks.h"	// STAB1 fix: ExDBServerConnect

// Protocols of the DataServer and ExDataServer queues. DSprotocol.h / EDSprotocol.h are being ported by
// their owners: forwarders to m_DSProtocol.ProtocolCore (CDataServerProtocol 1400BC9A0, dispatcher 1400118E0)
// and m_EXDSProtocol.ProtocolCore (CExDBProtocol 1402686A0, dispatcher 14002F950), defined in DSprotocol.cpp
// and EDSprotocol.cpp (or replace the calls by the direct ones at integration).
void DSProtocolCore(int aIndex, BYTE HeadCode, LPBYTE aRecv, int iSize);
void EXDSProtocolCore(int aIndex, BYTE HeadCode, LPBYTE aRecv, int iSize);

DWORD g_dwServerCount = 0;								// 1400BB9F4
HANDLE g_IocpThreadHandle[MAX_SERVER_TYPE];				// 1400BBAC0
HANDLE g_CompletionPort[MAX_SERVER_TYPE];				// 1400BBB00
int g_ServerPort[MAX_SERVER_TYPE];						// 1400BBB30
DWORD g_dwThreadCount[MAX_SERVER_TYPE];					// 1400BBB48
HANDLE g_ThreadHandles[MAX_SERVER_TYPE][MAX_IO_THREAD_HANDLES];	// 1400BBB60
CRITICAL_SECTION scriti;								// 1400BBE60
CRITICAL_SECTION criti[MAX_SERVER_TYPE];				// 1400BBE90
SOCKET g_Listen[MAX_SERVER_TYPE] = { INVALID_SOCKET, INVALID_SOCKET, INVALID_SOCKET,
									 INVALID_SOCKET, INVALID_SOCKET, INVALID_SOCKET };	// 1400B82A0

// queue threads (1400BBA78..1400BBAB0)
HANDLE hEXDSQueue2;		// 1400BBA78
HANDLE hEXDSQueue1;		// 1400BBA80
HANDLE hJSQueue;		// 1400BBA88
HANDLE hQueue5;			// 1400BBA90
HANDLE hQueue4;			// 1400BBA98
HANDLE hQueue3;			// 1400BBAA0
HANDLE hQueue2;			// 1400BBAA8
HANDLE hQueue1;			// 1400BBAB0

CQueue m_DSQueue1;		// 14031A3D0
CQueue m_DSQueue2;		// 14031A420
CQueue m_DSQueue3;		// 14031A470
CQueue m_DSQueue4;		// 14031A4C0
CQueue m_DSQueue5;		// 14031A510
CQueue m_JSQueue;		// 14031A560
CQueue m_EXDSQueue1;	// 14031A5B0
CQueue m_EXDSQueue2;	// 14031A600

DWORD WINAPI ServerRecvWorkerThread_DS_Q1(int eType);
DWORD WINAPI ServerRecvWorkerThread_DS_Q2(int eType);
DWORD WINAPI ServerRecvWorkerThread_DS_Q3(int eType);
DWORD WINAPI ServerRecvWorkerThread_DS_Q4(int eType);
DWORD WINAPI ServerRecvWorkerThread_DS_Q5(int eType);
DWORD WINAPI ServerRecvWorkerThread_JS(int eType);
DWORD WINAPI ServerRecvWorkerThread_EXDS_Q1(int eType);
DWORD WINAPI ServerRecvWorkerThread_EXDS_Q2(int eType);

// S22 IGC.DataServer_dump.exe sub_1400490B0. Local lifetime/startup correction around existing worker ownership.
BOOL IocpServerStart()
{
	if (g_ServerMng.GetDrainedEvent() == NULL)
	{
		return FALSE;
	}

	WSADATA wsaData;
	WSAStartup(MAKEWORD(2, 2), &wsaData);

	g_ServerMng.InitializeNetworkLocks();

	if (g_Config.UseJoinServer == true && CreateGIocp(g_Config.JoinServerPort, ST_JOINSERVER) == TRUE)
	{
		g_Log.Add(LOG_MAIN, "JoinServer listen on PORT [ %d ]", g_Config.JoinServerPort);
	}

	Sleep(100);

	if (g_Config.UseDataServer == true && CreateGIocp(g_Config.DataServerPort, ST_DATASERVER) == TRUE)
	{
		g_Log.Add(LOG_MAIN, "DataServer listen on PORT [ %d ]", g_Config.DataServerPort);
	}

	Sleep(100);

	if (g_Config.UseExDataServer == true && CreateGIocp(g_Config.ExDataServerPort, ST_EXDATASERVER) == TRUE)
	{
		g_Log.Add(LOG_MAIN, "ExDataServer listen on PORT [ %d ]", g_Config.ExDataServerPort);
	}

	Sleep(100);

	return TRUE;
}

// 1400491E0
BOOL CreateGIocp(int server_port, eSERVER_TYPE eServerType)
{
	DWORD dwPar = (g_dwServerCount & 0xFFFF) | (eServerType << 16);
	DWORD ThreadID;

	g_ServerPort[g_dwServerCount] = server_port;
	g_IocpThreadHandle[g_dwServerCount] = CreateThread(NULL, 0, (LPTHREAD_START_ROUTINE)IocpServerWorker, (LPVOID)(ULONG_PTR)dwPar, 0, &ThreadID);

	if ( g_IocpThreadHandle[g_dwServerCount] == NULL )
	{
		g_Log.Add(LOG_MAIN, "CreateThread() failed with error %d", GetLastError());
		return FALSE;
	}

	g_dwServerCount++;

	if ( g_dwServerCount >= MAX_SERVER_TYPE )
	{
		MessageBox(NULL, "[IOCP] Max ServerType reached", "Error", MB_ICONERROR);
		return FALSE;
	}

	return TRUE;
}

// S22 IGC.DataServer_dump.exe sub_1400492B0. Authorized local correction:
// cancel/drain requests and accepted SQL before joining workers and releasing
// ownership. The original TerminateThread path cannot guarantee these lifetimes.
void DestroyGIocp()
{
	if (g_ServerMng.IsNetworkInitialized() == false)
	{
		return;
	}

	g_ServerMng.SetStopping();

	for (DWORD i = 0; i < g_dwServerCount; i++)
	{
		if (g_Listen[i] != INVALID_SOCKET)
		{
			closesocket(g_Listen[i]);
			g_Listen[i] = INVALID_SOCKET;
		}
	}

	for (DWORD i = 0; i < g_dwServerCount; i++)
	{
		if (g_IocpThreadHandle[i] != NULL)
		{
			WaitForSingleObject(g_IocpThreadHandle[i], INFINITE);
			CloseHandle(g_IocpThreadHandle[i]);
			g_IocpThreadHandle[i] = NULL;
		}

		// A listen operation already in startup when stopping was published
		// may have installed its socket after the first close pass.
		if (g_Listen[i] != INVALID_SOCKET)
		{
			closesocket(g_Listen[i]);
			g_Listen[i] = INVALID_SOCKET;
		}
	}

	for (int i = 0; i < MAX_SERVER; i++)
	{
		CloseClient(i);
	}

	g_ServerMng.ProcessDeferredCloseAll();

	// Main and secondary protocol consumers stay alive during this wait.
	// Last accepted work drives its deferred Down/cleanup and signals drain.
	if (g_ServerMng.GetDrainedEvent() != NULL)
	{
		WaitForSingleObject(g_ServerMng.GetDrainedEvent(), INFINITE);
	}

	g_ServerMng.StopQueueWorkers(ST_NONE);
	g_ServerMng.JoinQueueWorkers(ST_NONE);

	for (DWORD i = 0; i < g_dwServerCount; i++)
	{
		g_ServerMng.StopCompletionWorkers(i);
	}

	g_dwServerCount = 0;
}

// S22 IGC.DataServer_dump.exe sub_140049450. Local lifetime/startup correction around existing worker ownership.
BOOL CreateListenSocket(DWORD dwServerCountIndex)
{
	sockaddr_in InternetAddr;
	int nRet;

	g_Listen[dwServerCountIndex] = WSASocket(AF_INET, SOCK_STREAM, IPPROTO_TCP, NULL, 0, WSA_FLAG_OVERLAPPED);

	if (g_Listen[dwServerCountIndex] == INVALID_SOCKET)
	{
		g_Log.Add(LOG_MAIN, "WSASocket() failed with error %d", WSAGetLastError());
		return FALSE;
	}

	// virtualized in the dump (1400494D6..140049536), recovered: address {AF_INET, port of the type, INADDR_ANY} and bind
	InternetAddr.sin_family = AF_INET;
	InternetAddr.sin_addr.S_un.S_addr = htonl(INADDR_ANY);
	InternetAddr.sin_port = htons(g_ServerPort[dwServerCountIndex]);
	nRet = ::bind(g_Listen[dwServerCountIndex], (sockaddr*)&InternetAddr, sizeof(InternetAddr));

	if (nRet == SOCKET_ERROR)
	{
		g_Log.AddView(RGB(0x8B, 0, 0), "Bind error, TCP port [%d] already in use.", ntohs(InternetAddr.sin_port));
		g_Log.MsgBox("Bind error, TCP port [%d] already in use.", ntohs(InternetAddr.sin_port));
		PostMessage(ghWnd, WM_CLOSE, 0, 0);
		return FALSE;
	}

	// virtualized in the dump (1400495A7..1400495D2), recovered by emulation: listen(socket, 5)
	nRet = listen(g_Listen[dwServerCountIndex], 5);

	if (nRet == SOCKET_ERROR)
	{
		g_Log.Add(LOG_MAIN, "listen() failed with error %d", WSAGetLastError());
		return FALSE;
	}

	return TRUE;
}

// S22 IGC.DataServer_dump.exe sub_140049620. Local lifetime/initialization corrections;
// caller buffer ownership and all existing protocol queue identities remain SDK.
unsigned long __stdcall IocpServerWorker(DWORD pIocpServerParameter)
{
	SYSTEM_INFO SystemInfo;
	DWORD ThreadID;
	SOCKET Accept;
	int ClientIndex;
	sockaddr_in cAddr;
	in_addr cInAddr;
	int cAddrlen = sizeof(cAddr);

	DWORD dwServerCountIndex = pIocpServerParameter & 0xFFFF;
	int eType = pIocpServerParameter >> 16;

	InitializeCriticalSection(&criti[eType]);
	g_ServerMng.SetTypeLockInitialized(eType);
	GetSystemInfo(&SystemInfo);

	g_dwThreadCount[dwServerCountIndex] = SystemInfo.dwNumberOfProcessors * 2;

	if (g_dwThreadCount[dwServerCountIndex] > MAX_IO_THREAD_HANDLES)
	{
		g_dwThreadCount[dwServerCountIndex] = MAX_IO_THREAD_HANDLES;
	}

	bool bStarted = false;

	g_CompletionPort[dwServerCountIndex] = CreateIoCompletionPort(INVALID_HANDLE_VALUE, NULL, 0, 0);

	if (g_CompletionPort[dwServerCountIndex] == NULL)
	{
		g_Log.Add(LOG_MAIN, "CreateIoCompletionPort failed with error: %d", GetLastError());
	}
	else
	{
		bStarted = true;

		for (DWORD n = 0; n < g_dwThreadCount[dwServerCountIndex]; n++)
		{
			HANDLE hThread = CreateThread(NULL, 0, (LPTHREAD_START_ROUTINE)ServerWorkerThread, g_CompletionPort[dwServerCountIndex], 0, &ThreadID);

			if (hThread == NULL)
			{
				g_Log.Add(LOG_MAIN, "CreateThread() failed with error %d", GetLastError());
				bStarted = false;
				break;
			}

			g_ThreadHandles[dwServerCountIndex][n] = hThread;
		}
	}

	if (bStarted == true)
	{
		if (eType == ST_DATASERVER)
		{
			bStarted = false;

			hQueue1 = CreateThread(NULL, 0, (LPTHREAD_START_ROUTINE)ServerRecvWorkerThread_DS_Q1, (LPVOID)(ULONG_PTR)eType, 0, &ThreadID);

			if (hQueue1 == NULL)
			{
				g_Log.Add(LOG_MAIN, "CreateThread() failed with error %d", GetLastError());
			}
			else
			{
				if (SetThreadPriority(hQueue1, THREAD_PRIORITY_HIGHEST) == FALSE)
				{
					g_Log.Add(LOG_MAIN, "SetThreadPriority() failed with error %d", GetLastError());
				}

				hQueue2 = CreateThread(NULL, 0, (LPTHREAD_START_ROUTINE)ServerRecvWorkerThread_DS_Q2, (LPVOID)(ULONG_PTR)eType, 0, &ThreadID);

				if (hQueue2 == NULL)
				{
					g_Log.Add(LOG_MAIN, "CreateThread() (2) failed with error %d", GetLastError());
				}
				else
				{
					hQueue3 = CreateThread(NULL, 0, (LPTHREAD_START_ROUTINE)ServerRecvWorkerThread_DS_Q3, (LPVOID)(ULONG_PTR)eType, 0, &ThreadID);

					if (hQueue3 == NULL)
					{
						g_Log.Add(LOG_MAIN, "CreateThread() (3) failed with error %d", GetLastError());
					}
					else
					{
						if (SetThreadPriority(hQueue3, THREAD_PRIORITY_HIGHEST) == FALSE)
						{
							g_Log.Add(LOG_MAIN, "SetThreadPriority() failed with error %d", GetLastError());
						}

						hQueue4 = CreateThread(NULL, 0, (LPTHREAD_START_ROUTINE)ServerRecvWorkerThread_DS_Q4, (LPVOID)(ULONG_PTR)eType, 0, &ThreadID);

						if (hQueue4 == NULL)
						{
							g_Log.Add(LOG_MAIN, "CreateThread() (4) failed with error %d", GetLastError());
						}
						else
						{
							if (SetThreadPriority(hQueue4, THREAD_PRIORITY_ABOVE_NORMAL) == FALSE)
							{
								g_Log.Add(LOG_MAIN, "SetThreadPriority() failed with error %d", GetLastError());
							}

							hQueue5 = CreateThread(NULL, 0, (LPTHREAD_START_ROUTINE)ServerRecvWorkerThread_DS_Q5, (LPVOID)(ULONG_PTR)eType, 0, &ThreadID);

							if (hQueue5 == NULL)
							{
								g_Log.Add(LOG_MAIN, "CreateThread() (5) failed with error %d", GetLastError());
							}
							else
							{
								if (SetThreadPriority(hQueue5, THREAD_PRIORITY_HIGHEST) == FALSE)
								{
									g_Log.Add(LOG_MAIN, "SetThreadPriority() failed with error %d", GetLastError());
								}

								bStarted = true;
							}
						}
					}
				}
			}
		}
		else if (eType == ST_JOINSERVER)
		{
			hJSQueue = CreateThread(NULL, 0, (LPTHREAD_START_ROUTINE)ServerRecvWorkerThread_JS, (LPVOID)(ULONG_PTR)eType, 0, &ThreadID);

			if (hJSQueue == NULL)
			{
				g_Log.Add(LOG_MAIN, "CreateThread() failed with error %d", GetLastError());
				bStarted = false;
			}
		}
		else if (eType == ST_EXDATASERVER)
		{
			hEXDSQueue1 = CreateThread(NULL, 0, (LPTHREAD_START_ROUTINE)ServerRecvWorkerThread_EXDS_Q1, (LPVOID)(ULONG_PTR)eType, 0, &ThreadID);

			if (hEXDSQueue1 == NULL)
			{
				g_Log.Add(LOG_MAIN, "CreateThread() failed with error %d", GetLastError());
				bStarted = false;
			}
			else
			{
				hEXDSQueue2 = CreateThread(NULL, 0, (LPTHREAD_START_ROUTINE)ServerRecvWorkerThread_EXDS_Q2, (LPVOID)(ULONG_PTR)eType, 0, &ThreadID);

				if (hEXDSQueue2 == NULL)
				{
					g_Log.Add(LOG_MAIN, "CreateThread() failed with error %d", GetLastError());
					bStarted = false;
				}
			}
		}
	}

	if (bStarted == false || g_ServerMng.IsStopping() == true || CreateListenSocket(dwServerCountIndex) == FALSE)
	{
		g_ServerMng.StopQueueWorkers(eType);
		g_ServerMng.JoinQueueWorkers(eType);
		g_ServerMng.StopCompletionWorkers(dwServerCountIndex);

		if (g_Listen[dwServerCountIndex] != INVALID_SOCKET)
		{
			closesocket(g_Listen[dwServerCountIndex]);
			g_Listen[dwServerCountIndex] = INVALID_SOCKET;
		}

		return FALSE;
	}

	while (g_ServerMng.IsStopping() == false)
	{
		Accept = WSAAccept(g_Listen[dwServerCountIndex], (sockaddr*)&cAddr, &cAddrlen, NULL, 0);

		if (Accept == INVALID_SOCKET)
		{
			if (g_ServerMng.IsStopping() == true)
			{
				break;
			}

			EnterCriticalSection(&criti[eType]);

			int iError = WSAGetLastError();

			if (iError == WSAENOTSOCK)
			{
				g_Log.Add(LOG_MAIN, "WSAAccept() Error 10038 - ReCreateListenSocket");
				closesocket(g_Listen[dwServerCountIndex]);
				g_Listen[dwServerCountIndex] = Accept;

				if (CreateListenSocket(dwServerCountIndex) == FALSE)
				{
					g_Log.Add(LOG_MAIN, "WSAAccept() ReCreateListenSocket Error");
				}
			}
			else
			{
				g_Log.Add(LOG_MAIN, "WSAAccept() failed with error %d", iError);
			}

			LeaveCriticalSection(&criti[eType]);
			continue;
		}

		if (g_ServerMng.IsStopping() == true)
		{
			closesocket(Accept);
			break;
		}

		EnterCriticalSection(&criti[eType]);
		memcpy(&cInAddr, &cAddr.sin_addr, sizeof(cInAddr));
		EnterCriticalSection(&scriti);

		if (g_AllowedIPList.IsAllowed(inet_ntoa(cInAddr)) == false)
		{
			g_Log.AddC(LOG_MAIN, RGB(0xFF, 0, 0), "[Allowed IP List] Invalid IP Address [%s]", inet_ntoa(cInAddr));
			closesocket(Accept);
			LeaveCriticalSection(&scriti);
			LeaveCriticalSection(&criti[eType]);
			continue;
		}

		ClientIndex = g_ServerMng.SearchFreeIndex();

		if (ClientIndex == -1)
		{
			g_Log.AddC(LOG_MAIN, RGB(0xFF, 0, 0), "error-L2 : ClientIndex = -1");
			closesocket(Accept);
			LeaveCriticalSection(&scriti);
			LeaveCriticalSection(&criti[eType]);
			continue;
		}

		if (UpdateCompletionPort(Accept, ClientIndex, dwServerCountIndex) == FALSE)
		{
			g_Log.AddC(LOG_MAIN, RGB(0xF0, 0xFF, 0xFF), "error-L1 : %d %d CreateIoCompletionPort failed with error %d", Accept, ClientIndex, GetLastError());
			closesocket(Accept);
			LeaveCriticalSection(&scriti);
			LeaveCriticalSection(&criti[eType]);
			continue;
		}

		if (g_ServerMng.AddServer(Accept, inet_ntoa(cInAddr), ClientIndex, (eSERVER_TYPE)eType) == -1)
		{
			g_Log.AddC(LOG_MAIN, RGB(0xF0, 0xFF, 0xFF), "error-L1 : %d %d g_ServerMngAdd() failed with error %d", Accept, ClientIndex, GetLastError());
			LeaveCriticalSection(&scriti);
			LeaveCriticalSection(&criti[eType]);
			closesocket(Accept);
			continue;
		}

		// Registry remains held until the connection is initialized and its
		// initial receive has been submitted, excluding any early queued send.
		{
			tagSERVER_ENGINE* lpServer = g_ServerMng.GetServer(ClientIndex);
			_PER_SOCKET_CONTEXT* lpSocketContext = lpServer->PerSocketContext;

			for (int i = 0; i < 2; i++)
			{
				_PER_IO_CONTEXT* lpIOContext = &lpSocketContext->IOContext[i];
				memset(&lpIOContext->Overlapped, 0, sizeof(lpIOContext->Overlapped));
				lpIOContext->wsabuf.buf = (char*)lpIOContext->Buffer;
				lpIOContext->wsabuf.len = MAX_IO_BUFFER_SIZE;
				lpIOContext->nTotalBytes = 0;
				lpIOContext->nSentBytes = 0;
				lpIOContext->nWaitIO = 0;
				lpIOContext->nSecondOfs = 0;
				lpIOContext->IOOperation = i;
			}

			lpSocketContext->m_socket = Accept;
			lpSocketContext->nIndex = ClientIndex;
			g_ServerMng.RetainWork(ClientIndex);
			CServerWorkGuard WorkGuard(ClientIndex);
			bool bPosted = g_ServerMng.PostReceive(ClientIndex);
			LeaveCriticalSection(&scriti);
			LeaveCriticalSection(&criti[eType]);

			if (bPosted == false)
			{
				CloseClient(ClientIndex);
			}
		}

		// STAB1 fix: moved out of CServerMng::AddServer, outside criti[eType] / scriti (lock order inversion with
		// m_EXDSProtocol.m_UserDataLock -> DataSend). It only invalidates the cached guild flags (no send).
		if (eType == ST_EXDATASERVER)
		{
			ExDBServerConnect(ClientIndex);
		}

		g_ServerMng.ProcessDeferredCloseAll();
	}

	return TRUE;
}

// S22 IGC.DataServer_dump.exe sub_140049FA0. Local correction owns send
// completion/partial continuation and cancellation, handles NULL before its
// indeterminate key, and never runs close callbacks beneath an outer I/O lock.
unsigned long __stdcall ServerWorkerThread(HANDLE CompletionPortID)
{
	while (true)
	{
		DWORD dwIoSize = 0;
		ULONG_PTR ClientIndex = 0;
		LPOVERLAPPED lpOverlapped = NULL;
		BOOL bSuccess = GetQueuedCompletionStatus(CompletionPortID, &dwIoSize, &ClientIndex, &lpOverlapped, INFINITE);

		if (lpOverlapped == NULL)
		{
			if (bSuccess == TRUE || GetLastError() == ERROR_ABANDONED_WAIT_0)
			{
				return TRUE;
			}

			g_Log.Add(LOG_MAIN, "[IOCP] GetQueuedCompletionStatus failed without a request: %d", GetLastError());
			return FALSE;
		}

		if (ClientIndex >= MAX_SERVER)
		{
			g_Log.Add(LOG_MAIN, "[IOCP] Invalid completion key");
			continue;
		}

		int aIndex = (int)ClientIndex;
		CServerConnection* lpConnection = g_ServerMng.GetConnection(aIndex);
		EnterCriticalSection(&scriti);
		int iServerType = lpConnection->m_ServerType;
		LeaveCriticalSection(&scriti);

		if (iServerType < ST_JOINSERVER || iServerType > ST_EXDATASERVER)
		{
			g_Log.Add(LOG_MAIN, "[IOCP] Completion has no live owner: Index(%d)", aIndex);
			continue;
		}

		EnterCriticalSection(&criti[iServerType]);
		tagSERVER_ENGINE* lpServer = g_ServerMng.GetServer(aIndex);
		_PER_SOCKET_CONTEXT* lpSocketContext = lpServer->PerSocketContext;
		_PER_IO_CONTEXT* lpIOContext = NULL;

		if (lpOverlapped == &lpSocketContext->IOContext[0].Overlapped)
		{
			lpIOContext = &lpSocketContext->IOContext[0];
		}
		else if (lpOverlapped == &lpSocketContext->IOContext[1].Overlapped)
		{
			lpIOContext = &lpSocketContext->IOContext[1];
		}

		if (lpIOContext == NULL || lpIOContext->nWaitIO != 1 || lpConnection->m_bOccupied == false || lpConnection->m_ServerType != iServerType)
		{
			g_Log.Add(LOG_MAIN, "[IOCP] Unexpected completion ownership: Index(%d)", aIndex);
			LeaveCriticalSection(&criti[iServerType]);
			continue;
		}

		{
			// Retain the handler tail before retiring its last I/O count. Another
			// completion may otherwise publish this slot free before CloseClient.
			g_ServerMng.RetainWork(aIndex);
			CServerWorkGuard WorkGuard(aIndex);
			lpIOContext->nWaitIO = 0;
			EnterCriticalSection(&scriti);
			lpSocketContext->dwIOCount--;
			LeaveCriticalSection(&scriti);
			bool bClose = bSuccess == FALSE || dwIoSize == 0 || dwIoSize > lpIOContext->wsabuf.len;

			if (lpConnection->m_bClosing == true)
			{
				if (lpIOContext->IOOperation == 1)
				{
					lpConnection->m_SendQueue.Clear();
				}
			}
			else if (bClose == false && lpIOContext->IOOperation == 0)
			{
				lpIOContext->nSentBytes += dwIoSize;
				bClose = RecvDataParse(lpIOContext, aIndex) == FALSE;

				if (bClose == false)
				{
					bClose = g_ServerMng.PostReceive(aIndex) == false;
				}
			}
			else if (bClose == false)
			{
				lpIOContext->nSentBytes += dwIoSize;

				if (lpIOContext->nSentBytes < lpIOContext->nTotalBytes)
				{
					bClose = g_ServerMng.PostSend(aIndex, false) == false;
				}
				else
				{
					lpConnection->m_SendQueue.Pop();

					if (lpConnection->m_SendQueue.IsEmpty() == false)
					{
						bClose = g_ServerMng.PostSend(aIndex, true) == false;
					}
				}
			}

			LeaveCriticalSection(&criti[iServerType]);

			if (bClose == true)
			{
				CloseClient(aIndex);
			}
		}

		g_ServerMng.ProcessDeferredCloseAll();
	}
}

// S22 IGC.DataServer_dump.exe sub_14004A240. Local correction: serialize character-bound event inventory and wing core
// loads and saves on Q4 with C1:06; the original default Q1 can return an old auxiliary reply after a new main load.
BOOL RecvDataParse(_PER_IO_CONTEXT * lpIOContext, int uIndex)
{
	if ( lpIOContext->nSentBytes < 3 )
	{
		return TRUE;
	}

	unsigned char * recvbuf = lpIOContext->Buffer;
	int lOfs = 0;
	int size = 0;
	BYTE headcode = 0;

	while ( true )
	{
		if ( recvbuf[lOfs] == 0xC1 )
		{
			size = recvbuf[lOfs + 1];
			headcode = recvbuf[lOfs + 2];
		}
		else if ( recvbuf[lOfs] == 0xC2 )
		{
			size = recvbuf[lOfs + 1] * 256;
			size |= recvbuf[lOfs + 2];
			headcode = recvbuf[lOfs + 3];
		}
		else
		{
			g_Log.Add(LOG_MAIN, "error-L1 : Header error (%s %d)lOfs:%d, size:%d", "giocp.cpp", 633, lOfs, lpIOContext->nSentBytes);
			lpIOContext->nSentBytes = 0;
			return FALSE;
		}

		if ( size == 0 )
		{
			g_Log.Add(LOG_MAIN, "error-L1 : size %d", size);
			return FALSE;
		}

		if ( (DWORD)size <= (DWORD)lpIOContext->nSentBytes )
		{
			int iServerType = g_ServerMng.GetServer(uIndex)->m_Type;
			CQueue * lpQueue = NULL;

			if ( iServerType == ST_DATASERVER )
			{
				switch ( headcode )
				{
					case 0x52: case 0x56: case 0x57: case 0x58:
						lpQueue = &m_DSQueue3;
						break;
					case 0x03: case 0x08: case 0x09: case 0x12:
						lpQueue = &m_DSQueue2;
						break;
					case 0x01: case 0x04: case 0x05: case 0x06: case 0x07: case 0x10: case 0x11: case 0x14:
					case 0x60: case 0xAE: case 0xAF:
					case 0xBE: case 0xBF: case 0xC0: case 0xC4: case 0xC5: case 0xC6: case 0xC7: case 0xC8:
					case 0xE6: case 0xE7: case 0xDA: case 0xF0: case 0xF1: case 0xFA: case 0xFB:
						lpQueue = &m_DSQueue4;
						break;
					case 0xF6: case 0xF7:
						lpQueue = &m_DSQueue5;
						break;
					default:
						lpQueue = &m_DSQueue1;
						break;
				}
			}
			else if ( g_ServerMng.GetServer(uIndex)->m_Type == ST_JOINSERVER )
			{
				lpQueue = &m_JSQueue;
			}
			else if ( g_ServerMng.GetServer(uIndex)->m_Type == ST_EXDATASERVER )
			{
				if ( headcode == 0xBD || headcode == 0xFB )
				{
					lpQueue = &m_EXDSQueue2;
				}
				else
				{
					lpQueue = &m_EXDSQueue1;
				}
			}

			if ( lpQueue != NULL )
			{
				lpQueue->AddToQueue((LPBYTE)(recvbuf + lOfs), size, headcode, uIndex, g_DelayHandler.GetQuerySessionId());
			}

			g_ServerInfoDisplayer.SetState(SERVER_ACTIVE);

			lOfs += size;
			lpIOContext->nSentBytes -= size;

			if ( lpIOContext->nSentBytes <= 0 )
			{
				break;
			}
		}
		else
		{
			if ( lOfs > 0 )
			{
				if ( lpIOContext->nSentBytes < 1 )
				{
					g_Log.Add(LOG_MAIN, "error-L1 : recvbuflen 1 %s %d", "giocp.cpp", 711);
					break;
				}

				if ( lpIOContext->nSentBytes < MAX_IO_BUFFER_SIZE )
				{
					memcpy(recvbuf, &recvbuf[lOfs], lpIOContext->nSentBytes);
					g_Log.Add(LOG_MAIN, "Message copy %d", lpIOContext->nSentBytes);
				}
			}

			break;
		}
	}

	return TRUE;
}

// S22 IGC.DataServer_dump.exe sub_14004A520. Authorized local ownership fix:
// copy each payload and submit only one send request per connection; preserve
// the public API/wire and allow the complete C2 WORD size, including65532.
BOOL DataSend(int aIndex, unsigned char* lpMsg, DWORD dwSize, char* szFunction)
{
	if (aIndex < 0 || aIndex >= MAX_SERVER || lpMsg == NULL || dwSize < 3 || dwSize > 0xFFFF)
	{
		return FALSE;
	}

	if ((lpMsg[0] != 0xC1 && lpMsg[0] != 0xC2) || (lpMsg[0] == 0xC2 && dwSize < 4) || g_ServerMng.IsStopping() == true)
	{
		return FALSE;
	}

	CServerConnection* lpConnection = g_ServerMng.GetConnection(aIndex);
	EnterCriticalSection(&scriti);
	int iServerType = lpConnection->m_ServerType;
	LeaveCriticalSection(&scriti);

	if (iServerType < ST_JOINSERVER || iServerType > ST_EXDATASERVER)
	{
		return FALSE;
	}

	EnterCriticalSection(&criti[iServerType]);
	EnterCriticalSection(&scriti);
	tagSERVER_ENGINE* lpServer = g_ServerMng.GetServer(aIndex);
	bool bActive = lpConnection->m_bOccupied == true && lpConnection->m_bClosing == false && lpConnection->m_ServerType == iServerType && lpServer->m_State >= SS_CONNECTED && lpServer->m_Socket != INVALID_SOCKET;
	LeaveCriticalSection(&scriti);

	if (bActive == false)
	{
		LeaveCriticalSection(&criti[iServerType]);
		return FALSE;
	}

	// A failed post still has an unlocked close tail. Keep that operation
	// bound to this connection until its close driver has returned.
	g_ServerMng.RetainWork(aIndex);
	CServerWorkGuard WorkGuard(aIndex);

	bool bAccepted = lpConnection->m_SendQueue.Push(lpMsg, dwSize);

	if (bAccepted == true && lpServer->PerSocketContext->IOContext[1].nWaitIO == 0)
	{
		bAccepted = g_ServerMng.PostSend(aIndex, true);
	}

	LeaveCriticalSection(&criti[iServerType]);

	if (bAccepted == false)
	{
		CloseClient(aIndex);
		return FALSE;
	}

	return TRUE;
}

// S22 IGC.DataServer_dump.exe sub_14004A6E0. Local correction refuses an
// outstanding context instead of erasing its live pending-I/O count.
BOOL UpdateCompletionPort(SOCKET sd, int ClientIndex, DWORD dwServerTypeCount)
{
	if (ClientIndex < 0 || ClientIndex >= MAX_SERVER || dwServerTypeCount >= MAX_SERVER_TYPE)
	{
		return FALSE;
	}

	tagSERVER_ENGINE* lpServer = g_ServerMng.GetServer(ClientIndex);
	CServerConnection* lpConnection = g_ServerMng.GetConnection(ClientIndex);

	if (lpConnection->m_bOccupied == true || lpServer->PerSocketContext->dwIOCount != 0)
	{
		return FALSE;
	}

	HANDLE hCompletion = CreateIoCompletionPort((HANDLE)sd, g_CompletionPort[dwServerTypeCount], (ULONG_PTR)ClientIndex, 0);

	if (hCompletion == NULL)
	{
		g_Log.Add(LOG_MAIN, "CreateIoCompletionPort: %d", GetLastError());
		return FALSE;
	}

	return TRUE;
}

// S22 IGC.DataServer_dump.exe sub_14004A750. All callers must release an outer
// I/O/registry lock before this driver; its callback stage cannot run recursively
// underneath the worker's type lock.
void CloseClient(_PER_SOCKET_CONTEXT* lpSocketContext)
{
	if (lpSocketContext == NULL || lpSocketContext->nIndex < 0 || lpSocketContext->nIndex >= MAX_SERVER)
	{
		return;
	}

	tagSERVER_ENGINE* lpServer = g_ServerMng.GetServer(lpSocketContext->nIndex);

	if (lpServer->PerSocketContext != lpSocketContext)
	{
		return;
	}

	CloseClient(lpSocketContext->nIndex);
}

// S22 IGC.DataServer_dump.exe sub_14004A7D0. Local cancellation/retirement:
// close while excluding another Winsock call, but defer callback cleanup until
// accepted work drains. Callback driver runs only after releasing outer locks.
void CloseClient(int index)
{
	CServerConnection* lpConnection = g_ServerMng.GetConnection(index);

	if (lpConnection == NULL)
	{
		return;
	}

	EnterCriticalSection(&scriti);
	int iServerType = lpConnection->m_ServerType;
	LeaveCriticalSection(&scriti);

	if (iServerType < ST_JOINSERVER || iServerType > ST_EXDATASERVER)
	{
		return;
	}

	EnterCriticalSection(&criti[iServerType]);
	EnterCriticalSection(&scriti);
	bool bCurrent = lpConnection->m_bOccupied == true && lpConnection->m_ServerType == iServerType;
	LeaveCriticalSection(&scriti);

	if (bCurrent == false)
	{
		LeaveCriticalSection(&criti[iServerType]);
		return;
	}

	tagSERVER_ENGINE* lpServer = g_ServerMng.GetServer(index);

	if (lpConnection->m_bClosing == false)
	{
		if (lpServer->m_Socket != INVALID_SOCKET && closesocket(lpServer->m_Socket) == SOCKET_ERROR && WSAGetLastError() != WSAENOTSOCK)
		{
			LeaveCriticalSection(&criti[iServerType]);
			return;
		}

		lpServer->m_Socket = INVALID_SOCKET;
		lpServer->PerSocketContext->m_socket = INVALID_SOCKET;
		g_ServerMng.SetClosing(index);
		lpConnection->m_SendQueue.DiscardUnposted(lpServer->PerSocketContext->IOContext[1].nWaitIO != 0);
	}

	LeaveCriticalSection(&criti[iServerType]);
}

// Local shared integration of S22 IGC.DataServer_dump.exe sub_14004A8F0, sub_14004AA00, sub_14004AB10,
// sub_14004AC20, sub_14004AD30, sub_14004AE40, sub_14004AF40 and sub_14004B050. No invented native address for this helper.
static void QueueThreadLoop(CQueue& Queue, int eType, char* szLoopMaxLog, int iLine, int iProtocol)
{
	BYTE RecvData[MAX_IO_BUFFER_SIZE];
	unsigned int nSize = 0;
	BYTE headcode;
	int uindex;
	int iSessionId;
	int loopN;

	while (g_ServerMng.AreQueueWorkersStopped(eType) == false)
	{
		EnterCriticalSection(&criti[eType]);
		loopN = Queue.GetCount();

		if (loopN > MAX_NODE - 1)
		{
			g_Log.Add(LOG_MAIN, szLoopMaxLog, "giocp.cpp", iLine);
		}

		LeaveCriticalSection(&criti[eType]);

		if (loopN > 0)
		{
			if (Queue.GetFromQueue(RecvData, &nSize, &headcode, &uindex, &iSessionId) == TRUE)
			{
				CServerWorkGuard WorkGuard(uindex);

				switch (iProtocol)
				{
					case ST_DATASERVER:
						DSProtocolCore(uindex, headcode, RecvData, nSize);
						break;
					case ST_JOINSERVER:
						m_JSProtocol.ProtocolCore(uindex, headcode, RecvData, nSize);
						break;
					case ST_EXDATASERVER:
						EXDSProtocolCore(uindex, headcode, RecvData, nSize);
						break;
				}
			}
		}

		g_ServerMng.ProcessDeferredCloseAll();

		Sleep(1);
	}
}

// 14004A8F0
DWORD WINAPI ServerRecvWorkerThread_DS_Q1(int eType)
{
	QueueThreadLoop(m_DSQueue1, eType, "error : Q1 Loop MAX %s %d", 944, ST_DATASERVER);
	return TRUE;
}

// 14004AA00
DWORD WINAPI ServerRecvWorkerThread_DS_Q2(int eType)
{
	QueueThreadLoop(m_DSQueue2, eType, "error : Q2 Loop MAX %s %d", 983, ST_DATASERVER);
	return TRUE;
}

// 14004AB10
DWORD WINAPI ServerRecvWorkerThread_DS_Q3(int eType)
{
	QueueThreadLoop(m_DSQueue3, eType, "error : Q3 Loop MAX %s %d", 1022, ST_DATASERVER);
	return TRUE;
}

// 14004AC20
DWORD WINAPI ServerRecvWorkerThread_DS_Q4(int eType)
{
	QueueThreadLoop(m_DSQueue4, eType, "error : Q4 Loop MAX %s %d", 1061, ST_DATASERVER);
	return TRUE;
}

// 14004AD30
DWORD WINAPI ServerRecvWorkerThread_DS_Q5(int eType)
{
	QueueThreadLoop(m_DSQueue5, eType, "error : Q5 Loop MAX %s %d", 1100, ST_DATASERVER);
	return TRUE;
}

// 14004AE40
DWORD WINAPI ServerRecvWorkerThread_JS(int eType)
{
	QueueThreadLoop(m_JSQueue, eType, "error : JSQ Loop MAX %s %d", 1139, ST_JOINSERVER);
	return TRUE;
}

// 14004AF40
DWORD WINAPI ServerRecvWorkerThread_EXDS_Q1(int eType)
{
	QueueThreadLoop(m_EXDSQueue1, eType, "error : EXDSQ Loop MAX %s %d", 1178, ST_EXDATASERVER);
	return TRUE;
}

// 14004B050
DWORD WINAPI ServerRecvWorkerThread_EXDS_Q2(int eType)
{
	QueueThreadLoop(m_EXDSQueue2, eType, "error : EXDSQ Loop MAX %s %d", 1217, ST_EXDATASERVER);
	return TRUE;
}

// Local lifecycle integration of S22 queue workers14004A8F0..14004B151.
// Stop predicate must be published before joining; caller holds no locks.
void CServerMng::JoinQueueWorkers(int iServerType)
{
	HANDLE* lpHandles[] = { &hQueue1, &hQueue2, &hQueue3, &hQueue4, &hQueue5, &hJSQueue, &hEXDSQueue1, &hEXDSQueue2 };
	int iTypes[] = { ST_DATASERVER, ST_DATASERVER, ST_DATASERVER, ST_DATASERVER, ST_DATASERVER, ST_JOINSERVER, ST_EXDATASERVER, ST_EXDATASERVER };

	for (int i = 0; i < _countof(lpHandles); i++)
	{
		if (iServerType != ST_NONE && iServerType != iTypes[i])
		{
			continue;
		}

		if (*lpHandles[i] != NULL)
		{
			WaitForSingleObject(*lpHandles[i], INFINITE);
			CloseHandle(*lpHandles[i]);
			*lpHandles[i] = NULL;
		}
	}
}

// Local correction for S22 DS sub_1400492B0 and startupfailure in140049620.
// No pending connection requests may remain when used for normal shutdown.
void CServerMng::StopCompletionWorkers(DWORD dwServerTypeCount)
{
	if (dwServerTypeCount >= MAX_SERVER_TYPE)
	{
		return;
	}

	bool bPostFailed = false;

	for (DWORD i = 0; i < g_dwThreadCount[dwServerTypeCount]; i++)
	{
		if (g_ThreadHandles[dwServerTypeCount][i] != NULL && g_CompletionPort[dwServerTypeCount] != NULL)
		{
			if (PostQueuedCompletionStatus(g_CompletionPort[dwServerTypeCount], 0, 0, NULL) == FALSE)
			{
				bPostFailed = true;
			}
		}
	}

	if (bPostFailed == true)
	{
		// This helper is used only after drain, or before any accept. Closing
		// the port wakes remaining workers with FALSE/NULL (ABANDONED_WAIT).
		CloseHandle(g_CompletionPort[dwServerTypeCount]);
		g_CompletionPort[dwServerTypeCount] = NULL;
	}

	for (DWORD i = 0; i < g_dwThreadCount[dwServerTypeCount]; i++)
	{
		if (g_ThreadHandles[dwServerTypeCount][i] != NULL)
		{
			WaitForSingleObject(g_ThreadHandles[dwServerTypeCount][i], INFINITE);
			CloseHandle(g_ThreadHandles[dwServerTypeCount][i]);
			g_ThreadHandles[dwServerTypeCount][i] = NULL;
		}
	}

	g_dwThreadCount[dwServerTypeCount] = 0;

	if (g_CompletionPort[dwServerTypeCount] != NULL)
	{
		CloseHandle(g_CompletionPort[dwServerTypeCount]);
		g_CompletionPort[dwServerTypeCount] = NULL;
	}
}
