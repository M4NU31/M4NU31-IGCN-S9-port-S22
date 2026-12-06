//////////////////////////////////////////////////////////////////////
// CharacterSelect.h
// S22 character creation classes, dump IGC.dll 22.1.1.0 T4: RTTI CCharacterSelect (vftable 10E83E20), object 10EFB658.
//
// C1 FA:DE (10D7C0E0, GS PMSG_CHARLIST_ENABLE_CREATION of JGPGetCharList) sets the classes that can be created: 0..2
// always, 3..15 by the bits 0..12 of EnableClass. Init (10D1BC30) patches the create character window of the main:
// the jne at 0x89E721 always jumps to 0x89E872, the call 0x89E45B there is removed, and the call 0x89E5A2 at 0xFD7240
// (class buttons) is replaced by SetClassButtons (10D1BCA0): Lua SetClassDisable for every class, then SetClassInfo.
#ifndef CHARACTERSELECT_H
#define CHARACTERSELECT_H

#include "protocol.h"

#define MAX_CREATE_CLASS			16			// dump 10D1BCC4 / 10D1BD24
#define MAIN_CREATE_CLASS_JUMP		0x0089E721	// jne 0x89E86F (6 bytes) -> jmp 0x89E872
#define MAIN_CREATE_CLASS_CALL		0x0089E872	// call 0x89E45B (5 bytes) -> NOP
#define MAIN_CLASS_BUTTONS_HOOK		0x00FD7240	// call 0x89E5A2 (thiscall, 1 argument) -> SetClassButtons
#define MAIN_LUA_CALL				0x007F5F36	// (script, function, format, ...) (cdecl)
#define MAIN_CREATE_STATE_OBJECT	0x00E080E9	// returns the object of MAIN_CREATE_STATE_CHECK (cdecl)
#define MAIN_CREATE_STATE_CHECK		0x00E08C14	// BOOL __thiscall: byte +0x126 == 3 (meaning not identified)

typedef void (__cdecl* tMainLuaCall)(void* lpScript, const char* lpszFunction, const char* lpszFormat, ...);
typedef void* (__cdecl* tMainCreateStateObject)();
typedef BOOL (__thiscall* tMainCreateStateCheck)(void* lpObject);

#pragma pack(1)
struct PMSG_CHARLIST_ENABLE_CREATION	// C1 FA:DE GS -> client (GS DSProtocol JGPGetCharList)
{
	PBMSG_HEAD2 h;
	WORD EnableClass;	// +4 bit n = class n + 3
};
#pragma pack()

static_assert(sizeof(PMSG_CHARLIST_ENABLE_CREATION) == 6, "PMSG_CHARLIST_ENABLE_CREATION must be 6 bytes");

class CCharacterSelect
{
public:
	CCharacterSelect();				// dump 10D1BC20
	virtual ~CCharacterSelect();	// dump 10D1BBF0

	void Init();					// dump 10D1BC30
	static void SetDeleteMaxLevel(int iValue);		// dump 10D1BC70: C1 FA:A1 iCharacterDeleteMaxLevel
	bool GetClassEnable(BYTE btClass);				// dump 10D1BD20
	void SetClassEnable(BYTE btClass, bool bEnable);	// dump 10D1BD50
	void GCEnableCreationRecv(PMSG_CHARLIST_ENABLE_CREATION* lpMsg);	// dump 10D7C0E0

private:
	static void __fastcall SetClassButtons(void* lpScript, void* lpEdx, int iArgument);	// dump 10D1BD40 -> 10D1BCA0

	bool m_bClassEnable[MAX_CREATE_CLASS];	// +0x04
};

extern CCharacterSelect gCharacterSelect;	// dump 10EFB658
#endif
