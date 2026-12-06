//////////////////////////////////////////////////////////////////////
// GameProtocol.h
// S22 packet handlers of the client, dump IGC.dll 22.1.1.0 T4: RTTI GameProtocol (vftable 10E8B4BC), global object 10EDFC8C.
//
// - ProtocolCorePre (10D77F50): every packet received before the main ProtocolCore; 1 = let the main process it.
// - ProtocolCorePost (10D7CC40): after the main ProtocolCore.
// - CG* : packets the main sends through SendPacket that the DLL rebuilds in the S22 layout of the GS.
//
// Packet handlers and their system consumers have partial per-function reviews in PortAudit. Connection/login/map
// authentication/live/attack and other dispatch bodies exist; protected/context-dependent fields remain explicit.
//////////////////////////////////////////////////////////////////////

#ifndef GAMEPROTOCOL_H
#define GAMEPROTOCOL_H

#include "protocol.h"

#define MAIN_CHARACTER_ATTRIBUTE	0x0209134C	// CharacterAttribute* of the main (S5 name)

#define GAMEPROTOCOL_DLL_VERSION	"22.1.1.0"	// dump 10E8B47C (sent in B0 as "%s %s", 10E8B488)
#define GAMEPROTOCOL_DLL_BUILD		"T4"		// dump 10E8B478

#define SESSION_DATA_SIZE			16			// dump 10F98E64: bytes of S2C FA:01 (+4..+19)
#define HWID_SIGNATURE_KEY_SIZE		32			// dump 10D357C0: HMAC-SHA256 key given to the HMAC<SHA256> ctor 10D35090
#define HWID_SIGNATURE_SIZE			4			// dump 10D357C0: digest bytes written at F3:03 +0x6B

#pragma pack(push, 1)

// C1 F3:03 login as built by the main (read by CGJoinIdPassRequest); the main sends 60 bytes, only these are read
struct PMSG_IDPASS_MAIN
{
	PBMSG_HEAD h;			// C1:F3
	BYTE subcode;			// 0x03 = 0x03
	char Id[10];			// 0x04 BuxConvert'ed by the main
	char Pass[20];			// 0x0E BuxConvert'ed by the main
	DWORD TickCount;		// 0x22
	BYTE CliVersion[5];		// 0x26
	BYTE CliSerial[16];		// 0x2B
};
static_assert(sizeof(PMSG_IDPASS_MAIN) == 59, "PMSG_IDPASS_MAIN");

// C1 F3:03 login sent to the GS (GS port PMSG_IDPASS, 107 bytes read), dump 10D77D60
struct PMSG_IDPASS
{
	PBMSG_HEAD h;			// C1:F3, size 0x6F
	BYTE subcode;			// 0x03 = 0x03
	char Id[10];			// 0x04
	char Pass[20];			// 0x0E
	BYTE HWID[40];			// 0x22 BuxConvert'ed hardware id
	DWORD TickCount;		// 0x4A
	BYTE CliVersion[5];		// 0x4E
	BYTE CliSerial[16];		// 0x53
	int iLanguage;			// 0x63 config.ini [Language] ID
	int iPlatform;			// 0x67 always 0 in the dump
	BYTE Signature[HWID_SIGNATURE_SIZE];	// 0x6B first 4 bytes of HMAC-SHA256(fixed key, plain HWID[40] + SessionData[16]),
							// dump 10D357C0, written before the BuxConvert of HWID (zero before the first FA:01: SessionData 0)
};
static_assert(sizeof(PMSG_IDPASS) == 111, "PMSG_IDPASS");

// C1 F7:01 map server auth as built by the main (read by CGReqMapSvrAuth)
struct PMSG_REQ_MAPSERVERAUTH_MAIN
{
	PBMSG_HEAD2 h;			// C1:F7:01
	char szAccountID[12];	// 0x04
	char szCharName[12];	// 0x10
	int iJoinAuthCode1;		// 0x1C
	int iJoinAuthCode2;		// 0x20
	int iJoinAuthCode3;		// 0x24
	int iJoinAuthCode4;		// 0x28
	int iTickCount;			// 0x2C
	BYTE btCliVersion[5];	// 0x30
	BYTE btCliSerial[16];	// 0x35
};
static_assert(sizeof(PMSG_REQ_MAPSERVERAUTH_MAIN) == 69, "PMSG_REQ_MAPSERVERAUTH_MAIN");

// C1 F7:01 map server auth sent to the GS (GS port PMSG_REQ_MAPSERVERAUTH, 80 bytes), dump 10D77BA0
struct PMSG_REQ_MAPSERVERAUTH
{
	PBMSG_HEAD2 h;			// C1:F7:01, size 0x50
	char szAccountID[12];	// 0x04
	char szCharName[12];	// 0x10
	int iLanguage;			// 0x1C config.ini [Language] ID
	int iJoinAuthCode1;		// 0x20
	int iJoinAuthCode2;		// 0x24
	int iJoinAuthCode3;		// 0x28
	int iJoinAuthCode4;		// 0x2C
	int iTickCount;			// 0x30
	BYTE btCliVersion[5];	// 0x34
	BYTE btCliSerial[16];	// 0x39
	BYTE btPad49[3];		// 0x49 not written by the dump (stack bytes), zero here
	int iPlatform;			// 0x4C CProtocolParse platform (0 PC)
};
static_assert(sizeof(PMSG_REQ_MAPSERVERAUTH) == 80, "PMSG_REQ_MAPSERVERAUTH");

