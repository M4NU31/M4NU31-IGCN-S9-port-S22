//////////////////////////////////////////////////////////////////////
// LimitedUseCommand.cpp
#include "stdafx.h"
#include "LimitedUseCommand.h"
#include "user.h"
#include "protocol.h"
#include "ProtocolCodes.h"
#include "DSProtocol.h"
#include "TLog.h"
#include "configread.h"
#include "GameMain.h"
#include "winutil.h"
#include "giocp.h"
#include "Lang.h"
#include "GremoryCase.h"
#include "PeriodItemEx.h"
#include "VipSys.h"
#include "NoticeSystem.h"
#include "PentagramSystem.h"
#include "BloodCastle.h"
#include "ChaosCastle.h"
#include "DevilSquare.h"
#include "IllusionTempleEvent_Renewal.h"
#include "GodOfDarkness.h"
#include "NixiesLake.h"
#include "Kanturu.h"
#include "EventManagement.h"
#include "MonsterRegenSystem.h"
#include "Raklion.h"
#include "IceWindValley.h"
#include "Ferea.h"

CLimitedUseCommand g_LimitedUseCommand;

static void LimitedCmdReadRGB(const char * szValue, BYTE * btRGB)
{
	int iRGB[3] = { 255, 255, 255 };

	sscanf_s(szValue, "%d;%d;%d", &iRGB[0], &iRGB[1], &iRGB[2]);

	for (int i = 0; i < 3; i++)
	{
		btRGB[i] = (BYTE)iRGB[i];
	}
}

CLimitedUseCommand::CLimitedUseCommand()
{
	this->m_bLoad = false;
}

CLimitedUseCommand::~CLimitedUseCommand()
{
}

