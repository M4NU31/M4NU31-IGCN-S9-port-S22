//////////////////////////////////////////////////////////////////////
// ItemSerial.cpp
// S22: CItemSerial / CGremoryCaseSerial of the dump (see ItemSerial.h)
#include "stdafx.h"
#include "ItemSerial.h"
#include "TLog.h"

CItemSerial g_ItemSerial;
CGremoryCaseSerial g_GremoryCaseSerial;

//////////////////////////////////////////////////////////////////////
// CItemSerial

CItemSerial::CItemSerial(void)
{
	this->m_dwItemSerial = 0;
	this->m_dwLastSerial = 0;
	InitializeCriticalSection(&this->m_ItemSerialCriti);
}

CItemSerial::~CItemSerial(void)
{
	DeleteCriticalSection(&this->m_ItemSerialCriti);
}

// 1400541B0: only with UseDataServer
bool CItemSerial::Init()
{
	if ( g_Config.UseDataServer == false )
	{
		return true;
	}

	if ( this->m_Query.Connect((LPTSTR)g_Config.CharacterDB.c_str(), (LPTSTR)g_Config.User.c_str(), (LPTSTR)g_Config.Pass.c_str(), (LPTSTR)g_Config.SQLServerName.c_str()) == FALSE )
	{
		g_Log.AddC(LOG_MAIN, RGB(0xFF, 0x00, 0x00), "[ERROR] - DATA SERVER CANNOT CONNECT TO MSSQL");
		return false;
	}

	this->m_dwItemSerial = 0;
	this->m_dwLastSerial = 0;
	return true;
}

// 140054270: block of 3000 serials; if WZ_GetItemSerial2 fails, one serial from WZ_GetItemSerial
BOOL CItemSerial::MakeSerial()
{
	if ( this->GetSerialFromDB(this->m_dwItemSerial, ITEM_SERIAL_RESERVE_COUNT) == FALSE )
	{
		if ( this->GetSingleSerialFromDB(this->m_dwItemSerial) == FALSE )
		{
			return FALSE;
		}

		this->m_dwLastSerial++;
		return TRUE;
	}

	this->m_dwLastSerial = this->m_dwItemSerial + ITEM_SERIAL_RESERVE_COUNT;
	return TRUE;
}

UINT64 CItemSerial::GenerateSerial()
{
	EnterCriticalSection(&this->m_ItemSerialCriti);

	if ( this->m_dwItemSerial >= this->m_dwLastSerial )
	{
		this->MakeSerial();
	}

	UINT64 retserial = this->m_dwItemSerial;
	this->m_dwItemSerial++;

	LeaveCriticalSection(&this->m_ItemSerialCriti);

	return retserial;
}

BOOL CItemSerial::GetSerialFromDB(UINT64 & serial, int MakeSerialCount)
{
	if ( this->m_Query.ExecQuery("EXEC WZ_GetItemSerial2 '%d'", MakeSerialCount) == FALSE )
	{
		return FALSE;
	}

	short sResult = this->m_Query.Fetch();

	if ( sResult == SQL_NO_DATA || sResult == SQL_ERROR )
	{
		this->m_Query.Close();
		return FALSE;
	}

	serial = this->m_Query.GetAsInteger64(0);
	this->m_Query.Close();

	return TRUE;
}

BOOL CItemSerial::GetSingleSerialFromDB(UINT64 & serial)
{
	if ( this->m_Query.ExecQuery("EXEC WZ_GetItemSerial") == FALSE )
	{
		return FALSE;
	}

	short sResult = this->m_Query.Fetch();

	if ( sResult == SQL_NO_DATA || sResult == SQL_ERROR )
	{
		this->m_Query.Close();
		return FALSE;
	}

	serial = this->m_Query.GetAsInteger64(1);
	this->m_Query.Close();

	return TRUE;
}

UINT64 CItemSerial::GetSerialCount()
{
	return this->m_dwItemSerial;
}

//////////////////////////////////////////////////////////////////////
// CGremoryCaseSerial

CGremoryCaseSerial::CGremoryCaseSerial(void)
{
	this->m_dwSerial = 0;
	this->m_dwLastSerial = 0;
	InitializeCriticalSection(&this->m_SerialCriti);
}

CGremoryCaseSerial::~CGremoryCaseSerial(void)
{
	DeleteCriticalSection(&this->m_SerialCriti);
}

// 1400544E0: only with UseDataServer
bool CGremoryCaseSerial::Init()
{
	if ( g_Config.UseDataServer == false )
	{
		return true;
	}

	if ( this->m_Query.Connect((LPTSTR)g_Config.CharacterDB.c_str(), (LPTSTR)g_Config.User.c_str(), (LPTSTR)g_Config.Pass.c_str(), (LPTSTR)g_Config.SQLServerName.c_str()) == FALSE )
	{
		g_Log.AddC(LOG_MAIN, RGB(0xFF, 0x00, 0x00), "[ERROR] - DATA SERVER CANNOT CONNECT TO MSSQL");
		return false;
	}

	this->m_dwSerial = 0;
	this->m_dwLastSerial = 0;
	return true;
}

BOOL CGremoryCaseSerial::MakeSerial()
{
	if ( this->GetSerialFromDB(this->m_dwSerial, ITEM_SERIAL_RESERVE_COUNT) == FALSE )
	{
		return FALSE;
	}

	this->m_dwLastSerial = this->m_dwSerial + ITEM_SERIAL_RESERVE_COUNT;
	return TRUE;
}

DWORD CGremoryCaseSerial::GenerateSerial()
{
	EnterCriticalSection(&this->m_SerialCriti);

	if ( this->m_dwSerial >= this->m_dwLastSerial )
	{
		this->MakeSerial();
	}

	DWORD retserial = this->m_dwSerial;
	this->m_dwSerial++;

	LeaveCriticalSection(&this->m_SerialCriti);

	return retserial;
}

BOOL CGremoryCaseSerial::GetSerialFromDB(DWORD & serial, int MakeSerialCount)
{
	if ( this->m_Query.ExecQuery("EXEC IGC_GetGremoryCaseSerial %d", MakeSerialCount) == FALSE )
	{
		return FALSE;
	}

	short sResult = this->m_Query.Fetch();

	if ( sResult == SQL_NO_DATA || sResult == SQL_ERROR )
	{
		this->m_Query.Close();
		return FALSE;
	}

	serial = (DWORD)this->m_Query.GetAsInteger64(0);
	this->m_Query.Close();

	return TRUE;
}
