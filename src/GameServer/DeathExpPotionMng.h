//////////////////////////////////////////////////////////////////////
// DeathExpPotionMng.h
// S22 experience recovery potion (dump CDeathExpPotionMng 1400A21F0..1400A3700, DeathExpPotionMng.cpp):
// Data\Items\ExperienceRecoveryPotion.xml. The experience lost on each death is kept for MaxExpRecoveryDuration
// seconds (last 10 deaths, DataServer 78:20 load / 78:21 save, table IGC_ExperienceRecoveryPotion) and can be
// recovered with potions 20,287 (ExpPerPotion of the level range each), or for free once every 24 hours.
// Client 97:01 use, 97:03 open; server 34:00 result, 34:05 new entry, 34:31 list.
#ifndef DEATHEXPPOTIONMNG_H
#define DEATHEXPPOTIONMNG_H

#pragma once

#include <vector>
#include <mutex>
#include "prodef.h"

#define MAX_DEATHEXP_ENTRY	10
#define DEATHEXP_POTION		ITEMGET(20,287) // original recovery potion
#define DEATHEXP_FREE_INTERVAL	86400 // seconds between successful free uses

// GS <-> DS78:20 retains original prefixes20/16; paired SDK extension adds
// the existing join key and echoed character name before the variable entries.
// Request24, reply31+16*n, save17+16*n; all counts0..10. Client packets unchanged.
#pragma pack(push, 1)
struct SDHP_DEATHEXP_ENTRY	// 78:20 answer and 78:21
{
	UINT64 ui64Exp;
	INT64 i64Time;
};

struct SDHP_REQ_DEATHEXP_LOAD	// C1:78:20, 24 bytes including the SDK join key
{
	PBMSG_HEAD2 h;
	int aIndex;	// 4
	char Name[MAX_ACCOUNT_LEN];	// 8
	BYTE btReserved[2];	// 18
	DWORD dwJoinKey; // +20 SDK request identity extension, echoed by DS
};

struct SDHP_ANS_DEATHEXP_LOAD	// C2 78:20, SDHP_DEATHEXP_ENTRY entries follow
{
	PWMSG_HEAD2 h;
	BYTE btReserved[3];	// 5
	int aIndex;	// 8
	BYTE btCount;	// 12
	BYTE btReserved2[3];	// 13
	char Name[MAX_ACCOUNT_LEN + 1]; // +16 SDK reply identity extension
	DWORD dwJoinKey; // +27 existing per-client connection key
};

struct SDHP_REQ_DEATHEXP_SAVE	// C2 78:21, SDHP_DEATHEXP_ENTRY entries follow (only the not recovered ones)
{
	PWMSG_HEAD2 h;
	char Name[MAX_ACCOUNT_LEN + 1];	// 5
	BYTE btCount;	// 16
};

struct PMSG_DEATHEXP_LIST	// C2 34:31, PMSG_DEATHEXP_LIST_ENTRY entries follow
{
	PWMSG_HEAD2 h;
	BYTE btCount;	// 5
	BYTE btReserved;	// 6: 1
	BYTE btFreeUsed;	// 7: free recovery used in the last 24 hours
};

struct PMSG_DEATHEXP_LIST_ENTRY	// 15 bytes
{
	DWORD dwSecondsLeft;	// 0
	BYTE btSlot;	// 4
	UINT64 ui64Exp;	// 5
	BYTE btReserved;	// 13
	BYTE btPotionCount;	// 14: potions needed
};

struct PMSG_REQ_DEATHEXP_USE	// C1:97:01 original consumer prefix5; any physical tail is not read
{
	PBMSG_HEAD2 h;
	BYTE btSlot;	// 4
};
#pragma pack(pop)

struct DEATHEXP_ENTRY
{
	INT64 i64Time;	// Unix epoch seconds of death, 0 once recovered
	UINT64 ui64Exp;
};

struct DEATHEXP_RANGE
{
	int iMinLevel;
	int iMaxLevel;
	INT64 i64ExpPerPotion;
};

struct OBJECTSTRUCT;

class CDeathExpPotionMng
{
public:
	CDeathExpPotionMng();
	virtual ~CDeathExpPotionMng();

	void Load(LPSTR szFile);
	void AddEntry(OBJECTSTRUCT * lpObj, UINT64 ui64Exp);	// dump 1400A21F0, on death
	void GDReqLoad(int aIndex);	// 78:20, dump 1400A3620
	void DGAnsLoad(LPBYTE aRecv, int iSize);	// dump 1400A34C0
	void GDReqSave(int aIndex);	// 78:21, dump 1400A31F0
	void CGReqUse(LPBYTE aRecv, int aIndex, int iSize);	// 97:01, dump 1400A2E50
	void CGReqOpen(int aIndex);	// 97:03, dump 1400A31A0

private:
	void InsertEntry(OBJECTSTRUCT * lpObj, UINT64 ui64Exp, INT64 i64Time);
	BYTE GetPotionCount(int iLevel, UINT64 ui64Exp);	// dump 1400A3700
	void GCSendList(int aIndex);	// 34:31, dump 1400A2CB0
	void GCSendResult(int aIndex, BYTE btResult);	// 34:00, dump 1400A36C0
	void GCSendNewEntry(int aIndex);	// 34:05, dump 1400A2C70

	bool m_bEnable;
	int m_iMaxDuration;
	std::vector<DEATHEXP_RANGE> m_vtRange;
	std::mutex m_DataLock; // protects recovery cache operations and configuration reload
};

extern CDeathExpPotionMng g_DeathExpPotionMng;

#endif