void CLimitedUseCommand::Load(LPSTR szFile)
{
	this->m_bLoad = false;
	this->m_vtCommand.clear();
	this->m_vtEventLine.clear();

	for (int i = 0; i < MAX_LIMITED_CMD_EVENT_STRING; i++)
	{
		this->m_strEventString[i].clear();
	}

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("Error loading %s file (%s)", szFile, res.description());
		return;
	}

	pugi::xml_node main = file.child("LimitedUseCommand");
	pugi::xml_node eventinfo = main.child("EventInfoCommandData");

	for (pugi::xml_node line = eventinfo.child("Lines").child("Line"); line; line = line.next_sibling("Line"))
	{
		LIMITED_CMD_EVENT_LINE Line;

		Line.iEventKind = line.attribute("EventKind").as_int(-1);
		Line.iEventType = line.attribute("EventType").as_int(0);
		Line.bEnable = line.attribute("Enable").as_bool(false);
		Line.strTag = line.attribute("Tag").as_string("");

		this->m_vtEventLine.push_back(Line);
	}

	for (pugi::xml_node str = eventinfo.child("Strings").child("String"); str; str = str.next_sibling("String"))
	{
		int iId = str.attribute("Id").as_int(-1);

		if (iId >= 0 && iId < MAX_LIMITED_CMD_EVENT_STRING)
		{
			this->m_strEventString[iId] = str.attribute("Text").as_string("");
		}
	}

	for (pugi::xml_node cmd = main.child("Command"); cmd; cmd = cmd.next_sibling("Command"))
	{
		LIMITED_CMD_DATA Cmd;

		Cmd.iId = cmd.attribute("Id").as_int(-1);
		Cmd.strTag = cmd.attribute("Tag").as_string("");
		Cmd.iSpecialFunction = cmd.attribute("SpecialFunction").as_int(0);
		Cmd.iUseCount = cmd.attribute("UseCount").as_int(0);
		Cmd.btUseCountLimitType = cmd.attribute("UseCountLimitType").as_int(1);
		Cmd.strSuccessMessage = cmd.attribute("SuccessMessage").as_string("");
		LimitedCmdReadRGB(cmd.attribute("SuccessMessageRGB").as_string("255;255;255"), Cmd.btSuccessRGB);
		Cmd.strFailMessage = cmd.attribute("FailMessage").as_string("");
		LimitedCmdReadRGB(cmd.attribute("FailMessageRGB").as_string("255;255;255"), Cmd.btFailRGB);
		Cmd.bFireworks = cmd.attribute("FireworksOnSuccess").as_bool(false);
		Cmd.iMinReset = cmd.attribute("MinReset").as_int(-1);
		Cmd.iMinLevel = cmd.attribute("MinLevel").as_int(0);
		Cmd.iMaxLevel = cmd.attribute("MaxLevel").as_int(65535);
		Cmd.iMinVipType = g_VipSystem.GetVipLevel(cmd.attribute("MinVipType").as_int(0));	// the virtualized loader 1403497B0 calls 1404B6630: -1 = any user
		Cmd.iCoinType = cmd.attribute("CoinType").as_int(0);
		Cmd.iCoinValue = cmd.attribute("CoinValue").as_int(0);
		Cmd.iZen = cmd.child("Reward").attribute("Zen").as_int(0);
		Cmd.iRuud = cmd.child("Reward").attribute("Ruud").as_int(0);

		for (pugi::xml_node item = cmd.child("RewardItems").child("Item"); item; item = item.next_sibling("Item"))
		{
			LIMITED_CMD_ITEM Item;

			memset(Item.btHex, 0xFF, sizeof(Item.btHex));
			Item.bUseHex = item.attribute("UseHex").as_bool(false);
			Item.iItemType = ITEMGET(item.attribute("ItemCat").as_int(0), item.attribute("ItemIndex").as_int(0));
			Item.btLevel = item.attribute("Level").as_int(0);
			Item.iExpireMinutes = item.attribute("ExpireMinutes").as_int(0);
			Item.bIsPeriod = item.attribute("IsPeriod").as_bool(false);

			if (Item.bUseHex == true)
			{
				const char * szHex = item.attribute("Hex").as_string("");
				int iLen = strlen(szHex);

				for (int i = 0; i < (int)sizeof(Item.btHex) && i * 2 < iLen; i++)
				{
					char szByte[3] = { szHex[i * 2], (i * 2 + 1 < iLen) ? szHex[i * 2 + 1] : '0', 0 };
					Item.btHex[i] = (BYTE)strtoul(szByte, NULL, 16);
				}
			}

			Cmd.vtItem.push_back(Item);
		}

		for (pugi::xml_node buff = cmd.child("RewardBuffs").child("Buff"); buff; buff = buff.next_sibling("Buff"))
		{
			LIMITED_CMD_BUFF Buff;

			Buff.wItemType = ITEMGET(buff.attribute("ItemCat").as_int(0), buff.attribute("ItemIndex").as_int(0));
			Buff.iExpireMinutes = buff.attribute("ExpireMinutes").as_int(0);
			Buff.bIsPeriod = buff.attribute("IsPeriod").as_bool(false);

			Cmd.vtBuff.push_back(Buff);
		}

		this->m_vtCommand.push_back(Cmd);
	}

	this->m_bLoad = true;
	g_Log.Add("[LimitedUseCommand] Loaded %d commands", this->m_vtCommand.size());
}

LIMITED_CMD_DATA * CLimitedUseCommand::GetCommand(int iId)
{
	for (std::vector<LIMITED_CMD_DATA>::iterator It = this->m_vtCommand.begin(); It != this->m_vtCommand.end(); It++)
	{
		if (It->iId == iId)
		{
			return &(*It);
		}
	}

	return NULL;
}

