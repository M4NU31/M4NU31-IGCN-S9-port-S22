//////////////////////////////////////////////////////////////////////
// MoveCommand.cpp
//GameServer 1.00.77 JPN - Completed
//GameServer 1.00.90 JPN - Completed
#include "stdafx.h"
#include "DSProtocol.h"
#include "MoveCommand.h"
#include "DevilSquare.h"
#include "KalimaGate.h"
#include "ChaosCastle.h"
#include "CastleSiegeSync.h"
#include "IllusionTempleEvent_Renewal.h"
#include "IllusionTempleLeagueEvent.h"
#include "RaklionBattleUserMng.h"
#include "TLog.h"
#include "GensSystem.h"
#include "Gate.h"
#include "Gamemain.h"
#include "configread.h"
#include "winutil.h"
#include "MapPenalty.h"
#include "VipSys.h"
#include "BuffEffectSlot.h"
#include "LastManStanding.h"
#include "Ferea.h"
#include "NixiesLake.h"

CMoveCommand gMoveCommand;

CMoveCommand::CMoveCommand()
{
	return;
}

CMoveCommand::~CMoveCommand()
{
	return;
}

void CMoveCommand::Init()
{
	memset(this->m_MoveCommandData, 0, sizeof(this->m_MoveCommandData));
	for (int i =0;i<MAX_MOVE_COMMAND;i++)
	{
		this->m_MoveCommandData[i].Index = -1;
		this->m_MoveCommandData[i].MonsterClassification = -1;
	}

	this->m_iEventNotifyMoveCost = 20000;
	this->m_bLorenWarpRestriction = true;
}

int CMoveCommand::Load(char* filename)
{
	this->Init();

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(filename);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("%s File Load Error (%s)", filename, res.description());
		return 0;
	}

	int counter=0;
	pugi::xml_node warpsettings = file.child("WarpSettings");
	// S22 (dump 14054C110 / 14054C139). EventNotifyMoveCost is used by MoveEventSquare; LorenWarpRestriction (+0x116CC) is used by CMoveCommand::Move (14054CB69)
	this->m_iEventNotifyMoveCost = warpsettings.attribute("EventNotifyMoveCost").as_int(20000);
	this->m_bLorenWarpRestriction = warpsettings.attribute("LorenWarpRestriction").as_bool(true);

	for (pugi::xml_node warp = warpsettings.child("Warp"); warp; warp = warp.next_sibling())
	{
		this->m_MoveCommandData[counter].Index = warp.attribute("Index").as_int();
		strcpy(this->m_MoveCommandData[counter].Name, warp.attribute("ServerName").as_string());
		strcpy(this->m_MoveCommandData[counter].EngName, warp.attribute("ClientName").as_string());
		this->m_MoveCommandData[counter].NeedLevel = warp.attribute("MinLevel").as_int();
		this->m_MoveCommandData[counter].MaxLevel = warp.attribute("MaxLevel").as_int();
		this->m_MoveCommandData[counter].NeedZen = warp.attribute("ReqMoney").as_int();
		this->m_MoveCommandData[counter].GateNumber = warp.attribute("GateNumber").as_int();
		// S22 (dump 14054C299..14054C35B). ReqVipLevel is checked by CMoveCommand::Move (dump 14054CCC9, Lang 636).
		// DifficultyOrder / AlphabetOrder have no native GameServer reader: besides this loader, no dump code reads record
		// +0x218 / +0x21C (CMoveCommand 14054BB20..14054D3C0, CGReqMapMove 1405F6560, NewPVP 140559E10 / 14055A190, the
		// warp monster list 14054D1F0). They only reach the Lua WarpData usertype (names 1409D0EE0 / 1409D0EF0 next to
		// "WarpData" 1409D0F38, onMapMoveRequest 1405F6900); MoveReq.xml documents them as warp list orders of the game client
		this->m_MoveCommandData[counter].ReqVipLevel = g_VipSystem.GetVipLevel(warp.attribute("ReqVipLevel").as_int(-1));
		this->m_MoveCommandData[counter].DifficultyOrder = warp.attribute("DifficultyOrder").as_int();
		this->m_MoveCommandData[counter].AlphabetOrder = warp.attribute("AlphabetOrder").as_int();
		this->m_MoveCommandData[counter].MonsterClassification = warp.attribute("MonsterClassification").as_int();

		counter++;

		if (counter >= MAX_MOVE_COMMAND)
		{
			g_Log.MsgBox("Warp List Limit Reached (%d)", MAX_MOVE_COMMAND);
			break;
		}
	}
	
	return TRUE;
}

