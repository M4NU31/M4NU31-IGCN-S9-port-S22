//////////////////////////////////////////////////////////////////////
// DSProtocol.h
// ------------------------------
// Decompiled by Deathway
// Date : 2007-05-09
// ------------------------------
#ifndef DSPROTOCOL_H
#define DSPROTOCOL_H

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "prodef.h"
#include "user.h"
#include "ArcaBattle.h"
#include "DevilSquareFinal.h"

/* * * * * * * * * * * * * * * * * * * * * 
 *	Mu Char List Count Packet
 *	Direction : DataServer -> GameServer
 *  Code : 0xC2
 *	HeadCode : 0x01
 *	BASE PACKET - Complete with SDHP_CHARLIST
 */
#pragma pack (1)
struct SDHP_CHARLISTCOUNT
{
	PWMSG_HEAD h;
	short Number;	// 4
	BYTE Count;	// 6
	BYTE unk7;
	int DbNumber;	// 8
	int SecurityCode;	// C - AccountCharacter.SecCode
	int LockCode;	// 10 - AccountCharacter.ILC
	WORD EnableCharacterCreate;	// 14 - enabled classes mask (CLASS_CREATE_*)
	char AccountId[10];	// 16
	BYTE unk20;
	BYTE MoveCnt;	// 21
	BYTE WhExpansion;	// 22
	BYTE CreateLimitPerDay;	// 23 - DataServer [DataServer] CharacterCreateLimitPerDay
	BYTE CreateCountUsed;	// 24 - AccountCharacter.CharacterCreateCountUsed (reset each day)
	BYTE unk25[3];
};

struct SDHP_CHARLIST
{
	BYTE Index;	// 0
	char Name[11];	// 1
	char UnityBFRealName[12];	// C
	WORD ServerCodeOfHomeWorld;	// 18
	WORD Level;	// 1A - cLevel + mLevel
	BYTE Class;	// 1C
	BYTE CtlCode;	// 1D
	BYTE SIC;	// 1E - inventory preview present
	BYTE dbInventory[48];	// 1F - 12 slots x 4 bytes (type, level/opt, exc, ancient)
	BYTE btGuildStatus;	// 4F
	DWORD Resets;	// 50
	BYTE PK_Level;	// 54
	BYTE WingCoreType;	// 55
	BYTE WingCoreLevel;	// 56
	BYTE unk57;
};
#pragma pack ()


// GS -> client selection list: 13 bytes plus Count * 42 bytes. Count is 0..10.
#pragma pack (1)
struct PMSG_CHARLISTCOUNT
{
	PWMSG_HEAD2 h;		// C2:41:04
	BYTE AccountIdByte5;	// Sixth account-ID byte copied at 1403B3ECC; no client use identified.
	BYTE MaxClass;		// low byte of the enabled classes mask
	BYTE MoveCnt;
	BYTE Count;
	BYTE Count2;		// same value as Count
	BYTE WhExpansion;
	BYTE CreateLimitPerDay;
	BYTE CreateCountUsed;
};

struct PMSG_CHARLIST_ENABLE_CREATION
{
	PBMSG_HEAD2 h;		// C1:FA:DE (was DE/00)
	WORD EnableClass;
};
#pragma pack ()

struct PMSG_CHARLIST
{
	BYTE Index;			// 0
	char Name[10];		// 1
	WORD Level;			// C
	BYTE CtlCode;		// E
	BYTE Class;			// F
	WORD ChangeUp;		// 10
	BYTE CharSet[19];	// 12..24: appearance, wing level, final byte 0xFF (sub_1403B3E3F).
	BYTE btGuildStatus;	// 25
	BYTE btPkLevel;		// 26
	BYTE PartyStatus;	// 27, zero in T4; consumed by the character-selection client.
	BYTE WingCoreType;	// 28
	BYTE WingCoreLevel;	// 29
};



// GS -> DataServer account selection request. The reserved byte is zero.
struct SDHP_GETCHARLIST
{
	PBMSG_HEAD h;	// C1:01
	char Id[10];	// 3
	short Number;	// E
	int IsUnityBattleFieldServer;
};

// GS -> DataServer selected character, shared by direct login and map-server auth.
// Exactly 28 bytes. AccountID/Name allow 10 characters plus NUL; Number is at 0x1A.
struct SDHP_DBCHARINFOREQUEST
{
	PBMSG_HEAD h; // C1:06
	char AccountID[11];
	char Name[11];
	BYTE Reserved19;
	short Number;
};

struct SDHP_CREATECHARRESULT
{
	PBMSG_HEAD h;
	unsigned char Result;	// 3
	short Number;	// 4
	char AccountId[11];	// 6
	char Name[11];	// 10
	BYTE Pos;	// 1A
	BYTE ClassSkin;	// 1B
	BYTE Equipment[24];	// 1C
	WORD Level;	// 34
};


struct SDHP_CHARDELETERESULT
{
	PBMSG_HEAD h;
	unsigned char Result;	// 3
	short Number;	// 4
	char AccountID[11];	// 6
};


// DataServer dump 140016030: C2 06, 10264 bytes
#pragma pack (1)
struct SDHP_DBCHAR_INFORESULT
{
	PWMSG_HEAD h;
	unsigned char result;	// 4
	BYTE unk5;
	short Number;	// 6
	char AccountID[11];	// 8
	char Name[11];	// 13
	BYTE Class;	// 1E
	BYTE unk1F;
	short Level;	// 20
	short mLevel;	// 22
	int LevelUpPoint;	// 24
	int mlPoint;	// 28
	BYTE unk2C[4];
	UINT64 Exp;	// 30
	UINT64 NextExp;	// 38
	UINT64 mlExp;	// 40
	UINT64 mlNextExp;	// 48
	int Money;	// 50
	WORD Str;	// 54
	WORD Dex;	// 56
	WORD Vit;	// 58
	WORD Energy;	// 5A
	DWORD Life;	// 5C
	DWORD MaxLife;	// 60
	DWORD Mana;	// 64
	DWORD MaxMana;	// 68
	BYTE dbInventory[7648];	// 6C
	BYTE dbMagicList[2250];	// 1E4C
	WORD MapNumber;	// 2716
	BYTE MapX;	// 2718
	BYTE MapY;	// 2719
	BYTE Dir;	// 271A
	BYTE unk271B;
	int PkCount;	// 271C
	int PkLevel;	// 2720
	int PkTime;	// 2724
	BYTE CtlCode;	// 2728
	BYTE unk2729[3];
	DWORD GmCode;	// 272C - T_GMSystem.AuthorityMask
	WORD GmExpDays;	// 2730
	BYTE AccountCtlCode;	// 2732
	BYTE dbQuest[100];	// 2733
	BYTE unk2797;
	WORD Leadership;	// 2798
	WORD ChatLitmitTime;	// 279A
	int resets;	// 279C
	char MarryName[11];	// 27A0
	char Married;	// 27AB
	char InventoryExpansion;	// 27AC
	char WarehouseExpansion;	// 27AD
	BYTE unk27AE[2];
	int WinDuels;	// 27B0
	int LoseDuels;	// 27B4
	int Ruud;	// 27B8
	BYTE OpenHuntingLog;	// 27BC
	BYTE unk27BD[3];
	INT64 ChatBlockTime;	// 27C0
	DWORD PenaltyMask;	// 27C8
	int StatGP;	// 27CC
	int StatCoin;	// 27D0
	int i4thSkillPoint;	// 27D4
	WORD AddStrength;	// 27D8
	WORD AddDexterity;	// 27DA
	WORD AddVitality;	// 27DC
	WORD AddEnergy;	// 27DE
	WORD AddLeadership;	// 27E0
	BYTE unk27E2[2];
	int FruitAddPoint;	// 27E4
	int FruitDecPoint;	// 27E8
	int GrandResets;	// 27EC
	int DbNumber;	// 27F0 - Character.id
	int MonStat;	// 27F4
	int PCR;	// 27F8
	int LVLB;	// 27FC
	int Age;	// 2800
	int CJL;	// 2804
	BYTE StarterInventory;	// 2808 - Character.SIC
	BYTE WingCoreType;	// 2809
	BYTE WingCoreLevel;	// 280A
	BYTE GiantMountType;	// 280B
	BYTE GiantMountWear;	// 280C
	BYTE unk280D[3];
	INT64 LastFreePotionUseTime;	// 2810
};
#pragma pack ()

static_assert(sizeof(SDHP_DBCHAR_INFORESULT) == 10264, "SDHP_DBCHAR_INFORESULT must be 10264 bytes");

/* * * * * * * * * * * * * * * * * * * * * 
 *	Mu Get Character Info Packet
 *	Direction : GameServer -> Client
 *  Code     : 0xC3
 *	HeadCode : 0xF3
 *	SubCode  : 0x03
 */
// S22 layout - dump JGGetCharacterInfo 1403B44D0 (C3 41/08, 160 bytes)
struct PMSG_CHARMAPJOINRESULT
{
	PBMSG_HEAD2 h;	// C3:41:08
	BYTE MapX;	// 4
	BYTE MapY;	// 5
	WORD MapNumber;	// 6
	BYTE Dir;	// 8
	BYTE ExpHHH; //
	BYTE ExpHHL; //
	BYTE ExpHLH; //
	BYTE ExpHLL; //
	BYTE ExpLHH; //
	BYTE ExpLHL; //
	BYTE ExpLLH; //
	BYTE ExpLLL; //
	BYTE NextExpHHH; //
	BYTE NextExpHHL; //
	BYTE NextExpHLH; //
	BYTE NextExpHLL; //
	BYTE NextExpLHH; //
	BYTE NextExpLHL; //
	BYTE NextExpLLH; //
	BYTE NextExpLLL; //
	WORD LevelUpPoint;	// 1A
	WORD Str;	// 1C
	WORD Dex;	// 1E
	WORD Vit;	// 20
	WORD Energy;	// 22
	WORD Life;	// 24
	WORD MaxLife;	// 26
	WORD Mana;	// 28
	WORD MaxMana;	// 2A
	WORD wShield;	// 2C
	WORD wMaxShield;	// 2E
	WORD BP;	// 30
	WORD MaxBP;	// 32
	int Money;	// 34
	BYTE PkLevel;	// 38
	BYTE CtlCode;	// 39
	short AddPoint;	// 3A
	short MaxAddPoint;	// 3C
	WORD Leadership;	// 3E
	WORD wMinusPoint;	// 40
	WORD wMaxMinusPoint;	// 42
	WORD InvExpansion;	// 44
	int Ruud; // 48
	int Flags; // 4C - 2 * (giant mount grade & 0x1F) | 0x80 riding (PlayerData+85269 / +85270)
	int IGCLife; // 50
	int IGCMaxLife; // 54
	int IGCMana; // 58
	int IGCMaxMana; // 5C
	int IGCShield; // 60
	int IGCMaxShield; // 64
	int IGCBP; // 68
	int IGCMaxBP; // 6C
	DWORD AttackKey; // 70 - first key of CGAttack, also kept in the object (+0x1120, gObjCheckAttackKey)
	UINT64 Exp; // 78
	UINT64 NextExp; // 80
	WORD Level; // 88
	UINT64 PrevLevelExp; // 90 - gLevelExperience[Level-1], 0 for master level users
	int LevelUpPoint32; // 98
	int Unknown156; // 9C
};

