//////////////////////////////////////////////////////////////////////
// ServerEngine.cpp
// S22: CServerMng of the dump (RTTI .?AVCServerMng@@, object g_ServerMng 1403946C0, 140067040..14006742D).
// 9.5 code removed: gObjServer* (g_Server array sized from IGCDS.ini), LoadAllowableIpList (now
// CAllowedIPList, shared) and the ConnectStat sync thread (gObjConnectStatSyncThread, absent in the dump).
#include "stdafx.h"
#include "ServerEngine.h"
#include "TLog.h"
#include "Hooks.h"

CServerMng g_ServerMng;		// 1403946C0 (dynamic initializer 140067040)

// S22 IGC.DataServer_dump.exe sub_1400670C0. Local state/IO initialization
// makes a free-slot eligibility test defined before the first accept.
CServerMng::CServerMng()
{
	for (int i = 0; i < MAX_SERVER; i++)
	{
		tagSERVER_ENGINE* lpServer = &this->m_Server[i];
		lpServer->m_Index = -1;
		lpServer->m_Socket = INVALID_SOCKET;
		lpServer->m_State = SS_CLOSED;
		lpServer->m_Type = ST_NONE;
		lpServer->PerSocketContext = new _PER_SOCKET_CONTEXT();
		lpServer->PerSocketContext->m_socket = INVALID_SOCKET;
		lpServer->PerSocketContext->nIndex = i;
		lpServer->m_ServerCode = 0xFFFF;
	}

	this->m_iServerCount = 0;
	this->m_iSearchIndex = 0;
	this->m_bStopping = 0;
	this->m_ClosingCount = 0;
	this->m_hDrained = CreateEvent(NULL, TRUE, TRUE, NULL);
	this->m_bRegistryLockInitialized = false;

	for (int i = 0; i < MAX_SERVER_TYPE; i++)
	{
		this->m_bStopQueueWorkers[i] = 0;
		this->m_bTypeLockInitialized[i] = false;
	}
}

// S22 IGC.DataServer_dump.exe sub_140067130. The normal eDataServerClose
// path now drains/joins all I/O and queue workers before static ownership ends.
CServerMng::~CServerMng()
{
	for (int i = 0; i < MAX_SERVER; i++)
	{
		delete this->m_Server[i].PerSocketContext;
	}

	if (this->m_hDrained != NULL)
	{
		CloseHandle(this->m_hDrained);
		this->m_hDrained = NULL;
	}
}

// S22 IGC.DataServer_dump.exe sub_140067170. Caller holds original type and
// registry locks; closing slots remain occupied until deferred retirement.
int CServerMng::AddServer(SOCKET Socket, char* Ip, int ServerIndex, eSERVER_TYPE eServerType)
{
	if (ServerIndex < 0 || ServerIndex >= MAX_SERVER)
	{
		return -1;
	}

	tagSERVER_ENGINE* lpServer = &this->m_Server[ServerIndex];
	CServerConnection* lpConnection = &this->m_Connection[ServerIndex];

	if (lpServer->m_State != SS_CLOSED || lpConnection->m_bOccupied == true || lpServer->PerSocketContext->dwIOCount != 0)
	{
		return -1;
	}

	lpConnection->m_SendQueue.Clear();
	lpConnection->m_WorkReferences = 0;
	lpConnection->m_ServerType = eServerType;
	lpConnection->m_bOccupied = true;
	lpConnection->m_bClosing = false;
	lpConnection->m_bCleanupStarted = false;
	lpConnection->m_bCleanupDone = false;
	ResetEvent(this->m_hDrained);
	lpServer->m_Socket = Socket;
	lpServer->m_Index = ServerIndex;
	memcpy(lpServer->m_ServerIp, Ip, sizeof(lpServer->m_ServerIp));
	lpServer->m_Type = eServerType;
	lpServer->m_State = SS_CONNECTED;
	this->m_iServerCount++;
	this->m_iSearchIndex++;

	// STAB1 fix: ExDBServerConnect takes m_EXDSProtocol.m_UserDataLock. Called here it ran under criti[eType] + scriti,
	// the reverse of the EX dispatch order (m_UserDataLock -> DataSend -> criti/scriti): DataServer deadlock seen
	// 2026-12-15 16:56 when several GameServers connected at once. It is now called by the accept thread after both
	// locks are released (giocp.cpp, IocpServerWorker).

	g_Log.Add(LOG_MAIN, "[ServerMng] Connect : Index : %d - IP : %s - ServerType : %d", ServerIndex, Ip, eServerType);

	if (this->m_iSearchIndex >= MAX_SERVER)
	{
		this->m_iSearchIndex = 0;
	}

	return ServerIndex;
}

