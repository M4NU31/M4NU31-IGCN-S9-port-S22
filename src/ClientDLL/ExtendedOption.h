//////////////////////////////////////////////////////////////////////
// ExtendedOption.h
// S22 extended item options sent by the GS, dump IGC.dll 22.1.1.0 T4: object 10F98B70 (no RTTI; the class name is
// taken from the GS counterpart ExtendedOptionSystem). Constructor 10D31540, destructor 10D316E0.
//
// C2 FA:C2 (10D31750, GS ExtendedOptionSystem) stores the options of every item of a window by the key of the item
// (serial +0x64, or 0xE0000000 | equipment slot), at most 10 per item. AddLines (10D31BC0, called by
// CItemExt::ApplyTooltipOptions 10D752F0) adds them as tooltip lines of CItemStaticOption (color 10D3DC60, text
// 10D3DC80). Init (10D31A90) hooks the entry of 0xC8ED90 (10D31990): when an item leaves the list of its owner and no
// other item of the list has its serial, the entry of the serial is erased (10D31AE0).
// The buff fields of the entries (+0x0C..+0x1C) are stored but not read by the DLL.
#ifndef EXTENDEDOPTION_H
#define EXTENDEDOPTION_H

#include "protocol.h"
#include <unordered_map>

#define MAX_EXTENDED_OPTION				10			// dump 10D317AD: entries kept per item
#define EXTENDED_OPTION_SLOT_KEY		0xE0000000	// dump 10D31AC5: key of an equipped item (| slot)
#define EXTENDED_OPTION_MAX_SLOT		0x0E		// dump 10D319F2: highest equipment slot of a key

#define MAIN_ITEM_REMOVE				0x00C8ED90	// entry of the main function hooked by Init (thiscall, item)
#define MAIN_ITEM_REMOVE_NEXT			0x00C8ED96	// dump 10EDF8C8
#define MAIN_INVENTORY_OBJECT			0x0080C1A5	// returns the object of the inventory windows
#define MAIN_INVENTORY_WINDOW			0x00807200	// thiscall (object): window with the containers +0xA4 / +0xA8
#define MAIN_INVENTORY_GET				0x0069C042	// thiscall (object, pos - 12), caller cleans the argument
#define MAIN_WAREHOUSE_GET				0x008071EE	// thiscall (object, pos), caller cleans, pos < 0x78
#define MAIN_WAREHOUSE_GET2				0x0096799A	// thiscall (object, pos - 0x78), caller cleans, pos >= 0x78

enum eExtendedOptionWindow
{
	EXTENDED_OPTION_WINDOW_INVENTORY = 0,	// GS PMSG_EXTENDED_OPTION_LIST btWindow
	EXTENDED_OPTION_WINDOW_TRADE = 1,		// own trade box: container +0xA8 of the window
	EXTENDED_OPTION_WINDOW_WAREHOUSE = 2,
	EXTENDED_OPTION_WINDOW_TRADE_TARGET = 30,	// trade box of the partner (GS GCItemMoveResultSend): container +0xA4
};

#pragma pack(1)
struct PMSG_EXTENDED_OPTION_LIST_RECV	// C2 FA:C2 GS -> client (GS PMSG_EXTENDED_OPTION_LIST), 8 bytes + items
{
	PWMSG_HEAD2 h;
	WORD wItemCount;	// +5
	BYTE btWindow;		// +7 eExtendedOptionWindow
};

struct PMSG_EXTENDED_OPTION_ITEM	// 2 bytes, followed by btCount entries
{
	BYTE btPos;			// +0 position of the item in the window
	BYTE btCount;		// +1 entries (the client keeps MAX_EXTENDED_OPTION)
};

struct PMSG_EXTENDED_OPTION_ENTRY	// 29 bytes (GS PMSG_EXTENDED_OPTION_ENTRY)
{
	DWORD dwOptionId;			// +0x00 the low byte selects the CItemStaticOption text / color
	float fValue;				// +0x04 truncated for the text
	float fProbability;			// +0x08 truncated for the text
	DWORD dwBuffIndex;			// +0x0C
	DWORD dwBuffValue;			// +0x10
	BYTE btBuffEffectType;		// +0x14
	DWORD dwBuffProbability;	// +0x15
	DWORD dwBuffDuration;		// +0x19
};

// value of the map (dump node 0x130 = 0x0C + 0x124)
struct EXTENDED_OPTION_INFO
{
	bool bValid;		// +0x00 set by C2 FA:C2
	BYTE btCount;		// +0x01
	PMSG_EXTENDED_OPTION_ENTRY Entry[MAX_EXTENDED_OPTION];	// +0x02
};
#pragma pack()

static_assert(sizeof(PMSG_EXTENDED_OPTION_LIST_RECV) == 8, "PMSG_EXTENDED_OPTION_LIST_RECV must be 8 bytes");
static_assert(sizeof(PMSG_EXTENDED_OPTION_ITEM) == 2, "PMSG_EXTENDED_OPTION_ITEM must be 2 bytes");
static_assert(sizeof(PMSG_EXTENDED_OPTION_ENTRY) == 0x1D, "PMSG_EXTENDED_OPTION_ENTRY must be 29 bytes");
static_assert(sizeof(EXTENDED_OPTION_INFO) == 0x124, "EXTENDED_OPTION_INFO must be 0x124 bytes");

class CExtendedOption
{
public:
	CExtendedOption();		// dump 10D31540
	~CExtendedOption();		// dump 10D316E0

	void Init();			// dump 10D31A90
	void GCExtendedOptionListRecv(PMSG_EXTENDED_OPTION_LIST_RECV* lpMsg, int iSize);	// dump 10D31750
	void AddLines(BYTE* lpItem);				// dump 10D31BC0
	EXTENDED_OPTION_INFO* Find(BYTE* lpItem);	// dump 10D316F0
	DWORD GetSlotKey(BYTE btPos, BYTE btWindow);	// dump 10D319B0
	bool IsEnabled() { return this->m_bEnabled; }	// +0x00, read by 10D752F0

	static DWORD GetItemKey(BYTE* lpItem);		// dump 10D31AB0
	static void __stdcall RemoveItem(BYTE* lpOwner, BYTE* lpItem);	// dump 10D31AE0

private:
	static BYTE* GetInventoryItem(int iPos);	// dump 10D318B0
	static BYTE* GetWarehouseItem(int iPos);	// dump 10D31940
	static BYTE* GetContainer(int iOffset);		// dump 10D31910
	static DWORD GetContainerKey(BYTE* lpContainer, int iPos);	// dump 10D31D60
	static BYTE* GetObjectItem(BYTE* lpObject, int iPos);		// dump 10D318F0

	bool m_bEnabled;											// +0x00 set by C2 FA:C2
	std::unordered_map<DWORD, EXTENDED_OPTION_INFO> m_Option;	// +0x04 key of the item
};

extern CExtendedOption gExtendedOption;	// dump 10F98B70
#endif
