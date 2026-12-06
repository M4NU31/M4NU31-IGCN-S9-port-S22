//////////////////////////////////////////////////////////////////////
// UIRender.cpp
#include "stdafx.h"
#include "UIRender.h"
#include "MainPatch.h"
#include "FontRenderer.h"
#include <climits>
#include <cfloat>

std::string CUIRender::m_LuaImagePaths[MAX_LUA_UI_IMAGES];
std::string CUIRender::m_WorldImagePaths[MAX_LUA_UI_IMAGES];
bool CUIRender::m_bLuaRendering = false;
ULONGLONG CUIRender::m_ullDrawGuardTime = 0;

// Local guards for numeric inputs before integer conversions.
bool CUIRender::IsFinite(float fValue)
{
	return fValue >= -FLT_MAX && fValue <= FLT_MAX;
}

bool CUIRender::CanTruncateToInt(float fValue)
{
	return (double)fValue > (double)INT_MIN - 1.0 && (double)fValue < (double)INT_MAX + 1.0;
}

// dump 10D72530
float CUIRender::ToScreenX(float fX)
{
	return (float)*(int*)MAIN_WINDOW_WIDTH * fX / UI_SCREEN_WIDTH;
}

// dump 10D72560
float CUIRender::ToScreenY(float fY)
{
	return (float)*(int*)MAIN_WINDOW_HEIGHT * fY / UI_SCREEN_HEIGHT;
}

// S22 IGC_dump.dll sub_10D72F00, constant10E83BB4.
float CUIRender::GetScale()
{
	return 0.5f;
}

// dump 10D72FD0: scale of the windows: the smaller of 640 / width and 480 / height, by a factor of the aspect ratio
float CUIRender::GetUIScale()
{
	float fWidth = (float)*(int*)MAIN_WINDOW_WIDTH;
	float fHeight = (float)*(int*)MAIN_WINDOW_HEIGHT;

	float fScale = min(UI_SCREEN_WIDTH / fWidth, UI_SCREEN_HEIGHT / fHeight);
	float fAspect = fWidth / fHeight;
	float fFactor = 1.0f;

	if (fabs(fAspect - UI_ASPECT_4_3) < UI_ASPECT_EPSILON)
	{
		fFactor = 0.8f;
	}
	else if (fabs(fAspect - UI_ASPECT_16_9) < UI_ASPECT_EPSILON)
	{
		fFactor = 1.0f;
	}
	else if (fabs(fAspect - UI_ASPECT_16_10) < UI_ASPECT_EPSILON)
	{
		fFactor = 0.95f;
	}

	return fFactor * fScale;
}

// dump 10DA42F0: position that centers a box of fWidth x fHeight (times fScale) in the 640 x 480 space
void CUIRender::CenterPosition(float* lpPos, float fWidth, float fHeight, float fScale)
{
	lpPos[0] = UI_SCREEN_CENTER_X - fWidth * fScale * 0.5f;
	lpPos[1] = UI_SCREEN_CENTER_Y - fHeight * fScale * 0.5f;
}

