//////////////////////////////////////////////////////////////////////
// UIItemRender.cpp
#include "stdafx.h"
#include "UIItemRender.h"
#include "UIRender.h"
#include <climits>
#include "HookManager.h"
#include <gl\gl.h>

CUIItemRender gUIItemRender;

typedef BYTE* (__cdecl* tUIGetObject)();
typedef BYTE* (__thiscall* tUIGetChild)(BYTE* lpObject);
typedef BYTE* (__thiscall* tUIItemCreate)(BYTE* lpManager, BYTE* lpData);
typedef void (__thiscall* tUIObjectCall)(BYTE* lpObject);
typedef bool (__thiscall* tUIWindowRender)(BYTE* lpWindow);
typedef float (__thiscall* tUIGetFloat)(BYTE* lpObject);
typedef BYTE* (__thiscall* tUIGetByType)(BYTE* lpObject, int iType);
typedef BYTE* (__thiscall* tUIGetByIndex)(BYTE* lpObject, int iIndex);
typedef BYTE* (__thiscall* tUIItemCreateType)(BYTE* lpManager, int iCategory, int iIndex, int iLevel, int iDurability, int iValue5, int iValue6, int iValue7, int iValue8, BYTE* lpData1, BYTE* lpData2);
typedef void (__thiscall* tUIItemDelete)(BYTE* lpItem, int iFlag);
typedef bool (__thiscall* tUIObjectBool)(BYTE* lpObject);
typedef int (__thiscall* tUIObjectInt)(BYTE* lpObject);
typedef void (__cdecl* tUITooltipPrepare)(BYTE* lpItem, int iValue1, int iValue2);
typedef void (__cdecl* tUITooltipShow)(BYTE* lpItem, int iValue1, int iX, int iY, int iWidth, int iHeight, int iValue6, int iValue7, int iValue8, int iValue9);
typedef void (__cdecl* tUIGLCall)();
typedef void (__cdecl* tUIGLCallArg)(DWORD dwArg);
typedef void (__cdecl* tUIItemRenderMain)(BYTE* lpItem, float fX, float fY, float fWidth, float fHeight, int iValue6, int iValue7, int iNoTooltip, int iValue9, BYTE* lpWindow, int iValue11, float fModelScale, int iValue13, int iValue14, int iValue15, int iValue16);

static DWORD g_dwRenderWindow = (DWORD)&CUIItemRender::RenderWindow;

// S22 IGC_dump.dll sub_10D75AF0: erase once, hide this item's tooltip and
// release it through the main item destructor. Foreign/null items are ignored.
void CUIItemRender::ReleaseItem(BYTE* lpItem)
{
	if (lpItem == NULL || this->m_Item.erase(lpItem) == 0)
	{
		return;
	}

	BYTE* lpInterface = ((tUIGetObject)MAIN_INTERFACE)();

	if (lpInterface != NULL)
	{
		BYTE* lpTooltip = ((tUIGetChild)MAIN_TOOLTIP_WINDOW)(lpInterface);

		if (lpTooltip != NULL && *(BYTE**)(lpTooltip + 0x90) == lpItem)
		{
			((tUIObjectCall)MAIN_TOOLTIP_HIDE)(lpTooltip);
		}
	}

	((tUIItemDelete)MAIN_ITEM_DELETE)(lpItem, 1);
}

// dump 10D76250: render virtual of the hooked window classes (this = window)
static void __declspec(naked) WindowRenderHook()
{
	__asm
	{
		PUSH ECX;
		CALL DWORD PTR DS:[g_dwRenderWindow];
		RETN;
	}
}

// dump 10D756E0
CUIItemRender::CUIItemRender()
{
	memset(this->m_Window, 0, sizeof(this->m_Window));

	this->m_iWindowCount = 0;
	this->m_lpWindow = NULL;
	this->m_lpTooltipItem = NULL;
	this->m_bTooltipHover = false;
	this->m_bScissor = false;
	memset(this->m_fScissor, 0, sizeof(this->m_fScissor));
	this->m_bTooltipRender = false;
	this->m_bTooltipShown = false;
}

