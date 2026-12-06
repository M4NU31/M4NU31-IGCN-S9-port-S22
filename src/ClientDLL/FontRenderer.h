//////////////////////////////////////////////////////////////////////
// FontRenderer.h
// S22 FreeType text renderer of the DLL UI, dump IGC.dll 22.1.1.0 T4 (unit 10DB3C50..10DB7690, no RTTI: names are ours).
//
// - CFontLoader (object 10FE38F8): bytes of the font file that FreeType keeps as a memory face. Init() checks at start
//   (10DB3CF0) that the [InstallFont] font of config.ini or ARIALUNI.TTF of the main folder exists; LoadFace (10DB4A70)
//   looks the font up by family name with DirectWrite (file path of the system collection), then with GDI (GetFontData,
//   'ttcf' collections searched by family name), and falls back to ARIALUNI.TTF.
// - CFontRenderer (object 10FE3908, constructor 10DB5830 called by startup stub 10D154E0): FreeType 2.13.3 of the client
//   (freetype.dll), glyphs rasterized with a 0.6 gamma into GL_ALPHA textures and cached by character / bold / pixel size.
//   Init (10DB6390) is called by the setup with [InstallFont] Size. Users: UILabel 10D99970 / 10DA27C0 (ported, UIElement);
//   historical Lua VA tags 10D57B50, 10D55470, 10D5AFF0, 10D67870 and camera 10D18290 / 10D18CA0 require individual mapping; current Lua/camera users exist, while ABI/render integration remains open.
// Coordinates of RenderText / RenderTextScroll: x / y in the 640 x 480 UI space (scaled by the window size of the main and y
// flipped to OpenGL), width / height of the box in window pixels (not scaled, as in the dump), color 0..255 except the alpha
// (0..1, passed as is to glColor4f).
#ifndef FONTRENDERER_H
#define FONTRENDERER_H

#include <unordered_map>
#include <ft2build.h>
#include FT_FREETYPE_H

struct IDWriteFactory;
struct IDWriteFontFamily;

#define MAIN_WINDOW_WIDTH			0x0205E604	// int WindowWidth of the main
#define MAIN_WINDOW_HEIGHT			0x0205E608	// int WindowHeight of the main

#define FONT_DEFAULT_FILE			L"ARIALUNI.TTF"	// dump 10E8EA80 / 10E8EDBC: next to the main
#define FONT_NAME_NONE				L"-1"			// dump 10E8EA9C / 10E8EDD8: [InstallFont] Name unset
#define FONT_NAME_SIZE				32				// dump 10DB3D5F: wide family name (LF_FACESIZE)
#define FONT_ERROR_SIZE				0x300			// dump 10DB3E7F: wide message of the start check

#define FONT_DEFAULT_SIZE			12		// dump 10DB63F4
#define FONT_MIN_SIZE				8		// dump 10DB6401
#define FONT_MAX_SIZE				32		// dump 10DB6414
#define FONT_MIN_PIXEL_SIZE			6		// dump 10DB6988: pixel size of a scaled text
#define FONT_MAX_PIXEL_SIZE			128		// dump 10DB6995
#define FONT_BOLD_STRENGTH			40		// dump 10DB65E4: FT_Outline_Embolden, 26.6 units
#define FONT_GAMMA					0.6		// dump 10E8EED8: alpha = pow(alpha / 255, 0.6) * 255 + 0.5
#define FONT_LINE_HEIGHT_CHAR		0x41	// dump 10DB69D8: 'A' measures the line height
#define FONT_SCROLL_SPEED			30.0f	// dump 10EDFF90: RenderTextScroll offset per unit of fScrollStep
#define FONT_UI_WIDTH				640.0f	// dump 10E83C14
#define FONT_UI_HEIGHT				480.0f	// dump 10E886B4

enum eFontAlign
{
	FONT_ALIGN_LEFT = 0,
	FONT_ALIGN_CENTER = 1,
	FONT_ALIGN_RIGHT = 2,
};

// Cached glyph (dump: 0x28 bytes, value of the map at CFontRenderer +0x30). Sizes in pixels of the rendered bitmap.
struct FONT_GLYPH_INFO
{
	GLuint Texture;		// +0x00 GL_ALPHA texture of the bitmap (0 when the glyph could not be loaded)
	float Width;		// +0x04 bitmap.width
	float Height;		// +0x08 bitmap.rows
	float BearingX;		// +0x0C bitmap_left
	float BearingY;		// +0x10 bitmap_top
	float Advance;		// +0x14 advance.x >> 6
	FT_BBox Box;		// +0x18 xMin/yMin/xMax/yMax; direct FT_Glyph_Get_CBox output, or 0 / 0 / width / rows on failure
};

