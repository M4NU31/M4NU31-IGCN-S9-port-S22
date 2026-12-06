//////////////////////////////////////////////////////////////////////
// CQueue.h
// S22: CQueue of the dump (RTTI .?AVCQueue@@, 0x50 bytes, 140066BC0..140067037).
// Packet queue between the IOCP workers (RecvDataParse) and the queue threads of giocp.cpp.
// Local SDK correction: a successful node retains uindex ownership until its dispatch guard ends.
// iSessionId remains the original SQL reconnect epoch, not a connection identity.
// Objects: m_DSQueue1..5, m_JSQueue, m_EXDSQueue1..2 (14031A3D0.., step 0x50).
#ifndef __CQUEUE_H__
#define __CQUEUE_H__
#include <winsock2.h>

#define MAX_BUFF_SIZE		100000

typedef struct _PER_IO_CONTEXT_L	// 0x186E8 bytes
{
	OVERLAPPED					Overlapped;		// +0x00
	WSABUF						wsabuf;			// +0x20
	CHAR						Buffer[MAX_BUFF_SIZE];	// +0x30
	int							nTotalBytes;	// +0x186D0
	int							nSentBytes;		// +0x186D4
	int							IOOperation;	// +0x186D8
	void*						ListNode;		// +0x186E0
} PER_IO_CONTEXT_L, * LPPER_IO_CONTEXT_L;

typedef struct _ListNode	// 0x18718 bytes (HeapAlloc size of AddToQueue 140066DF0)
{
	struct _ListNode*	pUpLink;		// +0x00
	struct _ListNode*	pDownLink;		// +0x08
	unsigned char *		pObject;		// +0x10
	unsigned int		nSize;			// +0x18
	BOOL				bSending;		// +0x1C
	int					nOfs;			// +0x20
	BYTE				headcode;		// +0x24
	int					uindex;			// +0x28
	int					iSessionId;		// +0x2C
	PER_IO_CONTEXT_L	IoCtxt;			// +0x30
} ListNode;

static_assert(sizeof(ListNode) == 0x18718, "ListNode size");

#define MAX_NODE		50000	// 0xC350
#define SPIN_COUNT		4000	// 0xFA0

class CQueue
{
public:
	CQueue(unsigned int nMaxNode = MAX_NODE);	// 140066BC0
	virtual ~CQueue();							// 140066C70

	unsigned int	GetCount();					// 140066CA0
	unsigned int	GetCount_NoLock();			// 140066CE0
	BOOL			AddToQueue(const BYTE* pObject, unsigned int nSize, BYTE headcode, int uindex, int iSessionId);	// 140066DF0
	BOOL			GetFromQueue(BYTE * pObject, unsigned int * pSize, BYTE * headcode, int * uindex, int * iSessionId);	// 140066F30

private:

	ListNode*	GetHeadNode();					// 140066D80
	BOOL		AddTail(ListNode* pNewNode);	// 140066CF0
	void		DeleteAllNodes();				// 140066FD0

	unsigned int		m_Count;				// +0x08
	unsigned int		m_Max_Node;				// +0x0C
	ListNode*			m_pHead;				// +0x10
	ListNode*			m_pTail;				// +0x18
	ListNode*			m_pCur;					// +0x20
	CRITICAL_SECTION	m_CriticalSection;		// +0x28
};

#endif
