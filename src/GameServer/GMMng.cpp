//////////////////////////////////////////////////////////////////////
// GMMng.cpp
#include "stdafx.h"
#include "LastManStanding.h"
#include "HuntPointSystem.h"
#include "IceWindValley.h"
#include "RaffleEvent.h"
#include "AntiLag.h"
#include "ScrambleWords.h"
#include "ResetSystem.h"
#include "PersonalStore.h"
#include "GMMng.h"
#include "ArcaBattle.h"	// ARCACMD
#include "DiscordLink.h"	// DISCORDLINK
#include "LogToFile.h"
#include "TLog.h"
#include "GameMain.h"
#include "protocol.h"
#include "winutil.h"
#include "MoveCommand.h"
#include "GuildClass.h"
#include "TNotice.h"
#include "ObjCalCharacter.h"
#include "BattleSoccerManager.h"
#include "giocp.h"
#include "Kanturu.h"
#include "SkillAdditionInfo.h"
#include "RaklionBattleUserMng.h"
#include "BuffEffectSlot.h"
#include "AntiSwear.h"
#include "Marry.h"
#include "MapServerManager.h"
#include "DSProtocol.h"
#include "Crywolf.h"
#include "BloodCastle.h"
#include "BossBattleEvent.h"
#include "DevilSquare.h"
#include "ChaosCastle.h"
#include "configread.h"
#include "PentagramSystem.h"
#include "GensSystem.h"
#include "ImperialGuardian.h"
#include "MasterLevelSkillTreeSystem.h"
#include "ItemSocketOptionSystem.h"
#include "SendNPCInfo.h"
#include "VipSys.h"
#include "SProtocol.h"
#include "MuunSystem.h"
#include "ItemOptionTypeMng.h"
#include "OfflineLevelling.h"
#include "ChaosCastleFinal.h"
#include "ChangeCmd.h"
#include "UpgradeCmd.h"
#include "LuaPlugin.h"
#include "WingCoreSystem.h"
#include "UseItemSystem.h"
#include "CashShop.h"
#include "CustomRankSystem.h"
#include "NoticeSystem.h"
#include "SkillTree4th.h"
#include "MonsterAttr.h"
#include "ClassChangeCmd.h"
#include "ResetCommand.h"
#include "ItemSellPrice.h"
#include "Shop.h"
#include "Labyrinth.h"
#include "ClassQuestZone.h"
#include "InstanceSystem.h"
#include "DevilSquareNormal.h"
#include "CAntiAFK.h"
#include "ItemAutoExchange.h"
#include "ItemOverlapUpgrade.h"
#include "CustomQuest.h"
#include "QuestSystem.h"
#include "MapAttribute.h"
#include "Ferea.h"
#include "NixiesLake.h"
#include "ItemDropControl.h"
#include "EarringAttribute.h"
#include "WingGradedOption.h"
#include "ArtifactSystem.h"
#include "LegendaryItem.h"
#include "PentagramMixSystem.h"
#include "AbilityCard.h"
#include "GremoryCase.h"

CGMMng cManager;
static CLogToFile * CommandLog;

#pragma pack (1)
struct PMSG_STAT_ALL	// C1 FA:91, 19 bytes (dump ManagementProc 552, CResetManager::ProcessReset)
{
	PBMSG_HEAD2 h;
	BYTE btResult;	// 4
	WORD wStrength;	// 5
	WORD wDexterity;	// 7
	WORD wVitality;	// 9
	WORD wEnergy;	// 11
	WORD wLeadership;	// 13
	int iLevelUpPoint;	// 15
};
#pragma pack ()

CGMMng::CGMMng()
{
	this->ManagerInit();
}

CGMMng::~CGMMng()
{
	delete CommandLog;
	return;
}

void CGMMng::LoadCommandFile(LPSTR file)
{
	gIsDropCmd = GetPrivateProfileInt("DropCMD", "Enable", 1, file);
	GetPrivateProfileString("commands", "PostCMD", "/post", m_CommandNames.PostCMD, 20, file);
	GetPrivateProfileString("commands", "ItemCMD", "/item", m_CommandNames.ItemCMD, 20, file);
	GetPrivateProfileString("commands", "AddSTRCMD", "/addstr", m_CommandNames.AddSTRCMD, 20, file);
	GetPrivateProfileString("commands", "AddAGICMD", "/addagi", m_CommandNames.AddAGICMD, 20, file);
	GetPrivateProfileString("commands", "AddVITCMD", "/addvit", m_CommandNames.AddVITCMD, 20, file);
	GetPrivateProfileString("commands", "AddENECMD", "/addene", m_CommandNames.AddENECMD, 20, file);
	GetPrivateProfileString("commands", "AddCMDCMD", "/addcmd", m_CommandNames.AddCMDCMD, 20, file);
	GetPrivateProfileString("commands", "OnlineCMD", "/online", m_CommandNames.OnlineCMD, 20, file);
	GetPrivateProfileString("commands", "PKClearCMD", "/pkclear", m_CommandNames.PKClearCMD, 20, file);
	GetPrivateProfileString("commands", "WareCMD", "/ware", m_CommandNames.WareCMD, 20, file);
	GetPrivateProfileString("commands", "MarryProposeCMD", "/prop", m_CommandNames.MarryProposeCMD, 20, file);
	GetPrivateProfileString("commands", "MarryAcceptCMD", "/accept", m_CommandNames.MarryAcceptCMD, 20, file);
	GetPrivateProfileString("commands", "MarryTeleportCMD", "/huwi", m_CommandNames.MarryTeleportCMD, 20, file);
	GetPrivateProfileString("commands", "SkinCMD", "/skin", m_CommandNames.SkinCMD, 20, file);
	GetPrivateProfileString("commands", "ForceBCStart", "/bcstart", m_CommandNames.ForceBCStart, 20, file);
	GetPrivateProfileString("commands", "ForceDSStart", "/DSstart", m_CommandNames.ForceDSStart, 20, file);
	GetPrivateProfileString("commands", "ForceBBTStart", "/bbtstart", m_CommandNames.ForceBBTStart, 20, file);
	GetPrivateProfileString("commands", "ForceCCStart", "/CCstart", m_CommandNames.ForceCCStart, 20, file);
	GetPrivateProfileString("commands", "ForceITStart", "/ITstart", m_CommandNames.ForceITStart, 20, file);
	GetPrivateProfileString("commands", "WARCMD", "/war", m_CommandNames.WARCMD, 20, file);
	GetPrivateProfileString("commands", "FireWorks", "/fw", m_CommandNames.FireWorks, 20, file);
	GetPrivateProfileString("commands", "WatchCMD", "/watch", m_CommandNames.WatchCMD, 20, file);
	GetPrivateProfileString("commands", "TraceCMD", "/trace", m_CommandNames.TraceCMD, 20, file);
	GetPrivateProfileString("commands", "DisconnectCMD", "/dc", m_CommandNames.DisconnectCMD, 20, file);
	GetPrivateProfileString("commands", "GuildDCCMD", "/gdc", m_CommandNames.GuildDCCMD, 20, file);
	GetPrivateProfileString("commands", "MoveCMD", "/move", m_CommandNames.MoveCMD, 20, file);
	GetPrivateProfileString("commands", "MoveGuild", "/moveguild", m_CommandNames.MoveGuild, 20, file);
	GetPrivateProfileString("commands", "StartSoccer", "/startsoccer", m_CommandNames.StartSoccer, 20, file);
	GetPrivateProfileString("commands", "StopSoccer", "/stopsoccer", m_CommandNames.StopSoccer, 20, file);
	GetPrivateProfileString("commands", "EndWar", "/endwar", m_CommandNames.EndWar, 20, file);
	GetPrivateProfileString("commands", "ChatBan", "/cb", m_CommandNames.ChatBan, 20, file);
	GetPrivateProfileString("commands", "UnbanChat", "/ucb", m_CommandNames.UnbanChat, 20, file);
	GetPrivateProfileString("commands", "SetGW", "/setgw", m_CommandNames.SetGW, 20, file);
	GetPrivateProfileString("commands", "SoccerStart", "/battlesoccer", m_CommandNames.SoccerStart, 20, file);
	GetPrivateProfileString("commands", "SetRequest", "/requests", m_CommandNames.SetRequest, 20, file);
	GetPrivateProfileString("commands", "SendKundunInfo", "/kundunhp", m_CommandNames.SendKundunInfo, 20, file);
	GetPrivateProfileString("commands", "KundunSetLife", "/kundunsetlife", m_CommandNames.KundunSetLife, 20, file);
	GetPrivateProfileString("commands", "ResetCMD", "/reset", m_CommandNames.ResetCMD, 20, file);
	GetPrivateProfileString("commands", "SvInfoCMD", "/svinfo", m_CommandNames.SvInfoCMD, 20, file);
	GetPrivateProfileString("commands", "CharInfoCMD", "/info", m_CommandNames.CharInfoCMD, 20, file);
	GetPrivateProfileString("commands", "HideCMD", "/hide", m_CommandNames.HideCMD, 20, file);
	GetPrivateProfileString("commands", "UnHideCMD", "/unhide", m_CommandNames.UnHideCMD, 20, file);
	GetPrivateProfileString("commands", "ClearInvCMD", "/clearinv", m_CommandNames.ClearInvCMD, 20, file);
	GetPrivateProfileString("commands", "ClearEventInvCMD", "/cleareventinv", m_CommandNames.ClearEventInvCMD, 20, file);
	GetPrivateProfileString("commands", "MarryDivorceCMD", "/divorce", m_CommandNames.MarryDivorceCMD, 20, file);
	GetPrivateProfileString("commands", "CrywolfControlCMD", "/crywolfset", m_CommandNames.CrywolfControlCMD, 20, file);
	GetPrivateProfileString("commands", "CastleSiegeSetOwnerCMD", "/cssetowner", m_CommandNames.CastleSiegeSetOwnerCMD, 20, file);
	GetPrivateProfileString("commands", "CastleSiegeSetRegisterCMD", "/cssetregister", m_CommandNames.CastleSiegeSetRegisterCMD, 20, file);
	GetPrivateProfileString("commands", "CastleSiegeSetRegMarkCMD", "/cssetregmark", m_CommandNames.CastleSiegeSetRegMarkCMD, 20, file);
	GetPrivateProfileString("commands", "CastleSiegeSetNotifyCMD", "/cssetnotify", m_CommandNames.CastleSiegeSetNotifyCMD, 20, file);
	GetPrivateProfileString("commands", "CastleSiegeSetReadyCMD", "/cssetready", m_CommandNames.CastleSiegeSetReadyCMD, 20, file);
	GetPrivateProfileString("commands", "CastleSiegeSetEndCMD", "/cssetend", m_CommandNames.CastleSiegeSetEndCMD, 20, file);
	GetPrivateProfileString("commands", "CastleSiegeGetOwnerCMD", "/csgetowner", m_CommandNames.CastleSiegeGetOwnerCMD, 20, file);
	GetPrivateProfileString("commands", "CastleSiegeGetStateCMD", "/csgetstate", m_CommandNames.CastleSiegeGetStateCMD, 20, file);
	GetPrivateProfileString("commands", "CastleSiegeSetStartCMD", "/cssetstart", m_CommandNames.CastleSiegeSetStartCMD, 20, file);
	GetPrivateProfileString("commands", "CastleSiegeChangeSideCMD", "/cschangeside", m_CommandNames.CastleSiegeChangeSideCMD, 20, file);
	GetPrivateProfileString("commands", "KanturuSetStandbyCMD", "/ktstandby", m_CommandNames.KanturuSetStandbyCMD, 20, file);
	GetPrivateProfileString("commands", "KanturuSetMayaCMD", "/ktmaya", m_CommandNames.KanturuSetMayaCMD, 20, file);
	GetPrivateProfileString("commands", "KanturuSetTowerCMD", "/kttower", m_CommandNames.KanturuSetTowerCMD, 20, file);
	GetPrivateProfileString("commands", "ArcaStartCMD", "/arcastart", m_CommandNames.ArcaStartCMD, 20, file);	// ARCACMD
	GetPrivateProfileString("commands", "ArcaStateCMD", "/arcastate", m_CommandNames.ArcaStateCMD, 20, file);	// ARCACMD
	GetPrivateProfileString("commands", "DiscordLinkCMD", "/discord", m_CommandNames.DiscordLinkCMD, 20, file);	// DISCORDLINK
	GetPrivateProfileString("commands", "BanCharCMD", "/banchar", m_CommandNames.BanCharCMD, 20, file);
	GetPrivateProfileString("commands", "UnBanCharCMD", "/unbanchar", m_CommandNames.UnBanCharCMD, 20, file);
	GetPrivateProfileString("commands", "BanAccCMD", "/banacc", m_CommandNames.BanAccCMD, 20, file);
	GetPrivateProfileString("commands", "UnBanAccCMD", "/unbanacc", m_CommandNames.UnBanAccCMD, 20, file);
	GetPrivateProfileString("commands", "CrewCMD", "/crew", m_CommandNames.CrewCMD, 20, file);
	GetPrivateProfileString("commands", "GlobalPostCMD", "/gpost", m_CommandNames.GlobalPostCMD, 20, file);
	GetPrivateProfileString("commands", "SetPKCMD", "/setpk", m_CommandNames.SetPKCMD, 20, file);
	GetPrivateProfileString("commands", "OffTradeCMD", "/off", m_CommandNames.OffTradeCMD, 20, file);
	GetPrivateProfileString("commands", "DCFriendCMD", "/dcfriend", m_CommandNames.DCFriendCMD, 20, file);
	GetPrivateProfileString("commands", "OffLevelCMD", "/offlevel", m_CommandNames.OffLevelCMD, 20, file);
	GetPrivateProfileString("commands", "GremoryGiftCMD", "/addgift", m_CommandNames.GremoryGiftCMD, 20, file);
	GetPrivateProfileString("commands", "ScrambleCMD", "/scramble", m_CommandNames.ScrambleCMD, 20, file);
	GetPrivateProfileString("joinmu", "ChangeItemCMD", "/changeitem", m_CommandNames.ChangeItemCMD, 20, file);
	GetPrivateProfileString("joinmu", "UpgradeItemCMD", "/upgradeitem", m_CommandNames.UpgradeItemCMD, 20, file);
	GetPrivateProfileString("commands", "ClearBagCMD", "/clearbag", m_CommandNames.ClearBagCMD, 20, file);
	GetPrivateProfileString("Hidden", "EventTimerCMD", "/xxxetim", m_CommandNames.EventTimerCMD, 20, file);
	GetPrivateProfileString("Hidden", "ReloadCMD", "/xxxreload", m_CommandNames.ReloadCMD, 20, file);
	GetPrivateProfileString("Hidden", "ChangeClassCMD", "/xxxcclass", m_CommandNames.ChangeClassCMD, 20, file);
	GetPrivateProfileString("Hidden", "ChangeGPCMD", "/xxxcgp", m_CommandNames.ChangeGPCMD, 20, file);
	GetPrivateProfileString("Hidden", "ChangeZENCMD", "/xxxczen", m_CommandNames.ChangeZENCMD, 20, file);
	GetPrivateProfileString("Hidden", "ConditionCMD", "/xxxcon", m_CommandNames.ConditionCMD, 20, file);
	GetPrivateProfileString("Hidden", "OptionRemoveCMD", "/xxxor", m_CommandNames.OptionRemoveCMD, 20, file);
	GetPrivateProfileString("Hidden", "TransferCMD", "/xxxtransfer", m_CommandNames.TransferCMD, 20, file);
	GetPrivateProfileString("Hidden", "TraceGPCMD", "/xxxtgp", m_CommandNames.TraceGPCMD, 20, file);
	GetPrivateProfileString("Hidden", "RecordCMD", "/xxxrecord", m_CommandNames.RecordCMD, 20, file);
	GetPrivateProfileString("Hidden", "ZiziChangeCMD", "/xxxzzch", m_CommandNames.ZiziChangeCMD, 20, file);
	GetPrivateProfileString("custom", "CoinGMCMD", "/xxxcg", m_CommandNames.CoinGMCMD, 20, file);
	GetPrivateProfileString("Hidden", "StatBuyCoinCMD", "/xxxsbc", m_CommandNames.StatBuyCoinCMD, 20, file);
	GetPrivateProfileString("Hidden", "StatBuyGPCMD", "/xxxsbc", m_CommandNames.StatBuyGPCMD, 20, file);
	GetPrivateProfileString("Hidden", "WPointTransferCMD", "/xxxwp", m_CommandNames.WPointTransferCMD, 20, file);
	GetPrivateProfileString("Hidden", "GPointTransferCMD", "/xxxgp", m_CommandNames.GPointTransferCMD, 20, file);
	GetPrivateProfileString("Hidden", "GrandResetCMD", "/xxxgr", m_CommandNames.GrandResetCMD, 20, file);
	GetPrivateProfileString("Hidden", "InfoCMD", "/xxxinfo", m_CommandNames.InfoCMD, 20, file);
	GetPrivateProfileString("Hidden", "OnlineGPCMD", "/xxxongp", m_CommandNames.OnlineGPCMD, 20, file);
	GetPrivateProfileString("Hidden", "StatResetCMD", "/xxxresetstats", m_CommandNames.StatResetCMD, 20, file);
	GetPrivateProfileString("Hidden", "CustomLockCMD", "/xxxcustomlock", m_CommandNames.CustomLockCMD, 20, file);
	GetPrivateProfileString("Hidden", "CustomSellCMD", "/xxxitemsell", m_CommandNames.CustomSellCMD, 20, file);
	GetPrivateProfileString("commands", "PostBanCMD", "/postban", m_CommandNames.PostBanCMD, 20, file);
	GetPrivateProfileString("commands", "PostUnBanCMD", "/postunban", m_CommandNames.PostUnBanCMD, 20, file);
	GetPrivateProfileString("Hidden", "MLReset", "/xxxmlreset", m_CommandNames.MLResetCMD, 20, file);
	GetPrivateProfileString("custom", "CommandInfoCMD", "/cmdhelp", m_CommandNames.CommandInfoCMD, 20, file);
	GetPrivateProfileString("Hidden", "QuestCMD", "/egquest", m_CommandNames.QuestCMD, 20, file);
	GetPrivateProfileString("Hidden", "OverlapCMD", "/xxoverlap", m_CommandNames.OverlapCMD, 20, file);
	GetPrivateProfileString("custom", "RegIceWind", "/xxregice", m_CommandNames.RegIceWindCMD, 20, file);
	GetPrivateProfileString("Hidden", "AutoExchangeSwitchCMD", "/autoexchange", m_CommandNames.AutoExchangeSwitchCMD, 20, file);
	GetPrivateProfileString("Hidden", "CustomQuestCMD", "/customquest", m_CommandNames.CustomQuestCMD, 20, file);
	GetPrivateProfileString("HuntPoint", "HuntStatus", "/hunt", m_CommandNames.HuntStatusCMD, 20, file);
	GetPrivateProfileString("HuntPoint", "HuntQuest", "/huntquest", m_CommandNames.HuntQuestCMD, 20, file);
	GetPrivateProfileString("HuntPoint", "HuntBattle", "/huntbattle", m_CommandNames.HuntBattleCMD, 20, file);
	GetPrivateProfileString("Hidden", "AutoStatsCMD", "/xxAutoStats", m_CommandNames.AutoStatsCMD, 20, file);
	GetPrivateProfileString("commands", "HideIconCMD", "/hideicon", m_CommandNames.HideIconCMD, 20, file);
	GetPrivateProfileString("commands", "MonsterSpawnCMD", "/spawn", m_CommandNames.MonsterSpawnCMD, 20, file);
	GetPrivateProfileString("commands", "DisableIconCMD", "/disableicon", m_CommandNames.DisableIconCMD, 20, file);
	GetPrivateProfileString("Hidden", "AgeCMD", "/xxage", m_CommandNames.AgeCMD, 20, file);
	GetPrivateProfileString("Hidden", "MLSFourthResetCMD", "/xx4threset", m_CommandNames.MLSFourthResetCMD, 20, file);
	GetPrivateProfileString("Hidden", "MLSResetCMD", "/xxmlsreset", m_CommandNames.MLSResetCMD, 20, file);
	GetPrivateProfileString("Hidden", "AntiAFKCMD", "/xxxantiafk", m_CommandNames.AntiAFKCMD, 20, file);
	GetPrivateProfileString("Hidden", "AutoResetCMD", "/autoreset", m_CommandNames.AutoResetCMD, 20, file);
	GetPrivateProfileString("RaffleEvent", "RaffleCMD", "/raffle", m_CommandNames.RaffleCMD, 20, file);
	GetPrivateProfileString("RaffleEvent", "LottoCMD", "/lotto", m_CommandNames.LottoCMD, 20, file);
	GetPrivateProfileString("RaffleEvent", "HitOrderCMD", "/hitorder", m_CommandNames.HitOrderCMD, 20, file);
	GetPrivateProfileString("commands", "AutoStatCMD", "/autostat", m_CommandNames.AutoStatCMD, 20, file);
	GetPrivateProfileString("commands", "SetZenCMD", "/setzen", m_CommandNames.SetZenCMD, 20, file);
	GetPrivateProfileString("commands", "SetRuudCMD", "/setruud", m_CommandNames.SetRuudCMD, 20, file);
	GetPrivateProfileString("commands", "SetLevelCMD", "/setlvl", m_CommandNames.SetLevelCMD, 20, file);
	GetPrivateProfileString("commands", "SetMasterLevelCMD", "/setmlvl", m_CommandNames.SetMasterLevelCMD, 20, file);
	GetPrivateProfileString("commands", "SetStrCMD", "/setstr", m_CommandNames.SetStrCMD, 20, file);
	GetPrivateProfileString("commands", "SetAgiCMD", "/setagi", m_CommandNames.SetAgiCMD, 20, file);
	GetPrivateProfileString("commands", "SetVitCMD", "/setvit", m_CommandNames.SetVitCMD, 20, file);
	GetPrivateProfileString("commands", "SetEneCMD", "/setene", m_CommandNames.SetEneCMD, 20, file);
	GetPrivateProfileString("commands", "SetCmdCMD", "/setcmd", m_CommandNames.SetCmdCMD, 20, file);
	GetPrivateProfileString("commands", "SetLevelPointsCMD", "/setlvlpoints", m_CommandNames.SetLevelPointsCMD, 20, file);

	// dump 140424DE0
	GetPrivateProfileString("Hidden", "HuntShopCMD", "/xxxhuntshop", m_CommandNames.HuntShopCMD, 20, file);
	GetPrivateProfileString("Hidden", "HuntWareCMD", "/xxxhuntware", m_CommandNames.HuntWareCMD, 20, file);
	GetPrivateProfileString("Hidden", "DecSTRCMD", "/xxxdecstr", m_CommandNames.DecSTRCMD, 20, file);
	GetPrivateProfileString("Hidden", "DecAGICMD", "/xxxdecagi", m_CommandNames.DecAGICMD, 20, file);
	GetPrivateProfileString("Hidden", "DecVITCMD", "/xxxdecvit", m_CommandNames.DecVITCMD, 20, file);
	GetPrivateProfileString("Hidden", "DecENECMD", "/xxxdecene", m_CommandNames.DecENECMD, 20, file);
	GetPrivateProfileString("Hidden", "DecCMDCMD", "/xxxdeccmd", m_CommandNames.DecCMDCMD, 20, file);
	GetPrivateProfileString("Hidden", "ClassUPCMD", "/xxxclassup", m_CommandNames.ClassUPCMD, 20, file);
}
void CGMMng::LoadStrings(LPSTR szFile)
{
	memset(this->m_TransferTag, 0, sizeof(this->m_TransferTag));
	memset(this->m_ChangeClassTag, 0, sizeof(this->m_ChangeClassTag));
	memset(this->m_ResetTag, 0, sizeof(this->m_ResetTag));

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		g_Log.Add("[%s]::LoadFile() -> Failed!", szFile);
		return;
	}

	struct { const char * szNode; GM_STRING_TAG * lpTag; int iMax; } List[] =
	{
		{ "TransferCMD", this->m_TransferTag, MAX_GM_TRANSFER_TAG },
		{ "ChangeClassCMD", this->m_ChangeClassTag, MAX_GM_CHANGECLASS_TAG },
		{ "ResetCMD", this->m_ResetTag, MAX_GM_RESET_TAG },
	};

	for (int i = 0; i < _countof(List); i++)
	{
		int n = 0;

		for (pugi::xml_node str = file.child(List[i].szNode).child("String"); str && n < List[i].iMax; str = str.next_sibling(), n++)
		{
			List[i].lpTag[n].wId = str.attribute("Id").as_int(0);
			strncpy(List[i].lpTag[n].szTag, str.attribute("Tag").as_string(""), sizeof(List[i].lpTag[n].szTag) - 1);
		}
	}
}

LPSTR CGMMng::GetCoinName(int iCoinType)
{
	if (iCoinType < 0 || iCoinType >= MAX_GM_TRANSFER_TAG)
	{
		return "";
	}

	return this->m_TransferTag[iCoinType].szTag;
}

// S22 IGC.GameServer_R_dump.exe sub_14046E6D0 (same as the inline of 1406A7A30): Strings.xml transfer tag of a coin type of the
// configs (0 Zen, 1 WCoin, 2 Goblin Point, 3 Ruud), "Zen" for any other type
LPSTR CGMMng::GetCoinTypeName(int iCoinType)
{
	static const int iCoinTag[4] = { 2, 0, 1, 3 };

	if (iCoinType < 0 || iCoinType > 3)
	{
		return "Zen";
	}

	return this->GetCoinName(iCoinTag[iCoinType]);
}

// dump 1404247F0: Id of a Strings.xml tag; the dump only looks at the first 3 transfer tags
int CGMMng::GetStringTag(LPSTR szTag, int iType)
{
	GM_STRING_TAG * lpTag = NULL;
	int iCount = 0;

	switch (iType)
	{
		case 503:	lpTag = this->m_TransferTag;	iCount = 3;	break;
		case 508:	lpTag = this->m_ChangeClassTag;	iCount = MAX_GM_CHANGECLASS_TAG;	break;
		case 514:	lpTag = this->m_ResetTag;	iCount = MAX_GM_RESET_TAG;	break;
		default:	return -1;
	}

	if (szTag == NULL)
	{
		return -1;
	}

	for (int i = 0; i < iCount; i++)
	{
		if (_stricmp(szTag, lpTag[i].szTag) == 0)
		{
			return lpTag[i].wId;
		}
	}

	return -1;
}

// FA:20 buttons (dump 140622BD0): the command names kept at CGMMng +1997 (1), +1877 (2), +1837 (4) and +2837 (6)
LPSTR CGMMng::GetMenuCommandName(BYTE btType)
{
	switch (btType)
	{
		case 1:	return this->m_CommandNames.ClearBagCMD;
		case 2:	return this->m_CommandNames.OffLevelCMD;
		case 4:	return this->m_CommandNames.OffTradeCMD;
		case 6:	return this->m_CommandNames.AutoStatsCMD;
	}

	return NULL;
}

