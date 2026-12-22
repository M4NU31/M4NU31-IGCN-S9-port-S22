//////////////////////////////////////////////////////////////////////
// GMMng.h
#ifndef GMMNG_H
#define GMMNG_H

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#define MAX_GM_COMMAND 250	// dump 140409A40: 250 slots, names at CGMMng+3140, codes at +8140, count at +9140
#define MAX_GMCOMMAND_LEN 20
#define MAX_GAME_MASTER 5

#include "user.h"

// Commands.ini, in the order of the S22 loader (dump 140405570, virtualized; names kept in CGMMng +0x219..+0xC2D)
// and of the hidden command loader (dump 140424DE0)
struct COMMANDS_DATA
{
	char PostCMD[20];
	char ItemCMD[20];
	char AddSTRCMD[20];
	char AddAGICMD[20];
	char AddVITCMD[20];
	char AddENECMD[20];
	char AddCMDCMD[20];
	char OnlineCMD[20];
	char PKClearCMD[20];
	char WareCMD[20];
	char MarryProposeCMD[20];
	char MarryAcceptCMD[20];
	char MarryTeleportCMD[20];
	char SkinCMD[20];
	char ForceBCStart[20];
	char ForceDSStart[20];
	char ForceBBTStart[20];
	char ForceCCStart[20];
	char ForceITStart[20];
	char WARCMD[20];
	char FireWorks[20];
	char WatchCMD[20];
	char TraceCMD[20];
	char DisconnectCMD[20];
	char GuildDCCMD[20];
	char MoveCMD[20];
	char MoveGuild[20];
	char StartSoccer[20];
	char StopSoccer[20];
	char EndWar[20];
	char ChatBan[20];
	char UnbanChat[20];
	char SetGW[20];
	char SoccerStart[20];
	char SetRequest[20];
	char SendKundunInfo[20];
	char KundunSetLife[20];
	char ResetCMD[20];
	char SvInfoCMD[20];
	char CharInfoCMD[20];
	char HideCMD[20];
	char UnHideCMD[20];
	char ClearInvCMD[20];
	char ClearEventInvCMD[20];
	char MarryDivorceCMD[20];

	// CRYWOLF & CASTLE SIEGE
	char CrywolfControlCMD[20];
	char CastleSiegeSetOwnerCMD[20];
	char CastleSiegeSetRegisterCMD[20];
	char CastleSiegeSetRegMarkCMD[20];
	char CastleSiegeSetNotifyCMD[20];
	char CastleSiegeSetReadyCMD[20];
	char CastleSiegeSetEndCMD[20];
	char CastleSiegeGetOwnerCMD[20];
	char CastleSiegeGetStateCMD[20];
	char CastleSiegeSetStartCMD[20];
	char CastleSiegeChangeSideCMD[20];

	// KANTURU
	char KanturuSetStandbyCMD[20];
	char KanturuSetMayaCMD[20];
	char KanturuSetTowerCMD[20];
	char ArcaStartCMD[20];	// ARCACMD
	char ArcaStateCMD[20];	// ARCACMD
	char DiscordLinkCMD[20];	// DISCORDLINK

	char BanCharCMD[20];
	char UnBanCharCMD[20];
	char BanAccCMD[20];
	char UnBanAccCMD[20];
	char CrewCMD[20];
	char GlobalPostCMD[20];
	char SetPKCMD[20];
	char OffTradeCMD[20];	// CGMMng +1837, FA:20 button 4
	char DCFriendCMD[20];
	char OffLevelCMD[20];	// CGMMng +1877, FA:20 button 2
	char GremoryGiftCMD[20];
	char ScrambleCMD[20];
	char ChangeItemCMD[20];	// [joinmu]
	char UpgradeItemCMD[20];	// [joinmu]
	char ClearBagCMD[20];	// CGMMng +1997, FA:20 button 1

