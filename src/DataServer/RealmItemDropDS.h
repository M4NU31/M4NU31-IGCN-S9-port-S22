//////////////////////////////////////////////////////////////////////
// RealmItemDropDS.h
// S22: CRealmItemDropDS of the dump (object g_RealmItemDropDS 1402D6CC0, RTTI .?AVCRealmItemDropDS@@, 0x7460 bytes,
// 1400533A0..1400540F8). Realm (server group wide) item drop limits: ItemDrop_Realm.xml (g_Config.RealmItemDropPath),
// counters in IGC_RealmItemDrop (IGC_RealmItemDropUpdate / IGC_RealmItemDropReset), reset at the ResetTime of the XML.
// ExDataServer head 4E: C1 4E:00 drop request -> C1 4E:00 answer.
#ifndef REALMITEMDROPDS_H
#define REALMITEMDROPDS_H

#pragma once

#pragma pack(push, 1)
struct PMSG_REQ_REALM_ITEM_DROP	// C1 4E:00 GS -> ExDataServer (14003B790)
{
	PBMSG_HEAD2 h;						// +0x00
	int aIndex;							// +0x04
	char szName[MAX_ACCOUNT_LEN+1];		// +0x08
	BYTE btPad13;						// +0x13
	int iDropID;						// +0x14
};

struct PMSG_ANS_REALM_ITEM_DROP	// C1 4E:00 ExDataServer -> GS, 28 bytes (14003B790)
{
	PBMSG_HEAD2 h;						// +0x00
	int aIndex;							// +0x04
	char szName[MAX_ACCOUNT_LEN+1];		// +0x08
	BYTE btPad13;						// +0x13
	int iDropID;						// +0x14
	BYTE btResult;						// +0x18 1 = drop allowed (counter increased)
	BYTE btPad19[3];					// +0x19
};
static_assert(sizeof(PMSG_ANS_REALM_ITEM_DROP) == 28, "PMSG_ANS_REALM_ITEM_DROP size");
#pragma pack(pop)

struct REALM_ITEM_DROP_INFO	// value of the maps (8 bytes)
{
	int iDropID;		// +0x00
	int iCount;			// +0x04 MaxCount (config) / item_drop_count (counters)
};

class CRealmItemDropDS
{
public:
	CRealmItemDropDS();					// 1400533A0
	virtual ~CRealmItemDropDS();		// 140053450 / 140053490

	BOOL Init();						// 140053560
	void Clear();						// 140053620
	void LoadFile(const char * szFile);	// 1400536B0
	void LoadCounts();					// 1400539E0
	void SecondProc();					// 140053B70 (timer 0x3E8)
	void Reset();						// 140053C80 (also menu "ItemDrop_Realm Reset")
	bool CheckDrop(int iDropID);		// 140053CE0
	void IncreaseCount(int iDropID);	// 140053D60
	REALM_ITEM_DROP_INFO * GetConfig(int iDropID);	// 140053E30
	REALM_ITEM_DROP_INFO * GetCount(int iDropID);	// 140053ED0

	bool m_bEnable;						// +0x0008 RealmItemDrop Enable
	BYTE m_btDayOfMonth;				// +0x0009 ResetTime (0xFF any)
	BYTE m_btDayOfWeek;					// +0x000A (0xFF any)
	BYTE m_btHour;						// +0x000B
	BYTE m_btMin;						// +0x000C
	std::map<int, REALM_ITEM_DROP_INFO> m_mapConfig;	// +0x0010 DropLimit/Item DropID, MaxCount
	std::map<int, REALM_ITEM_DROP_INFO> m_mapCount;		// +0x0020 IGC_RealmItemDrop
	CQuery m_DBQuery;					// +0x0030
	CRITICAL_SECTION m_cs;				// +0x7430
	time_t m_tLastReset;				// +0x7458
};

extern CRealmItemDropDS g_RealmItemDropDS;

void GDReqRealmItemDrop(int aIndex, PMSG_REQ_REALM_ITEM_DROP * lpMsg);	// 4E:00 14003B790

#endif