/* * * * * * * * * * * * * * * * * * * * * 
 *	Mu Warehouse DB Save Packet
 *	Direction : GameServer -> DataServer [0x09]
 *	            DataServer -> GameServer [0x08]
 *  Code      : 0xC2
 *	HeadCode  : 0x08, 0x09
 */
struct SDHP_GETWAREHOUSEDB_SAVE
{
	PWMSG_HEAD h;
	char AccountID[11];	// 4
	short aIndex;	// E
	int Money;	// 10
	BYTE dbItems[7680];	// 14
	short pw;	// 796
	BYTE WarehouseID;
	BYTE CloseWindow;
};


struct SDHP_GETWAREHOUSEDB_RESULT
{
	PBMSG_HEAD h;
	char AccountID[11];	// 3
	short aIndex;	// E
	BYTE WarehouseID;
};


/* * * * * * * * * * * * * * * * * * * * *
 *	Item Serial Create Packet
 *	Direction : GameServer <-> DataServer
 *	Code      : 0xC2
 *	HeadCode  : 0x52 - request 448 bytes (dump 1403B7980), answer = request + serial (DataServer dump 140017A10)
 *	Pet items use the same packet with PetItem = 1 (the 9.5 head 0x55 is gone)
 */
#pragma pack (1)
struct SDHP_ITEMCREATE
{
	PWMSG_HEAD h;	// C2:52
	int aIndex;	// 4
	WORD MapNumber;	// 8 [255:inventory/chaos box], [254:pet chaos box], [235:Mu_2nd_Aniv], [236:CashShop]
	BYTE x;	// A
	BYTE y;	// B
	int Type;	// C
	BYTE Level;	// 10
	BYTE unk11;
	WORD Dur;	// 12
	BYTE Op1;	// 14
	BYTE Op2;	// 15
	BYTE Op3;	// 16
	BYTE unk17;
	int lootindex;	// 18
	BYTE NewOption;	// 1C
	BYTE SetOption;	// 1D
	BYTE ItemOptionEx;	// 1E - CItem::Convert ItemEffectEx of the Gremory Case answer (dump 1403B80F0 case 232)
	BYTE unk1F;
	INT64 lDuration;	// 20
	BYTE SocketOption[5];	// 28
	BYTE MainAttribute;	// 2D
	BYTE OptSlot[3];	// 2E - 0xFF = empty
	BYTE unk31;	// 31 - 0xFF; target position of ITEMCREATE_INVENTORY_POS (dump 1403BE9F9 / 1403BEAC9), echoed by the DataServer
	BYTE btHarmonyType[3];	// 32 - HarmonyOptionRenewal options (CItem+288/292/296), read back by the Gremory case 232 (dump 1403B8BDA)
	BYTE btPad35;
	WORD wHarmonyValue[3];	// 36 - their values (CItem+290/294/298)
	BYTE PetItem;	// 3C - DataServer inserts T_PetItem_Info
	BYTE unk3D[3];
	int iDropID;	// 40 - CharacterItemDrop DropID of the map item (dump CMapItem +736) / Moss Merchant section, -1 none
	BYTE ExtData[360];	// 44 - 10 x 36 bytes (CItem::m_ExtendedOption)
	BYTE btExtOptionCount;	// 1AC - CItem::m_btExtendedOptionCount, copied with ExtData (364 bytes)
	BYTE unk1AD[3];
	BYTE ExtFlag;	// 1B0 - DataServer links ExtSerial to the new serial when not 0
	BYTE unk1B1[7];
	INT64 ExtSerial;	// 1B8
};

#pragma pack (1)
struct SDHP_REQ_CHARACTER_NAME_CHANGE	// C1 16, 44 bytes (dump 140622970, DataServer 140017850 IGC_ChangeCharacterName)
{
	PBMSG_HEAD h;
	BYTE btPad;
	int iIndex;	// 4
	char szAccountID[MAX_ACCOUNT_LEN + 1];	// 8
	char szOldName[MAX_ACCOUNT_LEN + 1];	// 19
	char szNewName[MAX_ACCOUNT_LEN + 1];	// 30
	BYTE btPad2[3];
};

struct SDHP_ANS_CHARACTER_NAME_CHANGE	// C1 16 (DataServer -> GameServer, dump 1403C61B0)
{
	PBMSG_HEAD h;
	BYTE btPad;
	int iIndex;	// 4
	char szAccountID[MAX_ACCOUNT_LEN + 1];	// 8
	char szOldName[MAX_ACCOUNT_LEN + 1];	// 19
	char szNewName[MAX_ACCOUNT_LEN + 1];	// 30
	BYTE btResult;	// 41 - 0 ok
};

struct PMSG_ANS_CHARACTER_NAME_CHANGE	// C1 41:14, 25 bytes
{
	PBMSG_HEAD2 h;
	char szOldName[MAX_ACCOUNT_LEN];	// 4
	char szNewName[MAX_ACCOUNT_LEN];	// 14
	BYTE btResult;	// 24
};
#pragma pack ()

void DGAnsCharacterNameChange(SDHP_ANS_CHARACTER_NAME_CHANGE * lpMsg);

// EE ManualPlayServer weekly play time (GameServer.ini ServerEventType 1, IGC_Get / IGC_Set_ManualPlayServer_PlayTime)
#pragma pack (1)
struct SDHP_REQ_MANUAL_PLAY_TIME_LOAD	// C1 EE:00, 20 bytes (dump 1403CFFC0)
{
	PBMSG_HEAD2 h;
	int iUserIndex;	// 4
	BYTE btValue;	// 8 - JoinServer login result, 0xFF none
	char szAccountID[MAX_ACCOUNT_LEN + 1];	// 9
};

struct SDHP_ANS_MANUAL_PLAY_TIME_LOAD	// C1 EE:00, 40 bytes (dump 1403D0040)
{
	PBMSG_HEAD2 h;
	int iUserIndex;	// 4
	BYTE btValue;	// 8
	char szAccountID[MAX_ACCOUNT_LEN + 1];	// 9
	BYTE btPad14[4];
	INT64 i64PlayTime;	// 18 - seconds played this week
	INT64 i64SaveTime;	// 20 - time() of the last save
};

struct SDHP_REQ_MANUAL_PLAY_TIME_SAVE	// C1 EE:01, 40 bytes (dump 1403D0370)
{
	PBMSG_HEAD2 h;
	int iUserIndex;	// 4
	char szAccountID[MAX_ACCOUNT_LEN + 1];	// 8
	BYTE btPad13[5];
	INT64 i64PlayTime;	// 18
	INT64 i64SaveTime;	// 20
};
#pragma pack ()

static_assert(sizeof(SDHP_REQ_MANUAL_PLAY_TIME_LOAD) == 0x14, "SDHP_REQ_MANUAL_PLAY_TIME_LOAD size");
static_assert(sizeof(SDHP_ANS_MANUAL_PLAY_TIME_LOAD) == 0x28, "SDHP_ANS_MANUAL_PLAY_TIME_LOAD size");
static_assert(sizeof(SDHP_REQ_MANUAL_PLAY_TIME_SAVE) == 0x28, "SDHP_REQ_MANUAL_PLAY_TIME_SAVE size");

void GDReqManualPlayTimeLoad(OBJECTSTRUCT * lpObj, BYTE btValue);
void DGAnsManualPlayTimeLoad(SDHP_ANS_MANUAL_PLAY_TIME_LOAD * lpMsg);
void GDReqManualPlayTimeSave(OBJECTSTRUCT * lpObj);

#define ITEMCREATE_WING_CORE_OUT	203	// dump 1403C0E60: wing core taken out of a core wing (CWingCoreSystem::CGReqCoreOut) to the inventory
#define ITEMCREATE_ITEM_BANK	204	// dump: ItemBank withdraw to the inventory
#define ITEMCREATE_ENCHANT_MIX	205	// dump: EnchantItemMix result
#define ITEMCREATE_STARTER_INVENTORY	206	// dump: StarterInventory item, x = position (0xFF inventory, 0xFE event, 0xFD Muun), y = last item
#define ITEMCREATE_ERRTEL_MASTERY	207	// dump: MasteryErrtelRefine result to the inventory, answer C5:31
#define ITEMCREATE_PENTAGRAM_MASTERY	208	// dump: MasteryPentagramRefine result to the inventory, answer C5:32
#define ITEMCREATE_PET_TRAINER_MIX	209	// dump 1403BEBC0: CPetTrainerMix result to the inventory (pet level 1), ChaosLock released
#define ITEMCREATE_INVENTORY_POS	210	// dump 1403BE892: item at the position SDHP_ITEMCREATE::unk31 (event inventory for KindA 11), answer E8:00
#define ITEMCREATE_MASS_MIX	211	// dump: mass (LQ) chaos mix result to the chaos box, the loot index is the step below
#define ITEMCREATE_EVOMON_REWARD	212	// dump: EvoMon reward box to the event inventory
#define ITEMCREATE_MURUMMY_EVENT_ITEM	215	// dump 1403BD026: MuRummy end reward to the event inventory (no sender in the dump, MuRummy sends 225)
#define ITEMCREATE_SOCKET_INVEN_MIX	216	// dump 1403BCA56: socket / seed sphere inventory mix result (CSocketItemMix 140491260..1404950E0), answer 78:01
#define ITEMCREATE_GREMORY_CASE	232	// dump 140438490: reward withdrawn from the Gremory Case, answer CGremoryCase::DGAnsItemCreate
#define ITEMCREATE_INVENTORY_INSERT	235	// dump 1403B8352: item to the inventory with its period (inventory split 14061DC9F, ability card reduction 140286B64)
#define ITEMCREATE_DARK_TRAINER_BOX	254	// Dark Horse / Dark Raven chaos mixes; the dump's answer has no case for it (item lost)

#define MASS_MIX_CREATE_FIRST	1	// the answer clears the chaos box first
#define MASS_MIX_CREATE_NEXT	2
#define MASS_MIX_CREATE_LAST	3	// the answer commits the inventory and releases ChaosLock
#define MASS_MIX_CREATE_ONLY	4	// first and last

#pragma pack (1)
struct PMSG_ANS_ITEMCREATE_BUNDLE	// C1 E8:02, 5 bytes (dump ItemSerialCreateRecv 204, 1403C0C45): the position of the bundle / ItemBank item
{
	PBMSG_HEAD2 h;
	BYTE btPos;	// 4
};

struct PMSG_ANS_SOCKET_INVEN_MIX	// C1 78:01, 7 bytes (dump ItemSerialCreateRecv 216, 1403BCA56)
{
	PBMSG_HEAD2 h;
	BYTE btResult;	// 4 - 1
	BYTE btPlace;	// 5 - 1 inventory, 2 Gremory Case (inventory full)
	BYTE btPos;	// 6 - inventory position with btPlace 1
};
#pragma pack ()

static_assert(sizeof(PMSG_ANS_ITEMCREATE_BUNDLE) == 5, "PMSG_ANS_ITEMCREATE_BUNDLE must be 5 bytes");
static_assert(sizeof(PMSG_ANS_SOCKET_INVEN_MIX) == 7, "PMSG_ANS_SOCKET_INVEN_MIX must be 7 bytes");

