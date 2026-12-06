//////////////////////////////////////////////////////////////////////
// QueueTimer.cpp
#include "StdAfx.h"
#include "QueueTimer.h"

CQueueTimer::CQueueTimer()
{
	this->m_callback = NULL;
	this->QueueTimerInit();
}

CQueueTimer::~CQueueTimer()
{
	if (this->m_hTimerQueue != INVALID_HANDLE_VALUE)
	{
		this->DeleteQueueTimer();
	}

	while (!this->m_EventIdStack.empty())
	{
		this->m_EventIdStack.pop();
	}
}

void CQueueTimer::RegCallBack(WAITORTIMERCALLBACK callback)
{
	this->m_callback = callback;
}

void CQueueTimer::QueueTimerInit()
{
	this->m_hTimerQueue = CreateTimerQueue();
}

void CQueueTimer::PushEventID(int eventID)
{
	this->m_EventIdStack.push(eventID);
}

void CQueueTimer::PopEventID()
{
	this->m_EventIdStack.pop();
}

int CQueueTimer::GetEventID()
{
	return this->m_EventIdStack.top();
}

// S22 IGC.GameServer_R_dump.exe sub_14053F160: push the event id, CreateTimerQueueTimer (due 1000 ms), pop it on failure
int CQueueTimer::CreateTimer(int eventID, DWORD period, DWORD flags)
{
	HANDLE hTimer = INVALID_HANDLE_VALUE;
	this->PushEventID(eventID);
	int tmpEventID = this->GetEventID();

	int result = CreateTimerQueueTimer(&hTimer, this->m_hTimerQueue, this->m_callback, (PVOID)tmpEventID, 1000, period, flags);

	if (result == 0)
	{
		this->PopEventID();
	}

	return result;
}

// Local integration (GS shutdown): DeleteTimerQueue did not wait for the callbacks still running, so a timer could
// run on gObj after GameMainFree freed it. Waits up to 5 s for them (bounded so a blocked callback cannot hang the close)
void CQueueTimer::DeleteQueueTimer()
{
	if (this->m_hTimerQueue == INVALID_HANDLE_VALUE || this->m_hTimerQueue == NULL)
	{
		return;
	}

	HANDLE hEvent = CreateEvent(NULL, TRUE, FALSE, NULL);

	DeleteTimerQueueEx(this->m_hTimerQueue, hEvent);	// with an event it returns at once (ERROR_IO_PENDING while callbacks run)
	this->m_hTimerQueue = INVALID_HANDLE_VALUE;

	if (hEvent != NULL)
	{
		WaitForSingleObject(hEvent, 5000);
		CloseHandle(hEvent);
	}
}




//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