// dump 14054D1F0 (JGGetCharacterInfo 1403B52A4): C2 59:06, the boss monster of every warp with a MonsterClassification for the
// warp window. Header +5 is an uninitialized stack byte in the dump (sent 0 here), +6 the count
#pragma pack (1)
struct PMSG_WARP_MONSTER_INFO
{
	int iWarpIndex;	// +0 MoveReq Index
	int iMonsterClass;	// +4 MonsterClassification
	int iHP;	// +8 (int)HP of the monster attribute (double +0x50)
	WORD wDamageMax;	// +12 (attribute +0x60)
	WORD wDefense;	// +14 (attribute +0x64)
	WORD wPentagramDamageMax;	// +16 (attribute +0xAC)
	WORD wPentagramDefense;	// +18 (attribute +0xA4)
	int iPenaltyLevel;	// +20 MapPenalty level of the map of the warp gate (1400BF200 / gate map 140405170)
	WORD wZero;	// +24 (always 0)
	WORD wDamageCorrection;	// +26 (attribute +0xDC)
};
static_assert(sizeof(PMSG_WARP_MONSTER_INFO) == 28, "PMSG_WARP_MONSTER_INFO must be 28 bytes");

struct PMSG_WARP_MONSTER_INFO_COUNT
{
	PWMSG_HEAD2 h;	// C2:59:06
	BYTE btUnk;	// +5
	WORD wCount;	// +6
};
static_assert(sizeof(PMSG_WARP_MONSTER_INFO_COUNT) == 8, "PMSG_WARP_MONSTER_INFO_COUNT must be 8 bytes");
#pragma pack ()

void CMoveCommand::GCSendWarpMonsterInfo(LPOBJ lpObj)
{
	BYTE SendBuff[sizeof(PMSG_WARP_MONSTER_INFO_COUNT) + sizeof(PMSG_WARP_MONSTER_INFO) * MAX_MOVE_COMMAND];
	PMSG_WARP_MONSTER_INFO_COUNT * lpCount = (PMSG_WARP_MONSTER_INFO_COUNT *)SendBuff;
	int iSize = sizeof(PMSG_WARP_MONSTER_INFO_COUNT);
	int iCount = 0;

	memset(SendBuff, 0, sizeof(SendBuff));

	for (int i = 0; i < MAX_MOVE_COMMAND; i++)
	{
		LPMOVE_COMMAND_DATA lpData = &this->m_MoveCommandData[i];

		if (lpData->Index == -1 || lpData->MonsterClassification == -1)
		{
			continue;
		}

		LPMONSTER_ATTRIBUTE lpAttr = gMAttr.GetAttr(lpData->MonsterClassification);

		if (lpAttr == NULL)
		{
			continue;
		}

		PMSG_WARP_MONSTER_INFO * lpInfo = (PMSG_WARP_MONSTER_INFO *)(SendBuff + iSize);
		lpInfo->iWarpIndex = lpData->Index;
		lpInfo->iMonsterClass = lpData->MonsterClassification;
		lpInfo->iHP = lpAttr->m_Hp;
		lpInfo->wDamageMax = (WORD)lpAttr->m_DamageMax;
		lpInfo->wDefense = (WORD)lpAttr->m_Defense;
		lpInfo->wPentagramDamageMax = (WORD)lpAttr->m_PentagramAttackMax;
		lpInfo->wPentagramDefense = (WORD)lpAttr->m_PentagramDefense;
		lpInfo->iPenaltyLevel = g_MapPenalty.GetPenaltyLevel(gGateC.GetGateMap(lpData->GateNumber));
		lpInfo->wZero = 0;
		lpInfo->wDamageCorrection = (WORD)lpAttr->m_iDamageCorrection;

		iSize += sizeof(PMSG_WARP_MONSTER_INFO);
		iCount++;
	}

	lpCount->h.set(SendBuff, 0x59, 0x06, iSize);
	lpCount->btUnk = 0;
	lpCount->wCount = iCount;

	IOCP.DataSend(lpObj->m_Index, SendBuff, iSize);
}

