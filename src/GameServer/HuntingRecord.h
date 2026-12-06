//////////////////////////////////////////////////////////////////////
// HuntingRecord.h
// S22 hunting record (dump CHuntingRecord 14043A5B0..14043D210, GS-DS 1403CC120..1403CCF90): Data\HuntingRecord.xml.
// While the MU Helper runs on an included map, each day and map keeps time, damage done / received (normal and
// pentagram), heal, kills and experience; saved in the DataServer when the helper stops. Client 61:74 open window,
// 61:07 close, 61:03 set public, 61:96 get public flag of another user; server C5:00 public flag, C5:60 day record,
// C5:63 current session, C5:95 history. DataServer BC:10 load, BC:11 save, BC:12/13 public flag, BC:14 today.
// Accumulation points as the dump: GCDamageSend / GCElementalDamageSend (a summon counts for its owner), every
// GCKillPlayerExpSend (also quest / event exp) plus the exp up to the next level on a level up (single and party exp),
// Heal / Heal Strengthener / Party Healing / Enhanced Heal / Party Healing Enhancement, and the kills in
// gObjMonsterDieGiveItem. On the instance server (ServerType 5) the maps are recorded as the base map (dump 14043D340).
#ifndef HUNTINGRECORD_H
#define HUNTINGRECORD_H

#pragma once

#define MAX_HUNTING_RECORD_MAP			200
#define MAX_HUNTING_RECORD_EXCEPT_MONSTER	100
#define MAX_HUNTING_RECORD_DATA			200

struct HUNTING_RECORD_DATA	// 104 bytes in the dump (PlayerData+1152 today, +21952 history, +42752 session)
{
	void Clear()
	{
		memset(this, 0, sizeof(*this));
		this->iMapIndex = -1;
	}

	int iMapIndex;
	int iYear;
	BYTE btMonth;
	BYTE btDay;
	int iCurrentLevel;
	int iHuntingAccrueSecond;
	INT64 i64NormalAccrueDamage;
	INT64 i64PentagramAccrueDamage;
	int iHealAccrueValue;
	int iMonsterKillCount;
	INT64 i64AccrueExp;
	INT64 i64BaseExp;
	INT64 i64BonusExp;
	int iClass;
	int iMaxNormalDamage;
	int iMinNormalDamage;
	int iMaxPentagramDamage;
	int iMinPentagramDamage;
	int iGetNormalAccrueDamage;
	int iGetPentagramAccrueDamage;
	int iAnotherRecord;	// record of another user loaded to show it
};

struct OBJECTSTRUCT;

class CHuntingRecord
{
public:
	CHuntingRecord();
	virtual ~CHuntingRecord();

	bool Load(LPSTR szFile);	// dump 14043A5B0

	void CGReqWndOpen(LPBYTE aRecv, int aIndex);	// 61:74, dump 14043A7F0
	void CGReqWndClose(int aIndex);	// 61:07, dump 14043A910
	void CGReqUserOpen(LPBYTE aRecv, int aIndex);	// 61:03, dump 14043A990
	void CGReqUserOpenGet(LPBYTE aRecv, int aIndex);	// 61:96, dump 14043AA30

	void MacroStart(int aIndex);	// MU Helper on, dump 14043AB80
	void MacroEnd(int aIndex);	// MU Helper off, saves first, dump 14043ADC0
	void MacroProc(int aIndex);	// every second, dump 140530900 -> 14043AF40

	void AddNormalDamage(int aIndex, int aTargetIndex, int iDamage);	// dump 14043B2D0
	void AddPentagramDamage(int aIndex, int aTargetIndex, int iDamage);	// dump 14043B640
	void AddGetNormalDamage(int aIndex, int aTargetIndex, int iDamage);	// dump 14043B9B0
	void AddGetPentagramDamage(int aIndex, int aTargetIndex, int iDamage);	// dump 14043BCA0
	void AddHealValue(int aIndex, int iValue);	// dump 14043BFA0
	void AddMonsterKillCount(int aIndex, int aMonsterIndex);	// dump 14043C250
	void AddGainExp(int aIndex, int iMonsterClass, INT64 i64Exp, INT64 i64BonusExp, INT64 i64BaseExp);	// dump 14043C530

	void DamageSend(int aIndex, int aTargetIndex, int iDamage);	// from GCDamageSend, dump 1405F3FB0
	void ElementalDamageSend(int aIndex, int aTargetIndex, int iDamage);	// from GCElementalDamageSend, dump 140606AE0
	void ExpSend(int aIndex, int aTargetIndex, INT64 i64Exp, INT64 i64BonusExp, INT64 i64BaseExp, int iMonsterClass);	// from GCKillPlayerExpSend, dump 1405F4280
	void LevelUpExp(OBJECTSTRUCT * lpObj, int iMonsterClass, UINT64 ui64Exp, UINT64 ui64BaseExp);	// before the exp is added, dump 14066F450 / 14066FC80

	void GDReqUserOpenLoad(int aIndex);	// BC:12, dump 1403CCCE0
	void DGAnsUserOpenLoad(LPBYTE aRecv);	// dump 1403CCD80
	void DGAnsRecordLoad(LPBYTE aRecv);	// BC:10, dump 1403CC290
	void DGAnsRecordLoadToday(LPBYTE aRecv);	// BC:14, dump 1403CCF90
	void GDReqRecordSave(int aIndex);	// BC:11, dump 1403CC780

	void GDReqUserOpenSave(OBJECTSTRUCT * lpObj);	// BC:13, dump 1403CCDF0
private:
	bool IsRecordMap(int iMapNumber);
	bool IsExceptMonster(int iClass);
	int GetRecordMapNumber(OBJECTSTRUCT * lpObj);	// dump 14043D340
	HUNTING_RECORD_DATA * GetTodayRecord(OBJECTSTRUCT * lpObj, bool bCreate);
	void GDReqRecordLoad(OBJECTSTRUCT * lpObj, OBJECTSTRUCT * lpTargetObj, BYTE btMapIndex);	// BC:10, dump 1403CC120
	void GDReqRecordLoadToday(OBJECTSTRUCT * lpObj, int iMapIndex);	// BC:14, dump 1403CCEB0
	void GCSendRecordInfo(int aIndex);	// C5:60 live, dump 14043C890
	void GCSendRecordInfoToday(int aIndex, int iMapIndex, int iAnotherUser);	// C5:60 loaded, dump 14043CAD0
	void GCSendRecordAccrueInfo(int aIndex);	// C5:95, dump 14043CE50
	void GCSendCacheRecordInfo(int aIndex);	// C5:63, dump 14043D210

	bool m_bEnable;
	int m_iMapList[MAX_HUNTING_RECORD_MAP];
	int m_iExceptMonsterList[MAX_HUNTING_RECORD_EXCEPT_MONSTER];
};

extern CHuntingRecord g_HuntingRecord;

#endif
