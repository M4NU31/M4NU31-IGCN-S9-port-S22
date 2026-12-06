//////////////////////////////////////////////////////////////////////
// BonusEvent.cpp
#include "stdafx.h"
#include "BonusEvent.h"
#include "TLog.h"
#include "TNotice.h"
#include "user.h"
#include "protocol.h"
#include "configread.h"
#include "BuffEffectSlot.h"

CBonusEvent g_BonusEvent;

CBonusEvent::CBonusEvent()
{
	InitializeCriticalSection(&this->m_criti);
	this->m_vtEventData.clear();
	this->hThread = NULL;
	this->m_bThreadStop = false;
}

CBonusEvent::~CBonusEvent() 
{
	if (this->hThread != NULL)
	{
		TerminateThread(this->hThread, 0);
	}

	DeleteCriticalSection(&this->m_criti);
}

void CBonusEvent::LoadFile(char *szFile)
{
	EnterCriticalSection(&this->m_criti);

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("Error loading %s file (%s)", szFile, res.description());
		LeaveCriticalSection(&this->m_criti);
		return;
	}

	this->m_vtEventData.clear();

	pugi::xml_node main = file.child("BonusEvent");

	this->m_bEventEnable = main.attribute("Enable").as_bool();
	this->m_bEventNotice = main.attribute("DisplayNotice").as_bool();
	
	for (pugi::xml_node Event = main.child("Event"); Event; Event = Event.next_sibling())
	{
		std::shared_ptr<BONUS_EVENT_DATA> bonus_event_ptr_(new BONUS_EVENT_DATA);

		bonus_event_ptr_->wDayOfWeek = Event.attribute("DayOfWeek").as_int();
		bonus_event_ptr_->wStartHour = Event.attribute("StartHour").as_int();
		bonus_event_ptr_->wStartMinute = Event.attribute("StartMinute").as_int();	// S22 dump 1404C0309
		bonus_event_ptr_->wEndHour = Event.attribute("EndHour").as_int();
		bonus_event_ptr_->wEndMinute = Event.attribute("EndMinute").as_int();	// S22 dump 1404C0351
		bonus_event_ptr_->AddExp = Event.attribute("ExpMultiplier").as_float();
		bonus_event_ptr_->AddMLExp = Event.attribute("MasterExpMultiplier").as_float();
		bonus_event_ptr_->AddMJExp = Event.attribute("MajesticExpMultiplier").as_float();	// S22 dump 1404C03C0
		bonus_event_ptr_->AddDrop = Event.attribute("ItemDropBonus").as_int();
		bonus_event_ptr_->AddExcDrop = Event.attribute("ExcDropBonus").as_int();

		this->m_vtEventData.push_back(bonus_event_ptr_);
	}

	if (this->hThread == NULL)
	{
		this->hThread = CreateThread(NULL, NULL, (LPTHREAD_START_ROUTINE)CBonusEvent::Run, this, NULL, NULL);
	}

	LeaveCriticalSection(&this->m_criti);
}

// Local integration (GS shutdown): ends the bonus thread and waits for it, so it does not walk gObj while GameMainFree
// frees it. The thread checks the flag every second
void CBonusEvent::StopThread()
{
	if (this->hThread == NULL)
	{
		return;
	}

	this->m_bThreadStop = true;

	if (WaitForSingleObject(this->hThread, 5000) == WAIT_TIMEOUT)
	{
		TerminateThread(this->hThread, 0);
	}

	CloseHandle(this->hThread);
	this->hThread = NULL;
}