// C1 B0 live client as built by the main (read by CGLiveClient)
struct PMSG_CLIENTTIME_MAIN
{
	PBMSG_HEAD h;			// C1:B0
	BYTE btUnk3;			// 0x03 not read
	DWORD Time;				// 0x04
	WORD AttackSpeed;		// 0x08
	WORD MagicSpeed;		// 0x0A
};
static_assert(sizeof(PMSG_CLIENTTIME_MAIN) == 12, "PMSG_CLIENTTIME_MAIN");

// C1 B0 live client sent to the GS (GS port PMSG_CLIENTTIME, 41 bytes), dump 10D77840
struct PMSG_CLIENTTIME
{
	PBMSG_HEAD h;			// C1:B0, size 0x29
	DWORD dwLiveValue2;		// 0x03 CAntiHack +0x10 (not read by the GS)
	DWORD dwLiveValue1;		// 0x07 CAntiHack +0x0C (not read by the GS)
	WORD wTimeH;			// 0x0B second byte of the main Time (not read by the GS)
	WORD wTimeL;			// 0x0D first byte of the main Time (not read by the GS)
	WORD AttackSpeed;		// 0x0F
	WORD Agility;			// 0x11 CharacterAttribute +0x1A0 + +0x192 (not read by the GS)
	WORD MagicSpeed;		// 0x13
	char Version[16];		// 0x15 "22.1.1.0 T4"
	DWORD dwHWIDCrc;		// 0x25 CEncDec::ComputeCRC of the 40 byte HWID
};
static_assert(sizeof(PMSG_CLIENTTIME) == 41, "PMSG_CLIENTTIME");

// C1 10 attack (GS port PMSG_ATTACK, 12 bytes), dump 10D77740: the main packet + the attack key chain
struct PMSG_ATTACK
{
	PBMSG_HEAD h;			// C1:10
	BYTE NumberH;			// 0x03
	BYTE NumberL;			// 0x04
	BYTE AttackAction;		// 0x05
	BYTE DirDis;			// 0x06
	BYTE btUnk7;			// 0x07 not written by the dump (stack byte), zero here
	DWORD dwAttackKey;		// 0x08 CAntiHack::GetNextAttackKey chain (GS gObjCheckAttackKey)
};
static_assert(sizeof(PMSG_ATTACK) == 12, "PMSG_ATTACK");

// C1 F4:3D process id for the launcher (dump 10D77EB0), sent before every C1 F4 when the launcher is enabled
struct PMSG_PROCESSID
{
	PBMSG_HEAD2 h;			// C1:F4:3D
	DWORD dwProcessId;		// 0x04
};
static_assert(sizeof(PMSG_PROCESSID) == 8, "PMSG_PROCESSID");

// C1 FA:0A client report (dump 10D16330), code 50000 = wrong C3/C4 receive serial
struct PMSG_ANTIHACK_REPORT
{
	PBMSG_HEAD2 h;			// C1:FA:0A
	DWORD dwCode;			// 0x04
};
static_assert(sizeof(PMSG_ANTIHACK_REPORT) == 8, "PMSG_ANTIHACK_REPORT");

// C1 FA:0D CAntiHack values (dump 10D16360), sent after S2C 41:08
struct PMSG_ANTIHACK_VALUES
{
	PBMSG_HEAD2 h;			// C1:FA:0D
	DWORD dwValue[6];		// 0x04 CAntiHack +0x0C..+0x20
};
static_assert(sizeof(PMSG_ANTIHACK_VALUES) == 28, "PMSG_ANTIHACK_VALUES");

// C1 FA:11 client -> GS: the first bytes of an API asked by the S2C FA:11 (byte +4 = 0..4) (dump 10D15F20)
struct PMSG_ANTIHACK_API_CODE
{
	PBMSG_HEAD2 h;			// C1:FA:11, size 10
	BYTE btUnknown;			// 0x04 not written by the dump
	BYTE btCode[5];			// 0x05
};
static_assert(sizeof(PMSG_ANTIHACK_API_CODE) == 10, "PMSG_ANTIHACK_API_CODE");

// C1 BF:0D sent instead of the main BF:0D (dump 10D7A530)
struct PMSG_BF0D
{
	PBMSG_HEAD2 h;			// C1:BF:0D
	DWORD dwValue;			// 0x04 CItemExt +0x8C (10FDA014), written by SetLuckyCoinExchangeCount from FA:A1
};
static_assert(sizeof(PMSG_BF0D) == 8, "PMSG_BF0D");

// S2C C1 FB platform handshake (GS port PMSG_PLATFORM_HANDSHAKE, 35 bytes), checked by CProtocolParse (dump 10D7D6E0)
struct PMSG_PLATFORM_HANDSHAKE
{
	PBMSG_HEAD h;			// C1:FB, size >= 0x23
	BYTE Nonce[32];			// 0x03
};
static_assert(sizeof(PMSG_PLATFORM_HANDSHAKE) == 35, "PMSG_PLATFORM_HANDSHAKE");

// C2S C1 FB platform handshake answer (GS port PMSG_REQ_PLATFORM_HANDSHAKE, 41 bytes), dump 10D7DC40
struct PMSG_REQ_PLATFORM_HANDSHAKE
{
	PBMSG_HEAD h;			// C1:FB, size 0x29
	BYTE Platform;			// 0x03 0 = PC
	BYTE Hmac[32];			// 0x04 HMAC-SHA256(platform key, nonce)
	char Version[5];		// 0x24 ServerInfo.bmd client version digits
};
static_assert(sizeof(PMSG_REQ_PLATFORM_HANDSHAKE) == 41, "PMSG_REQ_PLATFORM_HANDSHAKE");