int CMoveCommand::LoadMoveLevel(char* filename)
{
	memset(this->m_MoveLevel, -1, sizeof(this->m_MoveLevel));

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(filename);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("MoveLevel %s File Load Error (%s)", filename, res.description());
		return 0;
	}

	int counter = 0;
	pugi::xml_node movesettings = file.child("MoveSettings");

	for (pugi::xml_node move = movesettings.child("Move"); move; move = move.next_sibling())
	{
		this->m_MoveLevel[counter].MoveLevel = move.attribute("Level").as_int();
		this->m_MoveLevel[counter].MapNumber = move.attribute("MapNumber").as_int();
		this->m_MoveLevel[counter].X = move.attribute("StartX").as_int();
		this->m_MoveLevel[counter].Y = move.attribute("StartY").as_int();
		this->m_MoveLevel[counter].TX = move.attribute("EndX").as_int();
		this->m_MoveLevel[counter].TY = move.attribute("EndY").as_int();
		this->m_MoveLevel[counter].MaxLevel = move.attribute("MaxLevel").as_int(0);	// S22

		counter++;

		if (counter >= MAX_MOVE_LEVEL)	// dump 14054C634
		{
			g_Log.MsgBox("Moves List Limit Reached (%d)", MAX_MOVE_LEVEL);
			break;
		}
	}

	return TRUE;
}

// dump 14054C680: minimum level of the MoveLevel.xml rectangle (S22 has no lower level by class), -1 when there is none
int CMoveCommand::GetMoveLevel(int mapnumber, int x, int y)
{
	for (int i = 0; i < MAX_MOVE_LEVEL; i++)
	{
		if (this->m_MoveLevel[i].MapNumber == mapnumber && x >= this->m_MoveLevel[i].X && x <= this->m_MoveLevel[i].TX &&
			y >= this->m_MoveLevel[i].Y && y <= this->m_MoveLevel[i].TY)
		{
			return this->m_MoveLevel[i].MoveLevel;
		}
	}

	return -1;
}

// dump 14054C6D0: MaxLevel of the same rectangle, -1 when there is none
int CMoveCommand::GetMoveMaxLevel(int mapnumber, int x, int y)
{
	for (int i = 0; i < MAX_MOVE_LEVEL; i++)
	{
		if (this->m_MoveLevel[i].MapNumber == mapnumber && x >= this->m_MoveLevel[i].X && x <= this->m_MoveLevel[i].TX &&
			y >= this->m_MoveLevel[i].Y && y <= this->m_MoveLevel[i].TY)
		{
			return this->m_MoveLevel[i].MaxLevel;
		}
	}

	return -1;
}

