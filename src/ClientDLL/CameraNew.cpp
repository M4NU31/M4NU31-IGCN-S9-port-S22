//////////////////////////////////////////////////////////////////////
// CameraNew.cpp
#include "stdafx.h"
#include "CameraNew.h"
#include "HookManager.h"
#include "Config.h"
#include "Controller.h"
#include "Language.h"
#include "GameProtocol.h"
#include "FontRenderer.h"
#include "UIRender.h"
#include "MapFog.h"
#include <math.h>

CCameraNew gCameraNew;

static float g_fSpritePosition[3];							// dump 10EEB5C0 (result of 10D18390)
static DWORD g_dwPlateSameReturn = CAMERA_MAIN_PLATE_SAME;		// dump 10EC6000
static DWORD g_dwPlateChangedReturn = CAMERA_MAIN_PLATE_CHANGED;	// dump 10EC6004
static DWORD g_dwPlateInfoCall = CAMERA_MAIN_PLATE_INFO;
static DWORD g_dwPlateMessageCall = CAMERA_MAIN_PLATE_MSG;
static DWORD g_dwSpriteCall = CAMERA_MAIN_SPRITE;

// dump 10D17690
CCameraNew::CCameraNew()
{
	this->m_bEnable = false;
	this->m_btFreeCamera = 0;
	this->m_bKeepPosition = false;
	memset(this->m_btKeepCode, 0, sizeof(this->m_btKeepCode));
	this->m_bKeepCodeSaved = false;
	this->m_bRotate = false;
	this->m_iMouseX = 0;
	this->m_iMouseY = 0;
	this->m_lpZoom = NULL;
	this->m_lpAngleZ = NULL;
	this->m_lpAngleX = NULL;
	this->m_lpHeight = NULL;
	this->m_fZoomMin = 0.0f;
	this->m_fZoomMax = 0.0f;
	this->m_fZoom = 0.0f;
	this->m_fZoomStep = 0.0f;
	this->m_fDefaultZoom = 0.0f;
	this->m_fDefaultAngleZ = 0.0f;
	this->m_fDefaultWheelZoom = 0.0f;
	this->m_fDefaultAngleX = 0.0f;
	this->m_fDefaultHeight = 0.0f;
	memset(this->m_btMapEnable, 0, sizeof(this->m_btMapEnable));
	this->m_fHeroSize = 0.0f;
	this->m_fHeroHeightRate = 0.0f;
	this->m_lpThread = NULL;
	this->m_lStop = 0;
}

// dump 10D17BC0: stops and joins the key thread
CCameraNew::~CCameraNew()
{
	if (this->m_lpThread != NULL)
	{
		InterlockedExchange(&this->m_lStop, 1);

		if (this->m_lpThread->joinable() != false)
		{
			this->m_lpThread->join();
		}

		delete this->m_lpThread;

		this->m_lpThread = NULL;
	}
}

// dump 10D185D0 (virtualized, recovered by emulation: _port\tools\emu\t_cam.py case init, the object
// writes and the main patches of the run, in its order)
void CCameraNew::Init()
{
	this->m_bEnable = false;
	this->m_btFreeCamera = 0;
	this->m_iMouseX = 0;
	this->m_iMouseY = 0;
	this->m_bRotate = false;
	this->m_fZoomMin = 21.2f;			// 0x41A9999A
	this->m_fZoomMax = 70.65f;			// 0x428D4CCD
	this->m_fZoom = 39.0f;				// 0x421C0000
	this->m_fZoomStep = 1.15f;			// 0x3F933333
	this->m_fDefaultWheelZoom = 39.0f;
	this->m_fDefaultZoom = 39.0f;
	this->m_fDefaultAngleZ = -45.0f;	// 0xC2340000
	this->m_fDefaultAngleX = -48.5f;	// 0xC2420000
	this->m_fDefaultHeight = 150.0f;	// 0x43160000
	this->m_lpZoom = (float*)CAMERA_MAIN_ZOOM;
	this->m_lpAngleZ = (float*)CAMERA_MAIN_ANGLE_Z;
	this->m_lpAngleX = (float*)CAMERA_MAIN_ANGLE_X;
	this->m_lpHeight = (float*)CAMERA_MAIN_HEIGHT;
	memset(this->m_btMapEnable, 0, sizeof(this->m_btMapEnable));
	this->m_fHeroSize = 77.7f;			// 0x429B6666
	this->m_fHeroHeightRate = 0.8f;		// 0x3F4CCCCD

	MemSet(CAMERA_MAIN_DISABLED_FUNC, ASM_RETN, 1);
	SetOp(CAMERA_MAIN_PLATE_INFO_CALL, ASM_CALL, (DWORD)&CCameraNew::PlateInfoHook);
	SetOp(CAMERA_MAIN_PLATE_MSG_CALL, ASM_CALL, (DWORD)&CCameraNew::PlateMessageHook);
	SetJump(CAMERA_MAIN_PLATE_CHECK, (DWORD)&CCameraNew::PlateCheckHook, 11);
	SetOp(CAMERA_MAIN_SPRITE_CALL1, ASM_CALL, (DWORD)&CCameraNew::SpriteHook);
	SetOp(CAMERA_MAIN_SPRITE_CALL2, ASM_CALL, (DWORD)&CCameraNew::SpriteHook);
	SetOp(CAMERA_MAIN_CHAT_CALL, ASM_CALL, (DWORD)&CCameraNew::ChatHook);
}