struct SDHP_ITEMCREATERECV : SDHP_ITEMCREATE
{
	UINT64 m_Number;	// 1C0
};
#pragma pack ()

static_assert(sizeof(SDHP_ITEMCREATE) == 448, "SDHP_ITEMCREATE must be 448 bytes");
static_assert(sizeof(SDHP_ITEMCREATERECV) == 456, "SDHP_ITEMCREATERECV must be 456 bytes");

// GameServer -> DataServer C1:60,56 bytes. Name11 includes its terminator; SkillKey contains exactly20 bytes.
// Local correction extends native1403C3640/52 with the seven existing main preferences that original GS40 discarded. Offsets are hexadecimal.
// PlayGuide values remain separate storage; these preferences do not activate PlayGuide. DataServer supplies persisted values/defaults; main performs preference normalization.
struct SDHP_SKILLKEYDATA
{
	PBMSG_HEAD h;	// C1:60
	char Name[11];	// 03
	BYTE SkillKeyBuffer[20];	// 0E
	BYTE GameOption;	// 22
	BYTE QkeyDefine;	// 23
	BYTE WkeyDefine;	// 24
	BYTE EkeyDefine;	// 25
	BYTE ChatWindow;	// 26
	BYTE RkeyDefine;	// 27
	int QWERLevelDefine;	// 28
	BYTE EnableTransformMode;	// 2C
	WORD PlayGuideLv;	// 2E
	BYTE PlayGuideCK;	// 30
	BYTE SwitchModeTime;	// 31: exact received byte; main minutes1..99, default10
	BYTE ScreenRefreshTime;	// 32: exact received byte; main AS value1..99, default3; no inferred unit
	BYTE MenuOrder[5];	// 33..37: exact received indices; main range0..21, default[0,10,11,8,1]
};

// DataServer -> GameServer C1:60,64 bytes. Local paired extension of native60 with the same seven main preferences.
struct SDHP_SKILLKEYDATA_SEND
{
	PBMSG_HEAD h;	// C1:60
	int aIndex;	// 4: current GameServer object index
	char Name[11];	// 8: character identity
	BYTE SkillKeyBuffer[20];	// 13
	BYTE GameOption;	// 27
	BYTE QkeyDefine;	// 28
	BYTE WkeyDefine;	// 29
	BYTE EkeyDefine;	// 2A
	BYTE ChatWindow;	// 2B
	BYTE RkeyDefine;	// 2C
	int QWERLevelDefine;	// 30
	BYTE EnableTransformMode;	// 34
	WORD PlayGuideLv;	// 36
	BYTE PlayGuideCK;	// 38
	BYTE SwitchModeTime;	// 39: persisted minutes; main range1..99, default10
	BYTE ScreenRefreshTime;	// 3A: persisted AS value; main range1..99, default3
	BYTE MenuOrder[5];	// 3B..3F: persisted menu indices; main0..21, default[0,10,11,8,1]
};


struct SDHP_CHARACTER_TRANSFER_RESULT
{
	PBMSG_HEAD h;
	char Account[10];	// 3
	short Number;	// E
	unsigned char Result;	// 10
};

struct GSP_ANS_GENS_JOIN
{
	PBMSG_HEAD2		h;
	char			Result;
	short			aIndex;
	char			Name[11];
	char			GensID;
	char			GensPos;
	int				GensExp;
	int				GensNextExp;
};

struct GSP_ANS_GENS_INFO
{
	PBMSG_HEAD2		h;
	short			aIndex;
	char			Name[11];
	char			GensID;
	char			GensPos;
	int				GensExp;
	int				GensNextExp;
	short			GensRank;
	bool			GensReward;
};

struct GSP_ANS_GENS_QUIT
{
	PBMSG_HEAD2		h;
	short			aIndex;
	char			Name[11];
	char			Result;
};

struct GSP_ANS_GENS_RANK
{
	PBMSG_HEAD2		h;
	short			aIndex;
	char			Name[11];
	short			GensID;
	char			Result;
	short			Rank;
	char			LeadingGens;
};

struct ISHOP_REQ_ITEMLIST
{
	PBMSG_HEAD2		h;
	short			aIndex;
	BYTE			InvType;
	BYTE			InvNum;
	char			AccountID[11];
};

struct ISHOP_ANS_ITEMLIST
{
	PWMSG_HEAD2		h;
	short			aIndex;
	BYTE			InvType;
	BYTE			InvNum;
	char			AccountID[11];
	int				Result;
	int				Count;
};

#define ISHOP_MESSAGE_LEN		41	// S22 gift message (GS dump 1403C7216, DS dump 14001B060)
#define ISHOP_BUY_EXTRA_LEN		51	// D5 text (GS dump 1403C6F71: 50 characters + NUL, from the ItemInfo record +0x29)
#define ISHOP_GIFT_EXTRA_LEN	52	// D6 / D8 text (GS dump 1403C723A, DS_ISHOP_EXTRA_LEN)

#pragma pack (1)
struct ISHOP_ITEMLIST	// 0x4C bytes (GS dump 140313810 steps 0x4C, DS dump 14001AB30)
{
	int				UniqueCode;	// 0x00
	int				AuthCode;	// 0x04
	int				UniqueID1;	// 0x08
	int				UniqueID2;	// 0x0C
	int				UniqueID3;	// 0x10
	BYTE			InventoryType;	// 0x14
	char			GiftName[11];	// 0x15
	char			Message[ISHOP_MESSAGE_LEN];	// 0x20
	BYTE			btPad73[3];	// 0x49
};

struct ISHOP_ITEM_BUY	// C2 D5, 0x58 bytes (dump 1403C6F10, DS dump 14001AE50)
{
	PWMSG_HEAD		h;	// 0x00
	short			aIndex;	// 0x04
	char			AccountID[11];	// 0x06
	BYTE			btPad17[3];	// 0x11
	int				ID1;	// 0x14 always 673 (0x2A1)
	int				ID2;	// 0x18
	int				ID3;	// 0x1C
	int				Price;	// 0x20
	BYTE			CoinType;	// 0x24 0 WCoin, else GoblinPoint
	char			szExtra[ISHOP_BUY_EXTRA_LEN];	// 0x25 last "%s" of WZ_IBS_AddItem
};
#pragma pack ()
static_assert(sizeof(ISHOP_ITEMLIST) == 0x4C, "ISHOP_ITEMLIST must be 0x4C bytes");
static_assert(sizeof(ISHOP_ITEM_BUY) == 0x58, "ISHOP_ITEM_BUY must be 0x58 bytes");

struct ISHOP_ITEM_BUYANS
{
	PBMSG_HEAD		h;
	short			aIndex;
	char			AccountID[11];
	BYTE			Result;
	int				ID1;
	int				ID2;
	int				ID3;
};

struct ISHOP_ITEM_USE
{
	PBMSG_HEAD		h;
	short			aIndex;
	char			AccountID[11];
	int				UniqueCode;
	int				AuthCode;
};

struct ISHOP_ITEM_USEANS
{
	PBMSG_HEAD		h;
	short			aIndex;
	char			AccountID[11];
	BYTE			Result;
	int				UniqueCode;
	int				AuthCode;
	int				ID1;
	int				ID2;
	int				ID3;
};

struct ISHOP_REQ_POINT
{
	PBMSG_HEAD		h;
	short			aIndex;
	char			AccountID[11];
};

#pragma pack (1)
struct ISHOP_ANS_POINT	// C1 D1, 0x1C bytes (dump 1403C6B30, DS dump 14001B490)
{
	PBMSG_HEAD		h;	// 0x00
	BYTE			btPad3;
	short			aIndex;	// 0x04
	char			AccountID[11];	// 0x06
	BYTE			Result;	// 0x11 (not set by the DS)
	BYTE			btPad18[2];	// 0x12
	int				WCoin;	// 0x14 (negative -> 0)
	int				GoblinPoint;	// 0x18 (negative -> 0)
};
#pragma pack ()
static_assert(sizeof(ISHOP_ANS_POINT) == 0x1C, "ISHOP_ANS_POINT must be 0x1C bytes");

#pragma pack (1)
struct ISHOP_POINT_ADD	// C1 D7:00 add (dump 1403C6BB0, WZ_IBS_AddCoin) / D7:01 deduct (1403C6DB0, WZ_IBS_DecCoin), 0x18 bytes
{
	PBMSG_HEAD2		h;	// 0x00
	short			aIndex;	// 0x04
	char			AccountID[11];	// 0x06
	BYTE			Type;	// 0x11 - 0 WCoin, 1 Goblin Point
	BYTE			btPad18[2];	// 0x12
	float			Coin;	// 0x14
};
#pragma pack ()
static_assert(sizeof(ISHOP_POINT_ADD) == 0x18, "ISHOP_POINT_ADD must be 0x18 bytes");

#pragma pack (1)
struct ISHOP_ITEM_GIFT	// C2 D6, 0x98 bytes (dump 1403C7120, DS dump 14001B060)
{
	PWMSG_HEAD		h;	// 0x00
	short			aIndex;	// 0x04
	char			AccountID[11];	// 0x06
	BYTE			btPad17[3];	// 0x11
	int				ID1;	// 0x14 always 673 (0x2A1)
	int				ID2;	// 0x18
	int				ID3;	// 0x1C
	int				Price;	// 0x20
	BYTE			CoinType;	// 0x24
	char			Name[11];	// 0x25
	char			TargetName[11];	// 0x30
	char			Message[ISHOP_MESSAGE_LEN];	// 0x3B
	char			szExtra[ISHOP_GIFT_EXTRA_LEN];	// 0x64 last "%s" of WZ_IBS_AddGift
};
#pragma pack ()
static_assert(sizeof(ISHOP_ITEM_GIFT) == 0x98, "ISHOP_ITEM_GIFT must be 0x98 bytes");

struct ISHOP_ITEM_GIFTANS
{
	PBMSG_HEAD		h;
	short			aIndex;
	char			AccountID[11];
	BYTE			Result;
	int				ID1;
	int				ID2;
	int				ID3;
};

struct ISHOP_ITEM_DELETE
{
	PBMSG_HEAD		h;
	char			AccountID[11];
	int				UniqueCode;
	int				AuthCode;
};

struct ISHOP_ITEM_ROLLBACK
{
	PBMSG_HEAD		h;
	char			AccountID[11];
	int				UniqueCode;
	int				AuthCode;
};

// chat block list (DataServer sub_140023C20 / sub_140023D30, table IGC_BlockChat)
#pragma pack (1)
struct SDHP_REQ_CHAT_BLOCK_LOAD	// C1 6E:00, 20 bytes (dump 1403CB2A0)
{
	PBMSG_HEAD2 h;	// C1:6E:00 GS -> DS
	int aIndex;	// 4
	char Name[MAX_ACCOUNT_LEN + 1];	// 8
	BYTE unk13;
};

struct SDHP_ANS_CHAT_BLOCK_LOAD	// C2 6E:00, 244 bytes
{
	PWMSG_HEAD2 h;	// C2:6E:00 DS -> GS
	BYTE unk5[3];
	int aIndex;	// 8
	char Name[MAX_ACCOUNT_LEN + 1];	// C
	BYTE btCount;	// 17
	char BlockName[MAX_CHAT_BLOCK][MAX_ACCOUNT_LEN + 1];	// 18
};