// S22 IGC.GameServer_R_dump.exe sub_14054C720: places a player cannot be moved from (marry trace, party recall, Lord summon)
BOOL CMoveCommand::CheckMainToMove(LPOBJ lpObj)
{
	if ( BC_MAP_RANGE(lpObj->MapNumber) != FALSE )
	{
		return FALSE;
	}

	if ( CC_MAP_RANGE(lpObj->MapNumber) != FALSE )
	{
		return FALSE;
	}

	if (lpObj->MapNumber == MAP_INDEX_CHAOSCASTLE_SURVIVAL)
	{
		return FALSE;
	}

	if ( KALIMA_MAP_RANGE(lpObj->MapNumber) != FALSE )
	{
		return FALSE;
	}

	if ( DS_MAP_RANGE(lpObj->MapNumber) != FALSE )
	{
		return FALSE;
	}

	if (g_ConfigRead.server.GetServerType() != SERVER_CASTLE)
	{
		if (lpObj->MapNumber == MAP_INDEX_KANTURU_BOSS)
		{
			return FALSE;
		}
	}

	if ( ITL_MAP_RANGE(lpObj->MapNumber) != FALSE )
	{
		if (g_IllusionTempleLeagueEvent.CheckRelics(lpObj->m_Index) != FALSE)
		{
			return FALSE;
		}
	}

	if ( IT_MAP_RANGE(lpObj->MapNumber) != FALSE )
	{
		if (g_IT_Event.CheckRelics(lpObj->m_Index) != FALSE)
		{
			return FALSE;
		}
	}

	// S22 IGC.GameServer_R_dump.exe sub_14054C720 (14054C778..14054C79C): the Doppelganger maps (82..90), Devil Square Final (102)
	// and the Tormented Square battles (103..106)
	if (DG_MAP_RANGE(lpObj->MapNumber) != FALSE || lpObj->MapNumber == MAP_INDEX_DEVILSQUARE_FINAL ||
		(lpObj->MapNumber >= MAP_INDEX_TORMENTED_SQUARE_BATTLE1 && lpObj->MapNumber <= MAP_INDEX_TORMENTED_SQUARE_BATTLE4))
	{
		return FALSE;
	}

	// 14054C7EA: a Last Man Standing player inside a room once the event started (RegisterdLMS, 1404FC570, 1404FBF70 >= 2)
	if (lpObj->Type == OBJ_USER && lpObj->m_PlayerData->RegisterdLMS == 1 && g_LastManStanding.IsInRoomArea(lpObj->m_Index) == true &&
		g_LastManStanding.GetUserState(lpObj->m_Index) >= LMS_STATE_START_NOTICE)
	{
		return FALSE;
	}

	// 14054C81F: the Ferea boss battle (1403F7DD0) and the Nixies Lake boss zone (140460CD0)
	if (lpObj->MapNumber == MAP_INDEX_FEREA && g_FereaBossZone.IsUserFereaBossBattles(lpObj->X, lpObj->Y) == true)
	{
		return FALSE;
	}

	if (lpObj->MapNumber == MAP_INDEX_NIXIES_LAKE && g_NixiesLakeBossZone.IsBossZone(lpObj->X, lpObj->Y) == true)
	{
		return FALSE;
	}

	return TRUE;
}

// S22 IGC.GameServer_R_dump.exe sub_14054C890: equipment needed by the target map.
// Atlans (7): Uniria 13,2 / Dinorant 13,3 in the pet slot -> Lang 3, refused.
// Icarus (10) and Red Smoke Icarus (132): allowed with Dinorant 13,3, Dark Horse 13,4 (m_btDarkHorsePos), Fenrir 13,37,
// any wing (ItemKindA 6) or a ring 13,10 / 13,39 / 13,40 / 13,41 in slot 10 or 11; otherwise Lang 665, refused.
// On success with a summoned monster it is killed (GCRecallMonLife 60 + gObjMonsterCallKill), as the dump.
// Local adaptation: the dump always sends its text, and its callers (UseMoveNPC, CheckTraceMarryCondition, SkillRecallParty,
// LordSummon timer) send their own one too, so the player gets two texts and, when an earlier check of the caller fails,
// an equipment text for a condition that was never reported. bSendMessage == false lets those callers keep only their text.
BOOL CMoveCommand::CheckEquipmentToMove(LPOBJ lpObj, int iTargetMapNumber, bool bSendMessage)
{
	if (iTargetMapNumber == MAP_INDEX_ATHLANSE)
	{
		if (lpObj->m_btInvenPetPos != 0 && lpObj->m_wInvenPet != (WORD)-1)
		{
			if (lpObj->pInventory[lpObj->m_btInvenPetPos].m_Type == ITEMGET(13,2) || lpObj->pInventory[lpObj->m_btInvenPetPos].m_Type == ITEMGET(13,3))
			{
				if (bSendMessage == true)
				{
					MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID, 3));
				}

				return FALSE;
			}
		}

		return TRUE;
	}

	if (iTargetMapNumber == MAP_INDEX_ICARUS || iTargetMapNumber == MAP_INDEX_RED_SMOKE_ICARUS)
	{
		WORD wPet = lpObj->pInventory[lpObj->m_btInvenPetPos].m_Type;
		WORD wRing1 = lpObj->pInventory[10].m_Type;
		WORD wRing2 = lpObj->pInventory[11].m_Type;

		bool bAllowed = wPet == ITEMGET(13,3) || lpObj->pInventory[lpObj->m_btDarkHorsePos].m_Type == ITEMGET(13,4) || wPet == ITEMGET(13,37) ||
			GetItemKindA(lpObj->pInventory[7].m_Type) == ITEM_KIND_A_WING ||
			wRing1 == ITEMGET(13,10) || wRing2 == ITEMGET(13,10) ||
			wRing1 == ITEMGET(13,39) || wRing2 == ITEMGET(13,39) ||
			wRing1 == ITEMGET(13,40) || wRing2 == ITEMGET(13,40) ||
			wRing1 == ITEMGET(13,41) || wRing2 == ITEMGET(13,41);

		if (bAllowed == false)
		{
			if (bSendMessage == true)
			{
				MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID, 665));
			}

			return FALSE;
		}

		if (lpObj->m_RecallMon >= 0)
		{
			GSProtocol.GCRecallMonLife(lpObj->m_Index, 60, 0);
			gObjMonsterCallKill(lpObj->m_Index);
		}
	}

	return TRUE;
}

