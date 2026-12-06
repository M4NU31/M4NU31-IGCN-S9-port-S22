// DSprotocol.h: interface for the DSprotocol class.
// S22: CDataServerProtocol of the dump (object m_DSProtocol 1400BC9A0, RTTI .?AVCDataServerProtocol@@).
// Owner DS-A1: heads 00..12 4C 52 56 57 60 6F 80..89 AE AF B0..B2 BE BF CE CF D0..DC and the dispatcher.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_DSPROTOCOL_H__2BBE1FF8_64DE_46AC_8344_13E7059DCBE3__INCLUDED_)
#define AFX_DSPROTOCOL_H__2BBE1FF8_64DE_46AC_8344_13E7059DCBE3__INCLUDED_

#include "Query.h"

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

/*
 *	MAP OF DB ITEMS
 *
 *  1  2  3  4  5  6  7  8  9  10 11 12 13 14 15 16
 *	00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00
 *
 *  1 - Type (0..4) bits
 *  2 - Level(3..6)-Luck(2)-Option(0..1)-Skill(7)
 *  3 - Dur
 *  4,5,6,7 - Serial
 *  8 - NewOption(0..5)-Option16(6)-(Type(7)
 *	9 - SetOption
 * 10 - ItemType(4..7) and ItemEffectEx(0..3)
 * 11 - JOH
 *  
 */
/*
 *	CHAR SET
 *	
 *	It Contains the Character Settings
 *	CS_CLASS(0)	Contains the Class and the ChangeUP
 *				You can use CS_GET_CLASS and CS_GET_CHANGEUP
 *	MAP of CHAR SET
 *
 *	    0         1	        2	      3	        4	      5	  	    6	      7
 *	0000 0000 0000 0000 0000 0000 0000 0000 0000 0000 0000 0000 0000 0000 0000 0000
 *	AAAB   CC EEEE EEEE GGGG GGGG JJJJ MMMM PPPP SSSS VVVV WWWW XXXX XXXX YYYY YYYY
 *
 *	    8         9		    10	      11	    12	      13	    14	      15
 *	0000 0000 0000 0000 0000 0000 0000 0000 0000 0000 0000 0000 0000 0000 0000 0000
 *	ZZZZ ZZZZ ILOR Uhhh aaaa aaad bbbb bbbc DDDD  i e FFFF HHHH KKKK NNNN QQQQ TTTT
 *
 *	    16	      17
 *	0000 0000 0000 0000
 *	       gf         
 *
 *	AAA Contain Class Character Definition (DK:1 DW:0 ELF:2 MG:3 DL:4)
 *	B Contains the Change UP (0:Normal 1:Evolved)
 *	CC Contains a value Acording m_ActionNumber fron gObj
 *
 *	DDDD Contains the 8..11 bits of Rigth Hand Item Index
 *	EEEE EEEE Contains the 0..7 bits Rigth Hand Item Index
 *
 *	FFFF Contains the 8..11 bits of Left Hand Item Index
 *	GGGG GGGG Contains the 0..7 bits of Left Hand Item Index
 *
 *	HHHH Contains the 5..8 Bits from Helmet Item Index
 *	I Contains the 4 bit from Helmet Item Index
 *	JJJJ Contains the 0..3 bits from Helmet Item Index
 *
 *	KKKK Contains the 5..8 Bits from Armor Item Index
 *	L Contains the 4 bit from Armor Item Index
 *	MMMM Contains the 0..3 bits from Armor Item Index
 *
 *	NNNN Contains the 5..8 Bits from Pants Item Index
 *	O Contains the 4 bit from Pants Item Index
 *	PPPP Contains the 0..3 bits from Pants Item Index
 *
 *	QQQQ Contains the 5..8 Bits from Gloves Item Index
 *	R Contains the 4 bit from Gloves Item Index
 *	SSSS Contains the 0..3 bits from Gloves Item Index
 *
 *	TTTT Contains the 5..8 Bits from Boots Item Index
 *	U Contains the 4 bit from Boots Item Index
 *	VVVV Contains the 0..3 bits from Boots Item Index
 *
 *	WW-WW Contains Wings and Helper(0..1, 0..1 bits) for Wings2 is set 0x0C
 *
 *	XXXX XXXX Contains Levels (Shine Levels) from Wings and Boots
 *	YYYY YYYY Contains Levels (Shine Levels) from Gloves and Pants and Armor
 *	ZZZZ ZZZZ Contains Levels (Shine Levels) from Helmet , Right and Left HAnd
 *
 *	aaaa aaa Contains the If the item is Excellent
 *
 *	bbbb bbb Contains the If the item is SetItem
 *	c	1 if the Char have the Full Set Item
 *
 *	d Unkown
 *
 *	e Have Dark Horse?
 *
 *	f	Fenrir Inc Attack Damage
 *	g	Fenrir Dec Attack Damage
 *	hhh Wing2 Types (m_Type - 2) Cape Of Lord 101(5)
 *	i Is Fenrir?
 */


#define CHAR_SET_SIZE		18

	#define CS_CLASS		0

	#define CS_WEAPON1_TYPE	1
	#define CS_WEAPON2_TYPE	2

	#define CS_WEAPON1_DATA	12
	#define CS_WEAPON2_DATA	13

	#define CS_HELMET1		13
	#define CS_HELMET2		9
	#define CS_HELMET3		3

	#define CS_ARMOR1		14
	#define CS_ARMOR2		9
	#define CS_ARMOR3		3

	#define CS_PANTS1		14
	#define CS_PANTS2		9
	#define CS_PANTS3		4

	#define CS_GLOVES1		15
	#define CS_GLOVES2		9
	#define CS_GLOVES3		4

	#define CS_BOOTS1		15
	#define CS_BOOTS2		9
	#define CS_BOOTS3		5


#define CHECK_CLASS(value, type) ( ((value)!=(type))?FALSE:TRUE )

#define CS_GET_CLASS(x) ( (((x)>>4)<<5)&(0xE0) )
#define CS_GET_CHANGEUP(x) ( ((x)&0x07) )
#define CS_SET_CLASS(x) ( ((x)<<5)& 0xE0 )
#define CS_SET_CHANGEUP(x) ( ((x) << 4) & 0x10 )

#define CS_SET_HELMET1(x) ( ((x) & 0x1E0) >> 5 )
#define CS_SET_HELMET2(x) ( ((x) & 0x10 ) << 3 )
#define CS_SET_HELMET3(x) ( ((x) & 0x0F ) << 4 )

#define CS_SET_ARMOR1(x) ( ((x) & 0x1E0) >> 1 )
#define CS_SET_ARMOR2(x) ( ((x) & 0x10 ) << 2 )
#define CS_SET_ARMOR3(x) ( ((x) & 0x0F )      )

#define CS_SET_PANTS1(x) ( ((x) & 0x1E0) >> 5 )
#define CS_SET_PANTS2(x) ( ((x) & 0x10 ) << 1 )
#define CS_SET_PANTS3(x) ( ((x) & 0x0F ) << 4 )

#define CS_SET_GLOVES1(x) ( ((x) & 0x1E0) >> 1 )
#define CS_SET_GLOVES2(x) ( ((x) & 0x10 )      )
#define CS_SET_GLOVES3(x) ( ((x) & 0x0F )      )

#define CS_SET_BOOTS1(x) ( ((x) & 0x1E0) >> 5 )
#define CS_SET_BOOTS2(x) ( ((x) & 0x10 ) >> 1 )
#define CS_SET_BOOTS3(x) ( ((x) & 0x0F ) << 4 )

#define CS_SET_WING1(x)  ( ((x) & 0x03 ) << 2 )
#define CS_SET_HELPER(x) ( ((x) & 0x03 )      )

#define CS_SET_SMALLLEVEL_RH(x)		( (x)       )
#define CS_SET_SMALLLEVEL_LH(x)		( (x) << 3  ) 
#define CS_SET_SMALLLEVEL_HELMET(x)	( (x) << 6  )
#define CS_SET_SMALLLEVEL_ARMOR(x)	( (x) << 9  )
#define CS_SET_SMALLLEVEL_PANTS(x)	( (x) << 12 )
#define CS_SET_SMALLLEVEL_GLOVES(x)	( (x) << 15 )
#define CS_SET_SMALLLEVEL_BOOTS(x)	( (x) << 18 )

#define CS_SET_SMALLLEVEL1(x)		( ((x) >> 16) & 0xFF )
#define CS_SET_SMALLLEVEL2(x)		( ((x) >> 8 ) & 0xFF )
#define CS_SET_SMALLLEVEL3(x)		((x) & 0xFF )

#define DBI_GET_TYPE(x) ( ((x)&((MAX_TYPE_ITEMS-1)<<8))>>4 )
#define DBI_GET_INDEX(x) ( (x) & 0xFF )
#define DBI_GET_LEVEL(x)  ( ((x)>>3)& MAX_ITEM_LEVEL )
#define DBI_GET_SKILL(x)  ( ((x) >> 7) & 0x01)
#define DBI_GET_LUCK(x)  ( ((x) >> 2) & 0x01)
#define DBI_GET_OPTION(x)  ( ( (x) ) & 0x03 )
#define DBI_GET_OPTION16(x) ( (x) & 0x40  )
#define DBI_GET_DINO_OPTION(x)  ( DBI_GET_OPTION16((x)) >> 4 )
#define DBI_GET_NOPTION(x)  ( (x) & 0x3F  )
#define DBI_GET_380OPTION(x) ( ((x) & 0x08) << 4  )
#define ITEM_GET_TYPE(x)  ( (x)/MAX_SUBTYPE_ITEMS  )
#define ITEM_GET_INDEX(x) ( (x)%MAX_SUBTYPE_ITEMS  )

#define CHAR_SET_SIZE 18
#define MAX_ITEM_INFO 12
#define INVENTORY_BINARY_SIZE 7584
#define MAX_DBITEM_INFO 32
#define CHAOS_BOX_SIZE 32

//////////////////////////////////////////////////////////////////////
// S22 packets of the heads owned by DSprotocol.cpp (dispatcher 1400118E0).
// Natural alignment unless a #pragma pack is given; the offsets in the comments are the ones the
// handlers of the dump use.
//////////////////////////////////////////////////////////////////////

#define DS_MAX_CHARACTER_SLOT		10		// GameID1..GameID10
#define DS_MAX_CLASSDEF				16		// DefaultClassType rows sent by head 0x02
#define DS_INVENTORY_SIZE			7648	// 239 items x 32 bytes
#define DS_MAGICLIST_SIZE			2250	// 450 skills x 5 bytes
#define DS_QUEST_SIZE				100
#define DS_WAREHOUSE_SIZE			7680	// 240 items x 32 bytes
#define DS_MUHELPER_DATA_SIZE		512
#define DS_RESTORE_INVENTORY_SIZE	230		// 6F IGC_*RestoreInventory
#define DS_SKILLKEY_SIZE			20

// ---------------------------------------------------------------------------------------------
// 0x00 GameServer login (dump 140013B90)
// ---------------------------------------------------------------------------------------------
struct SDHP_DS_SERVERINFO	// C1:00 GS -> DS, 80 bytes (GS port prodef.h SDHP_SERVERINFO)
{
	PBMSG_HEAD h;				// 0x00
	BYTE Type;					// 0x03
	WORD Port;					// 0x04
	char ServerName[50];		// 0x06
	WORD ServerCode;			// 0x38
	BYTE ServerVIP;				// 0x3A
	WORD MaxHWIDUseCount;		// 0x3C
	BYTE unk3E[10];				// 0x3E
	int ServerType;				// 0x48 0 Normal, 1 Siege, 2 Arca, 3 Market, 4 Battle Core, 5 Instance
	int PlayMode;				// 0x4C server m_dwServerInfo: 1 ManualPlay, 2 SpeedServer
	// 0x50: license block of the GameServer (g_AuthData.SetServerAuthInfo)
};
static_assert(sizeof(SDHP_DS_SERVERINFO) == 0x50, "SDHP_DS_SERVERINFO size");

struct SDHP_DS_SERVERINFO_RESULT	// C1:00 DS -> GS, 0x1C bytes (GS port prodef.h SDHP_RESULT)
{
	PBMSG_HEAD h;				// 0x00
	BYTE Result;				// 0x03 1
	DWORD ItemCount;			// 0x04 GameServerInfo.ItemCount
	int CharacterDeleteMaxLevel;	// 0x08 [DataServer] CharacterDeleteMaxLevel
	BYTE unk0C[16];				// 0x0C
};
static_assert(sizeof(SDHP_DS_SERVERINFO_RESULT) == 0x1C, "SDHP_DS_SERVERINFO_RESULT size");

struct SDHP_SIEGE_MASTER_ACCOUNT	// C1:C3:05 DS -> GS, 15 bytes (dump 140025210)
{
	PBMSG_HEAD2 h;				// 0x00
	char AccountID[11];			// 0x04 account of the master of the castle owner guild
};
static_assert(sizeof(SDHP_SIEGE_MASTER_ACCOUNT) == 15, "SDHP_SIEGE_MASTER_ACCOUNT size");

// ---------------------------------------------------------------------------------------------
// 0x01 character list (dump 140013D40)
// ---------------------------------------------------------------------------------------------
struct SDHP_GETCHARLIST	// C1:01 GS -> DS
{
	PBMSG_HEAD h;				// 0x00
	char Id[10];				// 0x03
	short Number;				// 0x0E
	int IsUnityBattleFieldServer;	// 0x10 1: real names from IGC_BattleCore_GetRealName
};
static_assert(sizeof(SDHP_GETCHARLIST) == 0x14, "SDHP_GETCHARLIST size");

#pragma pack (push, 1)
struct SDHP_CHARLISTCOUNT	// C2:01 DS -> GS, 40 bytes + Count * SDHP_CHARLIST
{
	PWMSG_HEAD h;				// 0x00
	short Number;				// 0x04
	BYTE Count;					// 0x06
	BYTE unk7;					// 0x07
	int DbNumber;				// 0x08 not set by the DataServer
	int SecurityCode;			// 0x0C AccountCharacter.SecCode
	int LockCode;				// 0x10 AccountCharacter.ILC
	WORD EnableCharacterCreate;	// 0x14 bit eCONFIG_CREATE_CLASS
	char AccountId[10];			// 0x16
	BYTE unk20;					// 0x20
	BYTE MoveCnt;				// 0x21
	BYTE WhExpansion;			// 0x22
	BYTE CreateLimitPerDay;		// 0x23 g_Config.CharacterCreateLimitPerDay
	BYTE CreateCountUsed;		// 0x24 AccountCharacter.CharacterCreateCountUsed (0 on a new day)
	BYTE unk25[3];				// 0x25
};

struct SDHP_CHARLIST	// 88 bytes
{
	BYTE Index;					// 0x00 GameID slot (0..9)
	char Name[11];				// 0x01
	char UnityBFRealName[12];	// 0x0C
	WORD ServerCodeOfHomeWorld;	// 0x18
	WORD Level;					// 0x1A cLevel + mLevel
	BYTE Class;					// 0x1C
	BYTE CtlCode;				// 0x1D
	BYTE SIC;					// 0x1E
	BYTE dbInventory[48];		// 0x1F 12 items x {byte0, byte1, byte7, byte9}, 0xFF empty
	BYTE btGuildStatus;			// 0x4F
	DWORD Resets;				// 0x50
	BYTE PK_Level;				// 0x54
	BYTE WingCoreType;			// 0x55
	BYTE WingCoreLevel;			// 0x56
	BYTE unk57;					// 0x57
};
#pragma pack (pop)
static_assert(sizeof(SDHP_CHARLISTCOUNT) == 40, "SDHP_CHARLISTCOUNT size");
static_assert(sizeof(SDHP_CHARLIST) == 88, "SDHP_CHARLIST size");