// dump 10D75A90: item of the main item manager from its 16 data bytes
BYTE* CUIItemRender::CreateItem(BYTE* lpData)
{
	BYTE* lpInterface = ((tUIGetObject)MAIN_INTERFACE)();

	if (lpInterface == NULL)
	{
		return NULL;
	}

	BYTE* lpManager = ((tUIGetChild)MAIN_ITEM_MANAGER)(lpInterface);

	if (lpManager == NULL || lpData == NULL)
	{
		return NULL;
	}

	BYTE* lpItem = ((tUIItemCreate)MAIN_ITEM_CREATE)(lpManager, lpData);

	if (lpItem == NULL)
	{
		return NULL;
	}

	this->m_Item.insert(lpItem);

	return lpItem;
}

// dump 10D761C0: dwSlot = address of the render virtual (vtable + 0x20) of a window class of the main
void CUIItemRender::AddWindowCallback(DWORD dwSlot, DWORD dwCallback)
{
	DWORD dwVtable = dwSlot - UI_ITEM_RENDER_SLOT;
	UI_ITEM_WINDOW* lpInfo = this->GetWindowEntry(dwVtable);

	if (lpInfo == NULL)
	{
		if (this->m_iWindowCount >= MAX_UI_ITEM_WINDOW)
		{
			return;
		}

		lpInfo = &this->m_Window[this->m_iWindowCount];
		lpInfo->dwVtable = dwVtable;
		lpInfo->dwRender = *(DWORD*)dwSlot;
		lpInfo->iCallbackCount = 0;
		this->m_iWindowCount++;

		ChangeAddress(dwSlot, (DWORD)&WindowRenderHook);
	}

	for (int i = 0; i < lpInfo->iCallbackCount; i++)
	{
		if (lpInfo->dwCallback[i] == dwCallback)
		{
			return;
		}
	}

	if (lpInfo->iCallbackCount >= MAX_UI_ITEM_CALLBACK)
	{
		return;
	}

	lpInfo->dwCallback[lpInfo->iCallbackCount] = dwCallback;
	lpInfo->iCallbackCount++;
}

// dump 10D75C10
UI_ITEM_WINDOW* CUIItemRender::GetWindowEntry(DWORD dwVtable)
{
	for (int i = 0; i < this->m_iWindowCount; i++)
	{
		if (this->m_Window[i].dwVtable == dwVtable)
		{
			return &this->m_Window[i];
		}
	}

	return NULL;
}

// dump 10D76000: the item of the tooltip of the main when it belongs to lpWindow and to this renderer
BYTE* CUIItemRender::GetTooltipItem(BYTE* lpWindow)
{
	if (this->m_Item.empty() != false)
	{
		return NULL;
	}

	BYTE* lpTooltip = ((tUIGetChild)MAIN_TOOLTIP_WINDOW)(((tUIGetObject)MAIN_INTERFACE)());

	if (lpTooltip == NULL || *(BYTE**)(lpTooltip + 0x8C) != lpWindow)
	{
		return NULL;
	}

	BYTE* lpItem = *(BYTE**)(lpTooltip + 0x90);

	return (this->m_Item.count(lpItem) != 0) ? lpItem : NULL;
}

// dump 10D76180
void CUIItemRender::HideTooltip()
{
	((tUIObjectCall)MAIN_TOOLTIP_HIDE)(((tUIGetChild)MAIN_TOOLTIP_WINDOW)(((tUIGetObject)MAIN_INTERFACE)()));
}

// dump 10D762B0 (render of CMainPatch, after the UI pass)
void CUIItemRender::FrameTick(bool bRender)
{
	if (this->GetTooltipItem(NULL) != NULL && this->m_bTooltipRender == true)
	{
		if (this->m_bTooltipShown == false)
		{
			this->HideTooltip();

			this->m_bTooltipRender = false;
			this->m_bTooltipShown = false;
			return;
		}

		if (bRender == true)
		{
			BYTE* lpTooltip = ((tUIGetChild)MAIN_TOOLTIP_WINDOW)(((tUIGetObject)MAIN_INTERFACE)());

			glPushAttrib(0xFFFFF);
			((tUIObjectCall)(*(DWORD**)lpTooltip)[0x1C / 4])(lpTooltip);
			glPopAttrib();
		}
	}

	this->m_bTooltipRender = false;
	this->m_bTooltipShown = false;
}