// dump 10D19A20 (virtualized, __thiscall, recovered by emulation: t_cam.py cases on / off / onon / cam2 /
// thrchk): 0 does nothing; another value patches the main every time and, while there is no key thread, turns the
// camera on and starts the thread (the patches come first: a second call only repeats them)
void CCameraNew::SetCamera3D(BYTE btValue)
{
	if (btValue == 0)
	{
		return;
	}

	SetByte(CAMERA_MAIN_MAP6_CHECK, 0xFF);
	MemSet(CAMERA_MAIN_ZOOM_CALL, ASM_NOP, 5);
	MemSet(CAMERA_MAIN_ZOOM_STORE1, ASM_NOP, 6);
	MemSet(CAMERA_MAIN_ZOOM_STORE2, ASM_NOP, 8);

	if (this->m_lpThread != NULL)
	{
		return;
	}

	this->m_bEnable = true;

	InterlockedExchange(&this->m_lStop, 0);	// dump 10D17CC0

	this->m_lpThread = new std::thread(&CCameraNew::KeyThread, this);	// dump 10D16E70
}

// dump 10D18360: C3 FA:0A, a byte per map from +4
void CCameraNew::SetMapList(BYTE* lpMsg)
{
	for (int i = 0; i < CAMERA_MAX_MAP; i++)
	{
		this->m_btMapEnable[i] = lpMsg[4 + i];
	}
}

// dump 10D184B0 (virtualized, recovered by emulation: t_cam.py case f6st, the result is the byte +0x05 for
// every state of +0x04 / +0x05 / +0x06)
bool CCameraNew::IsFreeCamera()
{
	return this->m_btFreeCamera != 0;
}

// dump 10D19D20 (virtualized, recovered by emulation: t_cam.py cases f6a0 / f6a1 / f6cond): with the camera
// on, in the game scene, the map has to allow it (else the notice Camera3D 6); the byte is stored as given and the notice
// is Camera3D 0 for 1, 1 for any other value
void CCameraNew::SetFreeCamera(BYTE btValue)
{
	if (this->m_bEnable == false)
	{
		return;
	}

	bool bMap = this->IsMapEnabled();

	if (*(int*)(CAMERA_MAIN_SCENE) != 6)
	{
		return;
	}

	if (bMap == false)
	{
		gGameProtocol.PostNotice(gLanguage.GetText(LANGUAGE_CAMERA_3D, 6).c_str());
		return;
	}

	this->m_btFreeCamera = btValue;

	gGameProtocol.PostNotice(gLanguage.GetText(LANGUAGE_CAMERA_3D, (btValue == 1) ? 0 : 1).c_str());
}

// dump 10D18490
bool CCameraNew::IsKeepPosition()
{
	if (this->IsActive() == false)
	{
		return false;
	}

	return this->m_bKeepPosition;
}

// dump 10D19C10: Insert, the store of the zoom at 0x1605B37 is NOPed while the position is kept
void CCameraNew::SetKeepPosition(bool bKeep)
{
	if (this->IsActive() == false || this->IsMapEnabled() == false)
	{
		return;
	}

	this->m_bKeepPosition = bKeep;

	if (this->m_bKeepCodeSaved == false)
	{
		memcpy(this->m_btKeepCode, (void*)CAMERA_MAIN_KEEP_POSITION, sizeof(this->m_btKeepCode));

		this->m_bKeepCodeSaved = true;
	}

	if (bKeep != false)
	{
		MemSet(CAMERA_MAIN_KEEP_POSITION, ASM_NOP, sizeof(this->m_btKeepCode));

		gGameProtocol.PostNotice(gLanguage.GetText(LANGUAGE_CAMERA_3D, 4).c_str());
	}
	else
	{
		SetMemory(CAMERA_MAIN_KEEP_POSITION, this->m_btKeepCode, sizeof(this->m_btKeepCode));

		gGameProtocol.PostNotice(gLanguage.GetText(LANGUAGE_CAMERA_3D, 5).c_str());
	}
}

// dump 10D19460: F7
void CCameraNew::ResetView()
{
	if (this->m_bEnable == false || *(int*)(CAMERA_MAIN_SCENE) != 6)
	{
		return;
	}

	this->m_fZoom = this->m_fDefaultWheelZoom;

	SetFloat((DWORD)this->m_lpZoom, this->m_fDefaultZoom);
	SetFloat((DWORD)this->m_lpAngleZ, this->m_fDefaultAngleZ);
	SetFloat((DWORD)this->m_lpAngleX, this->m_fDefaultAngleX);
	SetFloat((DWORD)this->m_lpHeight, this->m_fDefaultHeight);
}

// dump 10D194D0: frame of CWindowProc, the view is reset on a map that does not allow the free camera
void CCameraNew::FrameTick()
{
	if (this->IsActive() == false || *(int*)(CAMERA_MAIN_SCENE) != 6 || this->IsMapEnabled() != false)
	{
		return;
	}

	this->m_fZoom = this->m_fDefaultWheelZoom;

	SetFloat((DWORD)this->m_lpZoom, this->m_fDefaultZoom);
	SetFloat((DWORD)this->m_lpAngleZ, this->m_fDefaultAngleZ);
	SetFloat((DWORD)this->m_lpAngleX, this->m_fDefaultAngleX);
	SetFloat((DWORD)this->m_lpHeight, this->m_fDefaultHeight);
}