// S2C C1 FA:01 session data (GS PMSG_ANS_PLATFORM_HANDSHAKE, 20 bytes), dump 10D7A480 (virtualized, recovered by emulation:
// _port\tools\emu\t_fa01.py, t_fa01_20261026.txt). Only the 16 bytes at +4 are read (two 8 byte reads, the head and size
// are not checked) and kept in GameProtocol::m_SessionData; no other write, no Windows API, no answer.
struct PMSG_ANS_PLATFORM_HANDSHAKE
{
	PBMSG_HEAD2 h;						// C1:FA:01, size 0x14
	BYTE SessionData[SESSION_DATA_SIZE];	// 0x04 random bytes of the GS, the key of the F3:03 +0x6B signature
};

// S2C C3 FA:A1 client config (GS PMSG_CLIENT_CONFIG, 168 bytes, GCSendClientConfig), dump 10D7C430 (virtualized, recovered
// by emulation: _port\tools\emu\t_fa_a1_map.py, one field per run, t_fa_a1_map_20261027.txt). Encrypted only (dump 10D7833B).
struct PMSG_CLIENT_CONFIG
{
	PBMSG_HEAD2 h;						// C1:FA:A1 (C3 decrypted), size 0xA8
	WORD wReserved;						// 0x04 not read
	BYTE btPad06[2];					// 0x06
	int iCharacterDeleteMaxLevel;		// 0x08 -> CCharacterSelect 10D1BC70
	BYTE btMaxItemOption;				// 0x0C -> CItemExt 10D7D1A0 (+0x4D) and 10D74000
	BYTE btTotalWeaponSocketLimit;		// 0x0D -> 10D742A0
	BYTE btMaxErrtelRankUp;				// 0x0E -> 10D754B0 (does not use it)
	BYTE btDisplay65kExt;				// 0x0F not read
	BYTE btNotAddMasterLevelToLevel;	// 0x10 -> CCharacterInfo 10D1B2D0 / 10D1A7E0
	BYTE btPad11[3];					// 0x11
	int iMaxAttackSpeed[16];			// 0x14 -> CCharacterInfo 10D1B3C0
	BYTE btItemSellPriceZero;			// 0x54 not read
	BYTE btLiftPKPartyRestriction;		// 0x55 -> CMainPatch 10D6D2F0
	BYTE btAllowExcellentOnSocket;		// 0x56 -> CItemExt +0x49
	BYTE btAllowExcellentOnLucky;		// 0x57 -> CItemExt +0x4A
	BYTE btAllowEnchantLuckyItemByJewels;	// 0x58 -> CItemExt +0x48
	BYTE btAllowRepairLuckyItemDur0;	// 0x59 -> 10D73F20
	BYTE btAllowCustomJewelOnLuckyItem;	// 0x5A -> CCustomJewels +0x0C
	BYTE btAllowTOCAWithTOL;			// 0x5B -> 10D73FB0
	BYTE btAllowETOCAWithETOL;			// 0x5C -> 10D73F70
	BYTE btAllowSameEnhancedOption;		// 0x5D -> 10D73FA0
	BYTE btEnableClientScan;			// 0x5E not read
	BYTE btDarkBlessMaxLevel;			// 0x5F -> CCustomJewels +0x04
	BYTE btDarkSoulMaxLevel;			// 0x60 -> CCustomJewels +0x08
	BYTE btOverrideDefense;				// 0x61 -> CCharacterInfo 10D1B240
	BYTE btSpellStoneAllowMixAllItem;	// 0x62 -> 10D73F50
	BYTE btSpellStoneCreateCount[4];	// 0x63 -> 10D742C0
	BYTE btSpellStoneCreateItemMinLevel;	// 0x67 -> 10D742C0
	BYTE btSpellStoneCreateItemMinOption;	// 0x68 -> 10D742C0
	BYTE btPad69[3];					// 0x69
	int iBossBattleToStart;				// 0x6C -> CEventManagerEx 10D71F30
	int iBossBattlePlayDuration;		// 0x70
	int iBossBattleToClose;				// 0x74
	WORD wMaxNormalLevel;				// 0x78 -> CCharacterInfo +0x70
	WORD wMaxMasterLevelFor3rdClass;	// 0x7A -> CCharacterInfo +0x72
	BYTE btExpPotionUseAnyChangeUp;		// 0x7C -> 10D73FE0
	BYTE btAllowAllMapPKCtrlMode;		// 0x7D -> CMapAttrExt +0xCC
	BYTE btCustomEventWindowMove;		// 0x7E -> CEventManagerEx 10D71F60
	BYTE btResetSystemEnable;			// 0x7F -> CServerInfoBMD +0x49C (ranking resets column)
	BYTE btExpToolTipMod;				// 0x80 1 -> CExpToolTip::InitHooks 10D33D10
	BYTE btPad81[3];					// 0x81
	int iHPRecoveryOptionLevel[7];		// 0x84 -> CItemExt +0x70 (as float)
	int iLuckyCoinExchangeCount;		// 0xA0 -> CItemExt +0x8C
	BYTE btBlockVirtualMachine;			// 0xA4 -> 10DC1C6B (SDK)
	BYTE btUseBlessSoulOnItems;			// 0xA5 -> CCustomJewels +0x0D
	BYTE btPersonalStoreAllowMuunItems;	// 0xA6 -> CItemExt 10D754F0
	BYTE btSeasonPassSpecialShop;		// 0xA7 -> CSpecialShop 10D34FF0
};
static_assert(sizeof(PMSG_CLIENT_CONFIG) == 168, "PMSG_CLIENT_CONFIG");