// dump 10D76790: clip to a rectangle of the current window until RenderWindow ends
void CUIItemRender::SetScissor(float fX, float fY, float fWidth, float fHeight)
{
	if (this->m_lpWindow == NULL)
	{
		return;
	}

	this->ToScreen(&fX, &fY, &fWidth, &fHeight);
	this->m_fScissor[0] = fX;
	this->m_fScissor[1] = fY;
	this->m_fScissor[2] = (fWidth > 0.0f) ? fWidth : 0.0f;
	this->m_fScissor[3] = (fHeight > 0.0f) ? fHeight : 0.0f;

	if (this->m_bScissor == false)
	{
		glPushAttrib(GL_SCISSOR_BIT);
		this->m_bScissor = true;
	}

	BYTE* lpInterface = ((tUIGetObject)MAIN_INTERFACE)();
	float fScaleX = ((tUIGetFloat)MAIN_SCALE_X)(lpInterface);
	float fScaleY = ((tUIGetFloat)MAIN_SCALE_Y)(lpInterface);
	float fClipX = this->m_fScissor[0];
	float fLeft = fClipX / fScaleX;
	float fRight = (fClipX + this->m_fScissor[2]) / fScaleX;
	float fClipY = this->m_fScissor[1];
	float fBottom = (fClipY + this->m_fScissor[3]) / fScaleY;

	// CVTTSS2SI returns INT_MIN for unordered or out-of-range binary32 values.
	int iLeft = (fLeft >= -2147483648.0f && fLeft < 2147483648.0f) ? static_cast<int>(fLeft) : INT_MIN;
	int iRight = (fRight >= -2147483648.0f && fRight < 2147483648.0f) ? static_cast<int>(fRight) : INT_MIN;
	int iBottom = (fBottom >= -2147483648.0f && fBottom < 2147483648.0f) ? static_cast<int>(fBottom) : INT_MIN;

	glEnable(GL_SCISSOR_TEST);

	DWORD dwWidth = static_cast<DWORD>(iRight) - static_cast<DWORD>(iLeft);
	float fTop = fClipY / fScaleY;
	int iTop = (fTop >= -2147483648.0f && fTop < 2147483648.0f) ? static_cast<int>(fTop) : INT_MIN;
	DWORD dwHeight = static_cast<DWORD>(iBottom) - static_cast<DWORD>(iTop);
	DWORD dwY = static_cast<DWORD>(*(int*)MAIN_SCREEN_HEIGHT) - static_cast<DWORD>(iBottom);

	// Map modulo32 SUB results to signed values without overflowing a C++ int.
	int iWidth = (dwWidth <= static_cast<DWORD>(INT_MAX)) ? static_cast<int>(dwWidth) : INT_MIN + static_cast<int>(dwWidth - 0x80000000u);
	int iHeight = (dwHeight <= static_cast<DWORD>(INT_MAX)) ? static_cast<int>(dwHeight) : INT_MIN + static_cast<int>(dwHeight - 0x80000000u);
	int iY = (dwY <= static_cast<DWORD>(INT_MAX)) ? static_cast<int>(dwY) : INT_MIN + static_cast<int>(dwY - 0x80000000u);

	glScissor(iLeft, iY, iWidth, iHeight);
}

// dump 10D768F0: rectangle of the current window to the screen (window position / scale of the main)
void CUIItemRender::ToScreen(float* lpX, float* lpY, float* lpWidth, float* lpHeight)
{
	BYTE* lpInterface = ((tUIGetObject)MAIN_INTERFACE)();
	float fWindowX = ((tUIGetFloat)MAIN_WINDOW_X)(this->m_lpWindow);
	float fWindowY = ((tUIGetFloat)MAIN_WINDOW_Y)(this->m_lpWindow);
	float fScale = ((tUIGetFloat)MAIN_WINDOW_SCALE)(this->m_lpWindow);
	float fScaleX = ((tUIGetFloat)MAIN_SCALE_X)(lpInterface);
	float fScaleY = ((tUIGetFloat)MAIN_SCALE_Y)(lpInterface);

	*lpX = (fScale * *lpX + fWindowX) * fScaleX;
	*lpY = (fScale * *lpY + fWindowY) * fScaleY;
	*lpWidth = fScale * *lpWidth * fScaleX;
	*lpHeight = fScale * *lpHeight * fScaleY;
}