void CBonusEvent::Run(void *lpParam)
{
	CBonusEvent *lpThis = (CBonusEvent *)lpParam;

	while (lpThis->m_bThreadStop == false)
	{
		if (lpThis->m_bEventEnable == false)
		{
			Sleep(1000);
			continue;
		}

		SYSTEMTIME time;
		GetLocalTime(&time);

		std::shared_ptr<BONUS_EVENT_DATA> active_event_ptr = NULL;

		for (std::vector<std::shared_ptr<BONUS_EVENT_DATA>>::iterator It = lpThis->m_vtEventData.begin(); It != lpThis->m_vtEventData.end(); It++)
		{
			std::shared_ptr<BONUS_EVENT_DATA> event_ptr = *It;

			// S22 (dump thread 1404C04F0): DayOfWeek 1 = Sunday (tm_wday + 1), window in minutes with the end minute included
			if (time.wDayOfWeek + 1 != event_ptr->wDayOfWeek && event_ptr->wDayOfWeek != (WORD)-1)
			{
				continue;
			}

			int iNowMin = time.wHour * 60 + time.wMinute;

			if (iNowMin >= event_ptr->wStartHour * 60 + event_ptr->wStartMinute && iNowMin <= event_ptr->wEndHour * 60 + event_ptr->wEndMinute)
			{
				active_event_ptr = event_ptr;
				break;
			}
		}

		if (active_event_ptr != NULL)
		{
			EnterCriticalSection(&lpThis->m_criti);
			BOOL bChange = lpThis->m_curEvent_ptr != active_event_ptr ? TRUE : FALSE;
			LeaveCriticalSection(&lpThis->m_criti);

			if (bChange == TRUE)
			{
				if (lpThis->m_bEventNotice == true)
				{
					// S22 (dump 1404C06E6): Lang 600 "... until %s of server time" with the end time formatted by the
					// strftime format of Lang 859 ("%H:%M"); 9.5 passed two ints to a %s text (crash with S22 Lang).
					// Both texts are taken in each of the 6 languages (14064CE80 x6 + 14064CF80) and every user gets the
					// one of its m_iLangID (obj+0x28)
					tm tmEnd = { 0 };
					tmEnd.tm_year = time.wYear - 1900;
					tmEnd.tm_mon = time.wMonth - 1;
					tmEnd.tm_mday = time.wDay;
					tmEnd.tm_hour = active_event_ptr->wEndHour;
					tmEnd.tm_min = active_event_ptr->wEndMinute;
					tmEnd.tm_isdst = -1;
					mktime(&tmEnd);

					NOTICE_LANG Notice;

					memset(&Notice, 0, sizeof(Notice));

					for (int i = 0; i < MAX_NOTICE_LANG; i++)
					{
						char szEndTime[128] = { 0 };
						char * szFormat = Lang.GetText(i, 859);

						if (szFormat == NULL || strftime(szEndTime, sizeof(szEndTime), szFormat, &tmEnd) == 0)
						{
							szEndTime[0] = 0;
						}

						TNotice::MakeNoticeLang(&Notice, 0, i, Lang.GetText(i, 600), szEndTime);
					}

					TNotice::SendNoticeLangToAllUser(&Notice);

					g_Log.Add("[Bonus Event] Event Started: AddExp: %f, AddMLExp: %f, AddMJExp: %f, AddDrop: %f",
						active_event_ptr->AddExp, active_event_ptr->AddMLExp, active_event_ptr->AddMJExp, (float)active_event_ptr->AddDrop);
				}

				EnterCriticalSection(&lpThis->m_criti);
				lpThis->m_curEvent_ptr = active_event_ptr;
				LeaveCriticalSection(&lpThis->m_criti);

				// dump 1404C0911: (inside the DisplayNotice branch) the C2 FA:1A exp breakdown (1400A4410) to every user slot.
				// Dump bug: it is sent BEFORE m_curEvent is replaced (1404C0942), so the users got the previous rate (the
				// breakdown reads GetAddExp/ML/MJ); sent after here
				if (lpThis->m_bEventNotice == true)
				{
					for (int n = g_ConfigRead.server.GetObjectStartUserIndex(); n < g_ConfigRead.server.GetObjectMax(); n++)
					{
						if (gObj[n].Type == OBJ_USER)	// 1400A4460: the only check of the dump
						{
							GCSendExpBonusInfo(n);
						}
					}
				}
			}
		}

		else
		{
			EnterCriticalSection(&lpThis->m_criti);
			BOOL bChange = lpThis->m_curEvent_ptr != NULL ? TRUE : FALSE;
			LeaveCriticalSection(&lpThis->m_criti);

			if (bChange == TRUE)
			{
				EnterCriticalSection(&lpThis->m_criti);
				lpThis->m_curEvent_ptr = NULL;
				LeaveCriticalSection(&lpThis->m_criti);

				g_Log.Add("[Bonus Event] Event is over");	// dump 1404C09CB

				// dump 1404C09E0: C2 FA:1A exp breakdown (1400A4410) to every user slot, without the notice check
				for (int n = g_ConfigRead.server.GetObjectStartUserIndex(); n < g_ConfigRead.server.GetObjectMax(); n++)
				{
					if (gObj[n].Type == OBJ_USER)
					{
						GCSendExpBonusInfo(n);
					}
				}
			}
		}

		Sleep(1000);
	}
}

float CBonusEvent::GetAddExp()
{
	EnterCriticalSection(&this->m_criti);

	if (this->m_curEvent_ptr == NULL)
	{
		LeaveCriticalSection(&this->m_criti);
		return 0.0;
	}

	float fAddExp = this->m_curEvent_ptr->AddExp;

	LeaveCriticalSection(&this->m_criti);
	return fAddExp;
}

float CBonusEvent::GetAddMLExp()
{
	EnterCriticalSection(&this->m_criti);

	if (this->m_curEvent_ptr == NULL)
	{
		LeaveCriticalSection(&this->m_criti);
		return 0.0;
	}

	float fAddMLExp = this->m_curEvent_ptr->AddMLExp;

	LeaveCriticalSection(&this->m_criti);
	return fAddMLExp;
}

// S22 dump 1404C0B00: MajesticExpMultiplier of the running event (majestic branch of CExpManager::GetUserExpRate, dump
// 14066F6E4, and of the FA:1A exp breakdown 1400A4410)
float CBonusEvent::GetAddMJExp()
{
	EnterCriticalSection(&this->m_criti);

	if (this->m_curEvent_ptr == NULL)
	{
		LeaveCriticalSection(&this->m_criti);
		return 0.0;
	}

	float fAddMJExp = this->m_curEvent_ptr->AddMJExp;

	LeaveCriticalSection(&this->m_criti);
	return fAddMJExp;
}

WORD CBonusEvent::GetAddDrop()
{
	EnterCriticalSection(&this->m_criti);

	if (this->m_curEvent_ptr == NULL)
	{
		LeaveCriticalSection(&this->m_criti);
		return 0;
	}

	WORD wAddDrop = this->m_curEvent_ptr->AddDrop;

	LeaveCriticalSection(&this->m_criti);
	return wAddDrop;
}

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

