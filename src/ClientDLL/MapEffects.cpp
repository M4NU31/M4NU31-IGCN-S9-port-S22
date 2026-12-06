#include "stdafx.h"
#include "MapEffects.h"
#include "MainGame.h"

CMapEffects gMapEffects;

// Local SDK initialization of native zero-initialized light/sound globals.
CMapEffects::CMapEffects()
{
	this->m_iPendingLights = 0;
	this->m_iRenderLights = 0;
	this->m_bRepeatedLights = false;
	this->m_iLoopSounds = 0;
}

// S22 IGC_dump.dll sub_10D29640: deduplicate by exact XY/radius, replace
// RGB in place, retain insertion order and the original256-entry bound.
void CMapEffects::AddTerrainLight(float fX, float fY, float fRed, float fGreen, float fBlue, int iRadius)
{
	int i = 0;

	for (; i < this->m_iPendingLights; i++)
	{
		MAP_TERRAIN_LIGHT* lpLight = &this->m_PendingLights[i];

		if (lpLight->fX == fX && lpLight->fY == fY && lpLight->iRadius == iRadius)
		{
			break;
		}
	}

	if (i == this->m_iPendingLights)
	{
		if (this->m_iPendingLights >= MAX_MAP_TERRAIN_LIGHTS)
		{
			return;
		}

		this->m_iPendingLights++;
	}

	MAP_TERRAIN_LIGHT* lpLight = &this->m_PendingLights[i];

	lpLight->fX = fX;
	lpLight->fY = fY;
	lpLight->Light[0] = fRed;
	lpLight->Light[1] = fGreen;
	lpLight->Light[2] = fBlue;
	lpLight->iRadius = iRadius;
}

// S22 IGC_dump.dll sub_10D26FE0: consume pending lights; repeat that buffer
// once on an empty pass, then clear the render count. Main owns terrain math.
void CMapEffects::RenderTerrainLights()
{
	if (this->m_iPendingLights > 0)
	{
		this->m_iRenderLights = this->m_iPendingLights;

		memcpy(this->m_RenderLights, this->m_PendingLights, this->m_iPendingLights * sizeof(MAP_TERRAIN_LIGHT));

		this->m_iPendingLights = 0;
		this->m_bRepeatedLights = false;
	}
	else if (this->m_bRepeatedLights == false)
	{
		this->m_bRepeatedLights = true;
	}
	else
	{
		this->m_iRenderLights = 0;
	}

	for (int i = 0; i < this->m_iRenderLights; i++)
	{
		MAP_TERRAIN_LIGHT* lpLight = &this->m_RenderLights[i];

		((void(__cdecl*)(float, float, float*, int, float*))MAIN_ADD_TERRAIN_LIGHT)(lpLight->fX, lpLight->fY, lpLight->Light, lpLight->iRadius, reinterpret_cast<float*>(MAIN_TERRAIN_LIGHT));
	}
}

// S22 IGC_dump.dll sub_10D295D0: loop calls renew a250ms lease. A full
//32-entry lease table rejects an additional loop without calling main.
void CMapEffects::PlaySound(int iSound, bool bLoop)
{
	if (bLoop != false)
	{
		int i = 0;

		for (; i < this->m_iLoopSounds; i++)
		{
			if (this->m_LoopSounds[i].iSound == iSound)
			{
				break;
			}
		}

		if (i == this->m_iLoopSounds)
		{
			if (this->m_iLoopSounds == MAX_MAP_LOOP_SOUNDS)
			{
				return;
			}

			this->m_LoopSounds[i].iSound = iSound;
			this->m_iLoopSounds++;
		}

		this->m_LoopSounds[i].dwLastUsed = GetTickCount();
	}

	((void(__cdecl*)(int, BYTE*, bool))MAIN_PLAY_SOUND)(iSound, NULL, bLoop);
}

// S22 IGC_dump.dll sub_10D29F40: stop expired loops and replace their slot
// with the last lease, checking the replacement before advancing.
void CMapEffects::UpdateSounds()
{
	DWORD dwNow = GetTickCount();
	int i = 0;

	while (i < this->m_iLoopSounds)
	{
		MAP_LOOP_SOUND* lpSound = &this->m_LoopSounds[i];

		if (dwNow - lpSound->dwLastUsed > MAP_LOOP_SOUND_LEASE_MS)
		{
			((void(__cdecl*)(int))MAIN_STOP_SOUND)(lpSound->iSound);

			this->m_iLoopSounds--;
			this->m_LoopSounds[i] = this->m_LoopSounds[this->m_iLoopSounds];
		}
		else
		{
			i++;
		}
	}
}

// Local lifecycle correction for native295D0/29F40 and sceneBBFE0: disabling
// custom maps skips future expiry ticks, so stop their outstanding loops now.
void CMapEffects::StopSounds()
{
	for (int i = 0; i < this->m_iLoopSounds; i++)
	{
		((void(__cdecl*)(int))MAIN_STOP_SOUND)(this->m_LoopSounds[i].iSound);
	}

	this->m_iLoopSounds = 0;
}