// S2C C3 FA:AA plugin config (GS PMSG_CLIENT_PLUGIN_CONFIG, 77 bytes, GCSendClientPluginConfig), dump 10D7C810 (virtualized,
// recovered by emulation: _port\tools\emu\t_fa_aa.py with each field set alone, t_fa_aa_20261027.txt). Only an encrypted
// packet reaches it (iEnc 1, dump 10D7837E).
struct PMSG_CLIENT_PLUGIN_CONFIG
{
	PBMSG_HEAD2 h;						// C1:FA:AA (C3 decrypted), size 0x4D
	BYTE btFlagItemOption;				// 0x04 FlagItemOption.xml Enable -> CFlagSystem 10D34790
	BYTE btAntiLag;						// 0x05 HelperCmd.xml (CAntiLag) -> 10EEB420 10D7D160, with 1 10D16A90
	BYTE btLuaCustomMapEnable;			// 0x06 [Lua] LuaCustomMapEnable -> CConfig +0x6B, CCustomMap, CMapFog, CCustomMonster
	char szLuaGameScriptKey[33];		// 0x07 [Lua] LuaGameScriptKey (key of the Data\Custom\Scripts\Game\*.gsc scripts)
	BYTE btLicenseValue;				// 0x28 -> CIGCDashboard 10D36940
	BYTE btCamera3D;					// 0x29 [Camera3D] Enable -> CCameraNew 10D19A20
	BYTE btLuaUIEnable;					// 0x2A [Lua] LuaUIEnable -> LuaManager 10D4A0B0
	char szLuaUIScriptKey[33];			// 0x2B [Lua] LuaUIScriptKey
	BYTE btClientDevMode;				// 0x4C [Lua] ClientDevMode -> CConfig +0x6A (only with LuaUIEnable)
};
static_assert(sizeof(PMSG_CLIENT_PLUGIN_CONFIG) == 77, "PMSG_CLIENT_PLUGIN_CONFIG");

// --- reconnection (ReconnectSystem.cpp)

// C1 B7:15 sent by the main, kept for the rejoin (dump 10D77800, resent by 10D7EB50 as 8 + 2 + 1 bytes); the GS port reads
// it as PMSG_CHARMAPJOIN (CGPCharacterMapJoinRequest): character name and slot. CCharacterInfo 10D1B380 copies the 11
// bytes from +0x04 (strncpy) as the character name.
struct PMSG_REQ_CHARACTER_JOIN
{
	PBMSG_HEAD2 h;			// C1:B7:15, size 0x0F
	char szName[10];		// 0x04
	BYTE btSlotIndex;		// 0x0E
};
static_assert(sizeof(PMSG_REQ_CHARACTER_JOIN) == 15, "PMSG_REQ_CHARACTER_JOIN");

// C1 B7:16 after a successful relogin (dump 10D777D0)
struct PMSG_REQ_CHARACTER_LIST_B7
{
	PBMSG_HEAD2 h;			// C1:B7:16
};
static_assert(sizeof(PMSG_REQ_CHARACTER_LIST_B7) == 4, "PMSG_REQ_CHARACTER_LIST_B7");

// C1 FA:E3 the GS kicks the old session of the account (GS port PMSG_REQ_RECONNECT_FORCE, CGReconnectForce), dump 10D7EC10
struct PMSG_REQ_RECONNECT_FORCE
{
	PBMSG_HEAD2 h;			// C1:FA:E3, size 0x22
	char szAccountID[10];	// 0x04 BuxConvert'ed
	char szPassword[20];	// 0x0E BuxConvert'ed
};
static_assert(sizeof(PMSG_REQ_RECONNECT_FORCE) == 34, "PMSG_REQ_RECONNECT_FORCE");

// C1 F4:03 server select (connect server), sent on the server list when the dashboard asks for a server (dump 10D77FCE)
struct PMSG_SERVER_SELECT
{
	PBMSG_HEAD2 h;			// C1:F4:03
	WORD wServerCode;		// 0x04
};
static_assert(sizeof(PMSG_SERVER_SELECT) == 6, "PMSG_SERVER_SELECT");

// fake S2C C1 14 given to the main ProtocolCore to remove every character of the viewport (dump 10D7DF40)
struct PMSG_VIEWPORT_DESTROY_COUNT
{
	PBMSG_HEAD h;			// C1:14 (the dump leaves the first byte as a stack byte, the main reads head and count)
	BYTE btCount;			// 0x03, followed by btCount PMSG_VIEWPORT_DESTROY
};

struct PMSG_VIEWPORT_DESTROY
{
	BYTE NumberH;
	BYTE NumberL;
};

// fake S2C C1 BF:51 given to the main ProtocolCore when the connection closes with the MU helper running (dump 10D7E75B)
struct PMSG_MUHELPER_STATE_FAKE
{
	PBMSG_HEAD2 h;			// C1:BF:51, size 0x10
	BYTE btUnk4[8];			// 0x04 zero
	BYTE btStop;			// 0x0C 1 (BF:51 with a non zero byte 12 = helper not running, see ProtocolCorePre)
	BYTE btUnk13[3];		// 0x0D zero
};
static_assert(sizeof(PMSG_MUHELPER_STATE_FAKE) == 16, "PMSG_MUHELPER_STATE_FAKE");

// fake S2C C1 0D (notice) given to the main ProtocolCore by PostNotice (dump 10D7CB90); fields named after the GS notice,
// the dump writes only the header (type 0), the text and the size
#define NOTICE_TEXT_SIZE		256		// dump 10D7CBCC: 0x100 given to the format of the text
#define NOTICE_SIZE_BASE		0x11	// dump 10D7CBFE: size = (length of the text from its 5th byte + 0x11) % 0xFF

