//////////////////////////////////////////////////////////////////////
// ItemBankDS.h
// S22: CItemBankDS of the dump (object g_ItemBankDS 140304788, RTTI .?AVCItemBankDS@@, 0x7408 bytes,
// 140009C20..140009DAF). ItemBank plugin of the GameServer: IGC_LoadItemBankInfo / IGC_SaveItemBankInfo.
// ExDataServer head FC: FC:00 load (C1 request, C2 answer), FC:01 save of one bank.
#ifndef ITEMBANKDS_H
#define ITEMBANKDS_H

#pragma once

#define MAX_ITEMBANK_INFO	300	// 0x12C

#pragma pack(push, 1)
struct ITEMBANK_INFO	// 12 bytes
{
	int iBankType;		// +0x00 bank_type
	int iBankLevel;		// +0x04 bank_level
	int iItemCount;		// +0x08 cur_item_count
};
static_assert(sizeof(ITEMBANK_INFO) == 12, "ITEMBANK_INFO size");

struct PMSG_REQ_ITEMBANK_LOAD	// C1 FC:00 GS -> ExDataServer (14003BC20)
{
	PBMSG_HEAD2 h;		// +0x00
	int aIndex;			// +0x04
	int iCharacterID;	// +0x08
};

struct PMSG_ANS_ITEMBANK_LOAD	// C2 FC:00 ExDataServer -> GS, 0x14 + count * 12 (14003BC20)
{
	PWMSG_HEAD2 h;		// +0x00
	BYTE btPad05[3];	// +0x05
	int aIndex;			// +0x08
	int iCharacterID;	// +0x0C
	int iCount;			// +0x10
	ITEMBANK_INFO m_Info[MAX_ITEMBANK_INFO];	// +0x14
};
static_assert(sizeof(PMSG_ANS_ITEMBANK_LOAD) == 0x14 + 0xE10, "PMSG_ANS_ITEMBANK_LOAD size");

struct PMSG_REQ_ITEMBANK_SAVE	// C1 FC:01 GS -> ExDataServer (14003BD30)
{
	PBMSG_HEAD2 h;		// +0x00
	int iCharacterID;	// +0x04
	ITEMBANK_INFO m_Info;	// +0x08
};
#pragma pack(pop)

class CItemBankDS
{
public:
	CItemBankDS();						// 140009B90
	virtual ~CItemBankDS();				// 140009BC0

	BOOL Connect();						// 140009C20
	int Load(int iCharacterID, ITEMBANK_INFO * lpInfo);	// 140009CC0
	void Save(int iCharacterID, ITEMBANK_INFO * lpInfo);	// 140009D80

	CQuery m_DBQuery;					// +0x08
};

extern CItemBankDS g_ItemBankDS;

void GDReqItemBankLoad(int aIndex, PMSG_REQ_ITEMBANK_LOAD* lpMsg, int iSize);	// FC:00 14003BC20
void GDReqItemBankSave(int aIndex, PMSG_REQ_ITEMBANK_SAVE* lpMsg, int iSize);	// FC:01 14003BD30

#endif
