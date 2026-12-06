#include "stdafx.h"
#include "LuaUIModelView.h"
#include "LuaUIWindow.h"
#include "ModelView.h"
#include "CharacterInfo.h"
#include "MainPatch.h"
#include "RankBar.h"
#include "MapAttrExt.h"
#include <algorithm>
#include <cmath>

// S22 IGC_dump.dll sub_10D67BD0.
LuaUIModelView::LuaUIModelView(LuaUIWindow* lpParent, int iId, float fX, float fY, float fWidth, float fHeight) : LuaUIControl(lpParent, iId, fX, fY, fWidth, fHeight)
{
	this->m_fAngle = 0.0f;
	this->m_fSpin = 0.0f;
	this->m_fZoom = 1.0f;
	this->m_bDrag = true;
	this->m_bDragging = false;
	this->m_iSlot = -1;
	this->m_iMonster = -1;
	this->m_iLoadedMonster = -1;
	this->m_iLoadedWorld = -1;
	this->m_fDragMouseX = 0.0f;
	this->m_ullUpdateTime = 0;
}

// S22 IGC_dump.dll sub_10D67C70: slot release, independently of Lua registry.
LuaUIModelView::~LuaUIModelView()
{
	gModelView.Release(this->m_iSlot);
}

// Native10D67C70 releases the slot at destruction. Window close also
// releases it when an SDK userdata outlives its window.
void LuaUIModelView::ReleaseLuaRefs(LuaUIReleaseMode Mode)
{
	LuaUIControl::ReleaseLuaRefs(Mode);

	if (Mode == LuaUIReleaseMode::Close)
	{
		int iSlot = this->m_iSlot;
		this->m_iSlot = -1;
		this->m_iLoadedMonster = -1;
		gModelView.Release(iSlot);
	}
}

// S22 IGC_dump.dll sub_10D67CE0.
bool LuaUIModelView::IsReady() const
{
	return gModelView.IsReady(this->m_iSlot);
}

// S22 IGC_dump.dll sub_10D67CF0: horizontal drag starts only on an inside DOWN.
bool LuaUIModelView::UpdateMouseEvent(UINT uMsg, float fParentX, float fParentY, float fScale)
{
	if (uMsg == WM_LBUTTONDOWN && this->m_bDrag && this->CheckHover(fParentX, fParentY, fScale))
	{
		this->m_bDragging = true;
		this->m_fDragMouseX = static_cast<float>(gCharacterInfo.m_iMouseX);
		return true;
	}

	if (uMsg == WM_LBUTTONUP)
	{
		this->m_bDragging = false;
	}

	return false;
}

// S22 IGC_dump.dll sub_10D67D60: native preview first, custom renderer after.
void LuaUIModelView::Render(float fParentX, float fParentY, float fScale)
{
	gModelView.Render(this->m_iSlot, fParentX + this->m_fX * fScale, fParentY + this->m_fY * fScale, this->m_fWidth * fScale, this->m_fHeight * fScale, this->m_fAngle, this->m_fZoom);
	this->Invoke(this->m_iRenderRef);
}

// S22 IGC_dump.dll sub_10D67E00: reload at world changes, only in main scene.
// Slot allocation and main character construction remain on the UI thread.
void LuaUIModelView::Update()
{
	bool bActive = this->m_lpParent != NULL && this->m_lpParent->IsVisible() && *(int*)MAIN_SCENE == MAIN_SCENE_MAIN;
	int iWorld = *(int*)MAIN_MAP_NUMBER;

	if (this->m_iLoadedMonster >= 0 && (bActive == false || this->m_iLoadedWorld != iWorld))
	{
		gModelView.ClearCharacter(this->m_iSlot);
		this->m_iLoadedMonster = -1;
	}

	if (bActive == false)
	{
		this->m_bDragging = false;
		return;
	}

	if (this->m_iSlot < 0)
	{
		this->m_iSlot = gModelView.Acquire();
	}

	if (this->m_iSlot >= 0 && this->m_iLoadedMonster != this->m_iMonster)
	{
		gModelView.SetMonster(this->m_iSlot, this->m_iMonster);
		this->m_iLoadedMonster = this->m_iMonster;
		this->m_iLoadedWorld = *(int*)MAIN_MAP_NUMBER;
	}

	ULONGLONG ullNow = GetTickCount64();
	float fElapsed = (this->m_ullUpdateTime != 0) ? static_cast<float>(ullNow - this->m_ullUpdateTime) / 1000.0f : 0.0f;

	this->m_ullUpdateTime = ullNow;
	fElapsed = (std::min)(0.25f, fElapsed);

	if (this->m_bDragging)
	{
		if ((GetAsyncKeyState(VK_LBUTTON) & 0x8000) == 0)
		{
			this->m_bDragging = false;
		}
		else
		{
			float fMouseX = static_cast<float>(gCharacterInfo.m_iMouseX);

			this->m_fAngle += (fMouseX - this->m_fDragMouseX) * 2.0f;
			this->m_fDragMouseX = fMouseX;
		}
	}
	else
	{
		this->m_fAngle += fElapsed * this->m_fSpin;
	}

	this->m_fAngle = static_cast<float>(fmod(static_cast<double>(this->m_fAngle), 360.0));
}