// dump 10D76440: the item fitted in the rectangle of the current window; true when the mouse is over it (and inside
// the scissor); bTooltip marks the item of the tooltip as hovered
bool CUIItemRender::RenderItem(BYTE* lpItem, float fX, float fY, float fWidth, float fHeight, bool bTooltip, float fScale)
{
	if (this->m_lpWindow == NULL || lpItem == NULL)
	{
		return false;
	}

	float fModelScale = 0.0f;

	this->ToScreen(&fX, &fY, &fWidth, &fHeight);

	if (CUIItemRender::FitItem(lpItem, fScale, &fX, &fY, &fWidth, &fHeight, &fModelScale) == false)
	{
		return false;
	}

	((tUIItemRenderMain)MAIN_ITEM_RENDER)(lpItem, fX, fY, fWidth, fHeight, -1, 0, bTooltip ^ 1, 0, this->m_lpWindow, 0, fModelScale, -1, 0, 1, 0);

	if (CUIItemRender::IsMouseIn(fX, fY, fWidth, fHeight) == false)
	{
		return false;
	}

	if (this->m_bScissor != false && CUIItemRender::IsMouseIn(this->m_fScissor[0], this->m_fScissor[1], this->m_fScissor[2], this->m_fScissor[3]) == false)
	{
		return false;
	}

	if (bTooltip == true && lpItem == this->m_lpTooltipItem)
	{
		this->m_bTooltipHover = true;
	}

	return true;
}

// dump 10D75940: an item of the main by type and level (category <= 20, index <= 0x1FF, level <= 15, with an attribute):
// a first item gives the durability (byte +0x39), it is deleted and the item is created again with it (at least 1); the
// item is kept in m_Item
BYTE* CUIItemRender::CreateItemByType(int iCategory, int iIndex, int iLevel)
{
	BYTE* lpInterface = ((tUIGetObject)MAIN_INTERFACE)();

	if (lpInterface == NULL || (DWORD)iCategory > UI_ITEM_MAX_CATEGORY || (DWORD)iIndex > UI_ITEM_MAX_INDEX || (DWORD)iLevel > UI_ITEM_MAX_LEVEL)
	{
		return NULL;
	}

	BYTE* lpManager = ((tUIGetChild)MAIN_ITEM_MANAGER)(lpInterface);

	if (lpManager == NULL)
	{
		return NULL;
	}

	if (((tUIGetByType)MAIN_ITEM_ATTRIBUTE_FIND)(((tUIGetObject)MAIN_ITEM_ATTRIBUTE_GET)(), (iCategory << 9) + iIndex) == NULL)
	{
		return NULL;
	}

	BYTE btData1[5] = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };	// dump 10D759C6..10D759D3
	BYTE btData2[3] = { 0xFF, 0xFF, 0xFF };				// dump 10D759E3..10D759FF

	BYTE* lpItem = ((tUIItemCreateType)MAIN_ITEM_CREATE_TYPE)(lpManager, iCategory, iIndex, iLevel * 8, 0, 0, 0, 0, 0, btData1, btData2);

	if (lpItem == NULL)
	{
		return NULL;
	}

	int iDurability = lpItem[0x39];

	((tUIItemDelete)MAIN_ITEM_DELETE)(lpItem, 1);

	lpItem = ((tUIItemCreateType)MAIN_ITEM_CREATE_TYPE)(lpManager, iCategory, iIndex, iLevel * 8, (iDurability > 1) ? iDurability : 1, 0, 0, 0, 0, btData1, btData2);

	if (lpItem == NULL)
	{
		return NULL;
	}

	this->m_Item.insert(lpItem);	// dump 10D173F0

	return lpItem;
}

// dump 10D75ED0: the item of a type and level, created once
BYTE* CUIItemRender::GetCachedItem(int iCategory, int iIndex, int iLevel)
{
	DWORD dwKey = (static_cast<DWORD>(iCategory) << 9) + static_cast<DWORD>(iIndex);
	dwKey = (dwKey << 4) + static_cast<DWORD>(iLevel);
	int iKey;
	memcpy(&iKey, &dwKey, sizeof(iKey));

	std::map<int, BYTE*>::iterator it = this->m_ItemCache.find(iKey);

	if (it != this->m_ItemCache.end())
	{
		return it->second;
	}

	BYTE* lpItem = this->CreateItemByType(iCategory, iIndex, iLevel);

	if (lpItem != NULL)
	{
		this->m_ItemCache.emplace(iKey, lpItem);
	}

	return lpItem;
}

