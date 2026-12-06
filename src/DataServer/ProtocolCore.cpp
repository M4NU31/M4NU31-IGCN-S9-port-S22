//////////////////////////////////////////////////////////////////////
// ProtocolCore.cpp
// Entry points of the queue threads of giocp.cpp into the protocol objects (in the dump the threads call
// m_DSProtocol / m_EXDSProtocol directly; kept apart so that giocp.cpp does not depend on the protocol headers).
#include "stdafx.h"
#include "giocp.h"
#include "DSprotocol.h"
#include "EDSprotocol.h"

void DSProtocolCore(int aIndex, BYTE HeadCode, LPBYTE aRecv, int iSize)
{
	m_DSProtocol.ProtocolCore(aIndex, HeadCode, aRecv, iSize);
}

void EXDSProtocolCore(int aIndex, BYTE HeadCode, LPBYTE aRecv, int iSize)
{
	m_EXDSProtocol.ProtocolCore(aIndex, HeadCode, aRecv, iSize);
}
