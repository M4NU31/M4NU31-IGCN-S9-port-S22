#include "stdafx.h"
#include "Engine.h"
#include "Config.h"
#include "SpriteRenderer.h"
#include "MathOptimizer.h"
#include "HookManager.h"
#include "LuaConsole.h"

CSpriteRenderer gSpriteRenderer;

// Local ownership of S22 IGC_dump.dll globals10FE1BBC..1BC3/table10EDFEA0.
CSpriteRenderer::CSpriteRenderer() : m_bInitialized(false), m_bReady(false), m_iFirstFree(0), m_bRendering(false), m_bBatchOpen(false), m_bFogConfigured(false), m_Hooks
{
	{MAIN_SPRITE_CREATE, reinterpret_cast<DWORD>(&CSpriteRenderer::CreateSprite), {}},
	{MAIN_SPRITE_DELETE, reinterpret_cast<DWORD>(&CSpriteRenderer::DeleteSprite), {}},
	{MAIN_SPRITES_DELETE, reinterpret_cast<DWORD>(&CSpriteRenderer::DeleteSprites), {}},
	{MAIN_SPRITES_RENDER, reinterpret_cast<DWORD>(&CSpriteRenderer::RenderSprites), {}},
	{MAIN_SPRITE_RENDER, reinterpret_cast<DWORD>(&CSpriteRenderer::RenderSprite), {}},
}
{
}

// S22 IGC_dump.dll sub_10D89C60, preparation before the separate82290 selector.
void CSpriteRenderer::Initialize()
{
	if (this->m_bInitialized != false)
	{
		return;
	}

	this->m_bInitialized = true;
	const BYTE Signature[3] = {0x55, 0x8B, 0xEC};

	for (int i = 0; i < MAX_SPRITE_HOOKS; i++)
	{
		SPRITE_HOOK* lpHook = &this->m_Hooks[i];

		if (memcmp(reinterpret_cast<void*>(lpHook->dwAddress), Signature, sizeof(Signature)) != 0)
		{
			gLuaConsole.Add(LUA_CONSOLE_COLOR_ERROR, "[EngineSprites] sprite routines off: 0x%08X does not start as the client's routine", lpHook->dwAddress);
			return;
		}
	}

	for (int i = 0; i < MAX_SPRITE_HOOKS; i++)
	{
		SPRITE_HOOK* lpHook = &this->m_Hooks[i];
		memcpy(lpHook->OriginalEntry, reinterpret_cast<void*>(lpHook->dwAddress), sizeof(lpHook->OriginalEntry));
	}

	this->m_bReady = true;
}

// S22 IGC_dump.dll sub_10D82290: ready gate, cached Optimize, option
// and native82570 exclusion bit. Preparation alone does not select a path.
void CSpriteRenderer::Select()
{
	if (this->m_bReady == false)
	{
		return;
	}

	this->Apply(gEngine.IsOptimizeEnabled() != false && g_Config.GetEngineSprites() != false && gEngine.IsFeatureAllowed(ENGINE_FEATURE_SPRITES) != false);
}

// S22 IGC_dump.dll sub_10D89FC0, install/restore after selector82290.
void CSpriteRenderer::Apply(bool bEnabled)
{
	if (this->m_bReady == false)
	{
		return;
	}

	for (int i = 0; i < MAX_SPRITE_HOOKS; i++)
	{
		SPRITE_HOOK* lpHook = &this->m_Hooks[i];

		if (bEnabled != false)
		{
			SetOp(lpHook->dwAddress, ASM_JMP, lpHook->dwDestination);
		}
		else
		{
			SetMemory(lpHook->dwAddress, lpHook->OriginalEntry, sizeof(lpHook->OriginalEntry));
		}
	}

	this->m_iFirstFree = 0;
	this->m_bRendering = false;
	this->m_bBatchOpen = false;
}

