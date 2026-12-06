#ifndef TNOTICE_H
#define TNOTICE_H
#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
#include "protocol.h"

__inline DWORD _ARGB(BYTE a, BYTE r, BYTE g, BYTE b){ return a*16777216 + b*65536 + g*256 + r;}; // in tnotice.h : line 8

struct PMSG_NOTICE
{
	PBMSG_HEAD h;
	BYTE type;	// 3
	BYTE btCount;	// 4
	WORD wDelay;	// 6	
	int dwColor;	// 8
	BYTE btSpeed;	// C
	char Notice[256];	// D
	
};

// S22 - dump 14064D2B0: size = 13 + strlen + 4 (NUL + 3 trailing zero bytes), message capped so it fits C1
#define NOTICE_MAX_TEXT			(255 - 17)
#define NOTICE_PACKET_SIZE(p)	( NoticeFixText((p)->Notice), (BYTE)(strlen((p)->Notice) + 17) )

inline void NoticeFixText(char* szNotice)
{
	szNotice[NOTICE_MAX_TEXT] = 0;
	size_t len = strlen(szNotice);
	memset(&szNotice[len], 0, 4);
}

#define MAX_NOTICE_LANG	6	// S22 language IDs 0..5 of the multi language notices (dump 1405CE8E0)

// S22 notice with one text per language ID (dump 14064CE80 / 14064CE40 write the text of a language, 1405CE8E0 sends every user
// the text of its m_iLangID)
struct NOTICE_LANG
{
	BYTE btType;
	char szNotice[MAX_NOTICE_LANG][256];
};

class TNotice
{
public:

	static void MakeNoticeMsg(void * lpNotice, BYTE btType, LPSTR szNoticeMsg);
	static void MakeNoticeMsgEx(void * lpNotice, BYTE btType, LPSTR szNoticeMsg, ...);
	static void SetNoticeProperty(void * lpNotice, BYTE btType, DWORD dwColor, BYTE btCount, WORD wDelay, BYTE btSpeed);
	static void SendNoticeToAllUser(void * lpNotice);
	static void SendNoticeToUser(int aIndex, void * lpNotice);
	static void AllSendServerMsg(LPSTR chatmsg);
	static void GCServerMsgStringSend(LPSTR szMsg, int aIndex, BYTE type);
	static void MakeNoticeLang(NOTICE_LANG * lpNotice, BYTE btType, int iLangID, LPSTR szFormat, ...);	// dump 14064CE80
	static void SendNoticeLangToAllUser(NOTICE_LANG * lpNotice);	// dump 1405CE8E0
	static void AllSendServerMsgLang(int iTextID, ...);	// type 0 notice of Lang text iTextID in every language, same arguments
	static void MakeNoticeLangV(NOTICE_LANG * lpNotice, BYTE btType, int iTextID, va_list pArguments);	// Lang text iTextID of the languages 0..5
	static const char * GetNoticeLangText(NOTICE_LANG * lpNotice, int aIndex);	// the text of the m_iLangID of the user
	static void MakeNoticeLangMsg(PMSG_NOTICE * lpMsg, NOTICE_LANG * lpNotice, int aIndex);	// PMSG_NOTICE with the text of the user language
	static void SendNoticeLangToUser(int aIndex, NOTICE_LANG * lpNotice);
	static void MakeNoticeLangID(NOTICE_LANG * lpNotice, BYTE btType, int iTextID, ...);	// MakeNoticeLangV with the arguments
	static void AllSendNoticeLang(BYTE btType, int iTextID, ...);	// notice of type btType to every playing user, in its language
	static void SendNoticeLangToMap(NOTICE_LANG * lpNotice, int iMapNumber);	// playing users on the map (GameProtocol::AllSendSameMapMsg)

	TNotice(BYTE btType);

	void __cdecl SendToUser(int aIndex, LPSTR szMsg, ...);
	void __cdecl SendToAllUserLang(int iTextID, ...);	// the properties of m_Notice, the text in the language of each user

	// Dont have prefix
	//void __thiscall SetSpeed(unsigned char);
	//void __thiscall SetColor(unsigned long);
	//void __thiscall SetCount(unsigned char);
	//void __thiscall SetDelay(unsigned short);
	//void __thiscall SetType(unsigned char);

	PMSG_NOTICE m_Notice;
};


#endif

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