// dump 10D18930: mouse message of Controller::MouseProc (lpPoint = MOUSEHOOKSTRUCT); true takes the message
bool CCameraNew::MouseProc(POINT* lpPoint, WPARAM wParam)
{
	if (this->IsActive() == false || this->IsMapEnabled() == false)
	{
		return false;
	}

	switch (wParam)
	{
		case WM_MOUSEMOVE:
			this->MouseMove(lpPoint);
			return false;

		case WM_RBUTTONDOWN:
			if (Controller::IsKeyDown(VK_SHIFT) != true)
			{
				return false;
			}

			this->m_bRotate = true;
			this->SetMouseX(lpPoint->x);
			return true;

		case WM_RBUTTONUP:
			if (this->m_bRotate != true)
			{
				return false;
			}

			this->m_bRotate = false;
			return true;

		case WM_MOUSEWHEEL:
			if (Controller::IsKeyDown(VK_SHIFT) == true)
			{
				this->MouseWheel((MOUSEHOOKSTRUCTEX*)lpPoint);
			}
			return false;
	}

	return false;
}

// dump 10D18910
bool CCameraNew::IsActive()
{
	return this->m_btFreeCamera != 0 && this->m_bEnable != false;
}

// dump 10D187C0
bool CCameraNew::IsMapEnabled()
{
	DWORD dwMap = *(DWORD*)(CAMERA_MAIN_MAP);

	return dwMap < CAMERA_MAX_MAP && this->m_btMapEnable[dwMap] != 0;
}

// dump 10D187E0: zoom, pitch and height at their defaults (0.01)
bool CCameraNew::IsDefaultView()
{
	return fabsf(*this->m_lpZoom - this->m_fDefaultZoom) < 0.01f && fabsf(*this->m_lpAngleX - this->m_fDefaultAngleX) < 0.01f
		&& fabsf(*this->m_lpHeight - this->m_fDefaultHeight) < 0.01f;
}

// dump 10D189F0: Shift + right drag turns the camera: +5 to the right (back to the default past 309), -6 to the left
// (back to the default below -417)
void CCameraNew::MouseMove(POINT* lpPoint)
{
	if (this->m_bRotate == false || *(int*)(CAMERA_MAIN_SCENE) != 6)
	{
		return;
	}

	if (this->m_iMouseX < lpPoint->x)
	{
		float fAngle = *this->m_lpAngleZ;

		SetFloat((DWORD)this->m_lpAngleZ, (fAngle > 309.0f) ? this->m_fDefaultAngleZ : fAngle + 5.0f);
	}

	if (this->m_iMouseX > lpPoint->x)
	{
		float fAngle = *this->m_lpAngleZ;

		SetFloat((DWORD)this->m_lpAngleZ, (-417.0f > fAngle) ? this->m_fDefaultAngleZ : fAngle - 6.0f);
	}

	this->m_iMouseX = lpPoint->x;
	this->m_iMouseY = lpPoint->y;
}

// dump 10D19B50
void CCameraNew::SetMouseX(int iX)
{
	if (*(int*)(CAMERA_MAIN_SCENE) == 6)
	{
		this->m_iMouseX = iX;
	}
}

// dump 10D19EB0: Shift + wheel, the zoom by its step between the limits (the wheel delta is the high word of mouseData)
void CCameraNew::MouseWheel(MOUSEHOOKSTRUCTEX* lpInfo)
{
	if (*(int*)(CAMERA_MAIN_SCENE) != 6)
	{
		return;
	}

	if ((int)lpInfo->mouseData > 0)
	{
		if (this->m_fZoom > this->m_fZoomMin)
		{
			this->m_fZoom = this->m_fZoom - this->m_fZoomStep;
		}
		else
		{
			this->m_fZoom = this->m_fZoomMin;
		}

		SetFloat((DWORD)this->m_lpZoom, this->m_fZoom);
	}

	if ((int)lpInfo->mouseData >= 0)
	{
		return;
	}

	if (this->m_fZoomMax > this->m_fZoom)
	{
		this->m_fZoom = this->m_fZoom + this->m_fZoomStep;
	}
	else
	{
		this->m_fZoom = this->m_fZoomMax;
	}

	SetFloat((DWORD)this->m_lpZoom, this->m_fZoom);
}

// dump 10D19B70: PageUp (1) raises the pitch up to -30, PageDown (2) lowers it down to -90, with the height
void CCameraNew::TiltView(int iDirection)
{
	if (*(int*)(CAMERA_MAIN_SCENE) != 6)
	{
		return;
	}

	if (iDirection == 1)
	{
		float fAngle = *this->m_lpAngleX;

		if (-30.0f > fAngle)
		{
			SetFloat((DWORD)this->m_lpAngleX, fAngle + 0.242f);
			SetFloat((DWORD)this->m_lpHeight, *this->m_lpHeight - 4.4f);
		}
	}
	else if (iDirection == 2)
	{
		float fAngle = *this->m_lpAngleX;

		if (fAngle > -90.0f)
		{
			SetFloat((DWORD)this->m_lpAngleX, fAngle - 0.242f);
			SetFloat((DWORD)this->m_lpHeight, *this->m_lpHeight + 4.4f);
		}
	}
}

// dump 10DBA620: GetTickCount loop with Sleep(1) until 12 ms passed; the dump always returns false
static bool WaitKeyDelay(DWORD dwTime, DWORD dwSleep)
{
	DWORD dwStart = GetTickCount();

	while (GetTickCount() - dwStart < dwTime)
	{
		Sleep(dwSleep);
	}

	return false;
}