BOOL CMoveCommand::CheckInterfaceToMove(LPOBJ lpObj)
{
	if ( lpObj->m_IfState.use == 1 )
	{
		return FALSE;
	}

	if ( lpObj->m_PlayerData->m_bPStoreOpen == true )
	{
		return FALSE;
	}

	return TRUE;
}

int CMoveCommand::FindIndex(LPSTR mapname)
{
	for ( int i=0;i<MAX_MOVE_COMMAND;i++)
	{
		if ( this->m_MoveCommandData[i].Index == -1 )
		{
			return -1;
		}

		if ( strcmp(mapname, this->m_MoveCommandData[i].Name) == 0 || strcmpi(mapname, this->m_MoveCommandData[i].EngName) == 0  )
		{
			return i;
		}
	}

	return -1;
}

int CMoveCommand::FindIndex(int iMapIndex)
{
	for (int i = 0; i<MAX_MOVE_COMMAND; i++)
	{
		if (this->m_MoveCommandData[i].Index == -1)
		{
			return -1;
		}

		if (this->m_MoveCommandData[i].Index == iMapIndex)
		{
			return i;
		}
	}

	return -1;
}

BOOL CMoveCommand::Move(LPOBJ lpObj, int iMapIndex)
{
	int m_number = -1;
	int overlevel = 0;
	int subMoney = 2000;

	int index = this->FindIndex(iMapIndex);

	if (index == -1)
	{
		g_Log.Add("[MapMove Failed] Invalid Map Index (%s/%s) (Index : %d)", lpObj->AccountID, lpObj->Name, iMapIndex);
		return FALSE;
	}

	int nMoveIndex = this->m_MoveCommandData[index].Index;

	if ( g_GensSystem.IsMoveMapBattleZone(nMoveIndex) )
	{
		if ( g_ConfigRead.server.IsNonPvP() )
		{
			GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID,305), lpObj->m_Index, 1);
			return FALSE;
		}

		if ( !g_GensSystem.IsUserBattleZoneEnable(lpObj) )
		{
			GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID,499), lpObj->m_Index, 1);
			return FALSE;
		}

		// dump 14054CB3E: not from Imperial Guardian nor the Illusion Temple maps (45..49, 98..99)
		if ( IMPERIAL_MAP_RANGE(lpObj->MapNumber) != FALSE || (lpObj->MapNumber >= MAP_INDEX_ILLUSIONTEMPLE1 && lpObj->MapNumber <= MAP_INDEX_ILLUSIONTEMPLE5) ||
			ITL_MAP_RANGE(lpObj->MapNumber) != FALSE )
		{
			GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID,499), lpObj->m_Index, 1);
			return FALSE;
		}

		g_GensSystem.MoveInBattleZonePartySplit(lpObj);
	}

	// dump 14054CB64: Loren Deep (move 24) only for the castle owner guild / union, and never during the
	// siege; S22 skips it with MoveReq.xml <WarpSettings LorenWarpRestriction="0"> (dump 14054CB69, +0x116CC)
	if ( nMoveIndex == 24 && this->m_bLorenWarpRestriction == true ) //season 3.0 changed
	{
		if ( g_CastleSiegeSync.GetCastleState() == 7 )
		{
			GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID,679), lpObj->m_Index, 1);	// dump 14054CB90 (0x2A7)
			return FALSE;
		}

		if ( g_CastleSiegeSync.CheckCastleOwnerMember(lpObj->m_Index) == FALSE && g_CastleSiegeSync.CheckCastleOwnerUnionMember(lpObj->m_Index) == FALSE)
		{
			GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID,680), lpObj->m_Index, 1);	// dump 14054CBCE (0x2A8)
			return FALSE;
		}
	}

	// dump 14054CBDD: no warp to Devias / Atlans / Icarus (11..13, 23) from the Illusion Temple maps (681)
	if ( (lpObj->MapNumber >= MAP_INDEX_ILLUSIONTEMPLE1 && lpObj->MapNumber <= MAP_INDEX_ILLUSIONTEMPLE5) || ITL_MAP_RANGE(lpObj->MapNumber) != FALSE )
	{
		if ( (nMoveIndex >= 11 && nMoveIndex <= 13) || nMoveIndex == 23 )
		{
			GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID,681), lpObj->m_Index, 1);
			return FALSE;
		}
	}

	int NeedLevel = this->m_MoveCommandData[index].NeedLevel;
	int MaxLevel = this->m_MoveCommandData[index].MaxLevel;
	int NeedZen   = this->m_MoveCommandData[index].NeedZen;
	int GateNumber= this->m_MoveCommandData[index].GateNumber;

	// dump 14054CCC9: MoveReq.xml ReqVipLevel against the VIP level of the user; the text shows the VIP name of the user
	// (1404B66E0), as the dump does
	if ( this->m_MoveCommandData[index].ReqVipLevel > g_VipSystem.GetVipLevel(lpObj->m_PlayerData->VipType) )
	{
		char szTemp[256];
		wsprintf(szTemp, Lang.GetText(lpObj->m_iLangID,636), g_VipSystem.GetVipName(lpObj->m_iLangID, lpObj->m_PlayerData->VipType));
		GSProtocol.GCServerMsgStringSend(szTemp, lpObj->m_Index, 1);
		return FALSE;
	}

	// dump 14054CD34: PlayerKillSystem.xml WarpCostMultiplier of the PK level, free with the seal of mobility (buff 43)
	NeedZen *= g_GensSystem.PkPenaltyAddNeedZenMapMove(lpObj);

	if ( gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_PCS_MARK4) == TRUE )
	{
		NeedZen = 0;
	}

	if ( GateNumber >= 0 )
	{
		// dump 14054CD5E: Level plus the master level unless CalcCharacter.ini NotAddMasterLevelToLevel; no level benefit by class
		int iLevel = lpObj->Level + (g_ConfigRead.calc.NotAddMasterLevelToLevel == true ? 0 : lpObj->m_PlayerData->MasterLevel);

		if ( MaxLevel > 0 && iLevel > MaxLevel )
		{
			char szTemp[256];
			wsprintf(szTemp, Lang.GetText(lpObj->m_iLangID,613), MaxLevel);
			GSProtocol.GCServerMsgStringSend(szTemp, lpObj->m_Index, 1);

			g_Log.Add("[%s][%s] [Using Warp to: %s] Fail GateNumber = %d", lpObj->AccountID, lpObj->Name, this->m_MoveCommandData[index].Name, GateNumber);
			return FALSE;
		}

		if ( NeedLevel <= iLevel )
		{
			if ( (lpObj->m_PlayerData->Money - NeedZen ) >= 0 )
			{
				if ( gObjMoveGate(lpObj->m_Index, GateNumber ) != FALSE )
				{
					lpObj->m_PlayerData->m_bPStoreViewportReset = true;	// dump 14054CE1F
					lpObj->m_PlayerData->Money -= NeedZen;

					g_Log.Add("[%s][%s] [Using Warp to: %s] Success : reduces money %d - %d", lpObj->AccountID, lpObj->Name, this->m_MoveCommandData[index].Name, lpObj->m_PlayerData->Money, NeedLevel);

					GSProtocol.GCMoneySend(lpObj->m_Index, lpObj->m_PlayerData->Money );

					if(lpObj->MapNumber == MAP_INDEX_HATCHERY)//Season 4.5 addon
					{
						g_RaklionBattleUserMng.DeleteUserData(lpObj->m_Index);
					}

					// dump 14054CE8C: the battle zone text after the warp
					if ( g_GensSystem.IsMoveMapBattleZone(nMoveIndex) == TRUE )
					{
						GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID,500), lpObj->m_Index, 1);
					}

					return TRUE;
				}
			}
			else
			{
				GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID,37), lpObj->m_Index, 1);
			}
		}
		else
		{
			char szTemp[256];
			wsprintf(szTemp, Lang.GetText(lpObj->m_iLangID,30), NeedLevel);
			GSProtocol.GCServerMsgStringSend(szTemp, lpObj->m_Index, 1);
		}
	}

	g_Log.Add("[%s][%s] [Using Warp to: %s] Fail GateNumber = %d", lpObj->AccountID, lpObj->Name, this->m_MoveCommandData[index].Name, GateNumber);
	return FALSE;

}