struct PMSG_NOTICE_FAKE
{
	PBMSG_HEAD h;						// C1:0D
	BYTE btType;						// 0x03 0
	BYTE btCount;						// 0x04 0
	BYTE btOpacity;						// 0x05 0
	WORD wDelay;						// 0x06 0
	DWORD dwColor;						// 0x08 0
	BYTE btSpeed;						// 0x0C 0
	char szMessage[NOTICE_TEXT_SIZE];	// 0x0D
};
static_assert(sizeof(PMSG_NOTICE_FAKE) == 269, "PMSG_NOTICE_FAKE");

// C1 BF:51 00 after S2C AE with the MU helper running (dump 10D7CC40)
struct PMSG_MUHELPER_STATE_REQ
{
	PBMSG_HEAD2 h;			// C1:BF:51, size 5
	BYTE btState;			// 0x04 0
};
static_assert(sizeof(PMSG_MUHELPER_STATE_REQ) == 5, "PMSG_MUHELPER_STATE_REQ");

// C1 FA:B1 GS -> client: earthquake (EarthQuake of the main shaken by CWindowProc) for dwTime seconds (dump 10D7A560)
struct PMSG_EARTH_QUAKE
{
	PBMSG_HEAD2 h;			// C1:FA:B1, size 8
	DWORD dwTime;			// 0x04 seconds
};
static_assert(sizeof(PMSG_EARTH_QUAKE) == 8, "PMSG_EARTH_QUAKE");

// C1 FA:20 client -> GS: command of the DLL command window (dump 10D77CF0, GS port PMSG_REQ_CUSTOM_MENU / CGReqCustomMenu)
struct PMSG_REQ_CUSTOM_MENU
{
	PBMSG_HEAD2 h;			// C1:FA:20, size 0x0C
	BYTE btType;			// 0x04 eCustomMenuCommand (UICommandWindow.h)
	BYTE btUnused[7];		// 0x05 zero
};
static_assert(sizeof(PMSG_REQ_CUSTOM_MENU) == 12, "PMSG_REQ_CUSTOM_MENU");

// C1 26:00 GS -> client: game server address (dump 10D7A1B0), kept for the reconnection when btSave is 1
struct PMSG_SERVER_ADDRESS_RECV
{
	PBMSG_HEAD h;			// C1:26
	BYTE subcode;			// 0x03 = 0x00
	char szIp[16];			// 0x04
	WORD wPort;				// 0x14
	BYTE btUnknown16[18];
	BYTE btSave;			// 0x28
};
static_assert(sizeof(PMSG_SERVER_ADDRESS_RECV) == 0x29, "PMSG_SERVER_ADDRESS_RECV");

// C1 FA:10 GS -> client: chat line for the chat window of the main (dump 10D79700)
struct PMSG_CHAT_RECV
{
	PBMSG_HEAD2 h;			// C1:FA:10
	BYTE btType;			// 0x04 0..4: format of the line (other values: no text of its own)
	BYTE btColorR;			// 0x05
	BYTE btColorG;			// 0x06
	BYTE btColorB;			// 0x07
	char szTag[50];			// 0x08 "[tag]" of type 1
	char szPrefix[20];		// 0x3A text before the name (types 0, 1, 3), "[text]" after the message (type 4)
	char szName[10];		// 0x4E
	char szMessage[100];	// 0x58 escaped for the HTML from its second character
};
static_assert(sizeof(PMSG_CHAT_RECV) == 0xBC, "PMSG_CHAT_RECV");

// C1 FA:90 / FA:91 client -> GS: add / remove stat points (dump 10D77C50 / 10D77C90, GS port PMSG_REQ_MASS_STATS)
struct PMSG_MASS_STATS_REQ
{
	PBMSG_HEAD2 h;			// C1:FA:90 / C1:FA:91, size 7
	BYTE btType;			// 0x04 eAddStatsType (UIAddStats.h)
	WORD wCount;			// 0x05 points
};
static_assert(sizeof(PMSG_MASS_STATS_REQ) == 7, "PMSG_MASS_STATS_REQ");

// C1 FA:21 client -> GS: player ranking of every class (dump 10D77CD0, UIRankingPanelV2 Players tab)
struct PMSG_PLAYER_RANKING_REQ
{
	PBMSG_HEAD2 h;			// C1:FA:21, size 4
};
static_assert(sizeof(PMSG_PLAYER_RANKING_REQ) == 4, "PMSG_PLAYER_RANKING_REQ");

// C1 FA:22 client -> GS: player ranking of one class (dump 10DB2F30)
struct PMSG_PLAYER_RANKING_CLASS_REQ
{
	PBMSG_HEAD2 h;			// C1:FA:22, size 5
	BYTE btClass;			// 0x04 drop down value 0..15 (the classes of the main texts 0x14..0x1A92, MAX_RANKING_PLAYER_CLASS)
};
static_assert(sizeof(PMSG_PLAYER_RANKING_CLASS_REQ) == 5, "PMSG_PLAYER_RANKING_CLASS_REQ");

// C1 FA:23 client -> GS: event ranking (dump 10D779F0, GS port PMSG_REQ_EVENT_RANKING / CGReqEventRanking)
struct PMSG_EVENT_RANKING_REQ
{
	PBMSG_HEAD2 h;			// C1:FA:23, size 6
	BYTE btType;			// 0x04 eEventRankingType (UIRankingPanelV2.h)
	BYTE btLevel;			// 0x05 level of the event (drop down value), 0 for the types without levels
};
static_assert(sizeof(PMSG_EVENT_RANKING_REQ) == 6, "PMSG_EVENT_RANKING_REQ");