// dump 14034A910: the whole chat line must be the tag of a command
bool CLimitedUseCommand::CheckCommand(int aIndex, LPSTR szCmd)
{
	if (this->m_bLoad == false || this->m_vtCommand.empty() == true)
	{
		return false;
	}

	LIMITED_CMD_DATA * lpCmd = NULL;

	for (std::vector<LIMITED_CMD_DATA>::iterator It = this->m_vtCommand.begin(); It != this->m_vtCommand.end(); It++)
	{
		if (It->strTag.compare(szCmd) == 0)
		{
			lpCmd = &(*It);
			break;
		}
	}

	if (lpCmd == NULL)
	{
		return false;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpCmd->iMinReset >= 0 && lpObj->m_PlayerData->m_iResets < lpCmd->iMinReset)
	{
		return true;
	}

	// dump 14034AA02..14034AA25: a MinVipType of 0 or more needs the VIP type of the user (1404B65F0, -1 without a type of the file)
	if (lpCmd->iMinVipType >= 0 && g_VipSystem.GetVipLevel(lpObj->m_PlayerData->VipType) < lpCmd->iMinVipType)
	{
		return true;
	}

	int iLevel = lpObj->Level + lpObj->m_PlayerData->MasterLevel;

	if (iLevel < lpCmd->iMinLevel || iLevel > lpCmd->iMaxLevel)
	{
		return true;
	}

	if (lpCmd->iUseCount <= 0)
	{
		this->TryReward(aIndex, 0, lpCmd->iId);
	}
	else
	{
		this->GDReqUseCount(lpObj, lpCmd);
	}

	return true;
}

void CLimitedUseCommand::GDReqUseCount(OBJECTSTRUCT * lpObj, LIMITED_CMD_DATA * lpCmd)
{
	SDHP_REQ_LIMITED_CMD_COUNT pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xC3, 0x40, sizeof(pMsg));
	pMsg.aIndex = lpObj->m_Index;
	pMsg.iCommandId = lpCmd->iId;
	pMsg.iCharacterId = lpObj->m_PlayerData->m_iCharacterDbNumber;
	pMsg.iAccountId = lpObj->DBNumber;
	pMsg.iLimitType = lpCmd->btUseCountLimitType;

	wsDataCli.DataSend((char *)&pMsg, sizeof(pMsg));
}

void CLimitedUseCommand::GDReqUseCountAdd(OBJECTSTRUCT * lpObj, int iCommandId)
{
	SDHP_REQ_LIMITED_CMD_COUNT pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xC3, 0x41, sizeof(pMsg));
	pMsg.iCommandId = iCommandId;
	pMsg.iCharacterId = lpObj->m_PlayerData->m_iCharacterDbNumber;
	pMsg.iAccountId = lpObj->DBNumber;

	wsDataCli.DataSend((char *)&pMsg, sizeof(pMsg));
}

void CLimitedUseCommand::DGAnsUseCount(SDHP_ANS_LIMITED_CMD_COUNT * lpMsg)
{
	if (ObjectMaxRange(lpMsg->aIndex) == false || gObjIsConnected(lpMsg->aIndex) == FALSE)
	{
		return;
	}

	this->TryReward(lpMsg->aIndex, lpMsg->iUseCount, lpMsg->iCommandId);
}