// dump 10D19550: thread started by SetCamera3D, PageUp / PageDown every 12 ms until the destructor stops it
void CCameraNew::KeyThread()
{
	if (WaitKeyDelay(CAMERA_KEY_DELAY, 1) != false)
	{
		return;
	}

	while (InterlockedCompareExchange(&this->m_lStop, 0, 0) != 1)
	{
		if (this->IsActive() != false && this->IsMapEnabled() != false)
		{
			if (Controller::IsKeyDown(VK_PRIOR) == true)
			{
				this->TiltView(1);
			}

			if (Controller::IsKeyDown(VK_NEXT) == true)
			{
				this->TiltView(2);
			}
		}

		if (WaitKeyDelay(CAMERA_KEY_DELAY, 1) != false)
		{
			break;
		}
	}
}

// dump 10D188B0: the character under the mouse keeps its plate at full size ([Graphics] PlateHoverFullSize, only with
// PlateMinScale below 100)
bool CCameraNew::IsHoverPlate(BYTE* lpCharacter)
{
	if (this->m_bEnable == false || g_Config.GetPlateHoverFullSize() == false || g_Config.GetPlateMinScale() >= 100)
	{
		return false;
	}

	if (*(int*)(CAMERA_MAIN_SCENE) != 6 || *(DWORD*)(CAMERA_MAIN_HERO) == 0 || lpCharacter == NULL)
	{
		return false;
	}

	DWORD dwSelected = *(DWORD*)(CAMERA_MAIN_SELECTED);

	if (dwSelected > 399)
	{
		return false;
	}

	void* lpManager = ((void* (__cdecl*)())CAMERA_MAIN_CHARACTER_MANAGER)();

	return ((BYTE* (__thiscall*)(void*, int))CAMERA_MAIN_GET_CHARACTER)(lpManager, dwSelected) == lpCharacter;
}

// dump 10D18840: the hover state of the plate differs from the hover table
bool CCameraNew::IsPlateChanged(BYTE* lpCharacter, int iKey)
{
	if (iKey == 0)
	{
		return false;
	}

	bool bInTable = this->m_HoverPlate.find(iKey) != this->m_HoverPlate.end();

	return this->IsHoverPlate(lpCharacter) != bInTable;
}

// dump 10D195E0: scale of the Scaleform plate of a character (display info lpInfo) by its screen size against the
// hero's, between max(0.35, PlateMinScale / 100) (at most 1) and 1.3, full size under the mouse, 0 past the culling
// distance of the map; the y of a plate that is not in the default view is moved by the height difference
void CCameraNew::ScalePlate(BYTE* lpInfo, BYTE* lpCharacter, int iKey)
{
	float fScale = 1.0f;
	bool bHover = this->IsHoverPlate(lpCharacter);
	BYTE* lpHero = *(BYTE**)(CAMERA_MAIN_HERO);

	if (this->m_bEnable != false && *(int*)(CAMERA_MAIN_SCENE) == 6 && lpHero != NULL && lpCharacter != NULL)
	{
		float* lpPosition = (float*)(lpCharacter + CAMERA_CHARACTER_POSITION);
		float* lpHeroPosition = (float*)(lpHero + CAMERA_CHARACTER_POSITION);
		float fX = lpPosition[0] - lpHeroPosition[0];
		float fY = lpPosition[1] - lpHeroPosition[1];
		bool bCulled = false;

		if (g_Config.GetOption6B() != false)
		{
			float fCull = gMapFog.GetCullDistance();

			if (fCull > 0.0f && fY * fY + fX * fX > fCull * fCull)
			{
				fScale = 0.0f;
				bCulled = true;
			}
		}

		if (bCulled == false && g_Config.GetPlateMinScale() < 100)
		{
			float fHeroHeight = 0.0f;
			float fHeroSize = CCameraNew::GetScreenSize(lpHeroPosition, &fHeroHeight);
			float fRate = (fHeroSize > 0.0f) ? fHeroHeight / fHeroSize : 0.0f;

			if (fHeroSize > 0.0f && fRate > 0.0f && this->IsDefaultView() != false)
			{
				this->m_fHeroSize = fHeroSize;
				this->m_fHeroHeightRate = fRate;
			}

			float fDefaultSize = this->m_fHeroSize;
			float fSize = CCameraNew::GetScreenSize(lpPosition, NULL) / fDefaultSize;

			if (1.0f > fSize)
			{
				fSize = fSize + (1.0f - fSize) * 0.05f;
			}

			float fMinScale = (float)g_Config.GetPlateMinScale() / 100.0f;

			if (0.35f > fMinScale)
			{
				fMinScale = 0.35f;
			}

			if (fSize > 1.3f)
			{
				fScale = 1.3f;
			}
			else
			{
				float fLow = (fMinScale > 1.0f) ? 1.0f : fMinScale;

				fScale = (fLow > fSize) ? fLow : fSize;
			}

			if (bHover != false)
			{
				fScale = (1.0f > fScale) ? 1.0f : fScale;
			}

			float fHeightRate = fRate / this->m_fHeroHeightRate;

			if (fHeightRate > 0.0f && 1.0f > fHeightRate && (*(WORD*)(lpInfo + CAMERA_GFX_INFO_FLAGS) & CAMERA_GFX_FLAG_Y) != 0)
			{
				float fMove = fHeroSize / fDefaultSize * ((1.0f - fHeightRate) * 300.0f);

				*(double*)(lpInfo + CAMERA_GFX_INFO_Y) = *(double*)(lpInfo + CAMERA_GFX_INFO_Y) - (double)fMove;
			}
		}
	}

	*(WORD*)(lpInfo + CAMERA_GFX_INFO_FLAGS) |= CAMERA_GFX_FLAG_SCALE;

	double dScale = (double)fScale * 100.0;

	((double*)(lpInfo + CAMERA_GFX_INFO_SCALE))[0] = dScale;
	((double*)(lpInfo + CAMERA_GFX_INFO_SCALE))[1] = dScale;

	if (iKey != 0)
	{
		if (bHover == false)
		{
			this->m_HoverPlate.erase(iKey);
		}
		else
		{
			if (this->m_HoverPlate.size() >= CAMERA_SET_MAX)
			{
				this->m_HoverPlate.clear();	// dump 10D1A570
			}

			this->m_HoverPlate.insert(iKey);	// dump 10D173F0
		}
	}

	if (fScale > 0.0f && iKey != 0 && lpCharacter != NULL && lpCharacter[CAMERA_CHARACTER_KIND] == 1)
	{
		if (this->m_PlateScale.size() >= CAMERA_SET_MAX)
		{
			this->m_PlateScale.clear();	// dump 10D1A3E0
		}

		this->m_PlateScale[iKey] = fScale;	// dump 10D17220

		CCameraNew::SetChatScale(iKey, fScale);
	}
}

