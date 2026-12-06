//////////////////////////////////////////////////////////////////////
// AntiHack.h
#ifndef ANTIHACK_H
#define ANTIHACK_H

// S22, dump IGC.dll 22.1.1.0 T4: RTTI CAntiHack (vftable 10E83AC8), global object 10EEB3F0.
// Init (10D165E0): exit when GetTickCount / QueryPerformanceCounter / QueryPerformanceFrequency / send / recv start with
// jmp or nop, CRC of main.exe / IGC.dll / Player.bmd / Lang.mpr / ServerInfo.bmd / LiveGuard.dll (sent in FA:0D) and the
// process black list ("cheatengine"). MainProc (10D16750, scene hook, every 20 s): the same API check (FA:0A 40000), the
// Cheat Engine mapping "CEHYPERSCANSETTINGS" (FA:0A 35000) and the process names (FA:0A 35002), each one exits.
#include <vector>

#define ANTIHACK_API_COUNT		5		// dump 10E837C1: { char szModule[32]; char szFunction[97]; } x 5
#define ANTIHACK_CHECK_TIME		20000	// dump 10D1675F
#define ANTIHACK_API_CODE_SIZE	5		// dump 10D15F39: bytes of the API sent in FA:11
class CAntiHack
{
public:
	CAntiHack();			// dump 10D15D10
	virtual ~CAntiHack();

	void Init();								// dump 10D165E0
	void MainProc();							// dump 10D16750
	void GCApiCodeRecv(BYTE* lpMsg);			// dump 10D15F20 (C1 FA:11)
	int CheckApi(BYTE btIndex);				// dump 10D15FB0: 1 hooked, 0 clean, -1 not found
	static bool GetApiCode(BYTE btIndex, BYTE* lpCode, int iSize);	// dump 10D163D0
	void CheckCheatEngine();					// dump 10D15F80
	void CheckProcessList();					// dump 10D16000
	static bool GetProcessList(std::vector<std::string>* lpList);	// dump 10D16430

	void SendReport(DWORD dwCode);				// dump 10D16330: C1 FA:0A
	void SendCheckValues();						// dump 10D16360: C1 FA:0D, after S2C 41:08
	static DWORD GetNextAttackKey(DWORD dwKey);	// dump 10D76A00

	DWORD GetLiveValue1() { return this->m_dwCheckValue[0]; }	// dump 10D7CB10 (+0x0C)
	DWORD GetLiveValue2() { return this->m_dwCheckValue[1]; }	// dump 10D42110 (+0x10)

	DWORD m_dwCheckTime;		// +0x04 GetTickCount of the last MainProc check
	DWORD m_dwAttackKey;		// +0x08 seeded by S2C 41:08 (+112), advanced by every C1 10 attack
	DWORD m_dwCheckValue[6];	// +0x0C..+0x20 CRC of main.exe, IGC.dll, Player.bmd, Lang.mpr, ServerInfo.bmd, LiveGuard.dll
								// (sent in FA:0D, [0] / [1] also in B0 +7 / +3)
	std::vector<std::string> m_vtProcessBlackList;	// +0x24 parts of process names
};

extern CAntiHack gAntiHack;	// dump 10EEB3F0

#endif

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

