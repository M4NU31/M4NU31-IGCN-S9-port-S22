#ifndef MESHLAYOUT_H
#define MESHLAYOUT_H

#define MAX_MESH_SKIN_TEXTURES 8
#define MAX_MESH_CHROME_TEXTURES 12

// Native55F0 accepts only this union of chrome-related RenderFlag bits.
// It is a validation mask for decoded binds, not another per-flag enum.
enum MESH_CHROME_MASK
{
	MESH_CHROME_ALLOWED_FLAGS = 0x001B5A0C,
};

// Original10FE0DC0,192bytes: values recovered from the main's RenderMesh
// machine code by55F0, not a hardcoded table from another client version.
// Texture IDs are signed ints (-1 means not found during decoding), flag
// masks are32-bit. Skin/restore capacities8, chrome capacity12. Skip range
// includes both endpoints. HiddenWithSkin is the case skipped by HideSkin;
// do not assume it is BITMAP_HAIR (actual main case31004 differs from30582).
struct MESH_TEXTURE_LAYOUT
{
	int iHiddenTexture;
	int iHiddenWithSkinTexture;
	int iWaterTexture;
	int SkinTextures[MAX_MESH_SKIN_TEXTURES];
	int iSkinCount;
	int RestoredSkinTextures[MAX_MESH_SKIN_TEXTURES];
	int iRestoredSkinCount;
	int iChromeSkipFirst;
	int iChromeSkipLast;
	DWORD ChromeFlags[MAX_MESH_CHROME_TEXTURES];
	int ChromeTextures[MAX_MESH_CHROME_TEXTURES];
	int iChromeCount;
};

// Local owner of S22 free55F0/848A0/84900/84970/853C0/853F0, no RTTI or
// S5 type name recovered. S5 BMD::RenderMesh supplies texture-case meaning;
// native S22 x86 instructions determine IDs, masks and hide/skin branches.
// Decode reads at most0x4000 bytes starting atMAIN_BMD_RENDER_MESH, ending
// at its first RET44. ReturnNULL means success, otherwise an original-style
// diagnostic. Decoding never patches or executes the main's instructions.
class CMeshLayout
{
public:
	const char* Decode(MESH_TEXTURE_LAYOUT* lpLayout);
	static bool ContainsTexture(const int* lpTextures, int iCount, int iTexture);

private:
	static int ReadInteger(const BYTE* lpCode);
	static const BYTE* GetNotEqualTarget(const BYTE* lpBranch);
	static bool HasTextureAddition(const BYTE* lpBegin, const BYTE* lpEnd, int iTexture);
	static bool HasHideSkinRead(const BYTE* lpBegin, const BYTE* lpEnd);
	static DWORD GetChromeFlags(const BYTE* lpPush, const BYTE* lpBegin);
};

extern CMeshLayout gMeshLayout;

#endif
