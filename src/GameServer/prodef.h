//////////////////////////////////////////////////////////////////////
// prodef.h
// ------------------------------
// Decompiled by Deathway
// Date : 2007-03-09
// ------------------------------
#ifndef PRODEF_H
#define PRODEF_H

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#ifndef MAX_ACCOUNT_LEN
	#define MAX_ACCOUNT_LEN	10
	#define MAX_GUILD_LEN	8
#endif

// PACKET HEAD DEFINITIONS

#define JS_ONLY_VIP_MEMBERS		0x02
#define JS_BAD_CLIENT_VERSION	0x06


#define MAX_CHAT_LEN 90

#define SET_NUMBERH(x) ( (BYTE)((DWORD)(x)>>(DWORD)8) )
#define SET_NUMBERL(x) ( (BYTE)((DWORD)(x) & 0xFF) )

#define SET_NUMBERHW(x) ( (WORD)((DWORD)(x)>>(DWORD)16) )
#define SET_NUMBERLW(x) ( (WORD)((DWORD)(x) & 0xFFFF) )

#define SET_NUMBERHDW(x) ( (DWORD)((__int64)(x)>>(__int64)64) )
#define SET_NUMBERLDW(x) ( (DWORD)((__int64)(x) & 0xFFFFFFFF) )

#define MAKE_NUMBERW(x,y)  ( (WORD)(((BYTE)((y)&0xFF)) |   ((BYTE)((x)&0xFF)<<8 ))  )
#define MAKE_NUMBERDW(x,y) ( (DWORD)(((WORD)((y)&0xFFFF)) | ((WORD)((x)&0xFFFF)<<16))  )
#define MAKEQWORD(a,b) ((__int64)( ((__int64) ((DWORD) (a))) << 32 | ((DWORD) (b))))

#define LODWORD(l)   ((DWORD)(l))
#define HIDWORD(l)   ((DWORD)(((__int64)(l) >> 32) & 0xFFFFFFFF))

/* ------------------------------------------------*
 * ::::::::::::::::::::::::::::::::::::::::::::::::*
 * :::::::::::Packet Head Definitions::::::::::::::*
 * ::::::::::::::::::::::::::::::::::::::::::::::::*
 * ------------------------------------------------*/

// PRIMITIVE HEADS
typedef struct _PHEADB	// Packet Head Byte Normal / Extended [C1:C3]
{
	unsigned char uPacketType;
	unsigned char uSize;
	unsigned char uHead;

} PHEADB, PHEADBE, *LPHEADB, *LPHEADBE; 



// ADVANCE DEVIRVATED
struct PBMSG_HEAD	// Packet - Byte Type
{
public:
	void set ( LPBYTE lpBuf, BYTE head, BYTE size)	// line : 18
	{
		lpBuf[0] = 0xC1;
		lpBuf[1] = size;
		lpBuf[2] = head;
	};	// line : 22

	void setE ( LPBYTE lpBuf, BYTE head, BYTE size)	// line : 25
	{
		lpBuf[0] = 0xC3;
		lpBuf[1] = size;
		lpBuf[2] = head;
	};	// line : 29

	BYTE c;
	BYTE size;
	BYTE headcode;
};


struct PWMSG_HEAD	// Packet - Word Type
{
public:

	void set( LPBYTE lpBuf, BYTE head, int size)
	{
		lpBuf[0] = 0xC2;
		lpBuf[1] = SET_NUMBERH(size);
		lpBuf[2] = SET_NUMBERL(size);
		lpBuf[3] = head;
	};

	void setE( LPBYTE lpBuf, BYTE head, int size)	// line : 49
	{
		lpBuf[0] = 0xC4;
		lpBuf[1] = SET_NUMBERH(size);
		lpBuf[2] = SET_NUMBERL(size);
		lpBuf[3] = head;
	};

	BYTE c;
	BYTE sizeH;
	BYTE sizeL;
	BYTE headcode;
};


struct PBMSG_HEAD2	// Packet - Byte Type
{

public:

	void set( LPBYTE lpBuf, BYTE head, BYTE sub, BYTE size)
	{
		lpBuf[0] = 0xC1;
		lpBuf[1] = size;
		lpBuf[2] = head;
		lpBuf[3] = sub;
	};

