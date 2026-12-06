//////////////////////////////////////////////////////////////////////
// PlayerTop100.h
// S22 CPlayerTop100 (dump object 1410B1AF0, RTTI .?AVCPlayerTop100@@, vtable 1409E9130, 0x10A18 bytes, 140280230..140280AF0).
// Top 100 players and top 100 per class (16 classes) of the ExDataServer (CPlayerTop100_DS, head FB), shown to the client
// on FA:21 / FA:22. The member functions are irtualized; their behaviour was taken by emulating the dump
// (Unicorn): what they store from FB:00 / FB:01 and what they send to the ExDataServer and to the client.
// The dump runs every function only with the IGC license feature 0x21 (1402B2070); the port always runs them.
#ifndef PLAYERTOP100_H
#define PLAYERTOP100_H

#pragma once

#include "user.h"

#define MAX_PLAYER_TOP100			100
#define MAX_PLAYER_TOP100_CLASS		16

#pragma pack (1)
struct PLAYER_TOP100_INFO	// 40 bytes, same layout in the ExDataServer packet, the object and the client packet
{
	BYTE btRank;	// +0x00 1.., 0xFF empty
	char szName[MAX_ACCOUNT_LEN+1];	// +0x01
	char szGuildName[MAX_GUILD_LEN+1];	// +0x0C
	BYTE btClass;	// +0x15 db class code, 0xFF empty
	BYTE btPad16[2];	// +0x16
	int iTotalLevel;	// +0x18
	int iResets;	// +0x1C
	int iGrandResets;	// +0x20
	WORD wMapNumber;	// +0x24
	BYTE btPad26[2];	// +0x26
};

struct PMSG_REQ_PLAYER_TOP100	// C1 FB:00 general list / FB:01 lists per class, GS -> ExDataServer, 4 bytes (140280780 / 140280890)
{
	PBMSG_HEAD2 h;
};

struct PMSG_PLAYER_TOP100	// C2 0xFAC bytes: ExDataServer FB:00 / FB:01 (one per class) and client FA:21 / FA:22
{
	PWMSG_HEAD2 h;	// +0x00
	BYTE btClass;	// +0x05 FB:01 class index 0..15; 0 in the client packets (dump)
	BYTE btPad06[2];	// +0x06
	int iCount;	// +0x08
	PLAYER_TOP100_INFO m_Info[MAX_PLAYER_TOP100];	// +0x0C
};

struct PMSG_REQ_PLAYER_TOP100_CLASS	// C1 FA:22 from the client (140280AF0 reads only +4)
{
	PBMSG_HEAD2 h;
	BYTE btClass;	// +0x04 class index 0..15, anything else gets no answer
};
#pragma pack ()

class CPlayerTop100
{
public:
	CPlayerTop100();	// dump 140280230
	virtual ~CPlayerTop100();	// dump 140280760

	void GDReqRanking();	// dump 140280780, after the ExDataServer login
	void GDReqClassRanking();	// dump 140280890, right after 140280780
	void DGAnsRanking(PMSG_PLAYER_TOP100 * lpMsg);	// dump 1402807F0, ExDB FB:00
	void DGAnsClassRanking(PMSG_PLAYER_TOP100 * lpMsg);	// dump 140280900, ExDB FB:01
	void CGReqRanking(int aIndex);	// dump 1402809E0, FA:21
	void CGReqClassRanking(int aIndex, PMSG_REQ_PLAYER_TOP100_CLASS * lpMsg);	// dump 140280AF0, FA:22

private:
	static void InitInfo(PLAYER_TOP100_INFO * lpInfo);	// dump 140280200 (rank / class 0xFF)
	void SendList(int aIndex, BYTE btSub, int iCount, PLAYER_TOP100_INFO * lpInfo);

	int m_iCount;	// +0x08
	PLAYER_TOP100_INFO m_Info[MAX_PLAYER_TOP100];	// +0x0C
	int m_iClassCount[MAX_PLAYER_TOP100_CLASS];	// +0xFAC
	PLAYER_TOP100_INFO m_ClassInfo[MAX_PLAYER_TOP100_CLASS][MAX_PLAYER_TOP100];	// +0xFEC
	CRITICAL_SECTION m_cs;	// +0x109F0
};

extern CPlayerTop100 g_PlayerTop100;

#endif
