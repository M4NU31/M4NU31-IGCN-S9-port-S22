//////////////////////////////////////////////////////////////////////
// wsGameServer.cpp
// ------------------------------
// Decompiled by Deathway
// Date : 2007-03-09
// ------------------------------
// GS-N 0.99.60T // 4721AE Status : Completed - Just Disorder on local Variables
//	GS-N	1.00.18	JPN	0x0048D70	-	Completed
#include "stdafx.h"
#include "wsGameServer.h"
#include "TLog.h"



CwsGameServer::CwsGameServer()
{
	this->m_SendSec=0;
	this->m_SendSecTmp=0;
}

CwsGameServer::~CwsGameServer()
{
	// Empty
}

BOOL CwsGameServer::DataSocketSend(SOCKET socket,  char* buf, int len)
{
	int nResult, nDx, nLeft;

	nDx=0;

	if (socket == INVALID_SOCKET )
	{
		g_Log.Add("INVALID_SOCKET %s %d", __FILE__, __LINE__);
		return 0;
	}

	nLeft = len;

	while (nLeft > 0)
	{
		nResult=send(socket, &buf[nDx], (len-nDx), 0);

		if (nResult == -1)
		{
			if (WSAGetLastError() != WSAEWOULDBLOCK)
			{
				return 0;
			}
		}
		else
		{
			nDx += nResult;
			nLeft -=nResult;

			if ( nLeft <= 0)
			{
				break;
			}
		}
	}

	return 1;
}

BOOL CwsGameServer::FDWRITE_MsgDataSend(SOCKET socket)
{
	return 0;
}

BOOL CwsGameServer::DataRecv(SOCKET socket)
{
	return 0;
}







	

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