// S22 IGC.DataServer_dump.exe sub_140067240, native tail140067281..2DC.
// Local correction: free state is insufficient while old work/I/O owns a slot.
int CServerMng::SearchFreeIndex()
{
	int iIndex = this->m_iSearchIndex;

	for (int iCount = 0; iCount < MAX_SERVER; iCount++)
	{
		if (this->m_Server[iIndex].m_State == SS_CLOSED && this->m_Connection[iIndex].m_bOccupied == false)
		{
			return iIndex;
		}

		iIndex++;

		if (iIndex >= MAX_SERVER)
		{
			iIndex = 0;
		}
	}

	return -1;
}

// S22 IGC.DataServer_dump.exe sub_1400672F0, original Down callbacks only.
// Local correction moves final slot clearing/count decrement to the final retired
// state below, so accepted writes and callback-generated cleanup see old metadata.
// Only ProcessDeferredClose invokes this after claiming one cleanup lease and
// releasing all queue/I/O/registry locks; no direct caller may bypass that claim.
void CServerMng::DelServer(int aIndex)
{
	if (aIndex < 0 || aIndex >= MAX_SERVER)
	{
		return;
	}

	tagSERVER_ENGINE* lpServer = &this->m_Server[aIndex];
	g_Log.Add(LOG_MAIN, "[ServerMng] Disconnect : Index : %d - IP : %s - ServerType : %d", aIndex, lpServer->m_ServerIp, lpServer->m_Type);

	if (lpServer->m_Type == ST_JOINSERVER && lpServer->m_State == SS_LOGGED)
	{
		JSServerDown(lpServer->m_ServerCode);
	}

	if (lpServer->m_Type == ST_EXDATASERVER)
	{
		ExDBServerDown(aIndex);
		ExDBSubsystemsServerDown(aIndex, lpServer->m_ServerCode);
	}
}

// 1400673E0
tagSERVER_ENGINE * CServerMng::GetServer(int aIndex)
{
	if ( aIndex < 0 || aIndex > MAX_SERVER - 1 )
	{
		g_Log.AddC(LOG_MAIN, RGB(0xFF, 0, 0), "[ServerMng] Error - Wrong aIndex (%d) In referencing Server Data", aIndex);
		return &this->m_Server[0];
	}

	return &this->m_Server[aIndex];
}

// Original native CServerMng prefix is0x3210; local ownership is verified externally.

// Local balanced receive posting around S22 DS sub_140049620/140049FA0.
// Caller holds the existing type lock; the receive capacity stays0x4000.
bool CServerMng::PostReceive(int aIndex)
{
	CServerConnection* lpConnection = this->GetConnection(aIndex);

	if (lpConnection == NULL)
	{
		return false;
	}

	tagSERVER_ENGINE* lpServer = &this->m_Server[aIndex];
	_PER_SOCKET_CONTEXT* lpSocketContext = lpServer->PerSocketContext;
	_PER_IO_CONTEXT* lpIOContext = &lpSocketContext->IOContext[0];

	if (lpIOContext->nWaitIO != 0 || lpIOContext->nSentBytes < 0 || lpIOContext->nSentBytes >= MAX_IO_BUFFER_SIZE)
	{
		return false;
	}

	DWORD dwFlags = 0;
	DWORD dwReceived = 0;
	memset(&lpIOContext->Overlapped, 0, sizeof(lpIOContext->Overlapped));
	lpIOContext->wsabuf.buf = (char*)lpIOContext->Buffer + lpIOContext->nSentBytes;
	lpIOContext->wsabuf.len = MAX_IO_BUFFER_SIZE - lpIOContext->nSentBytes;
	lpIOContext->IOOperation = 0;
	lpIOContext->nWaitIO = 1;
	EnterCriticalSection(&scriti);
	lpSocketContext->dwIOCount++;
	LeaveCriticalSection(&scriti);

	int iResult = WSARecv(lpServer->m_Socket, &lpIOContext->wsabuf, 1, &dwReceived, &dwFlags, &lpIOContext->Overlapped, NULL);

	if (iResult == SOCKET_ERROR && WSAGetLastError() != WSA_IO_PENDING)
	{
		lpIOContext->nWaitIO = 0;
		EnterCriticalSection(&scriti);
		lpSocketContext->dwIOCount--;
		LeaveCriticalSection(&scriti);
		return false;
	}

	return true;
}

