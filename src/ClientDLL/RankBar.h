//////////////////////////////////////////////////////////////////////
// RankBar.h
// S22 rank icon over the players, dump IGC.dll 22.1.1.0 T4: RTTI CRankBar (vftable 10E8A15C), object 10FB1050 (0x644 bytes).
//
// C2 FA:B2 (10D7C320) replaces the list of (object index, rank) of the viewport; every frame (FrameTick 10D718E0, main
// scene only) the visible players with a rank get the CCustomRank image (95 x 30) centered over the head: position of
// the character + 210 in z, projected, and raised by 15 / 25 / 45 / 55 / 75 by its helm, wings or mount.
#ifndef RANKBAR_H
#define RANKBAR_H

#include "protocol.h"

#define MAX_RANKBAR_USER		400		// dump 10D7183C / 10D71862: entries (and characters of the main)
#define RANKBAR_INDEX_NONE		0xFFFF	// free entry
#define RANKBAR_RANK_NONE		0xFF	// no rank
#define RANKBAR_HEAD_HEIGHT		210.0f	// dump 10E8A170: added to the z of the character
#define RANKBAR_WIDTH			95.0f	// dump 10D71B1B (0x42BE0000)
#define RANKBAR_HEIGHT			30.0f	// dump 10D71B10 (0x41F00000)
#define RANKBAR_LEFT			50		// dump 10D71B18: x - 50

#define MAIN_SCENE				0x020913A0	// int SceneFlag of the main (6 = main scene)
#define MAIN_SCENE_MAIN			6
#define MAIN_PROJECTION			0x01627DA7	// Projection(vec3* position, int* x, int* y) (cdecl)

typedef void (__cdecl* tMainProjection)(float* lpPosition, int* lpX, int* lpY);

// main character fields read by the frame (offsets of the CHARACTER of main_dump_SCY.exe)
#define CHARACTER_CLASS_STATE	0x0004	// BYTE: 0 / 1 use the equipment heights, other values 15
#define CHARACTER_KEY			0x0046	// WORD: object index (the index of C2 FA:B2)
#define CHARACTER_WING			0x21AC	// WORD: 0xFFFF without wings
#define CHARACTER_HELM			0x3236	// WORD: equipment model that raises the icon (0xFFFF none)
#define CHARACTER_MOUNT			0x323C	// BYTE: > 0 riding (55)
#define CHARACTER_LIVE			0x325C	// BYTE
#define CHARACTER_KIND			0x3297	// BYTE: 1 = player
#define CHARACTER_POSITION		0x33B4	// float[3]

#pragma pack(1)
struct PMSG_CUSTOM_RANK_ENTRY	// 4 bytes from +6 of C2 FA:B2 (GS PMSG_CUSTOM_RANK_ENTRY)
{
	WORD wIndex;	// +0 object index
	BYTE btRank;	// +2 CustomRank.bmd rank, 0xFF none
	BYTE btPad;		// +3
};

struct PMSG_CUSTOM_RANK_VIEWPORT	// C2 FA:B2 GS -> client (GS CustomRankSystem::GCSendViewport 1402D7F80)
{
	PWMSG_HEAD2 h;
	BYTE btCount;	// +5
};
#pragma pack()

static_assert(sizeof(PMSG_CUSTOM_RANK_ENTRY) == 4, "PMSG_CUSTOM_RANK_ENTRY must be 4 bytes");
static_assert(sizeof(PMSG_CUSTOM_RANK_VIEWPORT) == 6, "PMSG_CUSTOM_RANK_VIEWPORT must be 6 bytes");

class CRankBar
{
public:
	CRankBar();				// dump 10D717D0
	virtual ~CRankBar();	// dump 10D71800

	void Clear();			// dump 10D71880
	void GCRankViewportRecv(PMSG_CUSTOM_RANK_VIEWPORT* lpMsg);	// dump 10D7C320
	void FrameTick();		// dump 10D718E0

private:
	PMSG_CUSTOM_RANK_ENTRY* Find(WORD wIndex);	// dump 10D71840
	void Add(PMSG_CUSTOM_RANK_ENTRY* lpEntry);	// dump 10D718A0
	static float GetHeadOffset(BYTE* lpCharacter);	// dump 10D719CF..10D71AF3 / 10D71B60

	PMSG_CUSTOM_RANK_ENTRY m_User[MAX_RANKBAR_USER];	// +0x04
};

extern CRankBar gRankBar;	// dump 10FB1050
#endif
