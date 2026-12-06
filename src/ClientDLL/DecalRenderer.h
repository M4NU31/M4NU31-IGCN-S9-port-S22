#ifndef DECALRENDERER_H
#define DECALRENDERER_H

#include <vector>

#define MAIN_RENDER_TERRAIN_ALPHA_BITMAP 0x014A726A

// S22 sub_10D828B0: interleaved GL_T2F_V3F payload,20 bytes per vertex.
// Texture coordinates are normalized; positions/heights are world units.
// This is a GPU stream descriptor, not another vector/matrix representation.
struct TERRAIN_DECAL_VERTEX
{
	float U;
	float V;
	float X;
	float Y;
	float Z;
};

// Native scratch10FDB560,24 bytes per terrain column (0..254).
struct TERRAIN_DECAL_COLUMN
{
	float U0;
	float U1;
	float V0;
	float V1;
	float X0;
	float X1;
};

// Local owner of native free terrain helpers82750..83342 and the decal part
// of engine10FDB520. No RTTI/S5 manager name was recovered. Method identity
// RenderTerrainAlphaBitmap comes from S5 ZzzLodTerrain.cpp; S22 has two extra
// flags: add terrain height, then flip texture V. Main terrain/math is borrowed.
class CDecalRenderer
{
public:
	CDecalRenderer();
	void Initialize();
	void Apply();
	void SetReduced(bool bReduced);
	static void __cdecl RenderTerrainAlphaBitmap(int iTexture, float fX, float fY, float fSizeX, float fSizeY, float* lpLight, float fRotation, float fAlpha, float fHeight, bool bTerrainHeight, bool bFlipV);

private:
	static bool ClipRange(int iCenter, int iRadius, int* lpMin, int* lpMax);
	static void ClipFrustrumBounds(const float* lpFrustrum, int* lpMin, int* lpMax);
	static bool TestFrustrum2D(const float* lpFrustrumX, const float* lpFrustrumY, float fX, float fY);
	static bool IsTileDrawable(int iWorld, int iX, int iY);

	bool m_bInitialized;
	bool m_bReduced;
	BYTE m_OriginalEntry[5];	// Main prologue saved once, restored on normal mode.
	std::vector<TERRAIN_DECAL_VERTEX> m_Vertices;
	TERRAIN_DECAL_COLUMN m_Columns[256];
	GLEEPFNGLCLIENTACTIVETEXTUREPROC m_lpClientActiveTexture;
	GLEEPFNGLBINDBUFFERPROC m_lpBindBuffer;
};

extern CDecalRenderer gDecalRenderer;

#endif
