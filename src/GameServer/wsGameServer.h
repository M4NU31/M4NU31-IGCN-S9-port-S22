//////////////////////////////////////////////////////////////////////
// wsGameServer.h
// ------------------------------
// Decompiled by Deathway
// Date : 2007-03-09
// ------------------------------
#ifndef WSGAMESERVER_H
#define WSGAMESERVER_H

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "MyWinsockBase.h"

class CwsGameServer : public MyWinsockBase
{

public:

	BOOL DataRecv(SOCKET socket);
	BOOL FDWRITE_MsgDataSend(SOCKET socket);
	BOOL DataSocketSend(SOCKET socket, PCHAR buf, int len);

	CwsGameServer();
	virtual ~CwsGameServer();

public:

	int m_SendSec;	// dump +0x30, zeroed by the constructor (1406B0DEA) with m_SendSecTmp, never read
	int m_SendSecTmp;
};

#endif

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

