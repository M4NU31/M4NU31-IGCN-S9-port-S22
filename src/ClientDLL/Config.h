//////////////////////////////////////////////////////////////////////
// Config.h
// S22 client options of config.ini, dump IGC.dll 22.1.1.0 T4: RTTI CConfig (vftable 10E841D4), global object 10EFB670.
// CConfig::Load (10D1C590) is complete. The readers of each option (absolute address 10EFB670 + offset in the dump) are
// listed next to each member. Protected consumers recovered after the initial
// audit are noted explicitly; Engine owns their cached selection state.
#ifndef CONFIG_H
#define CONFIG_H

#define MAX_CONFIG_LANGUAGE		6	// [Language] ID 0..5, one code page per language
#define MAX_CONFIG_CODEPAGE		15	// dump 10E84194: code pages selectable by the [Language] Set characters
#define MAX_CONFIG_FONT_NAME	128	// dump 10D1C68E: buffer of [InstallFont] Name

class CConfig
{
public:
	CConfig();			// dump 10D1BFF0
	virtual ~CConfig();	// dump 10D1C150

	void Load();		// dump 10D1C590

	int GetLanguage() { return this->m_iLanguage; }					// dump 10D23290 (CConfig +4)
	int GetCodePage() { return this->m_iCodePage; }					// CConfig +8
	std::string GetFontName() { return this->m_strFontName; }		// dump 10DB4540 (CConfig +0x24)
	int GetFontCheck() { return this->m_iFontCheck; }				// CConfig +0x3C
	int GetFontHinting() { return this->m_iFontHinting; }			// CConfig +0x40
	bool GetFontLibCheck() { return this->m_bFontLibCheck; }		// CConfig +0x44
	int GetGrassMode() { return this->m_iGrassMode; }				// CConfig +0x48
	bool GetDebugConsole() { return this->m_bDebugConsole; }
	bool GetTraceIO() { return this->m_bTraceIO; }
	int GetWindowWidth() { return this->m_iWindowWidth; }		// ours: config.ini [Display] Width (0 = the main's own choice)
	int GetWindowHeight() { return this->m_iWindowHeight; }		// ours: config.ini [Display] Height					// ours: config.ini [Debug] TraceIO (default 0)			// ours: config.ini [Debug] Console (default 0)
	int GetFontSize() { return this->m_iFontSize; }					// CConfig +0x4C
	bool GetTitleFps() { return this->m_bTitleFps; }				// CConfig +0x50
	int GetShadowMode() { return this->m_iShadowMode; }				// CConfig +0x54
	int GetShadowAlpha() { return this->m_iShadowAlpha; }			// CConfig +0x58
	bool GetShadowStencil() { return this->m_bShadowStencil; }		// CConfig +0x5C
	bool GetEngineOptimize() { return this->m_bEngineOptimize; }	// CConfig +0x5D
	bool GetEngineDecal() { return this->m_bEngineDecal; }			// CConfig +0x5E
	bool GetEngineTransform() { return this->m_bEngineTransform; }	// CConfig +0x5F
	bool GetEngineMesh() { return this->m_bEngineMesh; }			// CConfig +0x60; MeshRenderer821B0
	bool GetEngineMeshBuffer() { return this->m_bEngineMeshBuffer; }	// CConfig +0x61
	bool GetEngineMeshBufferForce() { return this->m_bEngineMeshBufferForce; }	// CConfig +0x62
	bool GetEngineFrame() { return this->m_bEngineFrame; }			// CConfig +0x63
	bool GetEngineMath() { return this->m_bEngineMath; }			// CConfig +0x64
	bool GetEngineAnimation() { return this->m_bEngineAnimation; }	// CConfig +0x65
	bool GetEngineSprites() { return this->m_bEngineSprites; }		// CConfig +0x66; SpriteRenderer82290
	bool GetEngineLookup() { return this->m_bEngineLookup; }		// CConfig +0x67
	bool GetTestKey1() { return this->m_bTestKey1; }				// CConfig +0x69
	bool GetOption6A() { return this->m_bOption6A; }				// dump 10D27110 (CConfig +0x6A)
	bool GetOption6B() { return this->m_bOption6B; }				// CConfig +0x6B
	void SetOption6A(bool bValue) { this->m_bOption6A = bValue; }	// dump 10D7D180
	void SetOption6B(bool bValue) { this->m_bOption6B = bValue; }	// dump 10D7D130
	bool GetDisableDebugConsole() { return this->m_bDisableDebugConsole; }	// CConfig +0x6C
	bool GetFog() { return this->m_bFog; }							// CConfig +0x6D
	bool GetCulling() { return this->m_bCulling; }					// CConfig +0x6E
	int GetChatBubbleRange() { return this->m_iChatBubbleRange; }	// CConfig +0x70
	int GetPlateMinScale() { return this->m_iPlateMinScale; }		// CConfig +0x74
	bool GetPlateHoverFullSize() { return this->m_bPlateHoverFullSize; }	// CConfig +0x78