// C2 FA:21 / FA:22 GS -> client: player ranking, iCount PMSG_PLAYER_RANKING after it (dump 10D7B970 / 10D7A670)
struct PMSG_PLAYER_RANKING_RECV
{
	PWMSG_HEAD2 h;			// C2:FA:21 / C2:FA:22
	BYTE btUnused[3];		// 0x05 not read
	int iCount;				// 0x08
};
static_assert(sizeof(PMSG_PLAYER_RANKING_RECV) == 12, "PMSG_PLAYER_RANKING_RECV");

// dump 10D7B970 / 10D7A670: one player of C2 FA:21 / FA:22 (0x28 bytes)
struct PMSG_PLAYER_RANKING
{
	BYTE btUnused00;		// 0x00 not read
	char szName[11];		// 0x01 UTF-8 (CLanguage::GetTextUtf8)
	char szGuild[9];		// 0x0C UTF-8, shown as "[guild] name" when longer than 1 byte
	BYTE btClass;			// 0x15 class code of GameProtocol::GetClassText
	BYTE btUnused16[2];		// 0x16
	int iLevel;				// 0x18
	int iResets;			// 0x1C
	BYTE btUnused20[4];		// 0x20 not read
	WORD wMap;				// 0x24 map of GameProtocol::GetMapText
	BYTE btUnused26[2];		// 0x26
};
static_assert(sizeof(PMSG_PLAYER_RANKING) == 0x28, "PMSG_PLAYER_RANKING");

// C2 FA:23 GS -> client: event ranking, iCount entries of the type after it (dump 10D7AD00, GS port PMSG_ANS_EVENT_RANKING)
struct PMSG_EVENT_RANKING_RECV
{
	PWMSG_HEAD2 h;			// C2:FA:23
	BYTE btType;			// 0x05 eEventRankingType
	BYTE btLevel;			// 0x06 not read by the client
	BYTE btUnused;			// 0x07
	int iCount;				// 0x08
};
static_assert(sizeof(PMSG_EVENT_RANKING_RECV) == 12, "PMSG_EVENT_RANKING_RECV");

// dump 10D7AD00 type 0, Blood Castle (0x20 bytes; the GS port forwards the entries of the ExDataServer without a layout)
struct PMSG_RANKING_BLOOD_CASTLE
{
	char szName[11];		// 0x00 UTF-8
	BYTE btClass;			// 0x0B
	BYTE btUnused0C[4];		// 0x0C not read
	__int64 iPoints;		// 0x10
	int iPlayCount;			// 0x18
	BYTE btUnused1C[4];		// 0x1C not read
};
static_assert(sizeof(PMSG_RANKING_BLOOD_CASTLE) == 0x20, "PMSG_RANKING_BLOOD_CASTLE");

// dump 10D7AD00 type 1, Devil Square (0x18 bytes)
struct PMSG_RANKING_DEVIL_SQUARE
{
	char szName[11];		// 0x00 UTF-8
	BYTE btClass;			// 0x0B
	BYTE btUnused0C[4];		// 0x0C not read
	__int64 iPoints;		// 0x10
};
static_assert(sizeof(PMSG_RANKING_DEVIL_SQUARE) == 0x18, "PMSG_RANKING_DEVIL_SQUARE");

// dump 10D7AD00 type 2, Chaos Castle (0x28 bytes)
struct PMSG_RANKING_CHAOS_CASTLE
{
	char szName[11];		// 0x00 UTF-8
	BYTE btClass;			// 0x0B
	int iPvpKills;			// 0x0C
	int iPveKills;			// 0x10
	BYTE btUnused14[4];		// 0x14 not read
	__int64 iExperience;	// 0x18
	int iWinCount;			// 0x20
	BYTE btUnused24[4];		// 0x24 not read
};
static_assert(sizeof(PMSG_RANKING_CHAOS_CASTLE) == 0x28, "PMSG_RANKING_CHAOS_CASTLE");

// dump 10D7AD00 type 3, Illusion Temple (0x30 bytes)
struct PMSG_RANKING_ILLUSION_TEMPLE
{
	char szName[11];		// 0x00 UTF-8
	BYTE btClass;			// 0x0B
	int iWins;				// 0x0C
	__int64 iScore;			// 0x10
	int iKills;				// 0x18
	int iRelics;			// 0x1C
	int iStorage;			// 0x20
	int iStatues;			// 0x24
	int iPlayCount;			// 0x28
	BYTE btUnused2C[4];		// 0x2C not read
};
static_assert(sizeof(PMSG_RANKING_ILLUSION_TEMPLE) == 0x30, "PMSG_RANKING_ILLUSION_TEMPLE");

// dump 10D7AD00 type 4, Last Man Standing (0x1C bytes)
struct PMSG_RANKING_LAST_MAN_STANDING
{
	char szName[11];		// 0x00 UTF-8
	BYTE btClass;			// 0x0B
	int iWins;				// 0x0C
	int iLoses;				// 0x10
	int iKills;				// 0x14
	int iDeaths;			// 0x18
};
static_assert(sizeof(PMSG_RANKING_LAST_MAN_STANDING) == 0x1C, "PMSG_RANKING_LAST_MAN_STANDING");

// dump 10D7AD00 types 5 (Arca Battle) and 6 (Castle Siege kills), 0x20 bytes
struct PMSG_RANKING_KILLS
{
	char szName[11];		// 0x00 UTF-8
	char szGuild[9];		// 0x0B UTF-8
	BYTE btClass;			// 0x14
	BYTE btUnused15[3];		// 0x15
	int iKills;				// 0x18
	int iDeaths;			// 0x1C
};
static_assert(sizeof(PMSG_RANKING_KILLS) == 0x20, "PMSG_RANKING_KILLS");

