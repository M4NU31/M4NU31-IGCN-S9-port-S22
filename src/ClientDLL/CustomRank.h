//////////////////////////////////////////////////////////////////////
// CustomRank.h
// S22 rank icons, dump IGC.dll 22.1.1.0 T4: RTTI CCustomRank (vftable 10E85D90), object 10F93B08 (0x22D0 bytes).
//
// Init (10D2E3B0): Data\Local\CustomRank.bmd (XML with the 32 byte XOR of the .bmd files) -> up to 120 ranks, and the
// call 0xC3B6BE of the main (0xC3B7B6: loads Interface\newui_Figure_ground.tga as 0x7D4D) -> LoadBitmaps 10D2E7A0, which
// loads that file as 0x7B59, the image of every rank (Custom\Interface\<ImageName>, ids from 100000) and the custom UI
// bitmaps of CMainPatch (10D73140). Render (10D2E7E0) draws one frame of the 12 frame animation of a rank image (sprite
// sheet of 5 x 3 cells); CRankBar draws them over the players. GS counterpart: CustomRankSystem (Plugins\CustomRank.xml).
#ifndef CUSTOMRANK_H
#define CUSTOMRANK_H

#define CUSTOMRANK_FILE				".\\Data\\Local\\CustomRank.bmd"	// dump 10E85C88
#define MAX_CUSTOM_RANK				120			// dump 10D2E2E3 / 10D2E374
#define CUSTOMRANK_IMAGE_NAME		32			// dump 10D2E6B9: 31 characters + 0
#define CUSTOMRANK_FIRST_BITMAP		100000		// dump 10D2E30B: bitmap id of the first rank image
#define CUSTOMRANK_GROUND_BITMAP	0x7B59		// dump 10D2E7AE: Interface\newui_Figure_ground.tga (the main uses 0x7D4D)
#define CUSTOMRANK_FRAMES			12			// dump 10D2E8B3: animation frames (100 ms each)
#define CUSTOMRANK_FRAME_WIDTH		0.1758f		// dump 10E85D94 (0x3E3404EA): u of a cell
#define CUSTOMRANK_FRAME_HEIGHT		0.1170f		// dump 10D2E7F8 (0x3DEF9DB2): v of a cell

#define MAIN_LOADBITMAP_HOOK		0x00C3B6BE	// call 0xC3B7B6 (newui_Figure_ground.tga) in the UI bitmap loader of the main
#define MAIN_RENDER_BITMAP			0x0162B9D2	// RenderBitmap(id, x, y, width, height, u, v, uWidth, vHeight, scale, startScale, alpha)

typedef void (__cdecl* tMainRenderBitmap)(int iBitmap, float fX, float fY, float fWidth, float fHeight, float fU, float fV, float fUWidth, float fVHeight, bool bScale, bool bStartScale, float fAlpha);

// Rank of CustomRank.bmd (dump 0x48 bytes from CCustomRank +4; Index -1 = free)
struct CUSTOM_RANK_INFO
{
	int Index;			// +0x00 order in the file (0..119)
	int MinLevel;		// +0x04
	int MaxLevel;		// +0x08
	int MinReset;		// +0x0C
	int MaxReset;		// +0x10
	int MinGrandReset;	// +0x14 not read by the client (0); MinGR / MaxGR at the same offsets in the GS
	int MaxGrandReset;	// +0x18
	int VipType;		// +0x1C
	int IWCLord;		// +0x20
	int Bitmap;			// +0x24 bitmap id of ImageName (LoadImages)
	char ImageName[CUSTOMRANK_IMAGE_NAME];	// +0x28 file under Custom\Interface
};

static_assert(sizeof(CUSTOM_RANK_INFO) == 0x48, "CUSTOM_RANK_INFO must be 0x48 bytes");

class CCustomRank
{
public:
	CCustomRank();				// dump 10D2E2E0
	virtual ~CCustomRank();		// dump 10D2E330

	void Init();				// dump 10D2E3B0
	CUSTOM_RANK_INFO* GetRank(int iIndex);	// dump 10D2E370
	void Render(int iBitmap, float fX, float fY, float fWidth, float fHeight);	// dump 10D2E7E0

private:
	void Load();				// dump 10D2E430
	bool SetRank(CUSTOM_RANK_INFO Info);	// dump 10D2E8D0
	void LoadImages();			// dump 10D2E3C0
	static void LoadBitmaps();	// dump 10D2E7A0 (replaces the call 0xC3B6BE)

	CUSTOM_RANK_INFO m_Rank[MAX_CUSTOM_RANK];	// +0x0004
	char m_szPath[MAX_PATH];					// +0x21C4 path of the last image
	int m_iNextBitmap;							// +0x22C8
	int m_iFrame;								// +0x22CC animation frame (0..11)
};

extern CCustomRank gCustomRank;	// dump 10F93B08
#endif