// dump 14054CF90: C2S 8E:02 with btEventType != 0xFF, warp to the event square (Loren Market) of an event window entry
BOOL CMoveCommand::MoveEventSquare(LPOBJ lpObj, int iEventType)
{
	// dump table 140D52AC8: event type -> gate
	static const int s_EventSquareGate[5][2] = { { 2, 504 }, { 3, 505 }, { 4, 508 }, { 6, 506 }, { 7, 507 } };

	int iGate = -1;

	for (int i = 0; i < 5; i++)
	{
		if (s_EventSquareGate[i][0] == iEventType)
		{
			iGate = s_EventSquareGate[i][1];
			break;
		}
	}

	if (iGate == -1)
	{
		g_Log.Add("[%s][%s] [Using Warp to Event Square] Fail EventType = %d", lpObj->AccountID, lpObj->Name, iEventType);
		return FALSE;
	}

	int iGateLevel = gGateC.GetLevel(iGate);
	int iNeedZen = this->m_iEventNotifyMoveCost * g_GensSystem.PkPenaltyAddNeedZenMapMove(lpObj);

	if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_PCS_MARK4) == true)	// seal of mobility: free warp
	{
		iNeedZen = 0;
	}

	if (iGate >= 0)
	{
		int iLevel = lpObj->Level + (g_ConfigRead.calc.NotAddMasterLevelToLevel == true ? 0 : lpObj->m_PlayerData->MasterLevel);

		if (iLevel < iGateLevel)
		{
			char szTemp[256];
			wsprintf(szTemp, Lang.GetText(lpObj->m_iLangID,30), iGateLevel);
			GSProtocol.GCServerMsgStringSend(szTemp, lpObj->m_Index, 1);
		}
		else if ((lpObj->m_PlayerData->Money - iNeedZen) < 0)
		{
			GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID,37), lpObj->m_Index, 1);
		}
		else if (gObjMoveGate(lpObj->m_Index, iGate) != FALSE)
		{
			lpObj->m_PlayerData->m_bPStoreViewportReset = true;	// dump 14054D0AE
			lpObj->m_PlayerData->Money -= iNeedZen;
			g_Log.Add("[%s][%s] [Using Warp to Event Square (%d)(%d)] Success : reduces money %d - %d", lpObj->AccountID, lpObj->Name,
				iEventType, iGate, lpObj->m_PlayerData->Money, iGateLevel);
			GSProtocol.GCMoneySend(lpObj->m_Index, lpObj->m_PlayerData->Money);
			return TRUE;
		}
	}

	g_Log.Add("[%s][%s] [Using Warp to Event Square] Fail EventType = %d (%d)", lpObj->AccountID, lpObj->Name, iEventType, iGate);
	return FALSE;
}

