#include "stdafx.h"
#include "ShadowRenderer.h"
#include "Config.h"
#include "HookManager.h"
#include "MainGame.h"
#include "MainModel.h"
#include "MapAttrExt.h"

CShadowRenderer gShadowRenderer;

// S22 IGC_dump.dll sub_10D815D0, object10FDB4D8.
CShadowRenderer::CShadowRenderer()
{
	this->m_bInitialized = false;
	this->m_iMode = 0;
	this->m_iConfiguredMode = 0;
	this->m_fAlpha = 1.0f;
	this->m_bStencil = false;
	this->m_uiStencilReference = 252;
	this->m_bRefreshStencil = true;
	this->m_dwFrameTime = GetTickCount();
	memset(this->m_SavedColor, 0, sizeof(this->m_SavedColor));
	this->m_bRestoreColor = false;
	this->m_bDisableBlend = false;
	this->m_lpClientActiveTexture = NULL;
	this->m_lpBindBuffer = NULL;
}

// S22 IGC_dump.dll sub_10D818B0, including sub_10D823B0 proc validation.
void CShadowRenderer::Initialize()
{
	if (this->m_bInitialized != false)
	{
		return;
	}

	int iAlpha = g_Config.GetShadowAlpha();
	iAlpha = (iAlpha < 0) ? 0 : iAlpha;
	iAlpha = (iAlpha > 100) ? 100 : iAlpha;
	this->m_fAlpha = static_cast<float>(iAlpha) / 100.0f;
	this->m_iConfiguredMode = (g_Config.GetShadowMode() == 1 || iAlpha < 2) ? 1 : 0;
	this->m_iMode = this->m_iConfiguredMode;

	GLint iStencilBits = 0;
	glGetIntegerv(GL_STENCIL_BITS, &iStencilBits);
	this->m_bStencil = g_Config.GetShadowStencil() != false && this->m_fAlpha < 1.0f && iStencilBits > 0;

	PROC lpClientActiveTexture = wglGetProcAddress("glClientActiveTexture");
	PROC lpBindBuffer = wglGetProcAddress("glBindBuffer");

	if (reinterpret_cast<DWORD>(lpClientActiveTexture) > 3 && reinterpret_cast<DWORD>(lpClientActiveTexture) != 0xFFFFFFFF)
	{
		this->m_lpClientActiveTexture = reinterpret_cast<GLEEPFNGLCLIENTACTIVETEXTUREPROC>(lpClientActiveTexture);
	}

	if (reinterpret_cast<DWORD>(lpBindBuffer) > 3 && reinterpret_cast<DWORD>(lpBindBuffer) != 0xFFFFFFFF)
	{
		this->m_lpBindBuffer = reinterpret_cast<GLEEPFNGLBINDBUFFERPROC>(lpBindBuffer);
	}

	this->m_Vertices.reserve(49152);
	this->m_bInitialized = true;
	SetOp(MAIN_RENDER_BODY_SHADOW, ASM_JMP, reinterpret_cast<DWORD>(&CShadowRenderer::RenderBodyShadowHook));
}

// S22 IGC_dump.dll sub_10D16D20 -> sub_10D81E50.
void CShadowRenderer::SetDisabled(bool bDisabled)
{
	if (bDisabled != (this->m_iMode == 1))
	{
		this->m_iMode = (this->m_iMode == 1) ? this->m_iConfiguredMode : 1;
	}
}

// S22 IGC_dump.dll sub_10D81A00, called after Reconnect at sub_10DBBF80.
void CShadowRenderer::FrameTick()
{
	this->m_bRefreshStencil = true;
	this->m_dwFrameTime = GetTickCount();
}

