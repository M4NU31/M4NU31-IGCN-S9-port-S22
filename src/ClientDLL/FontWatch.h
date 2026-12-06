//////////////////////////////////////////////////////////////////////
// FontWatch.h
// S22 GDI glyph watch, dump IGC.dll 22.1.1.0 T4: object 10FE1BE0 (no RTTI; name from its "[FontWatch]" log lines),
// constructor 10D8A500 from the CRT initializer.
//
// The Scaleform UI of the main falls back to GDI GetGlyphOutline when the font of Data\Interface\GFx\fontconfig.txt is
// not in fonts/fonts_all.swf. Init (10D8A570, setup, only with [InstallFont] FontLibCheck) hooks GetGlyphOutline and
// starts a thread that counts the calls every second; at 300 calls or more it takes the face name of the next call's
// font (GetCurrentObject + GetObjectW) and warns once with a MessageBoxW (CLanguage section 0, texts 9 / 10).
// The native Detours A/W scope is implemented with a pinned, statically linked MinHook x86 backend.
// Both original trampolines exist before enabling either API. No main IAT address is guessed or patched.
// Setup owns the single non-reentrant Init call outside loaderlock. Startup failure latches ABORT,
// disables only hooks created by this attempt and retains trampolines/records for in-flight threads.
// Hook-disable failures are logged; thread suspend/context/protection behavior remains unverified.
// The DLL/global owners and hook engine live for the process. No hot unload or UI-shutdown contract.
#ifndef FONTWATCH_H
#define FONTWATCH_H

#define FONTWATCH_INTERVAL			1000	// dump 10D8A850: ms between two counts
#define FONTWATCH_MIN_CALLS			300		// dump 10D8A85C: calls a second that start the warning
// SDK-local publication states in the existing LONG; not native structure fields.
#define FONTWATCH_CAPTURE_IDLE		0
#define FONTWATCH_CAPTURE_REQUESTED	1
#define FONTWATCH_CAPTURE_WRITING		2
#define FONTWATCH_CAPTURE_READY		3
#define FONTWATCH_CAPTURE_STARTING	4
#define FONTWATCH_CAPTURE_ABORT		5

#define FONTWATCH_NAME_SIZE			32		// dump 10D8A667: lfFaceName
#define FONTWATCH_MESSAGE_SIZE		0x300	// dump 10D8A70D
#define FONTWATCH_LOG_TEXT			"[FontWatch] %u glyph calls a second - %s"	// dump 10E8C80C (DLL console)

typedef DWORD (WINAPI* GETGLYPHOUTLINEW)(HDC hDC, UINT uChar, UINT uFormat, LPGLYPHMETRICS lpgm, DWORD cbBuffer, LPVOID lpvBuffer, const MAT2* lpmat2);
typedef DWORD (WINAPI* GETGLYPHOUTLINEA)(HDC hDC, UINT uChar, UINT uFormat, LPGLYPHMETRICS lpgm, DWORD cbBuffer, LPVOID lpvBuffer, const MAT2* lpmat2);

class CFontWatch
{
public:
	CFontWatch();	// dump 10D8A500

	void Init();	// dump 10D8A570

private:
	bool InstallGlyphHooks();	// SDK-local A/W interception backend; process lifetime.
	static DWORD WINAPI GetGlyphOutlineAHook(HDC hDC, UINT uChar, UINT uFormat, LPGLYPHMETRICS lpgm, DWORD cbBuffer, LPVOID lpvBuffer, const MAT2* lpmat2);	// dump 10D8A530
	static DWORD WINAPI GetGlyphOutlineWHook(HDC hDC, UINT uChar, UINT uFormat, LPGLYPHMETRICS lpgm, DWORD cbBuffer, LPVOID lpvBuffer, const MAT2* lpmat2);	// dump 10D8A550
	static DWORD WINAPI WatchThread(LPVOID lpParam);	// dump 10D8A890
	void OnGlyph(HDC hDC);			// dump 10D8A600
	void Watch();					// dump 10D8A840
	void Report(DWORD dwCalls);		// dump 10D8A690

	bool m_bStarted;					// +0x00 hooks installed
	volatile LONG m_lCalls;				// +0x04 calls since the last count
	volatile LONG m_lCapture;			// +0x08 capture/startup publication state (SDK-local values above)
	wchar_t m_szFace[FONTWATCH_NAME_SIZE];	// +0x0C face name of the font that GDI renders
	GETGLYPHOUTLINEW m_lpGetGlyphOutlineW;	// +0x4C (10FE1C2C) original GetGlyphOutlineW
	GETGLYPHOUTLINEA m_lpGetGlyphOutlineA;	// +0x50 (10FE1C30) original GetGlyphOutlineA
};

extern CFontWatch gFontWatch;	// dump 10FE1BE0
#endif
