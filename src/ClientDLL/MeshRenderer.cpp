#include "stdafx.h"
#include "Engine.h"
#include "Config.h"
#include "MeshRenderer.h"
#include "MeshBuffer.h"
#include "MeshGeometry.h"
#include "MeshShading.h"
#include "MainModel.h"
#include "MainGame.h"
#include "HookManager.h"
#include "LuaConsole.h"

CMeshRenderer gMeshRenderer;

// Local ownership for native RenderMesh trampoline0D64 and layout0DC0.
CMeshRenderer::CMeshRenderer() : m_bInitialized(false), m_bReady(false), m_dwTrampoline(0), m_OriginalEntry{}, m_Layout{}
{
}

// S22 IGC_dump.dll sub_10D852A0: prologue, decoder, GL preparation and10-byte
// trampoline. Selection is the separate821B0 step after the shared cache.
void CMeshRenderer::Initialize()
{
	if (this->m_bInitialized != false)
	{
		return;
	}

	this->m_bInitialized = true;
	const BYTE Signature[5] = {0x55, 0x8B, 0xEC, 0x6A, 0xFF};

	if (memcmp(reinterpret_cast<void*>(MAIN_BMD_RENDER_MESH), Signature, sizeof(Signature)) != 0)
	{
		return;
	}

	const char* lpError = gMeshLayout.Decode(&this->m_Layout);

	if (lpError != NULL)
	{
		gLuaConsole.Add(LUA_CONSOLE_COLOR_ERROR, "[EngineMesh] RenderMesh port off: %s", lpError);
		return;
	}

	if (gMeshBuffer.Initialize() == false)
	{
		return;
	}

	BYTE* lpTrampoline = reinterpret_cast<BYTE*>(VirtualAlloc(NULL, 10, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));

	if (lpTrampoline == NULL)
	{
		return;
	}

	memcpy(this->m_OriginalEntry, Signature, sizeof(this->m_OriginalEntry));
	memcpy(lpTrampoline, Signature, sizeof(Signature));
	SetOp(reinterpret_cast<DWORD>(lpTrampoline + 5), ASM_JMP, MAIN_BMD_RENDER_MESH + 5);
	DWORD dwOldProtect = 0;
	VirtualProtect(lpTrampoline, 10, PAGE_EXECUTE_READ, &dwOldProtect);
	FlushInstructionCache(GetCurrentProcess(), lpTrampoline, 10);
	this->m_dwTrampoline = reinterpret_cast<DWORD>(lpTrampoline);
	this->m_bReady = true;
}

// S22 IGC_dump.dll sub_10D821B0: ready gate, cached Optimize, option
// and native82570 exclusion bit. Preparation alone does not select a path.
void CMeshRenderer::Select()
{
	if (this->m_bReady == false)
	{
		return;
	}

	this->Apply(gEngine.IsOptimizeEnabled() != false && g_Config.GetEngineMesh() != false && gEngine.IsFeatureAllowed(ENGINE_FEATURE_MESH) != false);
}

// Local patch consumer for S22 IGC_dump.dll sub_10D821B0. Select supplies
// the recovered condition; original main107269A uses JMP84EC0 or five bytes.
void CMeshRenderer::Apply(bool bEnabled)
{
	if (this->m_bReady == false)
	{
		return;
	}

	if (bEnabled != false)
	{
		SetOp(MAIN_BMD_RENDER_MESH, ASM_JMP, reinterpret_cast<DWORD>(&CMeshRenderer::RenderMesh));
	}
	else
	{
		SetMemory(MAIN_BMD_RENDER_MESH, this->m_OriginalEntry, sizeof(this->m_OriginalEntry));
	}
}