// ---------------------------------------------------------------------------------------------
// 0x02 DefaultClassType (dump 140021540)
// ---------------------------------------------------------------------------------------------
struct CLASSDEF_DATA	// 0x34 bytes
{
	int Class;					// 0x00 Class >> 4
	int Str;					// 0x04
	int Dex;					// 0x08
	int Vit;					// 0x0C
	int Energy;					// 0x10
	float Life;					// 0x14
	float Mana;					// 0x18
	float LevelLife;			// 0x1C
	float LevelMana;			// 0x20
	float VitalityToLife;		// 0x24
	float EnergyToMana;			// 0x28
	int Leadership;				// 0x2C
	int GateNumber;				// 0x30
};
static_assert(sizeof(CLASSDEF_DATA) == 0x34, "CLASSDEF_DATA size");

struct PMSG_ANS_CLASSDEF	// C2:02 DS -> GS, 0x348 bytes
{
	PWMSG_HEAD h;				// 0x00
	int iCount;					// 0x04
	CLASSDEF_DATA m_ClassData[DS_MAX_CLASSDEF];	// 0x08 unused entries 0xFF
};
static_assert(sizeof(PMSG_ANS_CLASSDEF) == 0x348, "PMSG_ANS_CLASSDEF size");

// ---------------------------------------------------------------------------------------------
// 0x03 / 0x08 / 0x09 / 0x10(answer) / 0x12 warehouse (CWarehouseUserData 14000EF60..14000F720)
// ---------------------------------------------------------------------------------------------
struct PMSG_REQ_SWITCHWARE	// C1:03 GS -> DS
{
	PBMSG_HEAD h;				// 0x00
	int iIndex;					// 0x04
	char szAccountID[MAX_ACCOUNT_LEN+1];	// 0x08
	int WarehouseID;			// 0x14
};

struct PMSG_ANS_SWITCHWARE	// C1:03 DS -> GS, 0x1C bytes
{
	PBMSG_HEAD h;				// 0x00
	int iIndex;					// 0x04
	char szAccountID[MAX_ACCOUNT_LEN+1];	// 0x08
	int WarehouseID;			// 0x14
	int Result;					// 0x18 0 ok, 1 no user, 2 too fast, 3 locked, 4 same id, 5 opened
};
static_assert(sizeof(PMSG_ANS_SWITCHWARE) == 0x1C, "PMSG_ANS_SWITCHWARE size");

struct SDHP_GETWAREHOUSEDB	// C1:08 GS -> DS
{
	PBMSG_HEAD h;				// 0x00
	char AccountID[11];			// 0x03
	short aIndex;				// 0x0E
};

struct SDHP_GETWAREHOUSEDB_SAVE	// C2:08 DS -> GS / C2:09 GS -> DS, 0x1E1C bytes
{
	PWMSG_HEAD h;				// 0x00
	char AccountID[11];			// 0x04
	short aIndex;				// 0x10
	int Money;					// 0x14
	BYTE dbItems[DS_WAREHOUSE_SIZE];	// 0x18
	short pw;					// 0x1E18
	BYTE WarehouseID;			// 0x1E1A
	BYTE CloseWindow;			// 0x1E1B
};
static_assert(sizeof(SDHP_GETWAREHOUSEDB_SAVE) == 0x1E1C, "SDHP_GETWAREHOUSEDB_SAVE size");

struct SDHP_GETWAREHOUSEDB_RESULT	// C1:10 DS -> GS (new warehouse), 0x12 bytes
{
	PBMSG_HEAD h;				// 0x00
	char AccountID[11];			// 0x03
	short aIndex;				// 0x0E
	BYTE WarehouseID;			// 0x10
};
static_assert(sizeof(SDHP_GETWAREHOUSEDB_RESULT) == 0x12, "SDHP_GETWAREHOUSEDB_RESULT size");

struct PMSG_ANS_WARESAVE	// C1:09 DS -> GS, 0x0C bytes
{
	PBMSG_HEAD h;				// 0x00
	int iIndex;					// 0x04
	BYTE Result;				// 0x08
	BYTE CloseWindow;			// 0x09
};
static_assert(sizeof(PMSG_ANS_WARESAVE) == 0x0C, "PMSG_ANS_WARESAVE size");

struct SDHP_WAREHOUSEMONEY_SAVE	// C1:12 GS -> DS
{
	PBMSG_HEAD h;				// 0x00
	char AccountID[11];			// 0x03
	short aIndex;				// 0x0E
	int Money;					// 0x10
};

struct USERWAREHOUSE_DATA	// 0x20 bytes (vector element of the dump object 140261220)
{
	char szAccountID[MAX_ACCOUNT_LEN+1];	// 0x00
	int WarehouseID;			// 0x0C
	ULONGLONG LastChangeTick;	// 0x10 GetTickCount64
	int ChangeIDEnableState;	// 0x18
	bool WarehouseOpenState;	// 0x1C
};
static_assert(sizeof(USERWAREHOUSE_DATA) == 0x20, "USERWAREHOUSE_DATA size");

// ---------------------------------------------------------------------------------------------
// 0x04 create character (dump 140015320)
// ---------------------------------------------------------------------------------------------
struct SDHP_CREATECHAR	// C1:04 GS -> DS, 44 bytes
{
	PBMSG_HEAD h;				// 0x00
	BYTE unk03[9];				// 0x03
	short Number;				// 0x0C
	char AccountId[10];			// 0x0E
	BYTE unk18;					// 0x18
	char Name[10];				// 0x19
	BYTE unk23;					// 0x23
	BYTE ClassSkin;				// 0x24
	BYTE unk25;					// 0x25
	WORD Level;					// 0x26 starting level (0: default)
	BYTE StarterInventory;		// 0x28 Character.SIC
	BYTE unk29[3];				// 0x29
};
static_assert(sizeof(SDHP_CREATECHAR) == 44, "SDHP_CREATECHAR size");

struct SDHP_CREATECHARRESULT	// C1:04 DS -> GS, 0x38 bytes
{
	PBMSG_HEAD h;				// 0x00
	BYTE Result;				// 0x03 0 fail, 1 ok, 2 no slot
	short Number;				// 0x04
	char AccountId[11];			// 0x06
	char Name[11];				// 0x11
	BYTE Pos;					// 0x1C GameID slot
	BYTE ClassSkin;				// 0x1D
	BYTE Equipment[24];			// 0x1E
	WORD Level;					// 0x36 vCharacterPreview.cLevel
};
static_assert(sizeof(SDHP_CREATECHARRESULT) == 0x38, "SDHP_CREATECHARRESULT size");

// ---------------------------------------------------------------------------------------------
// 0x05 delete character (dump 140015810)
// ---------------------------------------------------------------------------------------------
struct SDHP_CHARDELETE	// C1:05 GS -> DS
{
	PBMSG_HEAD h;				// 0x00
	short Number;				// 0x04
	char AccountID[11];			// 0x06
	char Name[11];				// 0x11
};

struct SDHP_CHARDELETERESULT	// C1:05 DS -> GS, 0x12 bytes
{
	PBMSG_HEAD h;				// 0x00
	BYTE Result;				// 0x03
	short Number;				// 0x04
	char AccountID[11];			// 0x06
};
static_assert(sizeof(SDHP_CHARDELETERESULT) == 0x12, "SDHP_CHARDELETERESULT size");

// ---------------------------------------------------------------------------------------------
// 0x06 character info (dump 140016030) and 0x60 option data
// ---------------------------------------------------------------------------------------------
struct SDHP_DBCHARINFOREQUEST	// C1:06 GS -> DS
{
	PBMSG_HEAD h;				// 0x00
	char AccountID[11];			// 0x03
	char Name[11];				// 0x0E
	BYTE unk19;					// 0x19
	short Number;				// 0x1A
};

#pragma pack (push, 1)
struct SDHP_DBCHAR_INFORESULT	// C2:06 DS -> GS, 10264 bytes
{
	PWMSG_HEAD h;				// 0x0000
	BYTE result;				// 0x0004
	BYTE unk5;					// 0x0005
	short Number;				// 0x0006
	char AccountID[11];			// 0x0008
	char Name[11];				// 0x0013
	BYTE Class;					// 0x001E
	BYTE unk1F;					// 0x001F
	short Level;				// 0x0020
	short mLevel;				// 0x0022
	int LevelUpPoint;			// 0x0024
	int mlPoint;				// 0x0028
	BYTE unk2C[4];				// 0x002C
	UINT64 Exp;					// 0x0030
	UINT64 NextExp;				// 0x0038 not set by the DataServer
	UINT64 mlExp;				// 0x0040
	UINT64 mlNextExp;			// 0x0048
	int Money;					// 0x0050
	WORD Str;					// 0x0054
	WORD Dex;					// 0x0056
	WORD Vit;					// 0x0058
	WORD Energy;				// 0x005A
	DWORD Life;					// 0x005C
	DWORD MaxLife;				// 0x0060
	DWORD Mana;					// 0x0064
	DWORD MaxMana;				// 0x0068
	BYTE dbInventory[DS_INVENTORY_SIZE];	// 0x006C
	BYTE dbMagicList[DS_MAGICLIST_SIZE];	// 0x1E4C
	WORD MapNumber;				// 0x2716
	BYTE MapX;					// 0x2718
	BYTE MapY;					// 0x2719
	BYTE Dir;					// 0x271A
	BYTE unk271B;				// 0x271B
	int PkCount;				// 0x271C
	int PkLevel;				// 0x2720
	int PkTime;					// 0x2724
	BYTE CtlCode;				// 0x2728
	BYTE unk2729[3];			// 0x2729
	DWORD GmCode;				// 0x272C T_GMSystem.AuthorityMask
	WORD GmExpDays;				// 0x2730
	BYTE AccountCtlCode;		// 0x2732
	BYTE dbQuest[DS_QUEST_SIZE];	// 0x2733
	BYTE unk2797;				// 0x2797
	WORD Leadership;			// 0x2798
	WORD ChatLitmitTime;		// 0x279A
	int resets;					// 0x279C
	char MarryName[11];			// 0x27A0
	char Married;				// 0x27AB
	char InventoryExpansion;	// 0x27AC
	char WarehouseExpansion;	// 0x27AD
	BYTE unk27AE[2];			// 0x27AE
	int WinDuels;				// 0x27B0
	int LoseDuels;				// 0x27B4
	int Ruud;					// 0x27B8
	BYTE OpenHuntingLog;		// 0x27BC
	BYTE unk27BD[3];			// 0x27BD
	INT64 ChatBlockTime;		// 0x27C0
	DWORD PenaltyMask;			// 0x27C8
	int StatGP;					// 0x27CC
	int StatCoin;				// 0x27D0
	int i4thSkillPoint;			// 0x27D4
	WORD AddStrength;			// 0x27D8
	WORD AddDexterity;			// 0x27DA
	WORD AddVitality;			// 0x27DC
	WORD AddEnergy;				// 0x27DE
	WORD AddLeadership;			// 0x27E0
	BYTE unk27E2[2];			// 0x27E2
	int FruitAddPoint;			// 0x27E4
	int FruitDecPoint;			// 0x27E8
	int GrandResets;			// 0x27EC
	int DbNumber;				// 0x27F0 Character.id
	int MonStat;				// 0x27F4
	int PCR;					// 0x27F8
	int LVLB;					// 0x27FC
	int Age;					// 0x2800
	int CJL;					// 0x2804
	BYTE StarterInventory;		// 0x2808 Character.SIC != 0
	BYTE WingCoreType;			// 0x2809
	BYTE WingCoreLevel;			// 0x280A
	BYTE GiantMountType;		// 0x280B
	BYTE GiantMountWear;		// 0x280C
	BYTE unk280D[3];			// 0x280D
	INT64 LastFreePotionUseTime;	// 0x2810
};
#pragma pack (pop)
static_assert(sizeof(SDHP_DBCHAR_INFORESULT) == 10264, "SDHP_DBCHAR_INFORESULT size");

struct SDHP_SKILLKEYDATA_SEND	// C1:60 DS -> GS, 64 bytes (native60 plus seven client preferences using tail padding)
{
	PBMSG_HEAD h;				// 0x00
	int aIndex;					// 0x04
	char Name[11];				// 0x08
	BYTE SkillKeyBuffer[DS_SKILLKEY_SIZE];	// 0x13
	BYTE GameOption;			// 0x27
	BYTE QkeyDefine;			// 0x28
	BYTE WkeyDefine;			// 0x29
	BYTE EkeyDefine;			// 0x2A
	BYTE ChatWindow;			// 0x2B
	BYTE RkeyDefine;			// 0x2C
	int QWERLevelDefine;		// 0x30
	BYTE EnableTransformMode;	// 0x34
	WORD PlayGuideLv;			// 0x36
	BYTE PlayGuideCK;			// 0x38
	BYTE SwitchModeTime;		// 0x39: client preference, minutes; default10.
	BYTE ScreenRefreshTime;	// 0x3A: client preference, integer AS; default3.
	BYTE MenuOrder[5];		// 0x3B: five menu IDs0..21, original order0,10,11,8,1.
};

struct SDHP_SKILLKEYDATA	// C1:60 GS -> DS,56 bytes; original52, signed SQL at1400180B0/14001812E.
{
	PBMSG_HEAD h;				// 0x00
	char Name[11];				// 0x03
	BYTE SkillKeyBuffer[DS_SKILLKEY_SIZE];	// 0x0E
	BYTE GameOption;			// 0x22
	BYTE QkeyDefine;			// 0x23
	BYTE WkeyDefine;			// 0x24
	BYTE EkeyDefine;			// 0x25
	BYTE ChatWindow;			// 0x26
	BYTE RkeyDefine;			// 0x27
	int QWERLevelDefine;		// 0x28
	BYTE EnableTransformMode;	// 0x2C
	BYTE Padding;				// 0x2D: alignment before WORD2E; not read by the original DS.
	short PlayGuideLv;			// 0x2E
	BYTE PlayGuideCK;			// 0x30
	BYTE SwitchModeTime;		// 0x31: client preference, minutes.
	BYTE ScreenRefreshTime;	// 0x32: client preference, integer AS.
	BYTE MenuOrder[5];		// 0x33..0x37: five menu IDs0..21; opaque transport here.
};

// ---------------------------------------------------------------------------------------------
// 0x07 save character (dump 140017270) / 0x11 save inventory (dump 1400177C0)
// ---------------------------------------------------------------------------------------------
#pragma pack (push, 1)
struct SDHP_DBCHAR_INFOSAVE	// C2:07 GS -> DS, 10240 bytes
{
	PWMSG_HEAD h;				// 0x0000
	char AccountID[11];			// 0x0004
	char Name[11];				// 0x000F
	short Level;				// 0x001A
	short mLevel;				// 0x001C
	BYTE Class;					// 0x001E
	BYTE unk1F;					// 0x001F
	int LevelUpPoint;			// 0x0020
	int mlPoint;				// 0x0024
	UINT64 Exp;					// 0x0028
	UINT64 mlExp;				// 0x0030
	UINT64 NextExp;				// 0x0038 not saved
	UINT64 mlNextExp;			// 0x0040
	int Money;					// 0x0048
	WORD Str;					// 0x004C
	WORD Dex;					// 0x004E
	WORD Vit;					// 0x0050
	WORD Energy;				// 0x0052
	DWORD Life;					// 0x0054
	DWORD MaxLife;				// 0x0058
	DWORD Mana;					// 0x005C
	DWORD MaxMana;				// 0x0060
	BYTE dbInventory[DS_INVENTORY_SIZE];	// 0x0064
	BYTE dbMagicList[DS_MAGICLIST_SIZE];	// 0x1E44
	WORD MapNumber;				// 0x270E
	BYTE MapX;					// 0x2710
	BYTE MapY;					// 0x2711
	BYTE Dir;					// 0x2712
	BYTE unk2713;				// 0x2713
	int PkCount;				// 0x2714
	int PkLevel;				// 0x2718
	int PkTime;					// 0x271C
	BYTE dbQuest[DS_QUEST_SIZE];	// 0x2720
	BYTE CharInfoSave;			// 0x2784 1: INSERT INTO T_CurCharName
	BYTE unk2785;				// 0x2785
	WORD Leadership;			// 0x2786
	WORD ChatLitmitTime;		// 0x2788
	BYTE unk278A[2];			// 0x278A
	int resets;					// 0x278C
	char MarryName[11];			// 0x2790
	char Married;				// 0x279B
	int WinDuels;				// 0x279C
	int LoseDuels;				// 0x27A0
	BYTE unk27A4[4];			// 0x27A4
	INT64 ChatBlockTime;		// 0x27A8
	DWORD PenaltyMask;			// 0x27B0
	int Ruud;					// 0x27B4
	BYTE OpenHuntingLog;		// 0x27B8
	BYTE unk27B9[3];			// 0x27B9
	int StatGP;					// 0x27BC
	int StatCoin;				// 0x27C0
	int i4thSkillPoint;			// 0x27C4
	WORD AddStrength;			// 0x27C8
	WORD AddDexterity;			// 0x27CA
	WORD AddVitality;			// 0x27CC
	WORD AddEnergy;				// 0x27CE
	WORD AddLeadership;			// 0x27D0
	BYTE unk27D2[2];			// 0x27D2
	int FruitAddPoint;			// 0x27D4
	int FruitDecPoint;			// 0x27D8
	int GrandResets;			// 0x27DC
	int MonStat;				// 0x27E0
	int Age;					// 0x27E4
	int CJL;					// 0x27E8
	BYTE StarterInventory;		// 0x27EC
	BYTE WingCoreType;			// 0x27ED
	BYTE WingCoreLevel;			// 0x27EE
	BYTE GiantMountType;		// 0x27EF
	BYTE GiantMountWear;		// 0x27F0
	BYTE unk27F1[7];			// 0x27F1
	INT64 LastFreePotionUseTime;	// 0x27F8
};

