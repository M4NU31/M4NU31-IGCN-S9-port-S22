//////////////////////////////////////////////////////////////////////
// MapMoveNpc.cpp
#include "stdafx.h"
#include "MapMoveNpc.h"
#include "user.h"
#include "protocol.h"
#include "TLog.h"
#include "Lang.h"
#include "GameMain.h"
#include "Gate.h"
#include "MoveCommand.h"
#include "VipSys.h"
#include "ResetSystem.h"
#include "GMMng.h"
#include "BuffEffectSlot.h"
#include "DSProtocol.h"
#include "GensSystem.h"
#include "configread.h"
#include "ItemRestriction.h"

CMapMoveNpc g_MapMoveNpc;

CMapMoveNpc::CMapMoveNpc()
{
	this->m_bEnable = false;
	this->m_iDecisionTime = 7500;
	this->m_iCount = 0;

	for (int i = 0; i < MAX_MAP_MOVE_NPC; i++)
	{
		this->m_Npc[i].iNpcIndex = -1;
	}
}

CMapMoveNpc::~CMapMoveNpc()
{
}

void CMapMoveNpc::Load(LPSTR szFile)
{
	this->m_bEnable = false;
	this->m_iCount = 0;

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("%s load fail (%s)", szFile, res.description());
		return;
	}

	pugi::xml_node main = file.child("MapMoveNPC");

	this->m_bEnable = main.attribute("Enable").as_bool(false);
	this->m_iDecisionTime = main.attribute("DecisionTime").as_int(7500);

	for (pugi::xml_node npc = main.child("NPC"); npc && this->m_iCount < MAX_MAP_MOVE_NPC; npc = npc.next_sibling())
	{
		MAP_MOVE_NPC_INFO & Info = this->m_Npc[this->m_iCount];

		Info.iNumber = this->m_iCount;
		Info.iClass = npc.attribute("Index").as_int(0);
		Info.iMapNumber = npc.attribute("MapNumber").as_int(0);
		Info.btX = npc.attribute("PosX").as_int(0);
		Info.btY = npc.attribute("PosY").as_int(0);
		Info.btDir = npc.attribute("Dir").as_int(0);
		Info.iGate = npc.attribute("GateId").as_int(0);

		if (gGateC.IsGate(Info.iGate) == FALSE)
		{
			g_Log.MsgBox("[MapMoveNPC] Map index out of range, NPC Idx: %d", Info.iClass);
			continue;
		}

		Info.iCoinType = npc.attribute("CoinType").as_int(0);

		if (Info.iCoinType < 0 || Info.iCoinType > MAP_MOVE_NPC_COIN_GENS)
		{
			g_Log.MsgBox("[MapMoveNPC] Invalid CoinType, NPC Idx: %d", Info.iClass);
			continue;
		}

		Info.iMoveCost = npc.attribute("MoveCost").as_int(0);
		Info.iMaxUsePKLevel = npc.attribute("MaxUsePKLevel").as_int(0);
		Info.iMinVipLevel = npc.attribute("MinVipLevel").as_int(-1);
		Info.iBuffIndex = npc.attribute("BuffIndex").as_int(0);
		Info.bEliteMark = npc.attribute("EliteMark").as_bool(false);
		Info.iMinReset = npc.attribute("PlayerMinReset").as_int(0);

		if (strcmp(npc.attribute("PlayerMaxReset").as_string(""), "MAX") == 0)
		{
			Info.iMaxReset = g_ResetSystem.GetMaxResets();	// ResetSystem.xml MaxResets
		}
		else
		{
			Info.iMaxReset = npc.attribute("PlayerMaxReset").as_int(g_ResetSystem.GetMaxResets());
		}

		int iItem = ITEMGET(npc.attribute("ReqItemCat").as_int(0), npc.attribute("ReqItemIndex").as_int(0));

		if (GetItemAttr(iItem) == NULL)
		{
			g_Log.MsgBox("ERROR - Wrong item in %s file (%d %d)", szFile, npc.attribute("ReqItemCat").as_int(0), npc.attribute("ReqItemIndex").as_int(0));
			continue;
		}

		Info.iReqItem = iItem;
		Info.iReqItemLevel = npc.attribute("ReqItemLvl").as_int(-1);
		Info.iReqItemCount = npc.attribute("ReqItemCount").as_int(0);
		Info.strText = npc.attribute("Text").as_string("");

		if (Info.strText.length() > 60)
		{
			g_Log.MsgBox("[MapMoveNPC] Text length max over %d, NPC Idx: %d", 60, Info.iClass);
			continue;
		}

		Info.i64ShoutTick = 0;
		Info.iNpcIndex = -1;
		this->m_iCount++;
	}

	g_Log.Add("[MapMoveNPC] %s loaded, %d NPC", szFile, this->m_iCount);
}

