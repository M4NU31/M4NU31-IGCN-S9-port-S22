//////////////////////////////////////////////////////////////////////
// AuthData.h
// S22: CAuthData of the dump (object g_AuthData 1400BC8F0, RTTI .?AVCAuthData@@, 0xA0 bytes, 14000E960..14000EA62).
// Part of the IGC license system: the constructor (14000E960) and the methods 14000EA10 / 14000EA50 are
// virtualized. 14000EA10 receives the block at +0x50 of the GameServer login packet (DataServer head 0x00).
// Not ported (IGC licensing): the class is kept so that the RTTI of the exe matches the dump.
#ifndef AUTHDATA_H
#define AUTHDATA_H

#pragma once

class CAuthData
{
public:
	CAuthData();					// 14000E960 (virtualized)
	virtual ~CAuthData();			// 14000E9F0

	void SetServerAuthInfo(LPBYTE lpData);	// 14000EA10 (virtualized)

private:
	BYTE m_Data[0x98];				// +0x08
};

extern CAuthData g_AuthData;

#endif