// S22 IGC_dump.dll sub_10D89960 -> main sub_1467E94; S5 CreateSprite.
// Main1467EAE holds the original pool-limit operand1000, beyond the detour.
int __fastcall CSpriteRenderer::CreateSprite(BYTE* lpSprites, void* lpUnused, int iType, const float* lpPosition, float fScale, const float* lpLight, BYTE* lpOwner, float fRotation, int iSubType, DWORD dwRotationMask, const SPRITE_TEXTURE_ATLAS& Atlas)
{
	int iLimit = *reinterpret_cast<int*>(MAIN_SPRITE_LIMIT);
	int iIndex = gSpriteRenderer.m_iFirstFree;

	for (; iIndex < iLimit; iIndex++)
	{
		BYTE* lpSprite = lpSprites + iIndex * MAIN_OBJECT_BYTES;

		if (*lpSprite != 0)
		{
			continue;
		}

		gSpriteRenderer.m_iFirstFree = iIndex + 1;
		((void(__thiscall*)(BYTE*, BYTE))MAIN_OBJECT_SET_LIVE)(lpSprite, 1);
		*reinterpret_cast<int*>(lpSprite + 0x5C) = iType;
		*reinterpret_cast<int*>(lpSprite + 0x60) = iSubType;
		*reinterpret_cast<float*>(lpSprite + 0xA0) = fScale;
		*reinterpret_cast<BYTE**>(lpSprite + 0x34C) = lpOwner;
		*reinterpret_cast<float*>(lpSprite + 0x16C) = fRotation;
		*reinterpret_cast<DWORD*>(lpSprite + 0x8C) = dwRotationMask;
		*reinterpret_cast<float*>(lpSprite + 0xD0) = 1.0f;

		for (int i = 0; i < 3; i++)
		{
			*reinterpret_cast<float*>(lpSprite + 0x158 + i * sizeof(float)) = lpPosition[i];
		}

		for (int i = 0; i < 3; i++)
		{
			*reinterpret_cast<float*>(lpSprite + 0x110 + i * sizeof(float)) = lpPosition[i];
		}

		for (int i = 0; i < 3; i++)
		{
			*reinterpret_cast<float*>(lpSprite + 0xEC + i * sizeof(float)) = lpLight[i];
		}

		*reinterpret_cast<float*>(lpSprite + 0x90) = static_cast<float>(Atlas.Columns);
		*reinterpret_cast<float*>(lpSprite + 0x94) = static_cast<float>(Atlas.Rows);
		float fDuration = Atlas.FrameDuration;
		int iDuration = (-2147483647 - 1);

		if (fDuration >= -2147483648.0f && fDuration < 2147483648.0f)
		{
			iDuration = static_cast<int>(fDuration);
		}

		*reinterpret_cast<int*>(lpSprite + 0x98) = iDuration;
		return iIndex;
	}

	if (iLimit > gSpriteRenderer.m_iFirstFree)
	{
		gSpriteRenderer.m_iFirstFree = iLimit;
	}

	return 0;
}

// S22 IGC_dump.dll sub_10D89A90 -> main sub_1468259; S5 owner deletion.
// Only Live==1 matches here, while creation/render treat any nonzero as live.
void __fastcall CSpriteRenderer::DeleteSprite(BYTE* lpSprites, void* lpUnused, BYTE* lpOwner)
{
	for (int i = 0; i < MAX_SPRITES; i++)
	{
		BYTE* lpSprite = lpSprites + i * MAIN_OBJECT_BYTES;

		if (*lpSprite == 1 && *reinterpret_cast<BYTE**>(lpSprite + 0x34C) == lpOwner)
		{
			((void(__thiscall*)(BYTE*, BYTE))MAIN_OBJECT_SET_LIVE)(lpSprite, 0);
			*reinterpret_cast<BYTE**>(lpSprite + 0x34C) = NULL;
			gSpriteRenderer.ReleaseSlot(i);
		}
	}
}