// dump CLimitedUseCommand::TryReward: coin, Gremory Case items, buffs, Zen, Ruud and fireworks, then the use is counted
bool CLimitedUseCommand::TryReward(int aIndex, int iUsedCount, int iCommandId)
{
	LIMITED_CMD_DATA * lpCmd = this->GetCommand(iCommandId);

	if (lpCmd == NULL)
	{
		return false;
	}

	LPOBJ lpObj = &gObj[aIndex];
	char szMsg[256];

	memset(szMsg, 0, sizeof(szMsg));

	if (iUsedCount > 0 && iUsedCount >= lpCmd->iUseCount)
	{
		strncpy_s(szMsg, lpCmd->strFailMessage.c_str(), _TRUNCATE);
		g_NoticeSystem.SendColorNotice(aIndex, szMsg, lpCmd->btFailRGB);
		return false;
	}

	if (lpCmd->iCoinValue > 0)
	{
		if ((lpCmd->iCoinType == 1 && lpObj->m_PlayerData->m_WCoinC < lpCmd->iCoinValue) ||
			(lpCmd->iCoinType == 2 && lpObj->m_PlayerData->m_GoblinPoint < lpCmd->iCoinValue))
		{
			return false;
		}
	}

	if (lpCmd->vtItem.empty() == false && this->GiveItems(lpObj, lpCmd) == false)
	{
		return false;
	}

	if (lpCmd->iCoinValue > 0)
	{
		if (lpCmd->iCoinType == 1)
		{
			lpObj->m_PlayerData->m_WCoinC -= lpCmd->iCoinValue;
			GDReqInGameShopPointAdd(aIndex, 0, 0.0f - (float)lpCmd->iCoinValue);
		}
		else if (lpCmd->iCoinType == 2)
		{
			lpObj->m_PlayerData->m_GoblinPoint -= lpCmd->iCoinValue;
			GDReqInGameShopPointAdd(aIndex, 1, 0.0f - (float)lpCmd->iCoinValue);
		}
	}

	strncpy_s(szMsg, lpCmd->strSuccessMessage.c_str(), _TRUNCATE);
	g_NoticeSystem.SendColorNotice(aIndex, szMsg, lpCmd->btSuccessRGB);

	for (std::vector<LIMITED_CMD_BUFF>::iterator It = lpCmd->vtBuff.begin(); It != lpCmd->vtBuff.end(); It++)	// dump 14034B3A0
	{
		if (It->bIsPeriod == true)
		{
			g_PeriodItemEx.SetPeriodItemInfo(lpObj, It->wItemType, 0, It->iExpireMinutes * 60);
		}
	}

	if (lpCmd->iZen > 0)
	{
		INT64 i64Money = (INT64)lpObj->m_PlayerData->Money + lpCmd->iZen;
		lpObj->m_PlayerData->Money = (i64Money > 2000000000) ? 2000000000 : (int)i64Money;
		GSProtocol.GCMoneySend(aIndex, lpObj->m_PlayerData->Money);
	}

	if (lpCmd->iRuud > 0)
	{
		INT64 i64Ruud = (INT64)lpObj->m_PlayerData->Ruud + lpCmd->iRuud;
		lpObj->m_PlayerData->Ruud = (i64Ruud > 2000000000) ? 2000000000 : (int)i64Ruud;
		GSProtocol.GCSendRuud(aIndex, lpObj->m_PlayerData->Ruud, lpCmd->iRuud, true);
	}

	if (lpCmd->bFireworks == true)
	{
		PMSG_SERVERCMD ServerCmd;

		PHeadSubSetB((LPBYTE)&ServerCmd, S2C_CHARACTER, S2C_CHARACTER_SERVER_CMD, sizeof(ServerCmd));
		ServerCmd.CmdType = 0;
		ServerCmd.X = lpObj->X;
		ServerCmd.Y = lpObj->Y;

		GSProtocol.MsgSendV2(lpObj, (LPBYTE)&ServerCmd, sizeof(ServerCmd));
		IOCP.DataSend(aIndex, (LPBYTE)&ServerCmd, sizeof(ServerCmd));
	}

	if (lpCmd->iUseCount > 0)
	{
		this->GDReqUseCountAdd(lpObj, iCommandId);
	}

	if (lpCmd->iSpecialFunction == LIMITED_CMD_SPECIAL_EVENT_INFO)
	{
		this->GDReqEventInfo(aIndex);
	}

	return true;
}

