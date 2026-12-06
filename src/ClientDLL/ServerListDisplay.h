//////////////////////////////////////////////////////////////////////
// ServerListDisplay.h
// S22 server list names and colors, dump IGC.dll 22.1.1.0 T4: RTTI CServerListDisplay (vftable 10E8BCA4), object
// 10FDB46C (0x14 bytes).
//
// Init (10D80990): Data\Local\ServerListDisplay.bmd (XML, the 32 byte XOR of the .bmd files; missing or corrupted ->
// message and exit): <ServerListDisplay Enable BattleCoreIdentifierTag> and <Server Code Type DisplayCode
// DisplayGroupName DisplayStatusText Text> with <Color State R G B A> (states 0 base, 1 click, 2 hover). Then
// InitHooks (10D80930):
// - call 0xE0848E -> AddServer (10D80620): the server entry of the main (0x114 bytes, 0xE07F2F) gets its text: with a
//   <Server> of its code / type the parts chosen by the flags (group name, "-number", Text, status text), else for the
//   types 0..3 the format text 0xFA2..0xFA5 of the main (group name, number, status text); the status text of the main
//   is 0x230 (load >= 128), 0x231 (100..127) or 0x232 (< 100).
// - jmp 0xE0C365 -> 10D80580: the colors of the <Server> (GetColors 10D80530) or the default ones of the main.
// - the pointers 0xE0C623 / 0xE0CEE4 of the main take the BattleCoreIdentifierTag text (10FDB408, 100 bytes).
#ifndef SERVERLISTDISPLAY_H
#define SERVERLISTDISPLAY_H

#define SERVERLISTDISPLAY_FILE		".\\Data\\Local\\ServerListDisplay.bmd"	// dump 10E8BB5C
#define MAX_SERVER_DISPLAY_STATE	3			// dump 10D80D50: states 0..2
#define SERVER_DISPLAY_TAG_SIZE		100			// dump 10D80AD7
#define SERVER_DISPLAY_TEXT_SIZE	0xFF		// dump 10D806C7: text of the main entry (+0x15)

#define MAIN_SERVER_ENTRY_SIZE		0x114		// dump 10D8063F
#define MAIN_SERVER_ENTRY_CREATE	0x00E07F2F	// thiscall (entry), returns the entry
#define MAIN_SERVER_GROUP_VALUE		0x00E0732B	// thiscall (group) -> entry +0x04
#define MAIN_SERVER_GROUP_ADD		0x00E07249	// thiscall (group, entry)
#define MAIN_SERVER_SET_TEXT		0x006C4B4B	// thiscall (item, text, DWORD colors[4])
// texts of the main: MAIN_GLOBAL_TEXT / MAIN_GLOBAL_TEXT_OBJECT of Language.h

// <Server> (dump 0x30 bytes, operator new; pointers in the vector +0x08)
struct SERVER_LIST_DISPLAY
{
	int Code;						// +0x00 index of the server in the list of the main
	BYTE Type;						// +0x04 type byte of the server (group +0x1B + number)
	bool DisplayCode;				// +0x05 "-number"
	bool DisplayGroupName;			// +0x06 group name (+0x30 of the group)
	bool DisplayStatusText;			// +0x07 status text 0x230..0x232 of the main
	std::string Text;				// +0x08
	DWORD Color[MAX_SERVER_DISPLAY_STATE + 1];	// +0x20 A << 24 | B << 16 | G << 8 | R; +0x2C 0 (not read from the file)
};

class CServerListDisplay
{
public:
	CServerListDisplay();			// dump 10D803D0
	virtual ~CServerListDisplay();	// dump 10D80400 (scalar deleting 10D804D0)

	void Init();					// dump 10D80990
	void InitHooks();				// dump 10D80930
	SERVER_LIST_DISPLAY* Find(int iCode, BYTE btType);	// dump 10D804F0

	static DWORD* __stdcall GetColors(int iCode, BYTE btType, DWORD* lpDefault);	// dump 10D80530 (thiscall, this not used)
	static void __cdecl AddServer(BYTE* lpGroup, int iIndex, int iLoad);			// dump 10D80620

private:
	bool m_bEnable;									// +0x04 <ServerListDisplay Enable> (default 1)
	std::vector<SERVER_LIST_DISPLAY*> m_Server;		// +0x08
};

extern CServerListDisplay gServerListDisplay;	// dump 10FDB46C
#endif