	// [Hidden] (and [custom] CoinGMCMD)
	char EventTimerCMD[20];
	char ReloadCMD[20];
	char ChangeClassCMD[20];
	char ChangeGPCMD[20];
	char ChangeZENCMD[20];
	char ConditionCMD[20];
	char OptionRemoveCMD[20];
	char TransferCMD[20];
	char TraceGPCMD[20];
	char RecordCMD[20];
	char ZiziChangeCMD[20];
	char CoinGMCMD[20];
	char StatBuyCoinCMD[20];
	char StatBuyGPCMD[20];
	char WPointTransferCMD[20];
	char GPointTransferCMD[20];
	char GrandResetCMD[20];
	char InfoCMD[20];
	char OnlineGPCMD[20];
	char StatResetCMD[20];
	char CustomLockCMD[20];
	char CustomSellCMD[20];

	char PostBanCMD[20];
	char PostUnBanCMD[20];
	char MLResetCMD[20];	// [Hidden] MLReset
	char CommandInfoCMD[20];	// [custom], Plugins\HelperCmd.xml
	char QuestCMD[20];
	char OverlapCMD[20];
	char RegIceWindCMD[20];	// [custom] RegIceWind
	char AutoExchangeSwitchCMD[20];
	char CustomQuestCMD[20];
	char HuntStatusCMD[20];	// [HuntPoint] HuntStatus, Plugins\HuntPointSystem.xml
	char HuntQuestCMD[20];	// [HuntPoint] HuntQuest
	char HuntBattleCMD[20];	// [HuntPoint] HuntBattle
	char AutoStatsCMD[20];	// CGMMng +2837, FA:20 button 6
	char HideIconCMD[20];
	char MonsterSpawnCMD[20];
	char DisableIconCMD[20];
	char AgeCMD[20];
	char MLSFourthResetCMD[20];
	char MLSResetCMD[20];
	char AntiAFKCMD[20];
	char AutoResetCMD[20];
	char RaffleCMD[20];	// [RaffleEvent]
	char LottoCMD[20];
	char HitOrderCMD[20];
	char AutoStatCMD[20];

	// [Hidden], dump 140424DE0
	char HuntShopCMD[20];
	char HuntWareCMD[20];
	char DecSTRCMD[20];
	char DecAGICMD[20];
	char DecVITCMD[20];
	char DecENECMD[20];
	char DecCMDCMD[20];
	char ClassUPCMD[20];

	// S22 custom GM commands (Commands.ini [commands]): /setxxx <character> <value>, ids 600..609
	char SetZenCMD[20];
	char SetRuudCMD[20];
	char SetLevelCMD[20];
	char SetMasterLevelCMD[20];
	char SetStrCMD[20];
	char SetAgiCMD[20];
	char SetVitCMD[20];
	char SetEneCMD[20];
	char SetCmdCMD[20];
	char SetLevelPointsCMD[20];
};

struct GM_DATA
{
	char Name[11];
	char ExpiryDate[20];
	DWORD AuthLevel;
};

class CGMCommand
{

public:

	CGMCommand() // line : 119
	{
		this->Init();
	}	// line : 122

	void Init() // line : 125
	{
		for ( int n = 0; n<  MAX_GM_COMMAND; n++ )
		{
			this->nCmdCode[0] = -1;	// #error Change the Zero for n
		}

		this->count=0;
	}	// line : 128

	void Add(LPSTR command_str, int command_code) // line : 131
	{
		strcpy(this->szCmd[this->count], command_str);
		this->nCmdCode[this->count]=command_code;

		if ( this->count < MAX_GM_COMMAND-1 )
		{
			this->count++;
		}
	}	// line : 135

public:
	
	char szCmd[MAX_GM_COMMAND][MAX_GMCOMMAND_LEN];	// 0
	int nCmdCode[MAX_GM_COMMAND];	// 7D0
	int count;	// 960
};

void PostSend(LPOBJ lpObj, char * szMessage);
void PostSendName(char * szName, char * szMessage, BYTE * btColorRGB);	// dump 140409DB0
void GlobalPostSend(LPOBJ lpObj,int Type,char Sender[20],const char*Message,...);

