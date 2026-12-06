#include "stdafx.h"
#include "GrassRenderer.h"
#include "Config.h"
#include "HookManager.h"
#include "MainGame.h"

CGrassRenderer gGrassRenderer;

static DWORD g_dwGrassBegin = MAIN_GRASS_GL_BEGIN;

// Local ownership for S22 IGC_dump.dll cache10FE1AB0/count10FE1BB0/time1BB4.
CGrassRenderer::CGrassRenderer()
{
	this->m_bInitialized = false;
	this->m_dwTextureTime = 0;
	this->m_iTextureCount = 0;
}

// S22 IGC_dump.dll sub_10D82430 installs CALL14AAE2A and NOP14AAE2F.
void CGrassRenderer::Initialize()
{
	if (this->m_bInitialized != false)
	{
		return;
	}

	this->m_bInitialized = true;
	SetOp(MAIN_GRASS_HOOK, ASM_CALL, reinterpret_cast<DWORD>(&CGrassRenderer::GrassHook));
	SetByte(MAIN_GRASS_HOOK + 5, ASM_NOP);
}

// S22 IGC_dump.dll sub_10D87310. The original six-byte indirect call targets
// main's glBegin IAT, verified in its import table; keep its incoming GL mode.
void __declspec(naked) CGrassRenderer::GrassHook()
{
	__asm
	{
		CALL PrepareGrass;
		MOV EAX,DWORD PTR DS:[g_dwGrassBegin];
		JMP DWORD PTR DS:[EAX];
	}
}

// S22 IGC_dump.dll sub_10D87310, C++ part before its tail jump to glBegin.
void CGrassRenderer::PrepareGrass()
{
	float fTextureScale = gGrassRenderer.GetTextureScale();
	CGrassRenderer::RenderGrass(g_Config.GetGrassMode(), fTextureScale);
}

// S22 IGC_dump.dll sub_10D878D0: texture-height scaling, not frame timing.
float CGrassRenderer::GetTextureScale()
{
	DWORD dwTime = GetTickCount();

	if (dwTime - this->m_dwTextureTime >= 5000)
	{
		this->m_dwTextureTime = dwTime;
		this->m_iTextureCount = 0;
	}

	GLint iTexture = 0;
	glGetIntegerv(GL_TEXTURE_BINDING_2D, &iTexture);

	for (int i = 0; i < this->m_iTextureCount; i++)
	{
		if (this->m_Textures[i].iTexture == iTexture)
		{
			return this->m_Textures[i].fScale;
		}
	}

	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	GLint iHeight = 0;
	glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_HEIGHT, &iHeight);
	float fScale = (iHeight >= 256) ? 0.25f : 1.0f;

	if (this->m_iTextureCount < MAX_GRASS_TEXTURES)
	{
		GRASS_TEXTURE_SCALE* lpTexture = &this->m_Textures[this->m_iTextureCount++];
		lpTexture->iTexture = iTexture;
		lpTexture->fScale = fScale;
	}

	return fScale;
}

#pragma float_control(precise, on, push)

// S22 IGC_dump.dll sub_10D879E0: floor world XY to100-unit cells, then
// unsigned32-bit mixing. Signed-to-unsigned conversion retains wraparound.
DWORD CGrassRenderer::HashPosition(float fX, float fY)
{
	float fCellX = static_cast<float>(floor(static_cast<double>(fX / 100.0f)));
	int iX = (-2147483647 - 1);

	if (fCellX >= -2147483648.0f && fCellX < 2147483648.0f)
	{
		iX = static_cast<int>(fCellX);
	}

	float fCellY = static_cast<float>(floor(static_cast<double>(fY / 100.0f)));
	int iY = (-2147483647 - 1);

	if (fCellY >= -2147483648.0f && fCellY < 2147483648.0f)
	{
		iY = static_cast<int>(fCellY);
	}
	DWORD dwHash = static_cast<DWORD>(iX) * 0x0466F45D;
	dwHash ^= static_cast<DWORD>(iY) * 0x0127409F;
	dwHash ^= dwHash >> 13;
	dwHash *= 0x5BD1E995;
	return dwHash ^ (dwHash >> 15);
}

