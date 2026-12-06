#include "stdafx.h"
#include "Engine.h"
#include "DecalRenderer.h"
#include "Config.h"
#include "HookManager.h"
#include "MainGame.h"
#include "MapAttrExt.h"
#include "CharacterInfo.h"
#include "UIRender.h"

CDecalRenderer gDecalRenderer;

// Local ownership for S22 IGC_dump.dll sub_10D81F00 decal fields and scratch
// vector10FDB548/column array10FDB560, consumed by sub_10D828B0.
CDecalRenderer::CDecalRenderer()
{
	this->m_bInitialized = false;
	this->m_bReduced = false;
	memset(this->m_OriginalEntry, 0, sizeof(this->m_OriginalEntry));
	memset(this->m_Columns, 0, sizeof(this->m_Columns));
	this->m_lpClientActiveTexture = NULL;
	this->m_lpBindBuffer = NULL;
}

// S22 IGC_dump.dll sub_10D82430/10D832B0, decal backup and GL setup;
// sub_10D823B0 rejects GL proc sentinels0/1/2/3/-1.
void CDecalRenderer::Initialize()
{
	if (this->m_bInitialized != false)
	{
		return;
	}

	memcpy(this->m_OriginalEntry, reinterpret_cast<void*>(MAIN_RENDER_TERRAIN_ALPHA_BITMAP), sizeof(this->m_OriginalEntry));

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

	this->m_bInitialized = true;
}

// S22 IGC_dump.dll sub_10D82590. Updates before initialization are retained.
void CDecalRenderer::SetReduced(bool bReduced)
{
	this->m_bReduced = bReduced;

	if (this->m_bInitialized != false)
	{
		this->Apply();
	}
}

// S22 IGC_dump.dll sub_10D81FA0, reduced effects or cached selection/bit0.
void CDecalRenderer::Apply()
{
	if (this->m_bReduced != false)
	{
		BYTE Code[5];
		memcpy(Code, this->m_OriginalEntry, sizeof(Code));
		Code[0] = ASM_RETN;
		SetMemory(MAIN_RENDER_TERRAIN_ALPHA_BITMAP, Code, sizeof(Code));
	}
	else if (gEngine.IsOptimizeEnabled() != false && g_Config.GetEngineDecal() != false && gEngine.IsFeatureAllowed(ENGINE_FEATURE_DECAL) != false)
	{
		SetOp(MAIN_RENDER_TERRAIN_ALPHA_BITMAP, ASM_JMP, reinterpret_cast<DWORD>(&CDecalRenderer::RenderTerrainAlphaBitmap));
	}
	else
	{
		SetMemory(MAIN_RENDER_TERRAIN_ALPHA_BITMAP, this->m_OriginalEntry, sizeof(this->m_OriginalEntry));
	}
}

// S22 IGC_dump.dll sub_10D82840, signed64-bit intermediate tile interval.
bool CDecalRenderer::ClipRange(int iCenter, int iRadius, int* lpMin, int* lpMax)
{
	LONGLONG llMin = static_cast<LONGLONG>(iCenter) - iRadius;
	LONGLONG llMax = static_cast<LONGLONG>(iCenter) + iRadius;
	*lpMin = (llMin <= 0) ? 0 : static_cast<int>(llMin);
	*lpMax = (llMax >= 254) ? 254 : static_cast<int>(llMax);

	return iRadius >= 0 && *lpMin <= *lpMax;
}

