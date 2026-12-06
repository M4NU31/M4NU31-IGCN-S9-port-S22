//////////////////////////////////////////////////////////////////////
// AuthData.cpp
// S22: CAuthData of the dump (see AuthData.h)
#include "stdafx.h"
#include "AuthData.h"

CAuthData g_AuthData;

CAuthData::CAuthData()
{
	// TODO(S22): virtualized in the dump (14000E960), IGC license data
	memset(this->m_Data, 0, sizeof(this->m_Data));
}

CAuthData::~CAuthData()
{
}

void CAuthData::SetServerAuthInfo(LPBYTE lpData)
{
	// TODO(S22): virtualized in the dump (14000EA10), IGC license check of the GameServer
}