class CFontLoader
{
public:
	void CheckFont();										// dump 10DB3CF0
	bool LoadFace(FT_Library lpLibrary, FT_Face* lpFace);	// dump 10DB4A70
	void Clear();											// dump 10DB4C80

	static bool IsFaceUsable(FT_Face lpFace);				// dump 10DB3F20

private:
	static IDWriteFontFamily* FindFamily(IDWriteFactory* lpFactory, const wchar_t* lpszName);	// dump 10DB4900
	static bool GetFamilyFile(IDWriteFontFamily* lpFamily, std::wstring* lpPath, UINT32* lpIndex);	// dump 10DB3F50
	static bool IsFontInstalled(const wchar_t* lpszName);	// dump 10DB4470
	static bool FindFontFile(const wchar_t* lpszName, std::wstring* lpPath, UINT32* lpIndex);	// dump 10DB44D0
	static void GetFontName(wchar_t* lpszName);				// dump 10DB4C90 ([InstallFont] Name, FONT_NAME_SIZE)
	bool LoadFile(FT_Library lpLibrary, FT_Face* lpFace, const wchar_t* lpszPath, FT_Long iIndex);	// dump 10DB45F0
	bool LoadSystemFont(FT_Library lpLibrary, FT_Face* lpFace, const wchar_t* lpszName);	// dump 10DB4700
	FT_Long FindCollectionFace(FT_Library lpLibrary, bool bCollection, DWORD dwSize, const wchar_t* lpszName);	// dump 10DB4350
	void Release();											// dump 10DB4CE0

	std::vector<BYTE> m_FontData;	// +0x00 font file (FT_New_Memory_Face keeps a pointer to it)
};

class CFontRenderer
{
public:
	CFontRenderer();		// dump 10DB5830
	virtual ~CFontRenderer();	// dump 10DB5B90

	bool Init(int iSize);	// dump 10DB6390
	int GetSize() { return this->m_iSize; }	// CFontRenderer +8, read by its users
	float MeasureText(const std::string& strText, bool bBold, float fSize);	// dump 10DB6260
	void RenderText(const std::string& strText, float fX, float fY, float fWidth, float fHeight, float fScale, float fRed,
		float fGreen, float fBlue, float fAlpha, int iAlign, bool bBold);	// dump 10DB6AA0
	void RenderTextScroll(const std::string& strText, float fX, float fY, float fWidth, float fHeight, float fScale,
		float fRed, float fGreen, float fBlue, float fAlpha, int iAlign, float fScrollStep, float* lpScroll, bool bRestart,
		bool bBold);	// dump 10DB7070

private:
	void Release();			// dump 10DB5F50
	FONT_GLYPH_INFO GetGlyph(wchar_t wcChar, bool bBold, int iPixelSize);	// dump 10DB6470
	float GetLineHeight(bool bBold, int iPixelSize);	// dump 10DB69B0
	int GetPixelSize(float fScale);						// dump 10DB6960
	bool GetAutoHint(int iPixelSize);					// dump 10DB5E50
	bool CheckAutoHint();								// dump 10DB6910
	static int GetRenderedRows(FT_Face lpFace, FT_ULong iChar, FT_Int32 iFlags);	// dump 10DB7690
	void GetGlyphBox(FONT_GLYPH_INFO* lpInfo);	// dump 10DB5EE0
	static std::wstring ConvertText(const std::string& strText);	// dump 10DB5FE0
	static float GetScreenX(float fX);					// dump 10DB6200
	static float GetScreenY(float fY);					// dump 10DB6230
	static float FlipScreenY(float fY);					// dump 10DB6450
	static void BeginScissor(bool bScissor, const GLint* lpBox, float fX, float fY, float fWidth, float fHeight);	// dump 10DB6C5D..10DB6D8B / 10DB724C..10DB736C

	FT_Library m_Library;	// +0x00
	FT_Face m_Face;			// +0x04
	int m_iSize;			// +0x08 base pixel size (Init: [InstallFont] Size, 8..32, 12 by default)
	int m_iPixelSize;		// +0x0C pixel size set in the face (FT_Set_Pixel_Sizes)
	std::unordered_map<int, bool> m_AutoHint;					// +0x10 GetAutoHint result by pixel size
	std::unordered_map<DWORD, FONT_GLYPH_INFO> m_Glyph;			// +0x30 key: char | bold << 16 | pixel size << 17
	std::unordered_map<DWORD, float> m_LineHeight;				// +0x50 key: 'A' | bold << 16 | pixel size << 17
	// +0x70 / +0x74: zeroed by the constructor, no other access found
};

extern CFontLoader gFontLoader;		// dump 10FE38F8
extern CFontRenderer gFontRenderer;	// dump 10FE3908
#endif