// dump 14034AAC0: the items go to the character storage of the Gremory Case
bool CLimitedUseCommand::GiveItems(OBJECTSTRUCT * lpObj, LIMITED_CMD_DATA * lpCmd)
{
	if (lpObj->m_PlayerData->m_bGremoryCaseDBInfo == false)
	{
		g_Log.Add("[LimitedUseCommand] [%s][%s] Offer Add Request Failed : GremoryCase not loaded", lpObj->AccountID, lpObj->Name);
		GSProtocol.GCServerMsgStringSend("Gremory Case is not available, restart GameClient", lpObj->m_Index, 1);
		return false;
	}

	for (std::vector<LIMITED_CMD_ITEM>::iterator It = lpCmd->vtItem.begin(); It != lpCmd->vtItem.end(); It++)
	{
		// the receive time is the one of the GM reward (dump 14034AD37 / 14034B13E: 14043A280 with 100) and every item takes
		// ExpireMinutes as its item period, IsPeriod or not; the DataServer keeps the item expire date (receive date + period)
		// and the period counts again from the Gremory Case receive (DGAnsReceiveItem, dump 140436D03)
		DWORD dwRecvDuration = g_GremoryCase.GetRewardExpiryTime(GC_REWARD_GM_REWARD);
		DWORD dwItemDuration = (DWORD)It->iExpireMinutes * 60;
		int iItemType;
		BYTE btLevel;

		if (It->bUseHex == true)
		{
			CItem Item;

			if (DbItemByteToItem(It->btHex, &Item, lpObj) == false || Item.IsItem() == FALSE)	// dump 14034AC1B: the owner of the 380 log
			{
				g_Log.AddC(TColor::Red, "[%s][%s] Reward Item Error! CItem = NULL", lpObj->AccountID, lpObj->Name);
				return false;
			}

			iItemType = Item.m_Type;
			btLevel = Item.m_Level;

			// dump 14034ADC4: the item of the DB bytes with all its options
			g_GremoryCase.GDReqInsertItem(lpObj->m_Index, GC_STORAGE_CHARACTER, GC_REWARD_EVENT_ITEMS, Item.m_Type, Item.m_Level, (BYTE)Item.m_Durability,
				Item.m_Option1, Item.m_Option2, Item.m_Option3, Item.m_SetOption, Item.m_ItemOptionEx, Item.m_JewelOfHarmonyOption, Item.m_NewOption,
				Item.m_BonusSocketOption, Item.m_SocketOption, Item.m_ExtOption, dwRecvDuration, dwItemDuration, 0);
		}
		else
		{
			BYTE SocketOption[5] = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };
			BYTE btBonusSocketOption = 0xFF;
			BYTE OptSlot[3] = { 0xFF, 0xFF, 0xFF };

			iItemType = It->iItemType;
			btLevel = It->btLevel;

			if (g_PentagramSystem.IsKindPentagram(iItemType) == true || g_PentagramSystem.IsPentagramJewel(iItemType) == true)	// dump 14034AF55
			{
				btBonusSocketOption = (rand() % 5 + 1) | 0x10;	// random element
				SocketOption[0] = 0x01;	// dump 14034AFB1
			}

			// dump 14034B1AC: type and level only, the durability comes when the item is received (CGremoryCase::MakeItem)
			g_GremoryCase.GDReqInsertItem(lpObj->m_Index, GC_STORAGE_CHARACTER, GC_REWARD_EVENT_ITEMS, iItemType, btLevel, 0, 0, 0, 0, 0, 0, 0, 0,
				btBonusSocketOption, SocketOption, OptSlot, dwRecvDuration, dwItemDuration, 0);
		}

		g_Log.Add("[LimitedUseCommand] [%s][%s] Offer Add Item %d (%s) Level %d Period %d", lpObj->AccountID, lpObj->Name, iItemType,
			ItemAttribute[iItemType].Name, btLevel, dwItemDuration);
	}

	return true;
}

// FA:20 type 5 (dump 140622C96..140622CA6): behind the IGC license feature 14 (1402B2070, always on in the port) the event times are
// asked like SpecialFunction 1 (14034B720 -> 14034B8B0), whether the LimitedUseCommand plugin is loaded or not
void CLimitedUseCommand::CGReqEventInfo(int aIndex)
{
	this->GDReqEventInfo(aIndex);
}

void CLimitedUseCommand::GDReqEventInfo(int aIndex)
{
	SDHP_REQ_EVENT_INFO pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xC3, 0x20, sizeof(pMsg));
	pMsg.aIndex = aIndex;

	wsDataCli.DataSend((char *)&pMsg, sizeof(pMsg));
}

