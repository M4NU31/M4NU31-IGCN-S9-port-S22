#include "stdafx.h"
#include "Engine.h"
#include "FrameLimiter.h"
#include "Config.h"
#include "HookManager.h"

CFrameLimiter gFrameLimiter;

static DWORD g_dwFrameLimiterContinue = 0x0163071E;	// S22 IGC_dump.dll10EDFCEC.

// Local ownership for S22 IGC_dump.dll sub_10D86430/10D86460 globals10FE0E80..94.
CFrameLimiter::CFrameLimiter()
{
	this->m_bInitialized = false;
	this->m_bReady = false;
	memset(this->m_OriginalEntry, 0, sizeof(this->m_OriginalEntry));
	this->m_Frequency.QuadPart = 0;
	this->m_hTimer = NULL;
	this->m_llNextFrame = 0;
}

// Local handle cleanup for the timer created by S22 sub_10D86430.
CFrameLimiter::~CFrameLimiter()
{
	if (this->m_hTimer != NULL)
	{
		CloseHandle(this->m_hTimer);
	}
}

// S22 IGC_dump.dll sub_10D82430 -> sub_10D86430 and sub_10D82070.
// Defect correction: do not install a divider with a failed/zero QPC frequency.
void CFrameLimiter::Initialize()
{
	if (this->m_bInitialized != false)
	{
		return;
	}

	this->m_bInitialized = true;
	memcpy(this->m_OriginalEntry, reinterpret_cast<void*>(0x016306CF), sizeof(this->m_OriginalEntry));

	if (QueryPerformanceFrequency(&this->m_Frequency) == FALSE || this->m_Frequency.QuadPart <= 0)
	{
		return;
	}

	this->m_hTimer = CreateWaitableTimerExW(NULL, NULL, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS);

	if (this->m_hTimer == NULL)
	{
		return;
	}

	this->m_bReady = true;
}

// S22 IGC_dump.dll sub_10D82070: ready/cached Optimize/frame option,
// then either JMP86420 or the five bytes saved by82430 at Engine+13.
void CFrameLimiter::Select()
{
	if (this->m_bReady == false)
	{
		return;
	}

	if (gEngine.IsOptimizeEnabled() != false && g_Config.GetEngineFrame() != false)
	{
		SetOp(0x016306CF, ASM_JMP, reinterpret_cast<DWORD>(&CFrameLimiter::FrameHook));
	}
	else
	{
		SetMemory(0x016306CF, this->m_OriginalEntry, sizeof(this->m_OriginalEntry));
	}
}

// S22 IGC_dump.dll sub_10D86420, preserving the main's EBP as the argument.
void __declspec(naked) CFrameLimiter::FrameHook()
{
	__asm
	{
		PUSH EBP;
		CALL CFrameLimiter::UpdateFrame;
		JMP DWORD PTR DS:[g_dwFrameLimiterContinue];
	}
}

// S22 IGC_dump.dll sub_10D863D0, main sub_16306C5 frame-local contract.
void __stdcall CFrameLimiter::UpdateFrame(BYTE* lpFrame)
{
	DWORD* lpCurrentTick = reinterpret_cast<DWORD*>(0x0C139384);
	DWORD dwPreviousTick = *reinterpret_cast<DWORD*>(lpFrame - 0x928);
	int iElapsed = static_cast<int>(*lpCurrentTick - dwPreviousTick);
	int iPeriod = *reinterpret_cast<BYTE*>(0x016306EA);

	if (iElapsed < iPeriod)
	{
		*lpCurrentTick = *lpCurrentTick - iElapsed + iPeriod;
		iElapsed = iPeriod;
	}

	*reinterpret_cast<int*>(lpFrame - 0x89C) = iElapsed;
	gFrameLimiter.Wait(iPeriod);
}

// S22 IGC_dump.dll sub_10D86460. Relative due time is negative when the
// previous deadline lies in the future; delayed frames start a fresh period.
void CFrameLimiter::Wait(int iPeriod)
{
	LARGE_INTEGER CurrentTime{};
	QueryPerformanceCounter(&CurrentTime);
	LONGLONG llPeriod = this->m_Frequency.QuadPart * static_cast<DWORD>(iPeriod) / 1000;

	if (this->m_llNextFrame != 0 && CurrentTime.QuadPart - this->m_llNextFrame <= llPeriod)
	{
		if (CurrentTime.QuadPart < this->m_llNextFrame)
		{
			LARGE_INTEGER DueTime{};
			DueTime.QuadPart = (CurrentTime.QuadPart - this->m_llNextFrame) * 10000000 / this->m_Frequency.QuadPart;

			if (SetWaitableTimer(this->m_hTimer, &DueTime, 0, NULL, NULL, FALSE) != FALSE)
			{
				WaitForSingleObject(this->m_hTimer, static_cast<DWORD>(iPeriod) * 2u);
			}
		}

		this->m_llNextFrame += llPeriod;
	}
	else
	{
		this->m_llNextFrame = CurrentTime.QuadPart + llPeriod;
	}
}
