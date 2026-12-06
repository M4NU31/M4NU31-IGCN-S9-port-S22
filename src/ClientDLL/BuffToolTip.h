//////////////////////////////////////////////////////////////////////
// BuffToolTip.h
// S22 lines of the buff tooltips of the main, dump IGC.dll 22.1.1.0 T4: object 10EFB708 (no RTTI, no vtable; named
// after its CLanguage section BuffToolTip, 9). Constructor 10D24B60 (static init 10D14900).
//
// The values come with C1 FA:B3 (set bonus, 10D24D20), FA:B5 (level bonus, 10D24CA0), FA:B6 (play bonus, 10D24D80),
// FA:B8 (guild buff bonus, 10D24DF0) and C2 FA:B7 (10D24E70: title, two named values and up to 16 texts). The first
// of them installs jmp 0x8E5732 -> 10D24F10: the tooltip of buff 0x61 / 0x5D / 0x73 / 0x6B / 0x6C gets the lines of
// BuildLines (10D24F90, CLanguage 9/0..9/27); the other buffs keep the lines of the main (0x6A7160 / 0x686F99) with
// the first one as title. The main goes on at 0x8E57E2 with the line count.
#ifndef BUFFTOOLTIP_H
#define BUFFTOOLTIP_H

#include "protocol.h"

#define BUFF_SET_BONUS				0x61	// dump 10D24FE7
#define BUFF_LEVEL_BONUS			0x5D	// dump 10D251DB
#define BUFF_PLAY_BONUS				0x73	// dump 10D25372
#define BUFF_GUILD_BONUS			0x6B	// dump 10D254FB
#define BUFF_CUSTOM_TEXT			0x6C	// dump 10D25713
#define MAX_BUFF_TOOLTIP_TEXT		16		// dump 10D257F9: 0x650 / 0x65
#define BUFF_TOOLTIP_TEXT_SIZE		100		// dump 10D24EA6
#define BUFF_TOOLTIP_TITLE_COLOR	0xFFD8BC65
#define BUFF_TOOLTIP_LINE_COLOR		0xFFFFFFFF

#define MAIN_BUFF_TOOLTIP_HOOK		0x008E5732
#define MAIN_BUFF_TOOLTIP_NEXT		0x008E57E2	// dump 10EC6040
#define MAIN_TOOLTIP_LINE_SET		0x006ACD61	// cdecl (line, text, color, bold, 1)
#define MAIN_TOOLTIP_LINE_ADD		0x0067FBF8	// cdecl (tooltip + 0x10, line)
#define MAIN_BUFF_LINE_COUNT		0x006A7160	// thiscall (buff line list)
#define MAIN_BUFF_LINE_GET			0x00686F99	// thiscall (buff line list, index)
#define MAIN_BUFF_LINE_TEXT			0x006228E0	// thiscall (line) -> text

#pragma pack(1)
struct PMSG_BUFF_SET_BONUS_RECV		// C1 FA:B3 GS -> client
{
	PBMSG_HEAD2 h;
	int iValue[6];			// 0x04 bonus, defense %, damage %, wizardry %, critical damage, max life
};

struct PMSG_BUFF_LEVEL_BONUS_RECV	// C1 FA:B5 GS -> client
{
	PBMSG_HEAD2 h;
	int iValue[8];			// 0x04 bonus, defense %, damage %, wizardry %, excellent damage, -, -, max life (lines of BuildLines)
};

struct PMSG_BUFF_PLAY_BONUS_RECV	// C1 FA:B6 GS -> client
{
	PBMSG_HEAD2 h;
	int iValue[6];			// 0x04 range min, range max, PVP damage %, PVE damage %, defense %, HP %
};

struct PMSG_BUFF_GUILD_BONUS_RECV	// C1 FA:B8 GS -> client
{
	PBMSG_HEAD2 h;
	int iBonus;				// 0x04
	int iValue[7];			// 0x08 defense, damage, wizardry, excellent damage, critical damage, experience %, life
};