// S22 IGC_dump.dll sub_10D81630.
bool CShadowRenderer::Begin()
{
	bool bReplaceStencil = true;
	this->m_bRestoreColor = false;
	this->m_bDisableBlend = false;

	if (this->m_fAlpha != 1.0f)
	{
		if (*(int*)MAIN_ALPHA_BLEND == 0)
		{
			glEnable(GL_BLEND);
			glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
			glColor4f(0.0f, 0.0f, 0.0f, this->m_fAlpha);
			this->m_bDisableBlend = true;
		}
		else
		{
			glGetFloatv(GL_CURRENT_COLOR, this->m_SavedColor);

			float fAlpha = this->m_SavedColor[3] / 0.7f;
			fAlpha = (fAlpha < 1.0f) ? fAlpha : 1.0f;
			bReplaceStencil = fAlpha >= 1.0f;
			fAlpha *= this->m_fAlpha;

			if (fAlpha < 0.02f)
			{
				return false;
			}

			glColor4f(this->m_SavedColor[0], this->m_SavedColor[1], this->m_SavedColor[2], fAlpha);
			this->m_bRestoreColor = true;
		}
	}

	if (this->m_bStencil != false)
	{
		if (this->m_bRefreshStencil == false && GetTickCount() - this->m_dwFrameTime > 250)
		{
			this->m_bRefreshStencil = true;
		}

		glStencilMask(0xFC);

		if (this->m_bRefreshStencil != false)
		{
			this->m_uiStencilReference += 4;
			this->m_bRefreshStencil = false;

			if (this->m_uiStencilReference > 252)
			{
				glClear(GL_STENCIL_BUFFER_BIT);
				this->m_uiStencilReference = 4;
			}
		}

		glEnable(GL_STENCIL_TEST);
		glStencilFunc(GL_NOTEQUAL, this->m_uiStencilReference, 0xFC);
		glStencilOp(GL_KEEP, GL_KEEP, (bReplaceStencil != false) ? GL_REPLACE : GL_KEEP);
	}

	return true;
}

// S22 IGC_dump.dll sub_10D817C0.
void CShadowRenderer::End()
{
	if (this->m_bStencil != false)
	{
		glDisable(GL_STENCIL_TEST);
		glStencilMask(0xFF);
		glStencilOp(GL_KEEP, GL_REPLACE, GL_REPLACE);
	}

	if (this->m_bDisableBlend != false)
	{
		glDisable(GL_BLEND);
		glColor4f(0.0f, 0.0f, 0.0f, 1.0f);
		this->m_bDisableBlend = false;
	}

	if (this->m_bRestoreColor != false)
	{
		glColor4f(this->m_SavedColor[0], this->m_SavedColor[1], this->m_SavedColor[2], this->m_SavedColor[3]);
		this->m_bRestoreColor = false;
	}
}

// S22 IGC_dump.dll sub_10D81880. Fastcall's unused EDX preserves the main's
// thiscall BMD owner in ECX and the five stack arguments (callee pops20).
void __fastcall CShadowRenderer::RenderBodyShadowHook(BYTE* lpModel, void* lpUnused, int iBlendMesh, int iHiddenMesh, int iStartMesh, int iEndMesh, int iHeightOffset)
{
	gShadowRenderer.RenderBodyShadow(lpModel, iBlendMesh, iHiddenMesh, iStartMesh, iEndMesh, iHeightOffset);
}