struct SDHP_REQ_CHAT_BLOCK_SAVE	// C2 6E:01, 237 bytes (dump 1403CB770)
{
	PWMSG_HEAD2 h;	// C2:6E:01 GS -> DS
	char Name[MAX_ACCOUNT_LEN + 1];	// 5
	BYTE btCount;	// 10
	char BlockName[MAX_CHAT_BLOCK][MAX_ACCOUNT_LEN + 1];	// 11
};
#pragma pack ()

// MuHelper data, DataServer C2:AE load (dump 14001BEF0) / C2:AF save (dump 14001C060), Character.MuHelperData
#pragma pack (1)
struct MUBOT_DATA
{
	PWMSG_HEAD		h;
	int				aIndex;	// 4
	char			AccountID[11];	// 8
	char			Name[11];	// 13
	BYTE			btUnk;	// 1E - forwarded to the client
	BYTE			MuBotData[MUBOT_DATA_SIZE];	// 1F
	BYTE			unk21F;
};
#pragma pack ()

static_assert(sizeof(MUBOT_DATA) == 544, "MUBOT_DATA must be 544 bytes");

#pragma pack (1)
struct BAN_REQ_USER	// GD 0xFA, 15 bytes (dump 1403C7430, DS dump 14001D3B0): UPDATE Character SET CtlCode WHERE Name
{
	PBMSG_HEAD h;	// 0
	char Name[MAX_ACCOUNT_LEN+1];	// 3
	BYTE CtlCode;	// 0x0E
};
#pragma pack ()
static_assert(sizeof(BAN_REQ_USER) == 15, "BAN_REQ_USER must be 15 bytes");

// C3 subheads of the DataServer S22 that the 9.5 did not have (GS dump 1403B20F0, DS dump ProtocolCoreC3)
#pragma pack (1)
struct SDHP_SIEGE_MASTER_ACCOUNT	// C1 C3:05 DS -> GS, 15 bytes (DS dump 140025210, sent at the GameServer login)
{
	PBMSG_HEAD2 h;	// 0
	char AccountID[MAX_ACCOUNT_LEN + 1];	// 4 account of the master of the castle owner guild
};

struct SDHP_PK_CLEAR_COOLDOWN	// C1 C3:30 GS -> DS save (dump 1403CD890), DS -> GS load after the character info (dump 1403CD930), 0x18 bytes
{
	PBMSG_HEAD2 h;	// 0
	int iUnk04;	// 4
	int iIndex;	// 8 save: Character.id, load: user index
	BYTE btPad0C[4];	// 0x0C
	__int64 i64Epoch;	// 0x10 IGC_PkClearCooldown.epoch
};

struct SDHP_VALUE_LIMIT	// C1 C3:42 DS -> GS load after the character info (dump 1403CDB70), C3:43 GS -> DS save (dump 1403CDC80), 0x14 bytes
{
	PBMSG_HEAD2 h;	// 0
	int iUserIndex;	// 4
	int iKind;	// 8 always 1
	int iCharacterId;	// 0x0C
	int iValue;	// 0x10 IGC_ValueLimit.value
};

struct SDHP_DIVORCE	// C1 C3:60 offline divorce (dump 1403CE0D0), C3:61 GS -> DS -> C3:62 to the map server group (dump 14050D9C0 / 1403CE150), 15 bytes
{
	PBMSG_HEAD2 h;	// 0
	char szName[MAX_ACCOUNT_LEN + 1];	// 4
};

struct SDHP_REQ_RESET_INFO	// C1 C3:90 GS -> DS, 12 bytes (dump 140478FE0)
{
	PBMSG_HEAD2 h;	// 0
	int iUserIndex;	// 4
	int iCharacterId;	// 8
};

struct SDHP_ANS_RESET_INFO	// C1 C3:90 DS -> GS, 16 bytes (dump 140479090, DS dump 140028740 EXEC IGC_ResetInfoLoad)
{
	PBMSG_HEAD2 h;	// 0
	int iUserIndex;	// 4
	int iCharacterId;	// 8
	int iResetsToday;	// 0x0C
};

struct SDHP_RESET_INFO_SAVE	// C1 C3:91 save (12 bytes, dump 140479110), C3:92 reset (8 bytes, dump 140479210)
{
	PBMSG_HEAD2 h;	// 0
	int iCharacterId;	// 4
	int iValue;	// 8 resets of today (C3:91 only)
};
#pragma pack ()
static_assert(sizeof(SDHP_SIEGE_MASTER_ACCOUNT) == 15, "SDHP_SIEGE_MASTER_ACCOUNT must be 15 bytes");
static_assert(sizeof(SDHP_PK_CLEAR_COOLDOWN) == 0x18, "SDHP_PK_CLEAR_COOLDOWN must be 0x18 bytes");
static_assert(sizeof(SDHP_VALUE_LIMIT) == 0x14, "SDHP_VALUE_LIMIT must be 0x14 bytes");
static_assert(sizeof(SDHP_DIVORCE) == 15, "SDHP_DIVORCE must be 15 bytes");
static_assert(sizeof(SDHP_REQ_RESET_INFO) == 12, "SDHP_REQ_RESET_INFO must be 12 bytes");
static_assert(sizeof(SDHP_ANS_RESET_INFO) == 16, "SDHP_ANS_RESET_INFO must be 16 bytes");
static_assert(sizeof(SDHP_RESET_INFO_SAVE) == 12, "SDHP_RESET_INFO_SAVE must be 12 bytes");

struct ISHOP_VIP_BUY
{
	PBMSG_HEAD		h;
	char			AccountID[11];
	WORD			Type;	// WORD in S22 (dump 14063FBD0, JoinServer 0xD3)
	int				Days;
};

struct ISHOP_CHARCARD_BUY
{
	PBMSG_HEAD		h;
	char			AccountID[11];
	BYTE			Type;
};

struct ISHOP_ITEM_BUY_PACKAGE
{
	PWMSG_HEAD2		h;
	short			aIndex;
	char			AccountID[11];
	int				Price;
	BYTE			CoinType;
	WORD			Count;
};

// C2 D8:01 / D8:02 (DS dump 14001B660 / 14001B890): no D8 sender was found in the GS dump, layouts of the DS dump
#pragma pack (1)
struct ISHOP_ITEM_GIFT_PACKAGE	// C2 D8:02, 0x5C bytes + Count * ISHOP_ITEM_PACKAGE
{
	PWMSG_HEAD2		h;	// 0x00
	BYTE			btPad5;
	short			aIndex;	// 0x06
	char			AccountID[11];	// 0x08
	BYTE			btPad19;
	int				Price;	// 0x14
	BYTE			CoinType;	// 0x18
	char			Name[11];	// 0x19
	char			TargetName[11];	// 0x24
	char			Message[ISHOP_MESSAGE_LEN];	// 0x2F
	WORD			Count;	// 0x58
	BYTE			btPad90[2];	// 0x5A
};

struct ISHOP_ITEM_PACKAGE	// 0x40 bytes
{
	int				ID1;	// 0x00
	int				ID2;	// 0x04
	int				ID3;	// 0x08
	char			szExtra[ISHOP_GIFT_EXTRA_LEN];	// 0x0C
};
#pragma pack ()
static_assert(sizeof(ISHOP_ITEM_BUY_PACKAGE) == 0x1C, "ISHOP_ITEM_BUY_PACKAGE must be 0x1C bytes");
static_assert(sizeof(ISHOP_ITEM_GIFT_PACKAGE) == 0x5C, "ISHOP_ITEM_GIFT_PACKAGE must be 0x5C bytes");
static_assert(sizeof(ISHOP_ITEM_PACKAGE) == 0x40, "ISHOP_ITEM_PACKAGE must be 0x40 bytes");

struct PMSG_ANS_WARESAVE
{
	PBMSG_HEAD		h;
	int				iIndex;
	BYTE			Result;
	BYTE			CloseWindow;
};

// C1:FB:00 SecCode / C1:FB:01 ILC (DataServer dump 14001D3E0 / 14001D450)
struct SECLOCK_REQ_SAVE
{
	PBMSG_HEAD2		h;
	char			AccountID[11];	// 4
	int				Code;	// 10
};

typedef struct 
{
	PBMSG_HEAD h;
	unsigned short ServerCode;
	char CharName[MAX_ACCOUNT_LEN+1];
}SDHP_DELETE_TEMPUSERINFO,* LPSDHP_DELETE_TEMPUSERINFO;

struct SDHP_DELETE_TEMPUSERINFO_RESULT 
{
	PBMSG_HEAD h;
	char CharName[MAX_ACCOUNT_LEN+1];
};

extern void(*ItemSerialCreateSend)(int aIndex, WORD MapNumber, BYTE x, BYTE y, int type, BYTE level, BYTE dur, BYTE Op1, BYTE Op2, BYTE Op3, int LootIndex, BYTE NewOption, BYTE SetOption, time_t lDuration, BYTE *SocketOption, BYTE MainAttribute);


// C1:FE:10 - DataServer dump 14001D6B0 (C_PlayerKiller_Info), GameServer dump 1403C7870
struct DS_SAVE_PLAYERKILLER
{
	PBMSG_HEAD2		h;
	char Victim[11];	// 4
	char Killer[11];	// F
	BYTE ServerType;	// 1A
	BYTE unk1B;
	WORD ServerCode;	// 1C
	WORD MapNumber;	// 1E
};

struct _tagPMSG_ANS_ARCA_BATTLE_GUILD_JOIN_DS
{
	PBMSG_HEAD2 h;
	BYTE btResult;
	WORD wNumber;
};

struct _tagPMSG_ANS_ARCA_BATTLE_JOIN
{
	PBMSG_HEAD2 h;
	char btResult;
};

struct _tagPMSG_REQ_ARCA_BATTLE_GUILD_JOIN_DS
{
	PBMSG_HEAD2 h;
	char szGuildMaster[11];
	char szGuildName[9];
	DWORD dwGuild;
	WORD wNumber;
};

struct _tagPMSG_ANS_ARCA_BATTLE_GUILD_MEMBER_JOIN_DS
{
	PBMSG_HEAD2 h;
	char btResult;
	WORD wNumber;
};

struct _tagPMSG_ANS_ARCA_BATTLE_ENTER_DS
{
	PBMSG_HEAD2 h;
	char btResult;
	BYTE btEnterSeq;
	WORD wNumber;
};

struct _tagPMSG_ANS_AB_PROC_STATE_DS
{
	PBMSG_HEAD2 h;
	BYTE btProcState;
};

struct _stGuildUnderMember
{
	BYTE btGuildMemberCnt;
	char szGuildNames[9];
};

/* 5188 */
struct _tagPMSG_ANS_AB_JOIN_MEMBER_UNDER_DS
{
	PBMSG_HEAD2 h;
	BYTE btGuildCnt;
	_stGuildUnderMember GuildMemberCnt[6];
};

struct _tagPMSG_ANS_AB_JOIN_MEMBER_UNDER
{
	PBMSG_HEAD2 h;
	char btMinGuildMember;
	char btGuildMemberCnt;
};

