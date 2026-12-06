//////////////////////////////////////////////////////////////////////
// Config.cpp
// S22: CConfig of the dump. The dump reads `.\config.ini` with CSimpleIniA (GetLongValue / GetValue /
// GetBoolValue); here with GetPrivateProfile*, same defaults and same boolean parsing.
// [Common] and [SQL] are read by virtualized code: keys and string defaults from the string pool of the
// dump (140091ED8..140092050), numeric defaults as the config.ini of the S22 files.
#include "stdafx.h"
#include "Config.h"
#include "TLog.h"
#include "AllowedIPList.h"
#include "MapServerManager.h"
#include "Hooks.h"

#define CONFIG_FILE ".\\config.ini"

CConfig g_Config;

static const char * g_szPasswordEncryptName[4] = { "None", "WZ MD5", "MD5", "SHA256" };	// 140091EA8

// CSimpleIniA::GetBoolValue (14000C8A0): '1' 't' 'y' 'on' -> true, '0' 'f' 'n' 'of' -> false, else default
static bool ConfigReadBool(const char * szSection, const char * szKey, bool bDefault)
{
	char szValue[16] = { 0 };

	GetPrivateProfileString(szSection, szKey, "", szValue, sizeof(szValue), CONFIG_FILE);

	switch ( szValue[0] )
	{
		case '1': case 't': case 'T': case 'y': case 'Y':
			return true;

		case '0': case 'f': case 'F': case 'n': case 'N':
			return false;

		case 'o': case 'O':
			if ( szValue[1] == 'n' || szValue[1] == 'N' ) return true;
			if ( szValue[1] == 'f' || szValue[1] == 'F' ) return false;
			break;
	}

	return bDefault;
}

// CSimpleIniA::GetLongValue (14000C7A0)
static int ConfigReadInt(const char * szSection, const char * szKey, int iDefault)
{
	return (int)GetPrivateProfileInt(szSection, szKey, iDefault, CONFIG_FILE);
}

// CSimpleIniA::GetValue (14000C5E0). The S22 config.ini writes the paths with "\\"; CSimpleIni keeps
// them as they are and Windows accepts the double separator, so they are kept too.
static std::string ConfigReadString(const char * szSection, const char * szKey, const char * szDefault)
{
	char szValue[512] = { 0 };

	GetPrivateProfileString(szSection, szKey, szDefault, szValue, sizeof(szValue), CONFIG_FILE);

	return std::string(szValue);
}

// 14000AC10
CConfig::CConfig()
{
	this->IsBattleCoreServer = false;
	this->UseJoinServer = true;
	this->UseDataServer = true;
	this->UseExDataServer = true;
	this->JoinServerPort = 56970;
	this->DataServerPort = 56960;
	this->ExDataServerPort = 56906;
	this->ChatServerPort = 56980;
	this->DisplayAllQueries = false;
	this->PasswordEncryptType = PWENC_NONE;
	this->AccountVerifyEnable = false;
	this->IPConnectionLimit_General_Group = 5;
	this->IPConnectionLimit_OffPlayer_Group = 3;
	this->HWIDConnectionLimit_General_Group = 5;
	this->HWIDConnectionLimit_OffPlayer_Group = 3;
	this->AcceptOnlyExactVIPLevel = false;
	this->IsMuArwen = 0;
	this->IsCao4ni = 0;
	this->IsUseDBConnectMember = 0;
	this->MAServerCode = 0;
	memset(this->CreateMinLevel, 0, sizeof(this->CreateMinLevel));
	memset(this->EnableCreateCheckType, 0, sizeof(this->EnableCreateCheckType));
	memset(this->EnableCreateSpeedServer, 0, sizeof(this->EnableCreateSpeedServer));
	this->CharacterDeleteMaxLevel = 400;
	this->CharacterCreateLimitPerDay = 4;
	this->NexusGRSystem = false;
	this->PKClearCooldown = false;
	this->IsLimitSystem = false;
	this->IsEGQuestSystem = false;
	this->IsCustomQuestSystem = false;
	this->GensRankingUpdateTimeHour = 2;
	this->GensReJoinDaysLimit = 7;
	this->PersonalStoreCoinType = 0;
	this->GuildReJoinDaysLimit = 0;
}

// 14000AE90
CConfig::~CConfig()
{
}

const char * CConfig::GetPasswordEncryptName() const
{
	if ( this->PasswordEncryptType < PWENC_NONE || this->PasswordEncryptType > PWENC_SHA256 )
	{
		return g_szPasswordEncryptName[PWENC_NONE];
	}

	return g_szPasswordEncryptName[this->PasswordEncryptType];
}

// 14000AF80: [Common], [SQL] and the section of each enabled module
void CConfig::ReadAll()
{
	this->ReadCommon();
	this->ReadSQL();

	if ( this->UseJoinServer == true )
	{
		this->ReadJoinServer();
	}

	if ( this->UseDataServer == true )
	{
		this->ReadDataServer();
	}

	if ( this->UseExDataServer == true )
	{
		this->ReadExDataServer();
	}

	this->ReadExternalFiles();
}