struct SDHP_DBCHAR_ITEMSAVE	// C2:11 GS -> DS
{
	PWMSG_HEAD h;				// 0x00
	char Name[11];				// 0x04
	BYTE dbInventory[DS_INVENTORY_SIZE];	// 0x0F
};
#pragma pack (pop)
static_assert(sizeof(SDHP_DBCHAR_INFOSAVE) == 10240, "SDHP_DBCHAR_INFOSAVE size");

// ---------------------------------------------------------------------------------------------
// 0x10 character slot order (dump 140015DD0)
// ---------------------------------------------------------------------------------------------
struct SDHP_CHARACTER_SLOT_ORDER	// C1:10 GS -> DS
{
	PBMSG_HEAD h;				// 0x00
	char AccountID[11];			// 0x03
	BYTE btSlot[DS_MAX_CHARACTER_SLOT];	// 0x0E source GameID slot of each slot, 0xFF end
};

// ---------------------------------------------------------------------------------------------
// 0x4C mine system (dump 1400212D0 / 140021390)
// ---------------------------------------------------------------------------------------------
struct SDHP_REQ_MINESYSTEM_UPT_USERINFO	// C1:4C:00 GS -> DS
{
	PBMSG_HEAD2 h;				// 0x00
	WORD wUserIndex;			// 0x04
	char szCharName[MAX_ACCOUNT_LEN + 1];	// 0x06
	WORD wTwinkleType;			// 0x12
	int iCurrentStage;			// 0x14
	BYTE byRequestType;			// 0x18 0 insert, 1 delete
};

struct SDHP_ANS_MINESYSTEM_UPT_USERINFO	// C1:4C:00 DS -> GS, 8 bytes
{
	PBMSG_HEAD2 h;				// 0x00
	WORD wUserIndex;			// 0x04
	BYTE byRequestType;			// 0x06
	BYTE Result;				// 0x07
};
static_assert(sizeof(SDHP_ANS_MINESYSTEM_UPT_USERINFO) == 8, "SDHP_ANS_MINESYSTEM_UPT_USERINFO size");

struct SDHP_REQ_LOAD_MINESYSTEM_UPT_USERINFO	// C1:4C:01 GS -> DS
{
	PBMSG_HEAD2 h;				// 0x00
	WORD wUserIndex;			// 0x04
	char szCharName[MAX_ACCOUNT_LEN + 1];	// 0x06
};

struct SDHP_ANS_LOAD_MINESYSTEM_UPT_USERINFO	// C1:4C:01 DS -> GS, 0x18 bytes
{
	PBMSG_HEAD2 h;				// 0x00
	WORD wUserIndex;			// 0x04
	BYTE byResult;				// 0x06
	char szCharName[MAX_ACCOUNT_LEN + 1];	// 0x07
	WORD wTwinkleType;			// 0x12
	int iCurrentStage;			// 0x14
};
static_assert(sizeof(SDHP_ANS_LOAD_MINESYSTEM_UPT_USERINFO) == 0x18, "SDHP_ANS_LOAD_MINESYSTEM_UPT_USERINFO size");

// ---------------------------------------------------------------------------------------------
// 0x52 item serial (dump 140017A10), 0x56 / 0x57 pet items (dump 140017CA0 / 140017F40)
// ---------------------------------------------------------------------------------------------
#pragma pack (push, 1)
struct SDHP_ITEMCREATE	// C2:52 GS -> DS, 448 bytes
{
	PWMSG_HEAD h;				// 0x000
	int aIndex;					// 0x004
	WORD MapNumber;				// 0x008
	BYTE x;						// 0x00A
	BYTE y;						// 0x00B
	int Type;					// 0x00C
	BYTE Level;					// 0x010
	BYTE unk11;					// 0x011
	WORD Dur;					// 0x012
	BYTE Op1;					// 0x014
	BYTE Op2;					// 0x015
	BYTE Op3;					// 0x016
	BYTE unk17;					// 0x017
	int lootindex;				// 0x018
	BYTE NewOption;				// 0x01C
	BYTE SetOption;				// 0x01D
	BYTE unk1E;					// 0x01E
	BYTE unk1F;					// 0x01F
	INT64 lDuration;			// 0x020
	BYTE SocketOption[5];		// 0x028
	BYTE MainAttribute;			// 0x02D
	BYTE OptSlot[3];			// 0x02E
	BYTE unk31;					// 0x031
	WORD unk32;					// 0x032
	BYTE unk34;					// 0x034
	BYTE unk35;					// 0x035
	DWORD unk36;				// 0x036
	WORD unk3A;					// 0x03A
	BYTE PetItem;				// 0x03C 1: INSERT INTO T_PetItem_Info
	BYTE unk3D[3];				// 0x03D
	int iDropID;				// 0x040
	BYTE ExtData[360];			// 0x044 10 x 36 bytes
	BYTE unk1AC[4];				// 0x1AC
	BYTE ExtFlag;				// 0x1B0 != 0: ExtendedItemOptionChangeSerial(ExtSerial, new serial)
	BYTE unk1B1[7];				// 0x1B1
	INT64 ExtSerial;			// 0x1B8
};

struct SDHP_ITEMCREATERECV : SDHP_ITEMCREATE	// C2:52 DS -> GS, 456 bytes
{
	UINT64 m_Number;			// 0x1C0
};
#pragma pack (pop)
static_assert(sizeof(SDHP_ITEMCREATE) == 448, "SDHP_ITEMCREATE size");
static_assert(sizeof(SDHP_ITEMCREATERECV) == 456, "SDHP_ITEMCREATERECV size");

struct Request_PetItem_Info	// 16 bytes
{
	BYTE nPos;					// 0x00
	UINT64 nSerial;				// 0x08
};

struct SDHP_REQUEST_PETITEM_INFO	// C2:56 GS -> DS, header 0x1C (+ nCount * Request_PetItem_Info)
{
	PWMSG_HEAD h;				// 0x00
	char AccountID[8];			// 0x04 (the dump copies 8 bytes)
	WORD Number;				// 0x0C
	BYTE unk0E[2];				// 0x0E
	int unk10;					// 0x10 copied to the answer
	BYTE InvenType;				// 0x14
	BYTE nCount;				// 0x15
	WORD ServerType;			// 0x16 != 0: battle core (EXEC IGC_BattleCore_PetInfoLoad)
	WORD ServerCode;			// 0x18
	BYTE unk1A[2];				// 0x1A
};
static_assert(sizeof(SDHP_REQUEST_PETITEM_INFO) == 0x1C, "SDHP_REQUEST_PETITEM_INFO size");

struct Recv_PetItem_Info	// 32 bytes
{
	BYTE nPos;					// 0x00
	UINT64 nSerial;				// 0x08
	BYTE Level;					// 0x10
	UINT64 Exp;					// 0x18
};

struct SDHP_RECV_PETITEM_INFO	// C2:56 DS -> GS, header 0x18 (+ nCount * Recv_PetItem_Info)
{
	PWMSG_HEAD h;				// 0x00
	char AccountID[8];			// 0x04
	WORD Number;				// 0x0C
	BYTE unk0E;					// 0x0E
	BYTE unk0F;					// 0x0F
	int unk10;					// 0x10
	BYTE InvenType;				// 0x14
	BYTE nCount;				// 0x15
	BYTE unk16[2];				// 0x16
};
static_assert(sizeof(SDHP_RECV_PETITEM_INFO) == 0x18, "SDHP_RECV_PETITEM_INFO size");

#pragma pack (push, 1)
struct Save_PetItem_Info	// 0x18 bytes
{
	UINT64 nSerial;				// 0x00
	BYTE Level;					// 0x08
	BYTE unk09[7];				// 0x09
	UINT64 Exp;					// 0x10
};

struct SDHP_SAVE_PETITEM_INFO	// C2:57 GS -> DS, header 0x0A (+ nCount * Save_PetItem_Info)
{
	PWMSG_HEAD h;				// 0x00
	BYTE nCount;				// 0x04
	BYTE unk05;					// 0x05
	WORD ServerType;			// 0x06 != 0: EXEC IGC_BattleCore_PetInfoSave
	WORD ServerCode;			// 0x08
};
#pragma pack (pop)
static_assert(sizeof(Save_PetItem_Info) == 0x18, "Save_PetItem_Info size");
static_assert(sizeof(SDHP_SAVE_PETITEM_INFO) == 0x0A, "SDHP_SAVE_PETITEM_INFO size");

// ---------------------------------------------------------------------------------------------
// 0x6F restore inventory (dump 1400217B0 / 140021880)
// ---------------------------------------------------------------------------------------------
struct SDHP_REQ_RESTORE_INVENTORY	// C2:6F:00 load / C2:6F:01 save, GS -> DS
{
	PWMSG_HEAD2 h;				// 0x00
	BYTE unk05[3];				// 0x05
	int iIndex;					// 0x08
	char szAccountID[11];		// 0x0C
	char szName[11];			// 0x17
	BYTE btData[DS_RESTORE_INVENTORY_SIZE];	// 0x22 (save only)
};

struct SDHP_ANS_RESTORE_INVENTORY	// C2:6F:00 DS -> GS, 0xF4 bytes
{
	PWMSG_HEAD2 h;				// 0x00
	BYTE unk05[3];				// 0x05
	int iIndex;					// 0x08
	BYTE btResult;				// 0x0C 0 ok, 1 no data
	BYTE btData[DS_RESTORE_INVENTORY_SIZE];	// 0x0D
	BYTE unkF3;					// 0xF3
};
static_assert(sizeof(SDHP_ANS_RESTORE_INVENTORY) == 0xF4, "SDHP_ANS_RESTORE_INVENTORY size");

// ---------------------------------------------------------------------------------------------
// 0x80:0x0F (C2) map server multicast (dump 140019170)
// ---------------------------------------------------------------------------------------------
struct CSP_REQ_MAPSVRMULTICAST	// C2:80:0F GS -> DS and DS -> GS (same packet), 0x618 bytes
{
	PWMSG_HEAD2 h;				// 0x00
	BYTE unk05;					// 0x05
	WORD wMapSvrNum;			// 0x06
	BYTE btData[0x610];			// 0x08
};
static_assert(sizeof(CSP_REQ_MAPSVRMULTICAST) == 0x618, "CSP_REQ_MAPSVRMULTICAST size");

// ---------------------------------------------------------------------------------------------
// 0xAE / 0xAF MuHelper, 0xBE / 0xBF MuHelperPlus (dump 14001BEF0..14001C280)
// ---------------------------------------------------------------------------------------------
#pragma pack (push, 1)
struct MUBOT_DATA	// C2:AE/AF/BE/BF, 544 bytes
{
	PWMSG_HEAD h;				// 0x000
	int aIndex;					// 0x004
	char AccountID[11];			// 0x008
	char Name[11];				// 0x013
	BYTE btUnk;					// 0x01E
	BYTE MuBotData[DS_MUHELPER_DATA_SIZE];	// 0x01F
	BYTE unk21F;				// 0x21F
};
#pragma pack (pop)
static_assert(sizeof(MUBOT_DATA) == 544, "MUBOT_DATA size");

// ---------------------------------------------------------------------------------------------
// 0xCF character transfer (dump 140018200: only a log)
// ---------------------------------------------------------------------------------------------
struct SDHP_CHARACTER_TRANSFER
{
	PBMSG_HEAD h;				// 0x00
	char Account[10];			// 0x03
	short Number;				// 0x0E
};

// ---------------------------------------------------------------------------------------------
// 0xD0 period items (dump 14001A550..14001A7A0) and lucky items (dump 14001F290..14001F3F0)
// ---------------------------------------------------------------------------------------------
struct PMSG_REQ_PERIODITEMEX_INSERT	// C1:D0:01 GS -> DS
{
	PBMSG_HEAD2 head;			// 0x00
	DWORD dwUserGuid;			// 0x04
	WORD wUserIndex;			// 0x08
	char chCharacterName[MAX_ACCOUNT_LEN+1];	// 0x0A
	BYTE btItemType;			// 0x15
	WORD wItemCode;				// 0x16
	BYTE btEffectCategory;		// 0x18 OptionType
	BYTE btEffectType1;			// 0x19
	BYTE btEffectType2;			// 0x1A
	UINT64 Serial;				// 0x20
	DWORD dwDuration;			// 0x28
	INT64 lBuyDate;				// 0x30
	INT64 lExpireDate;			// 0x38
};

struct PMSG_ANS_PERIODITEMEX_INSERT	// C1:D0:01 DS -> GS, 0x38 bytes
{
	PBMSG_HEAD2 head;			// 0x00
	DWORD dwUserGuid;			// 0x04
	WORD wUserIndex;			// 0x08
	BYTE btResultCode;			// 0x0A 0xFF query failed
	BYTE btItemtype;			// 0x0B
	WORD wItemCode;				// 0x0C
	BYTE btEffectCategory;		// 0x0E
	BYTE btEffectType1;			// 0x0F
	BYTE btEffectType2;			// 0x10
	UINT64 Serial;				// 0x18
	DWORD dwDuration;			// 0x20
	INT64 lBuyDate;				// 0x28
	INT64 lExpireDate;			// 0x30
};
static_assert(sizeof(PMSG_ANS_PERIODITEMEX_INSERT) == 0x38, "PMSG_ANS_PERIODITEMEX_INSERT size");

struct PMSG_REQ_PERIODITEMEX_DELETE	// C1:D0:02 GS -> DS
{
	PBMSG_HEAD2 head;			// 0x00
	DWORD dwUserGuid;			// 0x04
	WORD wUserIndex;			// 0x08
	UINT64 Serial;				// 0x10
	WORD wItemCode;				// 0x18
	BYTE btItemType;			// 0x1A
	char chCharacterName[MAX_ACCOUNT_LEN+1];	// 0x1B
};

struct PMSG_ANS_PERIODITEMEX_DELETE	// C1:D0:02 DS -> GS, 0x0C bytes
{
	PBMSG_HEAD2 head;			// 0x00
	DWORD dwUserGuid;			// 0x04
	WORD wUserIndex;			// 0x08
	BYTE btResultCode;			// 0x0A 0 deleted, 1 no data, 2 query failed
};
static_assert(sizeof(PMSG_ANS_PERIODITEMEX_DELETE) == 0x0C, "PMSG_ANS_PERIODITEMEX_DELETE size");

struct PMSG_REQ_PERIODITEMEX_SELECT	// C1:D0:03 GS -> DS
{
	PBMSG_HEAD2 head;			// 0x00
	DWORD dwUserGuid;			// 0x04
	WORD wUserIndex;			// 0x08
	char chCharacterName[MAX_ACCOUNT_LEN+1];	// 0x0A
};

