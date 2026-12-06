#ifndef GRASSRENDERER_H
#define GRASSRENDERER_H

#define MAX_GRASS_TEXTURES 32

// Config GrassMode dispatch in sub_10D87370. Other nonzero values also
// take the camera-facing branch, exactly like value1.
enum eGrassMode
{
	GRASS_MODE_ORIGINAL = 0,
	GRASS_MODE_CAMERA = 1,
	GRASS_MODE_CROSSED = 2,
};

// Native10FE1AB0: texture ID and height multiplier, eight bytes per entry.
// Cache capacity32; GetTickCount DWORD age>=5000ms resets the whole cache.
struct GRASS_TEXTURE_SCALE
{
	GLint iTexture;
	float fScale;
};

// Native11-float placement consumed by sub_10D871C0. XY and heights are
// world units. Negative/positive denote endpoints along the orientation
// axis; along/across are that axis and its 2D perpendicular. These are grass
// placement parameters, not a replacement vector/matrix representation.
struct GRASS_PLACEMENT
{
	float fCenterX;
	float fCenterY;
	float fHalfWidth;
	float fBaseHeightNegative;
	float fBaseHeightPositive;
	float fOffsetAlongNegative;
	float fOffsetAcrossNegative;
	float fOffsetAlongPositive;
	float fOffsetAcrossPositive;
	float fHeightOffsetNegative;
	float fHeightOffsetPositive;
};

// Local owner of S22 free terrain helpers871C0..87A7A, no RTTI/S5 manager
// name recovered. TerrainVertex/TerrainIndex/TerrainTextureCoord and light
// arrays retain their original main ownership and float-array contracts.
class CGrassRenderer
{
public:
	CGrassRenderer();
	void Initialize();
	static void GrassHook();

private:
	static void PrepareGrass();
	float GetTextureScale();
	static DWORD HashPosition(float fX, float fY);
	static void BuildQuad(float Quad[4][3], const GRASS_PLACEMENT* lpPlacement, float fDirectionX, float fDirectionY);
	static void RenderQuad(const float Quad[4][3]);
	static void RenderGrass(int iMode, float fTextureScale);

	bool m_bInitialized;
	DWORD m_dwTextureTime;
	int m_iTextureCount;
	GRASS_TEXTURE_SCALE m_Textures[MAX_GRASS_TEXTURES];
};

extern CGrassRenderer gGrassRenderer;

#endif