// 14000AFD0 (virtualized)
void CConfig::ReadCommon()
{
	this->IsBattleCoreServer = ConfigReadBool("Common", "IsBattleCoreServer", false);
	this->UseJoinServer = ConfigReadBool("Common", "UseJoinServer", true);
	this->UseDataServer = ConfigReadBool("Common", "UseDataServer", true);
	this->UseExDataServer = ConfigReadBool("Common", "UseExDataServer", true);
	this->JoinServerPort = ConfigReadInt("Common", "JoinServerPort", 56970);
	this->DataServerPort = ConfigReadInt("Common", "DataServerPort", 56960);
	this->ExDataServerPort = ConfigReadInt("Common", "ExDataServerPort", 56906);
	this->ChatServerIP = ConfigReadString("Common", "ChatServerIP", "127.0.0.1");
	this->ChatServerPort = ConfigReadInt("Common", "ChatServerPort", 56980);
	this->MapServerInfoPath = ConfigReadString("Common", "MapServerInfoPath", "..\\Data\\MapServerInfo.xml");
}

// 14000B2F0 (virtualized)
void CConfig::ReadSQL()
{
	this->CharacterDB = ConfigReadString("SQL", "CharacterDB", "MuOnline");
	this->AccountDB = ConfigReadString("SQL", "AccountDB", "MuOnline");
	this->EventDB = ConfigReadString("SQL", "EventDB", "Events");
	this->RankingDB = ConfigReadString("SQL", "RankingDB", "Ranking");
	this->User = ConfigReadString("SQL", "User", "sa");
	this->Pass = ConfigReadString("SQL", "Pass", "123456");
	this->SQLServerName = ConfigReadString("SQL", "SQLServerName", "(local)");
	this->DisplayAllQueries = ConfigReadBool("SQL", "DisplayAllQueries", false);
}

// 14000B560
void CConfig::ReadJoinServer()
{
	this->PasswordEncryptType = ConfigReadInt("JoinServer", "PasswordEncryptType", 0);
	this->PasswordEncryptSalt = ConfigReadString("JoinServer", "PasswordEncryptSalt", "1234567890");
	this->AccountVerifyEnable = ConfigReadBool("JoinServer", "AccountVerifyEnable", false);
	this->AccountVerifyEmailTable = ConfigReadString("JoinServer", "AccountVerifyEmailTable", "MEMB_INFO");
	this->AccountVerifyEmailAccNameColumn = ConfigReadString("JoinServer", "AccountVerifyEmailAccNameColumn", "memb___id");
	this->AccountVerifyEmailCheckColumn = ConfigReadString("JoinServer", "AccountVerifyEmailCheckColumn", "mail_chek");
	this->IPConnectionLimit_General_Group = ConfigReadInt("JoinServer", "IPConnectionLimit_General_Group", 5);
	this->IPConnectionLimit_OffPlayer_Group = ConfigReadInt("JoinServer", "IPConnectionLimit_OffPlayer_Group", 3);
	this->HWIDConnectionLimit_General_Group = ConfigReadInt("JoinServer", "HWIDConnectionLimit_General_Group", 5);
	this->HWIDConnectionLimit_OffPlayer_Group = ConfigReadInt("JoinServer", "HWIDConnectionLimit_OffPlayer_Group", 3);
	this->AcceptOnlyExactVIPLevel = ConfigReadBool("JoinServer", "AcceptOnlyExactVIPLevel", false);
	this->IsMuArwen = ConfigReadInt("JoinServer", "IsMuArwen", 0) != 0;
	this->IsCao4ni = ConfigReadInt("JoinServer", "IsCao4ni", 0) != 0;
	this->MAServerCode = ConfigReadInt("JoinServer", "MAServerCode", 0);
	this->IsUseDBConnectMember = ConfigReadInt("JoinServer", "IsUseDBConnectMember", 0) != 0;

	g_Log.AddC(LOG_MAIN, TColor::Yellow, "Password Encrypt Type: %s", this->GetPasswordEncryptName());

	if ( this->PasswordEncryptType == PWENC_SHA256 )
	{
		g_Log.AddC(LOG_MAIN, TColor::Yellow, "Password Salt: %s", this->PasswordEncryptSalt.c_str());
	}

	g_Log.AddC(LOG_MAIN, TColor::Yellow, "Current Global Connections Limit (IP) per ServerGroup, General: %d OffPlayer: (%d)", this->IPConnectionLimit_General_Group, this->IPConnectionLimit_OffPlayer_Group);
	g_Log.AddC(LOG_MAIN, TColor::Yellow, "Current Global Connections Limit (HWID) per ServerGroup, General: %d OffPlayer: (%d)", this->HWIDConnectionLimit_General_Group, this->HWIDConnectionLimit_OffPlayer_Group);
	g_Log.AddC(LOG_MAIN, TColor::Green, "JoinServer configuration load OK");
}