// S22 IGC_dump.dll sub_10D89AE0 -> main sub_14681DF; S5 DeleteSprites.
// SetLive performs the main OBJECT cleanup, including already inactive slots.
void __fastcall CSpriteRenderer::DeleteSprites(BYTE* lpSprites, void* lpUnused)
{
	for (int i = 0; i < MAX_SPRITES; i++)
	{
		((void(__thiscall*)(BYTE*, BYTE))MAIN_OBJECT_SET_LIVE)(lpSprites + i * MAIN_OBJECT_BYTES, 0);
	}

	gSpriteRenderer.m_iFirstFree = 0;
}

// S22 IGC_dump.dll sub_10D89BE0: signed minimum for the next allocation.
void CSpriteRenderer::ReleaseSlot(int iIndex)
{
	if (iIndex < this->m_iFirstFree)
	{
		this->m_iFirstFree = iIndex;
	}
}

// S22 IGC_dump.dll sub_10D89BC0: close only an existing grouped GL batch.
void CSpriteRenderer::Flush()
{
	if (this->m_bBatchOpen != false)
	{
		glEnd();
		this->m_bBatchOpen = false;
	}
}

// S22 IGC_dump.dll sub_10D89C00. Subtype2 and FormationMark use alpha test.
SPRITE_RENDER_STATE CSpriteRenderer::GetRenderState(const BYTE* lpSprite)
{
	if (*reinterpret_cast<const int*>(lpSprite + 0x5C) == BITMAP_FORMATION_MARK)
	{
		return SPRITE_RENDER_ALPHA_TEST;
	}

	switch (*reinterpret_cast<const int*>(lpSprite + 0x60))
	{
	case 0:
		return SPRITE_RENDER_ALPHA_BLEND;
	case 1:
		return SPRITE_RENDER_ALPHA_BLEND_MINUS;
	case 2:
		return SPRITE_RENDER_ALPHA_TEST;
	case 3:
		return SPRITE_RENDER_ALPHA_BLEND2;
	case 4:
		return SPRITE_RENDER_ALPHA_RESET;
	default:
		return SPRITE_RENDER_KEEP;
	}
}

// S22 IGC_dump.dll sub_10D89CD0. The main's actual GL-state cache remains
// authoritative; a remembered fog transition also forces a batch boundary.
bool CSpriteRenderer::CanKeepBatch(SPRITE_RENDER_STATE State) const
{
	if (*reinterpret_cast<BYTE*>(MAIN_FOG_ENABLE) != 0 && this->m_bFogConfigured == false)
	{
		return false;
	}

	if (*reinterpret_cast<BYTE*>(MAIN_CULL_FACE_ENABLE) != 0 || *reinterpret_cast<BYTE*>(MAIN_TEXTURE_ENABLE) == 0)
	{
		return false;
	}

	int iBlend = *reinterpret_cast<int*>(MAIN_ALPHA_BLEND);
	bool bDepthMask = *reinterpret_cast<BYTE*>(MAIN_DEPTH_MASK_ENABLE) != 0;
	bool bAlphaTest = *reinterpret_cast<BYTE*>(MAIN_ALPHA_TEST_ENABLE) != 0;

	switch (State)
	{
	case SPRITE_RENDER_ALPHA_TEST:
		return iBlend == 2 && bDepthMask != false && bAlphaTest != false;
	case SPRITE_RENDER_ALPHA_BLEND:
		return iBlend == 3 && bDepthMask == false && bAlphaTest == false;
	case SPRITE_RENDER_ALPHA_BLEND_MINUS:
		return iBlend == 4 && bDepthMask == false && bAlphaTest == false;
	case SPRITE_RENDER_ALPHA_BLEND2:
		return iBlend == 5 && bDepthMask == false && bAlphaTest == false;
	default:
		return false;
	}
}

