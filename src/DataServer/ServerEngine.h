// ServerEngine.h
// S22: CServerMng of the dump (object g_ServerMng 1403946C0, RTTI .?AVCServerMng@@, 0x3210 bytes,
// 140067040..14006742D). SDK adds local lifetime ownership after the native prefix. 200 server slots of 0x40 bytes (9.5: tagSERVER_ENGINE array g_Server
// sized by IGCDS.ini MAX_SERVER). The dispatch to the protocols is done by the queue threads of
// giocp.cpp by server type (the S22 slot has no ProtocolCore pointer).
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_SERVERENGINE_H__7F7AC7E2_C979_41EA_95BF_375D4A6729C5__INCLUDED_)
#define AFX_SERVERENGINE_H__7F7AC7E2_C979_41EA_95BF_375D4A6729C5__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "giocp.h"

#define MAX_SERVER		200		// 0xC8

enum eSERVER_STATE
{
	SS_CLOSED = 0,
	SS_CONNECTED = 1,
	SS_LOGGED = 2,			// set by the login packet of each protocol (DS head 0x00, JS head 0x00, ExDB head 0x00)
	SS_GUILD = 3,
	SS_CHAT = 4,
};

#pragma pack(push, 1)
struct tagSERVER_ENGINE		// 0x40 bytes, g_ServerMng+0x08 + aIndex * 0x40
{
	int m_Index;					// +0x00 (-1 free)
	int m_Reserved04;				// +0x04
	SOCKET m_Socket;				// +0x08 (INVALID_SOCKET)
	int m_State;					// +0x10 eSERVER_STATE
	int m_Type;						// +0x14 eSERVER_TYPE
	DWORD m_dwServerInfo;			// +0x18 DS login: DWORD +0x4C of the login packet
	char m_ServerIp[20];			// +0x1C
	struct _PER_SOCKET_CONTEXT * PerSocketContext;	// +0x30 (allocated once by the constructor)
	WORD m_ServerCode;				// +0x38 (0xFFFF)
	WORD m_ServerGroup;				// +0x3A g_MapServerManager.GetMapSvrGroup(ServerCode) (1400550C0)
	BYTE m_ServerKind;				// +0x3C DS login: BYTE +0x48 of the login packet
	BYTE m_Reserved3D[3];			// +0x3D
};
#pragma pack(pop)

static_assert(sizeof(tagSERVER_ENGINE) == 0x40, "tagSERVER_ENGINE size");

struct SERVER_SEND_BUFFER
{
	SERVER_SEND_BUFFER* lpNext;
	BYTE* lpBuffer;
	DWORD dwSize;
};

// Owns copied outgoing bytes. A front node remains alive until its single
// outstanding WSASend completes, including cancellation. No receive cap or
// production timeout is introduced; C1/C2 wire bytes are never transformed.
class CServerSendQueue
{
public:
	CServerSendQueue();
	~CServerSendQueue();

	bool Push(const BYTE* lpMessage, DWORD dwSize);
	void Pop();
	void Clear();
	void DiscardUnposted(bool bSendPending);
	BYTE* GetBuffer() const;
	DWORD GetSize() const;
	bool IsEmpty() const;

private:
	SERVER_SEND_BUFFER* m_lpHead;
	SERVER_SEND_BUFFER* m_lpTail;
};

// Manager-owned local state, separate from tagSERVER_ENGINE/_PER_IO_CONTEXT.
// Work refs include queued nodes, their dispatch, and unlocked I/O/post-error tails.
// They prevent slot reuse between retiring the last I/O and its close driver.
// Transferring to a
// secondary Friend/Mail queue acquires its reference before releasing parent.
// No connection generation is needed because the slot cannot recycle until
// all accepted work, I/O and one-time Down cleanup have drained.
class CServerConnection
{
public:
	CServerConnection();

	CServerSendQueue m_SendQueue;
	unsigned int m_WorkReferences;
	int m_ServerType;
	bool m_bOccupied;
	bool m_bClosing;
	bool m_bCleanupStarted;
	bool m_bCleanupDone;
};

// Local operation guard: adopts a retained queue/handler reference. It does not
// acquire a second reference. Destruction only retires a counter and can occur
// under a business subsystem lock. Down runs later at a safe outer loop boundary.
class CServerWorkGuard
{
public:
	CServerWorkGuard(int aIndex);
	~CServerWorkGuard();

private:
	int m_Index;
};

class CServerMng
{
public:
	CServerMng();					// 1400670C0
	virtual ~CServerMng();			// 140067070

	int AddServer(SOCKET Socket, char * Ip, int ServerIndex, eSERVER_TYPE eServerType);	// 140067170
	int SearchFreeIndex();			// 140067240 (virtualized in the dump)
	void DelServer(int aIndex);		// 1400672F0
	tagSERVER_ENGINE * GetServer(int aIndex);	// 1400673E0 (wrong index: error log and slot 0)
	int GetServerCount() const { return this->m_iServerCount; }

	// Local SDK lifetime ownership for the original CServerMng transport.
	CServerConnection* GetConnection(int aIndex);
	bool RetainWork(int aIndex);
	void ReleaseWork(int aIndex);
	void SetClosing(int aIndex);
	void ProcessDeferredClose(int aIndex);
	void ProcessDeferredCloseAll();
	bool PostSend(int aIndex, bool bNewPacket);
	bool PostReceive(int aIndex);
	void SetStopping();
	bool IsStopping() const;
	void StopQueueWorkers(int iServerType);
	bool AreQueueWorkersStopped(int iServerType) const;
	void JoinQueueWorkers(int iServerType);
	void StopCompletionWorkers(DWORD dwServerTypeCount);
	void InitializeNetworkLocks();
	bool IsNetworkInitialized() const;
	void SetTypeLockInitialized(int iServerType);
	void ReleaseNetworkLocks();
	HANDLE GetDrainedEvent() const;

	tagSERVER_ENGINE m_Server[MAX_SERVER];	// +0x0008
	int m_iServerCount;				// +0x3208
	int m_iSearchIndex;				// +0x320C

private:
	// Non-POD owned objects stay outside the memset/HeapAlloc IO structs.
	CServerConnection m_Connection[MAX_SERVER];
	HANDLE m_hDrained;
	volatile LONG m_bStopping;
	volatile LONG m_ClosingCount; // retiring occupied slots,0..MAX_SERVER; safe-loop idle fast path
	volatile LONG m_bStopQueueWorkers[MAX_SERVER_TYPE];
	bool m_bRegistryLockInitialized;
	bool m_bTypeLockInitialized[MAX_SERVER_TYPE];

};

extern CServerMng g_ServerMng;

#endif // !defined(AFX_SERVERENGINE_H__7F7AC7E2_C979_41EA_95BF_375D4A6729C5__INCLUDED_)
