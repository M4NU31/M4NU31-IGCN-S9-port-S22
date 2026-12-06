//////////////////////////////////////////////////////////////////////
// MapAttrExt.h
// S22 attribute byte per map, dump IGC.dll 22.1.1.0 T4: RTTI CMapAttrExt (vftable 10E89D34), object 10FB0F78
// (0xD0 bytes).
//
// C2 FA:F7 (10D6D560) fills the byte of the maps 0..199. Init (10D6D690) hooks two places of the main (jmp 0x1474A91 ->
// 10D6D5D0, jmp 0x14751E8 -> 10D6D630): with the byte of the current map (0x205E5CC) == 1, or the switch +0xCD on
// while +0xCC is set, the main skips the call 0xC4A913(0x11) that follows.
//
// +0xCD is switched by F12 of Controller::KeyboardProc (10D1D1E2, CLanguage 1/5 and 1/6 notices) while +0xCC is set.
// +0xCC is set by C1 FA:A1 btAllowAllMapPKCtrlMode (10D7D0D0, VM, emulated with _port\tools\emu\t_fa_a1_map.py).
#ifndef MAPATTREXT_H
#define MAPATTREXT_H

#include "protocol.h"

#define MAX_MAP_ATTR_EXT			200			// dump 10D6D57F
#define MAIN_MAP_NUMBER				0x0205E5CC	// int: current map
#define MAIN_MAP_ATTR_CALL			0x00C4A913	// call (0x11) replaced by the hooks

#pragma pack(1)
struct PMSG_MAP_ATTR_EXT_RECV	// C2 FA:F7 GS -> client, 205 bytes
{
	PWMSG_HEAD2 h;
	BYTE btAttr[MAX_MAP_ATTR_EXT];	// +5 byte of the maps 0..199
};
#pragma pack()

static_assert(sizeof(PMSG_MAP_ATTR_EXT_RECV) == 205, "PMSG_MAP_ATTR_EXT_RECV must be 205 bytes");

class CMapAttrExt
{
public:
	CMapAttrExt();				// dump 10D6D510
	virtual ~CMapAttrExt();		// dump 10D6D520 (scalar deleting 10D6D530)

	void Init();				// dump 10D6D690
	void SetSwitchEnable(bool bValue) { this->m_bVmSwitchEnable = bValue; }	// dump 10D7D0D0 (+0xCC)
	void GCMapAttrRecv(PMSG_MAP_ATTR_EXT_RECV* lpMsg);	// dump 10D6D560
	void SetMapAttr(int iMap, BYTE btValue);	// dump 10D6D6E0
	BYTE GetMapAttr(int iMap);					// dump 10D6D5B0
	bool IsSwitchOn() { return this->m_bSwitch; }			// dump 10D6D590 (+0xCD)
	bool IsSwitchEnabled() { return this->m_bVmSwitchEnable; }	// dump 10D6D5A0 (+0xCC)
	void SetSwitch(bool bSwitch) { this->m_bSwitch = bSwitch; }	// dump 10D1D205 / 10D1D21F (Controller F12)

	static int __cdecl IsSkipped();				// local condition of 10D6D5D0 / 10D6D630

private:
	BYTE m_btAttr[MAX_MAP_ATTR_EXT];	// +0x04
	bool m_bVmSwitchEnable;				// +0xCC C1 FA:A1 btAllowAllMapPKCtrlMode
	bool m_bSwitch;						// +0xCD switched by F12 (Controller)
};

extern CMapAttrExt gMapAttrExt;	// dump 10FB0F78
#endif
