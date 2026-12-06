#ifndef FRAMELIMITER_H
#define FRAMELIMITER_H

// Local owner for the timing helpers10D863D0..10D8657E. No RTTI manager name
// is recoverable. All times are QPC ticks, except the main's frame period
// BYTE (milliseconds) and the Win32 timer's relative100ns due time.
// The main owns the EBP frame locals: -928 previous DWORD tick, -89C elapsed
// int milliseconds. No alternative main/OBJECT/math layout is allocated.
class CFrameLimiter
{
public:
	CFrameLimiter();
	~CFrameLimiter();
	void Initialize();
	void Select();
	void Wait(int iPeriod);

private:
	static void __stdcall UpdateFrame(BYTE* lpFrame);
	static void FrameHook();

	bool m_bInitialized;
	bool m_bReady;
	BYTE m_OriginalEntry[5];	// Native Engine+13, main16306CF backup.
	LARGE_INTEGER m_Frequency;
	HANDLE m_hTimer;
	LONGLONG m_llNextFrame;
};

extern CFrameLimiter gFrameLimiter;

#endif