void CMapMoveNpc::SetNpc()
{
	for (int i = 0; i < this->m_iCount; i++)
	{
		MAP_MOVE_NPC_INFO & Info = this->m_Npc[i];

		if (Info.iNpcIndex >= 0 && gObj[Info.iNpcIndex].Class == Info.iClass)
		{
			gObjDel(Info.iNpcIndex);
		}

		Info.iNpcIndex = -1;

		if (this->m_bEnable == false)
		{
			continue;
		}

		int iIndex = gObjAddMonster(Info.iMapNumber);

		if (iIndex == -1)
		{
			g_Log.AddC(TColor::Red, "[MapMoveNPC] Failed to add NPC %d", Info.iClass);
			continue;
		}

		LPOBJ lpNpc = &gObj[iIndex];

		lpNpc->MapNumber = Info.iMapNumber;
		lpNpc->X = Info.btX;
		lpNpc->Y = Info.btY;
		lpNpc->TX = lpNpc->X;
		lpNpc->TY = lpNpc->Y;
		lpNpc->m_OldX = lpNpc->X;
		lpNpc->m_OldY = lpNpc->Y;
		lpNpc->StartX = lpNpc->X;
		lpNpc->StartY = lpNpc->Y;
		lpNpc->Dir = Info.btDir == (BYTE)-1 ? rand() % 8 : Info.btDir;

		if (gObjSetMonster(iIndex, Info.iClass) == FALSE)
		{
			gObjDel(iIndex);
			continue;
		}

		lpNpc->Live = TRUE;
		lpNpc->m_btNpcType = NPC_MAP_MOVE;
		if (Info.bEliteMark == true)
		{
			lpNpc->m_btEliteMonster = 1;	// elite mark under the NPC
		}

		if (Info.iBuffIndex > 0)
		{
			gObjAddBuffEffect(lpNpc, Info.iBuffIndex);	// visual effect only
		}

		Info.iNpcIndex = iIndex;
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1403527E0: identify the configured NPC by its current class/map/X/Y.
MAP_MOVE_NPC_INFO * CMapMoveNpc::GetNpc(OBJECTSTRUCT * lpNpc)
{
	for (int i = 0; i < this->m_iCount; i++)
	{
		MAP_MOVE_NPC_INFO * lpInfo = &this->m_Npc[i];

		if (lpInfo->iClass == lpNpc->Class && lpInfo->iMapNumber == lpNpc->MapNumber && lpInfo->btX == lpNpc->X && lpInfo->btY == lpNpc->Y)
		{
			return lpInfo;
		}
	}

	return NULL;
}

// S22 IGC.GameServer_R_dump.exe sub_140352850; shout branch is sub_1403528C0 (strictly over 10000 ms).
bool CMapMoveNpc::IsMapMoveNpc(OBJECTSTRUCT * lpNpc, bool bShout)
{
	if (this->m_bEnable == false || lpNpc == NULL || lpNpc->m_btNpcType != NPC_MAP_MOVE)
	{
		return false;
	}

	MAP_MOVE_NPC_INFO * lpInfo = this->GetNpc(lpNpc);

	if (lpInfo == NULL)
	{
		return false;
	}

	if (bShout == true && lpInfo->strText.empty() == false && GetTickCount64() - lpInfo->i64ShoutTick > MAP_MOVE_NPC_SHOUT_TIME)
	{
		GSProtocol.ChatSend(lpNpc, (char *)lpInfo->strText.c_str());
		lpInfo->i64ShoutTick = GetTickCount64();
	}

	return true;
}

// the first talk shows the information, a second talk to the same NPC inside DecisionTime moves
bool CMapMoveNpc::CheckDecision(OBJECTSTRUCT * lpObj, MAP_MOVE_NPC_INFO * lpInfo)
{
	USER_DATA * lpData = lpObj->m_PlayerData;

	if (lpData->m_i64MapMoveNpcTick == 0)
	{
		lpData->m_i64MapMoveNpcTick = GetTickCount64();
	}

	if (GetTickCount64() - lpData->m_i64MapMoveNpcTick >= (ULONGLONG)this->m_iDecisionTime)
	{
		lpData->m_iMapMoveNpcNumber = -1;
		lpData->m_btMapMoveNpcState = 0;
		lpData->m_i64MapMoveNpcTick = 0;
		return false;
	}

	if (lpData->m_btMapMoveNpcState == 0)
	{
		lpData->m_btMapMoveNpcState = 1;
		lpData->m_iMapMoveNpcNumber = lpInfo->iNumber;
		g_Log.Add("[MapMoveNPC] NPC [%d] conversation start", lpInfo->iClass);
		return false;
	}

	if (lpData->m_btMapMoveNpcState != 1)
	{
		return false;
	}

	if (lpData->m_iMapMoveNpcNumber == lpInfo->iNumber)
	{
		lpData->m_btMapMoveNpcState = 0;
		lpData->m_i64MapMoveNpcTick = 0;
		return true;
	}

	lpData->m_iMapMoveNpcNumber = lpInfo->iNumber;
	return false;
}

// S22 IGC.GameServer_R_dump.exe sub_140352920: CMapMoveNpc::UseMoveNPC
int CMapMoveNpc::UseMoveNPC(OBJECTSTRUCT * lpObj, OBJECTSTRUCT * lpNpc)
{
	if (this->m_bEnable == false || lpObj == NULL || lpNpc == NULL)
	{
		return 0;
	}

	MAP_MOVE_NPC_INFO * lpInfo = this->GetNpc(lpNpc);

	if (lpInfo == NULL || this->IsMapMoveNpc(lpNpc, false) == false)
	{
		return 0;
	}

	int iGate = lpInfo->iGate;

	if (gGateC.IsGate(iGate) == FALSE)
	{
		return 2;
	}

	int iGateMap = gGateC.GetGateMap(iGate);
	bool bFree = lpObj->m_IfState.use != 1 && lpObj->m_PlayerData->m_bPStoreOpen == false;
	BOOL bMapOk = gMoveCommand.CheckEquipmentToMove(lpObj, iGateMap, false);	// own text 649 below

	if (bFree == false)
	{
		MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID,690));
		return 2;
	}

	if (lpInfo->iMinVipLevel > g_VipSystem.GetVipLevel(lpObj->m_PlayerData->VipType))	// 1403529EB: sub_1404B65F0 (-1 without a valid VIP type)
	{
		MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID,626), g_VipSystem.GetVipName(lpObj->m_iLangID, lpInfo->iMinVipLevel));
		return 2;
	}

	if (bMapOk == FALSE)
	{
		MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID,649));
		return 2;
	}

	if (g_ConfigRead.server.IsNonPvP() == true && lpObj->m_PK_Level > lpInfo->iMaxUsePKLevel)
	{
		MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID,34));
		return 2;
	}

	BOOL bLevelOk = gGateC.CheckGateLevel(lpObj->m_Index, iGate);
	int iGateLevel = gGateC.GetLevel(iGate);

	if (g_ResetSystem.IsEnable() == true)
	{
		if (bLevelOk == FALSE || lpObj->m_PlayerData->m_iResets < lpInfo->iMinReset || lpObj->m_PlayerData->m_iResets > lpInfo->iMaxReset)
		{
			MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID,816), iGateLevel, lpInfo->iMinReset, lpInfo->iMaxReset);
			return 2;
		}
	}
	else if (bLevelOk == FALSE)
	{
		MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID,797), iGateLevel);
		return 2;
	}

	bool bReqItem = lpInfo->iReqItemCount > 0 && GetItemAttr(lpInfo->iReqItem) != NULL;
	int iItemLevel = lpInfo->iReqItemLevel >= 0 ? lpInfo->iReqItemLevel : 0;
	int iCost = lpInfo->iMoveCost;
	LPSTR szMapName = Lang.GetMap(0, iGateMap);
	LPSTR szCoinName = cManager.GetCoinName(lpInfo->iCoinType);

	if (this->CheckDecision(lpObj, lpInfo) == false)
	{
		if (bReqItem == true)
		{
			if (iCost <= 0)
			{
				MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID,800), szMapName, ItemAttribute[lpInfo->iReqItem].Name, iItemLevel, lpInfo->iReqItemCount);
			}
			else
			{
				MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID,798), szMapName, iCost, szCoinName, ItemAttribute[lpInfo->iReqItem].Name, iItemLevel, lpInfo->iReqItemCount);
			}

			MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID,808));
		}
		else if (iCost > 0)
		{
			MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID,799), szMapName, iCost, szCoinName);
			MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID,808));
		}

		return 1;
	}

	if (bReqItem == true && gObjGetItemCountInIventory(lpObj->m_Index, lpInfo->iReqItem / 512, lpInfo->iReqItem % 512, lpInfo->iReqItemLevel) < lpInfo->iReqItemCount)
	{
		MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID,801), ItemAttribute[lpInfo->iReqItem].Name, iItemLevel, lpInfo->iReqItemCount);
		return 2;
	}

	// ItemRestriction.ini [Allow] MapMoveNPC = 0: no restricted item in the inventory (dump 140352DA2)
	if (g_ItemRestriction.IsEnable() == true && g_ItemRestriction.m_bAllowMapMoveNPC == false && g_ItemRestriction.HasRestrictedItemInInventory(lpObj) == true)
	{
		MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID,846));
		return 2;
	}

	if (iCost > 0)
	{
		bool bPaid = false;

		switch (lpInfo->iCoinType)
		{
			case MAP_MOVE_NPC_COIN_WCOIN:
				if (lpObj->m_PlayerData->m_WCoinC >= iCost)
				{
					lpObj->m_PlayerData->m_WCoinC -= iCost;
					GDReqInGameShopPointAdd(lpObj->m_Index, 0, 0.0f - (float)iCost);
					bPaid = true;
				}
				break;
			case MAP_MOVE_NPC_COIN_GOBLINPOINT:
				if (lpObj->m_PlayerData->m_GoblinPoint >= iCost)
				{
					lpObj->m_PlayerData->m_GoblinPoint -= iCost;
					GDReqInGameShopPointAdd(lpObj->m_Index, 1, 0.0f - (float)iCost);
					bPaid = true;
				}
				break;
			case MAP_MOVE_NPC_COIN_ZEN:
				if (lpObj->m_PlayerData->Money >= iCost)
				{
					lpObj->m_PlayerData->Money -= iCost;
					GSProtocol.GCMoneySend(lpObj->m_Index, lpObj->m_PlayerData->Money);
					bPaid = true;
				}
				break;
			case MAP_MOVE_NPC_COIN_RUUD:
				if (lpObj->m_PlayerData->Ruud >= iCost)
				{
					lpObj->m_PlayerData->Ruud -= iCost;
					GSProtocol.GCSendRuud(lpObj->m_Index, lpObj->m_PlayerData->Ruud, 0, false);
					bPaid = true;
				}
				break;
			case MAP_MOVE_NPC_COIN_GENS:
				if (lpObj->m_PlayerData->m_ContributePoint >= iCost)
				{
					lpObj->m_PlayerData->m_ContributePoint -= iCost;
					g_GensSystem.GDReqSaveContributePoint(lpObj);	// 140352E56: saved in the ExDB F8:07
					bPaid = true;
				}
				break;
		}

		if (bPaid == false)
		{
			MsgOutput(lpObj->m_Index, Lang.GetText(lpObj->m_iLangID,701), iCost, szCoinName);
			return 2;
		}
	}

	g_Log.Add("[MapMoveNPC] [%s][%s] Charged %d %s", lpObj->AccountID, lpObj->Name, iCost, szCoinName);

	if (bReqItem == true)
	{
		gObjDeleteItemCount(lpObj, lpInfo->iReqItem, lpInfo->iReqItemCount, "MapMoveNpc");	// 140352FE0
	}

	gObjMoveGate(lpObj->m_Index, iGate);
	return 1;
}