// S22 IGC_dump.dll sub_10D81A20. S5 BMD::RenderBodyShadow supplies identity;
// all SDK offsets, mesh strides, projection and GL order are native S22.
void CShadowRenderer::RenderBodyShadow(BYTE* lpModel, int iBlendMesh, int iHiddenMesh, int iStartMesh, int iEndMesh, int iHeightOffset)
{
	if (this->m_iMode == 1)
	{
		return;
	}

	int iNumMeshs = *reinterpret_cast<short*>(lpModel + 0x24);
	BYTE* lpMeshs = *reinterpret_cast<BYTE**>(lpModel + 0x28);

	if (iNumMeshs <= 0 || lpMeshs == NULL)
	{
		return;
	}

	iStartMesh = (iStartMesh == -1) ? 0 : iStartMesh;
	iEndMesh = (iEndMesh == -1) ? iNumMeshs : iEndMesh;
	iStartMesh = (iStartMesh < 0) ? 0 : iStartMesh;
	iEndMesh = (iEndMesh > iNumMeshs) ? iNumMeshs : iEndMesh;

	int iWorld = *(int*)MAIN_MAP_NUMBER;
	float fShadowOffset = (((BOOL(__cdecl*)(int))MAIN_IN_BATTLE_CASTLE)(iWorld) != false) ? 2500.0f : 2000.0f;
	float* lpBodyOrigin = reinterpret_cast<float*>(lpModel + 0x78);
	bool bHeightReady = ((bool(__cdecl*)(int))MAIN_IS_AQUILA_MAP)(iWorld);
	float fHeight = (bHeightReady != false) ? lpBodyOrigin[2] + 10.0f + static_cast<float>(iHeightOffset) : 0.0f;
	size_t iFloatCount = 0;

	for (int iMesh = iStartMesh; iMesh < iEndMesh; iMesh++)
	{
		if (iMesh == iHiddenMesh)
		{
			continue;
		}

		BYTE* lpMesh = lpMeshs + iMesh * 32;
		int iNumTriangles = *reinterpret_cast<short*>(lpMesh + 0x0A);
		int iTexture = *reinterpret_cast<short*>(lpMesh + 0x02);
		BYTE* lpTriangles = *reinterpret_cast<BYTE**>(lpMesh + 0x18);

		if (iNumTriangles <= 0 || iTexture == iBlendMesh || lpTriangles == NULL)
		{
			continue;
		}

		size_t iMeshStart = iFloatCount;
		size_t iRequired = iFloatCount + iNumTriangles * 12;

		if (this->m_Vertices.size() < iRequired)
		{
			this->m_Vertices.resize(iRequired);
		}

		float* lpVertices = reinterpret_cast<float*>(MAIN_VERTEX_TRANSFORM + iMesh * 180000);

		for (int iTriangle = 0; iTriangle < iNumTriangles; iTriangle++)
		{
			BYTE* lpTriangle = lpTriangles + iTriangle * 36;
			int iPolygon = *reinterpret_cast<signed char*>(lpTriangle);
			iPolygon = (iPolygon > 4) ? 4 : iPolygon;

			for (int iCorner = 0; iCorner < iPolygon; iCorner++)
			{
				int iVertex = *reinterpret_cast<short*>(lpTriangle + 2 + iCorner * 2);
				float* lpVertex = lpVertices + iVertex * 3;
				float fX = lpVertex[0] - lpBodyOrigin[0];
				float fY = lpVertex[1] - lpBodyOrigin[1];
				float fZ = lpVertex[2] - lpBodyOrigin[2];
				fX = ((fX + fShadowOffset) * fZ / (fZ - 4000.0f)) + fX;
				fX += lpBodyOrigin[0];
				fY += lpBodyOrigin[1];

				if (bHeightReady == false)
				{
					fHeight = ((float(__cdecl*)(float, float))MAIN_TERRAIN_HEIGHT)(fX, fY) + 2.0f + static_cast<float>(iHeightOffset);
					bHeightReady = true;
				}

				this->m_Vertices[iFloatCount++] = fX;
				this->m_Vertices[iFloatCount++] = fY;
				this->m_Vertices[iFloatCount++] = fHeight;
			}
		}

		iFloatCount -= (iFloatCount - iMeshStart) % 9;
	}

	((void(__cdecl*)(int))MAIN_DISABLE_TEXTURE)(0);
	((void(__cdecl*)())MAIN_DISABLE_DEPTH_MASK)();
	((void(__thiscall*)(BYTE*, float))MAIN_BEGIN_MODEL_RENDER)(lpModel, 1.0f);

	if (iFloatCount >= 9 && this->Begin() != false)
	{
		glPushClientAttrib(GL_CLIENT_VERTEX_ARRAY_BIT);

		if (this->m_lpClientActiveTexture != NULL)
		{
			this->m_lpClientActiveTexture(GL_TEXTURE0);
		}

		if (this->m_lpBindBuffer != NULL)
		{
			this->m_lpBindBuffer(GL_ARRAY_BUFFER, 0);
		}

		glDisableClientState(GL_COLOR_ARRAY);
		glDisableClientState(GL_NORMAL_ARRAY);
		glDisableClientState(GL_TEXTURE_COORD_ARRAY);
		glEnableClientState(GL_VERTEX_ARRAY);
		glVertexPointer(3, GL_FLOAT, 0, this->m_Vertices.data());
		glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(iFloatCount / 3));
		glPopClientAttrib();
		this->End();
	}

	((void(__thiscall*)(BYTE*))MAIN_END_MODEL_RENDER)(lpModel);
	((void(__cdecl*)())MAIN_ENABLE_DEPTH_MASK)();
}