// dump CoinMng 1402D3610: coin 0 WCoin, 1 Goblin Point; Lang 701 with the coin name (646 + coin) unless bNoMessage
bool CGMMng::CoinCheck(int aIndex, int iCoinType, int iValue, bool bNoMessage)
{
	LPOBJ lpObj = &gObj[aIndex];
	bool bResult = true;

	switch (iCoinType)
	{
		case 0:	bResult = lpObj->m_PlayerData->m_WCoinC >= iValue;	break;
		case 1:	bResult = lpObj->m_PlayerData->m_GoblinPoint >= iValue;	break;
		default:
			MsgOutput(aIndex, Lang.GetText(gObj[aIndex].m_iLangID,711));
			return false;
	}

	if (bResult == false && bNoMessage == false)
	{
		MsgOutput(aIndex, Lang.GetText(gObj[aIndex].m_iLangID,701), iValue, Lang.GetText(gObj[aIndex].m_iLangID,646 + iCoinType));
	}

	return bResult;
}

// dump CoinMng 1402D3700 (DataServer 1403C6DB0): iReasonText > 0 sends Lang[iReasonText] + Lang 703 "Charged %d %s"
bool CGMMng::CoinCharge(int aIndex, int iCoinType, int iValue, LPSTR szFunction, int iReasonText)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (iCoinType != 0 && iCoinType != 1)
	{
		g_Log.Add("[CoinMng] Transaction invalid coin type %d (%s)", iCoinType, szFunction);
		return false;
	}

	if (iValue <= 0)
	{
		return true;
	}

	int * lpCoin = (iCoinType == 0) ? &lpObj->m_PlayerData->m_WCoinC : &lpObj->m_PlayerData->m_GoblinPoint;

	if (*lpCoin - iValue < 0)
	{
		g_Log.AddC(TColor::Red, "[%s] Transaction would results in negative %s, stopped (%s)", lpObj->Name, Lang.GetText(0,646 + iCoinType), szFunction);
		return false;
	}

	*lpCoin -= iValue;

	if (iReasonText > 0)
	{
		char szMsg[256];
		char szCoin[128];

		sprintf(szCoin, Lang.GetText(gObj[aIndex].m_iLangID,703), iValue, Lang.GetText(gObj[aIndex].m_iLangID,646 + iCoinType));
		sprintf(szMsg, "%s%s", Lang.GetText(gObj[aIndex].m_iLangID,iReasonText), szCoin);
		MsgOutput(aIndex, szMsg);
	}

	GDReqInGameShopPointAdd(aIndex, iCoinType, 0.0f - (float)iValue);	// dump 1402D3700: D7:01 with the coin type
	return true;
}

// dump CoinMng 1402D3860 (DataServer 1403C6BB0): iReasonText > 0 sends Lang[iReasonText] + Lang 792 "Added %d %s"
bool CGMMng::CoinAdd(int aIndex, int iCoinType, int iValue, LPSTR szFunction, int iReasonText)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (iCoinType != 0 && iCoinType != 1)
	{
		g_Log.Add("[CoinMng] Transaction invalid coin type %d (%s)", iCoinType, szFunction);
		return false;
	}

	int * lpCoin = (iCoinType == 0) ? &lpObj->m_PlayerData->m_WCoinC : &lpObj->m_PlayerData->m_GoblinPoint;

	if ((__int64)*lpCoin + iValue > 0x7FFFFFFF)
	{
		g_Log.AddC(TColor::Red, "[%s] reached maximum value of %s, transaction stopped (%s)", lpObj->Name, Lang.GetText(0,646 + iCoinType), szFunction);
		return false;
	}

	*lpCoin += iValue;

	if (iReasonText > 0)
	{
		char szMsg[256];
		char szCoin[128];

		sprintf(szCoin, Lang.GetText(gObj[aIndex].m_iLangID,792), iValue, Lang.GetText(gObj[aIndex].m_iLangID,646 + iCoinType));
		sprintf(szMsg, "%s%s", Lang.GetText(gObj[aIndex].m_iLangID,iReasonText), szCoin);
		MsgOutput(aIndex, szMsg);
	}

	GDReqInGameShopPointAdd(aIndex, iCoinType, (float)iValue);
	return true;
}

// dump CoinMng 1402D39C0 (DataServer 1403C6CC0): Goblin Points for a name that may be offline (cash shop tax of the master of
// the castle owner guild). The dump looks the user up by character name (gObjFind) and the DataServer adds the coins to the
// account with that name; both are kept.
bool CGMMng::CoinAddByName(LPSTR szName, int iCoinType, int iValue, LPSTR szFunction)
{
	if (iCoinType != 1)
	{
		g_Log.Add("[CoinMng] Transaction invalid coin type %d (%s)", iCoinType, szFunction);
		return false;
	}

	LPOBJ lpObj = gObjFind(szName);

	if (lpObj != NULL)
	{
		if ((__int64)lpObj->m_PlayerData->m_GoblinPoint + iValue > 0x7FFFFFFF)
		{
			g_Log.AddC(TColor::Red, "[%s] reached maximum value of %s, transaction stopped (%s)", lpObj->Name, Lang.GetText(0,646 + iCoinType), szFunction);
			return false;
		}

		lpObj->m_PlayerData->m_GoblinPoint += iValue;
	}

	GDReqInGameShopPointAddByAccount(szName, 1, (float)iValue, szFunction);
	return true;
}

// dump ManagementProc 418 / 457: equipped inventory pets, active charms / sculpts / artifact / exp charm, the equipped flag
// and the right click use items (UseItemSystem) stay; pentagram jewels and wing cores of the deleted items go
void CGMMng::ClearInventory(LPOBJ lpObj, int iStart, int iEnd)
{
	int aIndex = lpObj->m_Index;

	for (int i = iStart; i < iEnd; i++)
	{
		CItem * lpItem = &lpObj->pInventory[i];

		if (lpItem->IsItem() == FALSE || lpItem->m_JewelOfHarmonyOption == 1)
		{
			continue;
		}

		bool bActive = lpItem->m_Durability != 0.0f;

		if (bActive == true && i != 0 && (i == lpObj->m_PlayerData->m_btSculptPos || i == lpObj->m_PlayerData->m_btCharmPos ||
			i == lpObj->m_PlayerData->m_btArtifactPos || i == lpObj->m_PlayerData->m_btExpUpCharmPos))
		{
			continue;
		}

		if (bActive == true && i > 0 && i == lpObj->m_PlayerData->m_sEquipFlagPos)
		{
			continue;
		}

		if (bActive == true && g_UseItemSystem.IsUseItem(lpItem->m_Type) == true)
		{
			continue;
		}

		if (g_PentagramSystem.IsPentagramItem(lpItem) == true)
		{
			for (int j = 0; j < 5; j++)
			{
				if (lpItem->m_SocketOption[j] < 0xFE)
				{
					g_PentagramSystem.DelPentagramJewelInfo(aIndex, 0, lpItem->m_SocketOption[j]);
				}
			}

			g_PentagramSystem.GCPentagramJewelInfo(aIndex, 0);
		}

		if (g_WingCoreSystem.IsCoreWing(lpItem) == true)
		{
			if (lpItem->m_SocketOption[0] < 0xFE)
			{
				g_WingCoreSystem.DelWingCoreInfo(aIndex, WINGCORE_POS_INVENTORY, lpItem->m_SocketOption[0]);
			}

			g_WingCoreSystem.GCWingCoreInfo(aIndex);
		}

		gObjInventoryDeleteItem(aIndex, i);
		GSProtocol.GCInventoryItemDeleteSend(aIndex, i, 1);
	}
}

// dump CGMMng::OpenWarehouse 140424230 (HuntWareCMD): the warehouse without the NPC, WarehouseOpenCoinType / Value
void CGMMng::OpenWarehouse(int aIndex)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->m_IfState.use == 1)
	{
		return;
	}

	if (lpObj->m_PlayerData->m_JoinUnityBattle == true || g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE)
	{
		GSProtocol.GCServerMsgStringSend(Lang.GetText(gObj[aIndex].m_iLangID,619), aIndex, 1);
		return;
	}

	if (lpObj->m_PlayerData->m_ReqWarehouseOpen != false)
	{
		g_Log.Add("[%s][%s] is Already Opening Warehouse (ReqWarehouseOpen), open warehouse failed", lpObj->AccountID, lpObj->Name);
		return;
	}

	if (lpObj->m_PlayerData->m_bSecurityCheck == false)
	{
		return;
	}

	if (lpObj->m_btOpenWarehouse == TRUE)
	{
		g_Log.Add("[%s][%s] is Already Opening Warehouse, open warehouse failed", lpObj->AccountID, lpObj->Name);
		return;
	}

	// dump 140424230: both pentagram jewel lists of the DataServer must have arrived (PD+53562 / +53563)
	if (lpObj->m_PlayerData->m_bPentagramJewelInvenLoaded == false || lpObj->m_PlayerData->m_bPentagramJewelWarehouseLoaded == false)
	{
		g_Log.Add("[%s][%s] PentagramJewelInfo not loaded, open warehouse failed", lpObj->AccountID, lpObj->Name);
		return;
	}

	if (lpObj->m_bMapSvrMoveQuit == true || lpObj->m_bMapSvrMoveReq == true || lpObj->m_bMapSvrMoveReq_2 == true)
	{
		g_Log.Add("[OpenWarehouse] MapServerMove User. Can't Open WhareHouse. return!! [%s], IP [%s] ", lpObj->AccountID, lpObj->m_PlayerData->Ip_addr);
		return;
	}

	if (lpObj->WarehouseSaveLock == TRUE)
	{
		return;
	}

	CUSTOM_COMMAND_CONFIG & Cmd = g_ConfigRead.data.cmd;

	if (Cmd.iWarehouseOpenCoinValue <= 0)
	{
		MsgOutput(aIndex, Lang.GetText(gObj[aIndex].m_iLangID,812));
	}

	else
	{
		if (this->CoinCheck(aIndex, Cmd.iWarehouseOpenCoinType - 1, Cmd.iWarehouseOpenCoinValue, false) == false)
		{
			return;
		}

		this->CoinCharge(aIndex, Cmd.iWarehouseOpenCoinType - 1, Cmd.iWarehouseOpenCoinValue, "CGMMng::OpenWarehouse", 812);
	}

	lpObj->m_PlayerData->m_ReqWarehouseOpen = true;
	gObjSetIfState(aIndex, 1, 0, 6, "CGMMng::OpenWarehouse");	// dump 1406A2DA0 (with its log)
	lpObj->WarehouseCount = 0;
	GDGetWarehouseList(aIndex, lpObj->AccountID);
}

// dump ManagementProc 509..513 (DecSTRCMD .. DecCMDCMD): stat points back to the free points down to the base stat of the
// class, DecStatCoinType / Value (reason 813), FA:90 with the life / mana for vitality / energy
int CGMMng::DecStatCommand(LPOBJ lpObj, BYTE btStatType)
{
	int aIndex = lpObj->m_Index;

	if (btStatType == LEVELUP_STAT_LEADERSHIP && lpObj->Class != CLASS_DARKLORD)
	{
		GSProtocol.GCServerMsgStringSend(Lang.GetText(gObj[aIndex].m_iLangID,441), aIndex, 1);
		return 0;
	}

	int iCount = this->GetTokenNumber();

	if (iCount == 0)
	{
		GSProtocol.GCServerMsgStringSend(Lang.GetText(gObj[aIndex].m_iLangID,434), aIndex, 1);
		return 0;
	}

	DEFAULTCLASSTYPE & DefClass = DCInfo.DefClass[lpObj->Class];
	WORD * lpStat[MAX_LEVELUP_STAT] = { &lpObj->m_PlayerData->Strength, &lpObj->m_PlayerData->Dexterity, &lpObj->m_PlayerData->Vitality,
		&lpObj->m_PlayerData->Energy, &lpObj->Leadership };
	WORD wBaseStat[MAX_LEVELUP_STAT] = { DefClass.Strength, DefClass.Dexterity, DefClass.Vitality, DefClass.Energy, DefClass.Leadership };

	if (*lpStat[btStatType] - wBaseStat[btStatType] < iCount || iCount < 1)
	{
		GSProtocol.GCServerMsgStringSend(Lang.GetText(gObj[aIndex].m_iLangID,714), aIndex, 1);
		return 0;
	}

	CUSTOM_COMMAND_CONFIG & Cmd = g_ConfigRead.data.cmd;

	if (Cmd.iDecStatCoinValue > 0)
	{
		if (this->CoinCheck(aIndex, Cmd.iDecStatCoinType - 1, Cmd.iDecStatCoinValue, false) == false)
		{
			return 0;
		}

		this->CoinCharge(aIndex, Cmd.iDecStatCoinType - 1, Cmd.iDecStatCoinValue, "CGMMng::ManagementProc", 813);
	}

	MsgOutput(aIndex, Lang.GetText(gObj[aIndex].m_iLangID,814), iCount);

	PMSG_LEVELUP_POINT pMsg;
	int iLifeMana = 0;

	memset(&pMsg, 0, sizeof(pMsg));

	if (btStatType == LEVELUP_STAT_DEXTERITY)
	{
		EnterCriticalSection(&lpObj->m_PlayerData->AgiCheckCriti);
		lpObj->m_PlayerData->AgilityCheckDelay = GetTickCount();
		*lpStat[btStatType] -= iCount;
		lpObj->m_PlayerData->LevelUpPoint += iCount;
		LeaveCriticalSection(&lpObj->m_PlayerData->AgiCheckCriti);
	}

	else
	{
		lpObj->m_PlayerData->LevelUpPoint += iCount;
		*lpStat[btStatType] -= iCount;
	}

	if (btStatType == LEVELUP_STAT_VITALITY)
	{
		lpObj->MaxLife -= lpObj->VitalityToLife * iCount;
		iLifeMana = (int)(lpObj->MaxLife + lpObj->AddLife);
	}

	else if (btStatType == LEVELUP_STAT_ENERGY)
	{
		lpObj->MaxMana -= lpObj->EnergyToMana * iCount;
		iLifeMana = (int)(lpObj->MaxMana + lpObj->AddMana);
	}

	PHeadSubSetB((LPBYTE)&pMsg, 0xFA, 0x90, sizeof(pMsg));
	pMsg.btStatType = btStatType;
	pMsg.wStatValue = *lpStat[btStatType];
	pMsg.iLevelUpPoint = lpObj->m_PlayerData->LevelUpPoint;
	memcpy(pMsg.btReserved, &iLifeMana, sizeof(pMsg.btReserved));	// the dump leaves it unset for strength / agility / command
	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));

	gObjCalCharacter.CalcCharacter(aIndex);
	return 1;
}

// dump ManagementProc 526 (StatBuyCoinCMD, WCoin, PlayerData +73044) / 527 (StatBuyGPCMD, Goblin Point, +73040): free points
// bought up to BuyStat*MaxPoint; the dump swaps 716 / 717 between both and shows the WCoin maximum in the GP refusal
int CGMMng::StatBuyCommand(LPOBJ lpObj, int iCoinType)
{
	int aIndex = lpObj->m_Index;
	CUSTOM_COMMAND_CONFIG & Cmd = g_ConfigRead.data.cmd;
	int iMaxPoint = (iCoinType == 0) ? Cmd.iBuyStatCoinMaxPoint : Cmd.iBuyStatGPMaxPoint;
	int iPerPoint = (iCoinType == 0) ? Cmd.iBuyStatCoinCoinPerPoint : Cmd.iBuyStatGPCoinPerPoint;
	int * lpBought = (iCoinType == 0) ? &lpObj->m_PlayerData->m_iStatCoin : &lpObj->m_PlayerData->m_iStatGP;
	int iCount = this->GetTokenNumber();

	if (iCount == 0 || iCount < 1)
	{
		GSProtocol.GCServerMsgStringSend(Lang.GetText(gObj[aIndex].m_iLangID,434), aIndex, 1);
		return 0;
	}

	if (iCount > iMaxPoint)
	{
		MsgOutput(aIndex, Lang.GetText(gObj[aIndex].m_iLangID,715), Cmd.iBuyStatCoinMaxPoint);
		return 0;
	}

	if (*lpBought + iCount + 1 >= iMaxPoint)
	{
		MsgOutput(aIndex, Lang.GetText(gObj[aIndex].m_iLangID,715), iMaxPoint);
		return 0;
	}

	if (this->CoinCheck(aIndex, iCoinType, iCount * iPerPoint, true) == false)
	{
		MsgOutput(aIndex, Lang.GetText(gObj[aIndex].m_iLangID,(iCoinType == 0) ? 716 : 717), iCount * iPerPoint);
		return 0;
	}

	this->CoinCharge(aIndex, iCoinType, iCount * iPerPoint, "CGMMng::ManagementProc", 0);

	*lpBought += iCount;
	lpObj->m_PlayerData->LevelUpPoint += iCount;

	GSProtocol.GCLevelUpPointSend(aIndex, LEVELUP_STAT_STRENGTH);
	MsgOutput(aIndex, Lang.GetText(gObj[aIndex].m_iLangID,(iCoinType == 0) ? 717 : 716), iCount, iCount * iPerPoint, iMaxPoint - *lpBought);
	return 0;
}

// dump ManagementProc 521 (TransferCMD <name> <coin tag> <amount>), 525 (CoinGMCMD, GM gift without charge), 530 (WPointTransferCMD
// <name> <amount>, WCoin) and 531 (GPointTransferCMD, Goblin Point); Lang 704 / 471 / 705 / 706
int CGMMng::TransferCommand(LPOBJ lpObj, int iCoinType, bool bFree)
{
	int aIndex = lpObj->m_Index;
	char * szName = this->GetTokenString();
	char * szTag = (iCoinType < 0) ? this->GetTokenString() : NULL;
	int iAmount = this->GetTokenNumber();

	if (szName == NULL || (iCoinType < 0 && szTag == NULL) || iAmount < 1)
	{
		if (iCoinType != 1)	// GPointTransferCMD answers nothing
		{
			MsgOutput(aIndex, Lang.GetText(gObj[aIndex].m_iLangID,704), this->GetCoinName(0), this->GetCoinName(1));
		}

		return 0;
	}

	LPOBJ lpTargetObj = gObjFind(szName);

	if (lpTargetObj == NULL)
	{
		MsgOutput(aIndex, Lang.GetText(gObj[aIndex].m_iLangID,471), szName);
		return 0;
	}

	LPSTR szCoinName = szTag;

	if (iCoinType < 0)
	{
		iCoinType = this->GetStringTag(szTag, 503);

		if (iCoinType < 0)
		{
			MsgOutput(aIndex, Lang.GetText(gObj[aIndex].m_iLangID,704), this->GetCoinName(0), this->GetCoinName(1));
			return 0;
		}

		iCoinType--;
	}

	else
	{
		szCoinName = this->GetCoinName(iCoinType);
	}

	if (bFree == false)
	{
		if (this->CoinCheck(aIndex, iCoinType, iAmount, false) == false)
		{
			return 0;
		}

		this->CoinCharge(aIndex, iCoinType, iAmount, "CGMMng::ManagementProc", 0);
	}

	this->CoinAdd(lpTargetObj->m_Index, iCoinType, iAmount, "CGMMng::ManagementProc", 0);

	MsgOutput(aIndex, Lang.GetText(gObj[aIndex].m_iLangID,705), iAmount, szCoinName);
	MsgOutput(lpTargetObj->m_Index, Lang.GetText(lpTargetObj->m_iLangID,706), iAmount, szCoinName, lpObj->Name);

	if (bFree == false)
	{
		g_CashShop.GCCashPoint(lpObj);	// dump 1403133A0, D2:01
		g_CashShop.GCCashPoint(lpTargetObj);
	}

	return 0;
}

// dump ManagementProc 566: Commands.ini AutoStatCMD, Common.ini [AutoStatDistributionCMD] (VIP, coin 0 zen / 1 WCoin / 2 Goblin
// Point / 3 Ruud and cost), texts of the <AutoStat> language section; the distribution is gObjAutoStatCommandDistribute
int CGMMng::AutoStatCommand(LPOBJ lpObj)
{
	int aIndex = lpObj->m_Index;
	CUSTOM_COMMAND_CONFIG & Cmd = g_ConfigRead.data.cmd;
	USER_DATA * lpUser = lpObj->m_PlayerData;

	if (Cmd.bAutoStatEnable == false)
	{
		return 0;
	}

	char * szArg = this->GetTokenString();

	if (szArg == NULL)
	{
		for (int i = 0; i <= 4; i++)
		{
			MsgOutput(aIndex, Lang.GetSectionText(0, LANG_SECTION_AUTOSTAT, i));
		}

		return 1;
	}

	bool bOption = false;

	for (int i = 0; i < 8 && szArg[i] != 0; i++)
	{
		if (isalpha((BYTE)szArg[i]) != 0)
		{
			bOption = true;
			break;
		}
	}

	if (bOption == true)
	{
		if (_stricmp(szArg, "off") == 0)
		{
			if (lpUser->m_bAutoStatCmd == true)
			{
				memset(lpUser->m_iAutoStatCmdPercent, 0, sizeof(lpUser->m_iAutoStatCmdPercent));
				lpUser->m_bAutoStatCmd = false;
				MsgOutput(aIndex, Lang.GetSectionText(0, LANG_SECTION_AUTOSTAT, 5));
			}

			else
			{
				MsgOutput(aIndex, Lang.GetSectionText(0, LANG_SECTION_AUTOSTAT, 9));
			}

			return 1;
		}

		if (_stricmp(szArg, "status") == 0)
		{
			if (lpUser->m_bAutoStatCmd == true)
			{
				int * lpPercent = lpUser->m_iAutoStatCmdPercent;

				MsgOutput(aIndex, Lang.GetSectionText(0, LANG_SECTION_AUTOSTAT, 6));
				MsgOutput(aIndex, Lang.GetSectionText(0, LANG_SECTION_AUTOSTAT, 7), lpUser->m_iAutoStatCmdMinPoints);
				MsgOutput(aIndex, Lang.GetSectionText(0, LANG_SECTION_AUTOSTAT, 8), lpPercent[0], lpPercent[1], lpPercent[2], lpPercent[3], lpPercent[4]);
			}

			else
			{
				MsgOutput(aIndex, Lang.GetSectionText(0, LANG_SECTION_AUTOSTAT, 9));
			}

			return 1;
		}

		MsgOutput(aIndex, Lang.GetSectionText(0, LANG_SECTION_AUTOSTAT, 10));
		return 0;
	}

	// dump 1404201A2..14042021F: the VIP level of the character (1404B65F0, -1 without a VIP entry) against MinVipType; the
	// text 22 shows the VIP name of the character (1404B66E0)
	if (g_VipSystem.GetVipLevel(lpUser->VipType) < Cmd.iAutoStatMinVipType)
	{
		MsgOutput(aIndex, Lang.GetSectionText(gObj[aIndex].m_iLangID, LANG_SECTION_AUTOSTAT, 22), g_VipSystem.GetVipName(gObj[aIndex].m_iLangID, lpUser->VipType));
		return 0;
	}

	// dump 1406A7A30: name of the coin of the command
	LPSTR szCoinName = this->GetCoinTypeName(Cmd.iAutoStatCoinType);

	if (Cmd.iAutoStatCost > 0)	// dump 1406A78E0
	{
		bool bEnough = true;

		switch (Cmd.iAutoStatCoinType)
		{
			case 0:	bEnough = lpUser->Money >= Cmd.iAutoStatCost;	break;
			case 1:
			case 2:	bEnough = this->CoinCheck(aIndex, Cmd.iAutoStatCoinType - 1, Cmd.iAutoStatCost, false);	break;
			case 3:	bEnough = lpUser->Ruud >= Cmd.iAutoStatCost;	break;
		}

		if (bEnough == false)
		{
			MsgOutput(aIndex, Lang.GetSectionText(0, LANG_SECTION_AUTOSTAT, 23), Cmd.iAutoStatCost, szCoinName);
			return 0;
		}
	}

	int iPercent[MAX_AUTOSTAT_STAT] = { 0 };
	int iTotal = 0;
	int iStatCount = (lpObj->Class == CLASS_DARKLORD) ? 5 : 4;
	int iMinPoints = atoi(szArg);

	for (int i = 0; i < iStatCount; i++)
	{
		iPercent[i] = this->GetTokenNumber();

		if ((unsigned int)iPercent[i] > 100)
		{
			MsgOutput(aIndex, Lang.GetSectionText(0, LANG_SECTION_AUTOSTAT, 11));
			return 0;
		}

		iTotal += iPercent[i];
	}

	if (iTotal <= 0 || iTotal > 100)
	{
		MsgOutput(aIndex, Lang.GetSectionText(0, LANG_SECTION_AUTOSTAT, 12));
		return 0;
	}

	if (Cmd.iAutoStatCost > 0)	// dump 1406A7960
	{
		bool bCharged = true;

		switch (Cmd.iAutoStatCoinType)
		{
			case 0:
				lpUser->Money -= Cmd.iAutoStatCost;
				GSProtocol.GCMoneySend(aIndex, lpUser->Money);
				break;
			case 1:
			case 2:
				bCharged = this->CoinCharge(aIndex, Cmd.iAutoStatCoinType - 1, Cmd.iAutoStatCost, "gObjChargeUser", 0);
				break;
			case 3:
				lpUser->Ruud -= Cmd.iAutoStatCost;
				GSProtocol.GCSendRuud(aIndex, lpUser->Ruud, 0, false);
				break;
		}

		if (bCharged == false)
		{
			MsgOutput(aIndex, Lang.GetSectionText(0, LANG_SECTION_AUTOSTAT, 13));
			return 0;
		}
	}

	lpUser->m_iAutoStatCmdMinPoints = iMinPoints;
	memcpy(lpUser->m_iAutoStatCmdPercent, iPercent, sizeof(lpUser->m_iAutoStatCmdPercent));

	MsgOutput(aIndex, Lang.GetSectionText(0, LANG_SECTION_AUTOSTAT, 14));
	MsgOutput(aIndex, Lang.GetSectionText(0, LANG_SECTION_AUTOSTAT, 7), iMinPoints);
	MsgOutput(aIndex, Lang.GetSectionText(0, LANG_SECTION_AUTOSTAT, 8), iPercent[0], iPercent[1], iPercent[2], iPercent[3], iPercent[4]);
	lpUser->m_bAutoStatCmd = true;

	g_Log.Add("[AutoStat][%s][%s] AutoStat activated, Min Distribution Free Points: %d, Str/Agi/Vit/Ene/Cmd: [%d/%d/%d/%d/%d]%%]",
		lpObj->AccountID, lpObj->Name, iMinPoints, iPercent[0], iPercent[1], iPercent[2], iPercent[3], iPercent[4]);
	return 0;
}

