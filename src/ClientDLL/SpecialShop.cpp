//////////////////////////////////////////////////////////////////////
// SpecialShop.cpp
#include "stdafx.h"
#include "SpecialShop.h"
#include "UIItemRender.h"
#include "HookManager.h"
#include "Language.h"
#include "CharacterSelect.h"
#include <climits>
#include <cfloat>

CSpecialShop gSpecialShop;

typedef BYTE* (__cdecl* tShopGetObject)();
typedef BYTE* (__thiscall* tShopGetChild)(BYTE* lpObject);
typedef BYTE (__thiscall* tShopCheck)(BYTE* lpObject);
typedef double (__thiscall* tShopLuaNumber)(BYTE* lpValue);
typedef void (__cdecl* tShopPurchase)(int iValue, int iCount);
typedef void (__thiscall* tShopEvent)(BYTE* lpWindow, int iValue, const char* lpszEvent, BYTE* lpLuaValue, int iFlag);
typedef int (__cdecl* tShopLua)(BYTE* lpScript, const char* lpszFunction, const char* lpszFormat, ...);

static DWORD g_dwOnLuaEvent = (DWORD)&CSpecialShop::OnLuaEvent;

// dump 10D349A0 entry (virtual, this = window, 4 arguments): the window goes first to OnLuaEvent (stdcall)
static void __declspec(naked) LuaEventHook()
{
	__asm
	{
		POP EAX;
		PUSH ECX;
		PUSH EAX;
		JMP DWORD PTR DS:[g_dwOnLuaEvent];
	}
}

CSpecialShop::CSpecialShop()
{
	memset(this->m_Item, 0, sizeof(this->m_Item));
	memset(this->m_Slot, 0, sizeof(this->m_Slot));

	this->m_iItemCount = 0;
	this->m_iSlotCount = 0;
	this->m_bArea = false;
	memset(this->m_fArea, 0, sizeof(this->m_fArea));
	this->m_iPointPerTicket = 0;
	this->m_btTabEnabled = 0;
	this->m_bTabShown = false;
}

// dump 10D34AC0
void CSpecialShop::Init()
{
	ChangeAddress(MAIN_SHOP_EVENT_SLOT, (DWORD)&LuaEventHook);

	gUIItemRender.AddWindowCallback(MAIN_SHOP_RENDER_SLOT, (DWORD)&CSpecialShop::OnWindowRender);
}

// dump 10D34B20: only while the list is empty; count +5, items of 16 bytes from +8
void CSpecialShop::GCItemListRecv(BYTE* lpMsg, int iSize)
{
	if (this->m_iItemCount > 0 || lpMsg == NULL || iSize < 8)
	{
		return;
	}

	int iCount = lpMsg[5];

	if (iCount * SPECIAL_SHOP_ITEM_SIZE + 8 > iSize)
	{
		return;
	}

	for (int i = 0; i < iCount && this->m_iItemCount < MAX_SPECIAL_SHOP_ITEM; i++)
	{
		BYTE* lpItem = gUIItemRender.CreateItem(lpMsg + 8 + i * SPECIAL_SHOP_ITEM_SIZE);

		if (lpItem == NULL)
		{
			continue;
		}

		this->m_Item[this->m_iItemCount].iId = -1;
		this->m_Item[this->m_iItemCount].lpItem = lpItem;
		this->m_iItemCount++;
	}
}

// dump 10D34BA0: count +4, records of 6 bytes from +5 {short type, WORD id}; every item of the type takes the id
void CSpecialShop::GCItemIdRecv(BYTE* lpMsg, int iSize)
{
	if (lpMsg == NULL || iSize < 5)
	{
		return;
	}

	int iCount = lpMsg[4];

	if (iCount * 6 + 5 > iSize)
	{
		return;
	}

	for (int i = 0; i < iCount; i++)
	{
		BYTE* lpData = lpMsg + 5 + i * 6;
		int iType = *(short*)lpData;
		WORD wId = *(WORD*)(lpData + 2);

		for (int n = 0; n < this->m_iItemCount; n++)
		{
			if (*(int*)(this->m_Item[n].lpItem + 0x10) == iType)
			{
				this->m_Item[n].iId = wId;
			}
		}
	}
}