// Local queue-consumer integration, original sub_14004A8F0 and DS_Q2..EXDS_Q2,
// plus sub_1400305B0/1400307A0. Stack guard belongs in ServerEngine.h/.cpp.
// Construct immediately after a successful GetFromQueue, outside all locks.
// CQueue::GetFromQueue itself remains literal: it transfers, not retires, the
// existing node reference while returning original uindex and SQL epoch.
CServerWorkGuard::CServerWorkGuard(int aIndex)
{
	this->m_Index = aIndex;
}

// Local lifetime correction. Consumers keep old metadata valid through SQL,
// then release after every branch/default/early return. No old save is dropped.
CServerWorkGuard::~CServerWorkGuard()
{
	g_ServerMng.ReleaseWork(this->m_Index);
}

// Local owner lookup for S22 DS lifecycle sub_140067170/14004A520/140049FA0.
CServerConnection* CServerMng::GetConnection(int aIndex)
{
	if (aIndex < 0 || aIndex >= MAX_SERVER)
	{
		return NULL;
	}

	return &this->m_Connection[aIndex];
}

// Local lifetime correction for S22 DS sub_140066DF0. A successful accepted node
// keeps its original server metadata/slot alive through queue and dispatch.
bool CServerMng::RetainWork(int aIndex)
{
	CServerConnection* lpConnection = this->GetConnection(aIndex);

	if (lpConnection == NULL)
	{
		return false;
	}

	EnterCriticalSection(&scriti);

	if (lpConnection->m_bOccupied == false)
	{
		LeaveCriticalSection(&scriti);
		return false;
	}

	lpConnection->m_WorkReferences++;
	ResetEvent(this->m_hDrained);
	LeaveCriticalSection(&scriti);
	return true;
}

// Local reference retirement. Counter only: called after queue failure too,
// where an outer I/O lock may still exist. Explicit callers run deferred cleanup.
void CServerMng::ReleaseWork(int aIndex)
{
	CServerConnection* lpConnection = this->GetConnection(aIndex);

	if (lpConnection == NULL)
	{
		return;
	}

	EnterCriticalSection(&scriti);

	if (lpConnection->m_WorkReferences > 0)
	{
		lpConnection->m_WorkReferences--;
	}
	else
	{
		g_Log.Add(LOG_MAIN, "[IOCP] Work reference mismatch: Index(%d)", aIndex);
	}

	LeaveCriticalSection(&scriti);
}

// Local retirement publication. Caller holds the connection's existing type
// lock; the exact closing count provides the safe-loop driver's idle fast path.
void CServerMng::SetClosing(int aIndex)
{
	CServerConnection* lpConnection = this->GetConnection(aIndex);

	if (lpConnection == NULL)
	{
		return;
	}

	EnterCriticalSection(&scriti);

	if (lpConnection->m_bOccupied == true && lpConnection->m_bClosing == false)
	{
		lpConnection->m_bClosing = true;
		InterlockedIncrement(&this->m_ClosingCount);
	}

	LeaveCriticalSection(&scriti);
}