// dump 10D7AD00 type 7, Castle Siege times (0x28 bytes)
struct PMSG_RANKING_CASTLE_SIEGE_TIME
{
	char szName[11];		// 0x00 UTF-8
	char szGuild[9];		// 0x0B UTF-8
	BYTE btClass;			// 0x14
	BYTE btUnused15[3];		// 0x15
	__int64 iCrownTime;		// 0x18
	__int64 iSwitchTime;	// 0x20
};
static_assert(sizeof(PMSG_RANKING_CASTLE_SIEGE_TIME) == 0x28, "PMSG_RANKING_CASTLE_SIEGE_TIME");

// C1 FA:2F client -> GS: claim a daily reward (dump 10D779A0, UIDailyReward 10D94B70)
struct PMSG_DAILY_REWARD_REQ
{
	PBMSG_HEAD2 h;			// C1:FA:2F, size 12
	int iType;				// 0x04 eDailyRewardType (UIDailyReward.h)
	int iValue;				// 0x08 day 1..31, week 0..3, month tm_mon + 1
};
static_assert(sizeof(PMSG_DAILY_REWARD_REQ) == 12, "PMSG_DAILY_REWARD_REQ");

// C1 FA:2E GS -> client: rewards of the month (dump 10D7A580)
struct PMSG_DAILY_REWARD_LIST_RECV
{
	PBMSG_HEAD2 h;			// C1:FA:2E
	BYTE btAvailable;		// 0x04 0: no rewards this month (every cell status 0, text 26)
	BYTE btStatus[36];		// 0x05 eDailyRewardStatus of the cells: days 0..30, weeks 31..34, month 35
};
static_assert(sizeof(PMSG_DAILY_REWARD_LIST_RECV) == 41, "PMSG_DAILY_REWARD_LIST_RECV");

// C1 FA:2F GS -> client: result of a claim (dump 10D78AD0)
struct PMSG_DAILY_REWARD_RESULT_RECV
{
	PBMSG_HEAD2 h;			// C1:FA:2F
	int iResult;			// 0x04 0 success, -1..-9 errors (texts 17..25 / 27), another value no message
	int iValue;				// 0x08 "%d" of the results -5 (level) and -9 (online hours)
};
static_assert(sizeof(PMSG_DAILY_REWARD_RESULT_RECV) == 12, "PMSG_DAILY_REWARD_RESULT_RECV");

// C1 FA:2B / FA:2C / FA:2D client -> GS: buy or upgrade a bank, deposit, withdraw (dump 10D77A30 / 10D77A80 / 10D77AD0)
struct PMSG_ITEM_BANK_REQ
{
	PBMSG_HEAD2 h;			// C1:FA:2B / C1:FA:2C / C1:FA:2D, size 12
	int iType;				// 0x04 Type of the bank (ItemBank.bmd)
	int iValue;				// 0x08 FA:2B level to buy (0 a new bank, else the upgrade level), FA:2C / 2D amount
};
static_assert(sizeof(PMSG_ITEM_BANK_REQ) == 12, "PMSG_ITEM_BANK_REQ");

// C1 FA:2B / FA:2C / FA:2D GS -> client: result of a purchase / deposit / withdraw (dump 10D78DE0 / 10D79030 / 10D791F0)
struct PMSG_ITEM_BANK_RESULT_RECV
{
	PBMSG_HEAD2 h;			// C1:FA:2B / C1:FA:2C / C1:FA:2D
	int iType;				// 0x04 Type of the bank
	int iValue;				// 0x08 FA:2B level of the bank, FA:2C / 2D items stored
	int iResult;			// 0x0C 0 / 1 success (FA:2B: 0 a new bank, 1 an upgrade), negative: a message
};
static_assert(sizeof(PMSG_ITEM_BANK_RESULT_RECV) == 16, "PMSG_ITEM_BANK_RESULT_RECV");

// C2 FA:2A GS -> client: the banks of the character, iCount PMSG_ITEM_BANK after it (dump 10D7A610)
struct PMSG_ITEM_BANK_LIST_RECV
{
	PWMSG_HEAD2 h;			// C2:FA:2A
	BYTE btUnused[3];		// 0x05 not read
	int iCount;				// 0x08 at most 300 (the dump does not check it)
};
static_assert(sizeof(PMSG_ITEM_BANK_LIST_RECV) == 12, "PMSG_ITEM_BANK_LIST_RECV");

// dump 10D7A610: one bank of C2 FA:2A (CItemBankInfo::Set)
struct PMSG_ITEM_BANK
{
	int iType;				// 0x00
	int iLevel;				// 0x04
	int iCount;				// 0x08
};
static_assert(sizeof(PMSG_ITEM_BANK) == 12, "PMSG_ITEM_BANK");

#pragma pack(pop)

#define RANKING_GUILD_MIN_LENGTH	1			// dump 10D7A75F: longer guild names are shown before the name
#define RANKING_MISSING_MAP_NAME	"Missing Map Name (%d)"	// dump 10E8B270
#define RANKING_MAP_TEXT_SIZE		64			// dump 10D72F3D / 10D72F55

#define CHAT_TEXT_SIZE				0x400		// dump 10D79AE6: buffer of the HTML line
#define CHAT_LUA_TYPE				0x65		// dump 10D79C27: "type" of AddChatInfo
#define MAIN_CHAT_OBJECT			0x0209609C	// object of 0x69B798 (returns the Lua UI object of AddChatInfo)
#define MAIN_CHAT_UI				0x0069B798

#define MAIN_B2_VALUE				0x00F96D69	// DWORD operand of the main code written by S2C B2 (dump 10D79DA0)