// dump 10D18AA0: after setMessage of a plate, its last scale again
void CCameraNew::ApplyPlateScale(int iKey)
{
	std::unordered_map<int, float>::iterator it = this->m_PlateScale.find(iKey);

	if (it != this->m_PlateScale.end())
	{
		CCameraNew::SetChatScale(iKey, it->second);
	}
}

// dump 10D18CA0: the chat box of the main over a character (0x14871DA) drawn by the DLL with the camera on: lines for the
// union, guild and name (ID) and the two chat texts (a long pair is joined and split again at the space nearest to the
// middle), boxes of the line height with the text centered, scaled by the distance and faded in; true: the main does not
// draw it
bool CCameraNew::RenderChat(int iX, int iY, BYTE* lpChat)
{
	if (this->m_bEnable == false || *(int*)(CAMERA_MAIN_SCENE) != 6 || *(DWORD*)(CAMERA_MAIN_HERO) == 0 || lpChat == NULL)
	{
		return false;
	}

	if (*(int*)(CAMERA_MAIN_FONT_HEIGHT) <= 0 || 0.0f >= *(float*)(CAMERA_MAIN_FONT_RATE) || *(int*)(CAMERA_MAIN_WINDOW_WIDTH) <= 0)
	{
		return false;
	}

	BYTE* lpOwner = *(BYTE**)(lpChat + CAMERA_CHAT_OWNER);

	if (lpOwner == NULL || lpOwner[CAMERA_CHARACTER_KIND] != 4)
	{
		return false;
	}

	float fAlpha = this->GetRangeAlpha((float*)(lpOwner + CAMERA_CHARACTER_POSITION));

	if (0.0f >= fAlpha)
	{
		return true;
	}

	float fFade = this->GetFadeIn(lpChat) * fAlpha;
	float fScale = this->GetDistanceScale((float*)(lpOwner + CAMERA_CHARACTER_POSITION));
	BYTE* lpHero = *(BYTE**)(CAMERA_MAIN_HERO);
	BYTE btType = (*(WORD*)(lpOwner + CAMERA_CHARACTER_PARTY) == *(WORD*)(lpHero + CAMERA_CHARACTER_PARTY)) ? 1 : lpOwner[CAMERA_CHARACTER_PK];
	DWORD dwNameBox = CCameraNew::GetNameBoxColor(btType);
	DWORD dwNameText = CCameraNew::GetNameTextColor(btType);
	DWORD dwChatBox = CCameraNew::GetChatBoxColor(lpChat[CAMERA_CHAT_COLOR]);
	CAMERA_CHAT_LINE Line[CAMERA_MAX_CHAT_LINE];
	int iCount = 0;

	CCameraNew::AddChatLine(Line, &iCount, (const char*)(lpChat + CAMERA_CHAT_UNION), dwNameBox, dwNameText);
	CCameraNew::AddChatLine(Line, &iCount, (const char*)(lpChat + CAMERA_CHAT_GUILD), dwNameBox, dwNameText);
	CCameraNew::AddChatLine(Line, &iCount, (const char*)(lpChat + CAMERA_CHAT_ID), dwNameBox, CCameraNew::GetGuildTextColor(lpChat[CAMERA_CHAT_GUILD_COLOR]));

	std::string strText[2];

	strText[0] = (const char*)(lpChat + CAMERA_CHAT_TEXT1);
	strText[1] = (const char*)(lpChat + CAMERA_CHAT_TEXT2);

	int* lpLife = (int*)(lpChat + CAMERA_CHAT_LIFE1);

	if (lpLife[0] > 0 && lpLife[1] == lpLife[0])
	{
		std::string strJoin = strText[1] + strText[0];
		int iSpace = CCameraNew::FindMiddleSpace(strJoin);

		if (iSpace != -1)
		{
			strText[1] = strJoin.substr(0, iSpace);
			strText[0] = strJoin.substr(iSpace + 1);
		}
	}

	for (int i = 1; i >= 0; i--)
	{
		if (lpLife[i] > 0)
		{
			CCameraNew::AddChatLine(Line, &iCount, strText[i].c_str(), dwChatBox, (lpLife[i] < CAMERA_CHAT_SHORT_LIFE) ? 0xC8DCE680 : 0xC8DCE6FF);
		}
	}

	if (iCount == 0)
	{
		return true;
	}

	float fFont = (float)*(int*)(CAMERA_MAIN_FONT_HEIGHT);
	float fFontSize = fFont * 0.85f;
	float fTextSize = fFontSize * fScale;
	float fTextScale = (fTextSize > 0.0f) ? fTextSize / (float)gFontRenderer.GetSize() : 1.0f;
	float fLineHeight = fFont / *(float*)(CAMERA_MAIN_FONT_RATE) * 1.15f * fScale;
	float fRate = 640.0f / (float)*(int*)(CAMERA_MAIN_WINDOW_WIDTH);
	float fWidth = 0.0f;

	for (int i = 0; i < iCount; i++)
	{
		float fLine = gFontRenderer.MeasureText(Line[i].Text, false, fFontSize) * fRate;

		fWidth = (fLine > fWidth) ? fLine : fWidth;
	}

	fWidth = (fWidth + 14.0f) * fScale;

	float fX = (float)*(int*)(lpChat + CAMERA_CHAT_WIDTH) * 0.5f + (float)iX - fWidth * 0.5f;
	float fY = (float)iY;

	for (int i = 0; i < iCount; i++)
	{
		float fNextY = fY + fLineHeight;
		float fTextWidth = CUIRender::ToScreenX(fWidth);
		float fTextHeight = CUIRender::ToScreenY(fLineHeight);

		CUIRender::RenderColorQuad(fX, fY, fWidth, fLineHeight, CCameraNew::SetAlpha(Line[i].dwBoxColor, fFade), 1.0f);

		CCameraNew::RenderChatText(Line[i].Text, fX, fNextY, fTextWidth, fTextHeight, fTextScale, CCameraNew::SetAlpha(Line[i].dwTextColor, fFade));

		fY = fNextY;
	}

	return true;
}