// S22 IGC_dump.dll sub_10D84E40. Flags requiring original geometry precede
// chrome selection; BlendMesh<=-2 also selects the ordinary textured path.
MESH_RENDER_PATH CMeshRenderer::GetRenderPath(const BYTE* lpModel, int iMesh, DWORD dwRenderFlags, int iBlendMesh)
{
	if ((dwRenderFlags & (RENDER_COLOR | RENDER_SHADOWMAP | RENDER_WAVE | RENDER_TEXTURE_ALPHA | RENDER_CLIP_BELOW_Z)) != 0)
	{
		return MESH_RENDER_ORIGINAL;
	}

	if ((dwRenderFlags & MESH_CHROME_ALLOWED_FLAGS) != 0)
	{
		return MESH_RENDER_CHROME;
	}

	const BYTE* lpMeshes = *reinterpret_cast<BYTE* const*>(lpModel + 0x28);
	const BYTE* lpMesh = lpMeshes + iMesh * 32;

	if (iBlendMesh > -2 && *reinterpret_cast<const short*>(lpMesh + 2) != iBlendMesh && (dwRenderFlags & RENDER_TEXTURE) == 0 && (dwRenderFlags & RENDER_BRIGHT) != 0)
	{
		return MESH_RENDER_ORIGINAL;
	}

	return MESH_RENDER_TEXTURE;
}

// S22 IGC_dump.dll sub_10D84EC0 -> main107269A. EDX is preserved solely for
// the original fallback, as the native wrapper saves/restores that register.
void __fastcall CMeshRenderer::RenderMesh(BYTE* lpModel, void* lpRegisterEDX, int iMesh, DWORD dwRenderFlags, const float (*lpPositions)[3], const float (*lpNormals)[3], const float* lpIntensity, float fAlpha, int iBlendMesh, float fBlendLight, float fU, float fV, int iMeshTexture)
{
	if (iMesh < 0 || iMesh >= *reinterpret_cast<short*>(lpModel + 0x24))
	{
		return;
	}

	MESH_RENDER_PATH Path = CMeshRenderer::GetRenderPath(lpModel, iMesh, dwRenderFlags, iBlendMesh);
	const BYTE* lpMeshes = *reinterpret_cast<BYTE**>(lpModel + 0x28);
	const BYTE* lpMesh = lpMeshes + iMesh * 32;

	if (Path != MESH_RENDER_ORIGINAL && gMeshBuffer.PrepareVertices(lpMesh) != false)
	{
		gMeshRenderer.Render(lpModel, iMesh, dwRenderFlags, lpPositions, lpNormals, lpIntensity, fAlpha, iBlendMesh, fBlendLight, fU, fV, iMeshTexture, Path == MESH_RENDER_CHROME);
		return;
	}

	((void(__fastcall*)(BYTE*, void*, int, DWORD, const float(*)[3], const float(*)[3], const float*, float, int, float, float, float, int))gMeshRenderer.m_dwTrampoline)(lpModel, lpRegisterEDX, iMesh, dwRenderFlags, lpPositions, lpNormals, lpIntensity, fAlpha, iBlendMesh, fBlendLight, fU, fV, iMeshTexture);
}

#pragma float_control(precise, on, push)

// Local shared part of S22 sub_10D85A10's current-color calls at85A60,
//85FD2 and860AC, cutoff0.99 exactly as stored in native constant10E85878.
void CMeshRenderer::SetColor(const float* lpColor, float fAlpha)
{
	if (fAlpha >= 0.99f)
	{
		glColor3fv(lpColor);
	}
	else
	{
		glColor4f(lpColor[0], lpColor[1], lpColor[2], fAlpha);
	}
}

