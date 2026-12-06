#ifndef MESHRENDERER_H
#define MESHRENDERER_H

#include "MeshLayout.h"

// Native84E40 dispatch: unsupported flags use the original main, otherwise
// the port draws texture or chrome. These IDs are not RenderFlag bitmasks.
enum MESH_RENDER_PATH
{
	MESH_RENDER_ORIGINAL = 0,
	MESH_RENDER_TEXTURE = 1,
	MESH_RENDER_CHROME = 2,
};

// Local owner of S22 free852A0/84EC0/85A10/84E40/84A80. S5 BMD::RenderMesh
// supplies identities, while the main supplies11 stack arguments/44bytes:
// mesh,flags,position/normal/intensity arrays,alpha,blendmesh,blendlight,U,V,
// texture override. Arrays hold15000 entries per mesh, main owns BMD/Mesh_t.
// BMD+38 IndexTexture*,+3C MeshTextureType*,+40 SkinMaterialLevel,+44SkinLight,
// +50LightEnable,+54BodyLight,+94StreamMesh,+A4Skin,+A5HideSkin,+A6HasFieldTexture,
// +CAEnableSkinLight. Mesh+0NoneBlendMesh,+2Texture,+1C optional texture script;
// script bytes2/3 are stream/none-blend. Native SDK float arrays stay borrowed.
// Initialize prepares; Select reproduces821B0 using the shared Engine state.
class CMeshRenderer
{
public:
	CMeshRenderer();
	void Initialize();
	void Select();
	static void __fastcall RenderMesh(BYTE* lpModel, void* lpRegisterEDX, int iMesh, DWORD dwRenderFlags, const float (*lpPositions)[3], const float (*lpNormals)[3], const float* lpIntensity, float fAlpha, int iBlendMesh, float fBlendLight, float fU, float fV, int iMeshTexture);

private:
	void Apply(bool bEnabled);
	static MESH_RENDER_PATH GetRenderPath(const BYTE* lpModel, int iMesh, DWORD dwRenderFlags, int iBlendMesh);
	void Render(BYTE* lpModel, int iMesh, DWORD dwRenderFlags, const float (*lpPositions)[3], const float (*lpNormals)[3], const float* lpIntensity, float fAlpha, int iBlendMesh, float fBlendLight, float fU, float fV, int iMeshTexture, bool bChrome);
	void SetChromeState(BYTE* lpModel, DWORD dwRenderFlags, float fAlpha, int iMeshTexture, int iTexture);
	static void SetColor(const float* lpColor, float fAlpha);

	bool m_bInitialized;
	bool m_bReady;
	DWORD m_dwTrampoline;
	BYTE m_OriginalEntry[5];
	MESH_TEXTURE_LAYOUT m_Layout;
};

extern CMeshRenderer gMeshRenderer;

#endif
