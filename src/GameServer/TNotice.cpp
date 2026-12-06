//////////////////////////////////////////////////////////////////////
// TNotice.cpp
#include "stdafx.h"
#include "TNotice.h"
#include "user.h"
#include "giocp.h"
#include "winutil.h"
#include "GameMain.h"
#include "configread.h"
#include "Lang.h"

// GS-N 0.99.60T 0x0048CD90 - Completed
//	GS-N	1.00.18	JPN	0x004A7F00	-	Completed



// S22 IGC.GameServer_R_dump.exe sub_14064CD60: the text is copied (255 bytes at most, terminated at +268); the 9.5 port copied it
// without a limit and then used it as a wsprintf format, so a '%' in a notice read garbage arguments
void TNotice::MakeNoticeMsg(void * lpNotice, BYTE btType, char * szNoticeMsg)
{
	PMSG_NOTICE * pNotice = (PMSG_NOTICE *)lpNotice;
	pNotice->type  = btType;
	strncpy(pNotice->Notice, szNoticeMsg, sizeof(pNotice->Notice) - 1);
	pNotice->Notice[sizeof(pNotice->Notice) - 1] = 0;
	PHeadSetB((LPBYTE)pNotice, 0x0D, NOTICE_PACKET_SIZE(pNotice));
}

void TNotice::MakeNoticeMsgEx(void * lpNotice, BYTE btType, char * szNoticeMsg, ...)
{
	PMSG_NOTICE * pNotice = (PMSG_NOTICE *)lpNotice;
	pNotice->type = btType;
	va_list pArguments;
	va_start(pArguments, szNoticeMsg);
	vsprintf((char*)pNotice->Notice, (char*)szNoticeMsg, pArguments);
	va_end(pArguments);
	PHeadSetB((LPBYTE)pNotice, 0x0D, NOTICE_PACKET_SIZE(pNotice));
}

void TNotice::SetNoticeProperty(void * lpNotice, BYTE btType, DWORD dwColor, BYTE btCount, WORD wDelay, BYTE btSpeed)
{
	PMSG_NOTICE * pNotice =(PMSG_NOTICE *) lpNotice;

	pNotice->type = btType;
	pNotice->dwColor = dwColor;
	pNotice->btCount = btCount;
	pNotice->wDelay = wDelay;
	pNotice->btSpeed = btSpeed;
}

void TNotice::SendNoticeToAllUser(void * lpNotice)
{
	PMSG_NOTICE * pNotice = (PMSG_NOTICE *)lpNotice;

	for ( int n = g_ConfigRead.server.GetObjectStartUserIndex() ; n < g_ConfigRead.server.GetObjectMax() ; n++)
	{
		if ( gObj[n].Connected == PLAYER_PLAYING )
		{
			if ( gObj[n].Type  == OBJ_USER )
			{
				IOCP.DataSend(n, (unsigned char*)pNotice  , pNotice->h.size  );
			}
		}
	}
}

void TNotice::SendNoticeToUser(int aIndex, void * lpNotice)
{
	PMSG_NOTICE * pNotice = (PMSG_NOTICE *)lpNotice;
	IOCP.DataSend(aIndex, (unsigned char*)pNotice, pNotice->h.size  );
}


void TNotice::AllSendServerMsg(LPSTR chatmsg)
{
	PMSG_NOTICE pNotice;
	
	MakeNoticeMsg((TNotice *)&pNotice, 0,  chatmsg);

	for ( int n = g_ConfigRead.server.GetObjectStartUserIndex() ; n < g_ConfigRead.server.GetObjectMax() ; n++)
	{
		if ( gObj[n].Connected == PLAYER_PLAYING )
		{
			if ( gObj[n].Type  == OBJ_USER )
			{
				IOCP.DataSend(n, (unsigned char*)&pNotice , pNotice.h.size );
			}
		}
	}
}

