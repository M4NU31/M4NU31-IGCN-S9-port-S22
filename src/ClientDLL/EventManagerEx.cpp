//////////////////////////////////////////////////////////////////////
// EventManagerEx.cpp
#include "stdafx.h"
#include "EventManagerEx.h"
#include "HookManager.h"
#include "MapAttrExt.h"

CEventManagerEx gEventManagerEx;

typedef BYTE* (__cdecl* tEventObject)();
typedef void (__cdecl* tEventMusic)(std::string* lpFile);

static DWORD g_dwEventMusicNext = 0x016323DF;	// dump 10EDFB4C
static DWORD g_dwEventIndex1Next = 0x00FF056A;	// dump 10EDFB50
static DWORD g_dwEventIndex2Next = 0x00FF0671;	// dump 10EDFB54
static DWORD g_dwUpdateMusic = (DWORD)&CEventManagerEx::UpdateMusicHook;

// dump 10D720D0 (jmp at 0x16323AC)
static void __declspec(naked) EventMusicHook()
{
	__asm
	{
		CALL DWORD PTR DS:[g_dwUpdateMusic];
		JMP DWORD PTR DS:[g_dwEventMusicNext];
	}
}

// dump 10D72000 (jmp at 0xFF0553): packet [ebp - 0x10], index = byte 4 << 8 | byte 6, then the main call of 0xFF056A
// with (2, index, [ebp - 0x28], 0, 1) on [ebp - 0x124]
static void __declspec(naked) EventIndex1Hook()
{
	__asm
	{
		MOV EDX, DWORD PTR SS:[EBP - 0x10];
		MOVZX ECX, BYTE PTR DS:[EDX + 6];
		MOVZX EAX, BYTE PTR DS:[EDX + 4];
		SHL EAX, 8;
		OR ECX, EAX;
		PUSH 1;
		PUSH 0;
		PUSH DWORD PTR SS:[EBP - 0x28];
		MOVZX EDX, CX;
		PUSH EDX;
		PUSH 2;
		MOV ECX, DWORD PTR SS:[EBP - 0x124];
		JMP DWORD PTR DS:[g_dwEventIndex1Next];
	}
}

// dump 10D71F90 (jmp at 0xFF065A): the same with (1, index, [ebp - 0x2C], 0, 1) on [ebp - 0x84]
static void __declspec(naked) EventIndex2Hook()
{
	__asm
	{
		MOV EDX, DWORD PTR SS:[EBP - 0x10];
		MOVZX ECX, BYTE PTR DS:[EDX + 6];
		MOVZX EAX, BYTE PTR DS:[EDX + 4];
		SHL EAX, 8;
		OR ECX, EAX;
		PUSH 1;
		PUSH 0;
		PUSH DWORD PTR SS:[EBP - 0x2C];
		MOVZX EDX, CX;
		PUSH EDX;
		PUSH 1;
		MOV ECX, DWORD PTR SS:[EBP - 0x84];
		JMP DWORD PTR DS:[g_dwEventIndex2Next];
	}
}

// dump 10D71EF0
CEventManagerEx::CEventManagerEx()
{
	this->m_iMusicState = EVENT_MUSIC_NONE;
}

// dump 10D71F00
CEventManagerEx::~CEventManagerEx()
{
}

// dump 10D71F30: C1 FA:A1 Boss Battle ToStart / ToClose / PlayDuration into the main
void CEventManagerEx::SetBossBattleTime(int iToStart, int iToClose, int iPlayDuration)
{
	ChangeAddress(0x006C2582, iToStart);
	ChangeAddress(0x006C258C, iToClose);
	ChangeAddress(0x006C2596, iPlayDuration);
}

// dump 10D71F60: C1 FA:A1 btCustomEventWindowMove
void CEventManagerEx::PatchEventWindowMove()
{
	MemSet(0x00F333C7, ASM_JMPS, 1);
	MemSet(0x00F34048, ASM_NOP, 2);
}

// dump 10D721F0 -> 10D72070
void CEventManagerEx::Init()
{
	SetOp(0x016323AC, ASM_JMP, (DWORD)&EventMusicHook);
	SetOp(0x00FF0553, ASM_JMP, (DWORD)&EventIndex1Hook);
	SetOp(0x00FF065A, ASM_JMP, (DWORD)&EventIndex2Hook);

	MemSet(0x00FE247E, 0x0D, 1);
	MemSet(0x00FE248A, 0x0E, 1);
}

// local part of 10D720D0: music of the Cursed Temple maps by the state of the event (+8 of the main object)
void CEventManagerEx::UpdateMusic()
{
	int iMap = *(int*)MAIN_MAP_NUMBER;

	if (iMap >= EVENT_MAP_FIRST && iMap <= EVENT_MAP_LAST)
	{
		int iState = *(int*)(((tEventObject)MAIN_EVENT_OBJECT)() + 8);

		if (iState == 1)
		{
			if (this->m_iMusicState != EVENT_MUSIC_WAITING)
			{
				this->m_iMusicState = EVENT_MUSIC_WAITING;
				this->PlayMusic(true, EVENT_MUSIC_TRACK_WAIT);
			}

			return;
		}

		if (iState == 2 || iState == 3 || iState == 5)
		{
			if (this->m_iMusicState != EVENT_MUSIC_PLAYING)
			{
				this->m_iMusicState = EVENT_MUSIC_PLAYING;
				this->PlayMusic(false, EVENT_MUSIC_TRACK_WAIT);
				this->PlayMusic(true, EVENT_MUSIC_TRACK_PLAY);
			}

			return;
		}
	}

	if (this->m_iMusicState != EVENT_MUSIC_NONE)
	{
		this->m_iMusicState = EVENT_MUSIC_NONE;
		this->PlayMusic(false, EVENT_MUSIC_TRACK_WAIT);
		this->PlayMusic(false, EVENT_MUSIC_TRACK_PLAY);
	}
}

// dump 10D72200: the std::string of the file goes to the music functions of the main (same MSVC layout assumed)
void CEventManagerEx::PlayMusic(bool bPlay, int iTrack)
{
	std::string Wait = EVENT_MUSIC_WAIT;
	std::string Play = EVENT_MUSIC_PLAY;
	std::string* lpFile;

	if (iTrack == EVENT_MUSIC_TRACK_WAIT)
	{
		lpFile = &Wait;
	}
	else if (iTrack == EVENT_MUSIC_TRACK_PLAY)
	{
		lpFile = &Play;
	}
	else
	{
		return;
	}

	((tEventMusic)((bPlay == true) ? MAIN_MUSIC_PLAY : MAIN_MUSIC_STOP))(lpFile);
}

// local part of 10D720D0
void __cdecl CEventManagerEx::UpdateMusicHook()
{
	gEventManagerEx.UpdateMusic();
}