// dump 10D73430: bScalePos / bScaleSize convert the 640 x 480 values to the window, fScale multiplies the size, dwColor
// is 0xRRGGBB (fAlpha as is); the vertex color is set again for each vertex when fAlpha > 0, as the dump
void CUIRender::RenderBitmap(int iBitmap, float fX, float fY, float fWidth, float fHeight, float fU, float fV, float fUWidth, float fVHeight, bool bScaleSize, bool bScalePos, float fAlpha, float fScale, DWORD dwColor, DWORD dwFlags)
{
	if (bScalePos != false)
	{
		fX = CUIRender::ToScreenX(fX);
		fY = CUIRender::ToScreenY(fY);
	}

	if (bScaleSize != false)
	{
		fWidth = CUIRender::ToScreenX(fWidth);
		fHeight = CUIRender::ToScreenY(fHeight);
	}

	float fScaledWidth = fWidth * fScale;
	float fScaledHeight = fHeight * fScale;

	if (dwFlags != 0)
	{
		glPushAttrib(GL_ENABLE_BIT | GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_CURRENT_BIT);	// 0x6101
	}

	float fRed = (float)((dwColor >> 16) & 0xFF) / UI_COLOR_MAX;
	float fGreen = (float)((dwColor >> 8) & 0xFF) / UI_COLOR_MAX;
	float fBlue = (float)(dwColor & 0xFF) / UI_COLOR_MAX;

	glEnable(GL_BLEND);

	if ((dwFlags & UI_BITMAP_FLAG_ADDITIVE) != 0)
	{
		glBlendFunc(GL_SRC_ALPHA, GL_ONE);
	}
	else
	{
		glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	}

	glEnable(GL_TEXTURE_2D);

	((void(__cdecl*)(int))MAIN_BIND_TEXTURE)(iBitmap);

	BYTE* lpTexture = ((tMainGetTexture)MAIN_GET_TEXTURE)((void*)MAIN_BITMAP_MANAGER, iBitmap);

	if (lpTexture != NULL && *(GLuint*)(lpTexture + MAIN_TEXTURE_ID) != 0)
	{
		glBindTexture(GL_TEXTURE_2D, *(GLuint*)(lpTexture + MAIN_TEXTURE_ID));
	}

	glColor4f(fRed, fGreen, fBlue, fAlpha);
	glDepthMask(GL_FALSE);

	GLint iFilter = (GLint)(((dwFlags & UI_BITMAP_FLAG_LINEAR) | 0x4C00) >> 1);	// GL_NEAREST / GL_LINEAR

	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, iFilter);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, iFilter);

	float fTop = (float)*(int*)MAIN_WINDOW_HEIGHT - fY;
	float fBottom = fTop - fScaledHeight;
	float fRight = fX + fScaledWidth;

	float fTexCoord[4][2] = { { fU, fV }, { fU, fV + fVHeight }, { fU + fUWidth, fV + fVHeight }, { fU + fUWidth, fV } };
	float fVertex[4][2] = { { fX, fTop }, { fX, fBottom }, { fRight, fBottom }, { fRight, fTop } };

	glBegin(GL_TRIANGLE_FAN);

	for (int n = 0; n < 4; n++)
	{
		if (fAlpha > 0.0f)
		{
			glColor4f(fRed, fGreen, fBlue, fAlpha);
		}

		glTexCoord2f(fTexCoord[n][0], fTexCoord[n][1]);
		glVertex2f(fVertex[n][0], fVertex[n][1]);

		if (fAlpha > 0.0f)
		{
			glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
		}
	}

	glEnd();
	glDepthMask(GL_TRUE);

	if (dwFlags != 0)
	{
		glPopAttrib();
	}
}

// dump 10D73810: untextured quad, color 0xRRGGBBAA (glColor4ub), x / y in 640 x 480, width / height scaled to the window
// and by fScale, y flipped to OpenGL
void CUIRender::RenderColorQuad(float fX, float fY, float fWidth, float fHeight, DWORD dwColor, float fScale)
{
	float fLeft = CUIRender::ToScreenX(fX);
	float fRight = CUIRender::ToScreenX(fWidth);
	// Scale in x87 before storing the binary32 extent.
	__asm
	{
		fld dword ptr [fRight]
		fmul dword ptr [fScale]
		fstp dword ptr [fRight]
	}

	float fTall = CUIRender::ToScreenY(fHeight);
	__asm
	{
		fld dword ptr [fTall]
		fmul dword ptr [fScale]
		fstp dword ptr [fTall]
	}

	float fScreenY = CUIRender::ToScreenY(fY);
	const int iWindowHeight = *(int*)MAIN_WINDOW_HEIGHT;
	float fWindowHeight;
	float fBottom;
	// Convert the window height in SSE, then keep both subtractions in x87.
	__asm
	{
		movd xmm0, dword ptr [iWindowHeight]
		cvtdq2ps xmm0, xmm0
		movss dword ptr [fWindowHeight], xmm0
		fld dword ptr [fScreenY]
		fsubr dword ptr [fWindowHeight]
		fsub dword ptr [fTall]
		fstp dword ptr [fBottom]
	}

	glPushAttrib(GL_ENABLE_BIT | GL_COLOR_BUFFER_BIT | GL_CURRENT_BIT);	// 0x6001
	glDisable(GL_TEXTURE_2D);
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glColor4ub((GLubyte)(dwColor >> 24), (GLubyte)(dwColor >> 16), (GLubyte)(dwColor >> 8), (GLubyte)dwColor);
	glBegin(GL_QUADS);
	glVertex2f(fLeft, fBottom);
	fRight = fLeft + fRight;
	glVertex2f(fRight, fBottom);
	fTall = fBottom + fTall;
	glVertex2f(fRight, fTall);
	glVertex2f(fLeft, fTall);
	glEnd();
	glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
	glPopAttrib();
}