void TNotice::GCServerMsgStringSend(LPSTR szMsg, int aIndex, BYTE type)
{
	PMSG_NOTICE pNotice;
	
	MakeNoticeMsg(&pNotice, type, szMsg);
	IOCP.DataSend(aIndex, (unsigned char*)&pNotice, pNotice.h.size);
}


// dump 14064CE80: text of one language of a multi language notice
void TNotice::MakeNoticeLang(NOTICE_LANG * lpNotice, BYTE btType, int iLangID, LPSTR szFormat, ...)
{
	if (iLangID < 0 || iLangID >= MAX_NOTICE_LANG)
	{
		return;
	}

	lpNotice->btType = btType;

	va_list pArguments;
	va_start(pArguments, szFormat);
	_vsnprintf_s(lpNotice->szNotice[iLangID], sizeof(lpNotice->szNotice[iLangID]), _TRUNCATE, szFormat, pArguments);
	va_end(pArguments);
}

// dump 1405CE8E0: one notice packet per language, each playing user gets the one of its m_iLangID
void TNotice::SendNoticeLangToAllUser(NOTICE_LANG * lpNotice)
{
	PMSG_NOTICE pNotice[MAX_NOTICE_LANG];

	for (int i = 0; i < MAX_NOTICE_LANG; i++)
	{
		memset(&pNotice[i], 0, sizeof(pNotice[i]));
		pNotice[i].type = lpNotice->btType;	// 14064CD60
		strncpy(pNotice[i].Notice, lpNotice->szNotice[i], sizeof(pNotice[i].Notice) - 1);
		PHeadSetB((LPBYTE)&pNotice[i], 0x0D, NOTICE_PACKET_SIZE(&pNotice[i]));
	}

	for (int n = g_ConfigRead.server.GetObjectStartUserIndex(); n < g_ConfigRead.server.GetObjectMax(); n++)
	{
		if (gObj[n].Connected != PLAYER_PLAYING || gObj[n].Type != OBJ_USER)
		{
			continue;
		}

		int iLangID = (gObj[n].m_iLangID >= 0 && gObj[n].m_iLangID < MAX_NOTICE_LANG) ? gObj[n].m_iLangID : 0;	// the dump does not check it

		IOCP.DataSend(n, (LPBYTE)&pNotice[iLangID], pNotice[iLangID].h.size);
	}
}

// the dump loop of its callers (CMarry::Accept, MuTimer close messages, ...): Lang text iTextID of the languages 0..5
void TNotice::MakeNoticeLangV(NOTICE_LANG * lpNotice, BYTE btType, int iTextID, va_list pArguments)
{
	memset(lpNotice, 0, sizeof(NOTICE_LANG));
	lpNotice->btType = btType;

	for (int i = 0; i < MAX_NOTICE_LANG; i++)
	{
		va_list pCopy;
		va_copy(pCopy, pArguments);
		_vsnprintf_s(lpNotice->szNotice[i], sizeof(lpNotice->szNotice[i]), _TRUNCATE, Lang.GetText(i, iTextID), pCopy);
		va_end(pCopy);
	}
}

const char * TNotice::GetNoticeLangText(NOTICE_LANG * lpNotice, int aIndex)
{
	int iLangID = gObj[aIndex].m_iLangID;

	return lpNotice->szNotice[(iLangID >= 0 && iLangID < MAX_NOTICE_LANG) ? iLangID : 0];
}

void TNotice::MakeNoticeLangMsg(PMSG_NOTICE * lpMsg, NOTICE_LANG * lpNotice, int aIndex)
{
	memset(lpMsg, 0, sizeof(PMSG_NOTICE));
	lpMsg->type = lpNotice->btType;
	strncpy(lpMsg->Notice, TNotice::GetNoticeLangText(lpNotice, aIndex), sizeof(lpMsg->Notice) - 1);
	PHeadSetB((LPBYTE)lpMsg, 0x0D, NOTICE_PACKET_SIZE(lpMsg));
}