// dump 1403CD7D0: the market server answers the remaining times of its events. Blood Castle is the remaining msec of bridge 0 / 1000
// (sub_1402F48D0), not the minutes of GetRemainTime. The dump has no server type check here: the DataServer only relays C3:20 to the
// market server (kind 3), so the local check does not change the result
void CLimitedUseCommand::DGReqEventInfo(SDHP_REQ_EVENT_INFO * lpMsg)
{
	if (g_ConfigRead.server.GetServerType() != SERVER_MARKET)
	{
		return;
	}

	SDHP_EVENT_INFO_REMAIN pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xC3, 0x21, sizeof(pMsg));
	pMsg.iServerCode = lpMsg->iServerCode;
	pMsg.aIndex = lpMsg->aIndex;
	pMsg.iBloodCastle = g_BloodCastle.GetRemainSec(0);
	pMsg.iChaosCastle = g_ChaosCastle.GetRemainTime(0);
	pMsg.iDevilSquare = g_DevilSquare.GetRemainTime();
	pMsg.iIllusionTemple = g_IT_Event.GetRemainTime();

	wsDataCli.DataSend((char *)&pMsg, sizeof(pMsg));
}

void CLimitedUseCommand::SendEventMessage(int aIndex, BYTE btType, LPSTR szMsg)
{
	PMSG_POST_DATA pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xFA, 0x10, sizeof(pMsg));
	pMsg.btType = btType;
	memcpy(pMsg.btColorRGB, g_ConfigRead.data.common.btEventTimerMessageRGB, 3);	// dump 14034B9BD: [EventTimerCMD] colors
	strncpy_s(pMsg.szTag, Lang.GetText(gObj[aIndex].m_iLangID,433), _TRUNCATE);	// dump 14034B920
	strncpy_s(pMsg.szMessage, szMsg, _TRUNCATE);

	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// dump 1406A5590: minutes to the regen of a monster of the class, 0 alive, -1 none on the server
// S22 IGC.GameServer_R_dump.exe sub_1406A5590: signed QWORD remaining milliseconds, minutes and nonnegative clamp before the DWORD return.
// S22 sub_1406A5590 uses14135CFE8: include summon slots up to the exclusive first-user index (140430CC0/CC8,1405D02E4).
static int GetMonsterRegenRemain(int iClass)
{
	for (int n = 0; n < g_ConfigRead.server.GetObjectStartUserIndex(); n++)
	{
		LPOBJ lpMonster = &gObj[n];

		if (lpMonster->Type != OBJ_MONSTER || lpMonster->Class != iClass)
		{
			continue;
		}

		if (lpMonster->Live == TRUE)
		{
			return 0;
		}

		INT64 i64Remain = (INT64)(lpMonster->RegenTime + lpMonster->MaxRegenTime - GetTickCount64()) / 60000;

		return (i64Remain < 0) ? 0 : (int)i64Remain;
	}

	return -1;
}