// S22 IGC_dump.dll sub_10D871C0, four existing float3 corners. The endpoint
// ordering preserves terrain UV/light correspondence in sub_10D872B0.
void CGrassRenderer::BuildQuad(float Quad[4][3], const GRASS_PLACEMENT* lpPlacement, float fDirectionX, float fDirectionY)
{
	float fX = lpPlacement->fHalfWidth * fDirectionX;
	float fY = lpPlacement->fHalfWidth * fDirectionY;
	Quad[3][0] = lpPlacement->fCenterX - fX;
	Quad[3][1] = lpPlacement->fCenterY - fY;
	Quad[3][2] = lpPlacement->fBaseHeightNegative;
	Quad[2][0] = fX + lpPlacement->fCenterX;
	Quad[2][1] = fY + lpPlacement->fCenterY;
	Quad[2][2] = lpPlacement->fBaseHeightPositive;
	Quad[0][0] = (fDirectionX * lpPlacement->fOffsetAlongNegative + Quad[3][0]) - fDirectionY * lpPlacement->fOffsetAcrossNegative;
	Quad[0][1] = (fDirectionY * lpPlacement->fOffsetAlongNegative + Quad[3][1]) + fDirectionX * lpPlacement->fOffsetAcrossNegative;
	Quad[0][2] = lpPlacement->fHeightOffsetNegative + lpPlacement->fBaseHeightNegative;
	Quad[1][0] = (fDirectionX * lpPlacement->fOffsetAlongPositive + Quad[2][0]) - fDirectionY * lpPlacement->fOffsetAcrossPositive;
	Quad[1][1] = (fDirectionY * lpPlacement->fOffsetAlongPositive + Quad[2][1]) + fDirectionX * lpPlacement->fOffsetAcrossPositive;
	Quad[1][2] = lpPlacement->fHeightOffsetPositive + lpPlacement->fBaseHeightPositive;
}

// S22 IGC_dump.dll sub_10D872B0; S5 terrain global names, S22 addresses.
void CGrassRenderer::RenderQuad(const float Quad[4][3])
{
	float (*lpUV)[2] = reinterpret_cast<float(*)[2]>(MAIN_TERRAIN_TEXTURE_COORD);
	int* lpIndices = reinterpret_cast<int*>(MAIN_TERRAIN_CORNER_INDEX);
	float (*lpTerrainLight)[3] = reinterpret_cast<float(*)[3]>(MAIN_TERRAIN_LIGHT);
	glBegin(GL_QUADS);

	for (int i = 0; i < 4; i++)
	{
		glTexCoord2fv(lpUV[i]);
		glColor3fv(lpTerrainLight[lpIndices[i]]);
		glVertex3fv(Quad[i]);
	}

	glEnd();
}