// dump 10D75830: the screen as an orthographic projection for the item render of the main
void CUIItemRender::Begin2D()
{
	((tUIGLCall)MAIN_2D_BEGIN1)();
	((tUIGLCall)MAIN_2D_BEGIN2)();

	glMatrixMode(GL_PROJECTION);
	glPushMatrix();
	glLoadIdentity();
	glViewport(0, 0, *(int*)MAIN_SCREEN_WIDTH, *(int*)MAIN_SCREEN_HEIGHT);
	glOrtho(0.0, (double)*(unsigned int*)MAIN_SCREEN_WIDTH, 0.0, (double)*(unsigned int*)MAIN_SCREEN_HEIGHT, UI_ITEM_ORTHO_NEAR, UI_ITEM_ORTHO_FAR);
	glMatrixMode(GL_MODELVIEW);
	glPushMatrix();
	glLoadIdentity();

	((tUIGLCallArg)MAIN_2D_BEGIN3)(MAIN_2D_BEGIN3_ARG);
	((tUIGLCall)MAIN_2D_BEGIN4)();
	((tUIGLCall)MAIN_2D_BEGIN5)();

	glClear(GL_DEPTH_BUFFER_BIT);
	glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
}

// dump 10D75BC0
void CUIItemRender::End2D()
{
	((tUIGLCall)MAIN_2D_END1)();

	glMatrixMode(GL_MODELVIEW);
	glPopMatrix();
	glMatrixMode(GL_PROJECTION);
	glPopMatrix();

	((tUIGLCall)MAIN_2D_END2)();
	((tUIGLCall)MAIN_2D_END3)();

	glMatrixMode(GL_MODELVIEW);

	((tUIGLCall)MAIN_2D_END4)();
}

// dump 10D765E0: the item fitted in the rectangle (screen of the main), drawn without a window; true when the mouse is
// over it. With bTooltip the tooltip of the main shows it while no main window takes the input.
bool CUIItemRender::RenderItem2D(BYTE* lpItem, float fX, float fY, float fWidth, float fHeight, bool bTooltip, float fScale)
{
	if (lpItem == NULL)
	{
		return false;
	}

	float fModelScale = 0.0f;

	if (CUIItemRender::FitItem(lpItem, fScale, &fX, &fY, &fWidth, &fHeight, &fModelScale) == false)
	{
		return false;
	}

	CUIItemRender::Begin2D();

	((tUIItemRenderMain)MAIN_ITEM_RENDER)(lpItem, fX, fY, fWidth, fHeight, -1, 0, 1, 0, NULL, 0, fModelScale, -1, 0, 1, 0);

	CUIItemRender::End2D();

	this->m_bTooltipRender = true;

	bool bHover = CUIItemRender::IsMouseIn(fX, fY, fWidth, fHeight);

	if (bHover == false || bTooltip == false)
	{
		return bHover;
	}

	BYTE* lpInterface = ((tUIGetObject)MAIN_INTERFACE)();
	BYTE* lpTooltip = ((tUIGetChild)MAIN_TOOLTIP_WINDOW)(lpInterface);

	if (lpTooltip == NULL)
	{
		return bHover;
	}

	if (((tUIObjectBool)MAIN_TOOLTIP_VISIBLE)(lpTooltip) == false && ((tUIObjectInt)MAIN_UI_INPUT_BUSY)(((tUIGetChild)MAIN_UI_INPUT_OBJECT)(lpInterface)) == 0)
	{
		((tUITooltipPrepare)MAIN_TOOLTIP_PREPARE)(lpItem, -1, -1);
		int iTipHeight = CUIRender::CanTruncateToInt(fHeight) ? static_cast<int>(fHeight) : INT_MIN;
		int iTipWidth = CUIRender::CanTruncateToInt(fWidth) ? static_cast<int>(fWidth) : INT_MIN;
		int iTipY = CUIRender::CanTruncateToInt(fY) ? static_cast<int>(fY) : INT_MIN;
		int iTipX = CUIRender::CanTruncateToInt(fX) ? static_cast<int>(fX) : INT_MIN;
		((tUITooltipShow)MAIN_TOOLTIP_SHOW)(lpItem, 0, iTipX, iTipY, iTipWidth, iTipHeight, -1, 0, 0, 0);
	}

	if (*(BYTE**)(lpTooltip + 0x90) == lpItem)
	{
		this->m_bTooltipShown = true;
	}

	return bHover;
}