// dump 10D34DB0: points per ticket +8
void CSpecialShop::GCPointRecv(BYTE* lpMsg, int iSize)
{
	if (lpMsg == NULL || iSize < 0x0C)
	{
		return;
	}

	this->m_iPointPerTicket = *(int*)(lpMsg + 8);

	this->UpdateTexts();
}

// Local parser guard: consume one comma-prefixed finite float-domain number.
static bool ReadShopNumber(char*& lpszEnd, double& dValue)
{
	if (*lpszEnd != ',')
	{
		return false;
	}

	const char* lpszStart = lpszEnd + 1;
	char* lpszNext = NULL;
	double dNumber = strtod(lpszStart, &lpszNext);

	// This also rejects NaN and infinities before any float/int conversion.
	if (lpszNext == lpszStart || !(dNumber >= -FLT_MAX && dNumber <= FLT_MAX))
	{
		return false;
	}

	lpszEnd = lpszNext;
	dValue = dNumber;
	return true;
}

// dump 10D34C10; malformed numeric groups do not publish a partial slot/area.
void CSpecialShop::ParseSlots(const char* lpszText)
{
	this->m_iSlotCount = 0;
	this->m_bArea = false;

	if (lpszText == NULL)
	{
		return;
	}

	char* lpszEnd = NULL;
	int iMode = strtol(lpszText, &lpszEnd, 10);

	if (iMode == 0)
	{
		return;
	}

	if (iMode == 2)
	{
		double dArea[4];

		for (int n = 0; n < 4; n++)
		{
			if (ReadShopNumber(lpszEnd, dArea[n]) == false)
			{
				return;
			}
		}

		for (int n = 0; n < 4; n++)
		{
			this->m_fArea[n] = (float)dArea[n];
		}

		this->m_bArea = true;
	}

	while (*lpszEnd == ',' && this->m_iSlotCount < MAX_SPECIAL_SHOP_SLOT)
	{
		double dSlot[5];

		for (int n = 0; n < 5; n++)
		{
			if (ReadShopNumber(lpszEnd, dSlot[n]) == false)
			{
				return;
			}
		}

		// Truncation must produce an int; preserve the original fractional IDs.
		if (!(dSlot[0] > (double)INT_MIN - 1.0 && dSlot[0] < (double)INT_MAX + 1.0))
		{
			return;
		}

		SPECIAL_SHOP_SLOT* lpSlot = &this->m_Slot[this->m_iSlotCount];
		lpSlot->iId = (int)dSlot[0];
		lpSlot->fX = (float)dSlot[1];
		lpSlot->fY = (float)dSlot[2];
		lpSlot->fWidth = (float)dSlot[3];
		lpSlot->fHeight = (float)dSlot[4];
		this->m_iSlotCount++;
	}
}

// dump 10D34950
BYTE* CSpecialShop::FindItem(int iId)
{
	for (int i = 0; i < this->m_iItemCount; i++)
	{
		if (this->m_Item[i].iId == iId)
		{
			return this->m_Item[i].lpItem;
		}
	}

	return NULL;
}

// dump 10D35010: Lua SetTabEnabled the first time the window renders
void CSpecialShop::SetTabState(BYTE* lpScript, bool bRendered)
{
	if (bRendered == true && this->m_bTabShown == false)
	{
		((tShopLua)MAIN_LUA_CALL)(lpScript, "SpecialPassTabMC.SetTabEnabled", "%b", this->m_btTabEnabled);
	}

	this->m_bTabShown = bRendered;
}

