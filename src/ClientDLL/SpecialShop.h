//////////////////////////////////////////////////////////////////////
// SpecialShop.h
// S22 special pass tab of the shop window of the main, dump IGC.dll 22.1.1.0 T4: object 10F98C38 (no RTTI; the name
// comes from its Lua events "onSpecialShopSlots" / "SpecialPassTabMC").
//
// Init (10D34AC0): the Lua event virtual of the window class (vtable 0x1D38E2C + 0x54, ChangeAddress 0x1D38E80 ->
// OnLuaEvent 10D349A0) and the render callback of that class in CUIItemRender (0x1D38E4C -> 10D34AF0).
// - "onClickPurchaseBtn" (event flag 1): 0x97C09F(1, count) when the Lua number is > 0.
// - "onSpecialShopSlots" (event flag 1): ParseSlots (10D34C10) of the Lua string: "n[,x,y,w,h]{,id,x,y,w,h}" (n = 2 sets
//   the clip area, up to 10 slots).
// - other events: the original virtual 0x97AE63, and "onClickSpecialTab" updates the texts (UpdateTexts 10D34E40,
//   texts of the main in UTF-8 and the points per ticket).
// Packets (CMainPatch post protocol 10D7CC40): C2 31:1C (10D34B20) item list (16 bytes per item, only the first list,
// at most 40), C1 34:0C (10D34BA0) ids of the items by type, C1 34:10 (10D34DB0) points per ticket.
// The render callback draws the items of the slots (CUIItemRender::RenderItem) inside the clip area.
//
// C1 FA:A1 btSeasonPassSpecialShop sets the tab state +0x228 and clears +0x229 (10D34FF0).
#ifndef SPECIALSHOP_H
#define SPECIALSHOP_H

#include "protocol.h"

#define MAX_SPECIAL_SHOP_ITEM		40			// dump 10D34B50
#define MAX_SPECIAL_SHOP_SLOT		10			// dump 10D34CD0
#define SPECIAL_SHOP_ITEM_SIZE		16			// dump 10D34B86: item data of C2 31:1C

#define MAIN_SHOP_EVENT_SLOT		0x01D38E80	// Lua event virtual of the window class (vtable 0x1D38E2C + 0x54)
#define MAIN_SHOP_RENDER_SLOT		0x01D38E4C	// render virtual of the same class (vtable + 0x20)
#define MAIN_SHOP_EVENT				0x0097AE63	// original Lua event virtual (thiscall, 4 arguments)
#define MAIN_SHOP_PURCHASE			0x0097C09F	// cdecl (1, count)
#define MAIN_SHOP_SCRIPT			0x008E7404	// thiscall (interface) -> script of the shop window
#define MAIN_SCRIPT_VISIBLE			0x007F5E4F	// bool thiscall (script)
#define MAIN_LUA_NUMBER				0x007F808E	// double thiscall (Lua value)

struct SPECIAL_SHOP_ITEM	// dump 8 bytes at +0x000
{
	int iId;			// +0 C1 34:0C value of the type, -1 until then
	BYTE* lpItem;		// +4 CUIItemRender::CreateItem
};

struct SPECIAL_SHOP_SLOT	// dump 0x14 bytes at +0x144
{
	int iId;			// +0x00 id of the item drawn in the slot
	float fX;			// +0x04 window coordinates
	float fY;
	float fWidth;
	float fHeight;
};

class CSpecialShop
{
public:
	CSpecialShop();

	void Init();										// dump 10D34AC0
	void SetTabEnabled(BYTE btValue) { this->m_btTabEnabled = btValue; this->m_bTabShown = false; }	// dump 10D34FF0
	void GCItemListRecv(BYTE* lpMsg, int iSize);		// dump 10D34B20 (C2 31:1C)
	void GCItemIdRecv(BYTE* lpMsg, int iSize);			// dump 10D34BA0 (C1 34:0C)
	void GCPointRecv(BYTE* lpMsg, int iSize);			// dump 10D34DB0 (C1 34:10)
	void ParseSlots(const char* lpszText);				// dump 10D34C10
	BYTE* FindItem(int iId);							// dump 10D34950
	void SetTabState(BYTE* lpScript, bool bRendered);	// dump 10D35010
	void RenderItems();									// dump 10D34DD0
	void UpdateTexts();									// dump 10D34E40

	static void __stdcall OnLuaEvent(BYTE* lpWindow, int iValue, const char* lpszEvent, BYTE* lpLuaValue, int iFlag);	// dump 10D349A0
	static void __cdecl OnWindowRender(BYTE* lpWindow, bool bRendered);	// dump 10D34AF0
	static const char* GetLuaString(BYTE* lpLuaValue);	// dump 10D34980

	SPECIAL_SHOP_ITEM m_Item[MAX_SPECIAL_SHOP_ITEM];	// +0x000
	int m_iItemCount;									// +0x140
	SPECIAL_SHOP_SLOT m_Slot[MAX_SPECIAL_SHOP_SLOT];	// +0x144
	int m_iSlotCount;									// +0x20C
	bool m_bArea;										// +0x210 clip area set by ParseSlots
	float m_fArea[4];									// +0x214 x, y, width, height
	int m_iPointPerTicket;								// +0x224 C1 34:10
	BYTE m_btTabEnabled;								// +0x228 C1 FA:A1 btSeasonPassSpecialShop (10D34FF0)
	bool m_bTabShown;									// +0x229
};

extern CSpecialShop gSpecialShop;	// dump 10F98C38
#endif