	static std::string GetFilePath(const char* lpszFile);		// dump 10D1C1D0
	static std::wstring GetFilePathW(const wchar_t* lpszFile);	// dump 10D1C350

private:
	static int GetCodePageIndex(char cValue);				// dump 10D1C530
	int GetLanguageCodePage(int iLanguage);					// dump 10D1C570

	int m_iLanguage;								// +0x04 [Language] ID (0)
	int m_iCodePage;								// +0x08 code page of the language (1252 by default)
	int m_iLanguageCodePage[MAX_CONFIG_LANGUAGE];	// +0x0C [Language] Set ("7"): one code page per language, -1 unset
	std::string m_strFontName;						// +0x24 [InstallFont] Name ("-1"): read by 10DB3CF0 / 10DB4A70
	int m_iFontCheck;								// +0x3C [InstallFont] Check (0): read by 10DB3CF0
	int m_iFontHinting;								// +0x40 [InstallFont] Hinting (0): read by 10DB5E50
	bool m_bFontLibCheck;							// +0x44 [InstallFont] FontLibCheck (1): read by FontWatch 10D8A570
	int m_iGrassMode;								// +0x48 [Graphics] GrassMode (0): GrassRenderer, sub_10D87310/10D87370
	bool m_bDebugConsole;
	int m_iWindowWidth;
	int m_iWindowHeight;
	bool m_bTraceIO;								// ours: write TraceIO.log (registry, files, display, window calls)							// ours: open the "Main" debug console window
	int m_iFontSize;								// +0x4C [InstallFont] Size (12): argument of 10DB6390 in the setup
	bool m_bTitleFps;								// +0x50 [Performance] TitleFps (0): FPS in the window title (10DBCBE0)
	int m_iShadowMode;								// +0x54 [Performance] ShadowMode (0): ShadowRenderer, sub_10D818B0
	int m_iShadowAlpha;								// +0x58 [Performance] ShadowAlpha (50): ShadowRenderer, sub_10D818B0
	bool m_bShadowStencil;							// +0x5C [Performance] ShadowStencil (1): ShadowRenderer, sub_10D818B0
	bool m_bEngineOptimize;							// +0x5D [Performance] EngineOptimize (1): Engine cached Optimize, selectors81FA0..82300
	bool m_bEngineDecal;							// +0x5E [Performance] EngineDecal (1): DecalRenderer, sub_10D81FA0
	bool m_bEngineTransform;						// +0x5F [Performance] EngineTransform (1): ModelTransform, sub_10D82300
	bool m_bEngineMesh;								// +0x60 [Performance] EngineMesh (1): read by 10D84FD0
	bool m_bEngineMeshBuffer;						// +0x61 [Performance] EngineMeshBuffer (1): read by 10D84FD0
	bool m_bEngineMeshBufferForce;					// +0x62 [Performance] EngineMeshBufferForce (0): read by 10D84FD0
	bool m_bEngineFrame;							// +0x63 [Performance] EngineFrame (1): FrameLimiter, sub_10D82070/10D86430
	bool m_bEngineMath;								// +0x64 [Performance] EngineMath (1): MathOptimizer, sub_10D82150/10D88040
	bool m_bEngineAnimation;						// +0x65 [Performance] EngineAnimation (1): ModelAnimation81F30
	bool m_bEngineSprites;							// +0x66 [Performance] EngineSprites (1): no reader found outside the VM
	bool m_bEngineLookup;							// +0x67 [Performance] EngineLookup (1): ModelLookup820E0
	bool m_bTestKey1;								// +0x69 [Test] Key1 (1): read by CItemExt 10D74020 and 10D7CC40
	// +0x6A / +0x6B are not in config.ini: C3 FA:AA (10D7C810, VM, emulated with _port\tools\emu\t_fa_aa.py) sets them
	// from the [Lua] section of the server PluginSettings.ini. +0x6A is read by 10D4A9B0, 10D53D90, 10D6EB40, 10D73300 and
	// 10D27110 (from 10D4A060); +0x6B gates Fog / Culling in 10D2F0A0 and is read by 10D17FC0, 10D195E0, 10D27140,
	// 10D29EF0, 10D51560.
	bool m_bOption6A;								// +0x6A ClientDevMode, only set when LuaUIEnable (10D7D180)
	bool m_bOption6B;								// +0x6B LuaCustomMapEnable (10D7D130)
	bool m_bDisableDebugConsole;					// +0x6C [Lua] DisableDebugConsole (0): no reader found outside the VM
	bool m_bFog;									// +0x6D [Graphics] Fog (1): read by 10D2F0A0
	bool m_bCulling;								// +0x6E [Graphics] Culling (1): read by 10D2F0A0
	int m_iChatBubbleRange;							// +0x70 [Graphics] ChatBubbleRange (15): read by 10D17FC0
	int m_iPlateMinScale;							// +0x74 [Graphics] PlateMinScale (35, compared with 100): read by 10D195E0 / 10D188B0
	bool m_bPlateHoverFullSize;						// +0x78 [Graphics] PlateHoverFullSize (1): read by 10D188B0
};

extern CConfig g_Config;	// dump 10EFB670
#endif