// S22 IGC_dump.dll sub_10D82750. S5 names FrustrumX/Y are retained;
// finite camera corners are expressed in terrain tiles, with a one-tile pad.
void CDecalRenderer::ClipFrustrumBounds(const float* lpFrustrum, int* lpMin, int* lpMax)
{
	for (int n = 0; n < 4; n++)
	{
		if (!(lpFrustrum[n] >= -1000000.0f && lpFrustrum[n] <= 1000000.0f))
		{
			return;
		}
	}

	float fMin = (lpFrustrum[1] < lpFrustrum[0]) ? lpFrustrum[1] : lpFrustrum[0];
	fMin = (lpFrustrum[2] < fMin) ? lpFrustrum[2] : fMin;
	fMin = (lpFrustrum[3] < fMin) ? lpFrustrum[3] : fMin;
	float fMax = (lpFrustrum[1] > lpFrustrum[0]) ? lpFrustrum[1] : lpFrustrum[0];
	fMax = (lpFrustrum[2] > fMax) ? lpFrustrum[2] : fMax;
	fMax = (lpFrustrum[3] > fMax) ? lpFrustrum[3] : fMax;

	int iMin = static_cast<int>(floor(static_cast<double>(fMin))) - 1;
	int iMax = static_cast<int>(floor(static_cast<double>(fMax))) + 1;
	*lpMin = (iMin > *lpMin) ? iMin : *lpMin;
	*lpMax = (iMax < *lpMax) ? iMax : *lpMax;
}

// S22 IGC_dump.dll sub_10D828B0, tile-center cross-product loop82E86..82EFC;
// S5 ZzzLodTerrain.cpp TestFrustrum2D supplies the original helper identity.
bool CDecalRenderer::TestFrustrum2D(const float* lpFrustrumX, const float* lpFrustrumY, float fX, float fY)
{
	int iPrevious = 3;

	for (int n = 0; n < 4; n++)
	{
		float fCross = (lpFrustrumX[n] - fX) * (lpFrustrumY[iPrevious] - fY) - (lpFrustrumX[iPrevious] - fX) * (lpFrustrumY[n] - fY);

		if (fCross <= 0.0f)
		{
			return false;
		}

		iPrevious = n;
	}

	return true;
}

// S22 IGC_dump.dll sub_10D828B0,82A70 and82E54, equivalent main14AB7DF.
bool CDecalRenderer::IsTileDrawable(int iWorld, int iX, int iY)
{
	int iIndex = iY * 256 + iX;
	WORD wWall = reinterpret_cast<WORD*>(MAIN_TERRAIN_WALL)[iIndex];

	if ((wWall & TW_ATT1) != 0)
	{
		return false;
	}

	return iWorld != WD141_TORMENTED_ISLAND || ((wWall & TW_NOGROUND) == 0 && reinterpret_cast<BYTE*>(MAIN_TERRAIN_LAYER1)[iIndex] != 14);
}

