//////////////////////////////////////////////////////////////////////
// AllowedIPList.h
// S22: CAllowedIPList of the dump (object g_AllowedIPList 1400BBF80, RTTI .?AVCAllowedIPList@@, 0x20 bytes).
// IPs allowed to connect to the three listen ports, from .\AllowedIPList.xml (9.5: LoadAllowableIpList of
// ServerEngine.cpp with ./IGC_AllowedIPList.xml and a fixed table of 25 IPs).
#ifndef ALLOWEDIPLIST_H
#define ALLOWEDIPLIST_H

#pragma once

#include <vector>

struct ALLOWED_IP_DATA
{
	char IP[16];
};

class CAllowedIPList
{
public:
	CAllowedIPList();						// 140004AC0
	virtual ~CAllowedIPList();				// 140004B00

	void Clear();							// 140004B60
	void Load();							// 140004B80
	bool IsAllowed(const char * szIP);		// 140004D50

private:
	std::vector<ALLOWED_IP_DATA> m_vtIPList;	// +0x08
};

extern CAllowedIPList g_AllowedIPList;

#endif