	BYTE c;
	BYTE size;
	BYTE headcode;
	BYTE subcode;
};


struct PWMSG_HEAD2
{

public:

	void set(LPBYTE lpBuf, BYTE head, BYTE sub, int size)
	{
		lpBuf[0] = 0xC2;
		lpBuf[1] = SET_NUMBERH(size);
		lpBuf[2] = SET_NUMBERL(size);
		lpBuf[3] = head;
		lpBuf[4] = sub;
	}

	BYTE c;
	BYTE sizeH;
	BYTE sizeL;
	BYTE headcode;
	BYTE subcode;
};



struct PMSG_DEFAULT2
{
	PBMSG_HEAD h;
	BYTE subcode;
};

struct PWMSG_DEFAULT2
{
	PWMSG_HEAD h;
	BYTE subcode;
};

struct PMSG_DEFRESULT
{
	PBMSG_HEAD h;
	BYTE result;	// 3
};

/* * * * * * * * * * * * * * * * * * * * * 
 *	Mu JoinServer Login
 *	Direction : GameServer -> JoinServer
 *				GameServer -> DataServer
 *				GameServer -> ExDataServer
 *  Code : 0xC1
 *	HeadCode : 0x00
 */
struct SDHP_SERVERINFO
{
	struct PBMSG_HEAD h;
	unsigned char Type;
	unsigned short Port;
	char ServerName[50];
	unsigned short ServerCode;	// 38
	unsigned char ServerVIP;	// 3A
	unsigned short MaxHWIDUseCount;	// 3C
	unsigned char unk3E[8];
	unsigned char btMuHelperPlus;	// 46 - ExDataServer login: CMuHelperPlus enabled (dump 1403D5550)
	unsigned char unk47;
	int ServerType;	// 48 - SERVER_NORMAL / CASTLE / ARCA / MARKET / BATTLECORE (DataServer dump 140013B90)
	int PlayMode;	// 4C - DataServer: 1 = DefaultClassType_ManualPlay, 2 = DefaultClassType_SpeedServer
};

static_assert(sizeof(SDHP_SERVERINFO) == 80, "SDHP_SERVERINFO must be 80 bytes");

// S22 login to the ExDataServer (dump 1403D54C0) and to the JoinServer (dump 14063DC40): 0xE8 bytes, the server
// info followed by a 0x98-byte block (license data, zero in both senders of the dump)
struct SDHP_SERVERINFO_EX
{
	SDHP_SERVERINFO Info;	// 0
	unsigned char btLicense[0x98];	// 0x50
};

static_assert(sizeof(SDHP_SERVERINFO_EX) == 0xE8, "SDHP_SERVERINFO_EX must be 0xE8 bytes");


/* ------------------------------------------------*
 * ::::::::::::::::::::::::::::::::::::::::::::::::*
 * :::::::GameServer Protocol Packets::::::::::::::*
 * ::::::::::::::::::::::::::::::::::::::::::::::::*
 * ------------------------------------------------*/



/*
 *	Mu Server Login Result
 *	Result of Login of JoinServer, DataServer, ExDb
 *	ItemCount Only Used on DataServer
 *	Direction : XXServer -> GameServer
 *  Code : 0xC1
 *	HeadCode : 0x00
 *
 *	Recv - 16:30:45[DATA_SERVER][8] : (0xc1 0x08 0x00 0x01 0xbb 0x0b 0x00 0x00 )
 *	Recv - 14:19:51[ExDATASERVER][8]: (0xc1 0x08 0x00 0x01 0x64 0x02 0x00 0x00 )
 *	Recv - 14:19:51[JOINSERVER][8]	: (0xc1 0x08 0x00 0x01 0x34 0xc0 0x34 0x0d )
 */
struct SDHP_RESULT
{
	struct PBMSG_HEAD h;
	unsigned char Result;
	unsigned long ItemCount;
	int CharacterDeleteMaxLevel;	// 8 - DataServer [DataServer] CharacterDeleteMaxLevel
	unsigned char unk0C[16];
};













#endif

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

