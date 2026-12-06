#include "stdafx.h"
#include "IGCDashboard.h"
#include "ServerInfo.h"
#include "CharacterInfo.h"
#include "CharacterSelect.h"
#include "MapAttrExt.h"
#include "RankBar.h"
#include <chrono>

CIGCDashboard gIGCDashboard;

// S22 IGC_dump.dll sub_10D36540: mapping/thread ownership and atomic stop state.
CIGCDashboard::CIGCDashboard()
{
	this->m_bInitialized = false;
	this->m_bStarted = false;
	this->m_hMapping = NULL;
	this->m_lpData = NULL;
	this->m_dwDataSize = 0;
	this->m_dwProcessId = 0;
	this->m_lpThread = NULL;
	this->m_bStop.store(false);
}

// S22 IGC_dump.dll sub_10D365A0: destruction delegates to sub_10D36610.
CIGCDashboard::~CIGCDashboard()
{
	this->Cleanup();
}

// S22 IGC_dump.dll sub_10D366D0: native channel, prefix_PID, 920-byte mapping.
void CIGCDashboard::Init()
{
	if (g_ServerInfo.GetDashboardIsNative() == false || this->m_bInitialized != false)
	{
		return;
	}

	const DWORD dwProcessId = GetCurrentProcessId();
	const DWORD dwDataSize = sizeof(IGC_DASHBOARD_DATA);

	std::string strName = g_ServerInfo.GetDashboardMemoryShareName() + "_" + std::to_string(dwProcessId);
	HANDLE hMapping = CreateFileMappingA(INVALID_HANDLE_VALUE, NULL, PAGE_READWRITE, 0, dwDataSize, strName.c_str());

	if (hMapping == NULL)
	{
		// Protected native failure action is not recovered; keep this channel inactive.
		return;
	}

	IGC_DASHBOARD_DATA* lpData = static_cast<IGC_DASHBOARD_DATA*>(MapViewOfFile(hMapping, FILE_MAP_ALL_ACCESS, 0, 0, dwDataSize));

	if (lpData == NULL)
	{
		// Local ownership correction; the protected native failure action remains unresolved.
		CloseHandle(hMapping);
		return;
	}

	this->m_dwProcessId = dwProcessId;
	this->m_dwDataSize = dwDataSize;
	this->m_hMapping = hMapping;
	this->m_lpData = lpData;
	this->m_bInitialized = true;
}

// S22 IGC_dump.dll sub_10D36940: nonzero-license activation after Init.
// Local defect correction: a repeated plugin-config must keep the owned worker;
// the original overwrites its thread pointer and leaves the previous worker live.
// Publish the started state before creating the thread: its first instruction
// can otherwise observe false and exit before the creating thread sets it.
void CIGCDashboard::Start()
{
	if (this->m_bInitialized == false || this->m_bStarted != false)
	{
		return;
	}

	this->m_bStop.store(false);
	this->m_bStarted = true;

	try
	{
		this->m_lpThread = new std::thread(&CIGCDashboard::Worker, this);
	}
	catch (...)
	{
		this->m_bStarted = false;
		throw;
	}
}

// S22 IGC_dump.dll sub_10D36610: signal/join/delete worker before unmapping.
void CIGCDashboard::Cleanup()
{
	if (this->m_lpThread != NULL)
	{
		this->m_bStop.store(true);
		this->m_lpThread->join();
		delete this->m_lpThread;
		this->m_lpThread = NULL;
	}

	if (this->m_lpData != NULL)
	{
		UnmapViewOfFile(this->m_lpData);
		this->m_lpData = NULL;
	}

	if (this->m_hMapping != NULL)
	{
		CloseHandle(this->m_hMapping);
		this->m_hMapping = NULL;
	}

	this->m_bInitialized = false;
	this->m_bStarted = false;
	this->m_dwDataSize = 0;
	this->m_dwProcessId = 0;
	this->m_bStop.store(false);
}

// S22 IGC_dump.dll sub_10D36A40: lifetime gates, view check and 650-ms polling.
void CIGCDashboard::Worker()
{
	if (this->m_bInitialized == false || this->m_bStarted == false)
	{
		return;
	}

	while (this->m_bStop.load() == false)
	{
		if (this->m_lpData == NULL)
		{
			return;
		}

		this->Publish();
		std::this_thread::sleep_for(std::chrono::milliseconds(DASHBOARD_UPDATE_INTERVAL));
	}
}

// Local integration: publication segment of S22 IGC_dump.dll sub_10D36A40,
// 10D36A8B..10D36BCD. Main E080E9/E08B13 are CServerListManager's owner/code.
void CIGCDashboard::Publish()
{
	IGC_DASHBOARD_DATA* lpData = this->m_lpData;
	lpData->dwProcessId = this->m_dwProcessId;
	lpData->iScene = *reinterpret_cast<int*>(MAIN_SCENE);

	if (lpData->iScene != MAIN_SCENE_MAIN)
	{
		return;
	}

	BYTE* lpAttribute = *reinterpret_cast<BYTE**>(MAIN_CHARACTER_ATTRIBUTE);
	BYTE* lpHero = *reinterpret_cast<BYTE**>(MAIN_HERO_OBJECT);

	lpData->iClass = *reinterpret_cast<WORD*>(lpAttribute + 0x188);
	lpData->iMap = *reinterpret_cast<int*>(MAIN_MAP_NUMBER);
	lpData->dwX = *reinterpret_cast<DWORD*>(lpHero + 0x188);
	lpData->dwY = *reinterpret_cast<DWORD*>(lpHero + 0x18C);
	lpData->iLevel = gCharacterInfo.m_iLevel;
	lpData->dwMaxLevel = gCharacterInfo.m_wMaxLevel;
	lpData->iMasterLevel = gCharacterInfo.m_iMasterLevel;
	lpData->dwMaxMasterLevel = gCharacterInfo.m_wMaxMasterLevel;

	void* lpServerList = reinterpret_cast<tMainCreateStateObject>(MAIN_CREATE_STATE_OBJECT)();
	lpData->iServerCode = reinterpret_cast<int(__thiscall*)(void*)>(0x00E08B13)(lpServerList);

	memcpy(lpData->szName, gCharacterInfo.GetName(), sizeof(lpData->szName));
	lpData->iLife = gCharacterInfo.m_iLife;
	lpData->iMaxLife = gCharacterInfo.m_iMaxLife;
	lpData->iShield = gCharacterInfo.m_iShield;
	lpData->iMaxShield = gCharacterInfo.m_iMaxShield;
	lpData->iMana = gCharacterInfo.m_iMana;
	lpData->iMaxMana = gCharacterInfo.m_iMaxMana;
	lpData->iBP = gCharacterInfo.m_iBP;
	lpData->iMaxBP = gCharacterInfo.m_iMaxBP;
	lpData->ui64Exp = gCharacterInfo.m_ui64Exp;
	lpData->ui64NextExp = gCharacterInfo.m_ui64NextExp;
	lpData->iResets = gCharacterInfo.m_iResets;

	for (int i = 0; i < DASHBOARD_VALUE_COUNT; i++)
	{
		lpData->szValue[i][0] = L'0';
	}

	memset(lpData->btResetData, 0, sizeof(lpData->btResetData));
}