// dump 10D17FC0: 1 inside ChatBubbleRange (x 100, or the culling distance of the map with CConfig +0x6B when it is
// smaller or the range is 0), fading over the last min(range, 300) units, 0 outside
float CCameraNew::GetRangeAlpha(float* lpPosition)
{
	float fRange = (float)g_Config.GetChatBubbleRange() * 100.0f;
	BYTE* lpHero = *(BYTE**)(CAMERA_MAIN_HERO);
	float fX = lpPosition[0] - ((float*)(lpHero + CAMERA_CHARACTER_POSITION))[0];
	float fY = lpPosition[1] - ((float*)(lpHero + CAMERA_CHARACTER_POSITION))[1];
	float fCull = (g_Config.GetOption6B() != false) ? gMapFog.GetCullDistance() : 0.0f;

	if (fCull > 0.0f && (0.0f >= fRange || fRange > fCull))
	{
		fRange = fCull;
	}

	if (0.0f >= fRange)
	{
		return 1.0f;
	}

	float fDistance = (float)sqrt((double)(fY * fY + fX * fX));
	float fAlpha = (fRange - fDistance) / ((fRange < 300.0f) ? fRange : 300.0f);

	if (0.0f >= fAlpha)
	{
		return 0.0f;
	}

	return (fAlpha < 1.0f) ? fAlpha : 1.0f;
}

// dump 10D17E90: fade in of 300 ms when the chat box gets an owner or after 500 ms without frames
float CCameraNew::GetFadeIn(BYTE* lpChat)
{
	DWORD dwTime = GetTickCount();
	CAMERA_CHAT_FADE* lpFade = &this->m_ChatFade[lpChat];	// dump 10D17040
	int iOwner = *(int*)(lpChat + CAMERA_CHAT_OWNER);
	DWORD dwStart;

	if (lpFade->iOwner == iOwner && dwTime - lpFade->dwLast <= CAMERA_FADE_KEEP)
	{
		dwStart = lpFade->dwStart;
	}
	else
	{
		lpFade->iOwner = iOwner;
		dwStart = dwTime;
		lpFade->dwStart = dwTime;
	}

	lpFade->dwLast = dwTime;

	DWORD dwPassed = dwTime - dwStart;

	if (dwPassed >= CAMERA_FADE_TIME)
	{
		return 1.0f;
	}

	return (float)dwPassed / 300.0f;
}

// dump 10D181D0: screen size against the hero's with the zoom, 0.5 .. 1
float CCameraNew::GetDistanceScale(float* lpPosition)
{
	BYTE* lpHero = *(BYTE**)(CAMERA_MAIN_HERO);
	float fHeroSize = CCameraNew::GetScreenSize((float*)(lpHero + CAMERA_CHARACTER_POSITION), NULL);

	if (0.0f >= fHeroSize)
	{
		return 1.0f;
	}

	float fZoom = *this->m_lpZoom;

	if (0.0f >= fZoom)
	{
		return 1.0f;
	}

	float fSize = CCameraNew::GetScreenSize(lpPosition, NULL) / fHeroSize;
	float fScale = (this->m_fDefaultZoom / fZoom * fSize - 1.0f) * 0.75f + 1.0f;

	if (fScale > 1.0f)
	{
		return 1.0f;
	}

	if (0.5f > fScale)
	{
		return 0.5f;
	}

	return fScale;
}

