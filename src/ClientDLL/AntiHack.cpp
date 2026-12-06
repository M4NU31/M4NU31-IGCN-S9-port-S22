//////////////////////////////////////////////////////////////////////
// AntiHack.cpp
#include "stdafx.h"
#include "AntiHack.h"
#include "protocol.h"
#include "ProtocolParse.h"
#include "GameProtocol.h"
#include "EncDec.h"
#include "HookManager.h"
#include <Psapi.h>

CAntiHack gAntiHack;

// dump .data 10EDFBE8: 10 rows { multiplier, addend, dividend, divisor } of the attack key
static const int g_iAttackKeyTable[10][4] =
{
	{ 0x141, 0x023CB0E7, 0x221E, 0x20 },
	{ 0x369, 0x03D6463C, 0x0DDA, 0x57 },
	{ 0x219, 0x017A662D, 0x16A6, 0x20 },
	{ 0x28E, 0x01EFE44D, 0x0DF5, 0x49 },
	{ 0x222, 0x05DE7698, 0x193B, 0x0C },
	{ 0x3DB, 0x0178341C, 0x15F0, 0x36 },
	{ 0x165, 0x020FF3C4, 0x223C, 0x62 },
	{ 0x299, 0x04AFF8B4, 0x1993, 0x36 },
	{ 0x32D, 0x05130385, 0x20E5, 0x62 },
	{ 0x1C6, 0x037030F8, 0x1ADB, 0x2D },
};

// dump 10E837C1
static const char* g_lpszAntiHackApi[ANTIHACK_API_COUNT][2] =
{
	{ "kernel32.dll", "GetTickCount" },
	{ "kernel32.dll", "QueryPerformanceCounter" },
	{ "kernel32.dll", "QueryPerformanceFrequency" },
	{ "ws2_32.dll", "send" },
	{ "ws2_32.dll", "recv" },
};

// dump 10D15D10
CAntiHack::CAntiHack()
{
	this->m_dwCheckTime = 0;
	this->m_dwAttackKey = 0;
	memset(this->m_dwCheckValue, 0, sizeof(this->m_dwCheckValue));
}

CAntiHack::~CAntiHack()
{
}

// dump 10D16330
void CAntiHack::SendReport(DWORD dwCode)
{
	PMSG_ANTIHACK_REPORT pMsg;

	pMsg.h.set((LPBYTE)&pMsg, 0xFA, 0x0A, sizeof(pMsg));

	pMsg.dwCode = dwCode;

	gProtocolParse.DataSend((BYTE*)&pMsg, sizeof(pMsg), 1, 0);
}

// dump 10D16360
void CAntiHack::SendCheckValues()
{
	PMSG_ANTIHACK_VALUES pMsg;

	pMsg.h.set((LPBYTE)&pMsg, 0xFA, 0x0D, sizeof(pMsg));

	memcpy(pMsg.dwValue, this->m_dwCheckValue, sizeof(pMsg.dwValue));

	gProtocolParse.DataSend((BYTE*)&pMsg, sizeof(pMsg), 1, 0);
}

// dump 10D76A00
DWORD CAntiHack::GetNextAttackKey(DWORD dwKey)
{
	const int* lpRow = g_iAttackKeyTable[dwKey % 10];

	return (DWORD)lpRow[0] * dwKey - (DWORD)(lpRow[2] / lpRow[3]) + (DWORD)lpRow[1];
}

// dump 10D165E0
void CAntiHack::Init()
{
	for (int n = 0; n < ANTIHACK_API_COUNT; n++)
	{
		if (this->CheckApi(n) == 1)
		{
			ExitProcess(1000);	// the import of the dump is resolved (10E832C4)
		}
	}

	char szMain[MAX_PATH] = { 0 };

	DWORD dwMainLength = GetModuleFileNameA(NULL, szMain, sizeof(szMain));

	if (dwMainLength == 0 || dwMainLength >= sizeof(szMain))
	{
		szMain[0] = 0;
	}

	this->m_dwCheckValue[0] = CEncDec::ComputeFileCRC(szMain);
	this->m_dwCheckValue[1] = CEncDec::ComputeFileCRC("IGC.dll");
	this->m_dwCheckValue[2] = CEncDec::ComputeFileCRC("Data\\Player\\Player.bmd");
	this->m_dwCheckValue[3] = CEncDec::ComputeFileCRC("Data\\Lang.mpr");
	this->m_dwCheckValue[4] = CEncDec::ComputeFileCRC("Data\\Local\\ServerInfo.bmd");
	this->m_dwCheckValue[5] = CEncDec::ComputeFileCRC("LiveGuard.dll");

	this->m_vtProcessBlackList.push_back("cheatengine");

	this->m_dwCheckTime = GetTickCount();
}

