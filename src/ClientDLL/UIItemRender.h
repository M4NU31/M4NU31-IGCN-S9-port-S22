//////////////////////////////////////////////////////////////////////
// UIItemRender.h
// S22 items drawn inside the windows of the main, dump IGC.dll 22.1.1.0 T4: object 10FDA0E0 (no RTTI, no vtable; the
// name describes its use). Constructor 10D756E0 (static init 10D15200).
//
// AddWindowCallback (10D761C0) replaces the render virtual (+0x20) of a window class of the main with
// WindowRenderHook (10D76250 -> RenderWindow 10D76330): the original render runs, then the callbacks of the class
// (at most 4, 32 classes) draw with the window as the current one. The items are objects of the main item manager
// (CreateItem 10D75A90, kept in a set); RenderItem (10D76440) fits the item model in a rectangle of the window
// (FitItem 10D75D10, 0x149AA22 of the main) and reports the mouse over it, SetScissor (10D76790) clips to a
// rectangle of the window until the render ends, and the tooltip of the main is closed when the item under it
// leaves (RenderWindow / FrameTick 10D762B0, called by the UI render of CMainPatch).
//
// The DLL windows draw items by type (UIItemModel of UIItemBank): GetCachedItem (10D75ED0, 10D75940) creates and keeps an
// item per type / level, RenderItem2D (10D765E0) draws it on the screen between Begin2D / End2D (10D75830 / 10D75BC0) and
// shows the tooltip of the main for it. Lua item handles release through10D75AF0;
// main-window callbacks use10D761A0 and retain main ownership.
#ifndef UIITEMRENDER_H
#define UIITEMRENDER_H

#include <unordered_set>
#include <map>

#define MAX_UI_ITEM_WINDOW			32			// dump 10D761DF
#define MAX_UI_ITEM_CALLBACK		4			// dump 10D76231
#define UI_ITEM_RENDER_SLOT			0x20		// dump 10D761C8: offset of the render virtual in the vtable
#define UI_ITEM_SLOT_SCALE			0.125f		// dump 10E8B2E0: size of an inventory slot unit
#define UI_ITEM_FIT_SCALE			0.9f		// dump 10E8B2E4

#define MAIN_INTERFACE				0x0080C1A5	// returns the interface object of the main
#define MAIN_ITEM_MANAGER			0x006B91A5	// thiscall (interface)
#define MAIN_ITEM_CREATE			0x00C8DE75	// thiscall (manager, BYTE data[16]) -> item
#define MAIN_TOOLTIP_WINDOW			0x00728EA3	// thiscall (interface): tooltip window (+0x8C owner, +0x90 item)
#define MAIN_TOOLTIP_HIDE			0x008E5AB0	// thiscall (tooltip window)
#define MAIN_SCALE_X				0x006A38B2	// float thiscall (interface)
#define MAIN_SCALE_Y				0x006A38A0	// float thiscall (interface)
#define MAIN_WINDOW_X				0x007F5C5F	// float thiscall (window)
#define MAIN_WINDOW_Y				0x007F5D57	// float thiscall (window)
#define MAIN_WINDOW_SCALE			0x00807212	// float thiscall (window)
#define MAIN_ITEM_RENDER			0x0149AA22	// cdecl, 16 arguments (item, x, y, w, h, ...)
#define MAIN_ITEM_ATTRIBUTE_GET		0x00A40DCD	// returns the item attribute object
#define MAIN_ITEM_ATTRIBUTE_FIND	0x00A41F71	// thiscall (object, type) -> attribute (+0x25A width, +0x25B height)
#define MAIN_ITEM_MODEL				0x00EBF040	// thiscall (0x732EA98, type) -> model (+0x14 scale)
#define MAIN_SCREEN_HEIGHT			0x0205E608	// int
#define MAIN_MOUSE_X				0x0C138FE0	// int
#define MAIN_MOUSE_Y				0x0C138FE4	// int
#define MAIN_ITEM_CREATE_TYPE		0x00C8E085	// thiscall (manager, category, index, level << 3, durability, 4 x 0, BYTE[5], BYTE[3])
#define MAIN_ITEM_DELETE			0x008B9417	// thiscall (item, 1)
#define MAIN_TOOLTIP_VISIBLE		0x007F5E4F	// bool thiscall (tooltip window)
#define MAIN_TOOLTIP_PREPARE		0x009FC7FB	// cdecl (item, -1, -1)
#define MAIN_TOOLTIP_SHOW			0x00A466F0	// cdecl (item, 0, x, y, width, height, -1, 0, 0, 0)
#define MAIN_UI_INPUT_OBJECT		0x0069C20A	// thiscall (interface)
#define MAIN_UI_INPUT_BUSY			0x00967446	// thiscall (input object), non zero while a main window takes the input
#define MAIN_SCREEN_WIDTH			0x0205E604	// int
#define MAIN_2D_BEGIN1				0x0162E29F	// cdecl, the GL state calls of 10D75830 / 10D75BC0 (names not recovered)
#define MAIN_2D_BEGIN2				0x0162E1F9
#define MAIN_2D_BEGIN3				0x0162811C	// cdecl (0x0C138E1C)
#define MAIN_2D_BEGIN3_ARG			0x0C138E1C
#define MAIN_2D_BEGIN4				0x01628292
#define MAIN_2D_BEGIN5				0x0162831E
#define MAIN_2D_END1				0x016292F6
#define MAIN_2D_END2				0x0162E2C4
#define MAIN_2D_END3				0x0162E24C
#define MAIN_2D_END4				0x016282B5
#define UI_ITEM_MAX_CATEGORY		20			// dump 10D75971
#define UI_ITEM_MAX_INDEX			0x1FF		// dump 10D7597A
#define UI_ITEM_MAX_LEVEL			15			// dump 10D75986
#define UI_ITEM_ORTHO_NEAR			20.0		// dump 10E8B2F0
#define UI_ITEM_ORTHO_FAR			2000.0		// dump 10E8B2F8