// dump 10D739B0: nothing when the bitmap has no texture; u / v / width / height in pixels of the bitmap
void CUIRender::RenderImage(int iBitmap, float fX, float fY, float fWidth, float fHeight, float fU, float fV, float fUWidth, float fVHeight, float fScale)
{
	BYTE* lpTexture = ((tMainGetTexture)MAIN_GET_TEXTURE)((void*)MAIN_BITMAP_MANAGER, iBitmap);

	if (lpTexture == NULL)
	{
		return;
	}

	float fTextureWidth = *(float*)(lpTexture + MAIN_TEXTURE_WIDTH);
	float fTextureHeight = *(float*)(lpTexture + MAIN_TEXTURE_HEIGHT);

	CUIRender::RenderBitmap(iBitmap, fX, fY, fWidth, fHeight, fU / fTextureWidth, fV / fTextureHeight, fUWidth / fTextureWidth, fVHeight / fTextureHeight, true, true, 1.0f, fScale, 0xFFFFFF, 0);
}

// S22 IGC_dump.dll sub_10D73C60: absolute640x480 triangle, RGBA bytes,
// screen conversion and GL attribute restoration as in RenderColorQuad.
void CUIRender::RenderTriangle(float fX1, float fY1, float fX2, float fY2, float fX3, float fY3, DWORD dwColor)
{
	float fHeight = static_cast<float>(*(int*)MAIN_WINDOW_HEIGHT);
	float fLeftX = CUIRender::ToScreenX(fX1);
	float fLeftY = fHeight - CUIRender::ToScreenY(fY1);
	float fMiddleX = CUIRender::ToScreenX(fX2);
	float fMiddleY = fHeight - CUIRender::ToScreenY(fY2);
	float fRightX = CUIRender::ToScreenX(fX3);
	float fRightY = fHeight - CUIRender::ToScreenY(fY3);

	glPushAttrib(GL_ENABLE_BIT | GL_COLOR_BUFFER_BIT | GL_CURRENT_BIT);
	glDisable(GL_TEXTURE_2D);
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glColor4ub(static_cast<GLubyte>(dwColor >> 24), static_cast<GLubyte>(dwColor >> 16), static_cast<GLubyte>(dwColor >> 8), static_cast<GLubyte>(dwColor));
	glBegin(GL_TRIANGLES);
	glVertex2f(fLeftX, fLeftY);
	glVertex2f(fMiddleX, fMiddleY);
	glVertex2f(fRightX, fRightY);
	glEnd();
	glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
	glPopAttrib();
}

// S22 IGC_dump.dll sub_10D73100: the main bitmap reader resolves the format;
// this original predicate uses only positive width/height, not a new GL-ID test.
bool CUIRender::IsBitmapReady(int iBitmap)
{
	BYTE* lpTexture = ((tMainGetTexture)MAIN_GET_TEXTURE)((void*)MAIN_BITMAP_MANAGER, iBitmap);

	if (lpTexture == NULL)
	{
		return false;
	}

	return *(float*)(lpTexture + MAIN_TEXTURE_WIDTH) > 0.0f && *(float*)(lpTexture + MAIN_TEXTURE_HEIGHT) > 0.0f;
}

// S22 IGC_dump.dll sub_10D73390 -> sub_10D731A0 with table10E8B24C.
// Paths stay relative and are passed unchanged to the existing main LoadBitmap.
bool CUIRender::LoadLuaImage(int iSlot, const char* lpszPath)
{
	return CUIRender::LoadImageTable(CUIRender::m_LuaImagePaths, LUA_UI_FIRST_BITMAP, iSlot, lpszPath, GL_LINEAR, GL_CLAMP) >= 0;
}

// S22 IGC_dump.dll sub_10D731A0: shared cache/main-loader behavior for
// both original3000-slot tables. Cache paths only after positive dimensions.
int CUIRender::LoadImageTable(std::string* lpPaths, int iFirstBitmap, int iSlot, const char* lpszPath, int iFilter, int iWrap)
{
	if (iSlot < 0 || iSlot >= MAX_LUA_UI_IMAGES || lpszPath == NULL || lpszPath[0] == 0 || strstr(lpszPath, "..") != NULL)
	{
		return -1;
	}

	int iBitmap = iFirstBitmap + iSlot;

	if (lpPaths[iSlot] == lpszPath && CUIRender::IsBitmapReady(iBitmap))
	{
		return iBitmap;
	}

	((tMainLoadBitmap)MAIN_LOAD_BITMAP)(lpszPath, iBitmap, iFilter, iWrap, 1, 0);

	if (CUIRender::IsBitmapReady(iBitmap) == false)
	{
		return -1;
	}

	lpPaths[iSlot] = lpszPath;
	return iBitmap;
}

// S22 IGC_dump.dll sub_10D73350: repeat chooses CLAMP/REPEAT; smooth
// chooses LINEAR/LINEAR_MIPMAP_LINEAR. Result is the main bitmap ID, not slot.
int CUIRender::LoadWorldImage(int iSlot, const char* lpszPath, bool bRepeat, bool bSmooth)
{
	int iFilter = bSmooth ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR;
	int iWrap = bRepeat ? GL_REPEAT : GL_CLAMP;

	return CUIRender::LoadImageTable(CUIRender::m_WorldImagePaths, LUA_WORLD_FIRST_BITMAP, iSlot, lpszPath, iFilter, iWrap);
}

