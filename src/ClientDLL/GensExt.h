//////////////////////////////////////////////////////////////////////
// GensExt.h
// S22 Gens battle zones, dump IGC.dll 22.1.1.0 T4: RTTI CGensExt (vftable 10E8B0A8), object 10FB16F0 (0x378 bytes).
// Replaces the 9.5 GensExt (iBattleZoneMapList[103] / iBattleZoneWarpList[60], GensWarpMenuFix, GCSetBattleZoneData);
// names taken from it.
//
// C2 FA:F8 (10D7C410 -> 10D72430) replaces the battle zone maps (a map is a battle zone when its entry holds its own
// number) and the warp list (20 x 6, the count of the entries that are not -1 is kept). Init (10D72380):
// - jmp 0x14971BD -> IsBattleZoneMap (10D723C0) replaces that function of the main.
// - jmp 0x91AEAA -> 10D723E0: the current map (0x205E5CC) decides the path 0x91AF11 (battle zone) / 0x91AEB3.
// - jmp 0x938290 -> 10D724D0 (9.5 GensWarpMenuFix): the first "count" warps go through 0xEDBE15 (0x732ECC0, warp, 1)
//   / 0x87D861 / 0xAB1FE7 of the main, then 0x938350.
#ifndef GENS_EXT_H
#define GENS_EXT_H

#include "protocol.h"

#define MAX_BATTLEZONE_MAP			200			// dump 10D723F3
#define MAX_BATTLEZONE_WARP			120			// dump 10D72451: 20 rows of 6
#define BATTLEZONE_WARP_NONE		0xFFFFFFFF

#pragma pack(1)
struct PMSG_GENS_BATTLEZONE_DATA_RECV	// C2 FA:F8 GS -> client, 888 bytes (9.5 _tagPMSG_SEND_GENS_BATTLEZONE_DATA)
{
	PWMSG_HEAD2 h;
	BYTE btPad;
	WORD wMapList[MAX_BATTLEZONE_MAP];		// +0x006
	BYTE btPad2[2];
	DWORD dwWarpList[MAX_BATTLEZONE_WARP];	// +0x198
};
#pragma pack()

static_assert(sizeof(PMSG_GENS_BATTLEZONE_DATA_RECV) == 0x378, "PMSG_GENS_BATTLEZONE_DATA_RECV must be 888 bytes");

class CGensExt
{
public:
	CGensExt();				// dump 10D72340
	virtual ~CGensExt();

	void Init();			// dump 10D72380
	void SetBattleZoneData(WORD* lpMapList, DWORD* lpWarpList);	// dump 10D72430
	void GCBattleZoneDataRecv(PMSG_GENS_BATTLEZONE_DATA_RECV* lpMsg);	// dump 10D7C410 (GameProtocol)

	static bool __cdecl IsBattleZoneMap(int iMap);	// dump 10D723C0
	static int __cdecl IsCurrentBattleZoneMap();		// local condition of 10D723E0

	WORD m_wMapList[MAX_BATTLEZONE_MAP];		// +0x004 0xFFFF none
	DWORD m_dwWarpList[MAX_BATTLEZONE_WARP];	// +0x194 BATTLEZONE_WARP_NONE none
	int m_iWarpCount;							// +0x374 warps that are not BATTLEZONE_WARP_NONE
};

extern CGensExt gGensExt;	// dump 10FB16F0
#endif