#define DS_MAX_PERIOD_EXPIRED_ITEM	100

struct PMSG_ANS_PERIODITEMEX_EXPIRED_ITEMLIST	// C2:D0:03 DS -> GS, 0x3F8 bytes
{
	PWMSG_HEAD2 head;			// 0x000
	WORD wUserIndex;			// 0x006
	BYTE btExpiredItemCount;	// 0x008
	WORD wItemCode[DS_MAX_PERIOD_EXPIRED_ITEM];	// 0x00A
	UINT64 Serial[DS_MAX_PERIOD_EXPIRED_ITEM];	// 0x0D8
};
static_assert(sizeof(PMSG_ANS_PERIODITEMEX_EXPIRED_ITEMLIST) == 0x3F8, "PMSG_ANS_PERIODITEMEX_EXPIRED_ITEMLIST size");

struct PMSG_ANS_PERIODITEMEX_LIST_COUNT	// C1:D0:04 DS -> GS, 0x0C bytes
{
	PBMSG_HEAD2 head;			// 0x00
	WORD wUserIndex;			// 0x04
	BYTE btResult;				// 0x06 0, 0xFD query failed, < 0 procedure result
	BYTE btListCount;			// 0x07
	DWORD dwUserGuid;			// 0x08
};
static_assert(sizeof(PMSG_ANS_PERIODITEMEX_LIST_COUNT) == 0x0C, "PMSG_ANS_PERIODITEMEX_LIST_COUNT size");

struct PMSG_ANS_PERIODITEMEX_LIST	// C1:D0:05 DS -> GS, 0x30 bytes
{
	PBMSG_HEAD2 head;			// 0x00
	DWORD dwUserGuid;			// 0x04
	WORD wUserIndex;			// 0x08
	BYTE btUsedInfo;			// 0x0A
	BYTE btItemType;			// 0x0B
	UINT64 Serial;				// 0x10
	INT64 lItemBuyDate;			// 0x18
	INT64 lItemExpireDate;		// 0x20
	WORD wItemCode;				// 0x28
	BYTE btEffectCategory;		// 0x2A
	BYTE btEffectType1;			// 0x2B
	BYTE btEffectType2;			// 0x2C
};
static_assert(sizeof(PMSG_ANS_PERIODITEMEX_LIST) == 0x30, "PMSG_ANS_PERIODITEMEX_LIST size");

struct PMSG_LUCKYITME_DB_INFO	// 0x18 bytes
{
	WORD wItemCode;				// 0x00
	UINT64 Serial;				// 0x08
	WORD wDurabilitySmall;		// 0x10
};
static_assert(sizeof(PMSG_LUCKYITME_DB_INFO) == 0x18, "PMSG_LUCKYITME_DB_INFO size");

#define DS_MAX_LUCKYITEM	45

struct PMSG_REQ_LUCKYITEM_SELECT	// C1:D0:20 GS -> DS
{
	PBMSG_HEAD2 head;			// 0x00
	WORD wUserIndex;			// 0x04
	char chCharacterName[MAX_ACCOUNT_LEN + 1];	// 0x06
};

struct PMSG_ANS_LUCKYITEM_SELECT	// C2:D4 DS -> GS, 8 bytes + btItemCnt * PMSG_LUCKYITME_DB_INFO
{
	PWMSG_HEAD head;			// 0x00
	WORD wUserIndex;			// 0x04
	BYTE btResultCode;			// 0x06 not set by the dump
	BYTE btItemCnt;				// 0x07
};
static_assert(sizeof(PMSG_ANS_LUCKYITEM_SELECT) == 8, "PMSG_ANS_LUCKYITEM_SELECT size");

struct PMSG_REQ_LUCKYITEM_INSERT	// C1:D0:22 GS -> DS
{
	PBMSG_HEAD2 head;			// 0x00
	DWORD dwUserGuid;			// 0x04
	char szCharName[MAX_ACCOUNT_LEN + 1];	// 0x08
	PMSG_LUCKYITME_DB_INFO LuckyItemDBInfo;	// 0x18
};

struct PMSG_REQ_LUCKYITEM_DELETE	// C1:D0:23 GS -> DS
{
	PBMSG_HEAD2 head;			// 0x00
	WORD wUserIndex;			// 0x04
	char szCharName[MAX_ACCOUNT_LEN + 1];	// 0x06
	WORD wItemCode;				// 0x12
	UINT64 Serial;				// 0x18
};

struct PMSG_REQ_LUCKYITEM_INSERT_2ND	// C1:D0:24 GS -> DS
{
	PBMSG_HEAD2 head;			// 0x00
	DWORD dwUserGuid;			// 0x04
	BYTE btItemCnt;				// 0x08
	char szCharName[MAX_ACCOUNT_LEN + 1];	// 0x09
	PMSG_LUCKYITME_DB_INFO LuckyItemDBInfo[5];	// 0x18
};

// ---------------------------------------------------------------------------------------------
// 0xD1..0xDC cash shop (dump 14001AB30..14001BBB0)
// ---------------------------------------------------------------------------------------------
#define DS_ISHOP_MAX_ITEMLIST	100
// last "%s" of WZ_IBS_AddItem / WZ_IBS_AddGift: the DataServer formats the field as is (D5 14001AF2A, no copy, no length), the
// length is the one the GameServer sends (GS DSProtocol.h ISHOP_BUY_EXTRA_LEN / ISHOP_GIFT_EXTRA_LEN)
#define DS_ISHOP_BUY_EXTRA_LEN	51	// D5: GS dump 1403C6F10 sends 0x58 bytes, 50 characters + NUL at +0x25
#define DS_ISHOP_EXTRA_LEN		52	// D6 (GS dump 1403C7120, 0x98 bytes, +0x64) and the D8 entries (0x40 bytes, +0x0C)

struct ISHOP_REQ_POINT	// C1:D1 GS -> DS
{
	PBMSG_HEAD h;				// 0x00
	short aIndex;				// 0x04
	char AccountID[11];			// 0x06
};

struct ISHOP_ANS_POINT	// C1:D1 DS -> GS, 0x1C bytes
{
	PBMSG_HEAD h;				// 0x00
	short aIndex;				// 0x04
	char AccountID[11];			// 0x06
	BYTE Result;				// 0x11 not set
	BYTE unk12[2];				// 0x12
	int WCoin;					// 0x14 (negative -> 0)
	int GoblinPoint;			// 0x18 (negative -> 0)
};
static_assert(sizeof(ISHOP_ANS_POINT) == 0x1C, "ISHOP_ANS_POINT size");

struct ISHOP_REQ_ITEMLIST	// C1:D2:02 GS -> DS
{
	PBMSG_HEAD2 h;				// 0x00
	short aIndex;				// 0x04
	BYTE InvType;				// 0x06
	BYTE InvNum;				// 0x07
	char AccountID[11];			// 0x08
};

struct ISHOP_ANS_ITEMLIST	// C2:D2:02 DS -> GS, 0x20 bytes + Count * ISHOP_ITEMLIST
{
	PWMSG_HEAD2 h;				// 0x00
	BYTE unk05;					// 0x05
	short aIndex;				// 0x06
	BYTE InvType;				// 0x08
	BYTE InvNum;				// 0x09
	char AccountID[11];			// 0x0A
	BYTE unk15[3];				// 0x15
	int Result;					// 0x18
	int Count;					// 0x1C
};
static_assert(sizeof(ISHOP_ANS_ITEMLIST) == 0x20, "ISHOP_ANS_ITEMLIST size");

struct ISHOP_ITEMLIST	// 0x4C bytes
{
	int UniqueCode;				// 0x00
	int AuthCode;				// 0x04
	int UniqueID1;				// 0x08
	int UniqueID2;				// 0x0C
	int UniqueID3;				// 0x10
	BYTE InventoryType;			// 0x14
	char GiftName[11];			// 0x15
	char Message[41];			// 0x20
};
static_assert(sizeof(ISHOP_ITEMLIST) == 0x4C, "ISHOP_ITEMLIST size");

struct ISHOP_CHARCARD_BUY	// C1:D4 GS -> DS
{
	PBMSG_HEAD h;				// 0x00
	char AccountID[11];			// 0x03
	BYTE Type;					// 0x0E eCONFIG_CREATE_CLASS order: 0 SU 1 RF 2 GL 3 MG 4 DL 5 RW 6 SL 7 GC 8 LW 9 LM 10 IK 11 AC 12 CR
};

struct ISHOP_ITEM_BUY	// C1:D5 GS -> DS
{
	PBMSG_HEAD h;				// 0x00
	short aIndex;				// 0x04
	char AccountID[11];			// 0x06
	int ID1;					// 0x14
	int ID2;					// 0x18
	int ID3;					// 0x1C
	int Price;					// 0x20
	BYTE CoinType;				// 0x24 0 WCoin, else GoblinPoint
	char szExtra[DS_ISHOP_BUY_EXTRA_LEN];	// 0x25 (packet of 0x58 bytes)
};

struct ISHOP_ITEM_BUYANS	// C1:D5 DS -> GS, 0x20 bytes
{
	PBMSG_HEAD h;				// 0x00
	short aIndex;				// 0x04
	char AccountID[11];			// 0x06
	BYTE Result;				// 0x11 1 ok, 2 no coins, 3 failed
	BYTE unk12[2];				// 0x12
	int ID1;					// 0x14
	int ID2;					// 0x18
	int ID3;					// 0x1C
};
static_assert(sizeof(ISHOP_ITEM_BUYANS) == 0x20, "ISHOP_ITEM_BUYANS size");

struct ISHOP_ITEM_GIFT	// C1:D6 GS -> DS
{
	PBMSG_HEAD h;				// 0x00
	short aIndex;				// 0x04
	char AccountID[11];			// 0x06
	int ID1;					// 0x14
	int ID2;					// 0x18
	int ID3;					// 0x1C
	int Price;					// 0x20
	BYTE CoinType;				// 0x24
	char Name[11];				// 0x25
	char TargetName[11];		// 0x30
	char Message[41];			// 0x3B
	char szExtra[DS_ISHOP_EXTRA_LEN];	// 0x64
};

typedef ISHOP_ITEM_BUYANS ISHOP_ITEM_GIFTANS;	// C1:D6 DS -> GS, 0x20 bytes

struct ISHOP_POINT_ADD	// C1:D7:00 add / C1:D7:01 dec, GS -> DS
{
	PBMSG_HEAD2 h;				// 0x00
	short aIndex;				// 0x04
	char AccountID[11];			// 0x06
	BYTE Type;					// 0x11
	BYTE unk12[2];				// 0x12
	float Coin;					// 0x14
};

struct ISHOP_ITEM_PACKAGE	// 0x40 bytes
{
	int ID1;					// 0x00
	int ID2;					// 0x04
	int ID3;					// 0x08
	char szExtra[DS_ISHOP_EXTRA_LEN];	// 0x0C
};
static_assert(sizeof(ISHOP_ITEM_PACKAGE) == 0x40, "ISHOP_ITEM_PACKAGE size");

struct ISHOP_ITEM_BUY_PACKAGE	// C2:D8:01 GS -> DS, 0x1C bytes + Count * ISHOP_ITEM_PACKAGE
{
	PWMSG_HEAD2 h;				// 0x00
	BYTE unk05;					// 0x05
	short aIndex;				// 0x06
	char AccountID[11];			// 0x08
	int Price;					// 0x14
	BYTE CoinType;				// 0x18
	BYTE unk19;					// 0x19
	WORD Count;					// 0x1A
};
static_assert(sizeof(ISHOP_ITEM_BUY_PACKAGE) == 0x1C, "ISHOP_ITEM_BUY_PACKAGE size");

struct ISHOP_ITEM_GIFT_PACKAGE	// C2:D8:02 GS -> DS, 0x5C bytes + Count * ISHOP_ITEM_PACKAGE
{
	PWMSG_HEAD2 h;				// 0x00
	BYTE unk05;					// 0x05
	short aIndex;				// 0x06
	char AccountID[11];			// 0x08
	int Price;					// 0x14
	BYTE CoinType;				// 0x18
	char Name[11];				// 0x19
	char TargetName[11];		// 0x24
	char Message[41];			// 0x2F
	WORD Count;					// 0x58
	BYTE unk5A[2];				// 0x5A
};
static_assert(sizeof(ISHOP_ITEM_GIFT_PACKAGE) == 0x5C, "ISHOP_ITEM_GIFT_PACKAGE size");

struct ISHOP_ITEM_USE	// C1:D9 GS -> DS
{
	PBMSG_HEAD h;				// 0x00
	short aIndex;				// 0x04
	char AccountID[11];			// 0x06
	int UniqueCode;				// 0x14
	int AuthCode;				// 0x18
};

struct ISHOP_ITEM_USEANS	// C1:D9 DS -> GS, 0x28 bytes
{
	PBMSG_HEAD h;				// 0x00
	short aIndex;				// 0x04
	char AccountID[11];			// 0x06
	BYTE Result;				// 0x11
	BYTE unk12[2];				// 0x12
	int UniqueCode;				// 0x14
	int AuthCode;				// 0x18
	int ID1;					// 0x1C
	int ID2;					// 0x20
	int ID3;					// 0x24
};
static_assert(sizeof(ISHOP_ITEM_USEANS) == 0x28, "ISHOP_ITEM_USEANS size");

struct SDHP_EXPANDEDWAREHOUSE_SET	// C1:DA GS -> DS
{
	PBMSG_HEAD h;				// 0x00
	char AccountID[11];			// 0x03 account (type 2) or character name (type 1)
	BYTE ExpansionType;			// 0x0E 1 inventory, 2 warehouse
	BYTE ExpansionLevel;		// 0x0F
};

struct ISHOP_ITEM_DELETE	// C1:DB GS -> DS
{
	PBMSG_HEAD h;				// 0x00
	char AccountID[11];			// 0x03
	int UniqueCode;				// 0x10
	int AuthCode;				// 0x14
};

struct ISHOP_ITEM_ROLLBACK	// C1:DC GS -> DS
{
	PBMSG_HEAD h;				// 0x00
	char AccountID[11];			// 0x03
	int UniqueCode;				// 0x10
	int AuthCode;				// 0x14
};

// ---------------------------------------------------------------------------------------------
// 0xCE events (9.5 head 0xBE, dump 14001C330..14001D2C0): 9.5 packets
// ---------------------------------------------------------------------------------------------

struct PMSG_REQ_VIEW_EC_MN {
  /*<thisrel this+0x0>*/ /*|0x3|*/ struct PBMSG_HEAD2 h;
  /*<thisrel this+0x4>*/ /*|0x4|*/ int iINDEX;
  /*<thisrel this+0x8>*/ /*|0xb|*/ char szUID[11];
};

struct PMSG_REQ_REGISTER_EVENTCHIP {
  /*<thisrel this+0x0>*/ /*|0x3|*/ struct PBMSG_HEAD2 h;
  /*<thisrel this+0x4>*/ /*|0x4|*/ int iINDEX;
  /*<thisrel this+0x8>*/ /*|0x1|*/ unsigned char Pos;
  /*<thisrel this+0x9>*/ /*|0xb|*/ char szUID[11];
};

struct PMSG_REQ_RESET_EVENTCHIP {
  /*<thisrel this+0x0>*/ /*|0x3|*/ struct PBMSG_HEAD2 h;
  /*<thisrel this+0x4>*/ /*|0x4|*/ int iINDEX;
  /*<thisrel this+0x8>*/ /*|0xb|*/ char szUID[11];
};

struct PMSG_REQ_REGISTER_STONES {
  /*<thisrel this+0x0>*/ /*|0x3|*/ struct PBMSG_HEAD2 h;
  /*<thisrel this+0x4>*/ /*|0x4|*/ int iINDEX;
  /*<thisrel this+0x8>*/ /*|0x1|*/ unsigned char iPosition;
  /*<thisrel this+0x9>*/ /*|0xb|*/ char szUID[11];
};