// S22 IGC_dump.dll sub_10D84A80. Selects existing main blend/depth helpers
// and first decoded chrome bind matching the flags, unless overridden.
void CMeshRenderer::SetChromeState(BYTE* lpModel, DWORD dwRenderFlags, float fAlpha, int iMeshTexture, int iTexture)
{
	if ((dwRenderFlags & (RENDER_BRIGHT | RENDER_CHROME3 | RENDER_CHROME4 | RENDER_CHROME5 | RENDER_CHROME7 | RENDER_OIL)) != 0)
	{
		if (fAlpha < 0.99f)
		{
			float* lpLight = reinterpret_cast<float*>(lpModel + 0x54);
			lpLight[0] *= fAlpha;
			lpLight[1] *= fAlpha;
			lpLight[2] *= fAlpha;
		}

		((void(__cdecl*)())MAIN_ENABLE_ALPHA_BLEND)();
	}
	else if ((dwRenderFlags & RENDER_DARK) != 0)
	{
		((void(__cdecl*)())MAIN_ENABLE_ALPHA_BLEND_MINUS)();
	}
	else if ((dwRenderFlags & RENDER_LIGHTMAP) != 0)
	{
		((void(__cdecl*)())MAIN_ENABLE_LIGHT_MAP)();
	}
	else if (fAlpha >= 0.99f)
	{
		((void(__cdecl*)())MAIN_DISABLE_ALPHA_BLEND)();
	}
	else
	{
		((void(__cdecl*)(bool))MAIN_ENABLE_ALPHA_TEST)(true);
	}

	if ((dwRenderFlags & RENDER_NODEPTH) != 0)
	{
		((void(__cdecl*)())MAIN_DISABLE_DEPTH_TEST)();
	}

	if (iMeshTexture == -1)
	{
		for (int i = 0; i < this->m_Layout.iChromeCount; i++)
		{
			if ((this->m_Layout.ChromeFlags[i] & dwRenderFlags) != 0)
			{
				iTexture = this->m_Layout.ChromeTextures[i];
				break;
			}
		}
	}

	((void(__cdecl*)(int))MAIN_BIND_TEXTURE)(iTexture);
}

