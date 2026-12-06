//////////////////////////////////////////////////////////////////////
// mdump.cpp
#include "stdafx.h"
#include <windows.h>
#include "mdump.h"
#include <DBGHELP.H>
#include <stdio.h>
typedef BOOL(WINAPI *MINIDUMPWRITEDUMP)( // Callback ??? ??
	HANDLE hProcess,
	DWORD dwPid,
	HANDLE hFile,
	MINIDUMP_TYPE DumpType,
	CONST PMINIDUMP_EXCEPTION_INFORMATION ExceptionParam,
	CONST PMINIDUMP_USER_STREAM_INFORMATION UserStreamParam,
	CONST PMINIDUMP_CALLBACK_INFORMATION CallbackParam);

LPTOP_LEVEL_EXCEPTION_FILTER PreviousExceptionFilter = NULL;

LONG WINAPI UnHandledExceptionFilter(struct _EXCEPTION_POINTERS *exceptionInfo)
{
	HMODULE    DllHandle = NULL;

	// Windows 2000 ???? ?? DBGHELP? ???? ??? ??? ??.
	DllHandle = LoadLibrary(_T("DBGHELP.DLL"));

	if (DllHandle)
	{
		MINIDUMPWRITEDUMP Dump = (MINIDUMPWRITEDUMP)GetProcAddress(DllHandle, "MiniDumpWriteDump");

		if (Dump)
		{
			TCHAR        DumpPath[MAX_PATH] = { 0, };
			SYSTEMTIME    SystemTime;

			GetLocalTime(&SystemTime);

			sprintf_s(DumpPath, MAX_PATH, _T("%d-%d-%d_%dh%dm%ds-GS.dmp"),
				SystemTime.wYear,
				SystemTime.wMonth,
				SystemTime.wDay,
				SystemTime.wHour,
				SystemTime.wMinute,
				SystemTime.wSecond);

			HANDLE FileHandle = CreateFile(
				DumpPath,
				GENERIC_WRITE,
				FILE_SHARE_WRITE,
				NULL, CREATE_ALWAYS,
				FILE_ATTRIBUTE_NORMAL,
				NULL);

			if (FileHandle != INVALID_HANDLE_VALUE)
			{
				_MINIDUMP_EXCEPTION_INFORMATION MiniDumpExceptionInfo;

				MiniDumpExceptionInfo.ThreadId = GetCurrentThreadId();
				MiniDumpExceptionInfo.ExceptionPointers = exceptionInfo;
				MiniDumpExceptionInfo.ClientPointers = NULL;

				BOOL Success = Dump(
					GetCurrentProcess(),
					GetCurrentProcessId(),
					FileHandle,
					(_MINIDUMP_TYPE)(MiniDumpWithUnloadedModules +
					MiniDumpWithHandleData +
					MiniDumpWithFullMemory), //webzen...
					&MiniDumpExceptionInfo,
					NULL,
					NULL);

				if (Success)
				{
					CloseHandle(FileHandle);

					return EXCEPTION_EXECUTE_HANDLER;
				}
			}

			CloseHandle(FileHandle);
		}
	}

	return EXCEPTION_CONTINUE_SEARCH;
}

// ---- crash trace (diagnostics): writes Log\CrashTrace.txt for exceptions, abort, terminate, invalid parameter, purecall
#include <signal.h>
#include <intrin.h>
#include <eh.h>
#include <exception>
static void CrashTraceWrite(const char * szWhat, DWORD dwCode, PVOID pAddr)
{
	static volatile LONG s_lCount = 0;
	if (InterlockedIncrement(&s_lCount) > 40) return;	// first-chance noise limit
	FILE * fp = fopen("Log\\CrashTrace.txt", "a");
	if (!fp) return;
	HMODULE hExe = GetModuleHandle(NULL);
	SYSTEMTIME st; GetLocalTime(&st);
	fprintf(fp, "[%02d:%02d:%02d] %s code=%08X addr=%p exe_base=%p rva=%llX thread=%u\n", st.wHour, st.wMinute, st.wSecond,
		szWhat, dwCode, pAddr, hExe, (unsigned long long)((ULONG_PTR)pAddr - (ULONG_PTR)hExe), GetCurrentThreadId());
	PVOID frames[48];
	USHORT n = CaptureStackBackTrace(0, 48, frames, NULL);
	for (USHORT i = 0; i < n; i++)
	{
		HMODULE hMod = NULL;
		char szMod[MAX_PATH] = "?";
		if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCSTR)frames[i], &hMod) && hMod)
		{
			GetModuleFileNameA(hMod, szMod, MAX_PATH);
		}
		const char * pName = strrchr(szMod, '\\');
		fprintf(fp, "   #%02u %p %s+%llX\n", i, frames[i], pName ? pName + 1 : szMod, (unsigned long long)((ULONG_PTR)frames[i] - (ULONG_PTR)hMod));
	}
	fclose(fp);
}

static LONG CALLBACK CrashTraceVeh(PEXCEPTION_POINTERS pEx)
{
	DWORD dwCode = pEx->ExceptionRecord->ExceptionCode;
	if (dwCode == 0xC0000005 || dwCode == 0xC0000374 || dwCode == 0xC00000FD || dwCode == 0xC0000409 || dwCode == 0xC000001D ||
		dwCode == 0xC0000094 || dwCode == 0xC0000096 || dwCode == 0xE06D7363 || dwCode == 0x80000003)
	{
		CrashTraceWrite("EXCEPTION", dwCode, pEx->ExceptionRecord->ExceptionAddress);
	}
	return EXCEPTION_CONTINUE_SEARCH;
}

static void __cdecl CrashTraceAbort(int) { CrashTraceWrite("SIGABRT", 0, _ReturnAddress()); }
static void __cdecl CrashTraceTerminate() { CrashTraceWrite("std::terminate", 0, _ReturnAddress()); abort(); }
static void __cdecl CrashTracePurecall() { CrashTraceWrite("purecall", 0, _ReturnAddress()); abort(); }
static void __cdecl CrashTraceInvalidParam(const wchar_t *, const wchar_t *, const wchar_t *, unsigned int, uintptr_t) { CrashTraceWrite("invalid parameter", 0, _ReturnAddress()); }

BOOL CMiniDump::Begin(VOID)
{
	SetErrorMode(SEM_FAILCRITICALERRORS);
	AddVectoredExceptionHandler(1, CrashTraceVeh);
	signal(SIGABRT, CrashTraceAbort);
	set_terminate(CrashTraceTerminate);
	_set_purecall_handler(CrashTracePurecall);
	_set_invalid_parameter_handler(CrashTraceInvalidParam);
	_set_abort_behavior(0, _WRITE_ABORT_MSG);

	PreviousExceptionFilter = SetUnhandledExceptionFilter(UnHandledExceptionFilter);

	return true;
}

BOOL CMiniDump::End(VOID)
{
	SetUnhandledExceptionFilter(PreviousExceptionFilter);

	return true;
}

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