void CGMMng::Init()
{
	if(CommandLog == NULL)
	{
		CommandLog = new CLogToFile("COMMANDS_LOG", g_ConfigRead.server.GetCommandLogPath(), g_ConfigRead.server.GetLogMaxFileSize(),
		g_ConfigRead.server.IsLogChannelCreate(LOG_CHANNEL_COMMAND));
	}

	this->cCommand.Init();
	this->LoadCommandFile(g_ConfigRead.GetPath("Commands.ini"));
	this->LoadStrings(g_ConfigRead.GetPath("Strings.xml"));

	// command codes of the dump switch (ManagementProc 14040A0D0); the name -> code table is filled by virtualized code, the codes
	// of the hidden commands come from 140424DE0 and the rest from the behaviour of each case
	this->cCommand.Add(m_CommandNames.PostCMD, 391);
	this->cCommand.Add(m_CommandNames.ItemCMD, 390);
	this->cCommand.Add(m_CommandNames.AddSTRCMD, 393);
	this->cCommand.Add(m_CommandNames.AddAGICMD, 394);
	this->cCommand.Add(m_CommandNames.AddVITCMD, 395);
	this->cCommand.Add(m_CommandNames.AddENECMD, 396);
	this->cCommand.Add(m_CommandNames.AddCMDCMD, 397);
	this->cCommand.Add(m_CommandNames.OnlineCMD, 400);
	this->cCommand.Add(m_CommandNames.PKClearCMD, 392);
	this->cCommand.Add(m_CommandNames.WareCMD, 403);
	this->cCommand.Add(m_CommandNames.MarryProposeCMD, 404);
	this->cCommand.Add(m_CommandNames.MarryAcceptCMD, 405);
	this->cCommand.Add(m_CommandNames.MarryTeleportCMD, 406);
	this->cCommand.Add(m_CommandNames.SkinCMD, 420);
	this->cCommand.Add(m_CommandNames.ForceBCStart, 408);
	this->cCommand.Add(m_CommandNames.ForceDSStart, 409);
	this->cCommand.Add(m_CommandNames.ForceBBTStart, 419);
	this->cCommand.Add(m_CommandNames.ForceCCStart, 410);
	this->cCommand.Add(m_CommandNames.ForceITStart, 411);	// no case in the dump
	this->cCommand.Add(m_CommandNames.WARCMD, 200);
	this->cCommand.Add(m_CommandNames.FireWorks, 217);
	this->cCommand.Add(m_CommandNames.WatchCMD, 216);
	this->cCommand.Add(m_CommandNames.TraceCMD, 215);
	this->cCommand.Add(m_CommandNames.DisconnectCMD, 100);
	this->cCommand.Add(m_CommandNames.GuildDCCMD, 112);
	this->cCommand.Add(m_CommandNames.MoveCMD, 101);
	this->cCommand.Add(m_CommandNames.MoveGuild, 108);
	this->cCommand.Add(m_CommandNames.StartSoccer, 109);
	this->cCommand.Add(m_CommandNames.StopSoccer, 110);
	this->cCommand.Add(m_CommandNames.EndWar, 111);
	this->cCommand.Add(m_CommandNames.ChatBan, 104);
	this->cCommand.Add(m_CommandNames.UnbanChat, 106);
	this->cCommand.Add(m_CommandNames.SetGW, 202);
	this->cCommand.Add(m_CommandNames.SoccerStart, 204);
	this->cCommand.Add(m_CommandNames.SetRequest, 203);
	this->cCommand.Add(m_CommandNames.SendKundunInfo, 320);
	this->cCommand.Add(m_CommandNames.KundunSetLife, 321);
	this->cCommand.Add(m_CommandNames.ResetCMD, 412);
	this->cCommand.Add(m_CommandNames.SvInfoCMD, 423);
	this->cCommand.Add(m_CommandNames.CharInfoCMD, 399);
	this->cCommand.Add(m_CommandNames.HideCMD, 416);
	this->cCommand.Add(m_CommandNames.UnHideCMD, 417);
	this->cCommand.Add(m_CommandNames.ClearInvCMD, 418);
	this->cCommand.Add(m_CommandNames.ClearEventInvCMD, 528);
	this->cCommand.Add(m_CommandNames.MarryDivorceCMD, 422);

	if (g_ConfigRead.server.GetServerType() == SERVER_CASTLE)
	{
		this->cCommand.Add(m_CommandNames.CrywolfControlCMD, 398);
		this->cCommand.Add(m_CommandNames.CastleSiegeSetOwnerCMD, 331);
		this->cCommand.Add(m_CommandNames.CastleSiegeSetRegisterCMD, 332);
		this->cCommand.Add(m_CommandNames.CastleSiegeSetRegMarkCMD, 333);
		this->cCommand.Add(m_CommandNames.CastleSiegeSetNotifyCMD, 334);
		this->cCommand.Add(m_CommandNames.CastleSiegeSetReadyCMD, 335);
		this->cCommand.Add(m_CommandNames.CastleSiegeSetEndCMD, 336);
		this->cCommand.Add(m_CommandNames.CastleSiegeGetOwnerCMD, 337);
		this->cCommand.Add(m_CommandNames.CastleSiegeGetStateCMD, 338);
		this->cCommand.Add(m_CommandNames.CastleSiegeSetStartCMD, 339);
		this->cCommand.Add(m_CommandNames.CastleSiegeChangeSideCMD, 340);
	}

	else
	{
		this->cCommand.Add(m_CommandNames.KanturuSetStandbyCMD, 413);
		this->cCommand.Add(m_CommandNames.KanturuSetMayaCMD, 414);
		this->cCommand.Add(m_CommandNames.KanturuSetTowerCMD, 415);
	}

	this->cCommand.Add(m_CommandNames.ArcaStartCMD, 460);	// ARCACMD
	this->cCommand.Add(m_CommandNames.ArcaStateCMD, 461);	// ARCACMD
	this->cCommand.Add(m_CommandNames.DiscordLinkCMD, 570);	// DISCORDLINK
	this->cCommand.Add(m_CommandNames.BanCharCMD, 426);
	this->cCommand.Add(m_CommandNames.UnBanCharCMD, 427);
	this->cCommand.Add(m_CommandNames.BanAccCMD, 424);
	this->cCommand.Add(m_CommandNames.UnBanAccCMD, 425);
	this->cCommand.Add(m_CommandNames.CrewCMD, 428);
	this->cCommand.Add(m_CommandNames.GlobalPostCMD, 429);
	this->cCommand.Add(m_CommandNames.SetPKCMD, 421);
	this->cCommand.Add(m_CommandNames.OffTradeCMD, 433);
	this->cCommand.Add(m_CommandNames.DCFriendCMD, 440);
	this->cCommand.Add(m_CommandNames.OffLevelCMD, 449);
	this->cCommand.Add(m_CommandNames.GremoryGiftCMD, 450);
	this->cCommand.Add(m_CommandNames.ScrambleCMD, 534);
	this->cCommand.Add(m_CommandNames.ChangeItemCMD, 455);
	this->cCommand.Add(m_CommandNames.UpgradeItemCMD, 456);
	this->cCommand.Add(m_CommandNames.ClearBagCMD, 457);
	this->cCommand.Add(m_CommandNames.EventTimerCMD, 539);	// no case in the dump
	this->cCommand.Add(m_CommandNames.ReloadCMD, 515);
	this->cCommand.Add(m_CommandNames.ChangeClassCMD, 516);
	this->cCommand.Add(m_CommandNames.ChangeGPCMD, 517);
	this->cCommand.Add(m_CommandNames.ChangeZENCMD, 518);
	this->cCommand.Add(m_CommandNames.ConditionCMD, 519);
	this->cCommand.Add(m_CommandNames.OptionRemoveCMD, 520);
	this->cCommand.Add(m_CommandNames.TransferCMD, 521);
	this->cCommand.Add(m_CommandNames.TraceGPCMD, 522);
	this->cCommand.Add(m_CommandNames.RecordCMD, 523);
	this->cCommand.Add(m_CommandNames.ZiziChangeCMD, 524);
	this->cCommand.Add(m_CommandNames.CoinGMCMD, 525);
	this->cCommand.Add(m_CommandNames.StatBuyCoinCMD, 526);
	this->cCommand.Add(m_CommandNames.StatBuyGPCMD, 527);
	this->cCommand.Add(m_CommandNames.WPointTransferCMD, 530);
	this->cCommand.Add(m_CommandNames.GPointTransferCMD, 531);
	this->cCommand.Add(m_CommandNames.GrandResetCMD, 532);
	this->cCommand.Add(m_CommandNames.InfoCMD, 533);
	this->cCommand.Add(m_CommandNames.OnlineGPCMD, 535);
	this->cCommand.Add(m_CommandNames.StatResetCMD, 536);
	this->cCommand.Add(m_CommandNames.CustomLockCMD, 537);	// no case in the dump
	this->cCommand.Add(m_CommandNames.CustomSellCMD, 538);
	this->cCommand.Add(m_CommandNames.PostBanCMD, 540);
	this->cCommand.Add(m_CommandNames.PostUnBanCMD, 541);
	this->cCommand.Add(m_CommandNames.MLResetCMD, 542);
	this->cCommand.Add(m_CommandNames.CommandInfoCMD, 543);
	this->cCommand.Add(m_CommandNames.QuestCMD, 544);
	this->cCommand.Add(m_CommandNames.OverlapCMD, 545);
	this->cCommand.Add(m_CommandNames.RegIceWindCMD, 546);
	this->cCommand.Add(m_CommandNames.AutoExchangeSwitchCMD, 547);
	this->cCommand.Add(m_CommandNames.CustomQuestCMD, 548);
	this->cCommand.Add(m_CommandNames.HuntStatusCMD, 549);
	this->cCommand.Add(m_CommandNames.HuntQuestCMD, 550);
	this->cCommand.Add(m_CommandNames.HuntBattleCMD, 551);
	this->cCommand.Add(m_CommandNames.AutoStatsCMD, 552);
	this->cCommand.Add(m_CommandNames.HideIconCMD, 553);
	this->cCommand.Add(m_CommandNames.MonsterSpawnCMD, 554);
	this->cCommand.Add(m_CommandNames.DisableIconCMD, 555);
	this->cCommand.Add(m_CommandNames.AgeCMD, 556);
	this->cCommand.Add(m_CommandNames.MLSFourthResetCMD, 558);
	this->cCommand.Add(m_CommandNames.MLSResetCMD, 557);
	this->cCommand.Add(m_CommandNames.AntiAFKCMD, 559);
	this->cCommand.Add(m_CommandNames.AutoResetCMD, 563);
	this->cCommand.Add(m_CommandNames.RaffleCMD, 560);
	this->cCommand.Add(m_CommandNames.LottoCMD, 561);
	this->cCommand.Add(m_CommandNames.HitOrderCMD, 562);
	this->cCommand.Add(m_CommandNames.AutoStatCMD, 566);
	this->cCommand.Add(m_CommandNames.SetZenCMD, 600);	// S22 custom /setxxx <character> <value> (CGMMng::SetCharacterValue)
	this->cCommand.Add(m_CommandNames.SetRuudCMD, 601);
	this->cCommand.Add(m_CommandNames.SetLevelCMD, 602);
	this->cCommand.Add(m_CommandNames.SetMasterLevelCMD, 603);
	this->cCommand.Add(m_CommandNames.SetStrCMD, 604);
	this->cCommand.Add(m_CommandNames.SetAgiCMD, 605);
	this->cCommand.Add(m_CommandNames.SetVitCMD, 606);
	this->cCommand.Add(m_CommandNames.SetEneCMD, 607);
	this->cCommand.Add(m_CommandNames.SetCmdCMD, 608);
	this->cCommand.Add(m_CommandNames.SetLevelPointsCMD, 609);

	// dump 140424DE0
	this->cCommand.Add(m_CommandNames.HuntShopCMD, 458);
	this->cCommand.Add(m_CommandNames.HuntWareCMD, 459);
	this->cCommand.Add(m_CommandNames.DecSTRCMD, 509);
	this->cCommand.Add(m_CommandNames.DecAGICMD, 510);
	this->cCommand.Add(m_CommandNames.DecVITCMD, 511);
	this->cCommand.Add(m_CommandNames.DecENECMD, 512);
	this->cCommand.Add(m_CommandNames.DecCMDCMD, 513);
	this->cCommand.Add(m_CommandNames.ClassUPCMD, 514);

	// hard coded names (strings of the dump next to the Commands.ini defaults)
	this->cCommand.Add("/remaintime", 201);
	this->cCommand.Add("/info", 401);
	this->cCommand.Add("/i", 402);
	this->cCommand.Add("/zxcgetaccinformationforuserzxc", 430);
	this->cCommand.Add("/unlock", 431);
	this->cCommand.Add("/lock", 432);
	this->cCommand.Add("/idle", 434);
	this->cCommand.Add("/ifsetcheat", 441);
	this->cCommand.Add("/ifsetday", 442);
	this->cCommand.Add("/ifwarpzone", 443);
	this->cCommand.Add("/mlsreset", 444);
	this->cCommand.Add("/gethp", 445);
	this->cCommand.Add("/trans", 446);
	this->cCommand.Add("/test", 448);
	this->cCommand.Add("/offdebug", 451);
	this->cCommand.Add("/ccsblow", 452);
	this->cCommand.Add("/ccstrap", 453);
	this->cCommand.Add("/questchangeday", 454);
	this->cCommand.Add("/labtestclear", 529);
	this->cCommand.Add("/itemunlock", 564);
	this->cCommand.Add("/itemlock", 565);
	this->WatchTargetIndex = -1;
}

void CGMMng::ManagerInit()
{
	for ( int n = 0;n<MAX_GAME_MASTER ; n++ )
	{
		this->ManagerIndex[n] = -1;
	}
}

int CGMMng::ManagerAdd(char* name, int aIndex)
{
	for ( int n=0 ; n<MAX_GAME_MASTER ; n++ )
	{
		if ( this->ManagerIndex[n] == -1 )
		{
			strcpy(this->szManagerName[n], name);
			this->ManagerIndex[n] = aIndex;
			return n;
		}
	}

	return -1;
}

void CGMMng::ManagerDel(char* name)
{
	for ( int n=0;n<MAX_GAME_MASTER;n++)
	{
		if ( this->ManagerIndex[n] != -1 )
		{
			if ( strcmp(this->szManagerName[n], name) == 0 )
			{
				this->ManagerIndex[n] = -1;
				break;
			}
		}
	}
}

void CGMMng::DataSend(unsigned char* szMsg, int size)
{
	for ( int n=0;n<MAX_GAME_MASTER;n++ )
	{
		if ( this->ManagerIndex[n] != -1 )
		{
			::IOCP.DataSend(this->ManagerIndex[n], szMsg, size);
		}
	}
}

void CGMMng::BattleInfoSend(char* Name1, BYTE score1, char* Name2, BYTE score2)
{
	for ( int n=0;n<MAX_GAME_MASTER;n++ )
	{
		if ( this->ManagerIndex[n] != -1 )
		{
			GSProtocol.GCGoalSend(this->ManagerIndex[n], Name1, score1, Name2, score2);
		}
	}
}

int CGMMng::GetCmd(char* szCmd)
{
	for ( int n	=0; n< MAX_GM_COMMAND ; n++ )
	{
		if ( this->cCommand.nCmdCode[n] > 0 )
		{
			if ( stricmp(szCmd, this->cCommand.szCmd[n]) == 0 )
			{
				return this->cCommand.nCmdCode[n];
			}
		}
	}

	return 0;
}

// dump 140424D00: commands a player under the security lock may use with Common.ini [Custom] CustomLockCaoz
// (/post, /pkclear, /addstr../addcmd, /reset, /gpost, /unlock)
bool CGMMng::IsCmdAllowedLocked(int iCmd)
{
	switch (iCmd)
	{
		case 391: case 392: case 393: case 394: case 395: case 396: case 397: case 412: case 429: case 431:
			return true;
	}

	return false;
}


char* CGMMng::GetTokenString()
{
	char seps[2] = " ";
	return strtok(0, seps);
}

int CGMMng::GetTokenNumber()
{
	char seps[2] = " ";
	char * szToken = strtok(0, seps);

	if ( szToken != NULL )
	{
		return atoi(szToken);
	}

	return 0;
}

void PostSend(LPOBJ lpObj, char * szMessage)
{
	PostSendName(lpObj->Name, szMessage, g_ConfigRead.data.post.btPostColorRGB);	// dump 140409C10
}

// dump 140409DB0 (and 140409C10 with the name of the player and the PostCMD color): FA:10 type 0 to every player that does not
// block the sender
void PostSendName(char * szName, char * szMessage, BYTE * btColorRGB)
{
	PMSG_POST_DATA pMsg;
	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xFA, 0x10, sizeof(pMsg));

	pMsg.btType = 0;
	memcpy(pMsg.btColorRGB, btColorRGB, sizeof(pMsg.btColorRGB));

	char szSender[MAX_ACCOUNT_LEN + 1] = { 0 };
	strncpy(szSender, szName, MAX_ACCOUNT_LEN);

	memcpy(pMsg.szName, szSender, MAX_ACCOUNT_LEN);
	memcpy(pMsg.szServerName, g_ConfigRead.server.GetServerName(), 50);

	strncpy(pMsg.szMessage, szMessage, sizeof(pMsg.szMessage) - 1);

	for (int n = g_ConfigRead.server.GetObjectStartUserIndex(); n < g_ConfigRead.server.GetObjectMax(); n++)
	{
		if (gObj[n].Connected == PLAYER_PLAYING && gObj[n].Type == OBJ_USER && gObjIsChatBlocked(&gObj[n], szSender) == false)
		{
			strncpy(pMsg.szTag, Lang.GetText(gObj[n].m_iLangID,334), sizeof(pMsg.szTag));	// dump 140409C10: in the language of the receiver
			IOCP.DataSend(n, (LPBYTE)&pMsg, sizeof(pMsg));
		}
	}
}

// dump 140411E42: no warehouse switch in the event maps and the instance contents
static bool IsSwitchWareBlockedMap(int iMap)
{
	if ((iMap >= MAP_INDEX_BLOODCASTLE1 && iMap <= MAP_INDEX_BLOODCASTLE7) || CC_MAP_RANGE(iMap) || DS_MAP_RANGE(iMap) ||
		(iMap >= MAP_INDEX_ILLUSIONTEMPLE1 && iMap < MAP_INDEX_ILLUSIONTEMPLE6) || ITL_MAP_RANGE(iMap) || DG_MAP_RANGE(iMap))
	{
		return true;
	}

	if (IsGaionInstanceMap(iMap) == true || Is4thQuestInstanceMap(iMap) == true || Is5thQuestInstanceMap(iMap) == true || IsLabyrinthInstanceMap(iMap) == true)
	{
		return true;
	}

	if (iMap == MAP_INDEX_CHAOSCASTLE_SURVIVAL || iMap == MAP_INDEX_DEVILSQUARE_FINAL || DSN_MAP_RANGE(iMap) || iMap == MAP_INDEX_BOSS_BATTLE)
	{
		return true;
	}

	return false;
}

// Local SDK integration of S22 IGC.GameServer_R_dump.exe sub_14066E5C0: self-defense consumers use the producer's QWORD monotonic clock.
// S22 custom GM commands 600..609: /setzen /setruud /setlvl /setmlvl /setstr /setagi /setvit /setene /setcmd /setlvlpoints
// <character> <value>. Administrator only (Authority 0x20, as /item). The character must be playing on this GameServer.
// Values are clamped to the server limits: MAX_ZEN, Common.ini UserMaxLevel / MLUserMaxLevel, CalcCharacter.ini Max<Stat>.
// Level sets the experience to the start of that level; master level restarts its experience at 0. Free points are not changed
// by /setlvl or /setmlvl. The client is updated live (money, ruud, level up, master data, FA:90 stat + free points).
static void GMSetCharacterValue(LPOBJ lpObj, int iCommand, const char* szCmd, const char* szName, const char* szValue)
{
	static const char* s_szWhat[10] = { "zen", "ruud", "level", "master level", "strength", "agility", "vitality", "energy", "command", "level up points" };
	int iSlot = iCommand - 600;

	if (szName == NULL || szValue == NULL)
	{
		MsgOutput(lpObj->m_Index, "Usage: %s <character> <value>", szCmd);
		return;
	}

	char* lpEnd = NULL;
	INT64 i64Value = _strtoi64(szValue, &lpEnd, 10);

	if (lpEnd == szValue || *lpEnd != 0 || i64Value < 0)
	{
		MsgOutput(lpObj->m_Index, "%s: the value must be a number, 0 or more", szCmd);
		return;
	}

	int iIndex = gObjGetIndex((char*)szName);

	if (ObjectMaxRange(iIndex) == FALSE || gObj[iIndex].Type != OBJ_USER || gObj[iIndex].Connected != PLAYER_PLAYING)
	{
		MsgOutput(lpObj->m_Index, "%s: %s is not playing on this server", szCmd, szName);
		return;
	}

	LPOBJ lpTarget = &gObj[iIndex];
	INT64 i64Min = 0;
	INT64 i64Max = 0;

	switch (iCommand)
	{
		case 600: i64Max = MAX_ZEN; break;
		case 601: i64Max = 2000000000; break;
		case 602: i64Min = 1; i64Max = g_ConfigRead.data.common.UserMaxLevel; break;
		case 603: i64Max = g_ConfigRead.data.common.MLUserMaxLevel; break;
		case 604: i64Max = g_MaxStrength; break;
		case 605: i64Max = g_MaxAgility; break;
		case 606: i64Max = g_MaxVitality; break;
		case 607: i64Max = g_MaxEnergy; break;
		case 608: i64Max = g_MaxCommand; break;
		case 609: i64Max = 2000000000; break;
		default: return;
	}

	if (iCommand >= 604 && iCommand <= 608 && i64Max > 65535)	// stats are WORD
	{
		i64Max = 65535;
	}

	if (i64Value < i64Min) i64Value = i64Min;
	if (i64Value > i64Max) i64Value = i64Max;

	switch (iCommand)
	{
		case 600:
			lpTarget->m_PlayerData->Money = (int)i64Value;
			GSProtocol.GCMoneySend(iIndex, lpTarget->m_PlayerData->Money);
			break;

		case 601:
			lpTarget->m_PlayerData->Ruud = (int)i64Value;
			GSProtocol.GCSendRuud(iIndex, lpTarget->m_PlayerData->Ruud, 0, false);
			break;

		case 602:
			lpTarget->Level = (short)i64Value;
			lpTarget->m_PlayerData->Experience = gLevelExperience[lpTarget->Level - 1];
			lpTarget->m_PlayerData->NextExp = gLevelExperience[lpTarget->Level];
			gObjCalCharacter.CalcCharacter(iIndex);
			GSProtocol.GCLevelUpMsgSend(iIndex, 1);
			break;

		case 603:
			lpTarget->m_PlayerData->MasterLevel = (short)i64Value;
			lpTarget->m_PlayerData->MasterExperience = 0;
			lpTarget->m_PlayerData->MasterNextExp = g_MasterLevelSkillTreeSystem.gObjNextMLExpCal(lpTarget);
			gObjCalCharacter.CalcCharacter(iIndex);
			g_MasterLevelSkillTreeSystem.SendMLData(lpTarget);
			break;

		case 604: case 605: case 606: case 607: case 608:
		{
			BYTE btStat = (BYTE)(iCommand - 604);	// LEVELUP_STAT_STRENGTH .. LEVELUP_STAT_LEADERSHIP

			EnterCriticalSection(&lpTarget->m_PlayerData->AgiCheckCriti);

			switch (btStat)
			{
				case 0: lpTarget->m_PlayerData->Strength = (WORD)i64Value; break;
				case 1: lpTarget->m_PlayerData->Dexterity = (WORD)i64Value; lpTarget->m_PlayerData->AgilityCheckDelay = GetTickCount(); break;
				case 2: lpTarget->m_PlayerData->Vitality = (WORD)i64Value; break;
				case 3: lpTarget->m_PlayerData->Energy = (WORD)i64Value; break;
				case 4: lpTarget->Leadership = (WORD)i64Value; break;
			}

			LeaveCriticalSection(&lpTarget->m_PlayerData->AgiCheckCriti);

			gObjCalCharacter.CalcCharacter(iIndex);
			GSProtocol.GCLevelUpPointSend(iIndex, btStat);
			break;
		}

		case 609:
			lpTarget->m_PlayerData->LevelUpPoint = (int)i64Value;
			GSProtocol.GCLevelUpPointSend(iIndex, 0);
			break;
	}

	MsgOutput(lpObj->m_Index, "%s: %s %s set to %I64d", szCmd, lpTarget->Name, s_szWhat[iSlot], i64Value);

	if (iIndex != lpObj->m_Index)
	{
		MsgOutput(iIndex, "A GM set your %s to %I64d", s_szWhat[iSlot], i64Value);
	}

	g_Log.Add("[GM Set] [%s][%s] set [%s][%s] %s = %I64d", lpObj->AccountID, lpObj->Name, lpTarget->AccountID, lpTarget->Name, s_szWhat[iSlot], i64Value);
	GMLog->Output("[GM Set] [%s][%s] set [%s][%s] %s = %I64d", lpObj->AccountID, lpObj->Name, lpTarget->AccountID, lpTarget->Name, s_szWhat[iSlot], i64Value);
}

