//////////////////////////////////////////////////////////////////////
// CQueue.cpp
// S22: CQueue of the dump (140066BC0..140067037). Same algorithm as 9.5 (WebZen); the 9.5 helpers
// without equivalent in the dump (Init, Free, AddToQueueList, StartQ, NextQ, GetCurData, Pop, DeleteNode,
// SetCurDataSending) were removed.
#include "stdafx.h"
#include "CQueue.h"
#include "ServerEngine.h"

// 140066BC0
CQueue::CQueue(unsigned int nMaxNode)
{
	this->m_Max_Node = nMaxNode;
	this->m_pHead = this->m_pTail = NULL;
	this->m_Count = 0;

	BOOL bSuccess = InitializeCriticalSectionAndSpinCount(&this->m_CriticalSection, SPIN_COUNT);

	if ( !bSuccess )
	{
		if ( GetLastError() == STATUS_NO_MEMORY )
		{
			InitializeCriticalSection(&this->m_CriticalSection);
		}
	}
}

// 140066C70
CQueue::~CQueue()
{
	this->DeleteAllNodes();
	DeleteCriticalSection(&this->m_CriticalSection);
}

// 140066CA0
unsigned int CQueue::GetCount()
{
	EnterCriticalSection(&this->m_CriticalSection);
	unsigned int nNum = this->m_Count;
	LeaveCriticalSection(&this->m_CriticalSection);
	return nNum;
}

// 140066CE0
unsigned int CQueue::GetCount_NoLock()
{
	return this->m_Count;
}

// 140066CF0
BOOL CQueue::AddTail(ListNode* pNewNode)
{
	EnterCriticalSection(&this->m_CriticalSection);

	BOOL bRet = TRUE;

	if ( this->m_Count < MAX_NODE )
	{
		pNewNode->pUpLink = this->m_pTail;
		pNewNode->pDownLink = NULL;

		if ( this->m_pHead == NULL )
		{
			this->m_pHead = pNewNode;
		}
		else
		{
			this->m_pTail->pDownLink = pNewNode;
		}

		this->m_Count++;
		this->m_pTail = pNewNode;
	}
	else
	{
		bRet = FALSE;
	}

	LeaveCriticalSection(&this->m_CriticalSection);
	return bRet;
}

// 140066D80
ListNode* CQueue::GetHeadNode()
{
	EnterCriticalSection(&this->m_CriticalSection);

	ListNode* pNode = NULL;

	if ( this->m_pHead )
	{
		pNode = this->m_pHead;

		if ( this->m_pHead->pDownLink )
		{
			this->m_pHead->pDownLink->pUpLink = NULL;
			this->m_pHead = this->m_pHead->pDownLink;
		}
		else
		{
			this->m_pTail = NULL;
			this->m_pHead = NULL;
		}

		this->m_Count--;
	}

	LeaveCriticalSection(&this->m_CriticalSection);
	return pNode;
}

// S22 IGC.DataServer_dump.exe sub_140066DF0. Local correction: accepted nodes
// retain their original connection until dispatch ends. Free both allocations
// on every rejected enqueue; the original leaks them when AddTail fails.
BOOL CQueue::AddToQueue(const BYTE* pObject, unsigned int nSize, BYTE headcode, int uindex, int iSessionId)
{
	if (nSize < 1 || nSize > 65536 || pObject == NULL)
	{
		return FALSE;
	}

	if (g_ServerMng.RetainWork(uindex) == false)
	{
		return FALSE;
	}

	BOOL bRet = FALSE;
	ListNode* lpNode = NULL;
	BYTE* lpMessage = NULL;

	EnterCriticalSection(&this->m_CriticalSection);
	lpNode = (ListNode*)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(ListNode));

	if (lpNode != NULL)
	{
		lpMessage = (BYTE*)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, nSize);

		if (lpMessage != NULL)
		{
			memcpy(lpMessage, pObject, nSize);
			lpNode->uindex = uindex;
			lpNode->iSessionId = iSessionId;
			lpNode->pObject = lpMessage;
			lpNode->nSize = nSize;
			lpNode->headcode = headcode;
			lpNode->bSending = 0;
			lpNode->nOfs = 0;
			bRet = this->AddTail(lpNode);
		}
	}

	LeaveCriticalSection(&this->m_CriticalSection);

	if (bRet == FALSE)
	{
		if (lpMessage != NULL)
		{
			HeapFree(GetProcessHeap(), 0, lpMessage);
		}

		if (lpNode != NULL)
		{
			HeapFree(GetProcessHeap(), 0, lpNode);
		}

		// Counter only: a caller may still hold an outer I/O lock.
		// The owning worker/dispatch explicitly runs deferred close afterward.
		g_ServerMng.ReleaseWork(uindex);
	}

	return bRet;
}

// 140066F30
BOOL CQueue::GetFromQueue(BYTE* pObject, unsigned int * pSize, BYTE * headcode, int * uindex, int * iSessionId)
{
	ListNode* pNode = this->GetHeadNode();

	if ( pNode )
	{
		memcpy(pObject, pNode->pObject, pNode->nSize);
		*pSize = pNode->nSize;
		*headcode = pNode->headcode;
		*uindex = pNode->uindex;
		*iSessionId = pNode->iSessionId;

		HeapFree(GetProcessHeap(), 0, pNode->pObject);
		HeapFree(GetProcessHeap(), 0, pNode);
		return TRUE;
	}

	return FALSE;
}

// S22 IGC.DataServer_dump.exe sub_140066FD0. Local correction: free payloads
// and retire the node references outside the queue lock. Normal transport
// shutdown drains accepted work before reaching static queue destructors.
void CQueue::DeleteAllNodes()
{
	EnterCriticalSection(&this->m_CriticalSection);
	ListNode* lpNode = this->m_pHead;
	this->m_pHead = NULL;
	this->m_pTail = NULL;
	this->m_Count = 0;
	LeaveCriticalSection(&this->m_CriticalSection);

	while (lpNode != NULL)
	{
		ListNode* lpNext = lpNode->pDownLink;
		int iServerIndex = lpNode->uindex;
		HeapFree(GetProcessHeap(), 0, lpNode->pObject);
		HeapFree(GetProcessHeap(), 0, lpNode);
		g_ServerMng.ReleaseWork(iServerIndex);
		lpNode = lpNext;
	}
}