// Local close/retirement correction for S22 DS sub_14004A750/1400672F0.
// Preconditions: caller holds NO queue/I/O/registry lock. All actual I/O posts
// and completions update dwIOCount under scriti, even for immediate success.
void CServerMng::ProcessDeferredClose(int aIndex)
{
	CServerConnection* lpConnection = this->GetConnection(aIndex);

	if (lpConnection == NULL)
	{
		return;
	}

	bool bCleanup = false;
	EnterCriticalSection(&scriti);

	if (lpConnection->m_bOccupied == false || lpConnection->m_bClosing == false)
	{
		LeaveCriticalSection(&scriti);
		return;
	}

	if (lpConnection->m_WorkReferences == 0 && lpConnection->m_bCleanupStarted == false)
	{
		lpConnection->m_bCleanupStarted = true;
		bCleanup = true;
	}

	LeaveCriticalSection(&scriti);

	if (bCleanup == true)
	{
		this->DelServer(aIndex);
		EnterCriticalSection(&scriti);
		lpConnection->m_bCleanupDone = true;
		LeaveCriticalSection(&scriti);
	}

	EnterCriticalSection(&scriti);
	int iServerType = lpConnection->m_ServerType;
	LeaveCriticalSection(&scriti);

	if (iServerType < ST_JOINSERVER || iServerType > ST_EXDATASERVER)
	{
		return;
	}

	// The last completion retires its count before finishing its handler.
	// Wait for that handler's existing type lock before freeing its storage.
	EnterCriticalSection(&criti[iServerType]);
	EnterCriticalSection(&scriti);
	tagSERVER_ENGINE* lpServer = &this->m_Server[aIndex];

	if (lpConnection->m_ServerType != iServerType || lpConnection->m_bOccupied == false || lpConnection->m_bClosing == false || lpConnection->m_bCleanupDone == false || lpConnection->m_WorkReferences != 0 || lpServer->PerSocketContext->dwIOCount != 0)
	{
		LeaveCriticalSection(&scriti);
		LeaveCriticalSection(&criti[iServerType]);
		return;
	}

	// No worker/queue callback may still refer to this connection now. The
	// remaining send front was retained through its actual completion.
	lpConnection->m_SendQueue.Clear();
	lpServer->m_Index = -1;
	lpServer->m_State = SS_CLOSED;
	lpServer->m_Type = ST_NONE;
	lpServer->m_Socket = INVALID_SOCKET;
	lpServer->m_ServerCode = 0xFFFF;
	memset(lpServer->m_ServerIp, 0, sizeof(lpServer->m_ServerIp));
	lpConnection->m_ServerType = ST_NONE;
	lpConnection->m_bOccupied = false;
	lpConnection->m_bClosing = false;
	InterlockedDecrement(&this->m_ClosingCount);
	this->m_iServerCount--;

	bool bDrained = true;

	for (int i = 0; i < MAX_SERVER; i++)
	{
		if (this->m_Connection[i].m_bOccupied == true)
		{
			bDrained = false;
			break;
		}
	}

	if (bDrained == true)
	{
		SetEvent(this->m_hDrained);
	}

	LeaveCriticalSection(&scriti);
	LeaveCriticalSection(&criti[iServerType]);
}

// Local close driver for the original queue/completion/accept loop boundaries.
// Invoke only after the complete business handler returned and released all its
// subsystem locks. A release or DataSend failure never invokes Down itself.
void CServerMng::ProcessDeferredCloseAll()
{
	if (InterlockedCompareExchange(&this->m_ClosingCount, 0, 0) == 0)
	{
		return;
	}

	int Index[MAX_SERVER];
	int iCount = 0;
	EnterCriticalSection(&scriti);

	for (int i = 0; i < MAX_SERVER; i++)
	{
		if (this->m_Connection[i].m_bOccupied == true && this->m_Connection[i].m_bClosing == true)
		{
			Index[iCount++] = i;
		}
	}

	LeaveCriticalSection(&scriti);

	for (int i = 0; i < iCount; i++)
	{
		this->ProcessDeferredClose(Index[i]);
	}
}

// Local shutdown coordination for S22 DS sub_1400492B0; not a new timeout/cap.
void CServerMng::SetStopping()
{
	InterlockedExchange(&this->m_bStopping, 1);
}

// Local shutdown state, shared by accept/DataSend before posting new operations.
bool CServerMng::IsStopping() const
{
	return InterlockedCompareExchange((volatile LONG*)&this->m_bStopping, 0, 0) != 0;
}