// dump 10D76330: original render of the window, then the callbacks of its class with the window as the current one
bool __stdcall CUIItemRender::RenderWindow(BYTE* lpWindow)
{
	CUIItemRender* lpThis = &gUIItemRender;
	UI_ITEM_WINDOW* lpInfo = lpThis->GetWindowEntry(*(DWORD*)lpWindow);

	if (lpInfo == NULL)
	{
		return false;
	}

	bool bResult = ((tUIWindowRender)lpInfo->dwRender)(lpWindow);

	lpThis->m_lpWindow = (bResult != false) ? lpWindow : NULL;
	lpThis->m_lpTooltipItem = lpThis->GetTooltipItem(lpWindow);
	lpThis->m_bTooltipHover = false;

	for (int i = 0; i < lpInfo->iCallbackCount; i++)
	{
		((tUIItemCallback)lpInfo->dwCallback[i])(lpWindow, bResult);
	}

	if (lpThis->m_lpTooltipItem != NULL)
	{
		BYTE* lpInterface = ((tUIGetObject)MAIN_INTERFACE)();

		if (lpThis->m_bTooltipHover == false || ((tUIGetChild)0x0085E270)(lpInterface) != lpWindow || ((tUIGetChild)0x00967446)(((tUIGetChild)0x0069C20A)(lpInterface)) != NULL)
		{
			lpThis->HideTooltip();
		}
	}

	if (lpThis->m_bScissor == true)
	{
		glPopAttrib();
		lpThis->m_bScissor = false;
	}

	lpThis->m_lpWindow = NULL;
	lpThis->m_lpTooltipItem = NULL;

	return bResult;
}

// dump 10D76260: mouse of the main inside the rectangle (integer coordinates)
bool CUIItemRender::IsMouseIn(float fX, float fY, float fWidth, float fHeight)
{
	int iX = CUIRender::CanTruncateToInt(fX) ? static_cast<int>(fX) : INT_MIN;
	int iMouseX = *(int*)MAIN_MOUSE_X;
	if (iMouseX < iX)
	{
		return false;
	}

	int iWidth = CUIRender::CanTruncateToInt(fWidth) ? static_cast<int>(fWidth) : INT_MIN;
	DWORD dwRight = static_cast<DWORD>(iX) + static_cast<DWORD>(iWidth);
	int iRight;
	memcpy(&iRight, &dwRight, sizeof(iRight));
	if (iMouseX >= iRight)
	{
		return false;
	}

	int iY = CUIRender::CanTruncateToInt(fY) ? static_cast<int>(fY) : INT_MIN;
	int iMouseY = *(int*)MAIN_MOUSE_Y;
	if (iMouseY < iY)
	{
		return false;
	}

	int iHeight = CUIRender::CanTruncateToInt(fHeight) ? static_cast<int>(fHeight) : INT_MIN;
	DWORD dwBottom = static_cast<DWORD>(iY) + static_cast<DWORD>(iHeight);
	int iBottom;
	memcpy(&iBottom, &dwBottom, sizeof(iBottom));
	return iMouseY < iBottom;
}

