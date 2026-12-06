// Giocp.h
//------------------------------------------
// Decompiled by Deathway
// Date : 2007-03-09
//------------------------------------------

#ifndef GIOCP_H
#define GIOCP_H

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

// S22: IOCP of the dump (14008BB00..14008D085). Buffers of 0x2000 bytes (dump: wsabuf.len 0x2000 14008C1D5, max
// message 0x2000 14008C9AF, buffer over at 0x1FFF 14008CA33); context of 0x80A8 bytes (CUserMng ctor 1400910E0).
#define MAX_IO_BUFFER_SIZE		0x2000
#define MAX_IO_THREAD_HANDLES	16

struct _PER_IO_CONTEXT
{
	WSAOVERLAPPED Overlapped;	// +0x00
	WSABUF wsabuf;				// +0x20
	unsigned char Buffer[MAX_IO_BUFFER_SIZE];		// +0x30
	unsigned char BufferSecond[MAX_IO_BUFFER_SIZE];	// +0x2030
	int nSecondOfs;		// +0x4030
	int nTotalBytes;	// +0x4034
	int nSentBytes;		// +0x4038
	int IOOperation;	// +0x403C 0 recv, 1 send
	int nWaitIO;		// +0x4040
};
static_assert(sizeof(_PER_IO_CONTEXT) == 0x4048, "_PER_IO_CONTEXT");

struct _PER_SOCKET_CONTEXT
{
	SOCKET m_socket;	// +0x00
	int nIndex;			// +0x08
	_PER_IO_CONTEXT IOContext[2];	// +0x10 recv, +0x4058 send
	int dwIOCount;		// +0x80A0 operations posted and not yet returned by the completion port
};
static_assert(sizeof(_PER_SOCKET_CONTEXT) == 0x80A8, "_PER_SOCKET_CONTEXT");

class CIOCP
{
public:

	bool CreateGIocp(int server_port);								// dump 14008BB00
	void DestroyGIocp();											// dump 14008BB70
	bool CreateListenSocket();										// dump 14008BC00
	bool RecvDataParse(_PER_IO_CONTEXT * lpIOContext, int uIndex);	// dump 14008C6A0
	bool DataSend(int aIndex, unsigned char* lpMsg, DWORD dwSize);	// dump 14008C910
	bool IoSendSecond(_PER_SOCKET_CONTEXT * lpPerSocketContext);	// dump 14008CC30
	bool IoMoreSend(_PER_SOCKET_CONTEXT * lpPerSocketContext);		// dump 14008CDC0
	bool UpdateCompletionPort(SOCKET sd, int ClientIndex);			// dump 14008CF00
	void CloseClient(_PER_SOCKET_CONTEXT * lpPerSocketContext);	// dump 14008CF70
	void CloseClient(int index);									// dump 14008CFF0

private:

	int g_ServerPort;					// dump 140332A90
	HANDLE g_IocpThreadHandle;			// dump 140332A80
	HANDLE g_ThreadHandles[MAX_IO_THREAD_HANDLES];	// dump 140332AA0
	DWORD g_dwThreadCount;				// dump 140332B20
	CRITICAL_SECTION criti;				// dump 140332B28
	HANDLE g_CompletionPort;			// dump 140332A88
	SOCKET g_Listen;					// dump 14032F5E0

	static DWORD WINAPI IocpServerWorkerEP(void * pThis)
	{
		return ((CIOCP *)pThis)->IocpServerWorker();
	}

	static DWORD WINAPI ServerWorkerThreadEP(void * pThis)
	{
		return ((CIOCP *)pThis)->ServerWorkerThread();
	}

	DWORD IocpServerWorker();		// dump 14008BD70
	DWORD ServerWorkerThread();		// dump 14008C3D0

};


#endif

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