struct _tagPMSG_REQ_ARCA_BATTLE_GUILD_MEMBER_JOIN_DS
{
	PBMSG_HEAD2 h;
	char szCharName[11];
	char szGuildName[9];
	unsigned int dwGuild;
	WORD wNumber;
};

struct _tagPMSG_REQ_ARCA_BATTLE_ENTER_DS
{
	PBMSG_HEAD2 h;
	char szCharName[11];
	BYTE btEnterSeq;
	WORD wNumber;
};

// C1:F1:00 (DataServer dump 1400203A0)
struct SDHP_REQ_DBMUUN_INVEN_LOAD
{
	PBMSG_HEAD2 h;
	char Name[11];	// 4
	WORD aIndex;	// 10
};

struct SDHP_ANS_CCF_INFO_NOTIFY
{
	PBMSG_HEAD2 h;
	int nMin;
	int nType;
};

struct SDHP_ANS_CCF_GETPERMISSION
{
	PBMSG_HEAD2 h;
	int nResult;
	int nIndex;
};

struct SDHP_REQ_SET_CCF_WINNER_INFO
{
	PBMSG_HEAD2 h;
	char UBFName[MAX_ACCOUNT_LEN + 1];
	BYTE btCCFType;
	BYTE btRewardType;
};

struct _tagPMSG_REQ_SAVE_CHAOSCASTLE_KILLPOINT_UBF
{
	_tagPMSG_REQ_SAVE_CHAOSCASTLE_KILLPOINT_UBF()
	{
		memset(this->szCharName, 0x00, sizeof(this->szCharName));
		this->nPoint = 0;
	}

	PBMSG_HEAD2 h;
	char szCharName[MAX_ACCOUNT_LEN+1];
	int nPoint;
	int nIndex;
	int nCastleIndex;
};

struct SDHP_ANS_KILLPOINT_RESULT_CC_UBF
{
	PBMSG_HEAD2 h;
	int nIndex;
	int nResult;
	int nCurrentPoint;
	int nTotalPoint;
};

// C2:F1:00 (DataServer dump 1400203A0, 3304 bytes)
#pragma pack (1)
struct _tagSDHP_ANS_DBMUUN_INVEN_LOAD
{
	PWMSG_HEAD2 h;
	BYTE dbItems[MUUN_INVENTORY_SIZE * MAX_DBITEM_INFO];	// 5
	BYTE unkCE5;
	WORD aIndex;	// CE6
};

// C2:F1:01 (DataServer dump 140020560, 3312 bytes)
struct _tagSDHP_REQ_DBMUUN_INVEN_SAVE
{
	PWMSG_HEAD2 h;
	char Name[11];	// 5
	BYTE dbInventory[MUUN_INVENTORY_SIZE * MAX_DBITEM_INFO];	// 10
};
#pragma pack ()

static_assert(sizeof(_tagSDHP_ANS_DBMUUN_INVEN_LOAD) == 3304, "_tagSDHP_ANS_DBMUUN_INVEN_LOAD must be 3304 bytes");
static_assert(sizeof(_tagSDHP_REQ_DBMUUN_INVEN_SAVE) == 3312, "_tagSDHP_REQ_DBMUUN_INVEN_SAVE must be 3312 bytes");

// Muun periods (table IGC_Muun_Period) and conditions (table IGC_Muun_ConditionInfo)
#pragma pack (1)
// C1:F1:02 GS->DS, EXEC IGC_MuunPeriodSelect (GS dump 1405572F0, DataServer dump 1400205F0)
// C1:F1:03 GS->DS, EXEC IGC_MuunConditionInfoGetLoad (GS dump 1405578E0, DataServer dump 140020890)
struct SDHP_REQ_MUUN_INFO_LOAD
{
	PBMSG_HEAD2 h;
	char Name[MAX_ACCOUNT_LEN + 1];	// 4
	BYTE btPad;	// 15
	WORD aIndex;	// 16
};

// C2:F1:02 DS->GS, header of btCount SDHP_MUUN_PERIOD_INFO (GS dump 140557380)
struct SDHP_ANS_MUUN_PERIOD_INFO_SELECT
{
	PWMSG_HEAD2 h;
	BYTE btResult;	// 5: 0 query failed
	WORD aIndex;	// 6
	BYTE btCount;	// 8: at most MUUN_INVENTORY_SIZE
	BYTE btPad;	// 9
};

struct SDHP_MUUN_PERIOD_INFO
{
	WORD wItemType;	// 0
	BYTE btPad[6];	// 2
	UINT64 Serial;	// 8
	INT64 lExpireDate;	// 16: ExpireDateConvert (time_t)
};

// C1:F1:03 DS->GS (GS dump 140557AC0); ConditionType 0xFF unused slot
struct SDHP_MUUN_CONDITION_INFO
{
	BYTE btConditionType;	// 0
	BYTE btSlotIndex;	// 1
	WORD wValue;	// 2
};

struct SDHP_ANS_MUUN_CONDITION_INFO_LOAD
{
	PBMSG_HEAD2 h;
	WORD aIndex;	// 4
	SDHP_MUUN_CONDITION_INFO Info[MAX_MUUN_EFFECT_LIST];	// 6
};

// C1:F1:04 GS->DS, EXEC IGC_MuunConditionInfoSetSave per entry (GS dump 140557970, DataServer dump 140020820)
struct SDHP_REQ_MUUN_CONDITION_INFO_SAVE
{
	PBMSG_HEAD2 h;
	char Name[MAX_ACCOUNT_LEN + 1];	// 4
	BYTE btPad;	// 15
	SDHP_MUUN_CONDITION_INFO Info[MAX_MUUN_EFFECT_LIST];	// 16
};

// C1:F1:06 GS->DS, EXEC IGC_MuunPeriodInsert (GS dump 140557E50, DataServer dump 140020780)
struct SDHP_REQ_MUUN_PERIOD_INFO_INSERT
{
	PBMSG_HEAD2 h;
	WORD aIndex;	// 4
	char Name[MAX_ACCOUNT_LEN + 1];	// 6
	BYTE btPad1;	// 17
	WORD wItemType;	// 18
	BYTE btPad2[4];	// 20
	UINT64 Serial;	// 24
	DWORD dwItemDuration;	// 32: seconds, ExpireDate = GETDATE() + duration
	BYTE btPad3[4];	// 36
	INT64 lExpireDate;	// 40: ExpireDateConvert (time_t)
};

// C1:F1:07 GS->DS, EXEC IGC_MuunPeriodUpdate (GS dump 140557F10, DataServer dump 1400207D0)
struct SDHP_REQ_MUUN_PERIOD_INFO_UPDATE
{
	PBMSG_HEAD2 h;
	char Name[MAX_ACCOUNT_LEN + 1];	// 4
	BYTE btPad1;	// 15
	WORD aIndex;	// 16
	WORD wItemType;	// 18
	BYTE btPad2[4];	// 20
	UINT64 Serial;	// 24
	BYTE btUsedInfo;	// 32: 1 expired (no longer returned by IGC_MuunPeriodSelect)
	BYTE btPad3[7];	// 33
};
#pragma pack ()

static_assert(sizeof(SDHP_REQ_MUUN_INFO_LOAD) == 18, "SDHP_REQ_MUUN_INFO_LOAD must be 18 bytes");
static_assert(sizeof(SDHP_ANS_MUUN_PERIOD_INFO_SELECT) == 10, "SDHP_ANS_MUUN_PERIOD_INFO_SELECT must be 10 bytes");
static_assert(sizeof(SDHP_MUUN_PERIOD_INFO) == 24, "SDHP_MUUN_PERIOD_INFO must be 24 bytes");
static_assert(sizeof(SDHP_ANS_MUUN_CONDITION_INFO_LOAD) == 18, "SDHP_ANS_MUUN_CONDITION_INFO_LOAD must be 18 bytes");
static_assert(sizeof(SDHP_REQ_MUUN_CONDITION_INFO_SAVE) == 28, "SDHP_REQ_MUUN_CONDITION_INFO_SAVE must be 28 bytes");
static_assert(sizeof(SDHP_REQ_MUUN_PERIOD_INFO_INSERT) == 48, "SDHP_REQ_MUUN_PERIOD_INFO_INSERT must be 48 bytes");
static_assert(sizeof(SDHP_REQ_MUUN_PERIOD_INFO_UPDATE) == 40, "SDHP_REQ_MUUN_PERIOD_INFO_UPDATE must be 40 bytes");

struct _tagSDHP_REQ_DBEVENT_INVEN_SAVE
{
	PWMSG_HEAD h;
	char AccountID[11];
	char Name[11];
	BYTE dbInventory[1024];
};

// GameServer -> DataServer C1:E6, 28 bytes; load 32 serialized items for AccountID/Name.
struct _tagSDHP_REQ_DBEVENT_INVEN_LOAD
{
	PBMSG_HEAD h;	// C1:E6 GS -> DS
	char AccountID[11];
	char Name[11];
	WORD aIndex;
};

// DataServer -> GameServer C2:E6, 1030 bytes: 32 item rows of 32 bytes and the object index.
// The original response has no account/character identity; it cannot identify a recycled slot.
struct _tagSDHP_ANS_DBEVENT_INVEN_LOAD
{
	PWMSG_HEAD h;	// C2:E6 DS -> GS
	BYTE dbItems[1024];
	WORD aIndex;
};

struct PMSG_REQ_SWITCHWARE
{
	PBMSG_HEAD h;
	int iIndex;
	char szAccountID[MAX_ACCOUNT_LEN+1];
	int WarehouseID;
};

struct PMSG_ANS_SWITCHWARE
{
	PBMSG_HEAD h;
	int iIndex;
	char szAccountID[MAX_ACCOUNT_LEN+1];
	int WarehouseID;
	int Result;
};

// UBF (Unity Battle Field aka Battle Core)

struct PMSG_UBF_REGISTER_ACCOUNT_USER
{
	PBMSG_HEAD2 h;
	char szAccountID[MAX_ACCOUNT_LEN+1];
	char szName[MAX_ACCOUNT_LEN+1];
	char szBattleFieldName[MAX_ACCOUNT_LEN+1];
	int iUserIndex;
	WORD ServerCode;
	BYTE btRegisterState;
	BYTE btRegisterMonth;
	BYTE btRegisterDay;
};

struct PMSG_UBF_REGISTER_ACCOUNT_USER_RESULT
{
	PBMSG_HEAD2 h;
	int iUserIndex;
	BYTE btResult;
	WORD nLeftSec;
};

struct PMSG_UBF_ACCOUNT_USER_COPY
{
	PBMSG_HEAD2 h;
	int iUserIndex;
	char szAccountID[MAX_ACCOUNT_LEN+1];
	char szName[MAX_ACCOUNT_LEN+1];
	WORD ServerCode;
	BYTE btPromotionCode;
};

struct PMSG_UBF_ACCOUNT_USER_COPY_RESULT
{
	PBMSG_HEAD2 h;
	int iUserIndex;
	BYTE btResult;
	BYTE btSubResult;
};