struct PMSG_REQ_DELETE_STONES {
  /*<thisrel this+0x0>*/ /*|0x3|*/ struct PBMSG_HEAD2 h;
  /*<thisrel this+0x4>*/ /*|0x4|*/ int iINDEX;
  /*<thisrel this+0x8>*/ /*|0xb|*/ char szUID[11];
  /*<thisrel this+0x13>*/ /*|0x1|*/ char bSUCCESS;
  /*<thisrel this+0x14>*/ /*|0x4|*/ int iStoneCount;
};

struct PMSG_REQ_2ANIV_SERIAL {
  /*<thisrel this+0x0>*/ /*|0x3|*/ struct PBMSG_HEAD2 h;
  /*<thisrel this+0x4>*/ /*|0x4|*/ int iINDEX;
  /*<thisrel this+0x8>*/ /*|0xb|*/ char szUID[11];
  /*<thisrel this+0x13>*/ /*|0x5|*/ char SERIAL1[5];
  /*<thisrel this+0x18>*/ /*|0x5|*/ char SERIAL2[5];
  /*<thisrel this+0x1d>*/ /*|0x5|*/ char SERIAL3[5];
  /*<thisrel this+0x24>*/ /*|0x4|*/ int iMEMB_GUID;
};

struct PMSG_REQ_REG_CC_OFFLINE_GIFT {
  /*<thisrel this+0x0>*/ /*|0x3|*/ struct PBMSG_HEAD2 h;
  /*<thisrel this+0x4>*/ /*|0x4|*/ int iINDEX;
  /*<thisrel this+0x8>*/ /*|0xb|*/ char szUID[11];
  /*<thisrel this+0x14>*/ /*|0x2|*/ unsigned short wServerCode;
  /*<thisrel this+0x16>*/ /*|0xb|*/ char szNAME[11];
};

struct PMSG_REQ_REG_DL_OFFLINE_GIFT {
  /*<thisrel this+0x0>*/ /*|0x3|*/ struct PBMSG_HEAD2 h;
  /*<thisrel this+0x4>*/ /*|0x4|*/ int iINDEX;
  /*<thisrel this+0x8>*/ /*|0xb|*/ char szUID[11];
  /*<thisrel this+0x14>*/ /*|0x2|*/ unsigned short wServerCode;
  /*<thisrel this+0x16>*/ /*|0xb|*/ char szNAME[11];
};

struct PMSG_REQ_REG_HT_OFFLINE_GIFT {
  /*<thisrel this+0x0>*/ /*|0x3|*/ struct PBMSG_HEAD2 h;
  /*<thisrel this+0x4>*/ /*|0x4|*/ int iINDEX;
  /*<thisrel this+0x8>*/ /*|0xb|*/ char szUID[11];
  /*<thisrel this+0x14>*/ /*|0x2|*/ unsigned short wServerCode;
  /*<thisrel this+0x16>*/ /*|0xb|*/ char szNAME[11];
};

struct PMSG_ANS_VIEW_EC_MN {
  /*<thisrel this+0x0>*/ /*|0x3|*/ struct PBMSG_HEAD2 h;
  /*<thisrel this+0x4>*/ /*|0x4|*/ int iINDEX;
  /*<thisrel this+0x8>*/ /*|0xb|*/ char szUID[11];
  /*<thisrel this+0x13>*/ /*|0x1|*/ char bSUCCESS;
  /*<thisrel this+0x14>*/ /*|0x2|*/ short nEVENT_CHIPS;
  /*<thisrel this+0x18>*/ /*|0x4|*/ int iMUTO_NUM;
};

struct PMSG_ANS_REGISTER_EVENTCHIP {
  /*<thisrel this+0x0>*/ /*|0x3|*/ struct PBMSG_HEAD2 h;
  /*<thisrel this+0x4>*/ /*|0x4|*/ int iINDEX;
  /*<thisrel this+0x8>*/ /*|0x1|*/ unsigned char Pos;
  /*<thisrel this+0x9>*/ /*|0xb|*/ char szUID[11];
  /*<thisrel this+0x14>*/ /*|0x1|*/ char bSUCCESS;
  /*<thisrel this+0x16>*/ /*|0x2|*/ short nEVENT_CHIPS;
};

struct PMSG_ANS_RESET_EVENTCHIP {
  /*<thisrel this+0x0>*/ /*|0x3|*/ struct PBMSG_HEAD2 h;
  /*<thisrel this+0x4>*/ /*|0x4|*/ int iINDEX;
  /*<thisrel this+0x8>*/ /*|0xb|*/ char szUID[11];
  /*<thisrel this+0x13>*/ /*|0x1|*/ char bSUCCESS;
};

struct PMSG_ANS_VIEW_STONES {
  /*<thisrel this+0x0>*/ /*|0x3|*/ struct PBMSG_HEAD2 h;
  /*<thisrel this+0x4>*/ /*|0x4|*/ int iINDEX;
  /*<thisrel this+0x8>*/ /*|0xb|*/ char szUID[11];
  /*<thisrel this+0x13>*/ /*|0x1|*/ char bSUCCESS;
  /*<thisrel this+0x14>*/ /*|0x4|*/ int iStoneCount;
};

struct PMSG_ANS_REGISTER_STONES {
  /*<thisrel this+0x0>*/ /*|0x3|*/ struct PBMSG_HEAD2 h;
  /*<thisrel this+0x4>*/ /*|0x4|*/ int iINDEX;
  /*<thisrel this+0x8>*/ /*|0x1|*/ unsigned char iPosition;
  /*<thisrel this+0x9>*/ /*|0xb|*/ char szUID[11];
  /*<thisrel this+0x14>*/ /*|0x1|*/ char bSUCCESS;
  /*<thisrel this+0x18>*/ /*|0x4|*/ int iStoneCount;
};

struct PMSG_ANS_DELETE_STONES {
  /*<thisrel this+0x0>*/ /*|0x3|*/ struct PBMSG_HEAD2 h;
  /*<thisrel this+0x4>*/ /*|0x4|*/ int iINDEX;
  /*<thisrel this+0x8>*/ /*|0xb|*/ char szUID[11];
  /*<thisrel this+0x13>*/ /*|0x1|*/ char bSUCCESS;
  /*<thisrel this+0x14>*/ /*|0x4|*/ int iStoneCount;
};

struct PMSG_ANS_2ANIV_SERIAL {
  /*<thisrel this+0x0>*/ /*|0x3|*/ struct PBMSG_HEAD2 h;
  /*<thisrel this+0x4>*/ /*|0x4|*/ int iINDEX;
  /*<thisrel this+0x8>*/ /*|0xb|*/ char szUID[11];
  /*<thisrel this+0x13>*/ /*|0x1|*/ unsigned char btIsRegistered;
  /*<thisrel this+0x14>*/ /*|0x4|*/ int iGiftNumber;
};

struct PMSG_ANS_REG_CC_OFFLINE_GIFT {
  /*<thisrel this+0x0>*/ /*|0x3|*/ struct PBMSG_HEAD2 h;
  /*<thisrel this+0x4>*/ /*|0x4|*/ int iINDEX;
  /*<thisrel this+0x8>*/ /*|0xb|*/ char szUID[11];
  /*<thisrel this+0x14>*/ /*|0x2|*/ unsigned short wServerCode;
  /*<thisrel this+0x16>*/ /*|0xb|*/ char szNAME[11];
  /*<thisrel this+0x24>*/ /*|0x4|*/ int iResultCode;
  /*<thisrel this+0x28>*/ /*|0x32|*/ char szGIFT_NAME[50];
};

struct PMSG_ANS_REG_DL_OFFLINE_GIFT {
  /*<thisrel this+0x0>*/ /*|0x3|*/ struct PBMSG_HEAD2 h;
  /*<thisrel this+0x4>*/ /*|0x4|*/ int iINDEX;
  /*<thisrel this+0x8>*/ /*|0xb|*/ char szUID[11];
  /*<thisrel this+0x14>*/ /*|0x2|*/ unsigned short wServerCode;
  /*<thisrel this+0x16>*/ /*|0xb|*/ char szNAME[11];
  /*<thisrel this+0x24>*/ /*|0x4|*/ int iResultCode;
  /*<thisrel this+0x28>*/ /*|0x32|*/ char szGIFT_NAME[50];
};

struct PMSG_ANS_REG_HT_OFFLINE_GIFT {
  /*<thisrel this+0x0>*/ /*|0x3|*/ struct PBMSG_HEAD2 h;
  /*<thisrel this+0x4>*/ /*|0x4|*/ int iINDEX;
  /*<thisrel this+0x8>*/ /*|0xb|*/ char szUID[11];
  /*<thisrel this+0x14>*/ /*|0x2|*/ unsigned short wServerCode;
  /*<thisrel this+0x16>*/ /*|0xb|*/ char szNAME[11];
  /*<thisrel this+0x24>*/ /*|0x4|*/ int iResultCode;
  /*<thisrel this+0x28>*/ /*|0x32|*/ char szGIFT_NAME[50];
};

struct PMSG_REQ_SANTACHECK
{
	PBMSG_HEAD2 h;
	char AccountID[11];
	short gGameServerCode;
	int aIndex;
};

struct PMSG_ANS_SANTACHECK
{
	PBMSG_HEAD2 h;
	char AccountID[11];
	short gGameServerCode;
	int aIndex;
	WORD Result;
	WORD UseCount;
};

struct PMSG_REQ_SANTAGIFT
{
	PBMSG_HEAD2 h;
	char AccountID[11];
	short gGameServerCode;
	int aIndex;
};

struct PMSG_ANS_SANTAGIFT
{
	PBMSG_HEAD2 h;
	char AccountID[11];
	short gGameServerCode;
	int aIndex;
	WORD Result;
	WORD UseCount;
};

struct PMSG_REQ_LUCKYCOIN
{
	PBMSG_HEAD2 h;
	int iIndex;
	char szUID[11];
};

struct PMSG_ANS_LUCKYCOIN
{
	PBMSG_HEAD2 h;
	int iIndex;
	char szUID[11];
	int LuckyCoins;
};

struct PMSG_REQ_REGISTER_LUCKYCOIN
{
	PBMSG_HEAD2 h;
	int iIndex;
	char szAccountID[11];
	BYTE btPos;
};

struct PMSG_ANS_REG_LUCKYCOIN
{
	PBMSG_HEAD2 h;
	int iIndex;
	char szUID[11];
	BYTE Result;
	BYTE Pos;
	int LuckyCoins;
};

// ---------------------------------------------------------------------------------------------
// 0x80..0x89 castle siege (dump 140018220..14001A2E4): 9.5 packets
// ---------------------------------------------------------------------------------------------
/* * * * * * * * * * * * * * * * * * * * *
 *	Mu Castle Siege          Packet
 *	Direction : GameServer -> DataServer
 *  Code      : 0xC1
 *	HeadCode  : 
 *	SubCode   :
 */
struct CSP_REQ_CASTLEDATA
{
	PBMSG_HEAD2 h;	// C1:80:00
	WORD wMapSvrNum;	// 4
	int iCastleEventCycle;	// 8
};



/* * * * * * * * * * * * * * * * * * * * * 
 *	Mu Castle Siege          Packet
 *	Direction : GameServer -> DataServer
 *  Code      : 0xC1
 *	HeadCode  : 
 *	SubCode   :
 */
struct CSP_REQ_OWNERGUILDMASTER
{
	PBMSG_HEAD2 h;
	WORD wMapSvrNum;	// 4
	int iIndex;	// 8
};



/* * * * * * * * * * * * * * * * * * * * * 
 *	Mu Castle Siege          Packet
 *	Direction : GameServer -> DataServer
 *  Code      : 0xC1
 *	HeadCode  : 
 *	SubCode   :
 */
struct CSP_REQ_NPCBUY
{
	PBMSG_HEAD2 h;
	WORD wMapSvrNum;	// 4
	int iIndex;	// 8
	int iNpcNumber;	// C
	int iNpcIndex;	// 10
	int iNpcDfLevel;	// 14
	int iNpcRgLevel;	// 18
	int iNpcMaxHp;	// 1C
	int iNpcHp;	// 20
	BYTE btNpcX;	// 24
	BYTE btNpcY;	// 25
	BYTE btNpcDIR;	// 26
	int iBuyCost;	// 28
};




/* * * * * * * * * * * * * * * * * * * * * 
 *	Mu Castle Siege          Packet
 *	Direction : GameServer -> DataServer
 *  Code      : 0xC1
 *	HeadCode  : 
 *	SubCode   :
 */
struct CSP_REQ_NPCREPAIR
{
	PBMSG_HEAD2 h;
	WORD wMapSvrNum;	// 4
	int iIndex;	// 8
	int iNpcNumber;	// C
	int iNpcIndex;	// 10
	int iRepairCost;	// 14
};



/* * * * * * * * * * * * * * * * * * * * * 
 *	Mu Castle Siege          Packet
 *	Direction : GameServer -> DataServer
 *  Code      : 0xC1
 *	HeadCode  : 
 *	SubCode   :
 */
struct CSP_REQ_NPCUPGRADE
{
	PBMSG_HEAD2 h;
	WORD wMapSvrNum;	// 4
	int iIndex;	// 8
	int iNpcNumber;	// C
	int iNpcIndex;	// 10
	int iNpcUpType;	// 14
	int iNpcUpValue;	// 18
	int iNpcUpIndex;	// 1C
};



/* * * * * * * * * * * * * * * * * * * * * 
 *	Mu Castle Siege          Packet
 *	Direction : GameServer -> DataServer
 *  Code      : 0xC1
 *	HeadCode  : 
 *	SubCode   :
 */
struct CSP_REQ_TAXINFO
{
	PBMSG_HEAD2 h;
	WORD wMapSvrNum;	// 3
	int iIndex;	// 8
};



/* * * * * * * * * * * * * * * * * * * * * 
 *	Mu Castle Siege          Packet
 *	Direction : GameServer -> DataServer
 *  Code      : 0xC1
 *	HeadCode  : 
 *	SubCode   :
 */
struct CSP_REQ_TAXRATECHANGE
{
	PBMSG_HEAD2 h;
	WORD wMapSvrNum;	// 4
	int iIndex;	// 8
	int iTaxKind;	// C
	int iTaxRate;	// 10
};




/* * * * * * * * * * * * * * * * * * * * * 
 *	Mu Castle Siege          Packet
 *	Direction : GameServer -> DataServer
 *  Code      : 0xC1
 *	HeadCode  : 
 *	SubCode   :
 */
struct CSP_REQ_MONEYCHANGE
{
	PBMSG_HEAD2 h;
	WORD wMapSvrNum;	// 4
	int iIndex;	// 8
	int iMoneyChanged;	// C
};



/* * * * * * * * * * * * * * * * * * * * * 
 *	Mu Castle Siege          Packet
 *	Direction : GameServer -> DataServer
 *  Code      : 0xC1
 *	HeadCode  : 
 *	SubCode   :
 */
struct CSP_REQ_SDEDCHANGE
{
	PBMSG_HEAD2 h;
	WORD wMapSvrNum;	// 4
	int iIndex;	// 8
	WORD wStartYear;	// C
	BYTE btStartMonth;	// E
	BYTE btStartDay;	// F
	WORD wEndYear;	// 10
	BYTE btEndMonth;	// 12
	BYTE btEndDay;	// 13
};



/* * * * * * * * * * * * * * * * * * * * * 
 *	Mu Castle Siege          Packet
 *	Direction : GameServer -> DataServer
 *  Code      : 0xC1
 *	HeadCode  : 
 *	SubCode   :
 */
struct CSP_REQ_GUILDREGINFO
{
	PBMSG_HEAD2 h;
	WORD wMapSvrNum;	// 4
	int iIndex;	// 8
	char szGuildName[8];	// C
};


/* * * * * * * * * * * * * * * * * * * * * 
 *	Mu Castle Siege          Packet
 *	Direction : GameServer -> DataServer
 *  Code      : 0xC1
 *	HeadCode  : 
 *	SubCode   :
 */
struct CSP_REQ_SIEGEENDCHANGE
{
	PBMSG_HEAD2 h;
	WORD wMapSvrNum;	// 4
	BOOL bIsSiegeEnded;	// 8
};


