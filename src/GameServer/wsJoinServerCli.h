//////////////////////////////////////////////////////////////////////
// wsJoinServerCli.h
// ------------------------------
// Decompiled by Deathway
// Date : 2007-03-09
// ------------------------------
#ifndef WSJOINSERVERCLI_H
#define WSJOINSERVERCLI_H

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "MyWinsockBase.h"

#define MAX_WS_BUF_LEN	819200

class wsJoinServerCli : public MyWinsockBase
{

public:

	BOOL SetProtocolCore(WsProtocolCore pc, int iServerType = 0);	// dump 1406B0ED0: 3 = ExDataServer
	BOOL FDWRITE_MsgDataSend();
	BOOL DataRecv();
	BOOL DataSend(PCHAR buf, int len);
	BOOL Connect(LPSTR ip_addr, WORD port, DWORD WinMsgNum);

	wsJoinServerCli();
	virtual ~wsJoinServerCli();

protected:
	
	BYTE m_SendBuf[MAX_WS_BUF_LEN];	// 1C
	int m_SendBufLen;	// C801C
	BYTE m_RecvBuf[MAX_WS_BUF_LEN];	// C8020
	int  m_RecvBufLen;	// 190020
	int m_iServerType;	// S22 +0x190038 (SetProtocolCore)
	WsProtocolCore wsProtocolCore;	// S22 +0x190040

};

#endif


//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