// S22 IGC_dump.dll sub_10D87370. Mode0 keeps the original quad, mode2 adds
// a crossed blade; other nonzero modes face the existing camera matrix axis.
void CGrassRenderer::RenderGrass(int iMode, float fTextureScale)
{
	float (*lpTerrainVertex)[3] = reinterpret_cast<float(*)[3]>(MAIN_TERRAIN_VERTEX);

	if (iMode == GRASS_MODE_ORIGINAL)
	{
		lpTerrainVertex[0][2] = (lpTerrainVertex[0][2] - lpTerrainVertex[3][2]) * fTextureScale + lpTerrainVertex[3][2];
		lpTerrainVertex[1][2] = (lpTerrainVertex[1][2] - lpTerrainVertex[2][2]) * fTextureScale + lpTerrainVertex[2][2];
		return;
	}

	float fEdgeX = lpTerrainVertex[2][0] - lpTerrainVertex[3][0];
	float fEdgeY = lpTerrainVertex[2][1] - lpTerrainVertex[3][1];
	float fLength = static_cast<float>(sqrt(static_cast<double>(fEdgeY * fEdgeY + fEdgeX * fEdgeX)));

	if (fLength < 0.0001f)
	{
		return;
	}

	float fCenterX = (lpTerrainVertex[3][0] + lpTerrainVertex[2][0]) * 0.5f;
	float fCenterY = (lpTerrainVertex[3][1] + lpTerrainVertex[2][1]) * 0.5f;
	DWORD dwHash = CGrassRenderer::HashPosition(fCenterX, fCenterY);

	if ((dwHash & 0x00FF0000) < 0x001C0000)
	{
		memcpy(lpTerrainVertex[0], lpTerrainVertex[3], sizeof(float) * 3);
		memcpy(lpTerrainVertex[1], lpTerrainVertex[2], sizeof(float) * 3);
		return;
	}

	float fAxisX = fEdgeX / fLength;
	float fAxisY = fEdgeY / fLength;
	float fNegativeX = lpTerrainVertex[0][0] - lpTerrainVertex[3][0];
	float fNegativeY = lpTerrainVertex[0][1] - lpTerrainVertex[3][1];
	float fPositiveX = lpTerrainVertex[1][0] - lpTerrainVertex[2][0];
	float fPositiveY = lpTerrainVertex[1][1] - lpTerrainVertex[2][1];
	float fVariation = (static_cast<float>(dwHash & 0xFF) / 255.0f) * 0.55f + 0.72f;
	GRASS_PLACEMENT Placement;
	Placement.fCenterX = (static_cast<float>(static_cast<int>(dwHash >> 24) - 128) * 0.0078125f) * 22.0f + fCenterX;
	Placement.fCenterY = (static_cast<float>(static_cast<int>((dwHash >> 4) & 0xFF) - 128) * 0.0078125f) * 22.0f + fCenterY;
	Placement.fHalfWidth = ((static_cast<float>((dwHash >> 8) & 0xFF) / 255.0f) * 0.35f + 0.85f) * (fLength * 0.5f);
	Placement.fBaseHeightNegative = lpTerrainVertex[3][2];
	Placement.fBaseHeightPositive = lpTerrainVertex[2][2];
	Placement.fOffsetAlongNegative = (fNegativeY * fAxisY + fNegativeX * fAxisX) * fVariation;
	Placement.fOffsetAcrossNegative = ((fNegativeY * fAxisX - fNegativeX * fAxisY) * fVariation) * 0.35f;
	Placement.fOffsetAlongPositive = (fPositiveY * fAxisY + fPositiveX * fAxisX) * fVariation;
	Placement.fOffsetAcrossPositive = ((fPositiveY * fAxisX - fPositiveX * fAxisY) * fVariation) * 0.35f;
	Placement.fHeightOffsetNegative = ((lpTerrainVertex[0][2] - lpTerrainVertex[3][2]) * fVariation) * fTextureScale;
	Placement.fHeightOffsetPositive = ((lpTerrainVertex[1][2] - lpTerrainVertex[2][2]) * fVariation) * fTextureScale;
	float fDirectionX;
	float fDirectionY;

	if (iMode == GRASS_MODE_CROSSED)
	{
		float fAngle = (static_cast<float>((dwHash >> 12) & 0xFF) / 255.0f) * 3.1415927410125732f;
		fDirectionX = static_cast<float>(cos(static_cast<double>(fAngle)));
		fDirectionY = static_cast<float>(sin(static_cast<double>(fAngle)));
	}
	else
	{
		float* lpCamera = reinterpret_cast<float*>(MAIN_CAMERA_MATRIX);
		float fCameraLength = static_cast<float>(sqrt(static_cast<double>(lpCamera[1] * lpCamera[1] + lpCamera[0] * lpCamera[0])));

		if (fCameraLength < 0.0001f)
		{
			return;
		}

		fDirectionX = lpCamera[0] / fCameraLength;
		fDirectionY = lpCamera[1] / fCameraLength;
	}

	if (fDirectionY * fEdgeY + fDirectionX * fEdgeX < 0.0f)
	{
		fDirectionX = -fDirectionX;
		fDirectionY = -fDirectionY;
	}

	if (iMode == GRASS_MODE_CROSSED)
	{
		float Quad[4][3];
		CGrassRenderer::BuildQuad(Quad, &Placement, -fDirectionY, fDirectionX);
		CGrassRenderer::RenderQuad(Quad);
	}

	CGrassRenderer::BuildQuad(lpTerrainVertex, &Placement, fDirectionX, fDirectionY);
}

#pragma float_control(pop)