// S22 IGC_dump.dll sub_10D8A030. State0 leaves the current batch untouched.
void CSpriteRenderer::SetRenderState(SPRITE_RENDER_STATE State)
{
	if (State == SPRITE_RENDER_KEEP)
	{
		return;
	}

	if (this->m_bBatchOpen != false)
	{
		if (this->CanKeepBatch(State) != false)
		{
			return;
		}

		this->Flush();
	}

	switch (State)
	{
	case SPRITE_RENDER_ALPHA_TEST:
		((void(__cdecl*)(bool))MAIN_ENABLE_ALPHA_TEST)(true);
		break;
	case SPRITE_RENDER_ALPHA_BLEND:
		((void(__cdecl*)())MAIN_ENABLE_ALPHA_BLEND)();
		break;
	case SPRITE_RENDER_ALPHA_BLEND_MINUS:
		((void(__cdecl*)())MAIN_ENABLE_ALPHA_BLEND_MINUS)();
		break;
	case SPRITE_RENDER_ALPHA_BLEND2:
		((void(__cdecl*)())MAIN_ENABLE_ALPHA_BLEND2)();
		break;
	case SPRITE_RENDER_ALPHA_RESET:
		((void(__cdecl*)())MAIN_DISABLE_ALPHA_BLEND)();
		((void(__cdecl*)(bool))MAIN_ENABLE_ALPHA_TEST)(true);
		break;
	}

	this->m_bFogConfigured = this->m_bFogConfigured || *reinterpret_cast<BYTE*>(MAIN_FOG_ENABLE) != 0;
}

#pragma float_control(precise, on, push)

// S22 IGC_dump.dll sub_10D89B10 -> main sub_146809A; S5 RenderSprites.
// Pass1 retains sprites at/below350; pass2 deletes at/below300 without draw.
void __stdcall CSpriteRenderer::RenderSprites(BYTE byPass)
{
	gSpriteRenderer.m_bRendering = true;
	gSpriteRenderer.m_bFogConfigured = false;

	for (int i = 0; i < MAX_SPRITES; i++)
	{
		BYTE* lpSprite = reinterpret_cast<BYTE*>(MAIN_SPRITES) + i * MAIN_OBJECT_BYTES;
		float fZ = *reinterpret_cast<float*>(lpSprite + 0x160);

		if (byPass == 1 && fZ > 350.0f)
		{
			continue;
		}

		if (byPass == 2 && fZ <= 300.0f)
		{
			((void(__thiscall*)(BYTE*, BYTE))MAIN_OBJECT_SET_LIVE)(lpSprite, 0);
			gSpriteRenderer.ReleaseSlot(i);
			continue;
		}

		if (*lpSprite != 0)
		{
			gSpriteRenderer.SetRenderState(CSpriteRenderer::GetRenderState(lpSprite));
			CSpriteRenderer::RenderObject(lpSprite);

			if (byPass == 0 || byPass == 2)
			{
				((void(__thiscall*)(BYTE*, BYTE))MAIN_OBJECT_SET_LIVE)(lpSprite, 0);
				gSpriteRenderer.ReleaseSlot(i);
			}
		}
	}

	gSpriteRenderer.Flush();
	gSpriteRenderer.m_bRendering = false;
}

