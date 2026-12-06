//////////////////////////////////////////////////////////////////////
// TraceIO.h
// Ours (2026-12-05), not part of the IGC.dll dump: optional trace of what the main reads at start-up, to find where the
// launcher's settings (resolution, window mode) are taken from. Enabled by config.ini [Debug] TraceIO = 1, written to
// .\TraceIO.log. Hooks only functions with the hot-patch prologue (mov edi, edi / push ebp / mov ebp, esp), so the 5
// replaced bytes are whole instructions; others are skipped and logged.
#ifndef TRACEIO_H
#define TRACEIO_H

#define TRACEIO_FILE		".\\TraceIO-%u.log"

namespace TraceIO
{
	void Init();	// installs the hooks, call once as early as possible (Init export, before the main's WinMain)
	void Log(const char* lpszFormat, ...);
	void* HotPatch(const char* lpszModule, const char* lpszName, void* lpDetour);	// for other modules; returns the trampoline or NULL
}

#endif
