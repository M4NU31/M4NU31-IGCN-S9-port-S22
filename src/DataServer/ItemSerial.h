//////////////////////////////////////////////////////////////////////
// ItemSerial.h
// S22: CItemSerial (object g_ItemSerial 14031A650, 0x7440 bytes, 140054100..140054427) and
// CGremoryCaseSerial (object g_GremoryCaseSerial 140321A90, 0x7438 bytes, 140054430..1400546A9).
// Both reserve 3000 serials per database call.
#ifndef ITEMSERIAL_H
#define ITEMSERIAL_H

#pragma once

#define ITEM_SERIAL_RESERVE_COUNT	3000

class CItemSerial
{
public:
	CItemSerial(void);				// 140054100
	virtual ~CItemSerial(void);		// 140054180

	bool Init();					// 1400541B0
	UINT64 GenerateSerial();		// 1400542D0
	UINT64 GetSerialCount();		// 140054420 (status bar "Item Count")

private:
	BOOL MakeSerial();				// 140054270
	BOOL GetSerialFromDB(UINT64 & serial, int MakeSerialCount);	// 140054320 "EXEC WZ_GetItemSerial2 '%d'"
	BOOL GetSingleSerialFromDB(UINT64 & serial);	// 1400543A0 "EXEC WZ_GetItemSerial"

	CRITICAL_SECTION m_ItemSerialCriti;	// +0x08
	UINT64 m_dwItemSerial;			// +0x30
	UINT64 m_dwLastSerial;			// +0x38
	CQuery m_Query;					// +0x40
};

class CGremoryCaseSerial
{
public:
	CGremoryCaseSerial(void);		// 140054430
	virtual ~CGremoryCaseSerial(void);	// 1400544B0

	bool Init();					// 1400544E0
	DWORD GenerateSerial();			// 1400545E0

private:
	BOOL MakeSerial();				// 1400545A0
	BOOL GetSerialFromDB(DWORD & serial, int MakeSerialCount);	// 140054630 "EXEC IGC_GetGremoryCaseSerial %d"

	CRITICAL_SECTION m_SerialCriti;	// +0x08
	DWORD m_dwSerial;				// +0x30
	DWORD m_dwLastSerial;			// +0x34
	CQuery m_Query;					// +0x38
};

extern CItemSerial g_ItemSerial;
extern CGremoryCaseSerial g_GremoryCaseSerial;

#endif