// window class (dump 0x1C bytes at +0x28)
struct UI_ITEM_WINDOW
{
	DWORD dwVtable;								// +0x00 vtable of the class
	DWORD dwRender;								// +0x04 original render virtual (bool thiscall)
	DWORD dwCallback[MAX_UI_ITEM_CALLBACK];		// +0x08 void cdecl (window, bool rendered)
	int iCallbackCount;							// +0x18
};

typedef void (__cdecl* tUIItemCallback)(BYTE* lpWindow, bool bRendered);

// Main interface's list node, traversed by sub_10D760A0. Payload is a main
// window pointer, not a DLL CNewUIObj. The circular sentinel has no payload use.
struct UI_ITEM_MAIN_WINDOW_LINK
{
	UI_ITEM_MAIN_WINDOW_LINK* lpNext;
	UI_ITEM_MAIN_WINDOW_LINK* lpPrevious;
	BYTE* lpWindow;
};

class CUIItemRender
{
public:
	CUIItemRender();		// dump 10D756E0

	BYTE* CreateItem(BYTE* lpData);					// dump 10D75A90
	void ReleaseItem(BYTE* lpItem);				// dump10D75AF0, only items owned by this renderer.
	void AddWindowCallback(DWORD dwSlot, DWORD dwCallback);	// dump 10D761C0
	void AddWindowCallback(BYTE* lpWindow, DWORD dwCallback);	// dump10D761A0
	std::vector<BYTE*> GetGameWindows();			// dump10D760A0
	const char* GetWindowName(BYTE* lpWindow);		// dump10D76080
	BYTE* FindGameWindow(const char* lpszName);		// dump10D75C40
	UI_ITEM_WINDOW* GetWindowEntry(DWORD dwVtable);	// dump 10D75C10
	BYTE* GetTooltipItem(BYTE* lpWindow);			// dump 10D76000
	void HideTooltip();								// dump 10D76180
	void FrameTick(bool bRender);					// dump 10D762B0
	void SetScissor(float fX, float fY, float fWidth, float fHeight);	// dump 10D76790
	void ToScreen(float* lpX, float* lpY, float* lpWidth, float* lpHeight);	// dump 10D768F0
	bool RenderItem(BYTE* lpItem, float fX, float fY, float fWidth, float fHeight, bool bTooltip, float fScale);	// dump 10D76440
	BYTE* CreateItemByType(int iCategory, int iIndex, int iLevel);	// dump 10D75940
	BYTE* GetCachedItem(int iCategory, int iIndex, int iLevel);	// dump 10D75ED0
	bool RenderItem2D(BYTE* lpItem, float fX, float fY, float fWidth, float fHeight, bool bTooltip, float fScale);	// dump 10D765E0

	static void Begin2D();							// dump 10D75830
	static void End2D();							// dump 10D75BC0

	static bool __stdcall RenderWindow(BYTE* lpWindow);	// dump 10D76330 (thiscall on 10FDA0E0 in the dump)
	static bool IsMouseIn(float fX, float fY, float fWidth, float fHeight);	// dump 10D76260
	static bool FitItem(BYTE* lpItem, float fScale, float* lpX, float* lpY, float* lpWidth, float* lpHeight, float* lpModelScale);	// dump 10D75D10

	std::unordered_set<BYTE*> m_Item;				// +0x000 items created by CreateItem
	std::map<int, BYTE*> m_ItemCache;				// +0x020 GetCachedItem: ((category << 9) + index) << 4 + level
	UI_ITEM_WINDOW m_Window[MAX_UI_ITEM_WINDOW];	// +0x028
	int m_iWindowCount;								// +0x3A8
	BYTE* m_lpWindow;								// +0x3AC window of the current render
	BYTE* m_lpTooltipItem;							// +0x3B0 item of the tooltip in that window
	bool m_bTooltipHover;							// +0x3B4 the mouse is over that item
	bool m_bScissor;								// +0x3B5 scissor pushed
	float m_fScissor[4];							// +0x3B8 x, y, width, height on the screen
	bool m_bTooltipRender;							// +0x3C8 an item was drawn by RenderItem2D
	bool m_bTooltipShown;							// +0x3C9 the tooltip of the main shows that item
};

extern CUIItemRender gUIItemRender;	// dump 10FDA0E0
#endif