#define MAX_GM_TRANSFER_TAG	5
#define MAX_GM_CHANGECLASS_TAG	16
#define MAX_GM_RESET_TAG	3

struct GM_STRING_TAG	// dump 22 bytes
{
	WORD wId;
	char szTag[20];
};

class CGMMng
{

public:

	CGMMng();
	virtual ~CGMMng();

	void Init();
	int GetCmd(LPSTR szCmd);
	bool IsCmdAllowedLocked(int iCmd);
	int ManagementProc(LPOBJ lpObj, LPSTR szCmd, int aIndex);
	LPSTR GetTokenString();
	int GetTokenNumber();
	void ManagerInit();
	int  ManagerAdd(LPSTR name, int aIndex);
	void ManagerDel(LPSTR name);
	void BattleInfoSend(LPSTR Name1, BYTE score1, LPSTR Name2, BYTE score2);
	void DataSend(LPBYTE szMsg, int size);
	void LoadCommandFile(LPSTR szFile);	// dump 140405570 + 140424DE0
	void LoadGMFile(LPSTR szFile);
	void LoadStrings(LPSTR szFile);	// dump 140424490, Data\Strings.xml
	LPSTR GetCoinName(int iCoinType);	// TransferCMD tag: 0 WCoin, 1 Goblin Point, 2 Zen, 3 Ruud, 4 Gens contribution
	LPSTR GetCoinTypeName(int iCoinType);	// dump 14046E6D0 / 1406A7A30: coin type 0 Zen, 1 WCoin, 2 Goblin Point, 3 Ruud, else "Zen"

	BOOL CheckTraceMarryCondition(LPOBJ lpObj, LPOBJ lpTargetObj);
	int GetStringTag(LPSTR szTag, int iType);	// dump 1404247F0: Id of a Strings.xml tag (503 transfer coin, 508 class, 514 reset), -1 if none
	LPSTR GetMenuCommandName(BYTE btType);	// FA:20 buttons 1 / 2 / 4 / 6 (dump 140622BD0), NULL for the rest

	// dump CoinMng 1402D3610 / 1402D3700 / 1402D3860: coin 0 WCoin (PlayerData +376), 1 Goblin Point (+380)
	bool CoinCheck(int aIndex, int iCoinType, int iValue, bool bNoMessage);
	bool CoinCharge(int aIndex, int iCoinType, int iValue, LPSTR szFunction, int iReasonText);
	bool CoinAdd(int aIndex, int iCoinType, int iValue, LPSTR szFunction, int iReasonText);
	bool CoinAddByName(LPSTR szName, int iCoinType, int iValue, LPSTR szFunction);	// dump 1402D39C0

	void ClearInventory(LPOBJ lpObj, int iStart, int iEnd);	// dump ManagementProc 418 / 457
	void OpenWarehouse(int aIndex);	// dump CGMMng::OpenWarehouse 140424230
	int DecStatCommand(LPOBJ lpObj, BYTE btStatType);	// dump ManagementProc 509..513
	int StatBuyCommand(LPOBJ lpObj, int iCoinType);	// dump ManagementProc 526 / 527
	int TransferCommand(LPOBJ lpObj, int iCoinType, bool bFree);	// dump ManagementProc 521 / 525 / 530 / 531
	int AutoStatCommand(LPOBJ lpObj);	// dump ManagementProc 566

private:

	CGMCommand cCommand;	// 4
	GM_STRING_TAG m_TransferTag[MAX_GM_TRANSFER_TAG];
	GM_STRING_TAG m_ChangeClassTag[MAX_GM_CHANGECLASS_TAG];
	GM_STRING_TAG m_ResetTag[MAX_GM_RESET_TAG];
	char szManagerName[MAX_GAME_MASTER][11];	// 968
	int ManagerIndex[MAX_GAME_MASTER];	// 9A0
	COMMANDS_DATA m_CommandNames;
	std::vector<GM_DATA> m_GameMasters;

public:

	int WatchTargetIndex;	// 9B4

};

extern CGMMng cManager;

#endif

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