#pragma pack (1)
struct PMSG_UBF_ACCOUNT_USER_COPY_PETITEM	// C2 F3:0A to the DataServer, 0x20 bytes + btCount * 16 (dump 1403C9F10, DS dump 140021C30; 9.5 head F4)
{
	PWMSG_HEAD2 h;	// 0
	char szAccountID[MAX_ACCOUNT_LEN+1];	// 5
	int iUserIndex;	// 0x10
	BYTE btCount;	// 0x14
	BYTE btPad21[3];	// 0x15
	int IsUnityBattleFieldServer;	// 0x18
	int ServerCode;	// 0x1C GameServerCode / 20
};

struct PMSG_UBF_COPY_PETITEM	// 16 bytes
{
	BYTE btItemPos;	// 0
	BYTE btPad1[7];
	UINT64 i64ItemSerial;	// 8
};
#pragma pack ()
static_assert(sizeof(PMSG_UBF_ACCOUNT_USER_COPY_PETITEM) == 0x20, "PMSG_UBF_ACCOUNT_USER_COPY_PETITEM must be 0x20 bytes");
static_assert(sizeof(PMSG_UBF_COPY_PETITEM) == 16, "PMSG_UBF_COPY_PETITEM must be 16 bytes");

struct PMSG_REQ_UBF_ACCOUNT_USERINFO
{
	PBMSG_HEAD2 h;
	int iUserIndex;
	char szAccountID[MAX_ACCOUNT_LEN+1];
	char szName[MAX_ACCOUNT_LEN+1];
	int iServerCode;
	int IsUnityBattleFieldServer;
	BYTE btObserverMode;
};

struct PMSG_ANS_UBF_ACCOUNT_USERINFO
{
	PBMSG_HEAD2 h;
	int iUserIndex;
	BYTE btResult;
	BYTE btRegisterState;
	BYTE btRegisterMonth;
	BYTE btRegisterDay;
	BYTE btObserverMode;
};

struct PMSG_UBF_REQ_CANCEL_REGISTER_USER
{
	PBMSG_HEAD2 h;
	char szAccountID[MAX_ACCOUNT_LEN+1];
	char szName[MAX_ACCOUNT_LEN+1];
	int iUserIndex;
	WORD ServerCode;
	BYTE btCanceled;
};

struct PMSG_UBF_ANS_CANCEL_REGISTER_USER
{
	PBMSG_HEAD2 h;
	int iUserIndex;
	BYTE btCanceledResult;
	BYTE btDeletedResult;
};

struct PMSG_REQ_GET_UBF_REAL_NAME
{
	PBMSG_HEAD2 h;
	int iUserIndex;
	char szUBFName[MAX_ACCOUNT_LEN+1];
};

struct PMSG_ANS_GET_UBF_REAL_NAME
{
	PBMSG_HEAD2 h;
	int iUserIndex;
	char szUBFName[MAX_ACCOUNT_LEN+1];
	char szRealName[MAX_ACCOUNT_LEN+1];
	int iServerCode;
	BYTE btReturn;
};

#pragma pack (1)
struct PMSG_REQ_UBF_GET_REWARD	// C1 F3:06 GameServer -> DataServer, 28 bytes (dump 140650760, DS dump 140021E70)
{
	PBMSG_HEAD2 h;	// 0
	int iUserIndex;	// 4
	int iServerCode;	// 8: GameServerCode / 20
	BYTE btBattleKind;	// 0x0C: always 0 in the dump
	BYTE btContentsType;	// 0x0D: 1 CCF, 2 DSF, 3 CC normal, 4 DSN normal, 9 all
	char szName[MAX_ACCOUNT_LEN+1];	// 0x0E
	BYTE btPad25[3];	// 0x19
};

struct PMSG_ANS_UBF_GET_REWARD	// C1 F3:06 DataServer -> GameServer, 36 bytes (dump 1403C9C60): stored reward counts by kind and type
{
	PBMSG_HEAD2 h;
	int iUserIndex;	// 4
	BYTE btReturn;	// 8: 1 given, 0 no item, 2 contents type miss, 3 no user info
	BYTE btContentsType;	// 9: 9 all
	BYTE btCountCCF[4];	// 10: ChaosCastleSurvival types 1..4
	BYTE btCountDSF[4];	// 14: TormentedSquare types 1..4
	BYTE btCountCC[2];	// 18: ChaosCastleBattle types 1..2
	BYTE btCountDSN[14];	// 20: TormentedSquareBattle types 1..14
	BYTE btPad34[2];	// 34: DS dump 140021E70 sends 36 bytes (the GS dump reads up to +33)
};
#pragma pack ()
static_assert(sizeof(PMSG_REQ_UBF_GET_REWARD) == 28, "PMSG_REQ_UBF_GET_REWARD must be 28 bytes");
static_assert(sizeof(PMSG_ANS_UBF_GET_REWARD) == 36, "PMSG_ANS_UBF_GET_REWARD must be 36 bytes");

struct PMSG_ANS_UBF_SET_RECEIVED_REWARD
{
	PBMSG_HEAD2 h;
	int iUserIndex;
	BYTE btReturn;
};

// C2:C4 GameServer -> DataServer, IGC_MixLostItemInfo (DataServer dump 140025FA0)
struct DSMSG_CHAOSMACHINE_LOSTITEMS
{
	PWMSG_HEAD h;
	char szAccountID[MAX_ACCOUNT_LEN + 1];	// 4
	char szName[MAX_ACCOUNT_LEN + 1];	// F
	BYTE unk1A[2];
	int iLostItemCount;	// 1C
	BYTE btLostItems[CHAOS_BOX_SIZE * MAX_DBITEM_INFO];	// 20
};

static_assert(sizeof(DSMSG_CHAOSMACHINE_LOSTITEMS) == 32 + CHAOS_BOX_SIZE * MAX_DBITEM_INFO, "DSMSG_CHAOSMACHINE_LOSTITEMS layout");

struct PMSG_RECV_DC_OTHER_CHANNEL
{
	PBMSG_HEAD2 h; // C1:C3:04
	char szName[MAX_ACCOUNT_LEN + 1];
	WORD wMapSrvGroup;
};// Season X

void DataServerProtocolCore(BYTE protoNum, LPBYTE aRecv, int aLen);
extern int g_iCharacterDeleteMaxLevel;

void DataServerLogin();
void DataServerLoginResult( SDHP_RESULT* lpMsg);
void JGPGetCharList(LPBYTE lpRecv);
void DataServerGetCharListRequest( short aIndex);
void JGCharacterCreateRequest( SDHP_CREATECHARRESULT* lpMsg);
void JGCharacterCreateFailSend(int aIndex, char* id);
void JGCharDelRequest( SDHP_CHARDELETERESULT* lpMsg);
void JGGetCharacterInfo( SDHP_DBCHAR_INFORESULT* lpMsg);
void GCItemListSend(int aIndex);
void GJSetCharacterInfo(struct OBJECTSTRUCT* lpObj, int aIndex, BOOL bMapServerMove);
void GDGetWarehouseList(int aIndex, char* AccountID);
void DGGetWarehouseList( SDHP_GETWAREHOUSEDB_SAVE* lpMsg);
void GDGetWarehouseNoItem( SDHP_GETWAREHOUSEDB_RESULT* lpMsg);
void GDSetWarehouseList(int aIndex, BOOL bCloseWindow);
void DGSetWarehouseList(PMSG_ANS_WARESAVE* lpMsg);
void GDUserItemSave( OBJECTSTRUCT* lpObj);
void GDSetWarehouseMoney(int aIndex);
void GDGameServerInfoSave();
// MapNumber of the item create request (dump _stITEMSERIAL_CREATE +0, a WORD): a destination code 200..255 (ITEMCREATE_*, 235, 236,
// 255 chaos box ...) or the map of a ground drop, which for an instance map of the instance server must be GetItemCreateMapNumber
WORD GetItemCreateMapNumber(int iMapNumber);	// map of a ground drop: an instance slot as its S22 instance map number (5000..11999)
void ItemCreate(int aIndex, WORD MapNumber, BYTE x, BYTE y, int type, BYTE level, BYTE dur, BYTE Op1, BYTE Op2, BYTE Op3, int LootIndex, BYTE NewOption, BYTE SetOption, time_t lDuration, BYTE *SocketOption, BYTE MainAttribute);
void ItemCreateEx(int aIndex, WORD MapNumber, BYTE x, BYTE y, int type, BYTE level, BYTE dur, BYTE Op1, BYTE Op2, BYTE Op3, int LootIndex, BYTE NewOption, BYTE SetOption, time_t lDuration, BYTE *SocketOption, BYTE MainAttribute, BYTE *OptSlot, int iDropID = -1,
	BYTE ItemOptionEx = 0, BYTE * HarmonyType = NULL, WORD * HarmonyValue = NULL, class CItem * lpExtOptionItem = NULL);	// OptSlot = CItem::m_ExtOption (wing core / 5th wing options), NULL = empty; lpExtOptionItem: its extended options go in ExtData
