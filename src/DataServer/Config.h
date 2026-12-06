//////////////////////////////////////////////////////////////////////
// Config.h
// S22: CConfig of the dump (object g_Config 1400BC5C0, RTTI .?AVCConfig@@, 0x2D0 bytes).
// Everything comes from `.\config.ini` (9.5: `.\IGCDS.ini` with [SETTINGS] / [SQL] / [GensSystem]).
// The dump reads it with CSimpleIniA (GetLongValue 14000C7A0, GetValue 14000C5E0, GetBoolValue 14000C8A0).
#ifndef CONFIG_H
#define CONFIG_H

#pragma once

#include <string>

enum ePASSWORD_ENCRYPT_TYPE
{
	PWENC_NONE = 0,
	PWENC_WZMD5 = 1,
	PWENC_MD5 = 2,
	PWENC_SHA256 = 3,
};

class CConfig
{
public:
	CConfig();
	virtual ~CConfig();					// 14000AE50

	void ReadAll();						// 14000AF80
	void ReadCommon();					// 14000AFD0 [Common] (virtualized in the dump)
	void ReadSQL();						// 14000B2F0 [SQL] (virtualized in the dump)
	void ReadJoinServer();				// 14000B560 [JoinServer]
	void ReadDataServer();				// 14000B960 [DataServer]
	void ReadExDataServer();			// 14000C140 [ExDataServer]
	void ReadExternalFiles();			// 14000C370: MapServerInfo, AllowedIPList, Gens, MuHelper, MonsterSoul, RealmItemDrop

	const char * GetPasswordEncryptName() const;

	// [Common]
	bool IsBattleCoreServer;			// +0x008 IsBattleCoreServer (0)
	bool UseJoinServer;					// +0x009 UseJoinServer (1)
	bool UseDataServer;					// +0x00A UseDataServer (1)
	bool UseExDataServer;				// +0x00B UseExDataServer (1)
	WORD JoinServerPort;				// +0x00C JoinServerPort (56970)
	WORD DataServerPort;				// +0x00E DataServerPort (56960)
	WORD ExDataServerPort;				// +0x010 ExDataServerPort (56906)
	std::string ChatServerIP;			// +0x018 ChatServerIP ("127.0.0.1")
	WORD ChatServerPort;				// +0x038 ChatServerPort (56980)
	std::string MapServerInfoPath;		// +0x040 MapServerInfoPath ("..\Data\MapServerInfo.xml")

	// [SQL]
	std::string CharacterDB;			// +0x060 CharacterDB ("MuOnline"), 9.5 MuOnlineDB
	std::string AccountDB;				// +0x080 AccountDB ("MuOnline"), 9.5 MeMuOnlineDB
	std::string EventDB;				// +0x0A0 EventDB ("Events")
	std::string RankingDB;				// +0x0C0 RankingDB ("Ranking")
	std::string User;					// +0x0E0 User
	std::string Pass;					// +0x100 Pass ("123456")
	std::string SQLServerName;			// +0x120 SQLServerName ("(local)")
	bool DisplayAllQueries;				// +0x140 DisplayAllQueries (0): queries also in the log view

	// [JoinServer]
	int PasswordEncryptType;			// +0x148 PasswordEncryptType (0) ePASSWORD_ENCRYPT_TYPE
	std::string PasswordEncryptSalt;	// +0x150 PasswordEncryptSalt ("1234567890"), PWENC_SHA256
	bool AccountVerifyEnable;			// +0x170 AccountVerifyEnable (0)
	std::string AccountVerifyEmailTable;			// +0x178 ("MEMB_INFO")
	std::string AccountVerifyEmailAccNameColumn;	// +0x198 ("memb___id")
	std::string AccountVerifyEmailCheckColumn;		// +0x1B8 ("mail_chek")
	int IPConnectionLimit_General_Group;	// +0x1D8 (5)
	int IPConnectionLimit_OffPlayer_Group;	// +0x1DC (3)
	int HWIDConnectionLimit_General_Group;	// +0x1E0 (5)
	int HWIDConnectionLimit_OffPlayer_Group;	// +0x1E4 (3)
	bool AcceptOnlyExactVIPLevel;		// +0x1E8 (0)
	BYTE IsMuArwen;						// +0x1E9 (0)
	BYTE IsCao4ni;						// +0x1EA (0)
	BYTE IsUseDBConnectMember;			// +0x1EB (0)
	int MAServerCode;					// +0x1EC (0)

	// [DataServer] per class, order MG DL SU RF GL RW SL GC LW LM IK AC CR
	WORD CreateMinLevel[13];			// +0x1F0 <Class>CreateMinLevel
	BYTE EnableCreateCheckType[13];		// +0x20A <Class>EnableCreateCheckType: 0 level, 1 character card
	BYTE EnableCreateSpeedServer[13];	// +0x217 <Class>EnableCreateSpeedServer
	int CharacterDeleteMaxLevel;		// +0x224 (400)
	int CharacterCreateLimitPerDay;		// +0x228 (4)
	bool NexusGRSystem;					// +0x22C (0)
	bool PKClearCooldown;				// +0x22D (0)
	bool IsLimitSystem;					// +0x22E (0)
	bool IsEGQuestSystem;				// +0x22F (0)
	bool IsCustomQuestSystem;			// +0x230 (0)

	// [ExDataServer]
	std::string MuHelperPath;			// +0x238 ("..\Data\MuHelper.xml")
	std::string RealmItemDropPath;		// +0x258 ("..\Data\Items\Drop\ItemDrop_Realm.xml")
	std::string MonsterSoulPath;		// +0x278 ("..\Data\Items\Drop\MonsterSoulConversion.xml")
	int GensRankingUpdateTimeHour;		// +0x298 (2)
	std::string GensRankingPath;		// +0x2A0 ("..\Data\GensSystem.xml")
	int GensReJoinDaysLimit;			// +0x2C0 (7)
	BYTE PersonalStoreCoinType;			// +0x2C4 (0) 0 Zen, 1 WCoin, 2 Goblin Point, 3 Ruud
	int GuildReJoinDaysLimit;			// +0x2C8 (0)
};

// Index of the per class tables of [DataServer]
enum eCONFIG_CREATE_CLASS
{
	CFG_CLASS_MG = 0,
	CFG_CLASS_DL,
	CFG_CLASS_SU,
	CFG_CLASS_RF,
	CFG_CLASS_GL,
	CFG_CLASS_RW,
	CFG_CLASS_SL,
	CFG_CLASS_GC,
	CFG_CLASS_LW,
	CFG_CLASS_LM,
	CFG_CLASS_IK,
	CFG_CLASS_AC,
	CFG_CLASS_CR,
	CFG_CLASS_MAX
};

extern CConfig g_Config;

#endif