// 14000B960
void CConfig::ReadDataServer()
{
	static const char * szClass[CFG_CLASS_MAX] = { "MagicGladiator", "DarkLord", "Summoner", "RageFighter", "GrowLancer", "RuneWizard",
		"Slayer", "GunCrusher", "LightWizard", "LemuriaMage", "IllusionKnight", "Alchemist", "Crusader" };
	static const int iMinLevel[CFG_CLASS_MAX] = { 220, 250, 1, 200, 200, 1, 1, 1, 1, 1, 1, 1, 1 };
	static const int iCheckType[CFG_CLASS_MAX] = { 0, 0, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0 };
	static const int iSpeedServer[CFG_CLASS_MAX] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1 };

	char szKey[64];

	for ( int i = 0; i < CFG_CLASS_MAX; i++ )
	{
		sprintf_s(szKey, "%sCreateMinLevel", szClass[i]);
		this->CreateMinLevel[i] = ConfigReadInt("DataServer", szKey, iMinLevel[i]);
	}

	for ( int i = 0; i < CFG_CLASS_MAX; i++ )
	{
		sprintf_s(szKey, "%sEnableCreateCheckType", szClass[i]);
		this->EnableCreateCheckType[i] = ConfigReadInt("DataServer", szKey, iCheckType[i]);
	}

	for ( int i = 0; i < CFG_CLASS_MAX; i++ )
	{
		sprintf_s(szKey, "%sEnableCreateSpeedServer", szClass[i]);
		this->EnableCreateSpeedServer[i] = ConfigReadInt("DataServer", szKey, iSpeedServer[i]) != 0;
	}

	this->CharacterDeleteMaxLevel = ConfigReadInt("DataServer", "CharacterDeleteMaxLevel", 400);
	this->CharacterCreateLimitPerDay = ConfigReadInt("DataServer", "CharacterCreateLimitPerDay", 4);
	this->NexusGRSystem = ConfigReadBool("DataServer", "NexusGRSystem", false);
	this->PKClearCooldown = ConfigReadBool("DataServer", "PKClearCooldown", false);
	this->IsLimitSystem = ConfigReadBool("DataServer", "IsLimitSystem", false);
	this->IsEGQuestSystem = ConfigReadBool("DataServer", "IsEGQuestSystem", false);
	this->IsCustomQuestSystem = ConfigReadBool("DataServer", "IsCustomQuestSystem", false);

	g_Log.AddC(LOG_MAIN, TColor::Yellow, "Character Delete Max Level: %d", this->CharacterDeleteMaxLevel);
	g_Log.AddC(LOG_MAIN, TColor::Yellow, "Character Create Limit Per Day: %d", this->CharacterCreateLimitPerDay);
	g_Log.AddC(LOG_MAIN, TColor::Green, "DataServer configuration load OK");
}

// 14000C140
void CConfig::ReadExDataServer()
{
	this->MuHelperPath = ConfigReadString("ExDataServer", "MuHelperPath", "..\\Data\\MuHelper.xml");
	this->RealmItemDropPath = ConfigReadString("ExDataServer", "RealmItemDropPath", "..\\Data\\Items\\Drop\\ItemDrop_Realm.xml");
	this->MonsterSoulPath = ConfigReadString("ExDataServer", "MonsterSoulPath", "..\\Data\\Items\\Drop\\MonsterSoulConversion.xml");
	this->GensRankingUpdateTimeHour = ConfigReadInt("ExDataServer", "GensRankingUpdateTimeHour", 2);
	this->GensRankingPath = ConfigReadString("ExDataServer", "GensRankingPath", "..\\Data\\GensSystem.xml");
	this->GensReJoinDaysLimit = ConfigReadInt("ExDataServer", "GensReJoinDaysLimit", 7);
	this->PersonalStoreCoinType = ConfigReadInt("ExDataServer", "PersonalStoreCoinType", 0);
	this->GuildReJoinDaysLimit = ConfigReadInt("ExDataServer", "GuildReJoinDaysLimit", 0);

	g_Log.AddC(LOG_MAIN, TColor::Green, "ExDataServer configuration load OK");
}

// 14000C370 (also menu "Reload External Files"): MapServerInfo, AllowedIPList and the data files of the
// ExDataServer modules (only with UseExDataServer and outside BattleCore mode)
void CConfig::ReadExternalFiles()
{
	g_MapServerManager.LoadMapData((char *)this->MapServerInfoPath.c_str());
	g_AllowedIPList.Load();

	if ( this->UseExDataServer == true && this->IsBattleCoreServer == false )
	{
		ExDBGensLoadFile(this->GensRankingPath.c_str());
		ExDBSubsystemsLoadFiles();
	}
}