// S22 IGC_dump.dll sub_10D828B0 complete; color helper sub_10D832E0.
// Main AngleMatrix keeps the existing float[3]/float[3][4] SDK contract.
void __cdecl CDecalRenderer::RenderTerrainAlphaBitmap(int iTexture, float fX, float fY, float fSizeX, float fSizeY, float* lpLight, float fRotation, float fAlpha, float fHeight, bool bTerrainHeight, bool bFlipV)
{
	if (fAlpha == 1.0f)
	{
		glColor3f(lpLight[0], lpLight[1], lpLight[2]);
	}
	else
	{
		glColor4f(lpLight[0], lpLight[1], lpLight[2], fAlpha);
	}

	float Angle[3] = { 0.0f, 0.0f, fRotation };
	float Matrix[3][4];
	((void(__cdecl*)(float*, float*))MAIN_ANGLE_MATRIX)(Angle, &Matrix[0][0]);
	((void(__cdecl*)(int))MAIN_BIND_TEXTURE)(iTexture);

	float fTileX = fX / 100.0f;
	float fTileY = fY / 100.0f;
	int iCenterX = static_cast<int>(fTileX);
	int iCenterY = static_cast<int>(fTileY);
	float fSize = (fSizeX > fSizeY) ? fSizeX : fSizeY;
	float fOffsetX = (static_cast<float>(iCenterX) - fTileX) + fSize * 0.5f;
	float fOffsetY = (static_cast<float>(iCenterY) - fTileY) + fSize * 0.5f;
	float fScale = 1.0f / fSize;
	int iRadius = static_cast<int>(fSize) + 1;
	int iMinX;
	int iMaxX;
	int iMinY;
	int iMaxY;

	if (CDecalRenderer::ClipRange(iCenterX, iRadius, &iMinX, &iMaxX) == false || CDecalRenderer::ClipRange(iCenterY, iRadius, &iMinY, &iMaxY) == false)
	{
		return;
	}

	int iWorld = *(int*)MAIN_MAP_NUMBER;
	int iLastX = -1;
	int iLastY = -1;

	for (int iY = iMaxY; iY >= iMinY && iLastY == -1; iY--)
	{
		for (int iX = iMaxX; iX >= iMinX; iX--)
		{
			if (CDecalRenderer::IsTileDrawable(iWorld, iX, iY) != false)
			{
				iLastX = iX;
				iLastY = iY;
				break;
			}
		}
	}

	if (iLastY == -1)
	{
		return;
	}

	float fAspect = fSizeX / fSizeY;
	int iScene = *(int*)MAIN_SCENE;
	bool bCull = bTerrainHeight == false || iScene < 1 || iScene > 4;
	float FrustrumX[4];
	float FrustrumY[4];
	memcpy(FrustrumX, reinterpret_cast<float*>(MAIN_FRUSTRUM_X), sizeof(FrustrumX));
	memcpy(FrustrumY, reinterpret_cast<float*>(MAIN_FRUSTRUM_Y), sizeof(FrustrumY));

	if (bCull != false)
	{
		CDecalRenderer::ClipFrustrumBounds(FrustrumX, &iMinX, &iMaxX);
		CDecalRenderer::ClipFrustrumBounds(FrustrumY, &iMinY, &iMaxY);
	}

	size_t iVertexCount = 0;

	if (iMinX <= iMaxX && iMinY <= iMaxY)
	{
		for (int iX = iMinX; iX <= iMaxX; iX++)
		{
			TERRAIN_DECAL_COLUMN* lpColumn = &gDecalRenderer.m_Columns[iX];
			float fU0 = (static_cast<float>(iX - iCenterX) + fOffsetX) * fScale - 0.5f;
			float fU1 = (static_cast<float>(iX - iCenterX) + fOffsetX + 1.0f) * fScale - 0.5f;
			lpColumn->U0 = Matrix[0][0] * fU0;
			lpColumn->U1 = Matrix[0][0] * fU1;
			lpColumn->V0 = Matrix[1][0] * fU0;
			lpColumn->V1 = Matrix[1][0] * fU1;
			lpColumn->X0 = static_cast<float>(iX) * 100.0f;
			lpColumn->X1 = lpColumn->X0 + 100.0f;
		}

		size_t iRequired = static_cast<size_t>(iMaxX - iMinX + 1) * (iMaxY - iMinY + 1) * 6;

		if (gDecalRenderer.m_Vertices.size() < iRequired)
		{
			gDecalRenderer.m_Vertices.resize(iRequired);
		}

		float* lpTerrainHeight = reinterpret_cast<float*>(MAIN_TERRAIN_HEIGHT_PRIMARY);

		for (int iY = iMinY; iY <= iMaxY; iY++)
		{
			float fV0 = (static_cast<float>(iY - iCenterY) + fOffsetY) * fScale - 0.5f;
			float fV1 = (static_cast<float>(iY - iCenterY) + fOffsetY + 1.0f) * fScale - 0.5f;
			float fU0 = Matrix[0][1] * fV0;
			float fU1 = Matrix[0][1] * fV1;
			float fTextureV0 = Matrix[1][1] * fV0;
			float fTextureV1 = Matrix[1][1] * fV1;
			float fWorldY0 = static_cast<float>(iY) * 100.0f;
			float fWorldY1 = fWorldY0 + 100.0f;

			for (int iX = iMinX; iX <= iMaxX; iX++)
			{
				if (CDecalRenderer::IsTileDrawable(iWorld, iX, iY) == false || (bCull != false && CDecalRenderer::TestFrustrum2D(FrustrumX, FrustrumY, static_cast<float>(iX) + 0.5f, static_cast<float>(iY) + 0.5f) == false))
				{
					continue;
				}

				TERRAIN_DECAL_COLUMN* lpColumn = &gDecalRenderer.m_Columns[iX];
				TERRAIN_DECAL_VERTEX* lpVertex = gDecalRenderer.m_Vertices.data() + iVertexCount;
				int iIndex = iY * 256 + iX;
				float fTexV0 = (lpColumn->V0 + fTextureV0) + 0.5f;
				float fTexV1 = (lpColumn->V1 + fTextureV0) + 0.5f;
				float fTexV2 = (lpColumn->V1 + fTextureV1) + 0.5f;
				float fTexV3 = (lpColumn->V0 + fTextureV1) + 0.5f;
				lpVertex[0] = { (lpColumn->U0 + fU0) * fAspect + 0.5f, (bFlipV != false) ? 1.0f - fTexV0 : fTexV0, lpColumn->X0, fWorldY0, (bTerrainHeight != false) ? fHeight + lpTerrainHeight[iIndex] : fHeight };
				lpVertex[1] = { (lpColumn->U1 + fU0) * fAspect + 0.5f, (bFlipV != false) ? 1.0f - fTexV1 : fTexV1, lpColumn->X1, fWorldY0, (bTerrainHeight != false) ? fHeight + lpTerrainHeight[iIndex + 1] : fHeight };
				lpVertex[2] = { (lpColumn->U1 + fU1) * fAspect + 0.5f, (bFlipV != false) ? 1.0f - fTexV2 : fTexV2, lpColumn->X1, fWorldY1, (bTerrainHeight != false) ? fHeight + lpTerrainHeight[iIndex + 257] : fHeight };
				lpVertex[5] = { (lpColumn->U0 + fU1) * fAspect + 0.5f, (bFlipV != false) ? 1.0f - fTexV3 : fTexV3, lpColumn->X0, fWorldY1, (bTerrainHeight != false) ? fHeight + lpTerrainHeight[iIndex + 256] : fHeight };
				lpVertex[3] = lpVertex[0];
				lpVertex[4] = lpVertex[2];
				iVertexCount += 6;
			}
		}

		if (iVertexCount != 0)
		{
			glPushClientAttrib(GL_CLIENT_VERTEX_ARRAY_BIT);

			if (gDecalRenderer.m_lpClientActiveTexture != NULL)
			{
				gDecalRenderer.m_lpClientActiveTexture(GL_TEXTURE0);
			}

			if (gDecalRenderer.m_lpBindBuffer != NULL)
			{
				gDecalRenderer.m_lpBindBuffer(GL_ARRAY_BUFFER, 0);
			}

			glDisableClientState(GL_COLOR_ARRAY);
			glDisableClientState(GL_NORMAL_ARRAY);
			glEnableClientState(GL_TEXTURE_COORD_ARRAY);
			glEnableClientState(GL_VERTEX_ARRAY);
			glTexCoordPointer(2, GL_FLOAT, sizeof(TERRAIN_DECAL_VERTEX), &gDecalRenderer.m_Vertices[0].U);
			glVertexPointer(3, GL_FLOAT, sizeof(TERRAIN_DECAL_VERTEX), &gDecalRenderer.m_Vertices[0].X);
			glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(iVertexCount));
			glPopClientAttrib();
		}
	}

	float fU = (static_cast<float>(iLastX - iCenterX) + fOffsetX) * fScale - 0.5f;
	float fV = (static_cast<float>(iLastY - iCenterY) + fOffsetY + 1.0f) * fScale - 0.5f;
	float fLastU = ((Matrix[0][0] * fU + Matrix[0][1] * fV) * fAspect) + 0.5f;
	float fLastV = (Matrix[1][0] * fU + Matrix[1][1] * fV) + 0.5f;
	glTexCoord2f(fLastU, (bFlipV != false) ? 1.0f - fLastV : fLastV);
}
