//////////////////////////////////////////////////////////////////////
// giocp.h
// S22: IOCP server of the dump ("giocp.cpp", 1400490B0..14004B151). One listen socket / completion port
// per server type (JoinServer, DataServer, ExDataServer), packets queued by RecvDataParse into 8 CQueue
// (5 DataServer, 1 JoinServer, 2 ExDataServer) consumed by one thread each.
#ifndef GIOCP_H
#define GIOCP_H

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "CQueue.h"

enum eSERVER_TYPE
{
	ST_NONE = 0,
	ST_JOINSERVER = 1,
	ST_DATASERVER = 2,
	ST_EXDATASERVER = 3,
};

#define MAX_SERVER_TYPE			6		// CreateGIocp 1400491E0: "[IOCP] Max ServerType reached"
#define MAX_IO_BUFFER_SIZE		0x4000	// 16384 (9.5: 100000)
#define MAX_IO_THREAD_HANDLES	16

struct _PER_IO_CONTEXT	// 0x8048 bytes
{
	WSAOVERLAPPED Overlapped;						// +0x00
	WSABUF wsabuf;									// +0x20
	unsigned char Buffer[MAX_IO_BUFFER_SIZE];		// +0x30
	unsigned char BufferSecond[MAX_IO_BUFFER_SIZE];	// +0x4030 (not used by the S22 send)
	int nSecondOfs;									// +0x8030
	int nTotalBytes;								// +0x8034
	int nSentBytes;									// +0x8038
	int IOOperation;								// +0x803C (0 recv, 1 send)
	int nWaitIO;									// +0x8040
};

struct _PER_SOCKET_CONTEXT	// 0x100A8 bytes (allocated by the CServerMng constructor 1400670C0)
{
	SOCKET m_socket;					// +0x00
	int nIndex;							// +0x08
	_PER_IO_CONTEXT IOContext[2];		// +0x10 (0 recv, 1 send)
	int dwIOCount;						// +0x100A0
};

static_assert(sizeof(_PER_IO_CONTEXT) == 0x8048, "_PER_IO_CONTEXT size");
static_assert(sizeof(_PER_SOCKET_CONTEXT) == 0x100A8, "_PER_SOCKET_CONTEXT size");

extern CRITICAL_SECTION scriti;		// 1400BBE60
extern CRITICAL_SECTION criti[MAX_SERVER_TYPE];	// 1400BBE90 (by server type)

BOOL IocpServerStart();												// 1400490B0
BOOL CreateGIocp(int server_port, eSERVER_TYPE eServerType);		// 1400491E0
void DestroyGIocp();												// 1400492B0
BOOL CreateListenSocket(DWORD dwServerCountIndex);					// 140049450
unsigned long __stdcall IocpServerWorker(DWORD pIocpServerParameter);	// 140049620
unsigned long __stdcall ServerWorkerThread(HANDLE CompletionPortID);	// 140049FA0
BOOL RecvDataParse(_PER_IO_CONTEXT * lpIOContext, int uIndex);		// 14004A240
BOOL DataSend(int aIndex, unsigned char* lpMsg, DWORD dwSize, char* szFunction = NULL);	// 14004A520
BOOL UpdateCompletionPort(SOCKET sd, int ClientIndex, DWORD dwServerTypeCount);		// 14004A6E0
void CloseClient(_PER_SOCKET_CONTEXT * lpPerSocketContext);			// 14004A750
void CloseClient(int index);										// 14004A7D0

extern CQueue m_DSQueue1;		// 14031A3D0
extern CQueue m_DSQueue2;		// 14031A420
extern CQueue m_DSQueue3;		// 14031A470
extern CQueue m_DSQueue4;		// 14031A4C0
extern CQueue m_DSQueue5;		// 14031A510
extern CQueue m_JSQueue;		// 14031A560
extern CQueue m_EXDSQueue1;		// 14031A5B0
extern CQueue m_EXDSQueue2;		// 14031A600 (ExDataServer heads 0xBD and 0xFB)

#endif