// S22 IGC_dump.dll sub_10D732D0: this is a cached-path lookup, with no
// extra texture/GPU validity check. The successful loader owns that contract.
int CUIRender::GetWorldImageTexture(int iSlot)
{
	return (static_cast<unsigned int>(iSlot) < MAX_LUA_UI_IMAGES && CUIRender::m_WorldImagePaths[iSlot].empty() == false) ? LUA_WORLD_FIRST_BITMAP + iSlot : -1;
}

// S22 IGC_dump.dll sub_10D73300: cached filename presence, unsigned0..2999.
bool CUIRender::HasLuaImage(int iSlot)
{
	return static_cast<unsigned int>(iSlot) < MAX_LUA_UI_IMAGES && CUIRender::m_LuaImagePaths[iSlot].empty() == false;
}

// S22 IGC_dump.dll sub_10D730A0, UI table10E8B24C selected by10D73320
// on dev F9: clear main texture byte+4, then clear the cached path.
// The main retains allocation ownership; no GL deletion is introduced here.
void CUIRender::ResetLuaImages()
{
	CUIRender::ResetImageTable(CUIRender::m_LuaImagePaths, LUA_UI_FIRST_BITMAP);
}

// S22 IGC_dump.dll sub_10D730A0 via10D73320, second Game image table.
void CUIRender::ResetWorldImages()
{
	CUIRender::ResetImageTable(CUIRender::m_WorldImagePaths, LUA_WORLD_FIRST_BITMAP);
}

// S22 IGC_dump.dll sub_10D730A0: common per-table reset, retaining the
// main texture allocation and its GL ID. No resource ownership is transferred.
void CUIRender::ResetImageTable(std::string* lpPaths, int iFirstBitmap)
{
	for (int i = 0; i < MAX_LUA_UI_IMAGES; i++)
	{
		if (lpPaths[i].empty())
		{
			continue;
		}

		BYTE* lpTexture = ((tMainGetTexture)MAIN_GET_TEXTURE)((void*)MAIN_BITMAP_MANAGER, iFirstBitmap + i);

		if (lpTexture != NULL)
		{
			*(lpTexture + 4) = 0;
		}

		lpPaths[i].clear();
	}
}

// Local owner access to native flag10FA3274, checked by sub_10D61410.
bool CUIRender::IsLuaRendering()
{
	return CUIRender::m_bLuaRendering;
}

// S22 IGC_dump.dll sub_10D54C40, writes10D54CD5/10D55206.
void CUIRender::SetLuaRendering(bool bRendering)
{
	CUIRender::m_bLuaRendering = bRendering;
}

// S22 IGC_dump.dll sub_10D5A620: only advances a one-second timestamp.
// The diagnostic string is unused in the original; this does not emit a log.
void CUIRender::IgnoreOutsideRender()
{
	ULONGLONG ullNow = GetTickCount64();

	if (ullNow - CUIRender::m_ullDrawGuardTime >= 1000)
	{
		CUIRender::m_ullDrawGuardTime = ullNow;
	}
}

// S22 IGC_dump.dll sub_10D73B30: pixel source rectangle, packed RGBA and
// IMG_ADD/IMG_SMOOTH flags; texture-env state is restored after RenderBitmap.
void CUIRender::RenderImageColored(int iBitmap, float fX, float fY, float fWidth, float fHeight, float fU, float fV, float fUWidth, float fVHeight, float fScale, DWORD dwColor, DWORD dwFlags)
{
	BYTE* lpTexture = ((tMainGetTexture)MAIN_GET_TEXTURE)((void*)MAIN_BITMAP_MANAGER, iBitmap);

	if (lpTexture == NULL)
	{
		return;
	}

	float fTextureWidth = *(float*)(lpTexture + MAIN_TEXTURE_WIDTH);
	float fTextureHeight = *(float*)(lpTexture + MAIN_TEXTURE_HEIGHT);

	glPushAttrib(GL_TEXTURE_BIT);
	glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
	CUIRender::RenderBitmap(iBitmap, fX, fY, fWidth, fHeight, fU / fTextureWidth, fV / fTextureHeight, fUWidth / fTextureWidth, fVHeight / fTextureHeight, true, true, static_cast<float>(dwColor & 0xFF) / UI_COLOR_MAX, fScale, dwColor >> 8, dwFlags);
	glPopAttrib();
}
