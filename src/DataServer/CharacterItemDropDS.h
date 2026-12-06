//////////////////////////////////////////////////////////////////////
// CharacterItemDropDS.h
// S22: CCharacterItemDropDS of the dump (object g_CharacterItemDropDS 14030BB90, RTTI .?AVCCharacterItemDropDS@@,
// 0x7408 bytes, 140009380..1400095A7). Per character counters of the CharacterItemDrop of the GameServer
// (IGC_CharacterItemDropLoad / Save / Reset). ExDataServer head 4E:10 load, 4E:11 save, 4E:12 daily reset.
#ifndef CHARACTERITEMDROPDS_H
#define CHARACTERITEMDROPDS_H

#pragma once

#define MAX_CHARACTER_ITEM_DROP	500	// 0x1F4

#pragma pack(push, 1)
struct CHARACTER_ITEM_DROP_INFO	// 8 bytes
{
	int iDropID;		// +0x00 item_drop_id
	int iDropCount;		// +0x04 item_drop_count
};
static_assert(sizeof(CHARACTER_ITEM_DROP_INFO) == 8, "CHARACTER_ITEM_DROP_INFO size");

struct PMSG_REQ_CHARACTER_ITEM_DROP_LOAD	// C1 4E:10 GS -> ExDataServer (14003BD50)
{
	PBMSG_HEAD2 h;		// +0x00
	int aIndex;			// +0x04
	int iCharacterID;	// +0x08 Character.id
};

struct PMSG_ANS_CHARACTER_ITEM_DROP_LOAD	// C2 4E:10 ExDataServer -> GS, 0x14 + count * 8 (14003BD50)
{
	PWMSG_HEAD2 h;		// +0x00
	BYTE btPad05[3];	// +0x05
	int aIndex;			// +0x08
	int iCharacterID;	// +0x0C
	int iCount;			// +0x10
	CHARACTER_ITEM_DROP_INFO m_Info[MAX_CHARACTER_ITEM_DROP];	// +0x14
};
static_assert(sizeof(PMSG_ANS_CHARACTER_ITEM_DROP_LOAD) == 0x14 + 0xFA0, "PMSG_ANS_CHARACTER_ITEM_DROP_LOAD size");

struct PMSG_REQ_CHARACTER_ITEM_DROP_SAVE	// C2 4E:11 GS -> ExDataServer, 0x10 + count * 8 (14003BE50)
{
	PWMSG_HEAD2 h;		// +0x00
	BYTE btPad05[3];	// +0x05
	int iCharacterID;	// +0x08
	int iCount;			// +0x0C
	CHARACTER_ITEM_DROP_INFO m_Info[1];	// +0x10 (iCount entries)
};

struct PMSG_CHARACTER_ITEM_DROP_RESET	// C1 4E:12 ExDataServer -> every GS, 4 bytes (140009430)
{
	PBMSG_HEAD2 h;		// +0x00
};
#pragma pack(pop)

class CCharacterItemDropDS
{
public:
	CCharacterItemDropDS();					// 1400092F0
	virtual ~CCharacterItemDropDS();		// 140009320

	BOOL Connect();							// 140009380
	void DailyReset();						// 140009430 (timer 0x102 on date change)
	int Load(int iCharacterID, CHARACTER_ITEM_DROP_INFO * lpInfo);	// 1400094D0
	void Save(int iCharacterID, CHARACTER_ITEM_DROP_INFO * lpInfo);	// 140009580

	CQuery m_DBQuery;						// +0x08
};

extern CCharacterItemDropDS g_CharacterItemDropDS;

void GDReqCharacterItemDropLoad(int aIndex, PMSG_REQ_CHARACTER_ITEM_DROP_LOAD * lpMsg);	// 4E:10 14003BD50
void GDReqCharacterItemDropSave(int aIndex, PMSG_REQ_CHARACTER_ITEM_DROP_SAVE * lpMsg);	// 4E:11 14003BE50

#endif