/* * * * * * * * * * * * * * * * * * * * * 
 *	Mu Castle Siege          Packet
 *	Direction : GameServer -> DataServer
 *  Code      : 0xC1
 *	HeadCode  : 
 *	SubCode   :
 */
struct CSP_REQ_CASTLEOWNERCHANGE
{
	PBMSG_HEAD2 h;
	WORD wMapSvrNum;	// 4
	BOOL bIsCastleOccupied;	// 8
	char szOwnerGuildName[8];	// C
};



/* * * * * * * * * * * * * * * * * * * * * 
 *	Mu Castle Siege          Packet
 *	Direction : GameServer -> DataServer
 *  Code      : 0xC1
 *	HeadCode  : 
 *	SubCode   :
 */
struct CSP_REQ_REGATTACKGUILD
{
	PBMSG_HEAD2 h;
	WORD wMapSvrNum;	// 4
	int iIndex;	// 8
	char szEnemyGuildName[8];	// C
};



/* * * * * * * * * * * * * * * * * * * * * 
 *	Mu Castle Siege          Packet
 *	Direction : GameServer -> DataServer
 *  Code      : 0xC1
 *	HeadCode  : 
 *	SubCode   :
 */
struct CSP_REQ_CASTLESIEGEEND
{
	PBMSG_HEAD2 h;
	WORD wMapSvrNum;	// 4
};


/* * * * * * * * * * * * * * * * * * * * * 
 *	Mu Castle Siege          Packet
 *	Direction : GameServer -> DataServer
 *  Code      : 0xC1
 *	HeadCode  : 
 *	SubCode   :
 */




/* * * * * * * * * * * * * * * * * * * * * 
 *	Mu Castle Siege          Packet
 *	Direction : GameServer -> DataServer
 *  Code      : 0xC1
 *	HeadCode  : 
 *	SubCode   :
 */
struct CSP_REQ_GUILDREGMARK
{
	PBMSG_HEAD2 h;
	WORD wMapSvrNum;	// 4
	int iIndex;	// 8
	char szGuildName[8];	// C
	int iItemPos;	// 14
};

/* * * * * * * * * * * * * * * * * * * * * 
 *	Mu Castle Siege          Packet
 *	Direction : GameServer -> DataServer
 *  Code      : 0xC1
 *	HeadCode  : 
 *	SubCode   :
 */
struct CSP_REQ_GUILDRESETMARK
{
	PBMSG_HEAD2 h;
	WORD wMapSvrNum;	// 4
	int iIndex;	// 8
	char szGuildName[8];	// C
};


/* * * * * * * * * * * * * * * * * * * * * 
 *	Mu Castle Siege          Packet
 *	Direction : GameServer -> DataServer
 *  Code      : 0xC1
 *	HeadCode  : 
 *	SubCode   :
 */
struct CSP_REQ_GUILDSETGIVEUP
{
	PBMSG_HEAD2 h;
	WORD wMapSvrNum;	// 4
	int iIndex;	// 8
	char szGuildName[8];	// C
	BOOL bIsGiveUp;	// 14
};


/* * * * * * * * * * * * * * * * * * * * * 
 *	Mu Castle Siege          Packet
 *	Direction : GameServer -> DataServer
 *  Code      : 0xC1
 *	HeadCode  : 
 *	SubCode   :
 */
struct CSP_REQ_NPCREMOVE
{
	PBMSG_HEAD2 h;
	WORD wMapSvrNum;	// 4
	int iNpcNumber;	// 8
	int iNpcIndex;	// C
};


/* * * * * * * * * * * * * * * * * * * * * 
 *	Mu Castle Siege          Packet
 *	Direction : GameServer -> DataServer
 *  Code      : 0xC1
 *	HeadCode  : 
 *	SubCode   :
 */
struct CSP_REQ_CASTLESTATESYNC
{
	PBMSG_HEAD2 h;
	WORD wMapSvrNum;	// 4
	int iCastleState;	// 8
	int iTaxRateChaos;	// C
	int iTaxRateStore;	// 10
	int iTaxHuntZone;	// 14
	char szOwnerGuildName[8];	// 18
};



/* * * * * * * * * * * * * * * * * * * * * 
 *	Mu Castle Siege          Packet
 *	Direction : GameServer -> DataServer
 *  Code      : 0xC1
 *	HeadCode  : 
 *	SubCode   :
 */
struct CSP_REQ_CASTLETRIBUTEMONEY
{
	PBMSG_HEAD2 h;
	WORD wMapSvrNum;	// 4
	int iCastleTributeMoney;	// 8
};



/* * * * * * * * * * * * * * * * * * * * * 
 *	Mu Castle Siege          Packet
 *	Direction : GameServer -> DataServer
 *  Code      : 0xC1
 *	HeadCode  : 
 *	SubCode   :
 */
struct CSP_REQ_RESETCASTLETAXINFO
{
	PBMSG_HEAD2 h;
	WORD wMapSvrNum;	// 4
};

/* * * * * * * * * * * * * * * * * * * * * 
 *	Mu Castle Siege          Packet
 *	Direction : GameServer -> DataServer
 *  Code      : 0xC1
 *	HeadCode  : 
 *	SubCode   :
 */
struct CSP_REQ_RESETSIEGEGUILDINFO
{
	PBMSG_HEAD2 h;
	WORD wMapSvrNum;	// 4
};

/* * * * * * * * * * * * * * * * * * * * * 
 *	Mu Castle Siege          Packet
 *	Direction : GameServer -> DataServer
 *  Code      : 0xC1
 *	HeadCode  : 
 *	SubCode   :
 */
struct CSP_REQ_RESETREGSIEGEINFO
{
	PBMSG_HEAD2 h;
	WORD wMapSvrNum;	// 2
};



/* * * * * * * * * * * * * * * * * * * * * 
 *	Mu Castle Siege          Packet
 *	Direction : GameServer -> DataServer
 *  Code      : 0xC1
 *	HeadCode  : 
 */
struct CSP_REQ_CSINITDATA
{
	PBMSG_HEAD h;
	WORD wMapSvrNum;	// 4
	int iCastleEventCycle;	// 8
};



/* * * * * * * * * * * * * * * * * * * * * 
 *	Mu Castle Siege          Packet
 *	Direction : GameServer -> DataServer
 *  Code      : 0xC1
 *	HeadCode  : 
 */
struct CSP_REQ_NPCDATA
{
	PBMSG_HEAD h;
	WORD wMapSvrNum;	// 4
	int iIndex;	// 8
};



/* * * * * * * * * * * * * * * * * * * * * 
 *	Mu Castle Siege          Packet
 *	Direction : GameServer -> DataServer
 *  Code      : 0xC1
 *	HeadCode  : 
 */
struct CSP_REQ_ALLGUILDREGINFO
{
	PBMSG_HEAD h;
	WORD wMapSvrNum;	// 4
	int iIndex;	// 8
};


/* * * * * * * * * * * * * * * * * * * * * 
 *	Mu Castle Siege          Packet
 *	Direction : GameServer -> DataServer
 *  Code      : 0xC1
 *	HeadCode  : 
 */
struct CSP_REQ_CALCREGGUILDLIST
{
	PBMSG_HEAD h;
	WORD wMapSvrNum;	// 4
};



/* * * * * * * * * * * * * * * * * * * * * 
 *	Mu Castle Siege          Packet
 *	Direction : GameServer -> DataServer
 *  Code      : 0xC1
 *	HeadCode  : 
 */
struct CSP_REQ_CSLOADTOTALGUILDINFO
{
	PBMSG_HEAD h;
	WORD wMapSvrNum;	// 4
};


/* * * * * * * * * * * * * * * * * * * * * 
 *	Mu Castle Siege          Packet
 *	Direction : DataServer -> GameServer
 *  Code      : 0xC1
 *	HeadCode  : 
 *	SubCode	  :
 */



/* * * * * * * * * * * * * * * * * * * * * 
 *	Mu Castle Siege          Packet
 *	Direction : DataServer -> GameServer
 *  Code      : 0xC1
 *	HeadCode  : 
 *	SubCode	  :
 */
struct CSP_ANS_CASTLESTATESYNC
{
	PBMSG_HEAD2 h;
	WORD wMapSvrNum;	// 4
	int iCastleState;	// 8
	int iTaxRateChaos;	// C
	int iTaxRateStore;	// 10
	int iTaxHuntZone;	// 14
	char szOwnerGuildName[8];	// 18
};


/* * * * * * * * * * * * * * * * * * * * * 
 *	Mu Castle Siege          Packet
 *	Direction : DataServer -> GameServer
 *  Code      : 0xC1
 *	HeadCode  : 
 *	SubCode	  :
 */
struct CSP_ANS_CASTLETRIBUTEMONEY
{
	PBMSG_HEAD2 h;
	int iResult;	// 4
	WORD wMapSvrNum;	// 8
};



struct CWP_REQ_CRYWOLFSYNC
{
	PBMSG_HEAD h;
	WORD wMapSvrNum;	// 4
	int iCrywolfState;	// 8
	int iOccupationState;	// C
	int iApplyBenefit;
	int iApplyPenalty;
	int iPlusChaosRate;
	int iGemDropPenaltyRate;
	int iGettingExpPenaltyRate;
	int iMinusMonHPBenefitRate;
	int iKundunHPRefillState;
};



struct CWP_ANS_CRYWOLFSYNC
{
	PBMSG_HEAD h;
	BYTE btResult;	// 3
	int iCrywolfState;	// 4
	int iOccupationState;	// 8
	int iApplyBenefit;
	int iApplyPenalty;
	int iPlusChaosRate;
	int iGemDropPenaltyRate;
	int iGettingExpPenaltyRate;
	int iMinusMonHPBenefitRate;
	int iKundunHPRefillState;
};



struct CWP_REQ_CRYWOLFINFOLOAD
{
	PBMSG_HEAD h;
	WORD wMapSvrNum;	// 4
};



struct CWP_ANS_CRYWOLFINFOLOAD
{
	PBMSG_HEAD h;
	BYTE btResult;	// 3
	int iCrywolfState;	// 4
	int iOccupationState;	// 8
};

struct CWP_REQ_CRYWOLFINFOSAVE
{
	PBMSG_HEAD h;
	WORD wMapSvrNum;	// 4
	int iCrywolfState;	// 8
	int iOccupationState;	// C
};



struct CWP_ANS_CRYWOLFINFOSAVE
{
	PBMSG_HEAD h;
	BYTE btResult;	// 3
};



struct CSP_ANS_CSINITDATA
{
	struct PWMSG_HEAD h;	// C2:81
	int iResult;	// 0x04
	unsigned short wMapSvrNum;	// 0x08
	unsigned short wStartYear;	// 0x0A
	unsigned char btStartMonth;	// 0x0C
	unsigned char btStartDay;	// 0x0D
	unsigned short wEndYear;	// 0x0E
	unsigned char btEndMonth;	// 0x10
	unsigned char btEndDay;		// 0x11
	unsigned char btIsSiegeGuildList;	// 0x12
	unsigned char btIsSiegeEnded;	// 0x13
	unsigned char btIsCastleOccupied; // 0x14
	char szCastleOwnGuild[0x8];	// 0x15
	__int64 i64CastleMoney;	// 0x20
	int iTaxRateChaos;	// 0x28
	int iTaxRateStore;	// 0x2C
	int iTaxHuntZone;	// 0x30
	int iFirstCreate;	// 0x34
	int iCount;	// 0x38
};
// size 0x3C

struct CSP_CSINITDATA
{
	int iNpcNumber;	// 0
	int iNpcIndex;	// 4
	int iNpcDfLevel;// 8
	int iNpcRgLevel;// C
	int iNpcMaxHp;	// 10
	int iNpcHp;	// 14
	unsigned char btNpcX;//18
	unsigned char btNpcY;//19
	unsigned char btNpcDIR;//1A
};

struct CSP_ANS_OWNERGUILDMASTER
{
	PBMSG_HEAD2 h; // C1:80:1
	int iResult;	// 4
	unsigned short wMapSvrNum;	// 8
	int iIndex;	// C
	char szCastleOwnGuild[0x8];	// 10
	char szCastleOwnGuildMaster[0xA];	// 18
};

struct CSP_ANS_NPCBUY
{
	PBMSG_HEAD2 h;	// C1:80:03
	int iResult;	// 4
	unsigned short wMapSvrNum;	// 8
	int iIndex;	// C
	int iNpcNumber;	// 10
	int iNpcIndex;	// 14
	int iBuyCost;	// 18
};

struct CSP_ANS_NPCREPAIR
{
	PBMSG_HEAD2 h;	// C1:80:04
	int iResult;	// 4
	unsigned short wMapSvrNum;	// 8
	int iIndex;	// C
	int iNpcNumber;	// 10
	int iNpcIndex;	// 14
	int iNpcMaxHp;	// 18
	int iNpcHpl;	// 1C
	int iRepairCost;	// 20
};

struct CSP_ANS_NPCUPGRADE
{
	PBMSG_HEAD2 h;	// C1:80:05
	int iResult;	// 4
	unsigned short wMapSvrNum;	// 8
	int iIndex;	// C
	int iNpcNumber;	// 10
	int iNpcIndex;	// 14
	int iNpcUpType;	// 18
	int iNpcUpValue;	// 1C
	int iNpcUpIndex;	// 20
};

struct CSP_ANS_TAXINFO
{
	PBMSG_HEAD2 h;	// C1:80:06
	int iResult;	// 4
	unsigned short wMapSvrNum;	// 8
	int iIndex;	// C
	__int64 i64CastleMoney;	// 10
	int iTaxRateChaos;	// 18
	int iTaxRateStore;	// 1C
	int iTaxHuntZone;	// 20
};

struct CSP_ANS_TAXRATECHANGE
{
	PBMSG_HEAD2 h;	// C1:80:07
	int iResult;	// 4
	unsigned short wMapSvrNum;	// 8
	int iIndex;	// C
	int iTaxKind;	// 10
	int iTaxRate;	// 14
};

struct CSP_ANS_MONEYCHANGE
{
	PBMSG_HEAD2 h;	// C1:80:08
	int iResult;	// 4
	unsigned short wMapSvrNum;	// 8
	int iIndex;	// C
	int iMoneyChanged;	// 10
	__int64 i64CastleMoney;	// 18
};

struct CSP_ANS_SDEDCHANGE
{
	PBMSG_HEAD2 h;	// C1:80:09
	int iResult;	// 4
	unsigned short wMapSvrNum;	// 8
	int iIndex;	// C
	unsigned short wStartYear;	// 10
	unsigned char btStartMonth;	// 12
	unsigned char btStartDay;	// 13
	unsigned short wEndYear;	// 14
	unsigned char btEndMonth;	// 16
	char btEndDay;	// 17
};

struct CSP_ANS_GUILDREGINFO
{
	PBMSG_HEAD2 h;	// C1:80:0A
	int iResult;	// 4
	unsigned short wMapSvrNum;	// 8
	int iIndex;	// C
	char szGuildName[0x8];	// 10
	int iRegMarkCount;	// 18
	unsigned char bIsGiveUp;	// 1C
	unsigned char btRegRank;	// 1D
};

struct CSP_ANS_SIEGEENDCHANGE
{
	PBMSG_HEAD2 h;	// C1:80:0B
	int iResult;	// 4
	unsigned short wMapSvrNum;	// 8
	int bIsSiegeEnded;	// C
};

struct CSP_ANS_CASTLEOWNERCHANGE
{
	PBMSG_HEAD2 h;	// C1:80:0C
	int iResult;	// 4
	unsigned short wMapSvrNum;	// 8
	int bIsCastleOccupied;	// C
	char szOwnerGuildName[0x8];	// 10
};

struct CSP_ANS_REGATTACKGUILD
{
	PBMSG_HEAD2 h;	// C1:80:0D
	int iResult;	// 4
	unsigned short wMapSvrNum;	// 8
	int iIndex;	// C
	char szEnemyGuildName[0x8];	// 10
};

struct CSP_ANS_CASTLESIEGEEND
{
	PBMSG_HEAD2 h;	// C1:80:0E
	int iResult;	// 4
	unsigned short wMapSvrNum;	// 8
};