// Local waitable lifetime condition, owned by existing CServerMng.
HANDLE CServerMng::GetDrainedEvent() const
{
	return this->m_hDrained;
}

// Local continuation for S22 DS sub_14004A520/140049FA0. Caller holds the
// existing server-type I/O critical section and has verified the active slot.
bool CServerMng::PostSend(int aIndex, bool bNewPacket)
{
	CServerConnection* lpConnection = this->GetConnection(aIndex);

	if (lpConnection == NULL || lpConnection->m_SendQueue.IsEmpty() == true)
	{
		return false;
	}

	tagSERVER_ENGINE* lpServer = &this->m_Server[aIndex];
	_PER_SOCKET_CONTEXT* lpSocketContext = lpServer->PerSocketContext;
	_PER_IO_CONTEXT* lpIOContext = &lpSocketContext->IOContext[1];

	if (lpIOContext->nWaitIO != 0)
	{
		return false;
	}

	if (bNewPacket == true)
	{
		lpIOContext->nTotalBytes = (int)lpConnection->m_SendQueue.GetSize();
		lpIOContext->nSentBytes = 0;
	}

	memset(&lpIOContext->Overlapped, 0, sizeof(lpIOContext->Overlapped));
	lpIOContext->IOOperation = 1;
	lpIOContext->wsabuf.buf = (char*)lpConnection->m_SendQueue.GetBuffer() + lpIOContext->nSentBytes;
	lpIOContext->wsabuf.len = lpIOContext->nTotalBytes - lpIOContext->nSentBytes;
	lpIOContext->nWaitIO = 1;
	EnterCriticalSection(&scriti);
	lpSocketContext->dwIOCount++;
	LeaveCriticalSection(&scriti);

	int iResult = WSASend(lpServer->m_Socket, &lpIOContext->wsabuf, 1, NULL, 0, &lpIOContext->Overlapped, NULL);

	if (iResult == SOCKET_ERROR && WSAGetLastError() != WSA_IO_PENDING)
	{
		lpIOContext->nWaitIO = 0;
		EnterCriticalSection(&scriti);
		lpSocketContext->dwIOCount--;
		LeaveCriticalSection(&scriti);
		return false;
	}

	return true;
}

// Local ownership correction for S22 DS sub_14004A520; no original helper identity claimed.
CServerSendQueue::CServerSendQueue()
{
	this->m_lpHead = NULL;
	this->m_lpTail = NULL;
}

// Local lifecycle integration: CServerMng must drain I/O before destroying this owner.
CServerSendQueue::~CServerSendQueue()
{
	this->Clear();
}

// Local ownership correction for S22 DS sub_14004A520: copy before the caller returns.
bool CServerSendQueue::Push(const BYTE* lpMessage, DWORD dwSize)
{
	if (lpMessage == NULL || dwSize == 0)
	{
		return false;
	}

	SERVER_SEND_BUFFER* lpNode = (SERVER_SEND_BUFFER*)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(SERVER_SEND_BUFFER));

	if (lpNode == NULL)
	{
		return false;
	}

	lpNode->lpBuffer = (BYTE*)HeapAlloc(GetProcessHeap(), 0, dwSize);

	if (lpNode->lpBuffer == NULL)
	{
		HeapFree(GetProcessHeap(), 0, lpNode);
		return false;
	}

	memcpy(lpNode->lpBuffer, lpMessage, dwSize);
	lpNode->dwSize = dwSize;

	if (this->m_lpTail == NULL)
	{
		this->m_lpHead = lpNode;
	}
	else
	{
		this->m_lpTail->lpNext = lpNode;
	}

	this->m_lpTail = lpNode;
	return true;
}

// Local completion ownership for S22 DS sub_140049FA0: caller proves front is no longer in flight.
void CServerSendQueue::Pop()
{
	SERVER_SEND_BUFFER* lpNode = this->m_lpHead;

	if (lpNode == NULL)
	{
		return;
	}

	this->m_lpHead = lpNode->lpNext;

	if (this->m_lpHead == NULL)
	{
		this->m_lpTail = NULL;
	}

	HeapFree(GetProcessHeap(), 0, lpNode->lpBuffer);
	HeapFree(GetProcessHeap(), 0, lpNode);
}