// dump 10D16750 (end of the scene hook 10DBBFE0)
void CAntiHack::MainProc()
{
	if ((GetTickCount() - this->m_dwCheckTime) < ANTIHACK_CHECK_TIME)
	{
		return;
	}

	this->m_dwCheckTime = GetTickCount();

	for (int n = 0; n < ANTIHACK_API_COUNT; n++)
	{
		if (this->CheckApi(n) == 1)
		{
			this->SendReport(40000);
			ExitProcess(1000);
		}
	}

	this->CheckCheatEngine();
	this->CheckProcessList();
}

// dump 10D15FB0
int CAntiHack::CheckApi(BYTE btIndex)
{
	HMODULE hModule = GetModuleHandleA(g_lpszAntiHackApi[btIndex][0]);

	if (hModule == NULL)
	{
		return -1;
	}

	BYTE* lpProc = (BYTE*)GetProcAddress(hModule, g_lpszAntiHackApi[btIndex][1]);

	if (lpProc == NULL)
	{
		return -1;
	}

	return (lpProc[0] == ASM_JMP || lpProc[0] == ASM_NOP) ? 1 : 0;
}

// dump 10D163D0: the first bytes of the API (left as they are when the API is not found)
bool CAntiHack::GetApiCode(BYTE btIndex, BYTE* lpCode, int iSize)
{
	HMODULE hModule = GetModuleHandleA(g_lpszAntiHackApi[btIndex][0]);

	if (hModule == NULL)
	{
		return false;
	}

	BYTE* lpProc = (BYTE*)GetProcAddress(hModule, g_lpszAntiHackApi[btIndex][1]);

	if (lpProc == NULL)
	{
		return false;
	}

	for (int n = 0; n < iSize; n++)
	{
		lpCode[n] = lpProc[n];
	}

	return true;
}

// dump 10D15F20 (C1 FA:11): the server asks the first bytes of an API of the table
void CAntiHack::GCApiCodeRecv(BYTE* lpMsg)
{
	if (lpMsg[4] >= ANTIHACK_API_COUNT)
	{
		return;
	}

	PMSG_ANTIHACK_API_CODE pMsg;

	pMsg.h.set((LPBYTE)&pMsg, 0xFA, 0x11, sizeof(pMsg));

	pMsg.btUnknown = 0;	// not written by the dump (stack byte)
	memset(pMsg.btCode, 0, sizeof(pMsg.btCode));

	this->GetApiCode(lpMsg[4], pMsg.btCode, ANTIHACK_API_CODE_SIZE);

	gProtocolParse.DataSend((BYTE*)&pMsg, sizeof(pMsg), 1, 0);
}

// dump 10D15F80
void CAntiHack::CheckCheatEngine()
{
	if (OpenFileMappingA(FILE_MAP_READ | FILE_MAP_WRITE, FALSE, "CEHYPERSCANSETTINGS") != NULL)
	{
		this->SendReport(35000);
		ExitProcess(3000);
	}
}

// dump 10D16430: base names of the processes that can be opened
bool CAntiHack::GetProcessList(std::vector<std::string>* lpList)
{
	DWORD dwProcess[1024];
	DWORD dwSize = 0;

	if (K32EnumProcesses(dwProcess, sizeof(dwProcess), &dwSize) == FALSE)
	{
		return false;
	}

	for (DWORD n = 0; n < dwSize / sizeof(DWORD); n++)
	{
		if (dwProcess[n] == 0)
		{
			continue;
		}

		HANDLE hProcess = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, dwProcess[n]);

		if (hProcess == NULL)
		{
			continue;
		}

		char szName[MAX_PATH];

		memset(szName, 0, sizeof(szName));

		if (K32GetModuleBaseNameA(hProcess, NULL, szName, sizeof(szName)) != 0)
		{
			lpList->push_back(szName);
		}

		CloseHandle(hProcess);
	}

	return true;
}

// dump 10D16000: a process whose name holds a part of the black list (case sensitive) -> FA:0A 35002 and exit
void CAntiHack::CheckProcessList()
{
	if (this->m_vtProcessBlackList.empty() != false)
	{
		return;
	}

	std::vector<std::string> vtProcess;

	if (this->GetProcessList(&vtProcess) == false)
	{
		return;
	}

	for (std::vector<std::string>::iterator it = vtProcess.begin(); it != vtProcess.end(); it++)
	{
		for (std::vector<std::string>::iterator lpName = this->m_vtProcessBlackList.begin(); lpName != this->m_vtProcessBlackList.end(); lpName++)
		{
			if (it->find(*lpName) != std::string::npos)
			{
				this->SendReport(35002);
				ExitProcess(4000);
			}
		}
	}
}

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

