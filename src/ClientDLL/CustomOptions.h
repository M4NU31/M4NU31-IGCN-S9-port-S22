#ifndef CUSTOMOPTIONS_H
#define CUSTOMOPTIONS_H

#include "protocol.h"

#define CUSTOM_OPTION_DATA_SIZE 10
#define CUSTOM_OPTION_INVENTORY_SIZE 239
#define CUSTOM_OPTION_TRADE_SIZE 32
#define CUSTOM_OPTION_WINDOW2_SIZE 32
#define CUSTOM_OPTION_WINDOW5_SIZE 15

#pragma pack(push, 1)
// CCustomOptions cache, IGC_dump.dll sub_10D2DD40 / sub_10D2E100.
// The ten bytes are the GS CItem+270..279 payload. Keep it opaque until its
// generation and gameplay consumers are established; it is not a socket array.
struct CUSTOM_ITEM_OPTION_DATA
{
	BYTE btOptionData[CUSTOM_OPTION_DATA_SIZE];
	WORD wItemType;
};

// GS -> DLL; C4 is delivered here as C2 after decryption.
struct PMSG_CUSTOM_OPTION_LIST_RECV
{
	PWMSG_HEAD2 header;	// C2:FA:C0
	BYTE btCount;
	BYTE btUnused;
};

struct PMSG_CUSTOM_OPTION_ITEM_RECV
{
	BYTE btPosition;
	BYTE btOptionData[CUSTOM_OPTION_DATA_SIZE];
	BYTE btUnused;
	WORD wItemType;
};

struct PMSG_CUSTOM_OPTION_MOVE_RECV
{
	PBMSG_HEAD2 header;	// C1:FA:C1
	BYTE btSourcePosition;
	BYTE btTargetPosition;
	BYTE btSourceWindow;	// 0 inventory, 1 trade in the handled native paths.
	BYTE btTargetWindow;
};
#pragma pack(pop)

// Original RTTI CCustomOptions, vtable 10E85C64, instance 10F92BE0.
// Only the cache/packet paths below are reconstructed. No tooltip or bonus
// callback is invented for the additional native configuration containers.
class CCustomOptions
{
public:
	CCustomOptions();
	virtual ~CCustomOptions();

	void GCOptionListRecv(const PMSG_CUSTOM_OPTION_LIST_RECV* lpMsg, int iSize);
	void GCItemMoveRecv(const PMSG_CUSTOM_OPTION_MOVE_RECV* lpMsg, int iSize);
	void Clear(int iPosition, BYTE btWindow);

private:
	CUSTOM_ITEM_OPTION_DATA* GetEntry(int iPosition, BYTE btWindow);
	CUSTOM_ITEM_OPTION_DATA m_Inventory[CUSTOM_OPTION_INVENTORY_SIZE];
	CUSTOM_ITEM_OPTION_DATA m_Trade[CUSTOM_OPTION_TRADE_SIZE];
	CUSTOM_ITEM_OPTION_DATA m_CacheWindow2[CUSTOM_OPTION_WINDOW2_SIZE];	// Native +0xCB8, selector 2; role unidentified.
	CUSTOM_ITEM_OPTION_DATA m_CacheWindow5[CUSTOM_OPTION_WINDOW5_SIZE];	// Native +0xE38, selector 5; role unidentified.
};

extern CCustomOptions gCustomOptions;

#endif