void PetItemSerialCreateSend(int aIndex, WORD MapNumber, BYTE x, BYTE y, int type, BYTE level,BYTE dur, BYTE Op1, BYTE Op2, BYTE Op3, int LootIndex, BYTE NewOption, BYTE SetOption);
void ItemCreateInventoryPos(int aIndex, int type, BYTE level, BYTE dur, BYTE btPos);	// ITEMCREATE_INVENTORY_POS request
void ItemSerialCreateRecv( SDHP_ITEMCREATERECV* lpMsg);
void DGOptionDataSend(int aIndex, char* szName, LPBYTE KeyBuffer, BYTE GO, BYTE Qk, BYTE Wk, BYTE Ek, BYTE ChatWnd, BYTE Rk, int QWER, BYTE Transform, BYTE SwitchModeTime, BYTE ScreenRefreshTime, const BYTE* MenuOrder);
void DGOptionDataRecv( SDHP_SKILLKEYDATA_SEND* lpMsg);
void DGDeleteTempUserInfo(SDHP_DELETE_TEMPUSERINFO_RESULT * aRecv);
void DGMoveOtherServer( SDHP_CHARACTER_TRANSFER_RESULT* lpMsg);
void gObjRequestPetItemInfo(int aIndex, int inventype);
void DGRecvPetItemInfo(LPBYTE lpData);
void gObjSavePetItemInfo(int aIndex, int inventype);
void GS_GDReqOwnerGuildMaster(int iMapSvrGroup, int aIndex);
void GS_GDReqCastleNpcBuy(int iMapSvrGroup, int aIndex, int iNpcNumber, int iNpcIndex, int iNpcDfLevel, int iNpcRgLevel, int iNpcMaxHP, int iNpcHP, BYTE btNpcX, BYTE btNpcY, BYTE btNpcDIR,  int iBuyCost);
void GS_GDReqCastleNpcRepair(int iMapSvrGroup, int aIndex, int iNpcNumber, int iNpcIndex, int iRepairCost);
void GS_GDReqCastleNpcUpgrade(int iMapSvrGroup, int aIndex, int iNpcNumber, int iNpcIndex, int iNpcUpType, int iNpcUpValue, int iNpcUpIndex);
void GS_GDReqTaxInfo(int iMapSvrGroup, int aIndex);
void GS_GDReqTaxRateChange(int iMapSvrGroup, int aIndex, int iTaxType, int iTaxRate);
void GS_GDReqCastleMoneyChange(int iMapSvrGroup, int aIndex, int iMoneyChange);
//void GS_GDReqCastleDateChange(int iMapSvrGroup, int aIndex,WORD wStartYear, BYTE btStartMonth, BYTE btStartDay, WORD wEndYear, BYTE btEndMonth, BYTE btEndDay);
void GS_GDReqSiegeDateChange(int iMapSvrGroup, int aIndex, WORD wStartYear, BYTE btStartMonth, BYTE btStartDay, WORD wEndYear, BYTE btEndMonth, BYTE btEndDay);
void GS_GDReqGuildMarkRegInfo(int iMapSvrGroup, int aIndex);
void GS_GDReqSiegeEndedChange(int iMapSvrGroup, int bIsSiegeEnded);
void GS_GDReqCastleOwnerChange(int iMapSvrGroup, int bIsCastleOccupied, char* lpszGuildName);
void GS_GDReqRegAttackGuild(int iMapSvrGroup, int aIndex);
void GS_GDReqRestartCastleState(int iMapSvrGroup);
void GS_GDReqMapSvrMsgMultiCast(int iMapSvrGroup, char* lpszMsgText);
void GS_GDReqMapSvrMsgMultiCastNotice(int iMapSvrGroup, struct NOTICE_LANG * lpNotice);	// one text per language (dump 1403C4770)
void GS_GDReqMapSvrMsgMultiCastLang(int iMapSvrGroup, int iTextID, ...);	// Lang text iTextID of every language
void GS_GDReqRegGuildMark(int iMapSvrGroup, int aIndex, int iItemPos);
void GS_GDReqGuildSetGiveUp(int iMapSvrGroup, int aIndex, int bIsGiveUp);
void GS_GDReqNpcRemove(int iMapSvrGroup, int iNpcNumber, int iNpcIndex);
void GS_GDReqCastleStateSync(int iMapSvrGroup, int iCastleState, int iTaxRateChaos, int iTaxRateStore, int iTaxHuntZone, char* lpszOwnerGuild);
void GS_GDReqCastleTributeMoney(int iMapSvrGroup, int iCastleTributeMoney);
void GS_GDReqResetCastleTaxInfo(int iMapSvrGroup);
void GS_GDReqResetSiegeGuildInfo(int iMapSvrGroup);
void GS_GDReqResetRegSiegeInfo(int iMapSvrGroup);
void GS_GDReqCastleInitData(int iMapSvrGroup, int iCastleEventCycle);
void GS_GDReqAllGuildMarkRegInfo(int iMapSvrGroup, int aIndex);
void GS_GDReqCalcRegGuildList(int iMapSvrGroup);
void GS_GDReqCsLoadTotalGuildInfo(int iMapSvrGroup);
void GS_DGAnsCastleTotalInfo(LPBYTE lpRecv);
void GS_DGAnsOwnerGuildMaster(LPBYTE lpRecv);
void GS_DGAnsCastleNpcBuy(LPBYTE lpRecv);
void GS_DGAnsCastleNpcRepair(LPBYTE lpRecv);
void GS_DGAnsCastleNpcUpgrade(LPBYTE lpRecv);
void GS_DGAnsTaxInfo(LPBYTE lpRecv);
void GS_DGAnsTaxRateChange(LPBYTE lpRecv);
void GS_DGAnsCastleMoneyChange(LPBYTE lpRecv);
void GS_DGAnsSiegeDateChange(LPBYTE lpRecv);
void GS_DGAnsGuildMarkRegInfo(LPBYTE lpRecv);
void GS_DGAnsSiegeEndedChange(LPBYTE lpRecv);
void GS_DGAnsCastleOwnerChange(LPBYTE lpRecv);
void GS_DGAnsRegAttackGuild(LPBYTE lpRecv);
void GS_DGAnsRestartCastleState(LPBYTE lpRecv);
void GS_DGAnsMapSvrMsgMultiCast(LPBYTE lpRecv);
void GS_DGAnsRegGuildMark(LPBYTE lpRecv);
void GS_DGAnsGuildMarkReset(LPBYTE lpRecv);
void GS_DGAnsGuildSetGiveUp(LPBYTE lpRecv);
void GS_DGAnsNpcRemove(LPBYTE lpRecv);
void GS_DGAnsCastleStateSync(LPBYTE lpRecv);
void GS_DGAnsCastleTributeMoney(LPBYTE lpRecv);
void GS_DGAnsResetCastleTaxInfo(LPBYTE lpRecv);
void GS_DGAnsResetSiegeGuildInfo(LPBYTE lpRecv);
void GS_DGAnsResetRegSiegeInfo(LPBYTE lpRecv);
void GS_DGAnsCastleInitData(LPBYTE lpRecv);
void GS_DGAnsCastleNpcInfo(LPBYTE lpRecv);
void GS_DGAnsAllGuildMarkRegInfo(LPBYTE lpRecv);
void GS_DGAnsFirstCreateNPC(LPBYTE lpRecv);
void GS_DGAnsCalcREgGuildList(LPBYTE lpRecv);
void GS_DGAnsCsGulidUnionInfo(LPBYTE lpRecv);
void GS_DGAnsCsSaveTotalGuildInfo(LPBYTE lpRecv);
void GS_DGAnsCsLoadTotalGuildInfo(LPBYTE lpRecv);
void GS_DGAnsCastleNpcUpdate(LPBYTE lpRecv);
void GDReqCrywolfSync(int iMapSvrGroup, int iCrywolfState, int iOccupationState);
void DGAnsCrywolfSync(LPBYTE lpRecv);
void GDReqCrywolfInfoLoad(int iMapSvrGroup);
void DGAnsCrywolfInfoLoad(LPBYTE lpRecv);
void GDReqCrywolfInfoSave(int iMapSvrGroup, int iCrywolfState, int iOccupationState);
void GDReqGensJoin(int aIndex, int GensID);
void DGAnsGensJoin(GSP_ANS_GENS_JOIN *lpMsg);
void GDReqGensInfo(int aIndex);
void DGAnsGensInfo(GSP_ANS_GENS_INFO *lpMsg);
void GDReqGensQuit(int aIndex);
void DGAnsGensQuit(GSP_ANS_GENS_QUIT *lpMsg);
void GDReqGensRank(int aIndex);
void DGAnsGensRank(GSP_ANS_GENS_RANK *lpMsg);
void GDReqGensSave(int aIndex);

void GDReqInGameShopItemList(int aIndex, BYTE InventoryType, BYTE InventoryNum);
void DGAnsInGameShopItemList(LPBYTE lpRecv);
void GDReqInGameShopPoint(int aIndex);
void DGAnsInGameShopPoint(ISHOP_ANS_POINT *lpMsg);
void GDReqInGameShopPointAdd(int aIndex, BYTE Type, float Coin);
void GDReqInGameShopPointAddByAccount(LPSTR szAccountID, BYTE Type, float Coin, LPSTR szFunction);
void GDReqInGameShopItemBuy(int aIndex, int ID1, int ID2, int ID3, int Price, BYTE CoinType, const char * szExtra = NULL);
void DGAnsInGameShopItemBuy(LPBYTE lpRecv);
void GDReqInGameShopItemGift(int aIndex, int ID1, int ID2, int ID3, int Price, BYTE CoinType, char Target[11], char Message[200], const char * szExtra = NULL);
void DGAnsInGameShopItemGift(LPBYTE lpRecv);
void GDReqInGameShopItemUse(int aIndex, int UniqueCode, int AuthCode);
void DGAnsInGameShopItemUse(ISHOP_ITEM_USEANS *lpMsg);
void GDReqInGameShopItemDelete(int aIndex, int UniqueCode, int AuthCode);
void GDReqInGameShopItemRollbackUse(int aIndex, int UniqueCode, int AuthCode);

void GDReqMuBotLoad(int aIndex);
void GDReqChatBlockLoad(int aIndex);
#define MUHELPERPLUS_DATA_SIZE	512

// MuHelperPlus settings (DataServer sub_14001C110 / sub_14001C280, Character.MuHelperPlusData)
#pragma pack (1)
struct SDHP_MUHELPERPLUS_DATA	// C2 BE load / answer, C2 BF save, 544 bytes (dump 140458ED0 / 140458F70 / 140459070)
{
	PWMSG_HEAD h;	// C2:BE load/answer; C2:BF save
	int aIndex;	// 4
	char AccountID[MAX_ACCOUNT_LEN + 1];	// 8
	char Name[MAX_ACCOUNT_LEN + 1];	// 13
	BYTE btState;	// 1E
	BYTE btData[MUHELPERPLUS_DATA_SIZE];	// 1F
	BYTE unk21F;
};
#pragma pack ()
void GDReqMuHelperPlusLoad(int aIndex);
void GDReqMuHelperPlusSave(int aIndex, LPBYTE lpData);
void DGAnsMuHelperPlusLoad(LPBYTE aRecv);

/* * * * * * * * * * * * * * * * * * * * *
 *	S22 client configuration, sent with the character list
 *	Direction : GameServer -> Client
 *	Code      : 0xC1, 168 bytes
 *	HeadCode  : 0xFA, SubCode 0xA1 (dump GameProtocol 14061C670)
 *	The Common.ini reader of the dump is virtualized: every field is mapped by its g_ConfigRead offset
 *	(base 14135CF80) and by the native users of that offset; "inferred" fields have no native user and are
 *	mapped by the ini key order around their neighbours. The dump leaves the padding bytes uninitialized.
 */