// dump 10D34DD0
void CSpecialShop::RenderItems()
{
	if (this->m_bArea == true)
	{
		gUIItemRender.SetScissor(this->m_fArea[0], this->m_fArea[1], this->m_fArea[2], this->m_fArea[3]);
	}

	for (int i = 0; i < this->m_iSlotCount; i++)
	{
		SPECIAL_SHOP_SLOT* lpSlot = &this->m_Slot[i];

		gUIItemRender.RenderItem(this->FindItem(lpSlot->iId), lpSlot->fX, lpSlot->fY, lpSlot->fWidth, lpSlot->fHeight, true, 1.0f);
	}
}

// dump 10D34E40: texts of the tab when the shop window is visible
void CSpecialShop::UpdateTexts()
{
	BYTE* lpScript = ((tShopGetChild)MAIN_SHOP_SCRIPT)(((tShopGetObject)0x0080C1A5)());

	if (lpScript == NULL || ((tShopCheck)MAIN_SCRIPT_VISIBLE)(lpScript) == 0)
	{
		return;
	}

	((tShopLua)MAIN_LUA_CALL)(lpScript, "SpecialPassTabMC.SetPointPerTicket", "%d", this->m_iPointPerTicket);
	((tShopLua)MAIN_LUA_CALL)(lpScript, "SpecialPassTabMC.SetExchangeText", "%s", CLanguage::GetMainTextUtf8(0x1822).c_str());
	((tShopLua)MAIN_LUA_CALL)(lpScript, "SpecialPassTabMC.SetGainText", "%s", CLanguage::GetMainTextUtf8(0x1824).c_str());

	std::string Text1 = CLanguage::GetMainTextUtf8(0xCE3);
	std::string Text2 = CLanguage::GetTextUtf8(((char*(__thiscall*)(void*, int))MAIN_GLOBAL_TEXT)((void*)MAIN_GLOBAL_TEXT_OBJECT, 0x91B));
	std::string Text3 = CLanguage::GetMainTextUtf8(0x44C);

	((tShopLua)MAIN_LUA_CALL)(lpScript, "SpecialPassTabMC.SetConfirmTexts", "%s %s %s", Text3.c_str(), Text2.c_str(), Text1.c_str());
}

// dump 10D349A0
void __stdcall CSpecialShop::OnLuaEvent(BYTE* lpWindow, int iValue, const char* lpszEvent, BYTE* lpLuaValue, int iFlag)
{
	if (iFlag == 1)
	{
		if (strcmp(lpszEvent, "onClickPurchaseBtn") == 0)
		{
			double dCount = ((tShopLuaNumber)MAIN_LUA_NUMBER)(lpLuaValue);

			if (dCount >= 1.0 && dCount < (double)INT_MAX + 1.0)
			{
				((tShopPurchase)MAIN_SHOP_PURCHASE)(1, (int)dCount);
			}

			return;
		}

		if (strcmp(lpszEvent, "onSpecialShopSlots") == 0)
		{
			gSpecialShop.ParseSlots(CSpecialShop::GetLuaString(lpLuaValue));
			return;
		}
	}

	((tShopEvent)MAIN_SHOP_EVENT)(lpWindow, iValue, lpszEvent, lpLuaValue, iFlag);

	if (strcmp(lpszEvent, "onClickSpecialTab") == 0)
	{
		gSpecialShop.UpdateTexts();
	}
}

// dump 10D34AF0 (render callback of CUIItemRender)
void __cdecl CSpecialShop::OnWindowRender(BYTE* lpWindow, bool bRendered)
{
	gSpecialShop.SetTabState(lpWindow, bRendered);

	if (bRendered == true)
	{
		gSpecialShop.RenderItems();
	}
}

// dump 10D34980: string of a Lua value (type 4), NULL for the others
const char* CSpecialShop::GetLuaString(BYTE* lpLuaValue)
{
	DWORD dwType = *(DWORD*)(lpLuaValue + 4);

	if ((dwType & 0x8F) != 4)
	{
		return NULL;
	}

	BYTE* lpValue = *(BYTE**)(lpLuaValue + 8);

	if ((dwType & 0x40) != 0)
	{
		lpValue = *(BYTE**)lpValue;
	}

	return (const char*)lpValue;
}