class GameProtocol
{
public:
	GameProtocol();
	virtual ~GameProtocol();

	bool ProtocolCorePre(BYTE* lpMsg, BYTE btHead, int iSize, int iEnc);	// dump 10D77F50
	bool ProtocolCorePost(BYTE* lpMsg, BYTE btHead, int iSize, int iEnc);	// dump 10D7CC40

	void SendJoinIdPass(const char* lpszId, const char* lpszPass, DWORD dwTickCount, const BYTE* lpVersion, const BYTE* lpSerial);	// see GameProtocol.cpp
	void CGJoinIdPassRequest(PMSG_IDPASS_MAIN* lpMsg);				// dump 10D77D60
	void CGReqMapSvrAuth(PMSG_REQ_MAPSERVERAUTH_MAIN* lpMsg);		// dump 10D77BA0
	void CGLiveClient(PMSG_CLIENTTIME_MAIN* lpMsg);				// dump 10D77840
	void CGAttack(PMSG_ATTACK* lpMsg);								// dump 10D77740
	void CGSendProcessId();										// dump 10D77EB0
	void CGSendBF0D();												// dump 10D7A530
	void CGCustomMenuSend(BYTE btType);								// dump 10D77CF0
	void CGLevelUpPointAddSend(BYTE btType, WORD wCount);			// dump 10D77C50 (C1 FA:90)
	void CGLevelUpPointRemoveSend(BYTE btType, WORD wCount);		// dump 10D77C90 (C1 FA:91)
	void CGPlayerRankingSend();										// dump 10D77CD0 (C1 FA:21)
	void CGPlayerRankingClassSend(BYTE btClass);					// part of UIRankingPanelV2 10DB2F30 (C1 FA:22)
	void CGEventRankingSend(BYTE btType, BYTE btLevel);				// dump 10D779F0 (C1 FA:23)
	void CGDailyRewardSend(int iType, int iValue);					// dump 10D779A0 (C1 FA:2F)
	void CGItemBankPurchaseSend(int iType, int iLevel);				// dump 10D77A30 (C1 FA:2B)
	void CGItemBankDepositSend(int iType, int iCount);				// dump 10D77A80 (C1 FA:2C)
	void CGItemBankWithdrawSend(int iType, int iCount);				// dump 10D77AD0 (C1 FA:2D)
	void PostNotice(const char* lpszText);							// dump 10D7CB90 (fake S2C C1 0D)

	void GCPlayerRankingRecv(PMSG_PLAYER_RANKING_RECV* lpMsg, int iSize);		// dump 10D7B970 (C2 FA:21) / 10D7A670 (C2 FA:22)
	void GCEventRankingRecv(PMSG_EVENT_RANKING_RECV* lpMsg, int iSize);		// dump 10D7AD00 (C2 FA:23)
	static std::string GetClassText(BYTE btClass);					// dump 10D72610
	static std::string GetMapText(int iMap);						// dump 10D72F10
	void GCDailyRewardListRecv(PMSG_DAILY_REWARD_LIST_RECV* lpMsg);	// dump 10D7A580 (C1 FA:2E)
	void GCDailyRewardResultRecv(PMSG_DAILY_REWARD_RESULT_RECV* lpMsg);	// dump 10D78AD0 (C1 FA:2F)
	void GCDailyRewardOpenRecv();									// dump 10D78D70 (C1 FA:30)
	void GCItemBankPurchaseRecv(PMSG_ITEM_BANK_RESULT_RECV* lpMsg);	// dump 10D78DE0 (C1 FA:2B)
	void GCItemBankDepositRecv(PMSG_ITEM_BANK_RESULT_RECV* lpMsg);	// dump 10D79030 (C1 FA:2C)
	void GCItemBankWithdrawRecv(PMSG_ITEM_BANK_RESULT_RECV* lpMsg);	// dump 10D791F0 (C1 FA:2D)
	void GCItemBankListRecv(PMSG_ITEM_BANK_LIST_RECV* lpMsg, int iSize);		// dump 10D7A610 (C2 FA:2A)

	void GCCharacterInfoRecv(BYTE* lpMsg);							// dump 10D795E0 (C1 41:08, attack key part)
	void GCServerAddressRecv(BYTE* lpMsg);							// dump 10D7A1B0 (C1 26:00)
	void GCItemTypeHookRecv();										// dump 10D771D0 (C1 FA:A4)
	void GCChatRecv(PMSG_CHAT_RECV* lpMsg);							// dump 10D79700 (C1 FA:10)
	void GCWindowResetRecv();										// dump 10D75600 (C2 71:15, [Test] Key1)

	void GCSessionDataRecv(PMSG_ANS_PLATFORM_HANDSHAKE* lpMsg);		// dump 10D7A480 (C1 FA:01, virtualized)
	void GCPluginConfigRecv(PMSG_CLIENT_PLUGIN_CONFIG* lpMsg);		// dump 10D7C810 (C3 FA:AA, virtualized)
	void GCClientConfigRecv(PMSG_CLIENT_CONFIG* lpMsg);				// dump 10D7C430 (C3 FA:A1, virtualized)

	static void GetHWID(BYTE* lpHWID);								// dump 10D35A60 (virtualized)
	static void SignHWID(const BYTE* lpHWID, const BYTE* lpSessionData, BYTE* lpSignature);	// dump 10D357C0 (virtualized)

	BYTE m_SessionData[SESSION_DATA_SIZE];	// dump 10F98E64 (a global of the dump, beside the object 10EDFC8C): set by FA:01,
											// zero until the first FA:01 (.bss), read only by the three F3:03 builders
};

extern GameProtocol gGameProtocol;	// dump 10EDFC8C

#endif