#pragma pack (push, 1)
struct PMSG_CLIENT_CONFIG
{
	PBMSG_HEAD2 h;	// 0x00 C1:FA:A1
	WORD wReserved;	// 0x04, 0
	BYTE btPad06[2];	// 0x06
	int iCharacterDeleteMaxLevel;	// 0x08 DataServer login answer (g_ConfigRead+792)
	BYTE btMaxItemOption;	// 0x0C 7 with Common.ini Is28Option, 4 otherwise (dump 1404EBA30)
	BYTE btTotalWeaponSocketLimit;	// 0x0D Items\Sockets\SocketSystem.xml TotalWeaponSocketLimit
	BYTE btMaxErrtelRankUp;	// 0x0E Items\Pentagrams\PentagramMixNeedSource.xml MaxErrtelRankUp
	BYTE btDisplay65kExt;	// 0x0F Common.ini 65kDisplayExt (+1012, ReadConfig 140378D95)
	BYTE btNotAddMasterLevelToLevel;	// 0x10 CalcCharacter.ini NotAddMasterLevelToLevel
	BYTE btPad11[3];	// 0x11
	int iMaxAttackSpeed[16];	// 0x14 CalcCharacter.ini <class>MaxAttackSpeed
	BYTE btItemSellPriceZero;	// 0x54 +1201: items sell for 0 zen (CGSellRequestRecv / CGMuunItemSellRequestRecv)
	BYTE btLiftPKPartyRestriction;	// 0x55 PlayerKillSystem.xml (+12384, gObjPlayerKiller)
	BYTE btAllowExcellentOnSocket;	// 0x56 Common.ini [General] AllowExcellentOnSocket (+785, ReadConfig 14037800C)
	BYTE btAllowExcellentOnLucky;	// 0x57 Common.ini (+786, ReadConfig 14037805F)
	BYTE btAllowEnchantLuckyItemByJewels;	// 0x58 Common.ini (+784, jewel use on lucky items and FA:A4)
	BYTE btAllowRepairLuckyItemDur0;	// 0x59 Common.ini (+776, ReadConfig 140377EB2)
	BYTE btAllowCustomJewelOnLuckyItem;	// 0x5A Common.ini (+787, ReadConfig 1403780AF)
	BYTE btAllowTOCAWithTOL;	// 0x5B ChaosBox.ini [Common] (+6776, inferred: after TOLMaxPercent +6772)
	BYTE btAllowETOCAWithETOL;	// 0x5C ChaosBox.ini [Common] (+6777, inferred)
	BYTE btAllowSameEnhancedOption;	// 0x5D PentagramMixNeedSource.xml AllowSameEnhancedOption
	BYTE btEnableClientScan;	// 0x5E AntiHack.ini
	BYTE btDarkBlessMaxLevel;	// 0x5F JewelsManager.ini DarkBless_UpgradeItemMaxLevel
	BYTE btDarkSoulMaxLevel;	// 0x60 JewelsManager.ini DarkSoul_UpgradeItemMaxLevel
	BYTE btOverrideDefense;	// 0x61 Common.ini OverrideDefense (+1367, ReadConfig 14037BD50)
	BYTE btSpellStoneAllowMixAllItem;	// 0x62 ChaosBox.ini [SpellStone] AllowMixAllItem
	BYTE btSpellStoneCreateCount[4];	// 0x63 StoneCreateCountNormal / Exc / Anc / Mastery
	BYTE btSpellStoneCreateItemMinLevel;	// 0x67
	BYTE btSpellStoneCreateItemMinOption;	// 0x68
	BYTE btPad69[3];	// 0x69
	int iBossBattleToStart;	// 0x6C Events\BossBattleTogether.xml <Time> ToStart
	int iBossBattlePlayDuration;	// 0x70 PlayDuration
	int iBossBattleToClose;	// 0x74 ToClose
	WORD wMaxNormalLevel;	// 0x78 Common.ini MaxNormalLevel
	WORD wMaxMasterLevelFor3rdClass;	// 0x7A Common.ini MaxMasterLevelFor3rdClass
	BYTE btExpPotionUseAnyChangeUp;	// 0x7C Items\GenericItemSettings.xml
	BYTE btAllowAllMapPKCtrlMode;	// 0x7D PlayerKillSystem.xml (+12385, inferred: client side F12 option)
	BYTE btCustomEventWindowMove;	// 0x7E Common.ini (+1287, GCReqmoveDevilSquare)
	BYTE btResetSystemEnable;	// 0x7F ResetSystem.xml (CResetManager +8)
	BYTE btExpToolTipMod;	// 0x80 Common.ini ExpToolTipMod (+1407, ReadConfig 14037BE82)
	BYTE btPad81[3];	// 0x81
	int iHPRecoveryOptionLevel[7];	// 0x84 Common.ini [HPRecovery] OptionLevel1..7 (g_ConfigRead+1428..1455)
	int iLuckyCoinExchangeCount;	// 0xA0 Common.ini [LuckyCoin] ExchangeCount
	BYTE btBlockVirtualMachine;	// 0xA4 AntiHack.ini
	BYTE btUseBlessSoulOnItems;	// 0xA5 Common.ini (+1404, ReadConfig 14037C0E2, CGUseItemRecv on Bless / Soul)
	BYTE btPersonalStoreAllowMuunItems;	// 0xA6 Common.ini [PersonalStore] AllowMuunItems
	BYTE btSeasonPassSpecialShop;	// 0xA7 SeasonPass enabled and SpecialShop enabled
};
#pragma pack (pop)

static_assert(sizeof(PMSG_CLIENT_CONFIG) == 168, "PMSG_CLIENT_CONFIG must be 168 bytes (dump 14061C670)");

#pragma pack (push, 1)
struct PMSG_CLIENT_PLUGIN_CONFIG	// C3 FA:AA, 77 bytes (dump 14061C8C0, virtualized: emulated)
{
	PBMSG_HEAD2 h;
	BYTE btFlagItemOption;	// 0x04 Plugins\FlagItemOption.xml Enable
	BYTE btAntiLag;	// 0x05 Plugins\HelperCmd.xml (CAntiLag) enabled
	BYTE btLuaCustomMapEnable;	// 0x06 PluginSettings.ini [Lua] LuaCustomMapEnable
	char szLuaGameScriptKey[33];	// 0x07 [Lua] LuaGameScriptKey, only with LuaCustomMapEnable
	BYTE btLicenseValue;	// 0x28 IGC license table entry 161 (+4), 0 in the port
	BYTE btCamera3D;	// 0x29 [Camera3D] Enable
	BYTE btLuaUIEnable;	// 0x2A [Lua] LuaUIEnable
	char szLuaUIScriptKey[33];	// 0x2B [Lua] LuaUIScriptKey
	BYTE btClientDevMode;	// 0x4C [Lua] ClientDevMode and the account in DevModeAccounts
};

struct PMSG_COMMAND_PANEL_CONFIG	// C1 FA:20, 14 bytes (dump 140622CF0, virtualized: emulated)
{
	PBMSG_HEAD2 h;
	BYTE btButton[MAX_COMMAND_PANEL_BUTTON];	// PluginSettings.ini [CommandPanelUI] Enable .. DailyRewardButton
};
#pragma pack (pop)

static_assert(sizeof(PMSG_CLIENT_PLUGIN_CONFIG) == 77, "PMSG_CLIENT_PLUGIN_CONFIG must be 77 bytes (dump 14061C8C0)");
static_assert(sizeof(PMSG_COMMAND_PANEL_CONFIG) == 14, "PMSG_COMMAND_PANEL_CONFIG must be 14 bytes (dump 140622CF0)");

void GCSendClientConfig(int aIndex);
int ChaosMixGetPetItemType(int iType);	// dump 1406BE960
void GCSendClientPluginConfig(int aIndex);
void GCSendCommandPanelConfig(int aIndex);
void GDReqChatBlockSave(int aIndex);
void DGAnsChatBlockLoad(LPBYTE aRecv);
void GDReqMuBotSave(int aIndex, BYTE * MuBotData);
void DGAnsMuBotData(MUBOT_DATA *lpMsg);
void GDReqBanUser(int aIndex, BYTE Type, BYTE Ban);
void GDReqSetCharacterCtlCode(char * szName, BYTE btCtlCode);
void DGSiegeMasterAccount(SDHP_SIEGE_MASTER_ACCOUNT * lpMsg);
void GDReqPkClearCooldownSave(int aIndex);
void DGPkClearCooldownLoad(SDHP_PK_CLEAR_COOLDOWN * lpMsg);
void DGValueLimitLoad(SDHP_VALUE_LIMIT * lpMsg);
void DGValueLimitDailyReset();
void GDReqValueLimitSave(int aIndex);
void GDReqOfflineDivorce(char * szName);
void GDReqDivorceMultiCast(char * szName);
void DGDivorceMultiCast(SDHP_DIVORCE * lpMsg);
void GDSetExpWare(int aIndex, BYTE ExpansionType, BYTE ExpansionLevel);
void GDCharCardBuy(char AccountID[11], BYTE Type);
void GDReqSecLock(int aIndex, int Code);
void GDReqItemLock(int aIndex, int Code);	// FB:01
void ReqSavePlayerKiller(short kIndex, short vIndex);

void GDReqArcaBattleGuildJoin(OBJECTSTRUCT *obj);
void DGAnsArcaBattleGuildJoin(_tagPMSG_ANS_ARCA_BATTLE_GUILD_JOIN_DS *lpMsg);

void DGAnsArcaBattleGuildJoinSelect(_tagPMSG_ANS_ARCA_BATTLE_GUILD_JOIN_DS *lpMsg);

void GDReqArcaBattleGuildMemberJoin(OBJECTSTRUCT *obj);
void DGAnsArcaBattleGuildMemberJoin(_tagPMSG_ANS_ARCA_BATTLE_GUILD_MEMBER_JOIN_DS *lpMsg);

void GDReqArcaBattleEnter(OBJECTSTRUCT *obj, BYTE btEnterSeq);
void DGAnsArcaBattleEnter(_tagPMSG_ANS_ARCA_BATTLE_ENTER_DS *lpMsg);

void DGAnsArcaBattleWinGuildInfo(_tagPMSG_ANS_AB_WIN_GUILD_INFO_DS *lpMsg);

void DGReqArcaBattleProcMultiCast(_tagPMSG_ANS_AB_PROC_STATE_DS *lpMsg);

void GDAnsJoinMemberUnder(_tagPMSG_ANS_AB_JOIN_MEMBER_UNDER_DS *lpMsg);

void DGAns_ChaosCastle_KillPoint_Result(SDHP_ANS_KILLPOINT_RESULT_CC_UBF *lpMsg);
void DGAns_CCF_Info_Notify(SDHP_ANS_CCF_INFO_NOTIFY *lpMsg);
void DGAns_GetCCFPermission(SDHP_ANS_CCF_GETPERMISSION *lpMsg);

void GCMuunInventoryItemListSend(int aIndex);

void GDReqSaveEventInvenItem(OBJECTSTRUCT *lpObj);
void GDReqLoadEventInvenItem(OBJECTSTRUCT *lpObj);
void DGLoadEventInvenItem(_tagSDHP_ANS_DBEVENT_INVEN_LOAD *lpMsg);

void GDReqSwitchWare(int aIndex, int WareID);
void DGAnsSwitchWare(PMSG_ANS_SWITCHWARE *lpMsg);

void DGAnsUBFAccountUserInfo(PMSG_ANS_UBF_ACCOUNT_USERINFO *lpMsg);
void DGUBFRegisterAccountUserResult(PMSG_UBF_REGISTER_ACCOUNT_USER_RESULT *lpMsg);
void DGUBFAccountUserCopyResult(PMSG_UBF_ACCOUNT_USER_COPY_RESULT *lpMsg);
void DGAnsUBFGetReward(PMSG_ANS_UBF_GET_REWARD *lpMsg);
void DGAnsSetReceivedWinnerItem(PMSG_ANS_UBF_SET_RECEIVED_REWARD *lpMsg);
void DGUBFAnsCancelToJoinResult(PMSG_UBF_ANS_CANCEL_REGISTER_USER *lpMsg);
void DGUBFAnsGetRealNameAndServerCode(PMSG_ANS_GET_UBF_REAL_NAME *lpMsg);
void GDReqCopyPetItemInfo(int aIndex);
void GDReqCopyJewelOfHarmonyInfo(int aIndex);	// C2 F3:0B, same layout as F3:0A (dump 1403CFAC0)

void GDReqDSFCanPartyEnter(int aIndex);
void DG_DSF_CanPartyEnter(PMSG_ANS_DSF_CAN_PARTY_ENTER *lpMsg);
void DG_DSF_PartyRankRenew(PMSG_ANS_DSF_PARTYRANKRENEW *lpMsg);
void DG_DSF_GoFinalParty(LPBYTE lpRecv);
void GDDisconnectOtherChannel(PMSG_RECV_DC_OTHER_CHANNEL * aRecv);
void GDReqDisconnectOtherChannel(char * charname);
void DGDisconnectOtherChannel(PMSG_RECV_DC_OTHER_CHANNEL * aRecv);
#endif /*DSPROTOCOL_H*/

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