// S22 IGC_dump.dll sub_10D89DA0; S5 RenderSprite(OBJECT*,OBJECT*).
// The atlas descriptor is stored in the original OBJECT's three fields.
void CSpriteRenderer::RenderObject(BYTE* lpSprite)
{
	float* lpFrame = reinterpret_cast<float*>(lpSprite + 0xD0);

	if (*(lpSprite + 0xB) != 0)
	{
		*lpFrame += 0.1f;
		*lpFrame = (*lpFrame > 1.0f) ? 1.0f : *lpFrame;
	}
	else
	{
		*lpFrame -= 0.1f;
		*lpFrame = (*lpFrame < 0.2f) ? 0.2f : *lpFrame;
	}

	int iType = *reinterpret_cast<int*>(lpSprite + 0x5C);
	float fScale = *lpFrame * *reinterpret_cast<float*>(lpSprite + 0xA0);
	BYTE* lpBitmap = ((BYTE*(__thiscall*)(void*, int))MAIN_GET_TEXTURE)(reinterpret_cast<void*>(MAIN_BITMAPS), iType);
	float fWidth = fScale * *reinterpret_cast<float*>(lpBitmap + 0x204);
	float fHeight = fScale * *reinterpret_cast<float*>(lpBitmap + 0x208);
	float fU = 0.0f;
	float fV = 0.0f;
	float fUWidth = 1.0f;
	float fVHeight = 1.0f;

	if (*reinterpret_cast<int*>(lpSprite + 0x5C) == BITMAP_FORMATION_MARK)
	{
		int iSubType = *reinterpret_cast<int*>(lpSprite + 0x60);

		switch (iSubType)
		{
		case 1:
			fU = 0.33f;
			break;
		case 2:
			fU = 0.66f;
			break;
		case 3:
			fV = 0.33f;
			break;
		case 4:
			fU = 0.33f;
			fV = 0.33f;
			break;
		case 5:
			fU = 0.66f;
			fV = 0.33f;
			break;
		case 6:
			fV = 0.66f;
			break;
		case 7:
			fU = 0.33f;
			fV = 0.66f;
			break;
		}

		fWidth = 64.0f;
		fHeight = 64.0f;
		fUWidth = 0.33f;
		fVHeight = 0.33f;
	}
	else
	{
		float fColumns = *reinterpret_cast<float*>(lpSprite + 0x90);
		float fRows = *reinterpret_cast<float*>(lpSprite + 0x94);

		if (fColumns != 1.0f || fRows != 1.0f)
		{
			fUWidth = 1.0f / fColumns;
			fVHeight = 1.0f / fRows;
			float fFrames = fRows * fColumns;
			int iFrames = (-2147483647 - 1);

			if (fFrames >= -2147483648.0f && fFrames < 2147483648.0f)
			{
				iFrames = static_cast<int>(fFrames);
			}

			iFrames = (iFrames > 0) ? iFrames : 1;
			int iDuration = *reinterpret_cast<int*>(lpSprite + 0x98);
			float fTime = *reinterpret_cast<float*>(MAIN_WORLD_TIME);
			int iTime = (-2147483647 - 1);

			if (fTime >= -2147483648.0f && fTime < 2147483648.0f)
			{
				iTime = static_cast<int>(fTime);
			}

			// Native CVTTSS2SI uses INT_MIN outside range; IMUL wraps modulo32.
			DWORD dwPeriod = static_cast<DWORD>(iFrames) * static_cast<DWORD>(iDuration);
			int iPeriod;
			memcpy(&iPeriod, &dwPeriod, sizeof(iPeriod));
			int iFrame = (iTime % iPeriod) / iDuration;
			int iColumns = (-2147483647 - 1);

			if (fColumns >= -2147483648.0f && fColumns < 2147483648.0f)
			{
				iColumns = static_cast<int>(fColumns);
			}

			fU = static_cast<float>(iFrame % iColumns) * fUWidth;
			fV = static_cast<float>(iFrame / iColumns) * fVHeight;
		}
	}

	CSpriteRenderer::RenderSprite(*reinterpret_cast<int*>(lpSprite + 0x5C), reinterpret_cast<float*>(lpSprite + 0x158), fWidth, fHeight, reinterpret_cast<float*>(lpSprite + 0xEC), *reinterpret_cast<float*>(lpSprite + 0x16C), fU, fV, fUWidth, fVHeight, *reinterpret_cast<DWORD*>(lpSprite + 0x8C));
}