// dump 14034B920: a line per enabled event: minutes left, "live" (0) or days left (-1)
void CLimitedUseCommand::DGAnsEventInfo(SDHP_EVENT_INFO_REMAIN * lpMsg)
{
	int aIndex = lpMsg->aIndex;

	if (ObjectMaxRange(aIndex) == false || gObjIsConnected(aIndex) == FALSE)
	{
		g_Log.Add("ERROR %s %d", __FILE__, __LINE__);
		return;
	}

	for (std::vector<LIMITED_CMD_EVENT_LINE>::iterator It = this->m_vtEventLine.begin(); It != this->m_vtEventLine.end(); It++)
	{
		if (It->bEnable == false)
		{
			continue;
		}

		int iRemain = 0;

		switch (It->iEventKind)
		{
			case LIMITED_CMD_EVENT_BLOOD_CASTLE:
				iRemain = lpMsg->iBloodCastle / 60;
				break;
			case LIMITED_CMD_EVENT_DEVIL_SQUARE:
				iRemain = lpMsg->iDevilSquare;
				break;
			case LIMITED_CMD_EVENT_CHAOS_CASTLE:
				iRemain = lpMsg->iChaosCastle;
				break;
			case LIMITED_CMD_EVENT_ILLUSION_TEMPLE:
				iRemain = lpMsg->iIllusionTemple;
				break;
			case LIMITED_CMD_EVENT_DOPPELGANGER:
				iRemain = lpMsg->iDoppelganger;
				break;
			case LIMITED_CMD_EVENT_GOD_OF_DARKNESS:
				iRemain = max(g_GodOfDarkness.GetRegenRemainTime(), 0) / 60000;
				break;
			case LIMITED_CMD_EVENT_LORD_SILVESTER:
				iRemain = GetMonsterRegenRemain(673);
				break;
			case LIMITED_CMD_EVENT_CORE_MAGRIFFY:
				iRemain = GetMonsterRegenRemain(716);
				break;
			case LIMITED_CMD_EVENT_NIX:
				iRemain = g_NixiesLakeBossZone.GetBossRegenRemainTime() / 60;
				break;
			case LIMITED_CMD_EVENT_KANTURU:
				iRemain = (g_Kanturu.GetKanturuState() == KANTURU_STATE_BATTLE_STANTBY) ? g_Kanturu.GetRemainTime() / 60 : 0;
				break;
			case LIMITED_CMD_EVENT_GOLDEN_DRAGON:	// dump 14034BD80: the three use the Golden Dragon time
			case LIMITED_CMD_EVENT_RED_DRAGON:
			case LIMITED_CMD_EVENT_WHITE_WIZARD:
				iRemain = g_EventManager.GetInvasionRemainMinutes();
				break;
			case LIMITED_CMD_EVENT_MEDUSA:
				iRemain = g_MonsterRegenSystem.GetRegenRemainMinutes(561);
				break;
			case LIMITED_CMD_EVENT_SELUPAN:
				iRemain = (g_Raklion.GetRaklionState() == RAKLION_STATE_NOTIFY_4 || g_Raklion.GetRaklionState() == RAKLION_STATE_END) ?
					max(g_Raklion.GetBosszoneOpenRemainTime(), 0) / 60 : 0;
				break;
			case LIMITED_CMD_EVENT_ICE_WIND_VALLEY:
				{
					int iDays = 0;
					iRemain = g_IceWindValley.GetRemainMinutes(iDays);

					if (iRemain == -1)	// dump 14034B920: string 3 with the days
					{
						char szMsg[256];
						sprintf_s(szMsg, this->m_strEventString[3].c_str(), It->strTag.c_str(), iDays);
						this->SendEventMessage(aIndex, 2, szMsg);
						continue;
					}
				}
				break;
			case LIMITED_CMD_EVENT_LORD_OF_FEREA:	// dump 14034BDFE: next crystal ball of the Ferea boss zone
				iRemain = g_FereaBossZone.GetCrystalBallRegenRemainMinutes();
				break;
			default:
				continue;
		}

		if (iRemain < 0)	// no such monster on the server
		{
			continue;
		}

		char szMsg[256];

		memset(szMsg, 0, sizeof(szMsg));

		if (iRemain == 0)
		{
			sprintf_s(szMsg, this->m_strEventString[1].c_str(), It->strTag.c_str());
			strcat_s(szMsg, " ");
			strcat_s(szMsg, this->m_strEventString[2].c_str());
			this->SendEventMessage(aIndex, 4, szMsg);
		}
		else
		{
			sprintf_s(szMsg, this->m_strEventString[0].c_str(), It->strTag.c_str(), iRemain);
			this->SendEventMessage(aIndex, 2, szMsg);
		}
	}

	g_Log.Add("[%s][%s] BC Remain: %d CC Remain: %d, DS Remain: %d", gObj[aIndex].AccountID, gObj[aIndex].Name,
		lpMsg->iBloodCastle, lpMsg->iChaosCastle, lpMsg->iDevilSquare);
}
