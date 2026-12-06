//////////////////////////////////////////////////////////////////////
// EventManagerEx.h
// S22 event patches, dump IGC.dll 22.1.1.0 T4: RTTI CEventManagerEx (vftable 10E8B0A0), object 10FB16CC (8 bytes).
//
// Init (10D72070, through 10D721F0): bytes 0xFE247E = 0x0D and 0xFE248A = 0x0E, jmp 0x16323AC -> 10D720D0 (music of
// the Cursed Temple maps 45..50 by the state of the event object of the main: 1 wait music, 2 / 3 / 5 play music,
// other states / maps stop both), jmp 0xFF0553 -> 10D72000 and jmp 0xFF065A -> 10D71F90 (index of the packet built
// from its bytes 4 and 6 before the main call).
//
// C1 FA:A1 (10D7C430, VM, emulated with _port\tools\emu\t_fa_a1_map.py) gives the Boss Battle times to SetBossBattleTime
// (10D71F30) and with CustomEventWindowMove calls PatchEventWindowMove (10D71F60).
#ifndef EVENTMANAGEREX_H
#define EVENTMANAGEREX_H

#define EVENT_MUSIC_WAIT			"data\\music\\cursedtemplewait.mp3"	// dump 10E8B05C
#define EVENT_MUSIC_PLAY			"data\\music\\cursedtempleplay.mp3"	// dump 10E8B07C
#define EVENT_MAP_FIRST				0x2D		// dump 10D720D0: Cursed Temple 1
#define EVENT_MAP_LAST				0x32		// dump 10D720DD: Cursed Temple 6

#define MAIN_EVENT_OBJECT			0x0073BF20	// returns the event object (state at +8)
#define MAIN_MUSIC_PLAY				0x00FB9917	// (std::string*) cdecl
#define MAIN_MUSIC_STOP				0x00FB98B5	// (std::string*) cdecl

enum eEventMusicState
{
	EVENT_MUSIC_NONE = 0,
	EVENT_MUSIC_WAITING = 1,
	EVENT_MUSIC_PLAYING = 2,
};

enum eEventMusicTrack
{
	EVENT_MUSIC_TRACK_WAIT = 0,
	EVENT_MUSIC_TRACK_PLAY = 1,
};

class CEventManagerEx
{
public:
	CEventManagerEx();			// dump 10D71EF0
	virtual ~CEventManagerEx();	// dump 10D71F00 (scalar deleting 10D71F10)

	void Init();				// dump 10D721F0 / 10D72070
	static void SetBossBattleTime(int iToStart, int iToClose, int iPlayDuration);	// dump 10D71F30
	static void PatchEventWindowMove();				// dump 10D71F60
	void UpdateMusic();			// local part of 10D720D0
	void PlayMusic(bool bPlay, int iTrack);	// dump 10D72200

	static void __cdecl UpdateMusicHook();	// local part of 10D720D0

private:
	int m_iMusicState;			// +0x04 eEventMusicState
};

extern CEventManagerEx gEventManagerEx;	// dump 10FB16CC
#endif