// S22 IGC_dump.dll sub_10D893C0 -> main sub_1629FDB; S5 RenderSprite.
// The optimized AngleMatrix helper87DE0 is reused without new math types.
void __cdecl CSpriteRenderer::RenderSprite(int iTexture, const float* lpPosition, float fWidth, float fHeight, const float* lpLight, float fRotation, float fU, float fV, float fUWidth, float fVHeight, DWORD dwRotationMask)
{
	if (gSpriteRenderer.m_bBatchOpen != false && *reinterpret_cast<int*>(MAIN_CACH_TEXTURE) != iTexture)
	{
		gSpriteRenderer.Flush();
	}

	((void(__cdecl*)(int))MAIN_BIND_TEXTURE)(iTexture);
	const float (*lpCamera)[4] = reinterpret_cast<const float(*)[4]>(MAIN_CAMERA_MATRIX);
	float Center[3];

	for (int i = 0; i < 3; i++)
	{
		Center[i] = ((lpPosition[0] * lpCamera[i][0] + lpPosition[1] * lpCamera[i][1]) + lpPosition[2] * lpCamera[i][2]) + lpCamera[i][3];
	}

	fWidth *= 0.5f;
	fHeight *= 0.5f;
	float Quad[4][3];

	if (fRotation == 0.0f)
	{
		Quad[0][0] = Center[0] - fWidth;
		Quad[0][1] = Center[1] - fHeight;
		Quad[0][2] = Center[2];
		Quad[1][0] = Center[0] + fWidth;
		Quad[1][1] = Center[1] - fHeight;
		Quad[1][2] = Center[2];
		Quad[2][0] = Center[0] + fWidth;
		Quad[2][1] = Center[1] + fHeight;
		Quad[2][2] = Center[2];
		Quad[3][0] = Center[0] - fWidth;
		Quad[3][1] = Center[1] + fHeight;
		Quad[3][2] = Center[2];
	}
	else
	{
		float Angle[3] = {(dwRotationMask & SPRITE_ROTATE_X) ? fRotation : 0.0f, (dwRotationMask & SPRITE_ROTATE_Y) ? fRotation : 0.0f, (dwRotationMask & SPRITE_ROTATE_Z) ? fRotation : 0.0f};
		float Matrix[3][4];
		CMathOptimizer::AngleMatrix(Angle, Matrix);
		float X[4] = {-fWidth, fWidth, fWidth, -fWidth};
		float Y[4] = {-fHeight, -fHeight, fHeight, fHeight};

		for (int i = 0; i < 4; i++)
		{
			for (int j = 0; j < 3; j++)
			{
				Quad[i][j] = ((X[i] * Matrix[j][0] + Y[i] * Matrix[j][1]) + 0.0f * Matrix[j][2]) + Center[j];
			}
		}
	}

	float UV[4][2] = {{fU, fV + fVHeight}, {fU + fUWidth, fV + fVHeight}, {fU + fUWidth, fV}, {fU, fV}};

	if (gSpriteRenderer.m_bBatchOpen == false)
	{
		glBegin(GL_QUADS);
		gSpriteRenderer.m_bBatchOpen = gSpriteRenderer.m_bRendering;
	}

	BYTE* lpBitmap = ((BYTE*(__thiscall*)(void*, int))MAIN_GET_TEXTURE)(reinterpret_cast<void*>(MAIN_BITMAPS), iTexture);

	if (*(lpBitmap + 0x214) == 3)
	{
		glColor3fv(lpLight);
	}
	else
	{
		float fAlpha = (iTexture == BITMAP_BLOOD1 || iTexture == BITMAP_FONT_HIT) ? 1.0f : lpLight[0];
		glColor4f(lpLight[0], lpLight[1], lpLight[2], fAlpha);
	}

	for (int i = 0; i < 4; i++)
	{
		glTexCoord2f(UV[i][0], UV[i][1]);
		glVertex3fv(Quad[i]);
	}

	if (gSpriteRenderer.m_bBatchOpen == false)
	{
		glEnd();
	}
}

#pragma float_control(pop)