// Local lifecycle integration for S22 DS sub_14004A750/1400492B0; caller proves no pending front.
void CServerSendQueue::Clear()
{
	while (this->m_lpHead != NULL)
	{
		this->Pop();
	}
}

// Local close integration: cancel frees unposted nodes while preserving storage still owned by Winsock.
void CServerSendQueue::DiscardUnposted(bool bSendPending)
{
	if (bSendPending == false || this->m_lpHead == NULL)
	{
		this->Clear();
		return;
	}

	SERVER_SEND_BUFFER* lpNode = this->m_lpHead->lpNext;
	this->m_lpHead->lpNext = NULL;
	this->m_lpTail = this->m_lpHead;

	while (lpNode != NULL)
	{
		SERVER_SEND_BUFFER* lpNext = lpNode->lpNext;
		HeapFree(GetProcessHeap(), 0, lpNode->lpBuffer);
		HeapFree(GetProcessHeap(), 0, lpNode);
		lpNode = lpNext;
	}
}

// Local queue accessor for S22 DS sub_14004A520/140049FA0.
BYTE* CServerSendQueue::GetBuffer() const
{
	return (this->m_lpHead == NULL) ? NULL : this->m_lpHead->lpBuffer;
}

// Local queue accessor for S22 DS sub_14004A520/140049FA0.
DWORD CServerSendQueue::GetSize() const
{
	return (this->m_lpHead == NULL) ? 0 : this->m_lpHead->dwSize;
}

// Local queue accessor for S22 DS sub_14004A520/140049FA0.
bool CServerSendQueue::IsEmpty() const
{
	return this->m_lpHead == NULL;
}

// Local manager-owned lifetime state for S22 CServerMng sub_1400670C0.
CServerConnection::CServerConnection()
{
	this->m_WorkReferences = 0;
	this->m_ServerType = ST_NONE;
	this->m_bOccupied = false;
	this->m_bClosing = false;
	this->m_bCleanupStarted = false;
	this->m_bCleanupDone = false;
}

// Local coordination around S22 sub_1400490B0. Constructor state makes the
// close-before-start path explicit rather than deleting uninitialized locks.
void CServerMng::InitializeNetworkLocks()
{
	InitializeCriticalSection(&scriti);
	this->m_bRegistryLockInitialized = true;
}

// Local startup/close coordination. Network locks are initialized before any
// accept/queue/completion worker, and released only after all such workers join.
bool CServerMng::IsNetworkInitialized() const
{
	return this->m_bRegistryLockInitialized;
}

// Local coordination after existing IocpServerWorker initializes its type lock.
void CServerMng::SetTypeLockInitialized(int iServerType)
{
	this->m_bTypeLockInitialized[iServerType] = true;
}

// Local close stage, called only after all main and secondary workers joined.
void CServerMng::ReleaseNetworkLocks()
{
	for (int i = ST_JOINSERVER; i <= ST_EXDATASERVER; i++)
	{
		if (this->m_bTypeLockInitialized[i] == true)
		{
			DeleteCriticalSection(&criti[i]);
			this->m_bTypeLockInitialized[i] = false;
		}
	}

	if (this->m_bRegistryLockInitialized == true)
	{
		DeleteCriticalSection(&scriti);
		this->m_bRegistryLockInitialized = false;
	}
}

// Local queue-worker stop stage. ST_NONE means all existing server types.
void CServerMng::StopQueueWorkers(int iServerType)
{
	for (int i = ST_JOINSERVER; i <= ST_EXDATASERVER; i++)
	{
		if (iServerType == ST_NONE || i == iServerType)
		{
			InterlockedExchange(&this->m_bStopQueueWorkers[i], 1);
		}
	}
}

// Local existing QueueThreadLoop predicate; no protocol or timing value changed.
bool CServerMng::AreQueueWorkersStopped(int iServerType) const
{
	return InterlockedCompareExchange((volatile LONG*)&this->m_bStopQueueWorkers[iServerType], 0, 0) != 0;
}