struct PMSG_BUFF_CUSTOM_TEXT_RECV	// C2 FA:B7 GS -> client
{
	PWMSG_HEAD2 h;
	BYTE btPad05[3];
	int iValue1;			// 0x008
	int iValue2;			// 0x00C
	BYTE btText[MAX_BUFF_TOOLTIP_TEXT][1 + BUFF_TOOLTIP_TEXT_SIZE];	// 0x010 {shown, text}
	char szTitle[BUFF_TOOLTIP_TEXT_SIZE];	// 0x660
	char szName1[BUFF_TOOLTIP_TEXT_SIZE];	// 0x6C4 name of iValue1
	char szName2[BUFF_TOOLTIP_TEXT_SIZE];	// 0x728 name of iValue2
};
#pragma pack()

static_assert(sizeof(PMSG_BUFF_SET_BONUS_RECV) == 28, "PMSG_BUFF_SET_BONUS_RECV must be 28 bytes");
static_assert(sizeof(PMSG_BUFF_LEVEL_BONUS_RECV) == 36, "PMSG_BUFF_LEVEL_BONUS_RECV must be 36 bytes");
static_assert(sizeof(PMSG_BUFF_PLAY_BONUS_RECV) == 28, "PMSG_BUFF_PLAY_BONUS_RECV must be 28 bytes");
static_assert(sizeof(PMSG_BUFF_GUILD_BONUS_RECV) == 36, "PMSG_BUFF_GUILD_BONUS_RECV must be 36 bytes");
static_assert(sizeof(PMSG_BUFF_CUSTOM_TEXT_RECV) == 0x78C, "PMSG_BUFF_CUSTOM_TEXT_RECV must be 0x78C bytes");

class CBuffToolTip
{
public:
	CBuffToolTip();			// dump 10D24B60

	void GCSetBonusRecv(PMSG_BUFF_SET_BONUS_RECV* lpMsg);		// dump 10D24D20
	void GCLevelBonusRecv(PMSG_BUFF_LEVEL_BONUS_RECV* lpMsg);	// dump 10D24CA0
	void GCPlayBonusRecv(PMSG_BUFF_PLAY_BONUS_RECV* lpMsg);		// dump 10D24D80
	void GCGuildBonusRecv(PMSG_BUFF_GUILD_BONUS_RECV* lpMsg);	// dump 10D24DF0
	void GCCustomTextRecv(PMSG_BUFF_CUSTOM_TEXT_RECV* lpMsg, int iSize);	// dump 10D24E70

	static int __cdecl BuildLines(int iBuff, BYTE* lpLine, BYTE* lpBuffLines, BYTE* lpTooltip);	// dump 10D24F90

private:
	void InstallHook();		// part of every handler: jmp 0x8E5732 the first time

	int m_iSetBonus[6];									// +0x0000 FA:B3
	int m_iLevelBonus[8];								// +0x07DC FA:B5 (stored in the order of 10D24CA0)
	int m_iPlayBonus[6];								// +0x0FD8 FA:B6
	BYTE m_btText[MAX_BUFF_TOOLTIP_TEXT][1 + BUFF_TOOLTIP_TEXT_SIZE];	// +0x17CC FA:B7
	char m_szTitle[BUFF_TOOLTIP_TEXT_SIZE];				// +0x1E1C
	char m_szName2[BUFF_TOOLTIP_TEXT_SIZE];				// +0x1E80
	char m_szName1[BUFF_TOOLTIP_TEXT_SIZE];				// +0x1EE4
	int m_iValue2;										// +0x1F48
	int m_iValue1;										// +0x1F4C
	int m_iGuildBonus[8];								// +0x272C FA:B8 (7 values, then the bonus)
	bool m_bHook;										// +0x27B0
};

extern CBuffToolTip gBuffToolTip;	// dump 10EFB708
#endif
