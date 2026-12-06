//////////////////////////////////////////////////////////////////////
// FriendDB.h
// S22: CFriendDB of the dump (g_FriendDB 14028CD20, 0xE858 bytes): friend list / mail SQL.
// Dump layout: +0x08 CRITICAL_SECTION (friend), +0x30 CRITICAL_SECTION (mail), +0x58 CQuery (friend),
// +0x7458 CQuery (mail).
#ifndef FRIENDDB_H
#define FRIENDDB_H

#pragma once

#include "Query.h"

struct FRIEND_MASTER;

class CFriendDB
{
public:
	CFriendDB();									// 140045070
	virtual ~CFriendDB();							// 140045100

	BOOL Connect();									// 140045150
	BOOL CreateUserGuid(char * szName);				// 140045290
	int GetUserGuid(char * szName, int * lpMemoTotal);	// 140045320: -1 = not found
	BOOL GetFriendList(char * szName, FRIEND_MASTER * lpMaster);	// 1400453F0
	int FriendAdd(char * szName, char * szFriendName);	// 140045660 (WZ_FriendAdd result)
	BOOL GetWaitFriend(int iGuid, char * szFriendName);	// 140045760
	int WaitFriendAdd(char * szName, char * szFriendName);	// 140045830
	BOOL FriendDel(char * szName, char * szFriendName);	// 1400459E0
	BOOL WaitFriendDel(char * szName, char * szFriendName);	// 140045B40
	BOOL MemoListSend(int aIndex, char * szName, WORD wNumber, int iGuid);	// 140045C80
	int WriteMail(char * szSendName, char * szRecvName, char * szSubject, char * szMemo, BYTE * lpPhoto, BYTE btDir, BYTE btAction);	// 140045E00
	BOOL ReadMail(int iMemoIndex, int iGuid, char * szMemo, BYTE * lpPhoto, BYTE * lpDir, BYTE * lpAction, int * lpMemoSize);	// 1400460C0
	BOOL DelMail(char * szName, int iMemoIndex);	// 140046290

private:
	CRITICAL_SECTION m_FriendLock;					// +0x08
	CRITICAL_SECTION m_MailLock;					// +0x30
	CQuery m_FriendDB;								// +0x58
	CQuery m_MailDB;								// +0x7458
};

extern CFriendDB g_FriendDB;	// 14028CD20

#endif
