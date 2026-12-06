#ifndef SHADOWRENDERER_H
#define SHADOWRENDERER_H

#include <vector>

// Local owner of the non-polymorphic shadow object at 10FDB4D8. No RTTI or
// S5 manager name was recovered for it. BMD::RenderBodyShadow is the S5 identity;
// the S22 main supplies five arguments, including HeightOffset in world units.
// Main BMD/Mesh_t/Triangle_t are borrowed, never allocated or copied here:
// BMD +24 short NumMeshs, +28 Meshs*, +78 float BodyOrigin[3]; Mesh_t stride32,
// +2 short Texture, +A short NumTriangles, +18 Triangles*; Triangle_t stride36,
// +0 signed char Polygon (at most4), +2 short VertexIndex[4]. These are native
// S22 1075B19/10D81A20 contracts, independently contrasted with S5 ZzzBMD.h.
class CShadowRenderer
{
public:
	CShadowRenderer();
	void Initialize();
	void FrameTick();
	void SetDisabled(bool bDisabled);
	void RenderBodyShadow(BYTE* lpModel, int iBlendMesh, int iHiddenMesh, int iStartMesh, int iEndMesh, int iHeightOffset);

private:
	bool Begin();
	void End();
	static void __fastcall RenderBodyShadowHook(BYTE* lpModel, void* lpUnused, int iBlendMesh, int iHiddenMesh, int iStartMesh, int iEndMesh, int iHeightOffset);

	bool m_bInitialized;
	int m_iMode;	// 0 draw; 1 disabled. Config1 or alpha<2% disables.
	int m_iConfiguredMode;
	float m_fAlpha;	// ShadowAlpha clamped0..100, converted to0..1.
	bool m_bStencil;	// Config enabled, alpha<1 and GL_STENCIL_BITS>0.
	GLuint m_uiStencilReference;	// Bits2..7, advances4; clears stencil after252.
	bool m_bRefreshStencil;
	DWORD m_dwFrameTime;	// GetTickCount milliseconds; refresh fallback after250ms.
	GLfloat m_SavedColor[4];
	bool m_bRestoreColor;
	bool m_bDisableBlend;
	std::vector<float> m_Vertices;	// XYZ stream; capacity retained between draws.
	GLEEPFNGLCLIENTACTIVETEXTUREPROC m_lpClientActiveTexture;
	GLEEPFNGLBINDBUFFERPROC m_lpBindBuffer;
};

extern CShadowRenderer gShadowRenderer;

#endif
