//////////////////////////////////////////////////////////////////////
// UIRender.h
// S22 drawing helpers of the DLL UI, dump IGC.dll 22.1.1.0 T4 (CMainPatch unit 10D72530..10D73C60, free functions in the
// dump; no RTTI: the class only groups them).
//
// Coordinates: x / y / width / height in the 640 x 480 UI space of the main; ToScreenX / ToScreenY scale them to the window
// (WindowWidth / WindowHeight of the main). RenderBitmap draws a textured GL_TRIANGLE_FAN with y flipped to OpenGL; the
// texture coordinates of RenderImage are pixels of the bitmap divided by its size (texture of the main bitmap manager).
// RenderColorQuad (10D73810) is used by the chat boxes of CCameraNew; RenderTriangle (10D73C60) draws Lua scrollbar arrows.
// UI.LoadImage uses the original 3000-slot table and the main bitmap reader.
// RenderImageColored preserves the original RGBA/flags contract. UI/panel
// drawing and Game resources share these helpers with separate image tables.
#ifndef UIRENDER_H
#define UIRENDER_H

#include <string>

#define UI_SCREEN_WIDTH			640.0f		// dump 10E83C14
#define UI_SCREEN_HEIGHT		480.0f		// dump 10E886B4
#define UI_SCREEN_CENTER_X		320.0f		// dump 10E8E5B0
#define UI_SCREEN_CENTER_Y		240.0f		// dump 10E8E5AC
#define UI_COLOR_MAX			255.0f		// dump 10E83C08
#define UI_ASPECT_EPSILON		0.01f		// dump 10E83BA4
#define UI_ASPECT_4_3			1.3333334f	// dump 10E8B288: scale 0.8
#define UI_ASPECT_16_9			1.7777778f	// dump 10E8B28C: scale 1.0
#define UI_ASPECT_16_10			1.6f		// dump 10E899F8: scale 0.95

#define UI_BITMAP_FLAG_ADDITIVE	0x01	// dump 10D73586: glBlendFunc(GL_SRC_ALPHA, GL_ONE) instead of GL_ONE_MINUS_SRC_ALPHA
#define UI_BITMAP_FLAG_LINEAR	0x02	// dump 10D7361D: GL_LINEAR filter instead of GL_NEAREST

#define MAIN_BIND_TEXTURE		0x016288D1	// void (int bitmap) of the main (S5 BindTexture)
#define MAIN_TEXTURE_WIDTH		0x204		// float of the texture of MAIN_GET_TEXTURE
#define MAIN_TEXTURE_HEIGHT		0x208		// float
#define MAIN_TEXTURE_ID			0x215		// GLuint (not aligned)

// Native UI.LoadImage table10E8B24C:3000 paths, main bitmap100131+slot.
// Map.LoadImage uses the independent table10E8B258, bitmap103131+slot.
enum eLuaUIImageLimit
{
	LUA_UI_FIRST_BITMAP = 100131,
	MAX_LUA_UI_IMAGES = 3000,
	LUA_WORLD_FIRST_BITMAP = 103131,
};

class CUIRender
{
public:
	// Local numeric-domain predicates; no native identity or new render state.
	static bool IsFinite(float fValue);
	static bool CanTruncateToInt(float fValue);
	static float ToScreenX(float fX);			// dump 10D72530
	static float ToScreenY(float fY);			// dump 10D72560
	static float GetScale();					// dump 10D72F00: Lua UI dimensions use0.5
	static float GetUIScale();					// dump 10D72FD0
	static void CenterPosition(float* lpPos, float fWidth, float fHeight, float fScale);	// dump 10DA42F0
	static void RenderBitmap(int iBitmap, float fX, float fY, float fWidth, float fHeight, float fU, float fV, float fUWidth,
		float fVHeight, bool bScaleSize, bool bScalePos, float fAlpha, float fScale, DWORD dwColor, DWORD dwFlags);	// dump 10D73430
	static void RenderTriangle(float fX1, float fY1, float fX2, float fY2, float fX3, float fY3, DWORD dwColor);	// dump10D73C60
	static void RenderColorQuad(float fX, float fY, float fWidth, float fHeight, DWORD dwColor, float fScale);	// dump 10D73810
	static void RenderImage(int iBitmap, float fX, float fY, float fWidth, float fHeight, float fU, float fV, float fUWidth,
		float fVHeight, float fScale);			// dump 10D739B0
	static bool LoadLuaImage(int iSlot, const char* lpszPath);	// dump10D73390 ->10D731A0
	static bool HasLuaImage(int iSlot);		// dump10D73300
	static void ResetLuaImages();		// sub_10D730A0, dev reload table10E8B24C.
	static int LoadWorldImage(int iSlot, const char* lpszPath, bool bRepeat, bool bSmooth);	// sub_10D73350
	static int GetWorldImageTexture(int iSlot);	// sub_10D732D0, -1 when absent.
	static void ResetWorldImages();		// sub_10D730A0, table10E8B258.
	static bool IsLuaRendering();			// native global10FA3274
	static void SetLuaRendering(bool bRendering);
	static void IgnoreOutsideRender();		// sub_10D5A620: timestamp only, no log emission.
	static void RenderImageColored(int iBitmap, float fX, float fY, float fWidth, float fHeight, float fU, float fV, float fUWidth,
		float fVHeight, float fScale, DWORD dwColor, DWORD dwFlags);	// dump10D73B30

private:
	static int LoadImageTable(std::string* lpPaths, int iFirstBitmap, int iSlot, const char* lpszPath, int iFilter, int iWrap);
	static void ResetImageTable(std::string* lpPaths, int iFirstBitmap);
	static bool IsBitmapReady(int iBitmap);	// dump10D73100: positive dimensions
	static std::string m_LuaImagePaths[MAX_LUA_UI_IMAGES];	// Paths cached only after a successful main-reader load.
	static std::string m_WorldImagePaths[MAX_LUA_UI_IMAGES];	// Independent3000-slot Game cache.
	static ULONGLONG m_ullDrawGuardTime;		// Native10FA34B8, throttles ignored out-of-context calls.
	static bool m_bLuaRendering;			// Original UI.* drawing-context flag; not a main offset.
};

#endif