// same class rule as CKalimaGate::GetKalimaGateLevel (dump 1404EFB60): the Grow Lancer uses the MG/DL table too
int GetKalimaGateLevel(LPOBJ lpObj)
{
	if ( lpObj->Class == CLASS_MAGUMSA || lpObj->Class == CLASS_DARKLORD || lpObj->Class == CLASS_RAGEFIGHTER || lpObj->Class == CLASS_GROWLANCER )
	{
		for ( int i=0;i<KALIMA_FLOORS;i++)
		{
			if ( lpObj->Level >= g_sttKALIMAGATE_LEVEL[i].iLOWER_BOUND_MAGUMSA && lpObj->Level <= g_sttKALIMAGATE_LEVEL[i].iUPPER_BOUND_MAGUMSA )
			{
				return i;
			}
		}
	}
	else
	{
		for ( int i=0;i<KALIMA_FLOORS;i++)
		{
			if ( lpObj->Level >= g_sttKALIMAGATE_LEVEL[i].iLOWER_BOUND && lpObj->Level <= g_sttKALIMAGATE_LEVEL[i].iUPPER_BOUND )
			{
				return i;
			}
		}
	}

	return -1;
}

LPMOVE_COMMAND_DATA CMoveCommand::GetMoveCommandData(int nMapIndex)
{
	int nIndex = -1;
	for(int i=0; i<MAX_MOVE_COMMAND; i++)	// dump 14054D1B0: every entry (the port only searched the first 50)
	{
		if(m_MoveCommandData[i].Index == nMapIndex)
		{
			nIndex = i;
			break;
		}
	}
	if( nIndex < 0 )	return NULL;
	return (LPMOVE_COMMAND_DATA)&m_MoveCommandData[nIndex];
}