int CGMMng::ManagementProc(LPOBJ lpObj, char* szCmd, int aIndex)
{
	char seps[2] = " ";
	char* szCmdToken;
	char string[256];
	char szId[20];
	char* pId = szId;
	int len = strlen(szCmd);
	int command_number;

	if (len < 1 || len > 250)
	{
		return 0;
	}

	if (LuaPlugin_OnUseCommand(lpObj->m_Index, szCmd) != 0) // Plugins\LuaAPI (dump ManagementProc -> 1404252F0): 1 blocks the command
	{
		return 1;
	}

	memset(szId, 0, sizeof(szId));
	strcpy(string, szCmd);
	szCmdToken = strtok(string, seps);
	command_number = this->GetCmd(szCmdToken);

	if (command_number != 392 && command_number != 412)
	{
		CommandLog->Output("[%s][%s][%s] Used command: %s [AUTH: %d]",
						   lpObj->AccountID, lpObj->Name, lpObj->m_PlayerData->Ip_addr, szCmdToken,
						   lpObj->Authority);
	}

	switch (command_number)
	{
		case 331:
		{
			pId = this->GetTokenString();
			g_CastleSiege.OperateGmCommand(lpObj->m_Index, 0, pId);
		}
		break;
		case 332:
		{
			pId = this->GetTokenString();
			g_CastleSiege.OperateGmCommand(lpObj->m_Index, 1, pId);
		}
		break;
		case 333:
		{
			pId = this->GetTokenString();
			g_CastleSiege.OperateGmCommand(lpObj->m_Index, 2, pId);
		}
		break;
		case 334:
		{
			pId = this->GetTokenString();
			g_CastleSiege.OperateGmCommand(lpObj->m_Index, 3, pId);
		}
		break;
		case 335:
		{
			pId = this->GetTokenString();
			g_CastleSiege.OperateGmCommand(lpObj->m_Index, 4, pId);
		}
		break;
		case 336:
		{
			pId = this->GetTokenString();
			g_CastleSiege.OperateGmCommand(lpObj->m_Index, 5, pId);
		}
		break;
		case 337:
		{
			pId = this->GetTokenString();
			g_CastleSiege.OperateGmCommand(lpObj->m_Index, 6, pId);
		}
		break;
		case 338:
		{
			pId = this->GetTokenString();
			g_CastleSiege.OperateGmCommand(lpObj->m_Index, 7, pId);
		}
		break;
		case 339:
		{
			pId = this->GetTokenString();
			g_CastleSiege.OperateGmCommand(lpObj->m_Index, 9, pId);
		}
		break;
		case 340:
		{
			pId = this->GetTokenString();
			g_CastleSiege.OperateGmCommand(lpObj->m_Index, 8, pId);
		}
		break;
		case 217: // 116:
		{
			if ((lpObj->Authority & 2) != 2 && (lpObj->Authority & 0x20) != 0x20)
			{
				return 0;
			}

			if ((lpObj->GameMaster & GM_COMMAND_FIRECRACKER) != GM_COMMAND_FIRECRACKER)
			{
				MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID, 424));
				return 0;
			}

			g_Log.Add("Use GM Command -> [ %s ]\t[ %s ]\t[ %s ] : %s",
					  lpObj->m_PlayerData->Ip_addr, lpObj->AccountID, lpObj->Name, "FIRECRACK.");

			CommandLog->Output("Use GM Command -> [ %s ]\t[ %s ]\t[ %s ] : %s",
							   lpObj->m_PlayerData->Ip_addr, lpObj->AccountID, lpObj->Name, "FIRECRACK.");

			int x = lpObj->X;
			int y = lpObj->Y;
			PMSG_SERVERCMD pMsg;

			PHeadSubSetB((LPBYTE)&pMsg, S2C_CHARACTER, S2C_CHARACTER_SERVER_CMD, sizeof(pMsg));
			pMsg.CmdType = 0;

			for (int i = 0; i < 15; i++)
			{
				pMsg.X = x + (rand() % 5) * 2 - 4;
				pMsg.Y = y + (rand() % 5) * 2 - 4;
				GSProtocol.MsgSendV2(lpObj, (UCHAR*)&pMsg, sizeof(pMsg));
				::IOCP.DataSend(lpObj->m_Index, (UCHAR*)&pMsg, sizeof(pMsg));
			}
		}
		break;

		case 216: // 115:
		{
			if ((lpObj->Authority & 2) != 2 && (lpObj->Authority & 0x20) != 0x20)
			{
				return 0;
			}

			if ((lpObj->GameMaster & GM_COMMAND_DC_MOVE) != GM_COMMAND_DC_MOVE)
			{
				MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID, 425));
				return 0;
			}

			pId = this->GetTokenString();

			if (pId == NULL)
			{
				return 0;
			}

			LPOBJ lpTargetObj = gObjFind(pId);

			if (lpTargetObj == NULL)
			{
				return 0;
			}

			/*LogAddTDC(1,"Use GM Command -> [ %s ]	[ %s ]	[ %s ] / Target : [%s][%s] : %s ",
				lpObj->m_PlayerData->Ip_addr, lpObj->AccountID, lpObj->Name, lpTargetObj->AccountID,
				lpTargetObj->Name, "User Watching");*/

			char szTemp[256];

			if (this->WatchTargetIndex == lpTargetObj->m_Index)
			{
				this->WatchTargetIndex = -1;

				wsprintf(szTemp, "%s - invalid target", lpTargetObj->Name);
				GSProtocol.GCServerMsgStringSend(szTemp, lpObj->m_Index, 1);
			}
			else
			{
				wsprintf(szTemp, "%s - monitoring set", lpTargetObj->Name);
				GSProtocol.GCServerMsgStringSend(szTemp, lpObj->m_Index, 1);
				this->WatchTargetIndex = lpTargetObj->m_Index;

				if (lpTargetObj->Type == OBJ_USER)
				{
					lpTargetObj->m_PlayerData->m_bUserWatchTrace = true; // dump 14040AA5C: the packets of the user are traced (not cleared)
				}
			}
		}
		break;

		case 215: // 114:
		{
			if ((lpObj->Authority & 2) != 2 && (lpObj->Authority & 0x20) != 0x20)
			{
				return 0;
			}

			if ((lpObj->GameMaster & GM_COMMAND_DC_MOVE) != GM_COMMAND_DC_MOVE)
			{
				MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID, 425));
				return 0;
			}

			pId = this->GetTokenString();

			if (pId == NULL)
			{
				return 0;
			}

			int map;
			int iX;
			int iY;
			LPOBJ lpTargetObj = gObjFind(pId);
			int iIndex;

			if (lpTargetObj == NULL)
			{
				return 0;
			}

			g_Log.Add("Use GM Command -> [ %s ]\t[ %s ]\t[ %s ] / Target : [%s][%s] : %s",
					  lpObj->m_PlayerData->Ip_addr, lpObj->AccountID, lpObj->Name, lpTargetObj->AccountID,
					  lpTargetObj->Name, "User Tracking");

			GMLog->Output("Use GM Command -> [ %s ]\t[ %s ]\t[ %s ] / Target : [%s][%s] : %s",
						  lpObj->m_PlayerData->Ip_addr, lpObj->AccountID, lpObj->Name, lpTargetObj->AccountID,
						  lpTargetObj->Name, "User Tracking");

			map = lpTargetObj->MapNumber;
			iX = lpTargetObj->X;
			iY = lpTargetObj->Y;
			iIndex = lpObj->m_Index;

			if (iIndex >= 0)
			{
				if (map != lpObj->MapNumber) // dump 14040ACB4: the GM leaves its instance contents
				{
					gObjLeaveInstanceContents(lpObj, map);
				}

				gObjTeleport(iIndex, map, iX, iY);
			}
			if (map == MAP_INDEX_HATCHERY)
			{
				g_RaklionBattleUserMng.AddUserData(lpObj->m_Index);
			}
		}
		break;
		case 214: // 113:
		{
			if ((lpObj->Authority & 2) != 2)
			{
				return 0;
			}

			if ((lpObj->GameMaster & GM_COMMAND_DC_MOVE) != GM_COMMAND_DC_MOVE)
			{
				MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID, 425));
				return 0;
			}

			g_Log.Add("Use GM Command -> [ %s ]\t[ %s ]\t[ %s ] : %s",
					  lpObj->m_PlayerData->Ip_addr, lpObj->AccountID, lpObj->Name,
					  "User Stat (connection)");
			int lc151 = 0;
			int lc152 = 400;
			int iTokenNumber = this->GetTokenNumber();

			if (iTokenNumber > 0)
			{
				lc151 = iTokenNumber;
			}

			int iTokenNumber2 = this->GetTokenNumber();

			if (iTokenNumber2 > 0)
			{
				lc152 = iTokenNumber2;
			}

			gObjSendUserStatistic(lpObj->m_Index, lc151, lc152);
		}
		break;

		case 100: // 100:
		{
			if ((lpObj->AuthorityCode & 4) != 4)
			{
				return 0;
			}

			if ((lpObj->GameMaster & GM_COMMAND_DC_MOVE) != GM_COMMAND_DC_MOVE)
			{
				MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID, 425));
				return 0;
			}

			pId = this->GetTokenString();

			if (pId == NULL)
			{
				return 0;
			}

			int iTargetIndex = gObjGetIndex(pId);

			if (iTargetIndex >= 0)
			{
				LPOBJ lpTargetObj = gObjFind(pId);

				if (lpTargetObj == NULL)
				{
					return 0;
				}

				if (lpTargetObj->m_bOff != false)
				{
					GJSetCharacterInfo(lpTargetObj, iTargetIndex, FALSE);
					lpTargetObj->m_bOff = false;
					gObjDel(iTargetIndex);
				}

				g_Log.Add("Use GM Command -> [ %s ]\t[ %s ]\t[ %s ] / Target : [%s][%s] : %s",
						  lpObj->m_PlayerData->Ip_addr, lpObj->AccountID, lpObj->Name, lpTargetObj->AccountID,
						  lpTargetObj->Name, "User Disconnect");

				GMLog->Output("Use GM Command -> [ %s ]\t[ %s ]\t[ %s ] / Target : [%s][%s] : %s",
							  lpObj->m_PlayerData->Ip_addr, lpObj->AccountID, lpObj->Name, lpTargetObj->AccountID,
							  lpTargetObj->Name, "User Disconnect");

				g_Log.Add("%s is forced to disconnect", pId);

				GSProtocol.GCSendDisableReconnect(iTargetIndex);
				// IOCP.CloseClient(iTargetIndex);
			}
			else if (g_ConfigRead.data.common.IsJoinMu)
			{
				GDReqDisconnectOtherChannel(pId);
			}
		}
		break;

		case 112: // 108:
		{
			if ((lpObj->AuthorityCode & 4) != 4)
			{
				return 0;
			}

			if ((lpObj->GameMaster & GM_COMMAND_GUILD) != GM_COMMAND_GUILD)
			{
				MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID, 426));
				return 0;
			}

			g_Log.Add("Use GM Command -> [ %s ]\t[ %s ]\t[ %s ] : %s",
					  lpObj->m_PlayerData->Ip_addr, lpObj->AccountID, lpObj->Name,
					  "Guild Disconnect");

			GMLog->Output("Use GM Command -> [ %s ]\t[ %s ]\t[ %s ] : %s",
						  lpObj->m_PlayerData->Ip_addr, lpObj->AccountID, lpObj->Name,
						  "Guild Disconnect");

			pId = this->GetTokenString();

			if (pId == NULL)
			{
				return 0;
			}

			_GUILD_INFO_STRUCT* lpGuild = Guild.SearchGuild(pId);
			int iIndex;

			if (lpGuild != NULL)
			{
				for (int i = 0; i < MAX_USER_GUILD; i++)
				{
					if (lpGuild->Index[i] >= 0)
					{
						iIndex = lpGuild->Index[i];

						if (iIndex >= 0)
						{
							g_Log.Add("%s is forced to disconnect", pId);
							IOCP.CloseClient(iIndex);
						}
					}
				}
			}
		}
		break;

		case 101: // 101:
		{
			if ((lpObj->GameMaster & GM_COMMAND_GUILD) == GM_COMMAND_GUILD && (lpObj->GameMaster & GM_COMMAND_DC_MOVE) == GM_COMMAND_DC_MOVE)
			{
				pId = this->GetTokenString();

				if (pId == NULL)
				{
					return 0;
				}

				int iTokenNumber1 = this->GetTokenNumber();
				int iTokenNumber2 = this->GetTokenNumber();
				int iTokenNumber3 = this->GetTokenNumber();
				int iIndex = gObjGetIndex(pId);
				LPOBJ lpTargetObj;

				if (iIndex >= 0)
				{
					lpTargetObj = gObjFind(pId);

					if (lpTargetObj == NULL)
					{
						return 0;
					}

					int nCurrentMap = lpTargetObj->MapNumber;

					g_Log.Add("Use GM Command -> [ %s ]\t[ %s ]\t[ %s ] / Target : [%s][%s] : %s",
							  lpObj->m_PlayerData->Ip_addr, lpObj->AccountID, lpObj->Name, lpTargetObj->AccountID,
							  lpTargetObj->Name, "User SetPosition");

					GMLog->Output("Use GM Command -> [ %s ]\t[ %s ]\t[ %s ] / Target : [%s][%s] : %s",
								  lpObj->m_PlayerData->Ip_addr, lpObj->AccountID, lpObj->Name, lpTargetObj->AccountID,
								  lpTargetObj->Name, "User SetPosition");

					if (nCurrentMap != iTokenNumber1) // dump 14040B782: the target leaves its instance contents
					{
						gObjLeaveInstanceContents(lpTargetObj, iTokenNumber1);
					}

					gObjTeleport(iIndex, iTokenNumber1, iTokenNumber2, iTokenNumber3);

					if (nCurrentMap != iTokenNumber1)
					{
						g_SendNPCInfo.SendNpcCoordinate(lpTargetObj->m_Index, lpTargetObj->MapNumber, 0);
						g_SendNPCInfo.SendPortalCoordinate(lpTargetObj->m_Index, lpTargetObj->MapNumber);
						GCSendExpBonusInfo(lpTargetObj->m_Index); // dump 14040B9F0 / 1404118FB / 140415C3C: C2 FA:1A exp breakdown
					}
				}
			}
			else
			{
				pId = this->GetTokenString();

				if (pId != NULL)
				{
					int lc165 = -1;
					int lc166 = 0;
					int lc167 = 0;

					if (lpObj->Teleport != 0)
					{
						GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID, 153), lpObj->m_Index, 1);
						return 0;
					}

					if ((lpObj->m_IfState.use) != 0)
					{
						if (lpObj->m_IfState.type == 3)
						{
							lpObj->TargetNpcNumber = -1;
							gObjSetIfState(lpObj->m_Index, 0, 0, 0, "CGMMng::ManagementProc"); // dump 14040BB21: use, state and type to 0
						}
					}

					if (lpObj->m_IfState.use > 0)
					{
						GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID, 153), lpObj->m_Index, 1);
						return 0;
					}

					if (lpObj->IsInBattleGround != false)
					{
						GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID, 153), lpObj->m_Index, 1);
						return 0;
					}
				}
			}
		}
		break;

		case 108: // 104:
		{
			if ((lpObj->AuthorityCode & 8) != 8)
			{
				return 0;
			}

			if ((lpObj->GameMaster & GM_COMMAND_GUILD) != GM_COMMAND_GUILD)
			{
				MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID, 426));
				return 0;
			}

			g_Log.Add("Use GM Command -> [ %s ]\t[ %s ]\t[ %s ] : %s",
					  lpObj->m_PlayerData->Ip_addr, lpObj->AccountID, lpObj->Name,
					  "Guild SetPosition");

			GMLog->Output("Use GM Command -> [ %s ]\t[ %s ]\t[ %s ] : %s",
						  lpObj->m_PlayerData->Ip_addr, lpObj->AccountID, lpObj->Name,
						  "Guild SetPosition");

			pId = this->GetTokenString();

			if (pId == NULL)
			{
				return 0;
			}

			int iTokenNumber1 = this->GetTokenNumber();
			int iTokenNumber2 = this->GetTokenNumber();
			int iTokenNumber3 = this->GetTokenNumber();
			_GUILD_INFO_STRUCT* lpGuild = Guild.SearchGuild(pId);
			int iIndex;

			if (lpGuild != NULL)
			{
				for (int i = 0; i < MAX_USER_GUILD; i++)
				{
					if (lpGuild->Index[i] >= 0)
					{
						iIndex = lpGuild->Index[i];
						gObjTeleport(iIndex, iTokenNumber1, iTokenNumber2++, iTokenNumber3);
					}
				}
			}
		}
		break;

		case 109: // 105:
		{
			if ((lpObj->Authority & 2) == 2)
			{
				if ((lpObj->GameMaster & GM_COMMAND_BATTLESOCCER) != GM_COMMAND_BATTLESOCCER)
				{
					MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID, 427));
					return 0;
				}

				g_Log.Add("Use GM Command -> [ %s ]\t[ %s ]\t[ %s ] : %s",
						  lpObj->m_PlayerData->Ip_addr, lpObj->AccountID, lpObj->Name,
						  "Start BattleSoccer");

				GMLog->Output("Use GM Command -> [ %s ]\t[ %s ]\t[ %s ] : %s",
							  lpObj->m_PlayerData->Ip_addr, lpObj->AccountID, lpObj->Name,
							  "Start BattleSoccer");

				BattleSoccerGoalStart(0);
			}
		}
		break;

		case 110: // 106:
		{
			if ((lpObj->Authority & 2) == 2)
			{
				if ((lpObj->GameMaster & GM_COMMAND_BATTLESOCCER) != GM_COMMAND_BATTLESOCCER)
				{
					MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID, 856));
					return 0;
				}

				g_Log.Add("Use GM Command -> [ %s ]\t[ %s ]\t[ %s ] : %s",
						  lpObj->m_PlayerData->Ip_addr, lpObj->AccountID, lpObj->Name,
						  "Stop BattleSoccer");

				GMLog->Output("Use GM Command -> [ %s ]\t[ %s ]\t[ %s ] : %s",
							  lpObj->m_PlayerData->Ip_addr, lpObj->AccountID, lpObj->Name,
							  "Stop BattleSoccer");

				BattleSoccerGoalEnd(0);
			}
			else
			{
				if (lpObj->m_PlayerData->lpGuild != NULL)
				{
					if (lpObj->m_PlayerData->lpGuild->WarType == 1)
					{
						strcmp(lpObj->Name, lpObj->m_PlayerData->lpGuild->Names[0]);
					}
				}
			}
		}

		break;

		case 111: // 107:
		{
			if ((lpObj->Authority & 2) == 2)
			{
				if ((lpObj->GameMaster & GM_COMMAND_GUILD) != GM_COMMAND_GUILD)
				{
					MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID, 426));
					return 0;
				}

				g_Log.Add("Use GM Command -> [ %s ]\t[ %s ]\t[ %s ] : %s",
						  lpObj->m_PlayerData->Ip_addr, lpObj->AccountID, lpObj->Name, "End GuildWar");

				GMLog->Output("Use GM Command -> [ %s ]\t[ %s ]\t[ %s ] : %s",
							  lpObj->m_PlayerData->Ip_addr, lpObj->AccountID, lpObj->Name, "End GuildWar");

				char* szGuild = this->GetTokenString();

				if (szGuild != NULL)
				{
					GSProtocol.GCManagerGuildWarEnd(szGuild);
				}
			}
			else
			{
				if (lpObj->m_PlayerData->lpGuild != NULL && lpObj->m_PlayerData->lpGuild->lpTargetGuildNode != NULL)
				{
					if (strcmp(lpObj->Name, lpObj->m_PlayerData->lpGuild->Names[0]) == 0)
					{
						if (lpObj->m_PlayerData->lpGuild->BattleGroundIndex >= 0 && lpObj->m_PlayerData->lpGuild->WarType == 1)
						{
							::gObjAddMsgSendDelay(lpObj, 7, aIndex, 10000, 0);

							// dump 14040C46B..14040C5A4: type 1 notice of text 61 in the languages 0..5 (14064CE80), every member of
							// both guilds gets the text of its language (1405CFC10 -> 14064D1E0)
							NOTICE_LANG Notice;

							memset(&Notice, 0, sizeof(Notice));

							for (int i = 0; i < MAX_NOTICE_LANG; i++)
							{
								TNotice::MakeNoticeLang(&Notice, 1, i, Lang.GetText(i, 61), lpObj->m_PlayerData->lpGuild->Names[0]);
							}

							_GUILD_INFO_STRUCT* lpWarGuild[2] = {lpObj->m_PlayerData->lpGuild, lpObj->m_PlayerData->lpGuild->lpTargetGuildNode};

							for (int g = 0; g < 2; g++)
							{
								if (lpWarGuild[g] == NULL)
								{
									continue;
								}

								for (int n = 0; n < MAX_USER_GUILD; n++)
								{
									if (lpWarGuild[g]->Use[n] != 0 && lpWarGuild[g]->Index[n] >= 0)
									{
										TNotice::SendNoticeLangToUser(lpWarGuild[g]->Index[n], &Notice);
									}
								}
							}
						}
					}
				}
			}
		}
		break;

		case 104: // 102:
		{
			if ((lpObj->AuthorityCode & 0x20) != 0x20)
			{
				return FALSE;
			}

			if ((lpObj->GameMaster & GM_COMMAND_DC_MOVE) != GM_COMMAND_DC_MOVE)
			{
				MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID, 425));
				return 0;
			}

			g_Log.Add("Use GM Command -> [ %s ]\t[ %s ]\t[ %s ] : %s", lpObj->m_PlayerData->Ip_addr, lpObj->AccountID,
					  lpObj->Name, "Ban Chatting");

			GMLog->Output("Use GM Command -> [ %s ]\t[ %s ]\t[ %s ] : %s", lpObj->m_PlayerData->Ip_addr, lpObj->AccountID,
						  lpObj->Name, "Ban Chatting");

			pId = this->GetTokenString();
			int BanTime = this->GetTokenNumber();

			if (pId == NULL)
			{
				return FALSE;
			}

			time_t bantime = time(NULL) + (BanTime * 60);

			int Index = ::gObjGetIndex(pId);

			if (ObjectMaxRange(Index) == TRUE)
			{
				LPOBJ lpTarget = &gObj[Index];

				lpTarget->PenaltyMask |= 1;
				lpTarget->Penalty |= 2;
				lpTarget->ChatBlockTime = bantime;
				MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID, 428));
			}
		}
		break;

		case 106: // 103:
		{
			if ((lpObj->AuthorityCode & 32) != 32)
			{
				return FALSE;
			}

			if ((lpObj->GameMaster & GM_COMMAND_DC_MOVE) != GM_COMMAND_DC_MOVE)
			{
				MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID, 425));
				return 0;
			}

			g_Log.Add("Use GM Command -> [ %s ]\t[ %s ]\t[ %s ] : %s", lpObj->m_PlayerData->Ip_addr, lpObj->AccountID,
					  lpObj->Name, "Free Ban-Chatting");

			GMLog->Output("Use GM Command -> [ %s ]\t[ %s ]\t[ %s ] : %s", lpObj->m_PlayerData->Ip_addr, lpObj->AccountID,
						  lpObj->Name, "Free Ban-Chatting");

			pId = this->GetTokenString();

			if (pId == NULL)
			{
				return FALSE;
			}

			int Index = ::gObjGetIndex(pId);

			if (ObjectMaxRange(Index) == TRUE)
			{
				LPOBJ lpTarget = &gObj[Index];

				lpTarget->PenaltyMask &= ~1;
				lpTarget->Penalty &= ~2;
				lpTarget->ChatBlockTime = 0;
				MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID, 428));
			}
		}
		break;

		case 200: // 109:
		{
			pId = this->GetTokenString();

			if (pId != NULL)
			{
				if (strlen(pId) >= 1)
				{
					GSProtocol.GCGuildWarRequestResult(pId, aIndex, 0);
				}
			}
		}

		break;

		case 202: // 111:
		{
			if ((lpObj->Authority & 2) == 2)
			{
				if ((lpObj->GameMaster & GM_COMMAND_GUILD) != GM_COMMAND_GUILD)
				{
					MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID, 426));
					return 0;
				}

				g_Log.Add("Use GM Command -> [ %s ]\t[ %s ]\t[ %s ] : %s", lpObj->m_PlayerData->Ip_addr, lpObj->AccountID,
						  lpObj->Name, "Set GuildWar");

				GMLog->Output("Use GM Command -> [ %s ]\t[ %s ]\t[ %s ] : %s", lpObj->m_PlayerData->Ip_addr, lpObj->AccountID,
							  lpObj->Name, "Set GuildWar");

				pId = this->GetTokenString();

				if (pId != NULL)
				{
					char* Rival = this->GetTokenString();

					if (Rival != NULL)
					{
						if (strlen(pId) >= 1)
						{
							if (strlen(Rival) >= 1)
							{
								GSProtocol.GCManagerGuildWarSet(pId, Rival, 1);
							}
						}
					}
				}
			}
		}

		break;

		case 204:
		{
			if (gEnableBattleSoccer != FALSE)
			{
				pId = this->GetTokenString();

				if (pId != NULL)
				{
					if (strlen(pId) >= 1)
					{
						GSProtocol.GCGuildWarRequestResult(pId, aIndex, 1);
					}
				}
			}
		}
		break;

		case 201: // 110:
		{
			gObjBillRequest(lpObj);
		}
		break;
			// Commands by [IGC] drakelv
		case 391:
		{
			if ((lpObj->Penalty & 0x10) == 0x10) // PostBanCMD
			{
				return 0;
			}

			if (lpObj->ChatLimitTime > 0)
			{
				MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID, 139), lpObj->ChatLimitTime);
				return FALSE;
			}

			if (lpObj->Level < g_ConfigRead.data.post.wPostLevel)
			{
				MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID, 429), g_ConfigRead.data.post.wPostLevel);
				return FALSE;
			}

			if (lpObj->m_PlayerData->m_iResets < g_ConfigRead.data.post.wPostMinReset)
			{
				MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID, 786), g_ConfigRead.data.post.wPostMinReset);
				return FALSE;
			}

			if (lpObj->m_PlayerData->Money < g_ConfigRead.data.post.iPostPrice)
			{
				MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID, 430), g_ConfigRead.data.post.iPostPrice);
				return FALSE;
			}

			if (strlen((char*)szCmd + strlen(this->m_CommandNames.PostCMD)) >= MAX_CHAT_LEN)
			{
				MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 642));
				return FALSE;
			}

			if (SwearFilter.CompareText(szCmd + strlen(this->m_CommandNames.PostCMD)) == true)
			{
				lpObj->m_PlayerData->SwearWarning++;

				if (lpObj->m_PlayerData->SwearWarning >= 3)
				{
					GSProtocol.GCSendDisableReconnect(aIndex);
					MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 431));
				}

				else
				{
					MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 432), lpObj->m_PlayerData->SwearWarning);
					lpObj->m_PlayerData->Money -= g_ConfigRead.data.post.iPostPrice * 2;
					GSProtocol.GCMoneySend(lpObj->m_Index, lpObj->m_PlayerData->Money);
				}

				return 0;
			}

			if (GetTickCount() - lpObj->m_PostCMDLastUseTick < (g_ConfigRead.data.post.dwPostCooldown * 1000))
			{
				MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 601), g_ConfigRead.data.post.dwPostCooldown);
				return 0;
			}

			lpObj->m_PostCMDLastUseTick = GetTickCount();
			lpObj->m_PlayerData->Money -= g_ConfigRead.data.post.iPostPrice;
			GSProtocol.GCMoneySend(lpObj->m_Index, lpObj->m_PlayerData->Money);

			PostSend(lpObj, (char*)szCmd + strlen(this->m_CommandNames.PostCMD));

			if (g_ConfigRead.data.common.PostGPReward > 0) // dump 14040D609: Common.ini [Custom] PostGPReward
			{
				this->CoinAdd(aIndex, 1, g_ConfigRead.data.common.PostGPReward, "CGMMng::ManagementProc", 0);
			}
			break;
		}

		case 429: // MultiCast Post (dump: the GlobalPostCMD level / cost in the checks, texts, swear penalty and charge)
		{
			if ((lpObj->Penalty & 0x10) == 0x10) // PostBanCMD
			{
				return 0;
			}

			if (lpObj->ChatLimitTime > 0)
			{
				MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID, 139), lpObj->ChatLimitTime);
				return FALSE;
			}

			if (lpObj->Level < g_ConfigRead.data.post.wGPostLevel)
			{
				MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID, 429), g_ConfigRead.data.post.wGPostLevel);
				return FALSE;
			}

			if (lpObj->m_PlayerData->m_iResets < g_ConfigRead.data.post.wGPostMinReset)
			{
				MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID, 786), g_ConfigRead.data.post.wGPostMinReset);
				return FALSE;
			}

			if (lpObj->m_PlayerData->Money < g_ConfigRead.data.post.iGPostPrice)
			{
				MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID, 430), g_ConfigRead.data.post.iGPostPrice);
				return FALSE;
			}

			if (SwearFilter.CompareText(szCmd + strlen(m_CommandNames.GlobalPostCMD)) == true)
			{
				lpObj->m_PlayerData->SwearWarning++;

				if (lpObj->m_PlayerData->SwearWarning >= 3)
				{
					GSProtocol.GCSendDisableReconnect(aIndex);
					MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 431));
					// IOCP.CloseClient(aIndex);
				}

				else
				{
					MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 432), lpObj->m_PlayerData->SwearWarning);
					lpObj->m_PlayerData->Money -= g_ConfigRead.data.post.iGPostPrice * 2;
					GSProtocol.GCMoneySend(lpObj->m_Index, lpObj->m_PlayerData->Money);
				}

				return 0;
			}

			if (GetTickCount() - lpObj->m_PostCMDLastUseTick < (g_ConfigRead.data.post.dwGPostCooldown * 1000))
			{
				MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 601), g_ConfigRead.data.post.dwGPostCooldown);
				return 0;
			}

			lpObj->m_PostCMDLastUseTick = GetTickCount();
			lpObj->m_PlayerData->Money -= g_ConfigRead.data.post.iGPostPrice;
			GSProtocol.GCMoneySend(lpObj->m_Index, lpObj->m_PlayerData->Money);

			GDReqGlobalPostMultiCast(lpObj->m_Index, (char*)szCmd + strlen(m_CommandNames.GlobalPostCMD)); // dump 14040DE03

			if (g_ConfigRead.data.common.PostGPReward > 0) // dump 14040DE08
			{
				this->CoinAdd(aIndex, 1, g_ConfigRead.data.common.PostGPReward, "CGMMng::ManagementProc", 0);
			}
			break;
		}
		break;
		case 393:
		{
			int Pontos;
			Pontos = GetTokenNumber();
			if (Pontos == NULL)
			{
				GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID, 434), lpObj->m_Index, 1);
				return FALSE;
			}
			if (lpObj->m_PlayerData->LevelUpPoint < Pontos || Pontos < 1)
			{
				GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID, 435), lpObj->m_Index, 1);
				return FALSE;
			}
			if ((Pontos + lpObj->m_PlayerData->Strength) > g_MaxStrength)
			{
				GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID, 436), lpObj->m_Index, 1);
				return FALSE;
			}
			lpObj->m_PlayerData->LevelUpPoint -= Pontos;
			lpObj->m_PlayerData->Strength += Pontos;

			GSProtocol.GCLevelUpPointSend(aIndex, 0); // audit: dump ManagementProc 14040E10B sends the S22 15-byte FA:90 (int free points at +7), not the 13-byte 9.5 PMSG_ADDSTATS

			gObjCalCharacter.CalcCharacter(aIndex);
			return TRUE;
		}
		break;
		case 394:
		{
			int Pontos;
			Pontos = GetTokenNumber();

			if (Pontos == NULL)
			{
				GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID, 434), lpObj->m_Index, 1);
				return FALSE;
			}
			if (lpObj->m_PlayerData->LevelUpPoint < Pontos || Pontos < 1)
			{
				GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID, 435), lpObj->m_Index, 1);
				return FALSE;
			}
			if ((Pontos + lpObj->m_PlayerData->Dexterity) > g_MaxAgility)
			{
				GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID, 436), lpObj->m_Index, 1);
				return FALSE;
			}

			EnterCriticalSection(&lpObj->m_PlayerData->AgiCheckCriti);
			lpObj->m_PlayerData->AgilityCheckDelay = GetTickCount();
			lpObj->m_PlayerData->Dexterity += Pontos;
			lpObj->m_PlayerData->LevelUpPoint -= Pontos;
			LeaveCriticalSection(&lpObj->m_PlayerData->AgiCheckCriti);

			GSProtocol.GCLevelUpPointSend(aIndex, 1); // audit: dump ManagementProc 14040E4AF sends the S22 15-byte FA:90 (int free points at +7), not the 13-byte 9.5 PMSG_ADDSTATS

			gObjCalCharacter.CalcCharacter(aIndex);
			return TRUE;
		}
		break;
		case 395:
		{
			int Pontos;
			Pontos = GetTokenNumber();
			if (Pontos == NULL)
			{
				GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID, 434), lpObj->m_Index, 1);
				return FALSE;
			}
			if (lpObj->m_PlayerData->LevelUpPoint < Pontos || Pontos < 1)
			{
				GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID, 435), lpObj->m_Index, 1);
				return FALSE;
			}
			if ((Pontos + lpObj->m_PlayerData->Vitality) > g_MaxVitality)
			{
				GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID, 436), lpObj->m_Index, 1);
				return FALSE;
			}

			lpObj->m_PlayerData->LevelUpPoint -= Pontos;
			lpObj->m_PlayerData->Vitality += Pontos;
			lpObj->MaxLife += lpObj->VitalityToLife * Pontos;
			gObjCalcMaxLifePower(lpObj->m_Index);

			GSProtocol.GCLevelUpPointSend(aIndex, 2); // audit: dump ManagementProc 14040E830 sends the S22 15-byte FA:90 (int free points at +7), not the 13-byte 9.5 PMSG_ADDSTATS

			gObjCalCharacter.CalcCharacter(lpObj->m_Index);
			return TRUE;
		}
		case 396:
		{
			int Pontos;
			Pontos = GetTokenNumber();
			if (Pontos == NULL)
			{
				GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID, 434), lpObj->m_Index, 1);
				return FALSE;
			}
			if (lpObj->m_PlayerData->LevelUpPoint < Pontos || Pontos < 1)
			{
				GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID, 435), lpObj->m_Index, 1);
				return FALSE;
			}
			if ((Pontos + lpObj->m_PlayerData->Energy) > g_MaxEnergy)
			{
				GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID, 436), lpObj->m_Index, 1);
				return FALSE;
			}

			lpObj->m_PlayerData->Energy += Pontos;
			lpObj->m_PlayerData->LevelUpPoint -= Pontos;
			lpObj->MaxMana += lpObj->EnergyToMana * Pontos;

			GSProtocol.GCLevelUpPointSend(aIndex, 3); // audit: dump ManagementProc 14040EBE3 sends the S22 15-byte FA:90 (int free points at +7), not the 13-byte 9.5 PMSG_ADDSTATS

			gObjCalCharacter.CalcCharacter(lpObj->m_Index);
			return TRUE;
			break;
		}
		case 397:
		{
			if (lpObj->Class != 4)
			{
				GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID, 441), lpObj->m_Index, 1);
				return FALSE;
			}

			int Pontos;
			Pontos = GetTokenNumber();
			if (Pontos == NULL)
			{
				GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID, 434), lpObj->m_Index, 1);
				return FALSE;
			}
			if (lpObj->m_PlayerData->LevelUpPoint < Pontos || Pontos < 1)
			{
				GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID, 435), lpObj->m_Index, 1);
				return FALSE;
			}
			if ((Pontos + lpObj->Leadership) > g_MaxCommand)
			{
				GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID, 436), lpObj->m_Index, 1);
				return FALSE;
			}

			lpObj->Leadership += Pontos;
			lpObj->m_PlayerData->LevelUpPoint -= Pontos;

			GSProtocol.GCLevelUpPointSend(aIndex, 4); // audit: dump ManagementProc 14040EFC1 sends the S22 15-byte FA:90 (int free points at +7), not the 13-byte 9.5 PMSG_ADDSTATS

			gObjCalCharacter.CalcCharacter(aIndex);
			return TRUE;
		}
		case 435:
		{
			int Pontos;
			Pontos = GetTokenNumber();
			if (Pontos == NULL)
			{
				GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID, 434), lpObj->m_Index, 1);
				return FALSE;
			}
			if (lpObj->m_PlayerData->LevelUpPoint < Pontos || Pontos < 1)
			{
				GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID, 435), lpObj->m_Index, 1);
				return FALSE;
			}
			if ((Pontos + lpObj->m_PlayerData->Strength) > g_MaxStrength)
			{
				GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID, 436), lpObj->m_Index, 1);
				return FALSE;
			}
			lpObj->m_PlayerData->LevelUpPoint -= Pontos;
			lpObj->m_PlayerData->Strength += Pontos;
			char Msg[100];
			sprintf(Msg, Lang.GetText(lpObj->m_iLangID, 437), Pontos);
			GSProtocol.GCServerMsgStringSend(Msg, lpObj->m_Index, 1);
			return TRUE;
		}
		break;
		case 436:
		{
			int Pontos = GetTokenNumber();

			if (Pontos == NULL)
			{
				GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID, 434), lpObj->m_Index, 1);
				return FALSE;
			}
			if (lpObj->m_PlayerData->LevelUpPoint < Pontos || Pontos < 1)
			{
				GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID, 435), lpObj->m_Index, 1);
				return FALSE;
			}
			if ((Pontos + lpObj->m_PlayerData->Dexterity) > g_MaxAgility)
			{
				GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID, 436), lpObj->m_Index, 1);
				return FALSE;
			}

			EnterCriticalSection(&lpObj->m_PlayerData->AgiCheckCriti);
			lpObj->m_PlayerData->AgilityCheckDelay = GetTickCount();
			lpObj->m_PlayerData->Dexterity += Pontos;
			lpObj->m_PlayerData->LevelUpPoint -= Pontos;
			LeaveCriticalSection(&lpObj->m_PlayerData->AgiCheckCriti);

			char Msg[100];
			sprintf(Msg, Lang.GetText(lpObj->m_iLangID, 438), Pontos);
			GSProtocol.GCServerMsgStringSend(Msg, lpObj->m_Index, 1);

			return TRUE;
		}
		break;
		case 437:
		{
			int Pontos;
			Pontos = GetTokenNumber();
			if (Pontos == NULL)
			{
				GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID, 434), lpObj->m_Index, 1);
				return FALSE;
			}
			if (lpObj->m_PlayerData->LevelUpPoint < Pontos || Pontos < 1)
			{
				GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID, 435), lpObj->m_Index, 1);
				return FALSE;
			}
			if ((Pontos + lpObj->m_PlayerData->Vitality) > g_MaxVitality)
			{
				GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID, 407), lpObj->m_Index, 1);
				return FALSE;
			}

			lpObj->m_PlayerData->LevelUpPoint -= Pontos;
			lpObj->m_PlayerData->Vitality += Pontos;
			char Msg[100];
			sprintf(Msg, Lang.GetText(lpObj->m_iLangID, 439), Pontos);
			GSProtocol.GCServerMsgStringSend(Msg, lpObj->m_Index, 1);
			gObjCalCharacter.CalcCharacter(lpObj->m_Index);
			return TRUE;
		}
		case 438:
		{
			int Pontos;
			Pontos = GetTokenNumber();
			if (Pontos == NULL)
			{
				GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID, 434), lpObj->m_Index, 1);
				return FALSE;
			}
			if (lpObj->m_PlayerData->LevelUpPoint < Pontos || Pontos < 1)
			{
				GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID, 435), lpObj->m_Index, 1);
				return FALSE;
			}
			if ((Pontos + lpObj->m_PlayerData->Energy) > g_MaxEnergy)
			{
				GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID, 436), lpObj->m_Index, 1);
				return FALSE;
			}

			lpObj->m_PlayerData->Energy += Pontos;
			lpObj->m_PlayerData->LevelUpPoint -= Pontos;
			char Msg[100];
			sprintf(Msg, Lang.GetText(lpObj->m_iLangID, 440), Pontos);
			GSProtocol.GCServerMsgStringSend(Msg, lpObj->m_Index, 1);
			gObjCalCharacter.CalcCharacter(lpObj->m_Index);
			return TRUE;
			break;
		}
		case 439:
		{
			if (lpObj->Class != 4)
			{
				GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID, 441), lpObj->m_Index, 1);
				return FALSE;
			}

			int Pontos;
			Pontos = GetTokenNumber();
			if (Pontos == NULL)
			{
				GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID, 434), lpObj->m_Index, 1);
				return FALSE;
			}
			if (lpObj->m_PlayerData->LevelUpPoint < Pontos || Pontos < 1)
			{
				GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID, 435), lpObj->m_Index, 1);
				return FALSE;
			}
			if ((Pontos + lpObj->Leadership) > g_MaxCommand)
			{
				GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID, 436), lpObj->m_Index, 1);
				return FALSE;
			}

			lpObj->Leadership += Pontos;
			lpObj->m_PlayerData->LevelUpPoint -= Pontos;
			char Msg[100];
			sprintf(Msg, Lang.GetText(lpObj->m_iLangID, 442), Pontos);
			GSProtocol.GCServerMsgStringSend(Msg, lpObj->m_Index, 1);
			return TRUE;
		}

		case 423:
		{
			SYSTEMTIME t;
			GetLocalTime(&t);
			PMSG_NOTICE pNotice;
			TNotice::MakeNoticeMsgEx(&pNotice, 0, Lang.GetText(lpObj->m_iLangID, 443), g_ConfigRead.server.GetServerName(), g_ConfigRead.server.GetGameServerCode(), gObjTotalUser, g_ConfigRead.server.GetObjectMaxUser());
			TNotice::SendNoticeToUser(aIndex, &pNotice);
			TNotice::MakeNoticeMsgEx(&pNotice, 0, Lang.GetText(lpObj->m_iLangID, 444), t.wHour, t.wMinute, t.wSecond, t.wDay, t.wMonth, t.wYear);
			TNotice::SendNoticeToUser(aIndex, &pNotice);
			break;
		}

		case 390:
		{
			if (lpObj->Authority != 0x20)
			{
				MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 417));
				return FALSE;
			}

			if ((lpObj->GameMaster & GM_COMMAND_ITEM_CREATE) != GM_COMMAND_ITEM_CREATE)
			{
				MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID, 418));
				return 0;
			}

			if (gIsDropCmd == 0)
			{
				return 0;
			}

			// S22 IGC.GameServer_R_dump.exe sub_14040A0D0 (14040FF9D..1404110EC): <group> <index> <level> <durability> <skill> <luck>
			// <option> <exc "X;X;.."> <set> <item duration> <socket count (max 5)> <element> <muun evo group> <muun evo index>.
			// The excellent string defaults to nine -1, groups 0..21
			int ItemType = this->GetTokenNumber();
			int ItemIndex = this->GetTokenNumber();
			int ItemLevel = this->GetTokenNumber();
			int ItemDurability = this->GetTokenNumber();
			int ItemSkill = (BYTE)this->GetTokenNumber();
			int ItemLuck = (BYTE)this->GetTokenNumber();
			BYTE ItemOption = this->GetTokenNumber();
			char* szExc = this->GetTokenString();
			std::string strExc = (szExc != NULL) ? szExc : "-1;-1;-1;-1;-1;-1;-1;-1;-1";
			BYTE ItemSetOption = this->GetTokenNumber();
			int ItemExpireTime = this->GetTokenNumber();
			int ItemSocketCount = this->GetTokenNumber();

			if (ItemSocketCount > 5)
			{
				ItemSocketCount = 5;
			}

			BYTE ItemMainAttribute = this->GetTokenNumber();
			int MuunEvoItemType = this->GetTokenNumber();
			int MuunEvoItemIndex = this->GetTokenNumber();

			if (ItemType < 0 || ItemType > 21)
			{
				break;
			}

			int iItemCode = ItemGetNumberMake(ItemType, ItemIndex);

			if (iItemCode == -1)
			{
				g_Log.AddC(TColor::Red, "[Game Master][Create Item][%s][%s][%s] - Wrong ItemType (%d)", lpObj->AccountID, lpObj->Name, lpObj->m_PlayerData->Ip_addr, iItemCode);
				return 0;
			}

			// the item is built in a CItem (sockets / option slots of its constructor, 0xFF)
			CItem Item;
			Item.m_Type = iItemCode;

			// dump 140410235: up to nine ';' tokens of the excellent string, each kept as a byte (-1 = none)
			int iExc[9];
			int iExcCount = 0;
			char szExcBuf[256];
			char* lpContext = NULL;

			for (int i = 0; i < 9; i++)
			{
				iExc[i] = -1;
			}

			strncpy(szExcBuf, strExc.c_str(), sizeof(szExcBuf) - 1);
			szExcBuf[sizeof(szExcBuf) - 1] = 0;

			for (char* szTok = strtok_s(szExcBuf, ";", &lpContext); szTok != NULL && iExcCount < 9; szTok = strtok_s(NULL, ";", &lpContext))
			{
				iExc[iExcCount++] = (char)strtol(szTok, NULL, 10);
			}

			// dump 1404103C8: earrings (1403D4770), 4th wings (ItemKindB 76, 1404BD740), guardians (1404E29D0), artifacts (1402A29B0,
			// the element token is its bonus byte), legendary weapons (1400B37E0), else the excellent options (1404E1890)
			BYTE btNewOption = 0;

			if (g_EarringAttribute.IsEarring(iItemCode) == true || GetItemKindB(iItemCode) == WING_GRADED_KINDB_4TH ||
				g_ItemOptionTypeMng.GetGuardianNumber(iItemCode) > 0)
			{
				g_ItemDropControl.MakeBagSpecialOption(iExc, 9, iItemCode, Item.m_SocketOption, Item.m_ExtOption, NULL);
			}
			else if (g_ArtifactSystem.IsArtifactItem(iItemCode) == true)
			{
				g_ArtifactSystem.MakeScriptOption(iItemCode, iExc, 9, Item.m_SocketOption, ItemMainAttribute);
			}
			else if (g_LegendaryItem.IsLegendaryWeapon(iItemCode) == true)
			{
				g_ItemDropControl.MakeBagSpecialOption(iExc, 9, iItemCode, Item.m_SocketOption, Item.m_ExtOption, NULL);
			}
			else
			{
				btNewOption = g_ItemDropControl.MakeBagExcOption(iExc, 9, iItemCode, ItemSkill, ItemLuck, Item.m_SocketOption);
			}

			// dump 1404105A7: sockets, pentagram slots, errtels, mithril, muun evolution stones, 4th wings, ability cards, 5th wings and wing cores
			if (g_SocketOptionSystem.IsEnableSocketItem(iItemCode) == true) // 1404E49D0: 0 = the slot count of the item (1404E65C0)
			{
				if (ItemSocketCount == 0)
				{
					ItemSocketCount = g_SocketOptionSystem.GetMakeSocketSlotCount(iItemCode);
				}

				g_SocketOptionSystem.MakeSocketSlot(&Item, ItemSocketCount); // 1404E65B0
				ItemMainAttribute = 0xFF;
			}
			else if (g_PentagramSystem.IsKindPentagram(iItemCode) == true) // 1405BC520
			{
				if (ItemSocketCount == 0)
				{
					// dump 14041065D: the raw 1 (open) / 0 (closed) flags of 1405BE340 go into the item sockets, without the
					// 0xFE / 0xFF conversion, and nothing on the way converts them: GDReqItemCreate 1403B7980 (destination 227),
					// the DataServer echo and ItemSerialCreateRecv 1403B80F0 case 227 (CItem::Convert 1406B3270, the map drop
					// 1405091A0) copy them, so the dropped pentagram comes with all 5 slots taken by errtels #1 / #0.
					// Port deviation: the flags are converted to 0xFE (open) / 0xFF (closed) as LuaCreateItemBagItem 1400C39A0 does
					g_PentagramSystem.GetMakePentagramSlotCountNKind(Item.m_SocketOption, iItemCode); // 1405BE340

					for (int i = 0; i < 5; i++)
					{
						Item.m_SocketOption[i] = (Item.m_SocketOption[i] == 1) ? 0xFE : 0xFF;
					}
				}
				else
				{
					BYTE btSlot[5] = {0, 0, 0, 0, 0};

					for (int i = 0; i < ItemSocketCount; i++)
					{
						btSlot[i] = 1;
					}

					g_PentagramSystem.MakePentagramSocketSlot(&Item, btSlot[0], btSlot[1], btSlot[2], btSlot[3], btSlot[4]); // 1405BE930
				}

				// dump 140410748: a mastery pentagram without set option gets 0xFF
				if (g_PentagramSystem.IsMasteryPentagram(iItemCode) == true && ItemSetOption == 0)
				{
					ItemSetOption = 0xFF;
				}
			}
			else if (g_PentagramSystem.IsErrtel(iItemCode) == true) // 1405BC610: rank 1 option at the item level
			{
				if (g_PentagramMixSystem.MakeJewelOption(iItemCode, ItemMainAttribute, ItemLevel, Item.m_SocketOption, ItemMainAttribute, 1) == false) // 1405C30B0
				{
					ItemMainAttribute |= 0x10;

					for (int i = 0; i < 5; i++)
					{
						Item.m_SocketOption[i] = 0xFF;
					}
				}
			}
			else if (g_PentagramSystem.IsMithril(iItemCode) == true) // 1405BC740
			{
				ItemMainAttribute |= 0x10;
			}
			else if (g_CMuunSystem.IsStoneofEvolution(iItemCode) == TRUE) // 140552AF0: the muun the stone evolves
			{
				int iMuunEvolutionItemID = MuunEvoItemIndex + (MuunEvoItemType << 9);

				Item.m_SocketOption[0] = (WORD)iMuunEvolutionItemID >> 8;
				Item.m_SocketOption[1] = iMuunEvolutionItemID % 512;
			}
			else if (GetItemKindB(iItemCode) == WING_GRADED_KINDB_4TH) // 1404108F4
			{
				ItemMainAttribute = 0xFF;
			}
			else if (g_AbilityCard.IsCardItem(iItemCode) == true) // 140289730: the first two excellent tokens are the card options
			{
				Item.m_SocketOption[0] = iExc[0];
				Item.m_SocketOption[1] = iExc[1];

				// dump 1404109B1: options that are not in AbilityCardBook.xml are rolled for the class of the GM (140288EF0)
				if (g_AbilityCard.IsBookCard(Item.m_SocketOption, GetItemKindB(iItemCode), iItemCode) == false) // 140289120
				{
					g_AbilityCard.RollCardOption(iItemCode, lpObj->Class, Item.m_SocketOption);
				}

				// dump 140410A28: a skill card always has the skill
				if (g_AbilityCard.GetCardType(iItemCode) == ABILITY_CARD_SKILL)
				{
					ItemSkill = 1;
				}
			}
			else if (g_WingCoreSystem.IsCoreWing(iItemCode) == true) // 1404B7D20: the wing options again, then the core slot
			{
				BYTE btSpec[9];

				for (int i = 0; i < 9; i++)
				{
					btSpec[i] = iExc[i];
				}

				g_WingGradedOption.ApplyScriptOptions(iItemCode, btSpec, Item.m_SocketOption, Item.m_ExtOption); // 1404BD740
				// dump 140410A92: socket count 0 -> 1404B7FA0 flag 1, else a slot table with count entries set to 1 -> 1404B7FB0
				// (slot 0 flag 1 -> 0xFE open core slot, 0 -> 0xFF closed): a negative count leaves the core slot closed.
				// Original defect not reproduced: the dump writes count entries into a one byte table (rsp+0xF6), up to 4 bytes
				// past it on the stack; only the first entry is used
				Item.m_SocketOption[0] = (ItemSocketCount < 0) ? 0xFF : 0xFE;
				ItemMainAttribute = 0xFF;
			}
			else if (g_WingCoreSystem.IsWingCoreItem(iItemCode) == true) // 1404B7CC0: socket count -1 rolls the core options
			{
				if (ItemSocketCount == -1)
				{
					g_WingCoreSystem.RollCoreOptions(Item.m_ExtOption); // 1404BBA60
				}
				else
				{
					for (int i = 0; i < 3; i++)
					{
						Item.m_ExtOption[i] = 0xFF;
					}
				}

				ItemMainAttribute = 0xFF;
			}

			// dump 140410C31: no durability is the one of the item
			if (ItemDurability == 0)
			{
				ItemDurability = ItemGetDurability(iItemCode, ItemLevel, btNewOption, ItemSetOption);
			}

			// dump 140410C7C: destination 227 at the GM position. Dark Horse / Dark Raven (13,4 / 13,5) go as pet items (+0x34).
			// Original defect not reproduced: for ItemKindB 56 and (14,290) the dump raises a negative level to 1 after the level
			// was copied into the request, so it has no effect
			// S22 custom: into the inventory when the item fits (ITEMCREATE_INVENTORY_INSERT), else dropped at the GM position as before
			int iItemWidth = 0;
			int iItemHeight = 0;
			ItemGetSize(iItemCode, iItemWidth, iItemHeight);
			bool bToInventory = !(ItemType == 13 && (ItemIndex == 4 || ItemIndex == 5)) && CheckInventoryEmptySpace(lpObj, iItemHeight, iItemWidth) != FALSE;

			if (bToInventory == false && !(ItemType == 13 && (ItemIndex == 4 || ItemIndex == 5)))
			{
				MsgOutput(aIndex, "Inventory full: the item was dropped at your feet");
			}

			if (ItemType == 13 && (ItemIndex == 4 || ItemIndex == 5))
			{
				PetItemSerialCreateSend(aIndex, 227, lpObj->X, lpObj->Y, iItemCode, ItemLevel, ItemDurability, ItemSkill, ItemLuck, ItemOption, -1, btNewOption, ItemSetOption);
			}
			else
			{
				ItemCreateEx(aIndex, bToInventory ? ITEMCREATE_INVENTORY_INSERT : 227, lpObj->X, lpObj->Y, iItemCode, ItemLevel, ItemDurability, ItemSkill, ItemLuck, ItemOption, -1, btNewOption, ItemSetOption, ItemExpireTime,
							 Item.m_SocketOption, ItemMainAttribute, Item.m_ExtOption); // 1403B7980
			}

			g_Log.Add("[%s][%s][%s] Created Item using Admin Command (%s/%d/%d) Auth: %d", lpObj->AccountID, lpObj->Name, lpObj->m_PlayerData->Ip_addr, Lang.GetMap(0, lpObj->MapNumber), lpObj->X, lpObj->Y, lpObj->Authority);
			GMLog->Output("[%s][%s][%s] Created Item using Admin Command (%s/%d/%d) Auth: %d", lpObj->AccountID, lpObj->Name, lpObj->m_PlayerData->Ip_addr, Lang.GetMap(0, lpObj->MapNumber), lpObj->X, lpObj->Y, lpObj->Authority);
			break;
		}

		case 399:
		{
			MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 445));
			MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 446), lpObj->AccountID, lpObj->Name, lpObj->Level, lpObj->m_PlayerData->MasterLevel, lpObj->Class);
			MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 447), lpObj->m_PlayerData->SwearWarning, Lang.GetMap(0, lpObj->MapNumber), lpObj->X, lpObj->Y);
			MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 448), gObjIsConnectedGP(gObjGetIndex(lpObj->MarryName)));
			break;
		}

		case 404:
		{
			pId = this->GetTokenString();

			if (pId == 0)
			{
				return 0;
			}

			Marry.Propose(aIndex, gObjGetIndex(pId));
			break;
		}
		case 405:
		{
			Marry.Accept(aIndex);
			break;
		}

		case 421:
		{
			pId = this->GetTokenString();
			int pklevel = this->GetTokenNumber();
			int pkcount = this->GetTokenNumber();

			if (pId == 0)
			{
				return 0;
			}

			if ((lpObj->GameMaster & GM_COMMAND_PK_MODIFY) != GM_COMMAND_PK_MODIFY)
			{
				MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID, 449));
				return 0;
			}

			short index = gObjGetIndex(pId);

			if (ObjectMaxRange(index) == FALSE)
			{
				break;
			}

			LPOBJ lpTarget = &gObj[index];

			lpTarget->m_PK_Level = pklevel;
			lpTarget->m_PK_Count = pkcount;
			GSProtocol.GCPkLevelSend(index, lpTarget->m_PK_Level);
			break;
		}

		case 422:
		{
			Marry.Divorce(aIndex);
			break;
		}

		case 406:
		{
			if (lpObj->Married == 0)
			{
				return 0;
			}

			if (strlen(lpObj->MarryName) <= 0)
			{
				return 0;
			}

			int uindex = gObjGetIndex(lpObj->MarryName);

			if (ObjectMaxRange(uindex) == FALSE)
			{
				return 0;
			}

			LPOBJ lpTarget = &gObj[uindex];

			if (this->CheckTraceMarryCondition(lpObj, lpTarget) == FALSE)
			{
				return 0;
			}

			if (lpTarget->Live == 0) // dump 1404117DB
			{
				return 0;
			}

			int nSrcMapNumber = lpObj->MapNumber;
			int nTarMapNumber = lpTarget->MapNumber;

			gObjTeleport(aIndex, lpTarget->MapNumber, lpTarget->X, lpTarget->Y);
			if (nSrcMapNumber != nTarMapNumber)
			{
				g_SendNPCInfo.SendNpcCoordinate(aIndex, nTarMapNumber, 0);
				g_SendNPCInfo.SendPortalCoordinate(aIndex, nTarMapNumber);
				GCSendExpBonusInfo(aIndex); // dump 14040B9F0 / 1404118FB / 140415C3C: C2 FA:1A exp breakdown
			}
			break;
		}

		case 392:
		{
			if (!g_ConfigRead.pk.bPkClearEnable)
			{
				break;
			}

			if (lpObj->m_PK_Level <= 3)
			{
				MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 501));
				return 0;
			}

			// dump ManagementProc 14041197E..140411B5C: not in combat, not in a Last Man Standing battle, and the delay of
			// PKDelayPKClearAfterPKSec / PKClearCoolDownSec (time kept by the DataServer, C3:30)
			if (GetTickCount64() - lpObj->MySelfDefenseTime < 60000)
			{
				GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID, 42), aIndex, 1);
				return 0;
			}

			if (g_LastManStanding.IsInRoomArea(aIndex) == true && g_LastManStanding.GetUserState(aIndex) >= LMS_STATE_START_NOTICE)
			{
				GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID, 402), aIndex, 1);
				return 0;
			}

			__int64 i64Now = time(NULL);

			if (g_ConfigRead.data.cmd.iPKDelayPKClearAfterPKSec > 0)
			{
				int iRemain = (int)(lpObj->m_PlayerData->m_i64PkClearEpoch - i64Now);

				if (iRemain > 0)
				{
					MsgOutput(aIndex, "You need to wait %d seconds untill you can do PK Clear again", iRemain);
					return 0;
				}
			}

			UINT64 Price;

			if (g_ConfigRead.pk.bIsCostMultiplyByKillCount)
			{
				Price = g_ConfigRead.pk.iPkClearCost * lpObj->m_PK_Count;
			}
			else
			{
				Price = g_ConfigRead.pk.iPkClearCost;
			}
			if (Price > MAX_ZEN)
			{
				Price = MAX_ZEN;
			}

			if (lpObj->m_PlayerData->Money < Price)
			{
				MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 450), Price);
			}
			else
			{
				lpObj->m_PlayerData->Money -= Price;
				GSProtocol.GCMoneySend(aIndex, lpObj->m_PlayerData->Money);
				lpObj->m_PK_Level = 3;
				lpObj->m_PK_Count = 0;
				GSProtocol.GCPkLevelSend(aIndex, lpObj->m_PK_Level);

				if (g_ConfigRead.data.cmd.iPKDelayPKClearAfterPKSec > 0) // dump 140411D2C: the cool down only with the PK delay
				{
					lpObj->m_PlayerData->m_i64PkClearEpoch = i64Now + g_ConfigRead.data.cmd.iPKClearCoolDownSec;
				}

				if (lpObj->PartyNumber >= 0) // dump 140411D85
				{
					gParty.UpdatePKUserInfo(lpObj->PartyNumber, aIndex, lpObj->DBNumber, lpObj->m_PK_Level);
					gParty.UpdatePKPartyPanalty(lpObj->PartyNumber);
				}
			}
			break;
		}
		case 403: // multi warehouse by drakelv
		{
			if (!IsMultiWareHouse)
			{
				return 0;
			}

			if (IsSwitchWareBlockedMap(lpObj->MapNumber) == true)
			{
				return 0;
			}

			int WareID = this->GetTokenNumber();

			if (lpObj->m_IfState.use == 1 && lpObj->m_IfState.type == 6)
			{
				MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 111));
				return 0;
			}

			if (lpObj->m_btOpenWarehouse == TRUE)
			{
				MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 111));
				return 0;
			}

			if (WareID < 0 || WareID > g_WareHouseCount)
			{
				MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 110));
				return 0;
			}

			int Time = (GetTickCount() - lpObj->WarehouseTick) / 1000;

			if (Time < g_ConfigRead.data.common.MultiWarehouseSwitchDelay) // Common.ini MultiWarehouseSwitchDelay (dump 140412341)
			{
				MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 451), g_ConfigRead.data.common.MultiWarehouseSwitchDelay - Time);
				return 0;
			}

			if (lpObj->WarehouseSaveLock == TRUE)
			{
				MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 598));
				return 0;
			}

			GDReqSwitchWare(aIndex, WareID);
		}
		break;

		case 203: // 112:
		{
			pId = this->GetTokenString();

			if (pId != NULL)
			{
				BOOL bState;

				if (strcmp(pId, "on") == 0)
				{
					bState = TRUE;
				}
				else if (strcmp(pId, "off") == 0)
				{
					bState = FALSE;
				}

				if (bState >= FALSE && bState <= TRUE)
				{
					gObjSetTradeOption(aIndex, bState);
					gObjSetDuelOption(aIndex, bState);
				}
			}
		}
		break;

		case 320: // 117:
		{
			if ((lpObj->Authority & 2) != 2 && (lpObj->Authority & 0x20) != 0x20)
			{
				return FALSE;
			}

			if ((lpObj->GameMaster & GM_EVENT_MODIFY) != GM_EVENT_MODIFY)
			{
				MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID, 453));
				return 0;
			}

			g_Log.Add("[KUNDUN] Use GM Command -> [ %s ]\t[ %s ]\t[ %s ] : %s", lpObj->m_PlayerData->Ip_addr, lpObj->AccountID,
					  lpObj->Name, "Kundun Event Start");

			for (int n = 0; n < MAX_VIEWPORT; n++)
			{
				if (lpObj->VpPlayer[n].state != 0)
				{
					if (lpObj->VpPlayer[n].type == OBJ_MONSTER)
					{
						if (ObjectMaxRange(lpObj->VpPlayer[n].number) == TRUE)
						{
							LPOBJ lpTarget = &gObj[lpObj->VpPlayer[n].number];

							if (lpTarget->Class == 275)
							{
								TNotice pNotice(1);

								pNotice.SendToUser(lpObj->m_Index, "KUNDUN HP = %7.0f / %7.0f", lpTarget->Life, lpTarget->MaxLife);
								pNotice.SendToUser(lpObj->m_Index, "HP Refill Sec = %d HP Refill Value = %d HP Refill Time = %d", giKundunRefillHPSec, giKundunRefillHP, giKundunRefillHPTime);
							}
						}
					}
				}
			}
		}
		break;

		case 321: // 118:
		{
			if ((lpObj->Authority & 2) != 2 && (lpObj->Authority & 0x20) != 0x20)
			{
				return FALSE;
			}

			if ((lpObj->GameMaster & GM_EVENT_MODIFY) != GM_EVENT_MODIFY)
			{
				MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID, 453));
				return 0;
			}

			g_Log.Add("[KUNDUN] Use GM Command -> [ %s ]\t[ %s ]\t[ %s ] : %s", lpObj->m_PlayerData->Ip_addr, lpObj->AccountID,
					  lpObj->Name, "Kundun SetHP");

			int iLife = this->GetTokenNumber();

			for (int n = 0; n < MAX_VIEWPORT; n++)
			{
				if (lpObj->VpPlayer[n].state != FALSE)
				{
					if (lpObj->VpPlayer[n].type == OBJ_MONSTER)
					{
						if (ObjectMaxRange(lpObj->VpPlayer[n].number) == TRUE)
						{
							LPOBJ lpTarget = &gObj[lpObj->VpPlayer[n].number];

							if (lpTarget->Class == 275)
							{
								if (iLife <= 5000)
								{
									iLife = 5000;
								}

								if (iLife > lpTarget->MaxLife)
								{
									iLife = lpTarget->MaxLife;
								}

								lpTarget->Life = iLife;

								TNotice pNotice(1);

								pNotice.SendToUser(lpObj->m_Index, "Kundun HP = %7.0f / %7.0f", lpTarget->Life, lpTarget->MaxLife);
							}
						}
					}
				}
			}
		}
		break;

		case 322: // 119:
		{
			if ((lpObj->Authority & 2) != 2 && (lpObj->Authority & 0x20) != 0x20)
			{
				return FALSE;
			}

			if ((lpObj->GameMaster & GM_EVENT_MODIFY) != GM_EVENT_MODIFY)
			{
				MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID, 453));
				return 0;
			}

			g_Log.Add("[KUNDUN] Use GM Command -> [ %s ]\t[ %s ]\t[ %s ] : %s", lpObj->m_PlayerData->Ip_addr, lpObj->AccountID,
					  lpObj->Name, "Kundun SetHPRefill");

			int RefillHP = this->GetTokenNumber();

			if (RefillHP <= 0 || RefillHP > 5000000)
			{
				return 0;
			}

			giKundunRefillHP = RefillHP;

			TNotice pNotice(0);

			pNotice.SendToUser(lpObj->m_Index, "Kundun HP Refill Sec = %d Refill HP = %d Refill HP Time = %d", giKundunRefillHPSec, giKundunRefillHP, giKundunRefillHPTime);
		}

		break;

		case 323: // 120:
		{
			if ((lpObj->Authority & 2) != 2 && (lpObj->Authority & 0x20) != 0x20)
			{
				return FALSE;
			}

			if ((lpObj->GameMaster & GM_EVENT_MODIFY) != GM_EVENT_MODIFY)
			{
				MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID, 453));
				return 0;
			}

			g_Log.Add("[KUNDUN] Use GM Command -> [ %s ]\t[ %s ]\t[ %s ] : %s", lpObj->m_PlayerData->Ip_addr, lpObj->AccountID,
					  lpObj->Name, "Kundun SetHPRefillSec");

			int RefillHPSec = this->GetTokenNumber();

			if (RefillHPSec <= 0 || RefillHPSec > 10000)
			{
				return 0;
			}

			giKundunRefillHPSec = RefillHPSec;

			TNotice pNotice(0);

			pNotice.SendToUser(lpObj->m_Index, "Kundun HP Refill Sec = %d Refill HP = %d Refill HP Time = %d", giKundunRefillHPSec, giKundunRefillHP, giKundunRefillHPTime);
		}

		break;

		case 324: // 121:
		{
			if ((lpObj->Authority & 2) != 2 && (lpObj->Authority & 0x20) != 0x20)
			{
				return FALSE;
			}

			if ((lpObj->GameMaster & GM_EVENT_MODIFY) != GM_EVENT_MODIFY)
			{
				MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID, 453));
				return 0;
			}

			g_Log.Add("[KUNDUN] Use GM Command -> [ %s ]\t[ %s ]\t[ %s ] : %s", lpObj->m_PlayerData->Ip_addr, lpObj->AccountID,
					  lpObj->Name, "Kundun SetHPRefillTime");

			int RefillHPTime = this->GetTokenNumber();

			if (RefillHPTime < 0 || RefillHPTime > 60000)
			{
				return 0;
			}

			giKundunRefillHPTime = RefillHPTime;

			TNotice pNotice(0);

			pNotice.SendToUser(lpObj->m_Index, "Kundun HP Refill Sec = %d Refill HP = %d Refill HP Time = %d", giKundunRefillHPSec, giKundunRefillHP, giKundunRefillHPTime);
		}
		break;
		case 400:
		{
			int oncount = 0;
			int gmoncount = 0;
			for (int g = g_ConfigRead.server.GetObjectStartUserIndex(); g < g_ConfigRead.server.GetObjectMax(); g++)
			{
				LPOBJ lpUser = &gObj[g];

				if (lpUser->Connected == 3)
				{
					oncount++;
				}
				if (lpUser->Connected == 3 && lpUser->Authority == 32)
				{
					gmoncount++;
				}
			}
			MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID, 454), oncount, gmoncount);
			return TRUE;
		}
		break;
		case 401:
		{
			if ((lpObj->Authority & 2) != 2 && (lpObj->Authority & 0x20) != 0x20)
			{
				return FALSE;
			}

			pId = this->GetTokenString();

			if (pId == NULL)
			{
				return 0;
			}

			int iTargetIndex = gObjGetIndex(pId);

			if (!ObjectMaxRange(iTargetIndex))
			{
				return 0;
			}

			LPOBJ lpTarget = &gObj[iTargetIndex];

			if (lpTarget->Type != OBJ_USER)
			{
				return 0;
			}

			MsgOutput(lpObj->m_Index, "Character: %s", lpTarget->Name);
			MsgOutput(lpObj->m_Index, "AccountID: %s, Level:%d MasterLevel:%d", lpTarget->AccountID, lpTarget->Level, lpTarget->m_PlayerData->MasterLevel);
			MsgOutput(lpObj->m_Index, "Map: %s, X:%d Y:%d", Lang.GetMap(0, lpTarget->MapNumber), lpTarget->X, lpTarget->Y);
		}
		break;
		case 398:
		{
			int value;
			value = GetTokenNumber();

			g_Crywolf.OperateGmCommand(lpObj->m_Index, value);
		}
		break;
		case 408:
		{
			if ((lpObj->Authority & 2) != 2 && (lpObj->Authority & 0x20) != 0x20) /*Check if user is GM*/
			{
				return 0;
			}

			if ((lpObj->GameMaster & GM_EVENT_MODIFY) != GM_EVENT_MODIFY)
			{
				MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 453));
				return 0;
			}

			g_BloodCastle.SetCheatEventOpen(350000);
			MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 455));
		}
		break;
		case 409:
		{
			if ((lpObj->Authority & 2) != 2 && (lpObj->Authority & 0x20) != 0x20) /*Check if user is GM*/
			{
				return 0;
			}

			if ((lpObj->GameMaster & GM_EVENT_MODIFY) != GM_EVENT_MODIFY)
			{
				MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 453));
				return 0;
			}

			// S22 IGC.GameServer_R_dump.exe 1404134B1: Devil Square only runs on the market server, any other server answers Lang 654
			if (g_ConfigRead.server.GetServerType() != SERVER_MARKET)
			{
				MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 654));
				return 0;
			}

			g_DevilSquare.SetCheatOpenTime(1); // dump sub_1404053F0: remain 1 min / 60 s
			MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 456));
		}
		break;
		case 410:
		{
			if ((lpObj->Authority & 2) != 2 && (lpObj->Authority & 0x20) != 0x20) /*Check if user is GM*/
			{
				return 0;
			}

			if ((lpObj->GameMaster & GM_EVENT_MODIFY) != GM_EVENT_MODIFY)
			{
				MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 453));
				return 0;
			}

			for (int i = 0; i < MAX_CHAOSCASTLE_LEVEL; i++)
			{
				g_ChaosCastle.m_stChaosCastleData[i].m_iCC_REMAIN_MSEC = 350000;
			}
			MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 457));
		}
		break;
		case 460: // ARCACMD /arcastart: Arca War -> master registration now; GM with event modify only
		case 461: // ARCACMD /arcastate <n>: Arca War -> state n (1..10)
		{
			if ((lpObj->Authority & 2) != 2 && (lpObj->Authority & 0x20) != 0x20) /*Check if user is GM*/
			{
				return 0;
			}

			if ((lpObj->GameMaster & GM_EVENT_MODIFY) != GM_EVENT_MODIFY)
			{
				MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 453));
				return 0;
			}

			if (command_number == 460)
			{
				g_ArcaBattle.GmCommandRequest(0, 0, aIndex);
			}
			else
			{
				char * szArcaState = GetTokenString();

				if (szArcaState == NULL)
				{
					MsgOutput(aIndex, "[ArcaWar] Usage: /arcastate <1..10> (1 sync, 2 closed, 3 master reg, 4 member reg, 5 ready, 6 party, 7 playing, 8 result, 9 channel close, 10 end)");
					return 0;
				}

				g_ArcaBattle.GmCommandRequest(1, (BYTE)atoi(szArcaState), aIndex);
			}
		}
		break;
		case 419: // /bbtstart: opens the Boss Battle Together entry now (CBossBattleEvent::ForceOpenEntry); GM with event modify only
		{
			if ((lpObj->Authority & 2) != 2 && (lpObj->Authority & 0x20) != 0x20) /*Check if user is GM*/
			{
				return 0;
			}

			if ((lpObj->GameMaster & GM_EVENT_MODIFY) != GM_EVENT_MODIFY)
			{
				MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 453));
				return 0;
			}

			if (g_BossBattleEvent.ForceOpenEntry() == false)
			{
				MsgOutput(aIndex, "Boss Battle Together is not closed, or it is disabled in BossBattleTogether.xml");
				return 0;
			}

			MsgOutput(aIndex, "Boss Battle Together entry is open: the event starts after its ToOpen time");
		}
		break;
		case 412: // ResetSystem.xml (dump CResetManager::ProcessReset); "/reset auto" and "/reset off" with AutoReset. Without
				  // ResetSystem the dump runs the legacy [ResetCMD] resets (ResetCommand.h, DoResetCustom / 140421990)
			if (g_ResetSystem.IsEnable() == true)
			{
				char* szArg = this->GetTokenString();

				if (szArg != NULL)
				{
					if (g_ResetSystem.IsAutoResetEnable() == false)
					{
						MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 857));
						return 0;
					}

					if (_stricmp(szArg, "auto") == 0)
					{
						if (lpObj->m_PlayerData->m_bAutoReset == true)
						{
							char szTime[64] = {0};
							tm* lpTime = localtime(&lpObj->m_PlayerData->m_tAutoResetStart);

							if (lpTime != NULL)
							{
								strftime(szTime, sizeof(szTime), Lang.GetText(lpObj->m_iLangID, 852), lpTime);
							}

							MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 853), szTime);
							return 0;
						}

						if (g_VipSystem.GetVipLevel(lpObj->m_PlayerData->VipType) < g_ResetSystem.GetAutoResetMinVipType()) // dump 140413867 (1404B65F0)
						{
							lpObj->m_PlayerData->m_bAutoReset = false;
							MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 855));
							return 0;
						}

						lpObj->m_PlayerData->m_tAutoResetStart = time(NULL);
						lpObj->m_PlayerData->m_bAutoReset = true;
						MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 854));
						return 1;
					}

					if (_stricmp(szArg, "off") == 0)
					{
						if (lpObj->m_PlayerData->m_bAutoReset == true)
						{
							lpObj->m_PlayerData->m_bAutoReset = false;
							lpObj->m_PlayerData->m_tAutoResetStart = 0;
							MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 856));
							return 1;
						}

						MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 857));
						return 0;
					}
				}

				if (lpObj->m_PlayerData->m_bAutoReset == true && g_ResetSystem.IsBlockManualReset() == true)
				{
					MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 858));
					return 0;
				}

				g_ResetSystem.Reset(aIndex);
			}

			else
			{
				g_ResetCommand.ResetCommand(aIndex);
			}
			break;
		case 413:
			g_Kanturu.OperateGmCommand(lpObj->m_Index, 0);
			break;
		case 414:
			g_Kanturu.OperateGmCommand(lpObj->m_Index, 1);
			break;
		case 415:
			g_Kanturu.OperateGmCommand(lpObj->m_Index, 2);
			break;
		case 416:
			if ((lpObj->Authority & 2) == 2 || (lpObj->Authority & 0x20) == 0x20)
			{
				if ((lpObj->GameMaster & GM_COMMAND_INVISIBLE) != GM_COMMAND_INVISIBLE)
				{
					MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID, 464));
					return 0;
				}

				gObjAddBuffEffect(lpObj, BUFFTYPE_INVISABLE, 0, 0, 0, 0, -10);
				gObjViewportListProtocolDestroy(lpObj);
			}
			break;
		case 417:
			if ((lpObj->Authority & 2) == 2 || (lpObj->Authority & 0x20) == 0x20)
			{
				if ((lpObj->GameMaster & GM_COMMAND_INVISIBLE) != GM_COMMAND_INVISIBLE)
				{
					MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID, 464));
					return 0;
				}

				gObjRemoveBuffEffect(lpObj, BUFFTYPE_INVISABLE);
				gObjViewportListProtocolCreate(lpObj);
			}
			break;
		case 418: // ClearInvCMD /clearinv: equipment and bags (ClearInventory keeps the active items), zen and ruud
			if (lpObj->m_IfState.use != 0)
			{
				return 0;
			}

			if (lpObj->m_PlayerData->m_bItemLockCheck == false)
			{
				MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 521));
				return 0;
			}

			this->ClearInventory(lpObj, 0, INVENTORY_SIZE);
			lpObj->m_PlayerData->Money = 0;
			GSProtocol.GCMoneySend(lpObj->m_Index, lpObj->m_PlayerData->Money);
			lpObj->m_PlayerData->Ruud = 0;
			GSProtocol.GCSendRuud(aIndex, lpObj->m_PlayerData->Ruud, 0, false);
			GSProtocol.GCEquipmentSend(aIndex);
			g_Log.AddC(TColor::Orange, "[%s][%s] Clrared inventory using /invclear command", lpObj->AccountID, lpObj->Name);
			MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID, 465));
			break;
		case 420:
		{
			if ((lpObj->Authority & 2) != 2 && (lpObj->Authority & 0x20) != 0x20)
			{
				break;
			}

			if ((lpObj->GameMaster & GM_COMMAND_SKIN) != GM_COMMAND_SKIN)
			{
				MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID, 466));
				return 0;
			}

			int skin = GetTokenNumber();
			if (skin <= 0 && skin > 1024)
			{
				lpObj->m_Change = -1;
				gObjViewportListProtocolCreate(lpObj);
				break;
			}

			lpObj->m_Change = skin;
			gObjViewportListProtocolCreate(lpObj);
		}
		break;
		case 424:
		{
			if ((lpObj->Authority & 2) != 2 && (lpObj->Authority & 0x20) != 0x20)
			{
				break;
			}

			if ((lpObj->GameMaster & GM_COMMAND_BAN) != GM_COMMAND_BAN)
			{
				MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID, 467));
				return 0;
			}

			pId = this->GetTokenString();

			if (pId == NULL)
			{
				return 0;
			}

			for (int i = g_ConfigRead.server.GetObjectStartUserIndex(); i < g_ConfigRead.server.GetObjectMax(); i++)
			{
				LPOBJ lpUser = &gObj[i];

				if (lpUser->Connected >= PLAYER_LOGGED)
				{
					if (lpUser->AccountID[0] == pId[0])
					{
						if (lpUser->AccountID[1] == pId[1])
						{
							if (!strcmp(lpUser->AccountID, pId))
							{
								GDReqBanUser(i, 1, 1);
								MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 468), pId);
								return 1;
							}
						}
					}
				}
			}
			if (g_ConfigRead.data.common.IsJoinMu)
			{
				GJReqAccountBanUpdate(pId, 1, 1, 0); // dump 140414751
			}
			else
			{
				MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 469), pId);
			}
		}
		break;
		case 425:
		{
			if ((lpObj->Authority & 2) != 2 && (lpObj->Authority & 0x20) != 0x20)
			{
				break;
			}

			if ((lpObj->GameMaster & GM_COMMAND_BAN) != GM_COMMAND_BAN)
			{
				MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID, 467));
				return 0;
			}

			pId = this->GetTokenString();

			if (pId == NULL)
			{
				return 0;
			}

			GJReqAccountBanUpdate(pId, 0, 1, 0); // dump 140414878

			MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 470), pId);
		}
		break;
		case 426:
		{
			if ((lpObj->Authority & 2) != 2 && (lpObj->Authority & 0x20) != 0x20)
			{
				break;
			}

			if ((lpObj->GameMaster & GM_COMMAND_BAN) != GM_COMMAND_BAN)
			{
				MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID, 467));
				return 0;
			}

			pId = this->GetTokenString();

			if (pId == NULL)
			{
				return 0;
			}

			LPOBJ lpBan = gObjFind(pId);

			if (lpBan == NULL && !g_ConfigRead.data.common.IsJoinMu)
			{
				MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 471), pId);
				return 0;
			}
			else if (g_ConfigRead.data.common.IsJoinMu && lpBan == NULL)
			{
				GDReqSetCharacterCtlCode(pId, 1); // dump 1404149A8
				return 1;
			}

			GDReqBanUser(lpBan->m_Index, 0, 1);
			MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 472), pId);
		}
		break;
		case 427:
		{
			if ((lpObj->Authority & 2) != 2 && (lpObj->Authority & 0x20) != 0x20)
			{
				break;
			}

			if ((lpObj->GameMaster & GM_COMMAND_BAN) != GM_COMMAND_BAN)
			{
				MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID, 467));
				return 0;
			}

			pId = this->GetTokenString();

			if (pId == NULL)
			{
				return 0;
			}

			GDReqSetCharacterCtlCode(pId, 0); // dump 140414AD8

			MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 473), pId);
		}
		break;
		case 428:

			MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 474));

			for (int i = g_ConfigRead.server.GetObjectStartUserIndex(); i < g_ConfigRead.server.GetObjectMax(); i++)
			{
				LPOBJ lpUser = &gObj[i];

				if (lpUser->Connected == PLAYER_PLAYING)
				{
					if ((lpUser->Authority & 2) == 2 || (lpUser->Authority & 0x20) == 0x20)
					{
						if (lpUser->GameMaster != 0)
						{
							MsgOutput(aIndex, "%s", lpUser->Name);
						}
					}
				}
			}
			break;

		case 431:
		{
			int code = GetTokenNumber();

			if (lpObj->m_PlayerData->m_iSecurityCode == code)
			{
				MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 475));
				lpObj->m_PlayerData->m_bSecurityCheck = true;
			}

			else
			{
				MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 476));
			}
		}

		break;

		case 432:
		{
			int code = GetTokenNumber();

			GDReqSecLock(aIndex, code);
			lpObj->m_PlayerData->m_iSecurityCode = code;

			MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 477), code);
		}

		break;
		case 433:
		{
			// S22 IGC.GameServer_R_dump.exe sub_14040A0D0 (140414E13..140414FA8): user only, not closing (CloseType >= 0), no
			// self-defense in the last minute (Lang 42), no trade / warehouse / chaos box windows (m_IfState types 1, 6, 7, 13, 21)
			if (lpObj->Type != OBJ_USER || lpObj->CloseType >= 0)
			{
				return 0;
			}

			if (GetTickCount64() - lpObj->MySelfDefenseTime < 60000)
			{
				GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID, 42), aIndex, 1);
				return 0;
			}

			if (lpObj->m_IfState.use != 0 && (lpObj->m_IfState.type == 1 || lpObj->m_IfState.type == 6 || lpObj->m_IfState.type == 13 ||
											  lpObj->m_IfState.type == 7 || lpObj->m_IfState.type == 21))
			{
				return 0;
			}

			if (!g_ConfigRead.offtrade.enabled)
			{
				MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 478));
				return 0;
			}

			// dump 14041500F: already in an offline mode (obj+0xE0D)
			if (lpObj->m_bOff == true)
			{
				g_Log.Add("[Off-Level][%s][%s](%d) Entering offline mode requested already (%d)", lpObj->AccountID, lpObj->Name, aIndex, (int)lpObj->m_bOff);
				return 0;
			}

			if (lpObj->MapNumber >= MAX_NUMBER_MAP || !g_ConfigRead.offtrade.Maps[lpObj->MapNumber])
			{
				MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 479));
				return 0;
			}

			if (g_ConfigRead.server.GetServerType() != SERVER_NORMAL && lpObj->MapNumber != MAP_INDEX_LORENMARKET)
			{
				MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 479));
				return 0;
			}

			// the store goes to off-trade mode when the ExDataServer accepts it (CPersonalStore::DGAnsStoreState)
			g_PersonalStore.ReqOffTrade(aIndex);
		}
		break;
		case 440:
		{
			char* password;
			pId = this->GetTokenString();
			password = this->GetTokenString();

			if (pId == NULL)
			{
				MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 538));
				return 0;
			}

			LPOBJ lpDcOBJ = gObjFind(pId);
			if (lpDcOBJ == NULL)
			{
				MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 482));
				return 0;
			}

			if (password == NULL)
			{
				MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 483));
				return 0;
			}
			if (gObjPasswordCheck(lpDcOBJ->m_Index, password))
			{
				// gObjCloseSet(lpDcOBJ->m_Index,0);
				GSProtocol.GCSendDisableReconnect(lpDcOBJ->m_Index);
				// IOCP.CloseClient(lpDcOBJ->m_Index);
				MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 485));
			}
			else
			{
				MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 484));
			}
		}
		break;
		case 441:
		{
			if ((lpObj->Authority & 2) != 2 && (lpObj->Authority & 0x20) != 0x20)
			{
				return 0;
			}

			WORD wCheatMode = this->GetTokenNumber();

			if (wCheatMode < 0)
			{
				wCheatMode = 0;
			}

			g_ImperialGuardian.SetCheatModeGM(wCheatMode);

			switch (wCheatMode)
			{
				case 1:
					GSProtocol.GCServerMsgStringSend("[EventDungeon] CheatMode On", aIndex, 1);
					break;
				case 2:
					GSProtocol.GCServerMsgStringSend("[EventDungeon] CheatMode On", aIndex, 1);
					break;
				case 3:
					GSProtocol.GCServerMsgStringSend("[EventDungeon] CheatMode On - LOG START", aIndex, 1);
					break;
				default:
					GSProtocol.GCServerMsgStringSend("[EventDungeon] CheatMode Off", aIndex, 1);
					break;
			}
		}
		break;
		case 442:
		{
			if ((lpObj->Authority & 2) != 2 && (lpObj->Authority & 0x20) != 0x20)
			{
				return 0;
			}

			int nDayOfWeeks = this->GetTokenNumber();

			if (nDayOfWeeks < 0 || nDayOfWeeks > 6)
			{
				break;
			}

			else
			{
				g_ImperialGuardian.SetDayOfWeekGM(nDayOfWeeks);
				GSProtocol.GCServerMsgStringSend("[EventDungeon] SetDayOfWeek Success", aIndex, 1);
			}
		}
		break;
		case 443:
		{
			if ((lpObj->Authority & 2) != 2 && (lpObj->Authority & 0x20) != 0x20)
			{
				return 0;
			}

			int nZoneIndex = this->GetTokenNumber();

			if (nZoneIndex < 0 || nZoneIndex > 3)
			{
				nZoneIndex = 0;
			}

			g_ImperialGuardian.WarpZoneGM(aIndex, nZoneIndex);
		}
		break;
		case 444:
		{
			if ((lpObj->Authority & 2) != 2 && (lpObj->Authority & 0x20) != 0x20)
			{
				return 0;
			}

			int nTreeType = this->GetTokenNumber();
			g_MasterLevelSkillTreeSystem.ResetMasterSkill(aIndex, nTreeType);
		}
		break;
		case 445:
		{
			MsgOutput(aIndex, "HP/MaxHP (%d/%d)", (int)lpObj->Life, (int)(lpObj->AddLife + lpObj->MaxLife));
		}
		break;
		case 446:
		{
			if ((lpObj->Authority & 2) != 2 && (lpObj->Authority & 0x20) != 0x20)
			{
				return 0;
			}

			if ((lpObj->GameMaster & GM_COMMAND_DC_MOVE) != GM_COMMAND_DC_MOVE)
			{
				MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID, 425));
				return 0;
			}

			pId = this->GetTokenString();

			if (pId == NULL)
			{
				return 0;
			}

			int map;
			int iX;
			int iY;
			LPOBJ lpTargetObj = gObjFind(pId);
			int iIndex;

			if (lpTargetObj == NULL)
			{
				return 0;
			}

			g_Log.Add("Use GM Command -> [ %s ]\t[ %s ]\t[ %s ] / Target : [%s][%s] : %s",
					  lpObj->m_PlayerData->Ip_addr, lpObj->AccountID, lpObj->Name, lpTargetObj->AccountID,
					  lpTargetObj->Name, "User Trans");

			GMLog->Output("Use GM Command -> [ %s ]\t[ %s ]\t[ %s ] / Target : [%s][%s] : %s",
						  lpObj->m_PlayerData->Ip_addr, lpObj->AccountID, lpObj->Name, lpTargetObj->AccountID,
						  lpTargetObj->Name, "User Trans");

			map = lpObj->MapNumber;
			iX = lpObj->X;
			iY = lpObj->Y;
			iIndex = lpTargetObj->m_Index;

			int nGMMapNumber = map;
			int nUserMapNumber = lpTargetObj->MapNumber;

			if (iIndex >= 0)
			{
				gObjTeleport(iIndex, map, iX, iY);

				if (nGMMapNumber != nUserMapNumber)
				{
					g_SendNPCInfo.SendNpcCoordinate(iIndex, map, 0);
					g_SendNPCInfo.SendPortalCoordinate(iIndex, map);
					GCSendExpBonusInfo(iIndex); // dump 14040B9F0 / 1404118FB / 140415C3C: C2 FA:1A exp breakdown
				}
			}

			if (map == MAP_INDEX_HATCHERY)
			{
				g_RaklionBattleUserMng.AddUserData(lpObj->m_Index);
			}
		}
		break;
		case 449:
		{
			// S22: basic skill / buffs of the in-game helper (COfflineLevelling::StartOffLevel, dump 14053CD80).
			// S22 IGC.GameServer_R_dump.exe sub_14040A0D0 (140415C6D..140415C94): 1 when the offline mode starts, else 0. The dump sends
			// nothing here: no C1 FA:0D in ManagementProc nor in StartOffLevel 14053CD80 / AddUser 14053AAD0 (the FA:0D the port sent is
			// not in the dump; no native sender of FA:0D was found in s22_sends_all.tsv)
			if (g_OffLevel.StartOffLevel(aIndex) == true)
			{
				return 1;
			}
		}
			return 0;
		case 450: // GM Gift by Gremory Case (dump 14040A0D0, 140415D6D..140416BB0)
		{
			if (lpObj->Authority != 0x20)
			{
				MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 417));
				return FALSE;
			}

			if ((lpObj->GameMaster & GM_COMMAND_ITEM_CREATE) != GM_COMMAND_ITEM_CREATE)
			{
				MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID, 418));
				return 0;
			}

			pId = this->GetTokenString();

			if (pId == NULL)
			{
				return 0;
			}

			LPOBJ lpTargetObj = gObjFind(pId);

			if (lpTargetObj == NULL)
			{
				return 0;
			}

			// dump 140415DBB: <name> <storage> <group> <index> <level> <durability> <unused> <skill> <luck> <option> <exc "X;X;..">
			// <set> <socket count> <element> <muun evo group> <muun evo index> <item duration>. The seventh token is read and
			// never used, the excellent string defaults to nine -1 and the item duration (seconds) is at least 0
			int StorageType = this->GetTokenNumber();
			int ItemType = this->GetTokenNumber();
			int ItemIndex = this->GetTokenNumber();
			int ItemLevel = this->GetTokenNumber();
			int ItemDurability = this->GetTokenNumber();
			this->GetTokenNumber();
			int ItemSkill = (BYTE)this->GetTokenNumber();
			int ItemLuck = (BYTE)this->GetTokenNumber();
			BYTE ItemOption = this->GetTokenNumber();
			char* szExc = this->GetTokenString();
			std::string strExc = (szExc != NULL) ? szExc : "-1;-1;-1;-1;-1;-1;-1;-1;-1";
			BYTE ItemSetOption = this->GetTokenNumber();
			int ItemSocketCount = this->GetTokenNumber();
			BYTE ItemMainAttribute = this->GetTokenNumber();
			int MuunEvoItemType = this->GetTokenNumber();
			int MuunEvoItemIndex = this->GetTokenNumber();
			int ItemDuration = this->GetTokenNumber();

			if (ItemDuration < 0)
			{
				ItemDuration = 0;
			}

			// account, character or mobile storage (text 641)
			if (StorageType != GC_STORAGE_SERVER && StorageType != GC_STORAGE_CHARACTER && StorageType != GC_STORAGE_MOBILE)
			{
				MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 641));
				return 0;
			}

			int iItemCode = ItemGetNumberMake(ItemType, ItemIndex);

			if (iItemCode == -1)
			{
				return 0;
			}

			// the item is built in a CItem (sockets / option slots of its constructor, 0xFF)
			CItem Item;
			Item.m_Type = iItemCode;

			// dump 140416082: up to nine ';' tokens of the excellent string, each kept as a byte (-1 = none)
			int iExc[9];
			int iExcCount = 0;
			char szExcBuf[256];
			char* lpContext = NULL;

			for (int i = 0; i < 9; i++)
			{
				iExc[i] = -1;
			}

			strncpy(szExcBuf, strExc.c_str(), sizeof(szExcBuf) - 1);
			szExcBuf[sizeof(szExcBuf) - 1] = 0;

			for (char* szTok = strtok_s(szExcBuf, ";", &lpContext); szTok != NULL && iExcCount < 9; szTok = strtok_s(NULL, ";", &lpContext))
			{
				iExc[iExcCount++] = (char)strtol(szTok, NULL, 10);
			}

			// dump 140416239: earrings (1403D4770), 4th wings (ItemKindB 76, 1404BD740), guardians (1404E29D0), artifacts (1402A29B0,
			// the element token is its bonus byte), legendary weapons (1400B37E0), else the excellent options (1404E1890)
			BYTE btNewOption = 0;

			if (g_EarringAttribute.IsEarring(iItemCode) == true || GetItemKindB(iItemCode) == WING_GRADED_KINDB_4TH ||
				g_ItemOptionTypeMng.GetGuardianNumber(iItemCode) > 0)
			{
				g_ItemDropControl.MakeBagSpecialOption(iExc, 9, iItemCode, Item.m_SocketOption, Item.m_ExtOption, NULL);
			}
			else if (g_ArtifactSystem.IsArtifactItem(iItemCode) == true)
			{
				g_ArtifactSystem.MakeScriptOption(iItemCode, iExc, 9, Item.m_SocketOption, ItemMainAttribute);
			}
			else if (g_LegendaryItem.IsLegendaryWeapon(iItemCode) == true)
			{
				g_ItemDropControl.MakeBagSpecialOption(iExc, 9, iItemCode, Item.m_SocketOption, Item.m_ExtOption, NULL);
			}
			else
			{
				btNewOption = g_ItemDropControl.MakeBagExcOption(iExc, 9, iItemCode, ItemSkill, ItemLuck, Item.m_SocketOption);
			}

			// dump 140416410: sockets, pentagram slots, errtels, mithril, muun evolution stones and the 5th wings / wing cores
			if (g_SocketOptionSystem.IsEnableSocketItem(iItemCode) == true) // 1404E4A00 / 1404E65B0: 0 = 1..5 at random
			{
				g_SocketOptionSystem.MakeSocketSlot(&Item, (ItemSocketCount == 0) ? (rand() % 5 + 1) : ItemSocketCount);
				ItemMainAttribute = 0xFF;
			}
			else if (g_PentagramSystem.IsKindPentagram(iItemCode) == true) // 1405BC520: the element token stays as it is
			{
				if (ItemSocketCount == 0)
				{
					// dump 1404164D3: the raw 1 (open) / 0 (closed) flags of 1405BE340 go into the sockets, without the 0xFE / 0xFF
					// conversion the dump callers that store a new pentagram do (each-mob drop 14042E750, LuaCreateItemBagItem 1400C39A0,
					// CMiracleBoxShop::CGReqGetItem 14052ED70, 1404FE300, ItemSerialCreateRecv drop / 225). Nothing on the way converts them: GDReqInsertItem 1404380F0 / 140433560, the DataServer row, the F4:10 list
					// 1404366C0, GDReqItemCreate 140438490 and ItemSerialCreateRecv 232 copy the bytes and CItem::Convert 1406B3270
					// keeps them for a pentagram. The pentagram code reads a byte below 0xFE as the index of an inserted errtel, so
					// the gift comes with all 5 slots taken by errtels #1 (open) / #0 (closed): no errtel can be inserted, no slot
					// opened, and the options / delete / trade code works on the owner's errtels with jewel index 0 and 1.
					// Port deviation: the flags are converted to 0xFE (open) / 0xFF (closed) as LuaCreateItemBagItem 1400C39A0 does, so the
					// gift is a usable pentagram
					g_PentagramSystem.GetMakePentagramSlotCountNKind(Item.m_SocketOption, iItemCode); // 1405BE340

					for (int i = 0; i < 5; i++)
					{
						Item.m_SocketOption[i] = (Item.m_SocketOption[i] == 1) ? 0xFE : 0xFF;
					}
				}
				else
				{
					BYTE btSlot[5] = {0, 0, 0, 0, 0};

					for (int i = 0; i < ItemSocketCount && i < 5; i++)
					{
						btSlot[i] = 1;
					}

					g_PentagramSystem.MakePentagramSocketSlot(&Item, btSlot[0], btSlot[1], btSlot[2], btSlot[3], btSlot[4]); // 1405BE930
				}
			}
			else if (g_PentagramSystem.IsErrtel(iItemCode) == true) // 1405BC610: rank 1 option at the item level
			{
				if (g_PentagramMixSystem.MakeJewelOption(iItemCode, ItemMainAttribute, ItemLevel, Item.m_SocketOption, ItemMainAttribute, 1) == false) // 1405C30B0
				{
					ItemMainAttribute |= 0x10;

					for (int i = 0; i < 5; i++)
					{
						Item.m_SocketOption[i] = 0xFF;
					}
				}
			}
			else if (g_PentagramSystem.IsMithril(iItemCode) == true) // 1405BC740
			{
				ItemMainAttribute |= 0x10;
			}
			else if (g_CMuunSystem.IsStoneofEvolution(iItemCode) == TRUE) // 140552AF0: the muun the stone evolves
			{
				int iMuunEvolutionItemID = MuunEvoItemIndex + (MuunEvoItemType << 9);

				Item.m_SocketOption[0] = (WORD)iMuunEvolutionItemID >> 8;
				Item.m_SocketOption[1] = iMuunEvolutionItemID % 512;
			}
			else if (g_WingCoreSystem.IsCoreWing(iItemCode) == true) // 1404B7D20: the wing options again, then the core slot
			{
				BYTE btSpec[9];

				for (int i = 0; i < 9; i++)
				{
					btSpec[i] = iExc[i];
				}

				g_WingGradedOption.ApplyScriptOptions(iItemCode, btSpec, Item.m_SocketOption, Item.m_ExtOption); // 1404BD740
				// dump 14041678B: socket count 0 -> 1404B7FA0 flag 1, else a slot table with count entries set to 1 -> sub_1404B7FB0
				// (slot 0 flag 1 -> 0xFE open core slot, 0 -> 0xFF closed): a negative count leaves the core slot closed
				Item.m_SocketOption[0] = (ItemSocketCount < 0) ? 0xFF : 0xFE;
				ItemMainAttribute = 0xFF;
			}
			else if (g_WingCoreSystem.IsWingCoreItem(iItemCode) == true) // 1404B7CC0: socket count -1 rolls the core options
			{
				if (ItemSocketCount == -1)
				{
					g_WingCoreSystem.RollCoreOptions(Item.m_ExtOption); // 1404BBA60
				}
				else
				{
					for (int i = 0; i < 3; i++)
					{
						Item.m_ExtOption[i] = 0xFF;
					}
				}

				ItemMainAttribute = 0xFF;
			}
			else if (GetItemKindB(iItemCode) == WING_GRADED_KINDB_4TH)
			{
				ItemMainAttribute = 0xFF;
			}

			// dump 140416948: no durability is the one of the item
			if (ItemDurability == 0)
			{
				ItemDurability = ItemGetDurability(iItemCode, ItemLevel, btNewOption, ItemSetOption);
			}

			// dump 140416982: GM reward (100), receive time of GremoryCase.xml, the item duration as its period
			g_GremoryCase.GDReqInsertItem(lpTargetObj->m_Index, StorageType, GC_REWARD_GM_REWARD, iItemCode, ItemLevel, ItemDurability, ItemSkill,
										  ItemLuck, ItemOption, ItemSetOption, 0, 0, btNewOption, ItemMainAttribute, Item.m_SocketOption, Item.m_ExtOption,
										  g_GremoryCase.GetRewardExpiryTime(GC_REWARD_GM_REWARD), ItemDuration, 0);

			g_Log.Add("[%s][%s][%s] Added GM Gift to Gremory Case using Admin Command (%s/%d/%d) Auth: %d Target: [%s][%s]", lpObj->AccountID, lpObj->Name, lpObj->m_PlayerData->Ip_addr, Lang.GetMap(0, lpObj->MapNumber), lpObj->X, lpObj->Y, lpObj->Authority, lpTargetObj->AccountID, lpTargetObj->Name);
			GMLog->Output("[%s][%s][%s] Created Added GM Gift to Gremory Case using Admin Command (%s/%d/%d) Auth: %d Target: [%s][%s]", lpObj->AccountID, lpObj->Name, lpObj->m_PlayerData->Ip_addr, Lang.GetMap(0, lpObj->MapNumber), lpObj->X, lpObj->Y, lpObj->Authority, lpTargetObj->AccountID, lpTargetObj->Name);
		}
			return 0;
		case 452:
		{
			if ((lpObj->Authority & 2) != 2 && (lpObj->Authority & 0x20) != 0x20)
			{
				return 0;
			}

			int iBlow = this->GetTokenNumber();

			if (iBlow != 0 && iBlow != 1)
			{
				MsgOutput(aIndex, "[CCS-Debug] Blow Switch values: 0/1");
				return 0;
			}

			g_ChaosCastleFinal.m_bCCF_CHEAT_BLOW = iBlow;
			g_Log.Add("[ChaosCastleFinal][CHEAT][CCF BLOW] [%s]Changed m_bCCF_CHEAT_BLOW:%d ", lpObj->Name, g_ChaosCastleFinal.m_bCCF_CHEAT_BLOW);
		}
		break;
		case 453:
		{
			if ((lpObj->Authority & 2) != 2 && (lpObj->Authority & 0x20) != 0x20)
			{
				return 0;
			}

			int iTrap = this->GetTokenNumber();

			if (iTrap != 0 && iTrap != 1)
			{
				MsgOutput(aIndex, "[CCS-Debug] Trap Switch values: 0/1");
				return 0;
			}

			g_ChaosCastleFinal.m_bCCF_CHEAT_TRAP = iTrap;
			g_Log.Add("[ChaosCastleFinal][CHEAT][CCF BLOW] [%s]Changed m_bCCF_CHEAT_TRAP:%d ", lpObj->Name, g_ChaosCastleFinal.m_bCCF_CHEAT_TRAP);
		}
		break;

		case 455:
		{
			int iResult = g_ChangeCmd.DoChange(aIndex);

			if (iResult == -1)
			{
				return 0;
			}

			if (iResult == 0)
			{
				MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 639));
			}

			else
			{
				MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 640), iResult);
			}
		}
		break;

		case 456:
		{
			int iResult = g_UpgradeCmd.DoUpgrade(aIndex);

			if (iResult == -1)
			{
				return 0;
			}

			if (iResult == 0)
			{
				MsgOutput(aIndex, "No upgrade has been made!");
			}

			else
			{
				MsgOutput(aIndex, "Item Successfully upgraded!");
			}
		}
		break;

		case 457: // ClearBagCMD /clearbag, FA:20 button 1: the bags without the equipment, ClearInventoryCoinType / Value
		{
			if (lpObj->m_PlayerData->m_bItemLockCheck == false)
			{
				MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 521));
				return 0;
			}

			CUSTOM_COMMAND_CONFIG& Cmd = g_ConfigRead.data.cmd;

			if (Cmd.iClearInventoryCoinValue > 0)
			{
				if (this->CoinCheck(aIndex, Cmd.iClearInventoryCoinType - 1, Cmd.iClearInventoryCoinValue, false) == false)
				{
					return 0;
				}

				this->CoinCharge(aIndex, Cmd.iClearInventoryCoinType - 1, Cmd.iClearInventoryCoinValue, "CGMMng::ManagementProc", 0);
			}

			this->ClearInventory(lpObj, INVETORY_WEAR_SIZE, MAIN_INVENTORY_SIZE);
			g_Log.AddC(TColor::Orange, "[%s][%s] Clrared inventory using /bagclear command", lpObj->AccountID, lpObj->Name);
			MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 465));
		}
			return 0;

		case 458: // HuntShopCMD: the ShopList.xml shop without NPC (dump ManagementProc 458)
			g_ShopMng.OpenCommandShop(lpObj);
			return 0;

		case 514: // ClassUPCMD (dump ManagementProc 514)
			g_ClassChangeCmd.ClassUpCommand(lpObj);
			return 0;

		case 516: // ChangeClassCMD <class tag> (dump ManagementProc 516)
			g_ClassChangeCmd.ChangeClassCommand(lpObj, this->GetTokenString());
			return 0;

		case 520: // OptionRemoveCMD (dump ManagementProc 520)
			g_UpgradeCmd.RemoveOption(aIndex);
			return 0;

		case 524: // ZiziChangeCMD (dump ManagementProc 524, CChangeCmd::DoChangeZiZi)
		{
			int iResult = g_ChangeCmd.DoChangeZiZi(aIndex);

			if (iResult == -1)
			{
				return 0;
			}

			if (iResult == 0)
			{
				MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 639));
			}

			else
			{
				MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 640), iResult);
			}
		}
			return 0;

		case 532: // GrandResetCMD (dump ManagementProc 532: DoGrandResetNexus / DoGrandReset)
			g_ResetCommand.GrandResetCommand(aIndex);
			return 0;

		case 538: // CustomSellCMD (dump ManagementProc 538, CItemSellPrice::SellItemCommand)
			if (g_ItemSellPrice.IsSellCommand() == true)
			{
				g_ItemSellPrice.SellItemCommand(aIndex);
			}
			return 0;

		case 459: // HuntWareCMD
			this->OpenWarehouse(aIndex);
			return 0;

		case 509: // DecSTRCMD .. DecCMDCMD
		case 510:
		case 511:
		case 512:
		case 513:
			return this->DecStatCommand(lpObj, command_number - 509);

		case 517: // ChangeGPCMD <goblin points>: goblin points to zen (ChangeZenValue per point)
		{
			int iCount = this->GetTokenNumber();

			if (iCount == 0)
			{
				GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID, 434), aIndex, 1);
				return 0;
			}

			int iZen = g_ConfigRead.data.cmd.iChangeZenValue * iCount;

			if (gObjCheckMaxZen(aIndex, iZen) == FALSE)
			{
				GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID, 142), aIndex, 1);
				return 0;
			}

			if (this->CoinCheck(aIndex, 1, iCount, false) == false)
			{
				return 0;
			}

			this->CoinCharge(aIndex, 1, iCount, "CGMMng::ManagementProc", 0);
			lpObj->m_PlayerData->Money += iZen;
			GSProtocol.GCMoneySend(aIndex, lpObj->m_PlayerData->Money);
			MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 707), iCount, iZen);
		}
			return 0;

		case 518: // ChangeZENCMD <goblin points>: zen to goblin points (ChangeGPValue zen per point); the dump answers with 707 too
		{
			int iCount = this->GetTokenNumber();

			if (iCount == 0)
			{
				GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID, 434), aIndex, 1);
				return 0;
			}

			int iZen = g_ConfigRead.data.cmd.iChangeGPValue * iCount;

			if (lpObj->m_PlayerData->Money < iZen)
			{
				MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 709), iZen);
				return 0;
			}

			lpObj->m_PlayerData->Money -= iZen;
			this->CoinAdd(aIndex, 1, iCount, "CGMMng::ManagementProc", 0);
			MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 707), iCount, iZen);
			GSProtocol.GCMoneySend(aIndex, lpObj->m_PlayerData->Money);
		}
			return 0;

		case 519: // ConditionCMD: WCoin and goblin points of the character
			MsgOutput(aIndex, "%s: %d, %s: %d", this->GetCoinName(0), lpObj->m_PlayerData->m_WCoinC, this->GetCoinName(1), lpObj->m_PlayerData->m_GoblinPoint);
			return 0;

		case 521: // TransferCMD <name> <coin tag> <amount>
			return this->TransferCommand(lpObj, -1, false);

		case 522: // TraceGPCMD <name>: move to the character, TraceGPCost checked, TraceGPComission charged and given to the target
		{
			pId = this->GetTokenString();

			if (pId == NULL)
			{
				return 0;
			}

			LPOBJ lpTargetObj = gObjFind(pId);

			if (lpTargetObj == NULL)
			{
				return 0;
			}

			CUSTOM_COMMAND_CONFIG& Cmd = g_ConfigRead.data.cmd;

			if (this->CoinCheck(aIndex, Cmd.iTraceGPCoinType - 1, Cmd.iTraceGPCost, false) == false)
			{
				return 0;
			}

			this->CoinCharge(aIndex, Cmd.iTraceGPCoinType - 1, Cmd.iTraceGPComission, "CGMMng::ManagementProc", 0);
			this->CoinAdd(lpTargetObj->m_Index, Cmd.iTraceGPCoinType - 1, Cmd.iTraceGPComission, "CGMMng::ManagementProc", 0);

			int iMapNumber = lpTargetObj->MapNumber;
			gObjTeleport(aIndex, iMapNumber, lpTargetObj->X, lpTargetObj->Y);

			if (iMapNumber == MAP_INDEX_HATCHERY)
			{
				g_RaklionBattleUserMng.AddUserData(aIndex);
			}
		}
			return 0;

		case 523: // RecordCMD <name>: kills of the character (obj+200)
		{
			pId = this->GetTokenString();

			if (pId == NULL)
			{
				return 0;
			}

			LPOBJ lpTargetObj = gObjFind(pId);

			if (lpTargetObj == NULL)
			{
				return 0;
			}

			MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 710), lpTargetObj->m_PK_Count);
		}
			return 0;

		case 525: // CoinGMCMD <name> <coin tag> <amount>: GM gift (event modify flag 0x20)
			if ((lpObj->Authority & 2) != 2 && (lpObj->Authority & 0x20) != 0x20)
			{
				return 0;
			}

			if ((lpObj->GameMaster & GM_COMMAND_ITEM_CREATE) != GM_COMMAND_ITEM_CREATE)
			{
				MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 453));
				return 0;
			}

			return this->TransferCommand(lpObj, -1, true);

		case 526: // StatBuyCoinCMD <points>
			return this->StatBuyCommand(lpObj, 0);

		case 527: // StatBuyGPCMD <points>
			return this->StatBuyCommand(lpObj, 1);

		case 528: // ClearEventInvCMD /cleareventinv
		{
			if (lpObj->m_IfState.use != 0)
			{
				return 0;
			}

			for (int i = 0; i < EVENT_INVENTORY_SIZE; i++)
			{
				if (lpObj->pEventInventory[i].IsItem() == TRUE)
				{
					gObjEventInventoryDeleteItem(aIndex, i);
					GSProtocol.GCEventInventoryItemDeleteSend(aIndex, i, 1);
				}
			}

			g_Log.AddC(TColor::Red, "[%s][%s] Cleared Event Inventory", lpObj->AccountID, lpObj->Name);
			MsgOutput(aIndex, "Cleared Event Inventory!");
		}
			return 0;

		case 530: // WPointTransferCMD <name> <amount>
			return this->TransferCommand(lpObj, 0, false);

		case 531: // GPointTransferCMD <name> <amount>
			return this->TransferCommand(lpObj, 1, false);

		case 533: // InfoCMD <name>: grand resets, resets, WCoin and goblin points in a color notice (the enable flag of the dump,
				  // g_ConfigRead +0x4F0, is read by virtualized code)
		{
			pId = this->GetTokenString();

			if (pId == NULL)
			{
				return 0;
			}

			LPOBJ lpTargetObj = gObjFind(pId);

			if (lpTargetObj == NULL)
			{
				MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 749), pId);
				return 0;
			}

			char szInfo[256];
			BYTE btColor[3] = {0xFF, 0xC0, 0xCB};

			sprintf(szInfo, Lang.GetText(lpObj->m_iLangID, 748), lpTargetObj->m_PlayerData->m_iGrandResets, lpTargetObj->m_PlayerData->m_iResets,
					lpTargetObj->m_PlayerData->m_WCoinC, lpTargetObj->m_PlayerData->m_GoblinPoint);
			g_NoticeSystem.SendColorNotice(aIndex, szInfo, btColor);
		}
			return 0;

		case 534: // ScrambleCMD /scramble <answer>, dump 1404825E0
			g_ScrambleWords.CGReqAnswer(aIndex, this->GetTokenString());
			break;

		case 535: // OnlineGPCMD <points>: goblin points to every connected player out of off-level, golden notice 771
		{
			if ((lpObj->Authority & 2) != 2 && (lpObj->Authority & 0x20) != 0x20)
			{
				return 0;
			}

			if ((lpObj->GameMaster & GM_COMMAND_ITEM_CREATE) != GM_COMMAND_ITEM_CREATE)
			{
				MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 453));
				return 0;
			}

			int iPoints = this->GetTokenNumber();

			if (iPoints < 1)
			{
				return 0;
			}

			for (int n = g_ConfigRead.server.GetObjectStartUserIndex(); n < g_ConfigRead.server.GetObjectMax(); n++)
			{
				LPOBJ lpUser = &gObj[n];

				if (gObjIsConnectedGP(n) == TRUE && lpUser->m_bOffLevel == false)
				{
					this->CoinAdd(n, 1, iPoints, "CGMMng::ManagementProc", 0);
					MsgOutput(n, Lang.GetText(lpUser->m_iLangID, 770), Lang.GetText(lpUser->m_iLangID, 647), iPoints);
				}
			}

			TNotice Notice(0);
			Notice.SendToAllUserLang(771, iPoints);
		}
			return 0;

		case 536: // StatResetCMD: the stats back to the base of the class, free points kept, character select
		{
			if (GetTickCount64() - lpObj->MySelfDefenseTime < 60000)
			{
				GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID, 42), aIndex, 1);
				GSProtocol.GCCloseMsgSend(aIndex, -1);
				return 0;
			}

			DEFAULTCLASSTYPE& DefClass = DCInfo.DefClass[lpObj->Class];

			EnterCriticalSection(&lpObj->m_PlayerData->AgiCheckCriti);
			lpObj->m_PlayerData->LevelUpPoint += (lpObj->Leadership - DefClass.Leadership) + (lpObj->m_PlayerData->Energy - DefClass.Energy) +
												 (lpObj->m_PlayerData->Vitality - DefClass.Vitality) + (lpObj->m_PlayerData->Dexterity - DefClass.Dexterity) +
												 (lpObj->m_PlayerData->Strength - DefClass.Strength);
			lpObj->m_PlayerData->AgilityCheckDelay = GetTickCount();
			lpObj->m_PlayerData->Strength = DefClass.Strength;
			lpObj->m_PlayerData->Dexterity = DefClass.Dexterity;
			lpObj->m_PlayerData->Vitality = DefClass.Vitality;
			lpObj->m_PlayerData->Energy = DefClass.Energy;
			lpObj->Leadership = DefClass.Leadership;
			LeaveCriticalSection(&lpObj->m_PlayerData->AgiCheckCriti);

			gObjCalCharacter.CalcCharacter(aIndex);
			GSProtocol.GCLevelUpMsgSend(aIndex, 1);
			gObjCloseSet(aIndex, 1);
		}
			return 0;

		case 540: // PostBanCMD <name> <minutes>: no /post nor /gpost (Penalty 0x10)
		case 541: // PostUnBanCMD <name>
		{
			if ((lpObj->AuthorityCode & 8) != 8 || (lpObj->AuthorityCode & 0x20) != 0x20)
			{
				return 0;
			}

			if ((lpObj->GameMaster & GM_COMMAND_DC_MOVE) != GM_COMMAND_DC_MOVE)
			{
				MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 425));
				return 0;
			}

			const char* szAction = (command_number == 540) ? "Ban Post Chatting" : "Free Ban-Chatting";

			g_Log.Add("Use GM Command -> [ %s ]\t[ %s ]\t[ %s ] : %s", lpObj->m_PlayerData->Ip_addr, lpObj->AccountID, lpObj->Name, szAction);
			GMLog->Output("Use GM Command -> [ %s ]\t[ %s ]\t[ %s ] : %s", lpObj->m_PlayerData->Ip_addr, lpObj->AccountID, lpObj->Name, szAction);

			pId = this->GetTokenString();
			int iBanTime = (command_number == 540) ? this->GetTokenNumber() : 0;

			if (pId == NULL)
			{
				return 0;
			}

			int Index = gObjGetIndex(pId);

			if (ObjectMaxRange(Index) == FALSE)
			{
				return 0;
			}

			LPOBJ lpTarget = &gObj[Index];

			if (command_number == 540)
			{
				lpTarget->PenaltyMask |= 2;
				lpTarget->Penalty |= 0x10;
				lpTarget->ChatBlockTime = time(NULL) + iBanTime * 60;
			}

			else
			{
				lpTarget->PenaltyMask &= ~2;
				lpTarget->Penalty &= ~0x10;
				lpTarget->ChatBlockTime = 0;
			}

			MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 428));
		}
			return 0;

		case 542: // MLResetCMD: master level, points and experience to 0 from MaxMasterLevelFor3rdClass, count in m_Quest[99] (PD+43445)
		{
			if (lpObj->m_PlayerData->MasterLevel < g_ConfigRead.data.common.MLMaxLevelFor3rdClass)
			{
				MsgOutput(aIndex, "You need atleast %d Master Level to do ML Reset", g_ConfigRead.data.common.MLMaxLevelFor3rdClass);
				return 0;
			}

			lpObj->m_PlayerData->MasterLevel = 0; // dump 140528F80
			lpObj->m_PlayerData->MasterPoint = 0;
			lpObj->m_PlayerData->MasterExperience = 0;
			lpObj->m_PlayerData->MasterNextExp = g_MasterLevelSkillTreeSystem.gObjNextMLExpCal(lpObj);
			g_Log.Add("[Mastering System] [%s][%s] Set Master Level Data", lpObj->AccountID, lpObj->Name);
			g_MasterLevelSkillTreeSystem.SendMLData(lpObj); // dump 140528F80 (called at 14041D9C9) ends with 140528E30

			BYTE& btMLResets = lpObj->m_PlayerData->m_Quest[99];
			btMLResets = (btMLResets == 255) ? 1 : btMLResets + 1;

			MsgOutput(aIndex, "ML Reset. You have now %d MasterLevel Resets ", btMLResets);
			gObjCloseSet(aIndex, 1);
		}
			return 0;

		case 543: // CommandInfoCMD, dump 140292CC0
			g_AntiLag.SendHelp(aIndex);
			return 0;

		case 515: // ReloadCMD: the reload of the "All Data Reload" menu (dump gate 1403FEC20 = ReadCommonServerInfo), GM with
				  // GM_EVENT_MODIFY
			if ((lpObj->Authority & 2) != 2 && (lpObj->Authority & 0x20) != 0x20)
			{
				return 0;
			}

			if ((lpObj->GameMaster & GM_EVENT_MODIFY) != GM_EVENT_MODIFY)
			{
				MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 453));
				return 0;
			}

			ReadCommonServerInfo();
			MsgOutput(aIndex, "Reloaded settings");
			return 0;

		case 529: // /labtestclear: the mission of the current Labyrinth zone done, dump 140447DB0
			g_Labyrinth.CheatClearMission(aIndex);
			return 0;

		case 544: // QuestCMD /egquest: hint of the Plugins\CustomQuest.xml quest, dump CQuestSystem (sub_140471300)
			g_QuestSystem.CommandHint(aIndex);
			return 0;

		case 545: // OverlapCMD, Plugins\ItemOverlapUpgrade.xml, dump 140330950
			if (g_ItemOverlapUpgrade.IsEnable() == true)
			{
				g_ItemOverlapUpgrade.Upgrade(lpObj);
			}
			return 0;

		case 547: // AutoExchangeSwitchCMD <0 | 1>, Plugins\AutoExchange.xml, dump 1402EA210
			if (g_ItemAutoExchange.IsEnable() == true)
			{
				g_ItemAutoExchange.SetSwitch(aIndex, this->GetTokenNumber());
			}
			return 0;

		case 548: // CustomQuestCMD <parameter> [name], Plugins\CMDQuestSystem.xml (dump CCustomQuest)
			if (g_CustomQuest.IsEnable() == true)
			{
				char* szParameter = this->GetTokenString();
				char* szName = this->GetTokenString();
				g_CustomQuest.Command(lpObj, szParameter, szName);
			}
			return 0;

		case 559: // AntiAFKCMD <password>, AntiAFK.xml, dump 14030E3A0
			g_AntiAFK.CommandPassword(aIndex, this->GetTokenString());
			return 0;

		case 546:									 // RegIceWind, dump CIceWindValley::RegisterGuild
			if (g_IceWindValley.IsEnabled() == true) // dump 14041DBCA: nothing at all with the system off
			{
				g_IceWindValley.RegisterGuild(lpObj);
			}
			return 0;

		case 549: // [HuntPoint] HuntStatus /hunt [name], dump CHuntPointSystem 1402CBE20
			g_HuntPointSystem.CommandInfo(aIndex, this->GetTokenString());
			return 0;

		case 550: // [HuntPoint] HuntQuest /huntquest [name | remove name], dump CHuntPointSystem 1402CC1E0
		{
			char* szArg1 = this->GetTokenString();
			char* szArg2 = this->GetTokenString();
			g_HuntPointSystem.CommandItemQuest(aIndex, szArg1, szArg2);
		}
			return 0;

		case 551: // [HuntPoint] HuntBattle /huntbattle, dump CHuntPointSystem 1402CCB70
			if (g_HuntPointSystem.IsBattleCommandEnable() == true)
			{
				g_HuntPointSystem.CommandBattle(aIndex);
			}
			return 0;

		case 552: // AutoStatsCMD, FA:20 button 6: the free points split between the stats (command for the Dark Lord), as the dump
		{
			USER_DATA* lpUser = lpObj->m_PlayerData;

			if (lpUser->LevelUpPoint <= 0)
			{
				return 0;
			}

			int iStatCount = (lpObj->Class == CLASS_DARKLORD) ? 5 : 4;
			int iRest = lpUser->LevelUpPoint % iStatCount;
			int iEach = lpUser->LevelUpPoint / iStatCount;
			WORD* lpStat[4] = {&lpUser->Strength, &lpUser->Dexterity, &lpUser->Vitality, &lpUser->Energy};
			int iMaxStat[4] = {g_MaxStrength, g_MaxAgility, g_MaxVitality, g_MaxEnergy};

			for (int i = 0; i < 4; i++)
			{
				if (iEach + *lpStat[i] >= iMaxStat[i])
				{
					int iOver = iEach + *lpStat[i] - iMaxStat[i];
					iRest += iOver;
					*lpStat[i] += iEach - iOver;
				}

				else
				{
					*lpStat[i] += iEach;

					if (iRest > 0)
					{
						if (iRest + *lpStat[i] >= iMaxStat[i])
						{
							int iOver = iRest + *lpStat[i] - iMaxStat[i];
							*lpStat[i] += iRest - iOver;
							iRest -= iOver;
						}

						else
						{
							*lpStat[i] += iRest;
							iRest = 0;
						}
					}
				}
			}

			if (lpObj->Class == CLASS_DARKLORD && iEach + lpObj->Leadership < g_MaxCommand)
			{
				lpObj->Leadership += iEach;

				if (iRest > 0)
				{
					if (iRest + lpObj->Leadership >= g_MaxCommand)
					{
						int iOver = iRest + lpObj->Leadership - g_MaxCommand;
						lpObj->Leadership += iRest - iOver;
						iRest -= iOver;
					}

					else
					{
						iRest = 0; // the dump drops these points
					}
				}
			}

			lpUser->LevelUpPoint = iRest;

			static const int iStatBuff[4] = {142, 402, 348, 427}; // dump 140309A30 / 140309490

			for (int i = 0; i < 4; i++)
			{
				if (gObjCheckUsedBuffEffect(lpObj, iStatBuff[i]) == TRUE)
				{
					gObjRemoveBuffEffect(lpObj, iStatBuff[i]);
				}
			}

			PMSG_STAT_ALL pMsg;

			PHeadSubSetB((LPBYTE)&pMsg, 0xFA, 0x91, sizeof(pMsg));
			pMsg.btResult = 0;
			pMsg.wStrength = lpUser->Strength;
			pMsg.wDexterity = lpUser->Dexterity;
			pMsg.wVitality = lpUser->Vitality;
			pMsg.wEnergy = lpUser->Energy;
			pMsg.wLeadership = lpObj->Leadership;
			pMsg.iLevelUpPoint = lpUser->LevelUpPoint;
			IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));

			gObjCalCharacter.CalcCharacter(aIndex);
			MsgOutput(aIndex, "Free points divided on stat points");
		}
			return 0;

		case 553: // HideIconCMD: the CustomRank icon of this player hidden to the others (obj+4924)
		case 555: // DisableIconCMD: the CustomRank icons off for this player (obj+4925); the rank timer resends the viewport
			if (g_CustomRankSystem.IsEnable() == true)
			{
				bool& bState = (command_number == 553) ? lpObj->m_PlayerData->m_bCustomRankHidden : lpObj->m_PlayerData->m_bCustomRankOff;

				MsgOutput(aIndex, (bState == true) ? "[HideIcon] State: False" : "[HideIcon] State: True");
				bState = !bState;
			}
			return 0;

		case 554: // MonsterSpawnCMD <class> <map, -1 own> <range> <x> <y> <regen> <regen seconds>, Administrator only
		{
			if (lpObj->Authority != 32)
			{
				MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 417));
				return 0;
			}

			int iClass = this->GetTokenNumber();
			int iMapNumber = this->GetTokenNumber();
			int iRange = this->GetTokenNumber(); // read, not used by the dump
			BYTE iX = this->GetTokenNumber();	 // dump 14041ECE1: kept as bytes
			BYTE iY = this->GetTokenNumber();
			short iRegen = this->GetTokenNumber();
			int iRegenTime = this->GetTokenNumber() * 1000;

			if (iMapNumber < 0)
			{
				iMapNumber = lpObj->MapNumber;
			}

			if (iMapNumber < 0 || iMapNumber >= MAX_NUMBER_MAP)
			{
				return 0;
			}

			if (iX == 0 || iY == 0)
			{
				if (iMapNumber != lpObj->MapNumber)
				{
					return 0;
				}

				iX = lpObj->X + 2;
				iY = lpObj->Y + 2;
			}

			BYTE btAttr = MapC[iMapNumber].GetAttr(iX, iY);

			if ((btAttr & 1) == 1 || (btAttr & 4) == 4 || (btAttr & 8) == 8)
			{
				return 0;
			}

			LPMONSTER_ATTRIBUTE lpm = gMAttr.GetAttr(iClass);

			if (lpm == NULL)
			{
				return 0;
			}

			int iIndex = gObjAddMonster(lpObj->MapNumber); // dump 14041EF12: the map of the GM

			if (ObjectMaxRange(iIndex) == FALSE)
			{
				return 0;
			}

			gObjSetMonster(iIndex, iClass);

			LPOBJ lpMonster = &gObj[iIndex];

			lpMonster->m_PosNum = -1;
			lpMonster->Class = iClass;
			lpMonster->MapNumber = iMapNumber;
			lpMonster->X = iX;
			lpMonster->Y = iY;
			lpMonster->MTX = iX;
			lpMonster->MTY = iY;
			lpMonster->TX = iX;
			lpMonster->TY = iY;
			lpMonster->StartX = iX;
			lpMonster->StartY = iY;
			lpMonster->Dir = rand() % 8;
			lpMonster->Live = TRUE;
			lpMonster->DieRegen = (iRegen == 1); // dump 14041F178 (obj+0x8FA): with <regen> 1 it regens after <regen seconds>
			lpMonster->m_State = 1;
			lpMonster->MaxRegenTime = (iRegen == 1 && iRegenTime > 0) ? iRegenTime : 0; // obj+0x908

			// dump 14041F213: the MonsterAttr values again, over the IsGlory MonsterStatCalcCustom of gObjSetMonster
			lpMonster->MaxLife = lpm->m_Hp;
			lpMonster->Life = lpm->m_Hp;
			lpMonster->m_MoveRange = lpm->m_MoveRange;
			lpMonster->m_MoveSpeed = lpm->m_MoveSpeed;
			lpMonster->m_ViewRange = lpm->m_ViewRange;
			lpMonster->m_AttackRange = lpm->m_AttackRange;
			lpMonster->m_AttackSpeed = lpm->m_AttackSpeed;
			lpMonster->m_Attribute = lpm->m_Attribute;

			g_Log.AddC(TColor::Orange, "[SpawnCMD][%s][%s] Add monster [Class: %d][Map: %d][X: %d][Y: %d]", lpObj->AccountID, lpObj->Name, iClass, iMapNumber, iX, iY);
		}
			return 1;

		case 556: // AgeCMD <age>: PlayerData +75272, 0..99
		{
			int iAge = this->GetTokenNumber();

			if ((unsigned int)iAge >= 100)
			{
				return 0;
			}

			lpObj->m_PlayerData->m_iAge = iAge;
		}
			return 0;

		case 557: // MLSResetCMD: 3rd skill tree reset
			if (g_MasterLevelSkillTreeSystem.ResetMasterSkill(aIndex, 0) == 0)
			{
				MsgOutput(aIndex, "OK");
			}
			return 0;

		case 558: // MLSFourthResetCMD: 4th skill tree reset, dump 140088F30
			if (g_SkillTree4th.ResetTree(aIndex) == true)
			{
				MsgOutput(aIndex, "OK");
			}
			return 0;

		case 560: // /raffle, dump CRaffleEvent::BuyRaffleTicket
			g_RaffleEvent.BuyRaffleTicket(aIndex);
			return 0;

		case 561: // /lotto n n n ...
		case 562: // /hitorder n n n ...
		{
			int iNumbers[MAX_RAFFLE_NUMBERS];
			int iCount = 0;

			for (int iNumber = this->GetTokenNumber(); iNumber > 0 && iCount < MAX_RAFFLE_NUMBERS; iNumber = this->GetTokenNumber())
			{
				iNumbers[iCount++] = iNumber;
			}

			if (command_number == 561)
			{
				g_RaffleEvent.BuyLottoTicket(aIndex, iNumbers, iCount);
			}
			else
			{
				g_RaffleEvent.BuyHitOrderTicket(aIndex, iNumbers, iCount);
			}
		}
			return 0;

		case 563: // AutoResetCMD /autoreset: turns the auto reset on / off with the legacy Common.ini [ResetCMD] Enable and [AutoReset]
				  // Enable (g_ConfigRead +0x5B0 / +0x694, ResetCommand.h); the limits are the ones of ResetSystem.xml as the dump
		{
			if (g_ResetCommand.IsEnable() == false || g_ResetCommand.IsAutoResetEnable() == false)
			{
				return 0;
			}

			int iMaxGrandReset = g_ResetSystem.GetAutoResetMaxGrandReset();

			if (iMaxGrandReset != -1 && lpObj->m_PlayerData->m_iGrandResets >= iMaxGrandReset)
			{
				MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 885));
				return 0;
			}

			if (lpObj->m_PlayerData->m_iResets >= g_ResetSystem.GetMaxInGameResets())
			{
				MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 460));
				return 0;
			}

			if (lpObj->m_PlayerData->m_bAutoReset == true)
			{
				lpObj->m_PlayerData->m_bAutoReset = false;
			}

			else
			{
				lpObj->m_PlayerData->m_tAutoResetStart = time(NULL);
				lpObj->m_PlayerData->m_bAutoReset = true;
			}

			MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 882), Lang.GetText(lpObj->m_iLangID, (lpObj->m_PlayerData->m_bAutoReset == true) ? 883 : 884));
		}
			return 0;

		case 564: // /itemunlock <code>: item lock (AccountCharacter.ILC)
		{
			int iCode = this->GetTokenNumber();

			if (lpObj->m_PlayerData->m_iItemLockCode == iCode)
			{
				MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 475));
				lpObj->m_PlayerData->m_bItemLockCheck = true;
			}

			else
			{
				MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 476));
			}
		}
			return 0;

		case 565: // /itemlock <code>: Common.ini ItemLockSystem, only while the item lock is open
		{
			if (g_ConfigRead.data.cmd.bItemLockSystem == false || lpObj->m_PlayerData->m_bItemLockCheck == false)
			{
				return 0;
			}

			int iCode = this->GetTokenNumber();

			GDReqItemLock(aIndex, iCode);
			lpObj->m_PlayerData->m_iItemLockCode = iCode;
			MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 477), iCode);
		}
			return 0;

		case 600: case 601: case 602: case 603: case 604: case 605: case 606: case 607: case 608: case 609:	// S22 custom /setxxx <character> <value>
		{
			if (lpObj->Authority != 0x20)
			{
				MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 417));
				return 0;
			}

			const char* szCmdNames[10] = { m_CommandNames.SetZenCMD, m_CommandNames.SetRuudCMD, m_CommandNames.SetLevelCMD, m_CommandNames.SetMasterLevelCMD,
				m_CommandNames.SetStrCMD, m_CommandNames.SetAgiCMD, m_CommandNames.SetVitCMD, m_CommandNames.SetEneCMD, m_CommandNames.SetCmdCMD,
				m_CommandNames.SetLevelPointsCMD };
			char* szName = this->GetTokenString();
			char* szValue = this->GetTokenString();

			GMSetCharacterValue(lpObj, command_number, szCmdNames[command_number - 600], szName, szValue);
		}
			return 0;

		case 570: // DISCORDLINK /discord <code>: account linking with IGC.DiscordBot (any player)
			g_DiscordLink.Command(aIndex, this->GetTokenString());
			break;

		case 566: // AutoStatCMD /autostat
			return this->AutoStatCommand(lpObj);
	}
	return 0;
}





					