struct CSP_ANS_GUILDREGMARK
{
	PBMSG_HEAD2 h;	// C1:80:10
	int iResult;	// 4
	unsigned short wMapSvrNum;	// 8
	int iIndex;	// C
	char szGuildName[0x8];	// 10
	int iItemPos;	// 18
	int iRegMarkCount;	// 1C
};

struct CSP_ANS_GUILDRESETMARK
{
	PBMSG_HEAD2 h;	// C1:80:11
	int iResult;	// 4
	unsigned short wMapSvrNum;	// 8
	int iIndex;	// C
	char szGuildName[0x8];	// 10
	int iRegMarkCount;	// 18
};

struct CSP_ANS_GUILDSETGIVEUP
{
	PBMSG_HEAD2 h;	// C1:80:12
	int iResult;	// 4
	unsigned short wMapSvrNum;	// 8
	int iIndex;	// C
	char szGuildName[0x8];	// 10
	int bIsGiveUp;	// 18
	int iRegMarkCount;	// 1C
};

struct CSP_ANS_NPCREMOVE
{
	PBMSG_HEAD2 h;	// C1:80:16
	int iResult;	// 4
	unsigned short wMapSvrNum;	// 8
	int iNpcNumber;	// C
	int iNpcIndex;	// 10
};

struct CSP_ANS_RESETCASTLETAXINFO
{
	PBMSG_HEAD2 h;	// C1:80:19
	int iResult;	// 4
	unsigned short wMapSvrNum;	// 8
};

struct CSP_ANS_RESETSIEGEGUILDINFO
{
	PBMSG_HEAD2 h;	// C1:80:1A
	int iResult;	// 4
	unsigned short wMapSvrNum;	// 8
};

struct CSP_ANS_RESETREGSIEGEINFO
{
	PBMSG_HEAD2 h;	// C1:80:1B
	int iResult;	// 4
	unsigned short wMapSvrNum;	// 8
};

struct CSP_ANS_ALLGUILDREGINFO
{
	struct PWMSG_HEAD h;	// C2:83
	int iResult;	// 4
	unsigned short wMapSvrNum;	// 8
	int iIndex;	// C
	int iCount;	// 10
};

struct CSP_GUILDREGINFO
{
	char szGuildName[0x8];	// 0
	int iRegMarkCount;	// 8
	unsigned char bIsGiveUp;	// C
	unsigned char btRegRank;	// D
};

struct CSP_REQ_NPCSAVEDATA
{
	PWMSG_HEAD h;	// C1:84
	unsigned short wMapSvrNum;	// 4
	int iCount;	// 8
};

struct CSP_NPCSAVEDATA
{
	int iNpcNumber;	// 0
	int iNpcIndex;	// 4
	int iNpcDfLevel;	// 8
	int iNpcRgLevel;	// C
	int iNpcMaxHp;	// 10
	int iNpcHp;	// 14
	unsigned char btNpcX;	// 18
	unsigned char btNpcY;	// 19
	unsigned char btNpcDIR;	// 1A
};

struct CSP_ANS_NPCSAVEDATA
{
	PBMSG_HEAD h;	// C1:84
	int iResult;	// 4
	unsigned short wMapSvrNum;	// 8
};

struct CSP_ANS_CALCREGGUILDLIST
{
	PWMSG_HEAD h;	// C1:85
	int iResult;	// 4
	unsigned short wMapSvrNum;	// 8
	int iCount;	// C
};

struct CSP_CALCREGGUILDLIST
{
	char szGuildName[0x8];	// 0
	int iRegMarkCount;	// 8
	int iGuildMemberCount;	// C
	int iGuildMasterLevel;	// 10
	int iSeqNum;	// 14
};

struct CSP_REQ_CSGUILDUNIONINFO
{
	PWMSG_HEAD h;	// C2:86
	unsigned short wMapSvrNum;	// 4
	int iCount;	// 8
};

struct CSP_CSGUILDUNIONINFO
{
	char szGuildName[0x8];	// 0
	int iCsGuildID;	// 8
};

struct CSP_ANS_CSGUILDUNIONINFO
{
	PWMSG_HEAD h;	// C2:86
	int iResult;	// 4
	unsigned short wMapSvrNum;	// 8
	int iCount;	// C
};

#pragma pack (1)
struct CSP_REQ_CSSAVETOTALGUILDINFO
{
	PWMSG_HEAD h;	// C2:87
	unsigned short wMapSvrNum;	// 4
	int iCount;	// 8
};

struct CSP_CSSAVETOTALGUILDINFO
{
	char szGuildName[0x8];	// 0
	int iCsGuildID;	// 8
	int iGuildInvolved;	// C
	int iGuildScore;
};
#pragma pack ()

struct CSP_ANS_CSSAVETOTALGUILDINFO
{
	PBMSG_HEAD h;	// C1:87
	int iResult;	// 4
	unsigned short wMapSvrNum;	// 8
};

struct CSP_ANS_CSLOADTOTALGUILDINFO
{
	PWMSG_HEAD h;	// C2:88
	int iResult;	// 4
	unsigned short wMapSvrNum;	// 8
	int iCount;	// C
};

struct CSP_CSLOADTOTALGUILDINFO
{
	char szGuildName[0x8];	// 0
	int iCsGuildID;	// 8
	int iGuildInvolved;	// C
	int iGuildScore;
};

struct CSP_REQ_NPCUPDATEDATA
{
	PWMSG_HEAD h;	// C2:89
	unsigned short wMapSvrNum;	// 4
	int iCount;	// 8
};

struct CSP_NPCUPDATEDATA
{
	int iNpcNumber;	// 0
	int iNpcIndex;	// 4
	int iNpcDfLevel;	// 8
	int iNpcRgLevel;	// C
	int iNpcMaxHp;	// 10
	int iNpcHp;	// 14
	unsigned char btNpcX;	// 18
	unsigned char btNpcY;	// 19
	unsigned char btNpcDIR;	// 1A
};

struct CSP_ANS_NPCUPDATEDATA
{
	PBMSG_HEAD h;
	int iResult;
	unsigned short wMapSvrNum;
};


// sizes of the answers of the dump
static_assert(sizeof(CSP_ANS_OWNERGUILDMASTER) == 0x24, "CSP_ANS_OWNERGUILDMASTER size");
static_assert(sizeof(CSP_ANS_NPCBUY) == 0x1C, "CSP_ANS_NPCBUY size");
static_assert(sizeof(CSP_ANS_NPCREPAIR) == 0x24, "CSP_ANS_NPCREPAIR size");
static_assert(sizeof(CSP_ANS_NPCUPGRADE) == 0x24, "CSP_ANS_NPCUPGRADE size");
static_assert(sizeof(CSP_ANS_TAXINFO) == 0x28, "CSP_ANS_TAXINFO size");
static_assert(sizeof(CSP_ANS_TAXRATECHANGE) == 0x18, "CSP_ANS_TAXRATECHANGE size");
static_assert(sizeof(CSP_ANS_MONEYCHANGE) == 0x20, "CSP_ANS_MONEYCHANGE size");
static_assert(sizeof(CSP_ANS_SDEDCHANGE) == 0x18, "CSP_ANS_SDEDCHANGE size");
static_assert(sizeof(CSP_ANS_GUILDREGINFO) == 0x20, "CSP_ANS_GUILDREGINFO size");
static_assert(sizeof(CSP_ANS_SIEGEENDCHANGE) == 0x10, "CSP_ANS_SIEGEENDCHANGE size");
static_assert(sizeof(CSP_ANS_CASTLEOWNERCHANGE) == 0x18, "CSP_ANS_CASTLEOWNERCHANGE size");
static_assert(sizeof(CSP_ANS_REGATTACKGUILD) == 0x18, "CSP_ANS_REGATTACKGUILD size");
static_assert(sizeof(CSP_ANS_CASTLESIEGEEND) == 0xC, "CSP_ANS_CASTLESIEGEEND size");
static_assert(sizeof(CSP_ANS_GUILDREGMARK) == 0x20, "CSP_ANS_GUILDREGMARK size");
static_assert(sizeof(CSP_ANS_GUILDRESETMARK) == 0x1C, "CSP_ANS_GUILDRESETMARK size");
static_assert(sizeof(CSP_ANS_GUILDSETGIVEUP) == 0x20, "CSP_ANS_GUILDSETGIVEUP size");
static_assert(sizeof(CSP_ANS_NPCREMOVE) == 0x14, "CSP_ANS_NPCREMOVE size");
static_assert(sizeof(CSP_ANS_CASTLESTATESYNC) == 0x20, "CSP_ANS_CASTLESTATESYNC size");
static_assert(sizeof(CSP_ANS_RESETCASTLETAXINFO) == 0xC, "CSP_ANS_RESETCASTLETAXINFO size");
static_assert(sizeof(CSP_ANS_RESETSIEGEGUILDINFO) == 0xC, "CSP_ANS_RESETSIEGEGUILDINFO size");
static_assert(sizeof(CSP_ANS_RESETREGSIEGEINFO) == 0xC, "CSP_ANS_RESETREGSIEGEINFO size");
static_assert(sizeof(CSP_ANS_CSINITDATA) == 0x40, "CSP_ANS_CSINITDATA size");
static_assert(sizeof(CSP_CSINITDATA) == 0x1C, "CSP_CSINITDATA size");
static_assert(sizeof(CSP_ANS_ALLGUILDREGINFO) == 0x14, "CSP_ANS_ALLGUILDREGINFO size");
static_assert(sizeof(CSP_GUILDREGINFO) == 0x10, "CSP_GUILDREGINFO size");
static_assert(sizeof(CSP_ANS_NPCSAVEDATA) == 0xC, "CSP_ANS_NPCSAVEDATA size");
static_assert(sizeof(CSP_NPCSAVEDATA) == 0x1C, "CSP_NPCSAVEDATA size");
static_assert(sizeof(CSP_ANS_CALCREGGUILDLIST) == 0x10, "CSP_ANS_CALCREGGUILDLIST size");
static_assert(sizeof(CSP_CALCREGGUILDLIST) == 0x18, "CSP_CALCREGGUILDLIST size");
static_assert(sizeof(CSP_ANS_CSGUILDUNIONINFO) == 0x10, "CSP_ANS_CSGUILDUNIONINFO size");
static_assert(sizeof(CSP_CSGUILDUNIONINFO) == 0xC, "CSP_CSGUILDUNIONINFO size");
static_assert(sizeof(CSP_ANS_CSSAVETOTALGUILDINFO) == 0xC, "CSP_ANS_CSSAVETOTALGUILDINFO size");
static_assert(sizeof(CSP_REQ_CSSAVETOTALGUILDINFO) == 0xA, "CSP_REQ_CSSAVETOTALGUILDINFO size");
static_assert(sizeof(CSP_CSSAVETOTALGUILDINFO) == 0x14, "CSP_CSSAVETOTALGUILDINFO size");
static_assert(sizeof(CSP_ANS_CSLOADTOTALGUILDINFO) == 0x10, "CSP_ANS_CSLOADTOTALGUILDINFO size");
static_assert(sizeof(CSP_CSLOADTOTALGUILDINFO) == 0x14, "CSP_CSLOADTOTALGUILDINFO size");
static_assert(sizeof(CSP_ANS_NPCUPDATEDATA) == 0xC, "CSP_ANS_NPCUPDATEDATA size");
static_assert(sizeof(CSP_NPCUPDATEDATA) == 0x1C, "CSP_NPCUPDATEDATA size");
static_assert(sizeof(CWP_ANS_CRYWOLFSYNC) == 0x28, "CWP_ANS_CRYWOLFSYNC size");
static_assert(sizeof(CWP_ANS_CRYWOLFINFOLOAD) == 0xC, "CWP_ANS_CRYWOLFINFOLOAD size");
static_assert(sizeof(CWP_ANS_CRYWOLFINFOSAVE) == 0x4, "CWP_ANS_CRYWOLFINFOSAVE size");
static_assert(sizeof(PMSG_ANS_VIEW_EC_MN) == 0x1C, "PMSG_ANS_VIEW_EC_MN size");
static_assert(sizeof(PMSG_ANS_REGISTER_EVENTCHIP) == 0x18, "PMSG_ANS_REGISTER_EVENTCHIP size");
static_assert(sizeof(PMSG_ANS_RESET_EVENTCHIP) == 0x14, "PMSG_ANS_RESET_EVENTCHIP size");
static_assert(sizeof(PMSG_ANS_VIEW_STONES) == 0x18, "PMSG_ANS_VIEW_STONES size");
static_assert(sizeof(PMSG_ANS_REGISTER_STONES) == 0x1C, "PMSG_ANS_REGISTER_STONES size");
static_assert(sizeof(PMSG_ANS_DELETE_STONES) == 0x18, "PMSG_ANS_DELETE_STONES size");
static_assert(sizeof(PMSG_ANS_2ANIV_SERIAL) == 0x18, "PMSG_ANS_2ANIV_SERIAL size");
static_assert(sizeof(PMSG_ANS_REG_CC_OFFLINE_GIFT) == 0x5C, "PMSG_ANS_REG_CC_OFFLINE_GIFT size");
static_assert(sizeof(PMSG_ANS_REG_DL_OFFLINE_GIFT) == 0x5C, "PMSG_ANS_REG_DL_OFFLINE_GIFT size");
static_assert(sizeof(PMSG_ANS_REG_HT_OFFLINE_GIFT) == 0x5C, "PMSG_ANS_REG_HT_OFFLINE_GIFT size");
static_assert(sizeof(PMSG_ANS_LUCKYCOIN) == 0x18, "PMSG_ANS_LUCKYCOIN size");
static_assert(sizeof(PMSG_ANS_REG_LUCKYCOIN) == 0x1C, "PMSG_ANS_REG_LUCKYCOIN size");
static_assert(sizeof(PMSG_ANS_SANTACHECK) == 0x1C, "PMSG_ANS_SANTACHECK size");
static_assert(sizeof(PMSG_ANS_SANTAGIFT) == 0x1C, "PMSG_ANS_SANTAGIFT size");

// ---------------------------------------------------------------------------------------------
// Warehouse object of the dump (140261220 = m_DSProtocol + 0x1A4880, no RTTI in S22)
// ---------------------------------------------------------------------------------------------
class CWarehouseUserData
{
public:

	CWarehouseUserData();		// 14000EAC0
	~CWarehouseUserData();		// 14000EB00

	void Init();				// 14000EB30

	void AddUserData(char * szAccountID);	// 14000EBD0

	int SwitchWarehouse(char * szAccountID, int WarehouseID);	// 14000ED50
	void SetChangeEnableState(char * szAccountID, int State);	// 14000ECE0
	void SetWarehouseOpenState(char * szAccountID, bool bState);	// 14000EF00

	int GetWarehouseID(char * szAccountID);			// 14000EE40
	bool GetWarehouseOpenState(char * szAccountID);	// 14000EEB0

	void GDReqSwitchWarehouse(int aIndex, PMSG_REQ_SWITCHWARE * aRecv);		// 14000EF60 head 0x03
	void DGGetWarehouseList(int aIndex, SDHP_GETWAREHOUSEDB * aRecv);		// 14000F040 head 0x08
	void GDSetWarehouseList(int aIndex, SDHP_GETWAREHOUSEDB_SAVE * aRecv);	// 14000F540 head 0x09
	void GDSetWarehouseMoney(int aIndex, SDHP_WAREHOUSEMONEY_SAVE * aRecv);	// 14000F720 head 0x12

private:
	std::vector<USERWAREHOUSE_DATA> m_vtWarehouseData;	// +0x00
	CRITICAL_SECTION m_WareDataCriti;					// +0x18
	CQuery m_WareDB;									// +0x40 CharacterDB
};

#define MAX_CS_GUILDLIST 100
#define MAX_CS_NPC 200

#include "DSprotocol2.h"

class CDataServerProtocol
{
public:

	CDataServerProtocol();				// 14000F7C0 (58 CQuery members from +0x08)
	virtual ~CDataServerProtocol();
	BOOL Init();						// 14000FE10
	void ProtocolCore(int aIndex, BYTE HeadCode, LPBYTE aRecv, int iSize);	// 1400118E0 (called by giocp.cpp)

	// 140009970: serials of the items of a db item buffer (skips empty slots, serial 0 and -1)
	static void GetItemSerialList(LPBYTE lpItems, int iSize, std::vector<UINT64> & vSerials);

private:

	void DataServerLogin(int aIndex, SDHP_DS_SERVERINFO * lpMsg);					// 140013B90 head 0x00
	void DGSendSiegeMasterAccount(int aIndex);										// 140025210
	void JGPGetCharList(int aIndex, SDHP_GETCHARLIST * aRecv);						// 140013D40 head 0x01
	void GDReqClassDefData(int aIndex);												// 140021540 head 0x02
	void JGCharacterCreateRequest(int aIndex, SDHP_CREATECHAR * aRecv);				// 140015320 head 0x04
	void JGCharDelRequest(int aIndex, SDHP_CHARDELETE * aRecv);						// 140015810 head 0x05
	void JGGetCharacterInfo(int aIndex, SDHP_DBCHARINFOREQUEST * aRecv);			// 140016030 head 0x06
	void GJSetCharacterInfo(int aIndex, SDHP_DBCHAR_INFOSAVE * aRecv);				// 140017270 head 0x07
	void GDReqCharacterSlotOrder(int aIndex, SDHP_CHARACTER_SLOT_ORDER * aRecv);	// 140015DD0 head 0x10
	void GDUserItemSave(int aIndex, SDHP_DBCHAR_ITEMSAVE * aRecv);					// 1400177C0 head 0x11
	void GDReqMineModifyUPTUserInfo(int aIndex, SDHP_REQ_MINESYSTEM_UPT_USERINFO * aRecv);				// 1400212D0 head 0x4C:00
	void GDReqMineCheckIsUPTWhenUserConnect(int aIndex, SDHP_REQ_LOAD_MINESYSTEM_UPT_USERINFO * aRecv);	// 140021390 head 0x4C:01
	void ItemSerialCreateRecv(int aIndex, SDHP_ITEMCREATE * aRecv);					// 140017A10 head 0x52
	void DGRecvPetItemInfo(int aIndex, SDHP_REQUEST_PETITEM_INFO * aRecv);			// 140017CA0 head 0x56
	void GDSavePetItemInfo(int aIndex, SDHP_SAVE_PETITEM_INFO * aRecv);				// 140017F40 head 0x57
	void DGOptionDataRecv(int aIndex, SDHP_SKILLKEYDATA * aRecv);					// 140018030 head 0x60
	void GDReqRestoreInventoryLoad(int aIndex, SDHP_REQ_RESTORE_INVENTORY * aRecv);	// 1400217B0 head 0x6F:00
	void GDReqRestoreInventorySave(int aIndex, SDHP_REQ_RESTORE_INVENTORY * aRecv);	// 140021880 head 0x6F:01
	void GS_DGAnsCastleInitData(int aIndex,CSP_REQ_CSINITDATA * aRecv);
	void GS_DGAnsOwnerGuildMaster(int aIndex,CSP_REQ_OWNERGUILDMASTER * aRecv);
	void GS_DGAnsCastleNpcBuy(int aIndex,CSP_REQ_NPCBUY * aRecv);
	void GS_DGAnsCastleNpcRepair(int aIndex,CSP_REQ_NPCREPAIR * aRecv);
	void GS_DGAnsCastleNpcUpgrade(int aIndex,CSP_REQ_NPCUPGRADE * aRecv);
	void GS_DGAnsTaxInfo(int aIndex,CSP_REQ_TAXINFO * aRecv);
	void GS_DGAnsTaxRateChange(int aIndex,CSP_REQ_TAXRATECHANGE * aRecv);
	void GS_DGAnsCastleMoneyChange(int aIndex,CSP_REQ_MONEYCHANGE * aRecv);
	void GS_DGAnsSiegeDateChange(int aIndex,CSP_REQ_SDEDCHANGE * aRecv);
	void GS_DGAnsGuildMarkRegInfo(int aIndex,CSP_REQ_GUILDREGINFO * aRecv);
	void GS_DGAnsSiegeEndedChange(int aIndex,CSP_REQ_SIEGEENDCHANGE * aRecv);
	void GS_DGAnsCastleOwnerChange(int aIndex,CSP_REQ_CASTLEOWNERCHANGE * aRecv);
	void GS_DGAnsRegAttackGuild(int aIndex,CSP_REQ_REGATTACKGUILD * aRecv);
	void GS_DGAnsRestartCastleState(int aIndex,CSP_REQ_CASTLESIEGEEND * aRecv);
	void GS_DGAnsMapSvrMsgMultiCast(int aIndex,CSP_REQ_MAPSVRMULTICAST * aRecv);
	void GS_DGAnsRegGuildMark(int aIndex,CSP_REQ_GUILDREGMARK * aRecv);
	void GS_DGAnsGuildMarkReset(int aIndex,CSP_REQ_GUILDRESETMARK * aRecv);
	void GS_DGAnsGuildSetGiveUp(int aIndex,CSP_REQ_GUILDSETGIVEUP * aRecv);
	void GS_DGAnsNpcRemove(int aIndex,CSP_REQ_NPCREMOVE * aRecv);
	void GS_DGAnsCastleStateSync(int aIndex,CSP_REQ_CASTLESTATESYNC * aRecv);
	void GS_DGAnsCastleTributeMoney(int aIndex,CSP_REQ_CASTLETRIBUTEMONEY * aRecv);
	void GS_DGAnsResetCastleTaxInfo(int aIndex,CSP_REQ_RESETCASTLETAXINFO * aRecv);
	void GS_DGAnsResetSiegeGuildInfo(int aIndex,CSP_REQ_RESETSIEGEGUILDINFO * aRecv);
	void GS_DGAnsResetRegSiegeInfo(int aIndex,CSP_REQ_RESETREGSIEGEINFO * aRecv);
	void GS_DGAnsAllGuildMarkRegInfo(int aIndex,CSP_REQ_ALLGUILDREGINFO * aRecv);
	void GS_DGAnsFirstCreateNPC(int aIndex,CSP_REQ_NPCSAVEDATA * aRecv);
	void GS_DGAnsCalcRegGuildList(int aIndex,CSP_REQ_CALCREGGUILDLIST * aRecv);
	void GS_DGAnsCsGulidUnionInfo(int aIndex,CSP_REQ_CSGUILDUNIONINFO * aRecv);
	void GS_DGAnsCsSaveTotalGuildInfo(int aIndex,CSP_REQ_CSSAVETOTALGUILDINFO * aRecv);
	void GS_DGAnsCsLoadTotalGuildInfo(int aIndex,CSP_REQ_CSLOADTOTALGUILDINFO * aRecv);
	void GS_DGAnsCastleNpcUpdate(int aIndex,CSP_REQ_NPCUPDATEDATA * aRecv);
	void DGAnsCrywolfSync(int aIndex,CWP_REQ_CRYWOLFSYNC * aRecv);					// 14001A330 head 0xB0
	void DGAnsCrywolfInfoLoad(int aIndex,CWP_REQ_CRYWOLFINFOLOAD * aRecv);			// 14001A410 head 0xB1
	void DGAnsCrywolfInfoSave(int aIndex,CWP_REQ_CRYWOLFINFOSAVE * aRecv);			// 14001A4D0 head 0xB2
	void DGAnsPeriodItemExInsert(int aIndex,PMSG_REQ_PERIODITEMEX_INSERT * aRecv);	// 14001A550 head 0xD0:01
	void DGAnsPeriodItemExDelete(int aIndex,PMSG_REQ_PERIODITEMEX_DELETE * aRecv);	// 14001A6D0 head 0xD0:02
	void DGAnsPeriodItemExSelect(int aIndex,PMSG_REQ_PERIODITEMEX_SELECT * aRecv);	// 14001A7A0 head 0xD0:03
	void GDReqLuckyItemSelect(int aIndex, PMSG_REQ_LUCKYITEM_SELECT* lpMsg);		// 14001F3F0 head 0xD0:20
	void GDReqLuckyItemInsert(int aIndex, PMSG_REQ_LUCKYITEM_INSERT* lpMsg);		// 14001F290 head 0xD0:22
	void GDReqLuckyItemDelete(int aIndex, PMSG_REQ_LUCKYITEM_DELETE* lpMsg);		// 14001F3A0 head 0xD0:23
	void GDReqLuckyItemInsert2nd(int aIndex, PMSG_REQ_LUCKYITEM_INSERT_2ND* lpMsg);	// 14001F2F0 head 0xD0:24
	void ReqInGameShopPoint(int aIndex, ISHOP_REQ_POINT *aRecv);					// 14001B490 head 0xD1
	void ReqInGameShopItemList(int aIndex, ISHOP_REQ_ITEMLIST *aRecv);				// 14001AB30 head 0xD2
	void ReqInGameShopCharacterCardBuy(int aIndex, ISHOP_CHARCARD_BUY *aRecv);		// 14001AD70 head 0xD4
	void ReqInGameShopItemBuy(int aIndex, ISHOP_ITEM_BUY *aRecv);					// 14001AE50 head 0xD5
	void ReqInGameShopItemGift(int aIndex, ISHOP_ITEM_GIFT *aRecv);					// 14001B060 head 0xD6
	void ReqInGameShopAddPoint(int aIndex, ISHOP_POINT_ADD *aRecv);					// 14001B5E0 head 0xD7:00
	void ReqInGameShopDecPoint(int aIndex, ISHOP_POINT_ADD *aRecv);					// 14001B620 head 0xD7:01
	void ReqInGameShopPackageBuy(int aIndex, LPBYTE aRecv);							// 14001B660 head 0xD8:01
	void ReqInGameShopPackageGift(int aIndex, LPBYTE aRecv);						// 14001B890 head 0xD8:02
	void ReqInGameShopItemUse(int aIndex, ISHOP_ITEM_USE *aRecv);					// 14001B330 head 0xD9
	void ReqSetExpandedWarehouse(int aIndex, SDHP_EXPANDEDWAREHOUSE_SET *aRecv);	// 14001D190 head 0xDA
	void ReqInGameShopItemDelete(int aIndex, ISHOP_ITEM_DELETE *aRecv);				// 14001BB70 head 0xDB
	void ReqInGameShopItemRollbackUse(int aIndex, ISHOP_ITEM_ROLLBACK *aRecv);		// 14001BBB0 head 0xDC
	void ReqMuHelperDataLoad(int aIndex, MUBOT_DATA *aRecv);						// 14001BEF0 head 0xAE
	void ReqMuHelperDataSave(int aIndex, MUBOT_DATA *aRecv);						// 14001C060 head 0xAF
	void ReqMuHelperPlusDataLoad(int aIndex, MUBOT_DATA *aRecv);					// 14001C110 head 0xBE
	void ReqMuHelperPlusDataSave(int aIndex, MUBOT_DATA *aRecv);					// 14001C280 head 0xBF
	void EGAnsEventChipInfo(int aIndex,PMSG_REQ_VIEW_EC_MN * lpMsg);				// 14001C330 head 0xCE:01
	void EGAnsRegEventChipInfo(int aIndex,PMSG_REQ_REGISTER_EVENTCHIP * lpMsg);		// 14001C460 head 0xCE:02
	void EGAnsResetEventChip(int aIndex,PMSG_REQ_RESET_EVENTCHIP * lpMsg);			// 14001C570 head 0xCE:04
	void EGAnsEventStoneInfo(int aIndex,PMSG_REQ_VIEW_EC_MN * lpMsg);				// 14001C620 head 0xCE:05
	void EGAnsRegEventStoneInfo(int aIndex,PMSG_REQ_REGISTER_STONES * lpMsg);		// 14001C740 head 0xCE:06
	void EGAnsDeleteStones(int aIndex,PMSG_REQ_DELETE_STONES * lpMsg);				// 14001C850 head 0xCE:07
	void EGAns2AnivRegSerial(int aIndex,PMSG_REQ_2ANIV_SERIAL * lpMsg);				// 14001C9A0 head 0xCE:08
	void EGAnsResetStoneInfo(int aIndex,PMSG_REQ_RESET_EVENTCHIP * lpMsg);			// 14001CB60 head 0xCE:09
	void EGAnsRegCCOfflineGift(int aIndex,PMSG_REQ_REG_CC_OFFLINE_GIFT * lpMsg);	// 14001CC00 head 0xCE:15
	void EGAnsRegDLOfflineGift(int aIndex,PMSG_REQ_REG_DL_OFFLINE_GIFT * lpMsg);	// 14001CD30 head 0xCE:16
	void EGAnsRegHTOfflineGift(int aIndex,PMSG_REQ_REG_HT_OFFLINE_GIFT * lpMsg);	// 14001CE60 head 0xCE:17
	void EGAnsRegLuckyCoin(int aIndex,PMSG_REQ_REGISTER_LUCKYCOIN * lpMsg);			// 14001D080 head 0xCE:18
	void EGAnsLuckyCoinInfo(int aIndex,PMSG_REQ_LUCKYCOIN * lpMsg);					// 14001CF90 head 0xCE:19
	void EGReqSantaCheck(int aIndex, PMSG_REQ_SANTACHECK * aRecv);					// 14001D1D0 head 0xCE:20
	void EGReqSantaGift(int aIndex, PMSG_REQ_SANTAGIFT * aRecv);					// 14001D2C0 head 0xCE:21
	void DGMoveOtherServer(int aIndex, SDHP_CHARACTER_TRANSFER * aRecv);			// 140018200 head 0xCF

public:
	// CQuery members of the dump (index = (offset - 0x08) / 0x7400). DS-A2 declares its own in DSprotocol2.inl,
	// DS-B owns the queries of the heads new in S22.
	CQuery m_CharDB;		// [0]  +0x00008 CharacterDB (shared with DS-A2)
	CQuery m_AccDB;			// [1]  +0x07408 AccountDB (shared with DS-A2)
	CQuery m_GSDB;			// [2]  +0x0E808 GameServerInfo / DefaultClassType
	CQuery m_PetDB;			// [3]  +0x15C08 T_PetItem_Info
	CQuery m_CastleDB;		// [4]  +0x1D008 castle siege (shared with DS-A2)
	CQuery m_CrywolfDB;		// [5]  +0x24408 crywolf
	CQuery m_EventDB;		// [7]  +0x32C08 EventDB (events CE:05.., DA)
	CQuery m_ItemShopDB;	// [8]  +0x3A008 cash shop
	CQuery m_PeriodItemDB;	// [9]  +0x41408 period items (shared with DS-A2)
	CQuery m_CharMiscDB;	// [10] +0x48808 misc, CE:01..04 (shared with DS-A2)
	CQuery m_LuckyItemDB;	// [13] +0x5E408 lucky items
	CQuery m_MineDB;		// [16] +0x74008 mine system
	CQuery m_OptionDataDB;	// [20] +0x91008 OptionData
	CQuery m_ReBuyDB;		// [21] +0x98408 restore inventory
	CQuery m_BattleCoreDB;	// [23] +0xA6C08 battle core (shared with DS-A2)
	CQuery m_MuHelperDB;	// [26] +0xBC808 MuHelper / MuHelperPlus
	CQuery m_ConfigDB;		// [31] +0xE0C08 IGC_Config db_version
	CQuery m_ItemShopLogDB;	// [35] +0xFDC08 T_InGameShop_Log

	CWarehouseUserData m_WareUserData;	// +0x1A4880 (dump object 140261220)

	int m_iConnectionCount;	// +0x1ABCC0
	int m_iItemCount;		// +0x1ABCC4 GameServerInfo.ItemCount
	char m_szDBVersion[50];	// +0x1ABCC8 IGC_Config db_version

#include "DSprotocol2.inl"
};

extern CDataServerProtocol m_DSProtocol;	// 1400BC9A0

#endif // !defined(AFX_DSPROTOCOL_H__2BBE1FF8_64DE_46AC_8344_13E7059DCBE3__INCLUDED_)