// dump 10D75D10: box of the item (slots of its attribute, scaled by the inventory slot size when there is one)
// centered in the rectangle, at 0.9 of the size that fits; lpModelScale gets the scale of the model
bool CUIItemRender::FitItem(BYTE* lpItem, float fScale, float* lpX, float* lpY, float* lpWidth, float* lpHeight, float* lpModelScale)
{
	int iType = *(int*)(lpItem + 0x10);
	BYTE* lpAttribute = ((tUIGetByType)MAIN_ITEM_ATTRIBUTE_FIND)(((tUIGetObject)MAIN_ITEM_ATTRIBUTE_GET)(), iType);

	if (lpAttribute == NULL)
	{
		return false;
	}

	BYTE* lpInventory = ((tUIGetChild)0x0069C042)(((tUIGetObject)MAIN_INTERFACE)());
	int* lpSlotSize = NULL;

	if (lpInventory != NULL)
	{
		BYTE* lpGrid = ((tUIGetByIndex)0x007FF089)(lpInventory, 0);

		lpSlotSize = (lpGrid != NULL) ? (int*)(lpGrid + 0x24) : NULL;
	}

	int iWidth = (lpAttribute[0x25A] > 1) ? lpAttribute[0x25A] : 1;
	bool bSlot;
	float fUnit;
	float fBoxWidth;

	if (lpSlotSize != NULL && lpSlotSize[0] > 0 && lpSlotSize[1] > 0)
	{
		bSlot = true;
		fBoxWidth = (float)iWidth * ((float)lpSlotSize[0] * UI_ITEM_SLOT_SCALE);
		fUnit = (float)lpSlotSize[1] * UI_ITEM_SLOT_SCALE;
	}
	else
	{
		bSlot = false;
		fUnit = 1.0f;
		fBoxWidth = (float)iWidth;
	}

	int iHeight = (lpAttribute[0x25B] > 1) ? lpAttribute[0x25B] : 1;
	float fBoxHeight = (float)iHeight * fUnit;
	float fFitX = *lpWidth / fBoxWidth;
	float fFitY = *lpHeight / fBoxHeight;
	float fZoom = ((fFitY < fFitX) ? fFitY : fFitX) * UI_ITEM_FIT_SCALE * fScale;
	BYTE* lpModel = ((tUIGetByType)MAIN_ITEM_MODEL)((BYTE*)0x0732EA98, *reinterpret_cast<int*>(lpItem + 0x10));

	*lpModelScale = ((bSlot != false) ? fZoom : fScale) * *(float*)(lpModel + 0x14);

	fBoxWidth = fZoom * fBoxWidth;
	fBoxHeight = fZoom * fBoxHeight;

	*lpX = (*lpWidth - fBoxWidth) * 0.5f + *lpX;
	*lpY = (*lpHeight - fBoxHeight) * 0.5f + *lpY;
	*lpWidth = fBoxWidth;
	*lpHeight = fBoxHeight;

	return true;
}

// S22 IGC_dump.dll sub_10D761A0: main window's render virtual slot+0x20.
void CUIItemRender::AddWindowCallback(BYTE* lpWindow, DWORD dwCallback)
{
	if (lpWindow != NULL)
	{
		this->AddWindowCallback(*reinterpret_cast<DWORD*>(lpWindow) + 0x20, dwCallback);
	}
}

// S22 IGC_dump.dll sub_10D76080: tagged main string header at window+0x44.
const char* CUIItemRender::GetWindowName(BYTE* lpWindow)
{
	if (lpWindow == NULL)
	{
		return NULL;
	}

	DWORD dwString = *reinterpret_cast<DWORD*>(lpWindow + 0x44) & 0xFFFFFFFC;

	return dwString != 0 ? reinterpret_cast<const char*>(dwString + 8) : NULL;
}

// S22 IGC_dump.dll sub_10D760A0: main interface circular list, original order.
std::vector<BYTE*> CUIItemRender::GetGameWindows()
{
	std::vector<BYTE*> Windows;
	BYTE* lpInterface = ((tUIGetObject)MAIN_INTERFACE)();

	if (lpInterface == NULL)
	{
		return Windows;
	}

	BYTE* lpList = *reinterpret_cast<BYTE**>(lpInterface + 0x70);

	if (lpList == NULL)
	{
		return Windows;
	}

	UI_ITEM_MAIN_WINDOW_LINK* lpHead = *reinterpret_cast<UI_ITEM_MAIN_WINDOW_LINK**>(lpList + 4);

	if (lpHead == NULL)
	{
		return Windows;
	}

	for (UI_ITEM_MAIN_WINDOW_LINK* lpLink = lpHead->lpNext; lpLink != lpHead; lpLink = lpLink->lpNext)
	{
		Windows.push_back(lpLink->lpWindow);
	}

	return Windows;
}

// S22 IGC_dump.dll sub_10D75C40: exact name, first matching main window.
BYTE* CUIItemRender::FindGameWindow(const char* lpszName)
{
	if (lpszName == NULL)
	{
		return NULL;
	}

	std::vector<BYTE*> Windows = this->GetGameWindows();

	for (size_t i = 0; i < Windows.size(); i++)
	{
		const char* lpszWindowName = this->GetWindowName(Windows[i]);

		if (lpszWindowName != NULL && strcmp(lpszWindowName, lpszName) == 0)
		{
			return Windows[i];
		}
	}

	return NULL;
}