static_assert(sizeof(SDHP_REQ_FAVORITE_WARP_LOAD) == 20, "SDHP_REQ_FAVORITE_WARP_LOAD");
static_assert(sizeof(SDHP_ANS_FAVORITE_WARP_LOAD) == 40, "SDHP_ANS_FAVORITE_WARP_LOAD");
static_assert(sizeof(SDHP_REQ_FAVORITE_WARP_SAVE) == 36, "SDHP_REQ_FAVORITE_WARP_SAVE");
static_assert(sizeof(PMSG_REQ_FAVORITE_WARP_SAVE) == 28, "PMSG_REQ_FAVORITE_WARP_SAVE");
static_assert(sizeof(PMSG_FAVORITE_WARP_LIST) == 28, "PMSG_FAVORITE_WARP_LIST");

// dump 1403CBDA0 (JGGetCharacterInfo)
void CMoveCommand::GDReqFavoriteWarpLoad(int aIndex)
{
	if (g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE)
	{
		return;
	}

	SDHP_REQ_FAVORITE_WARP_LOAD pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0x6D, 0x00, sizeof(pMsg));
	pMsg.aIndex = aIndex;
	memcpy(pMsg.szName, gObj[aIndex].Name, MAX_ACCOUNT_LEN);

	wsDataCli.DataSend((char *)&pMsg, pMsg.h.size);
}

// dump 1403CBE50: the list goes to the client as it is
void CMoveCommand::DGAnsFavoriteWarpLoad(SDHP_ANS_FAVORITE_WARP_LOAD * lpMsg)
{
	int aIndex = lpMsg->aIndex;

	if (g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE || ObjectMaxRange(aIndex) == false || gObjIsConnected(aIndex) == FALSE)
	{
		return;
	}

	PMSG_FAVORITE_WARP_LIST pMsg;

	PHeadSubSetB((LPBYTE)&pMsg, 0x59, 0x04, sizeof(pMsg));
	pMsg.iCount = 0;

	for (int i = 0; i < MAX_FAVORITE_WARP; i++)
	{
		pMsg.Warp[i].sWarpIndex = -1;
		pMsg.Warp[i].sMapNumber = -1;
	}

	for (int i = 0; i < lpMsg->btCount && i < MAX_FAVORITE_WARP; i++)
	{
		pMsg.Warp[i] = lpMsg->Warp[i];
		pMsg.iCount++;
	}

	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
}

// client 59 (dump 14061EE10 -> 1403CBF50): the five favorites of the warp window
void CMoveCommand::CGReqFavoriteWarpSave(PMSG_REQ_FAVORITE_WARP_SAVE * lpMsg, int aIndex)
{
	if (g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE || ObjectMaxRange(aIndex) == false || gObjIsConnected(aIndex) == FALSE ||
		gObj[aIndex].Type != OBJ_USER)
	{
		return;
	}

	SDHP_REQ_FAVORITE_WARP_SAVE pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0x6D, 0x01, sizeof(pMsg));
	memcpy(pMsg.szName, gObj[aIndex].Name, MAX_ACCOUNT_LEN);
	pMsg.btCount = MAX_FAVORITE_WARP;
	memcpy(pMsg.Warp, lpMsg->Warp, sizeof(pMsg.Warp));

	wsDataCli.DataSend((char *)&pMsg, pMsg.h.size);
}

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