// S22 IGC_dump.dll sub_10D85A10. Uses the separately verified geometry,
// shading and buffer consumers, preserving state calls and texture restores.
void CMeshRenderer::Render(BYTE* lpModel, int iMesh, DWORD dwRenderFlags, const float (*lpPositions)[3], const float (*lpNormals)[3], const float* lpIntensity, float fAlpha, int iBlendMesh, float fBlendLight, float fU, float fV, int iMeshTexture, bool bChrome)
{
	float* lpLight = reinterpret_cast<float*>(lpModel + 0x54);

	if (*(lpModel + 0x50) == 0)
	{
		CMeshRenderer::SetColor(lpLight, fAlpha);
	}

	const BYTE* lpMeshes = *reinterpret_cast<BYTE**>(lpModel + 0x28);
	const BYTE* lpMesh = lpMeshes + iMesh * 32;

	if (*reinterpret_cast<const short*>(lpMesh + 0xA) == 0)
	{
		return;
	}

	float InitialLight[3];
	memcpy(InitialLight, lpLight, sizeof(InitialLight));
	int iTextureIndex = *reinterpret_cast<const short*>(lpMesh + 2);
	const int* lpIndexTexture = *reinterpret_cast<int**>(lpModel + 0x38);
	int iOriginalTexture = lpIndexTexture[iTextureIndex];
	int iTexture = iOriginalTexture;

	if (iTexture == this->m_Layout.iHiddenTexture)
	{
		return;
	}

	if (CMeshLayout::ContainsTexture(this->m_Layout.SkinTextures, this->m_Layout.iSkinCount, iTexture) != false)
	{
		if (*(lpModel + 0xA5) != 0)
		{
			return;
		}

		iTexture += *reinterpret_cast<signed char*>(lpModel + 0xA4);

		if (*(lpModel + 0xCA) != 0)
		{
			memcpy(lpLight, lpModel + 0x44, sizeof(InitialLight));
		}
	}
	else if (iTexture == this->m_Layout.iWaterTexture)
	{
		iTexture += *reinterpret_cast<int*>(MAIN_WATER_TEXTURE_NUMBER);
	}
	else if (iTexture == this->m_Layout.iHiddenWithSkinTexture && *(lpModel + 0xA5) != 0)
	{
		return;
	}

	if (iMeshTexture != -1 && (dwRenderFlags & RENDER_TEXTURE_ALPHA) == 0)
	{
		iTexture = iMeshTexture;
	}

	if (*(lpModel + 0xA6) != 0 && *(lpModel + 0xA5) != 0)
	{
		iTexture++;
	}

	const DWORD* lpTextureTypes = *reinterpret_cast<DWORD**>(lpModel + 0x3C);
	DWORD dwTextureType = lpTextureTypes[iTextureIndex];
	float TextureLight[3];

	if (dwTextureType == BMD_TEXTURE_NUDE)
	{
		if (*(lpModel + 0xA5) != 0 || *reinterpret_cast<int*>(lpModel + 0x40) > 0)
		{
			return;
		}

		memcpy(TextureLight, lpLight, sizeof(TextureLight));
		memcpy(lpLight, lpModel + 0x44, sizeof(TextureLight));
	}
	else if (dwTextureType == BMD_TEXTURE_COTTON && *reinterpret_cast<int*>(lpModel + 0x40) > 0)
	{
		return;
	}

	if (iTexture == -1)
	{
		return;
	}

	BYTE* lpBitmap = ((BYTE*(__thiscall*)(void*, int))MAIN_GET_TEXTURE)(reinterpret_cast<void*>(MAIN_BITMAPS), iTexture);
	BYTE byComponents = *(lpBitmap + 0x214);
	const BYTE* lpScript = *reinterpret_cast<BYTE* const*>(lpMesh + 0x1C);
	int iStreamMesh = *reinterpret_cast<signed char*>(lpModel + 0x94);
	int iScriptStream = (lpScript != NULL && lpScript[2] != 0) ? iMesh : iStreamMesh;
	MESH_DRAW_SETTINGS Settings{};
	Settings.bPerVertexColor = *(lpModel + 0x50);
	Settings.bUVOffset = (iMesh == iBlendMesh || iMesh == iScriptStream) && (fU != 0.0f || fV != 0.0f);
	Settings.fU = fU;
	Settings.fV = fV;
	Settings.fAlpha = (fAlpha >= 0.99f) ? 1.0f : fAlpha;

	if (iMesh == iStreamMesh)
	{
		glColor3fv(lpLight);
		Settings.bPerVertexColor = false;
	}
	else if (Settings.bPerVertexColor != false)
	{
		gMeshShading.UpdateLight(lpModel, iMesh, lpIntensity);
	}

	if (bChrome != false)
	{
		const BYTE* lpChromeScript = *reinterpret_cast<BYTE* const*>(lpMesh + 0x1C);

		if ((lpChromeScript != NULL && lpChromeScript[3] != 0) || *lpMesh != 0 || (iTexture >= this->m_Layout.iChromeSkipFirst && iTexture <= this->m_Layout.iChromeSkipLast))
		{
			return;
		}

		gMeshShading.BuildChrome(lpMesh, dwRenderFlags, lpNormals + iMesh * MAX_VERTICES);
		this->SetChromeState(lpModel, dwRenderFlags, fAlpha, iMeshTexture, iTexture);
	}
	else if (iBlendMesh <= -2 || *reinterpret_cast<const short*>(lpMesh + 2) == iBlendMesh)
	{
		((void(__cdecl*)(int))MAIN_BIND_TEXTURE)(iTexture);
		((void(__cdecl*)())((dwRenderFlags & RENDER_DARK) ? MAIN_ENABLE_ALPHA_BLEND_MINUS : MAIN_ENABLE_ALPHA_BLEND))();

		if ((dwRenderFlags & RENDER_NODEPTH) != 0)
		{
			((void(__cdecl*)())MAIN_DISABLE_DEPTH_TEST)();
		}

		glColor3f(lpLight[0] * fBlendLight, lpLight[1] * fBlendLight, lpLight[2] * fBlendLight);
		Settings.bPerVertexColor = false;
	}
	else if ((dwRenderFlags & RENDER_TEXTURE) != 0)
	{
		((void(__cdecl*)(int))MAIN_BIND_TEXTURE)(iTexture);

		if ((dwRenderFlags & RENDER_BRIGHT) != 0)
		{
			((void(__cdecl*)())MAIN_ENABLE_ALPHA_BLEND)();
		}
		else if ((dwRenderFlags & RENDER_DARK) != 0)
		{
			((void(__cdecl*)())MAIN_ENABLE_ALPHA_BLEND_MINUS)();
		}
		else if ((dwRenderFlags & RENDER_TEXTURE_MULTIPLY) != 0)
		{
			((void(__cdecl*)())((byComponents == 4) ? MAIN_ENABLE_LIGHT_MAP_ALPHA : MAIN_ENABLE_LIGHT_MAP))();
		}
		else if (!(fAlpha < 0.99f) && byComponents != 4)
		{
			((void(__cdecl*)())MAIN_DISABLE_ALPHA_BLEND)();
		}
		else
		{
			((void(__cdecl*)(bool))MAIN_ENABLE_ALPHA_TEST)(true);
		}

		if ((dwRenderFlags & RENDER_NODEPTH) != 0)
		{
			((void(__cdecl*)())MAIN_DISABLE_DEPTH_TEST)();
		}
	}

	if ((dwRenderFlags & RENDER_CULL_DEPTH_MASK) != 0 && byComponents != 4)
	{
		((void(__cdecl*)())MAIN_ENABLE_CULL_FACE)();
		((void(__cdecl*)())MAIN_ENABLE_DEPTH_MASK)();
	}

	bool bVertexColor = bChrome ? false : Settings.bPerVertexColor != 0;
	DWORD dwStride = bVertexColor ? sizeof(MESH_DRAW_VERTEX) : sizeof(MESH_DRAW_VERTEX_TEXTURE);
	int iFirst = -1;
	void* lpOutput = gMeshBuffer.GetVertices();

	if (gMeshBuffer.GetMappedBuffer() != NULL)
	{
		iFirst = gMeshBuffer.Allocate(gMeshBuffer.GetVertexCount(), dwStride);

		if (iFirst >= 0)
		{
			lpOutput = gMeshBuffer.GetMappedBuffer() + iFirst * dwStride;
		}
	}

	bool bCompact = iFirst >= 0 && bVertexColor == false;
	MESH_DRAW_CURRENT Current;
	int iVertices;

	if (bChrome != false)
	{
		iVertices = gMeshGeometry.BuildChrome(lpMesh, lpPositions + iMesh * MAX_VERTICES, (dwRenderFlags & (RENDER_CHROME4 | RENDER_OIL)) != 0, fU, fV, lpOutput, bCompact, &Current);

		if (iVertices != 0)
		{
			CMeshRenderer::SetColor(lpLight, fAlpha);
		}

		Settings.bPerVertexColor = false;
	}
	else
	{
		const float (*lpColors)[3] = reinterpret_cast<const float(*)[3]>(MAIN_LIGHT_TRANSFORM) + iMesh * MAX_VERTICES;
		iVertices = gMeshGeometry.BuildTextured(lpMesh, lpPositions + iMesh * MAX_VERTICES, lpColors, &Settings, lpOutput, bCompact, &Current);
	}

	int iDrawVertices = (iVertices / 3) * 3;

	if (iDrawVertices != 0)
	{
		gMeshBuffer.Draw(iDrawVertices, iFirst, Settings.bPerVertexColor != 0);
	}

	if (iVertices != 0)
	{
		glTexCoord2f(Current.UV[0], Current.UV[1]);

		if (Settings.bPerVertexColor != 0)
		{
			CMeshRenderer::SetColor(Current.Color, fAlpha);
		}
	}

	int iRestoreTextureIndex = *reinterpret_cast<const short*>(lpMesh + 2);
	const DWORD* lpRestoreTextureTypes = *reinterpret_cast<DWORD**>(lpModel + 0x3C);

	if (lpRestoreTextureTypes[iRestoreTextureIndex] == BMD_TEXTURE_NUDE)
	{
		memcpy(lpLight, TextureLight, sizeof(TextureLight));
		iRestoreTextureIndex = *reinterpret_cast<const short*>(lpMesh + 2);
	}

	if (CMeshLayout::ContainsTexture(this->m_Layout.RestoredSkinTextures, this->m_Layout.iRestoredSkinCount, lpIndexTexture[iRestoreTextureIndex]) != false)
	{
		memcpy(lpLight, InitialLight, sizeof(InitialLight));
	}
}

#pragma float_control(pop)