// dump 10D18B20: screen distance of 100 units along x and y around the position (projection 0x1627F59); with lpHeight
// also the screen height of 100 units of z
float CCameraNew::GetScreenSize(float* lpPosition, float* lpHeight)
{
	float Point[4][3];
	float fScreenX[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
	float fScreenY[4] = { 0.0f, 0.0f, 0.0f, 0.0f };

	for (int i = 0; i < 4; i++)
	{
		Point[i][0] = lpPosition[0];
		Point[i][1] = lpPosition[1];
		Point[i][2] = lpPosition[2];
	}

	Point[1][0] += 100.0f;
	Point[2][1] += 100.0f;
	Point[3][2] += 100.0f;

	int iCount = (lpHeight != NULL) ? 4 : 3;

	for (int i = 0; i < iCount; i++)
	{
		((tCameraMainProjection)CAMERA_MAIN_PROJECTION)(Point[i], &fScreenX[i], &fScreenY[i]);
	}

	if (lpHeight != NULL)
	{
		*lpHeight = fabsf(fScreenY[3] - fScreenY[0]);
	}

	float fX1 = fScreenX[1] - fScreenX[0];
	float fX2 = fScreenX[2] - fScreenX[0];

	return (float)sqrt((double)(fX2 * fX2 + fX1 * fX1));
}

// dump 10D18390: position of a sprite turned around lpCenter by the view direction of the main (unchanged when the
// direction is too short); the result is a static vector
float* CCameraNew::GetSpritePosition(float* lpPosition, float* lpCenter)
{
	float fDirX = ((float*)CAMERA_MAIN_VIEW_DIR)[1];
	float fDirY = ((float*)CAMERA_MAIN_VIEW_DIR)[0];
	float fLength = (float)sqrt((double)(fDirX * fDirX + fDirY * fDirY)) * 1.4142135f;

	if (0.0001f > fLength)
	{
		return lpPosition;
	}

	float fCos = (fDirX + fDirY) / fLength;
	float fSin = (fDirX - fDirY) / fLength;
	float fX = lpPosition[0] - lpCenter[0];
	float fY = lpPosition[1] - lpCenter[1];

	g_fSpritePosition[0] = fX * fCos + lpCenter[0] - fY * fSin;
	g_fSpritePosition[1] = fX * fSin + lpCenter[1] + fY * fCos;
	g_fSpritePosition[2] = lpPosition[2];

	return g_fSpritePosition;
}

// dump 10D19970: scale of the "_ChatMC" member of a plate (Scaleform helpers of the main), 100 / scale percent
void CCameraNew::SetChatScale(int iValue, float fScale)
{
	__declspec(align(8)) BYTE Member[0x40];
	__declspec(align(8)) BYTE Info[0xE8];

	((void(__thiscall*)(void*))CAMERA_MAIN_GFX_VALUE_CTOR)(Member);

	if (((bool(__thiscall*)(void*, const char*, void*))CAMERA_MAIN_GFX_GET_MEMBER)((void*)iValue, CAMERA_GFX_CHAT_MEMBER, Member) != false
		&& ((bool(__thiscall*)(void*))CAMERA_MAIN_GFX_IS_DISPLAY)(Member) != false)
	{
		((void(__thiscall*)(void*))CAMERA_MAIN_GFX_INFO_CTOR)(Info);

		double dScale = 100.0 / (double)fScale;

		*(WORD*)(Info + CAMERA_GFX_INFO_FLAGS) |= CAMERA_GFX_FLAG_SCALE;
		((double*)(Info + CAMERA_GFX_INFO_SCALE))[0] = dScale;
		((double*)(Info + CAMERA_GFX_INFO_SCALE))[1] = dScale;

		((void(__thiscall*)(void*, void*))CAMERA_MAIN_GFX_SET_INFO)(Member, Info);
	}

	((void(__thiscall*)(void*))CAMERA_MAIN_GFX_VALUE_DTOR)(Member);
}

// dump 10D17DA0: a line for a text that is not empty (UTF-8 of the code page text, 10D76B30)
void CCameraNew::AddChatLine(CAMERA_CHAT_LINE* lpLine, int* lpCount, const char* lpszText, DWORD dwBoxColor, DWORD dwTextColor)
{
	if (lpszText[0] == 0)
	{
		return;
	}

	lpLine[*lpCount].Text = CLanguage::GetTextUtf8(lpszText);
	lpLine[*lpCount].dwBoxColor = dwBoxColor;
	lpLine[*lpCount].dwTextColor = dwTextColor;

	(*lpCount)++;
}

// dump 10D17F40: the space nearest to the middle of the text (the first one on a tie), -1 without a space
int CCameraNew::FindMiddleSpace(const std::string& strText)
{
	int iSize = (int)strText.size();
	int iMiddle = iSize / 2;
	int iFound = -1;

	for (int i = 1; i < iSize - 1; i++)
	{
		if (strText[i] == ' ')
		{
			if (iFound == -1 || abs(i - iMiddle) < abs(iFound - iMiddle))
			{
				iFound = i;
			}
		}
	}

	return iFound;
}

// dump 10D180C0
DWORD CCameraNew::GetNameBoxColor(BYTE btType)
{
	if (btType == 0)
	{
		return 0x321E0A96;
	}

	return (btType == 2 || btType == 8) ? 0x00000096 : 0x50321496;
}

// dump 10D180F0
DWORD CCameraNew::GetNameTextColor(BYTE btType)
{
	if (btType == 0)
	{
		return 0xFFE6E6FF;
	}

	return (btType == 2 || btType == 8) ? 0x001EFFFF : 0x00FFC8FF;
}

// dump 10D18120
DWORD CCameraNew::GetChatBoxColor(BYTE btType)
{
	if (btType == 0)
	{
		return 0x0A1E3296;
	}

	return (btType == 1) ? 0x1E320096 : 0x32000096;
}

// dump 10D18140 (table 10D1817C)
DWORD CCameraNew::GetGuildTextColor(BYTE btType)
{
	switch (btType)
	{
		case 0: return 0x96FFF0FF;
		case 1: return 0x6478FFFF;
		case 2: return 0x8CB4FFFF;
		case 3: return 0xC8DCFFFF;
		case 4: return 0xFF963CFF;
		case 5: return 0xFF501EFF;
	}

	return 0xFF0000FF;
}

// dump 10D17E50: the alpha byte (low byte) times fAlpha, rounded (as the dump, the integer is or'ed with the color)
DWORD CCameraNew::SetAlpha(DWORD dwColor, float fAlpha)
{
	float fScaled = static_cast<float>(dwColor & 0xFF) * fAlpha;
	fScaled = fScaled + 0.5f;
	DWORD dwAlpha = 0xFFFFFFFFu;

	if (fScaled > -1.0f && fScaled < 4294967296.0f)
	{
		dwAlpha = (fScaled < 0.0f) ? 0 : static_cast<DWORD>(fScaled);
	}

	return (dwColor & 0xFFFFFF00) | dwAlpha;
}

// dump 10D18290: centered text (align 1, not bold), red / green / blue 0..255 and alpha 0..1 from 0xRRGGBBAA
void CCameraNew::RenderChatText(const std::string& strText, float fX, float fY, float fWidth, float fHeight, float fScale, DWORD dwColor)
{
	gFontRenderer.RenderText(strText, fX, fY, fWidth, fHeight, fScale, (float)(dwColor >> 24), (float)((dwColor >> 16) & 0xFF),
		(float)((dwColor >> 8) & 0xFF), (float)(dwColor & 0xFF) / 255.0f, 1, false);
}

// dump 10D18C80
void __cdecl CCameraNew::PlateInfoCall(BYTE* lpInfo, BYTE* lpCharacter, int iKey)
{
	gCameraNew.ScalePlate(lpInfo, lpCharacter, iKey);
}

// dump 10D18B00
bool __cdecl CCameraNew::PlateCheckCall(BYTE* lpCharacter, int iKey)
{
	return gCameraNew.IsPlateChanged(lpCharacter, iKey);
}

// 10D18560 calls 10D18AA0 as thiscall on 10EEB438
void __cdecl CCameraNew::PlateMessageCall(int iKey)
{
	gCameraNew.ApplyPlateScale(iKey);
}

// dump 10D184F0 / 10D181A0 (call at 0x1488718): the chat box of the DLL, else the one of the main
void __cdecl CCameraNew::ChatHook(int iX, int iY, BYTE* lpChat)
{
	if (gCameraNew.RenderChat(iX, iY, lpChat) == false)
	{
		((tCameraMainChat)CAMERA_MAIN_CHAT)(iX, iY, lpChat);
	}
}

// dump 10D18530 (call at 0x9EA3D1): the original call (display info of the plate in ecx) and then the scale, with the
// character [ebp - 0xA04] and the plate [ebp - 0xA08] of the main frame
__declspec(naked) void CCameraNew::PlateInfoHook()
{
	__asm
	{
		PUSH ECX;
		PUSH DWORD PTR SS:[ESP + 8];
		CALL DWORD PTR DS:[g_dwPlateInfoCall];
		POP ECX;
		PUSH DWORD PTR SS:[EBP - 0xA08];
		PUSH DWORD PTR SS:[EBP - 0xA04];
		PUSH ECX;
		CALL CCameraNew::PlateInfoCall;
		ADD ESP, 0x0C;
		RETN 4;
	}
}

// dump 10D18560 (call at 0x9EB6C3): the original "setMessage" call, then the stored scale of the plate (ecx)
__declspec(naked) void CCameraNew::PlateMessageHook()
{
	__asm
	{
		PUSH EBX;
		PUSH ESI;
		PUSH DWORD PTR SS:[ESP + 0x18];
		MOV ESI, ECX;
		PUSH DWORD PTR SS:[ESP + 0x18];
		PUSH DWORD PTR SS:[ESP + 0x18];
		PUSH DWORD PTR SS:[ESP + 0x18];
		CALL DWORD PTR DS:[g_dwPlateMessageCall];
		MOV BL, AL;
		PUSH ESI;
		CALL CCameraNew::PlateMessageCall;
		ADD ESP, 4;
		MOV AL, BL;
		POP ESI;
		POP EBX;
		RETN 0x10;
	}
}

// dump 10D18590 (jmp at 0x9EA33F, 11 bytes): a plate whose hover state changed takes the changed path of the main;
// otherwise the two replaced instructions and back
__declspec(naked) void CCameraNew::PlateCheckHook()
{
	__asm
	{
		PUSH DWORD PTR SS:[EBP - 0xA08];
		PUSH DWORD PTR SS:[EBP - 0xA04];
		CALL CCameraNew::PlateCheckCall;
		ADD ESP, 8;
		TEST AL, AL;
		JNE CHANGED;
		MOV EAX, DWORD PTR SS:[EBP - 0x9F8];
		MOVSS XMM0, DWORD PTR DS:[EAX + 0x38];
		JMP DWORD PTR DS:[g_dwPlateSameReturn];
	CHANGED:
		JMP DWORD PTR DS:[g_dwPlateChangedReturn];
	}
}

// dump 10D18510 (calls at 0x162B50B / 0x162B390 of 0x162A71C): the position argument turned by GetSpritePosition around
// [ebp + 8] of the main frame, then the original with the same arguments
__declspec(naked) void CCameraNew::SpriteHook()
{
	__asm
	{
		PUSH DWORD PTR SS:[EBP + 8];
		PUSH DWORD PTR SS:[ESP + 0x0C];
		CALL CCameraNew::GetSpritePosition;
		ADD ESP, 8;
		MOV DWORD PTR SS:[ESP + 8], EAX;
		JMP DWORD PTR DS:[g_dwSpriteCall];
	}
}