void TNotice::SendNoticeLangToUser(int aIndex, NOTICE_LANG * lpNotice)
{
	PMSG_NOTICE pNotice;

	TNotice::MakeNoticeLangMsg(&pNotice, lpNotice, aIndex);
	IOCP.DataSend(aIndex, (LPBYTE)&pNotice, pNotice.h.size);
}

void TNotice::MakeNoticeLangID(NOTICE_LANG * lpNotice, BYTE btType, int iTextID, ...)
{
	va_list pArguments;
	va_start(pArguments, iTextID);
	TNotice::MakeNoticeLangV(lpNotice, btType, iTextID, pArguments);
	va_end(pArguments);
}

void TNotice::AllSendNoticeLang(BYTE btType, int iTextID, ...)
{
	NOTICE_LANG Notice;

	va_list pArguments;
	va_start(pArguments, iTextID);
	TNotice::MakeNoticeLangV(&Notice, btType, iTextID, pArguments);
	va_end(pArguments);

	TNotice::SendNoticeLangToAllUser(&Notice);
}

// S22 IGC.GameServer_R_dump.exe sub_1405FE8E0: the notice in the language of each playing user of the map (14064D1E0)
void TNotice::SendNoticeLangToMap(NOTICE_LANG * lpNotice, int iMapNumber)
{
	for (int n = 0; n < g_ConfigRead.server.GetObjectMax(); n++)
	{
		if (gObj[n].Connected == PLAYER_PLAYING && gObj[n].Type == OBJ_USER && gObj[n].MapNumber == iMapNumber)
		{
			TNotice::SendNoticeLangToUser(n, lpNotice);
		}
	}
}

void TNotice::AllSendServerMsgLang(int iTextID, ...)
{
	NOTICE_LANG Notice;

	va_list pArguments;
	va_start(pArguments, iTextID);
	TNotice::MakeNoticeLangV(&Notice, 0, iTextID, pArguments);
	va_end(pArguments);

	TNotice::SendNoticeLangToAllUser(&Notice);
}

TNotice::TNotice(BYTE btType)
{
	this->m_Notice.btCount = 1;
	this->m_Notice.btSpeed = 20;
	this->m_Notice.dwColor = _ARGB(255, 255, 200, 80 );
	this->m_Notice.wDelay = 0;
	this->m_Notice.type = btType;
}





void TNotice::SendToUser(int aIndex, LPSTR szMsg, ...)
{
	va_list pArguments;
	va_start(pArguments, szMsg);
	vsprintf(this->m_Notice.Notice, (char*)szMsg, pArguments);
	va_end(pArguments);
	PHeadSetB((LPBYTE)&this->m_Notice, 0x0D, NOTICE_PACKET_SIZE(&this->m_Notice));
	IOCP.DataSend(aIndex, (LPBYTE)&this->m_Notice , this->m_Notice.h.size );
}

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////


void TNotice::SendToAllUserLang(int iTextID, ...)
{
	NOTICE_LANG Notice;

	va_list pArguments;
	va_start(pArguments, iTextID);
	TNotice::MakeNoticeLangV(&Notice, this->m_Notice.type, iTextID, pArguments);
	va_end(pArguments);

	for (int n = g_ConfigRead.server.GetObjectStartUserIndex(); n < g_ConfigRead.server.GetObjectMax(); n++)
	{
		if (gObj[n].Connected != PLAYER_PLAYING || gObj[n].Type != OBJ_USER)
		{
			continue;
		}

		PMSG_NOTICE pNotice;
		TNotice::MakeNoticeLangMsg(&pNotice, &Notice, n);
		TNotice::SetNoticeProperty(&pNotice, this->m_Notice.type, this->m_Notice.dwColor, this->m_Notice.btCount, this->m_Notice.wDelay, this->m_Notice.btSpeed);
		IOCP.DataSend(n, (LPBYTE)&pNotice, pNotice.h.size);
	}
}
