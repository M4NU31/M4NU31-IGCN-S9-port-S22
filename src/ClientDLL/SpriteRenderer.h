#ifndef SPRITERENDERER_H
#define SPRITERENDERER_H

#include "MainGame.h"

#define MAX_SPRITES 1000
#define MAX_SPRITE_HOOKS 5

// State IDs returned by native89C00 and consumed by8A030. These select
// existing main blend helpers; they are not OpenGL blend-factor values.
enum SPRITE_RENDER_STATE
{
	SPRITE_RENDER_KEEP = 0,
	SPRITE_RENDER_ALPHA_TEST = 1,
	SPRITE_RENDER_ALPHA_BLEND = 2,
	SPRITE_RENDER_ALPHA_BLEND_MINUS = 3,
	SPRITE_RENDER_ALPHA_BLEND2 = 4,
	SPRITE_RENDER_ALPHA_RESET = 5,
};

// Native10EDFEA0: main entry, replacement and saved five bytes per hook.
// Initialize validates only the first3 bytes, as native89C60 does.
struct SPRITE_HOOK
{
	DWORD dwAddress;
	DWORD dwDestination;
	BYTE OriginalEntry[5];
};

// Local owner of S22 free893C0..8A0AB; S5 ZzzEffectSprite/ZzzOpenglUtil
// supplies function identities, with no RTTI manager name recovered.
// Main owns the1000 OBJECTs atMAIN_SPRITES, strideMAIN_OBJECT_BYTES.
// Hex offsets: Live BYTE0, Visible BYTE B, Type int5C, SubType int60,
// rotation-mask DWORD8C, atlas columns/rows floats90/94, frame duration
// int98 (WorldTime units), Scale float A0, AnimationFrame float D0,
// Light float3 EC, StartPosition110, Position158, Angle.Z16C, Owner*34C.
// Positions/quad dimensions are world units; rotation is degrees. Existing
// float3/3x4 SDK arrays remain borrowed, without another OBJECT/math type.
class CSpriteRenderer
{
public:
	CSpriteRenderer();
	void Initialize();
	void Select();
	static int __fastcall CreateSprite(BYTE* lpSprites, void* lpUnused, int iType, const float* lpPosition, float fScale, const float* lpLight, BYTE* lpOwner, float fRotation, int iSubType, DWORD dwRotationMask, const SPRITE_TEXTURE_ATLAS& Atlas);
	static void __fastcall DeleteSprite(BYTE* lpSprites, void* lpUnused, BYTE* lpOwner);
	static void __fastcall DeleteSprites(BYTE* lpSprites, void* lpUnused);
	static void __stdcall RenderSprites(BYTE byPass);
	static void __cdecl RenderSprite(int iTexture, const float* lpPosition, float fWidth, float fHeight, const float* lpLight, float fRotation, float fU, float fV, float fUWidth, float fVHeight, DWORD dwRotationMask);

private:
	void Apply(bool bEnabled);
	void Flush();
	void ReleaseSlot(int iIndex);
	static SPRITE_RENDER_STATE GetRenderState(const BYTE* lpSprite);
	bool CanKeepBatch(SPRITE_RENDER_STATE State) const;
	void SetRenderState(SPRITE_RENDER_STATE State);
	static void RenderObject(BYTE* lpSprite);

	bool m_bInitialized;
	bool m_bReady;
	int m_iFirstFree;
	bool m_bRendering;
	bool m_bBatchOpen;
	bool m_bFogConfigured;
	SPRITE_HOOK m_Hooks[MAX_SPRITE_HOOKS];
};

extern CSpriteRenderer gSpriteRenderer;

#endif