// dump 1404210B0: marry teleport to the partner; event and boss places are refused (650), the MoveLevel.xml level range
// of the partner place (612 / 613), the VIP level of the map (415), moving allowed (650), no store (690), the equipment of
// the map (649) and PK CanTeleportByMarry (691)
BOOL CGMMng::CheckTraceMarryCondition(LPOBJ lpObj, LPOBJ lpTargetObj)
{
	if (lpObj->Type != OBJ_USER || lpTargetObj->Type != OBJ_USER)
	{
		return FALSE;
	}

	// dump 1404210D6 / 14054C720: not from the Last Man Standing once the registration closed
	if (g_LastManStanding.IsRegistered(lpObj->m_Index) == true && g_LastManStanding.IsOnEventMap(lpObj->m_Index) == true &&
		g_LastManStanding.GetUserState(lpObj->m_Index) != LMS_STATE_REG_OPEN)
	{
		return FALSE;
	}

	int iMinLevel = gMoveCommand.GetMoveLevel(lpTargetObj->MapNumber, lpTargetObj->X, lpTargetObj->Y);
	int iMaxLevel = gMoveCommand.GetMoveMaxLevel(lpTargetObj->MapNumber, lpTargetObj->X, lpTargetObj->Y);
	int bCheckMainToMove = gMoveCommand.CheckMainToMove(lpObj);
	int bCheckInterfaceToMove = gMoveCommand.CheckInterfaceToMove(lpObj);
	int bCheckEquipmentToMove = gMoveCommand.CheckEquipmentToMove(lpObj, lpTargetObj->MapNumber, false);	// own text 649 below
	bool bCheckPk = g_ConfigRead.pk.CanTeleportByMarry(lpObj->m_PK_Level);
	int iVipLevel = g_MapAttr.CheckVIP(lpTargetObj->MapNumber);
	int iMap = lpTargetObj->MapNumber;

	// dump 1404211C6: event maps, siege, Crywolf, battle zones, Kalima, Kanturu boss, the arca war, Chaos Castle Survival,
	// Boss Battle and the Ferea / Nixies Lake boss zones
	if ((iMap >= MAP_INDEX_BLOODCASTLE1 && iMap <= MAP_INDEX_BLOODCASTLE7) || DS_MAP_RANGE(iMap) ||
		(iMap >= MAP_INDEX_CHAOSCASTLE1 && iMap <= MAP_INDEX_CHAOSCASTLE6) || iMap == MAP_INDEX_CHAOSCASTLE7 ||
		(iMap >= MAP_INDEX_ILLUSIONTEMPLE1 && iMap <= MAP_INDEX_ILLUSIONTEMPLE5) || ITL_MAP_RANGE(iMap) || DG_MAP_RANGE(iMap) ||
		CRYWOLF_MAP_RANGE(iMap) || iMap == MAP_INDEX_CASTLESIEGE || iMap == MAP_INDEX_CASTLEHUNTZONE || g_GensSystem.IsMapBattleZone(iMap) ||
		iMap == MAP_INDEX_KALIMA7 || iMap == MAP_INDEX_KANTURU_BOSS || iMap == MAP_INDEX_DEBENTER_ARCA_WAR || iMap == MAP_INDEX_CHAOSCASTLE_SURVIVAL ||
		(iMap >= MAP_INDEX_KALIMA1 && iMap <= MAP_INDEX_KALIMA6) || iMap == MAP_INDEX_BOSS_BATTLE ||
		(iMap == MAP_INDEX_FEREA && g_FereaBossZone.IsUserFereaBossBattles(lpTargetObj->X, lpTargetObj->Y) == true) ||
		(iMap == MAP_INDEX_NIXIES_LAKE && g_NixiesLakeBossZone.IsBossZone(lpTargetObj->X, lpTargetObj->Y) == true))
	{
		MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID,650));
		return FALSE;
	}

	if (IsInstanceSystemServer() == TRUE && (IsLabyrinthInstanceMap(iMap) == true || Is4thQuestInstanceMap(iMap) == true ||
		IsGaionInstanceMap(iMap) == true))	// dump 140421319
	{
		MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID,650));
		return FALSE;
	}

	if (iMinLevel < 0)
	{
		MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID,648));
		return FALSE;
	}

	int iLevel = lpObj->Level + (g_ConfigRead.calc.NotAddMasterLevelToLevel == true ? 0 : lpObj->m_PlayerData->MasterLevel);

	if (iLevel < iMinLevel)
	{
		MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID,612), iMinLevel);
		return FALSE;
	}

	if (iMaxLevel > 0 && iLevel > iMaxLevel)
	{
		MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID,613), iMaxLevel);
		return FALSE;
	}

	if (iVipLevel > g_VipSystem.GetVipLevel(lpObj->m_PlayerData->VipType))
	{
		MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID,415));
		return FALSE;
	}

	if (bCheckMainToMove == FALSE)
	{
		MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID,650));
		return FALSE;
	}

	if (bCheckInterfaceToMove == FALSE)
	{
		MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID,690));
		return FALSE;
	}

	if (bCheckEquipmentToMove == FALSE)
	{
		MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID,649));
		return FALSE;
	}

	if (bCheckPk == false)
	{
		MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID,691));
		return FALSE;
	}

	return TRUE;
}

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

