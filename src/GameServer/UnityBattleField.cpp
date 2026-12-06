//////////////////////////////////////////////////////////////////////
// UnityBattleField.cpp
#include "stdafx.h"
#include "GremoryCase.h"
#include "UnityBattleField.h"
#include "TLog.h"
#include "GameMain.h"
#include "DSProtocol.h"
#include "winutil.h"
#include "PersonalStore.h"
#include "configread.h"

CUnityBattleField g_UnityBattleField;

CUnityBattleField::CUnityBattleField(void)	// dump 14064F160
{
	this->m_bUBFEnable = false;
	this->m_iUBFPopupType = 0;
	this->m_bUBFCharacterPromotion = false;
	memset(this->m_iRewardItemCode, 0, sizeof(this->m_iRewardItemCode));
}

CUnityBattleField::~CUnityBattleField(void)
{
}

// S22 IGC.GameServer_R_dump.exe sub_140650890: the built-in reward items of every kind and Type, kept when BattleCore.xml
// has no Reward for them (the same items as the shipped file). In the dump the Type 14 of TormentedSquareBattle (+0xF0) is
// written past its 14 entry row (Type is the index, not Type - 1); the port keeps Type 1..14 inside [kind][Type - 1]
void CUnityBattleField::SetDefaultRewardItemCode()
{
	memset(this->m_iRewardItemCode, 0, sizeof(this->m_iRewardItemCode));

	this->m_iRewardItemCode[0][0] = ITEMGET(14,254);
	this->m_iRewardItemCode[0][1] = ITEMGET(14,256);
	this->m_iRewardItemCode[0][2] = ITEMGET(14,257);
	this->m_iRewardItemCode[0][3] = ITEMGET(13,276);

	this->m_iRewardItemCode[1][0] = ITEMGET(14,258);
	this->m_iRewardItemCode[1][1] = ITEMGET(14,259);
	this->m_iRewardItemCode[1][2] = ITEMGET(14,260);
	this->m_iRewardItemCode[1][3] = ITEMGET(13,277);

	this->m_iRewardItemCode[2][0] = ITEMGET(14,261);
	this->m_iRewardItemCode[2][1] = ITEMGET(14,262);

	for (int i = 0; i < 12; i++)
	{
		this->m_iRewardItemCode[3][i] = ITEMGET(14,265 + i);
	}

	this->m_iRewardItemCode[3][12] = ITEMGET(14,279);
	this->m_iRewardItemCode[3][13] = ITEMGET(14,280);
}

// Data\BattleCore.xml (dump 14064F290; was BattleCore.ini in 9.5)
void CUnityBattleField::LoadData(char *FileName)
{
	this->SetDefaultRewardItemCode();

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(FileName);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("Battle Core Script load Failed (%s)", res.description());
		return;
	}

	pugi::xml_node main = file.child("BattleCore");

	this->m_bUBFEnable = main.attribute("Enable").as_int(0) != 0;
	this->m_bUBFCharacterPromotion = main.attribute("PromotionMode").as_int(0) != 0;
	this->m_iUBFPopupType = main.attribute("NoticeWindow").as_int(0);

	static const char * szKind[MAX_UBF_REWARD_KIND] = { "ChaosCastleSurvival", "TormentedSquare", "ChaosCastleBattle", "TormentedSquareBattle" };
	pugi::xml_node rewards = main.child("Rewards");

	for (int iKind = 0; iKind < MAX_UBF_REWARD_KIND; iKind++)
	{
		for (pugi::xml_node reward = rewards.child(szKind[iKind]).child("Reward"); reward; reward = reward.next_sibling())
		{
			int iType = reward.attribute("Type").as_int(0);

			if (iType < 1 || iType > MAX_UBF_REWARD_TYPE)
			{
				continue;
			}

			this->m_iRewardItemCode[iKind][iType - 1] = ITEMGET(reward.attribute("ItemCat").as_int(0), reward.attribute("ItemIndex").as_int(0));
		}
	}
}

int CUnityBattleField::GetRewardItemCode(BYTE btContentsType, BYTE btSubContentsType)	// dump 1406510B0
{
	if (btContentsType < 1 || btContentsType > MAX_UBF_REWARD_KIND || btSubContentsType < 1 || btSubContentsType > MAX_UBF_REWARD_TYPE)
	{
		return -1;
	}

	return this->m_iRewardItemCode[btContentsType - 1][btSubContentsType - 1];
}

// normal server: up to 10 of the stored reward of a BattleCore event to the Gremory Case of the character
void CUnityBattleField::GiveRewardItemOfUnityBattleField(int aIndex, BYTE btContentsType, BYTE btSubContentsType, BYTE btItemCount)	// dump 140650920
{
	if (!ObjectMaxRange(aIndex) || gObjIsConnected(aIndex) == FALSE || btItemCount == 0)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	int iItemCode = this->GetRewardItemCode(btContentsType, btSubContentsType);

	if (iItemCode == -1)
	{
		g_Log.Add("[UBF][GiveRewardItemOfUnityBattleField] Index:%d ID:%s Name:%s SubContentsType Miss:%d ", aIndex, lpObj->AccountID, lpObj->Name, btSubContentsType);
		return;
	}

	static const BYTE btRewardSource[MAX_UBF_REWARD_KIND] = { GC_REWARD_CHAOS_CASTLE_SURVIVAL_2, GC_REWARD_TORMENTED_SQUARE_LEAGUE, GC_REWARD_CHAOS_CASTLE_UBF, GC_REWARD_TORMENTED_SQUARE_BATTLE };
	int iCount = min(btItemCount, 10);

	for (int i = 0; i < iCount; i++)
	{
		_stGremoryCaseItem stItem;

		stItem.btStorageType = GC_STORAGE_CHARACTER;
		stItem.btRewardSource = btRewardSource[btContentsType - 1];
		stItem.wItemID = iItemCode;
		stItem.btItemDurability = 1;
		g_GremoryCase.GDReqAddItemToGremoryCase(aIndex, stItem, g_GremoryCase.GetRewardExpiryTime(stItem.btRewardSource));
	}

	g_Log.Add("[UBF][GiveRewardItemOfUnityBattleField] Index:%d ID:%s Name:%s Item Create Success ItemCode:%d ItemCount:%d ", aIndex, lpObj->AccountID, lpObj->Name, iItemCode, iCount);
}

// S22 IGC.GameServer_R_dump.exe sub_140650FE0: TRUE when the item code is one of the BattleCore reward items (any kind, any type); 0 is never a reward
BOOL CUnityBattleField::IsRewardItem(int iItemCode)
{
	if (iItemCode == 0)
	{
		return FALSE;
	}

	for (int iType = 0; iType < MAX_UBF_REWARD_TYPE; iType++)
	{
		for (int iKind = 0; iKind < MAX_UBF_REWARD_KIND; iKind++)
		{
			if (this->m_iRewardItemCode[iKind][iType] == iItemCode)
			{
				return TRUE;
			}
		}
	}

	return FALSE;
}

// S22 IGC.GameServer_R_dump.exe sub_140651020: TRUE when the connected user carries a BattleCore reward item anywhere in the inventory
BOOL CUnityBattleField::CheckRewardItemInInventory(int aIndex)
{
	if (!ObjectMaxRange(aIndex) || gObjIsConnected(aIndex) == FALSE)
	{
		return FALSE;
	}

	LPOBJ lpObj = &gObj[aIndex];

	for (int i = 0; i < INVENTORY_SIZE; i++)
	{
		if (lpObj->pInventory[i].IsItem() == TRUE && this->IsRewardItem(lpObj->pInventory[i].m_Type) == TRUE)
		{
			return TRUE;
		}
	}

	return FALSE;
}

// F3:09: the DataServer stores a reward of a BattleCore event for the user (IGC_BattleCore_Set_RewardInfo)
void CUnityBattleField::GDReqSaveRewardInfoOfUnityBattleField(BOOL bBattleCore, int aIndex, BYTE btContentsType, BYTE btSubContentsType, BYTE btItemCount)	// dump 140650BB0
{
	if (!ObjectMaxRange(aIndex))
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (btContentsType < 1 || btContentsType > MAX_UBF_REWARD_KIND)
	{
		g_Log.Add("[UBF][GDReqSaveRewardInfoOfUnityBattleField] Index:%d ID:%s Name:%s UBFName:%s ContentsType %d SubContentsType Miss:%d ",
			aIndex, lpObj->AccountID, lpObj->Name, lpObj->m_PlayerData->m_RealNameOfUBF, btContentsType, btSubContentsType);
		return;
	}

	int iItemCode = this->GetRewardItemCode(btContentsType, btSubContentsType);

	if (iItemCode <= 0)
	{
		g_Log.Add("[UBF][GDReqSaveRewardInfoOfUnityBattleField] Index:%d ID:%s Name:%s UBFName:%s Item Code Error:%d, CCType:%d SubType:%d ",
			aIndex, lpObj->AccountID, lpObj->Name, lpObj->m_PlayerData->m_RealNameOfUBF, 0, btContentsType, btSubContentsType);
		return;
	}

	PMSG_REQ_UBF_SAVE_REWARD_INFO pMsg;
	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xF3, 0x09, sizeof(pMsg));

	pMsg.iUserIndex = aIndex;
	pMsg.btBattleCore = bBattleCore ? 1 : 0;
	memcpy(pMsg.szAccountID, lpObj->AccountID, MAX_ACCOUNT_LEN + 1);
	memcpy(pMsg.szName, lpObj->Name, MAX_ACCOUNT_LEN + 1);
	pMsg.wServerCode = g_ConfigRead.server.GetGameServerCode() / 20;
	pMsg.btContentsType = btContentsType;
	pMsg.btSubContentsType = btSubContentsType;
	pMsg.iItemCode = iItemCode;
	pMsg.btItemCount = btItemCount;
	pMsg.btReserved = 0;

	wsDataCli.DataSend((char *)&pMsg, pMsg.h.size);

	g_Log.Add("[UBF][GDReqSaveRewardInfoOfUnityBattleField] Request Save DB at Reward Information (Index:%d ID:%s Name:%s RealName:%s ServerCode:%d contestType:%d SubType:%d itemCode:%d itemCount:%d) ",
		aIndex, lpObj->AccountID, lpObj->Name, lpObj->m_PlayerData->m_RealNameOfUBF, g_ConfigRead.server.GetGameServerCode() / 20,
		btContentsType, btSubContentsType, iItemCode, btItemCount);
}

// S22 IGC.GameServer_R_dump.exe sub_1403C9EB0 / sub_140650E80: F3:09 answer, only logs.
// Original defect: the dump logs success for btResult == 1 (140650F03), but IGC_BattleCore_Set_RewardInfo returns 0 after
// the insert (2 no user, 3 insert fail) and the DataServer forwards that value, so every saved reward was logged as a fail
void CUnityBattleField::DGAnsSaveRewardInfoOfUnityBattleField(PMSG_ANS_UBF_SAVE_REWARD_INFO * lpMsg)
{
	if (!ObjectMaxRange(lpMsg->iUserIndex) || gObjIsConnected(lpMsg->iUserIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpObj = &gObj[lpMsg->iUserIndex];

	if (lpMsg->btResult == 0)
	{
		g_Log.Add("[UBF][GDReqSaveRewardInfoOfUnityBattleField][Index:%d ID:%s Name:%s RealName:%s ServerCode:%d ] Answer Save DB at Reward Information : Success - contestType:%d SubType:%d itemCode:%d itemCount:%d",
			lpObj->m_Index, lpObj->AccountID, lpObj->Name, lpObj->m_PlayerData->m_RealNameOfUBF, g_ConfigRead.server.GetGameServerCode() / 20,
			lpMsg->btContentsType, lpMsg->btSubContentsType, lpMsg->iItemCode, lpMsg->btItemCount);
	}
	else
	{
		g_Log.Add("[UBF][GDReqSaveRewardInfoOfUnityBattleField][Index:%d ID:%s Name:%s RealName:%s ServerCode:%d] Ans Save DB at Reward Information : Fail ResultCode: %d(2:No Info, 3:InsertFail) -CType:%d CSubType:%d itemCode:%d itemCount:%d ",
			lpObj->m_Index, lpObj->AccountID, lpObj->Name, lpObj->m_PlayerData->m_RealNameOfUBF, g_ConfigRead.server.GetGameServerCode() / 20,
			lpMsg->btResult, lpMsg->btContentsType, lpMsg->btSubContentsType, lpMsg->iItemCode, lpMsg->btItemCount);
	}
}

void CUnityBattleField::SendUBFNotice(int aIndex)
{
	if (!ObjectMaxRange(aIndex))
	{
		return;
	}

	if (this->m_bUBFEnable == false)
	{
		return;
	}

	GSProtocol.GCSendEventBanner(aIndex, 1);	// dump 140650FB0: banner 1 (3 is another event and is dropped on BattleCore)
}

void CUnityBattleField::GDReqJoinUnityBattleField(int aIndex)
{
	if (!ObjectMaxRange(aIndex))
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (this->m_bUBFEnable == false)
	{
		g_Log.Add("[UBF][GDReqJoinUnityBattleField][%s][%s][%s][ServerCode:%d] UBF not available.",
			lpObj->AccountID, lpObj->m_PlayerData->m_RealNameOfUBF, lpObj->Name, lpObj->m_PlayerData->m_nServerCodeOfHomeWorld);
		GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID, 692), aIndex, 1);	// S22 dump 14064F82D

		return;
	}

	if ( g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE )
	{
		g_Log.Add("[UBF][GDReqJoinUnityBattleField][%s][%s][%s][ServerCode:%d] In UBF, Can not be Requested Join",
			lpObj->AccountID, lpObj->m_PlayerData->m_RealNameOfUBF, lpObj->Name, lpObj->m_PlayerData->m_nServerCodeOfHomeWorld);

		return;
	}

	if ( lpObj->m_bMapSvrMoveQuit == true || lpObj->m_bMapSvrMoveReq == true || lpObj->m_bMapSvrMoveReq_2 == true )
	{
		g_Log.Add("[UBF][GDReqJoinUnityBattleField][%s][%s][%s][ServerCode:%d] Map Of Move request was trying to Join UnityBattleField.",
			lpObj->AccountID, lpObj->m_PlayerData->m_RealNameOfUBF, lpObj->Name, lpObj->m_PlayerData->m_nServerCodeOfHomeWorld);

		return;
	}

	if ( lpObj->m_IfState.use && lpObj->m_IfState.type == 1 )
	{
		GSProtocol.GCServerMsgStringSend(Lang.GetText(gObj[aIndex].m_iLangID,634), aIndex, 1);
		g_Log.Add("[UBF][GDReqJoinUnityBattleField][%s][%s][%s][ServerCode:%d] Trading can't be to Join UnityBattleField.",
			lpObj->AccountID, lpObj->m_PlayerData->m_RealNameOfUBF, lpObj->Name, lpObj->m_PlayerData->m_nServerCodeOfHomeWorld);

		return;
	}

	if ( lpObj->m_PlayerData->m_bPStoreOpen == true )
	{
		GSProtocol.GCServerMsgStringSend(Lang.GetText(gObj[aIndex].m_iLangID,633), aIndex, 1);
		g_Log.Add("[UBF][GDReqJoinUnityBattleField][%s][%s][%s][ServerCode:%d] Opened PShop can't be to Join UnityBattleField.",
			lpObj->AccountID, lpObj->m_PlayerData->m_RealNameOfUBF, lpObj->Name, lpObj->m_PlayerData->m_nServerCodeOfHomeWorld);

		return;
	}

	if (this->CheckRewardItemInInventory(aIndex) == TRUE)	// S22 dump 14064FA07: a reward item in the inventory blocks the join, answer CD:02 result 6
	{
		g_Log.Add("[UBF][GDReqJoinUnityBattleField][%s][%s][%s][ServerCode:%d] If Character Have a RewardItem, Can't be to Join UnityBattleField.",
			lpObj->AccountID, lpObj->m_PlayerData->m_RealNameOfUBF, lpObj->Name, lpObj->m_PlayerData->m_nServerCodeOfHomeWorld);

		PMSG_ANS_UBF_JOIN pMsg;
		PHeadSubSetB((LPBYTE)&pMsg, 0xCD, 0x02, sizeof(pMsg));

		pMsg.btResult = 6;
		pMsg.nLeftSec = 0;

		IOCP.DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
		return;
	}

	g_Log.Add("[UBF][GDReqJoinUnityBattleField][%s][%s] Request To Join UnityBattleField",
		lpObj->AccountID, lpObj->Name);
	GJSetCharacterInfo(lpObj, lpObj->m_Index, 0);

	SYSTEMTIME sysTime;
	GetLocalTime(&sysTime);

	PMSG_UBF_REGISTER_ACCOUNT_USER pMsg;
	memcpy(pMsg.szAccountID, lpObj->AccountID, MAX_ACCOUNT_LEN+1);
	memcpy(pMsg.szName, lpObj->Name, MAX_ACCOUNT_LEN+1);
	memcpy(pMsg.szBattleFieldName, lpObj->Name, MAX_ACCOUNT_LEN+1);

	pMsg.iUserIndex = lpObj->m_Index;
	pMsg.ServerCode = g_ConfigRead.server.GetGameServerCode() / 20;
	pMsg.btRegisterState = 1;
	pMsg.btRegisterMonth = sysTime.wMonth;
	pMsg.btRegisterDay = sysTime.wDay;

	PHeadSubSetB((LPBYTE)&pMsg, 0xF3, 0x02, sizeof(pMsg));
	wsDataCli.DataSend((char *)&pMsg, pMsg.h.size);
}

void CUnityBattleField::DGAnsJoinUnityBattleField(int aIndex, BYTE Result, WORD LeftSecond)
{
	if (!ObjectMaxRange(aIndex))
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if ( lpObj->Type != OBJ_USER )
	{
		return;
	}

	g_Log.Add("[UBF][DGAnsJoinUnityBattleField][%s][%s] Answer is To Join UBF ResultCode: %d (0:NewJoin Succ/1:ReJoin Succ/2:Joined State/3:Already apply/4:2 PersonUpper/5:Server Limit)",
		lpObj->AccountID, lpObj->Name, Result);

	PMSG_ANS_UBF_JOIN pMsg;
	PHeadSubSetB((LPBYTE)&pMsg, 0xCD, 0x02, sizeof(pMsg));

	pMsg.btResult = Result;
	pMsg.nLeftSec = LeftSecond;
	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);

	if ( Result != 1 && Result != 0)
	{
		GSProtocol.GCServerMsgStringSend(Lang.GetText(gObj[aIndex].m_iLangID,632), aIndex, 1);
		return;
	}

	GSProtocol.GCServerMsgStringSend(Lang.GetText(gObj[aIndex].m_iLangID,631), aIndex, 1);
	lpObj->m_PlayerData->m_JoinUnityBattle = true;

	g_PersonalStore.CloseStore(aIndex);

	this->GDReqCopyCharacterInfo(aIndex, 0);
}

void CUnityBattleField::GDReqCopyCharacterInfo(int aIndex, BYTE CharacterSlot)
{
	if (!ObjectMaxRange(aIndex))
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if ( lpObj->Type != OBJ_USER )
	{
		return;
	}

	if ( g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE )
	{
		g_Log.Add("[UBF][GDReqCopyCharcterInfo][%s][%s] Move(Copy Off) Fail, Don't Move because UBFServer",
			lpObj->AccountID, lpObj->Name);
		return;
	}

	PMSG_UBF_ACCOUNT_USER_COPY pMsg;
	memcpy(pMsg.szAccountID, lpObj->AccountID, MAX_ACCOUNT_LEN+1);
	memcpy(pMsg.szName, lpObj->Name, MAX_ACCOUNT_LEN+1);
	pMsg.iUserIndex = aIndex;
	pMsg.ServerCode = g_ConfigRead.server.GetGameServerCode() / 20;
	pMsg.btPromotionCode = this->m_bUBFCharacterPromotion;

	PHeadSubSetB((LPBYTE)&pMsg, 0xF3, 0x03, sizeof(pMsg));
	wsDataCli.DataSend((char *)&pMsg, pMsg.h.size);

	g_Log.Add("[UBF][GDReqCopyCharcterInfo][%s][%s] Move(Copy On) the Character Into UnityBattleField ",
		lpObj->AccountID, lpObj->Name);

	GDReqCopyPetItemInfo(lpObj->m_Index);
	GDReqCopyJewelOfHarmonyInfo(lpObj->m_Index);	// dump 14064FE13
}

void CUnityBattleField::DGAnsCopyCharacterInfo(int aIndex, BYTE result, BYTE subResult)
{
	if (!ObjectMaxRange(aIndex))
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if ( lpObj->Type != OBJ_USER )
	{
		return;
	}

	if ( result != TRUE )
	{
		GSProtocol.GCServerMsgStringSend(Lang.GetText(gObj[aIndex].m_iLangID,630), aIndex, 1);
		g_Log.Add("[UBF][DGAnsCopyCharcterInfo][%s][%s] Character Move(Copy Fail) Result: %d (2,3:Fail), ErrCode: %d (2:No UserInfo / 3: No CharSlot)",
			lpObj->AccountID, lpObj->Name, result, subResult);
		return;
	}

	GSProtocol.GCServerMsgStringSend(Lang.GetText(gObj[aIndex].m_iLangID,629), aIndex, 1);
	g_Log.Add( "[UBF][DGAnsCopyCharcterInfo][%s][%s] Character Move(Copy) Result: %d (1:Succes) ",
		lpObj->AccountID, lpObj->Name, result);

	g_Log.Add("[UBF][DGAnsCopyCharcterInfo][Copy Complete][%s][%s] CharInfoSave : Class=%d Level=%d LVPoint=%d Exp=%I64d Str=%d Dex=%d Vit=%d Energy=%d Leadership:%d Map=%d Pk=%d",
		lpObj->AccountID, lpObj->Name, lpObj->m_PlayerData->DbClass, lpObj->Level, lpObj->m_PlayerData->LevelUpPoint, lpObj->m_PlayerData->Experience, lpObj->m_PlayerData->Strength, lpObj->m_PlayerData->Dexterity,
		lpObj->m_PlayerData->Vitality, lpObj->m_PlayerData->Energy, lpObj->Leadership, lpObj->MapNumber, lpObj->m_PK_Level);
	gObjItemTextSave(lpObj);
	gObjMagicTextSave(lpObj);

	g_Log.Add("[UBF][DGAnsCopyCharacterInfo][%s][%s] Copy Infomation End", lpObj->AccountID, lpObj->Name);
}

void CUnityBattleField::GDReqCheckJoinedUnityBattleField(int aIndex, int IsUnityBattleFieldServer, BYTE ObServerMode)
{
	if (!ObjectMaxRange(aIndex))
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if ( lpObj->Type != OBJ_USER )
	{
		return;
	}

	PMSG_REQ_UBF_ACCOUNT_USERINFO pMsg;
	memcpy(pMsg.szAccountID, lpObj->AccountID, MAX_ACCOUNT_LEN+1);
	memcpy(pMsg.szName, lpObj->Name, MAX_ACCOUNT_LEN+1);

	pMsg.iUserIndex = aIndex;
	pMsg.iServerCode = g_ConfigRead.server.GetGameServerCode() / 20;
	pMsg.IsUnityBattleFieldServer = g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE ? TRUE : FALSE;
	pMsg.btObserverMode = ObServerMode;
	
	PHeadSubSetB((LPBYTE)&pMsg, 0xF3, 0x01, sizeof(pMsg));
	wsDataCli.DataSend((char *)&pMsg, pMsg.h.size);
}
void CUnityBattleField::DGAnsCheckJoinedUnityBattleField(int aIndex, BYTE btRegisterState)
{
	if (!ObjectMaxRange(aIndex))
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if ( lpObj->Type != OBJ_USER )
	{
		return;
	}

	if ( btRegisterState == TRUE )
	{
		lpObj->m_PlayerData->m_JoinUnityBattle = true;
		g_PersonalStore.CloseStore(lpObj->m_Index);
	}

	else
	{
		lpObj->m_PlayerData->m_JoinUnityBattle = false;
	}

	PMSG_ANS_UBF_INFO pMsg;
	PHeadSubSetB((LPBYTE)&pMsg, 0xCD, 0x01, sizeof(pMsg));
	pMsg.btResult = btRegisterState;

	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, pMsg.h.size);
}

void CUnityBattleField::GDObserverLogoutManager()
{
	for (int n = g_ConfigRead.server.GetObjectStartUserIndex(); n < g_ConfigRead.server.GetObjectMax(); n++)
	{
		LPOBJ lpObj = &gObj[n];

		if ( gObjIsConnected(n) == TRUE && lpObj->Type == OBJ_USER )
		{
			this->GDReqCheckJoinedUnityBattleField(n, g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE ? TRUE : FALSE, TRUE);
		}
	}
}

void CUnityBattleField::GDReqCancelUnityBattleField(int aIndex, BYTE btCancelType)
{
	if (!ObjectMaxRange(aIndex))
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if ( lpObj->Type != OBJ_USER )
	{
		return;
	}

	if ( g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE )
	{
		g_Log.Add("[UBF][GDReqCancelUnityBattleField][%s][%s] In UBF, Can not be canceled", lpObj->AccountID, lpObj->Name);
		GSProtocol.GCServerMsgStringSend(Lang.GetText(gObj[aIndex].m_iLangID,628), aIndex, 1);
		return;
	}

	PMSG_UBF_REQ_CANCEL_REGISTER_USER pMsg;
	memcpy(pMsg.szAccountID, lpObj->AccountID, MAX_ACCOUNT_LEN+1);
	memcpy(pMsg.szName, lpObj->Name, MAX_ACCOUNT_LEN+1);
	pMsg.iUserIndex = aIndex;
	pMsg.ServerCode = g_ConfigRead.server.GetGameServerCode() / 20;
	pMsg.btCanceled = btCancelType;

	PHeadSubSetB((LPBYTE)&pMsg, 0xF3, 0x07, sizeof(pMsg));
	wsDataCli.DataSend((char *)&pMsg, pMsg.h.size);;
	
	g_Log.Add("[UBF][GDReqCancelUnityBattleField][%s][%s] Request to Cancel UBF",
		lpObj->AccountID, lpObj->Name);
}

// S22 IGC.GameServer_R_dump.exe sub_140650400 (from CGPCharDel, cancel type 2): the UBF registration of a deleted character
void CUnityBattleField::GDReqCancelUnityBattleField(int aIndex, BYTE btCancelType, const char *name)
{
	if (!ObjectMaxRange(aIndex))
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if ( lpObj->Type != OBJ_USER )
	{
		return;
	}

	// dump 14065045B (sub_1406AF1A0): the quotes of the deleted character name are doubled for the SQL of the DataServer
	char szName[256];

	if ( name == NULL )
	{
		// dump 140650464..140650484: the IP of the user (PlayerData+8) and the account
		g_Log.Add("[UBF][GDReqCancelUnityBattleField][%s][%s][ANTI-HACK] Attempt SQL inject", lpObj->m_PlayerData->Ip_addr, lpObj->AccountID);
		return;
	}

	memset(szName, 0, sizeof(szName));
	memcpy(szName, name, MAX_ACCOUNT_LEN);
	SQLQuoteEscape(szName, sizeof(szName));

	if ( g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE )
	{
		g_Log.Add("[UBF][GDReqCancelUnityBattleField][%s][%s] In UBF, Can not be canceled", lpObj->AccountID, lpObj->Name);
		GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID,628), aIndex, 1);
		return;
	}

	PMSG_UBF_REQ_CANCEL_REGISTER_USER pMsg;
	memcpy(pMsg.szAccountID, lpObj->AccountID, MAX_ACCOUNT_LEN+1);
	memcpy(pMsg.szName, szName, MAX_ACCOUNT_LEN);
	pMsg.szName[MAX_ACCOUNT_LEN] = 0;
	pMsg.iUserIndex = aIndex;
	pMsg.ServerCode = g_ConfigRead.server.GetGameServerCode() / 20;
	pMsg.btCanceled = btCancelType;

	// dump 14065050F: F3:07 (DataServer GDReqBattleCoreCancel) as the variant without name; F3:06 is the UBF reward request
	PHeadSubSetB((LPBYTE)&pMsg, 0xF3, 0x07, sizeof(pMsg));
	wsDataCli.DataSend((char *)&pMsg, pMsg.h.size);;
	
	g_Log.Add("[UBF][GDReqCancelUnityBattleField][%s][%s] Request to Cancel UBF",
		lpObj->AccountID, lpObj->Name);
}

void CUnityBattleField::DGAnsCancelUnityBattleField(int aIndex, BYTE aCanceledResult, BYTE deletedResult)
{
	if (!ObjectMaxRange(aIndex))
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if ( lpObj->Type != OBJ_USER )
	{
		return;
	}

	if ( aCanceledResult == TRUE )
	{
		GSProtocol.GCServerMsgStringSend(Lang.GetText(gObj[aIndex].m_iLangID,627), aIndex, 1);
		lpObj->m_PlayerData->m_JoinUnityBattle = false;
	}

	g_Log.Add("[UBF][DGAnsCancelUnityBattleField][%s][%s] Answer CancelUnityBattleField CancelResult:%d (1:Success), deleteResult:%d (1:Success) ",
		lpObj->AccountID, lpObj->Name, aCanceledResult, deletedResult);

	PMSG_ANS_UBF_CANCEL pResult;
	PHeadSubSetB((LPBYTE)&pResult, 0xCD, 0x07, sizeof(pResult));
	pResult.btResult = aCanceledResult;

	IOCP.DataSend(aIndex, (LPBYTE)&pResult, pResult.h.size);
}

void CUnityBattleField::GDReqGetRealNameAndServerCode(int aIndex)
{
	if (!ObjectMaxRange(aIndex))
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if ( lpObj->Type != OBJ_USER )
	{
		return;
	}

	if ( g_ConfigRead.server.GetServerType() != SERVER_BATTLECORE )
	{
		return;
	}

	PMSG_REQ_GET_UBF_REAL_NAME pMsg;
	pMsg.iUserIndex = aIndex;
	memcpy(pMsg.szUBFName, gObj[aIndex].Name, MAX_ACCOUNT_LEN+1);

	PHeadSubSetB((LPBYTE)&pMsg, 0xF3, 0x08, sizeof(pMsg));
	wsDataCli.DataSend((char *)&pMsg, pMsg.h.size);
}

void CUnityBattleField::DGAnsGetRealNameAndServerCode(int aIndex, int nServerCodeOfHomeWorld)
{

}

// dump 140650760: the client byte (CD:06) is the contents type; +0x0C (battle kind) is always 0
void CUnityBattleField::GDReqUBFGetReward(int aIndex, BYTE btContentsType)
{
	if (!ObjectMaxRange(aIndex))
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if ( lpObj->Type != OBJ_USER )
	{
		return;
	}

	if ( gObjIsConnected(aIndex) == FALSE )
	{
		return;
	}

	if (g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE)
	{
		return;
	}

	PMSG_REQ_UBF_GET_REWARD pMsg;
	memset(&pMsg, 0, sizeof(pMsg));
	pMsg.iUserIndex = aIndex;
	pMsg.iServerCode = g_ConfigRead.server.GetGameServerCode() / 20;
	pMsg.btBattleKind = 0;
	pMsg.btContentsType = btContentsType;
	memcpy(pMsg.szName, lpObj->Name, MAX_ACCOUNT_LEN+1);

	PHeadSubSetB((LPBYTE)&pMsg, 0xF3, 0x06, sizeof(pMsg));
	wsDataCli.DataSend((char *)&pMsg, pMsg.h.size);

	g_Log.Add("[UBF][GDReqUBFGetReward][%d][%s][%s] UnityBattleField is asking WinnerItem ContentsType:%d (1: CCF, 2: DSF, 3: CC_Normal, 4: DSN_Normal 9: All_Contents)",
		aIndex, lpObj->AccountID, lpObj->Name, btContentsType);
}

void CUnityBattleField::DGAnsSetReceivedWinnerItem(int aIndex, BYTE btReturn)
{
	if (!ObjectMaxRange(aIndex))
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if ( lpObj->Type != OBJ_USER )
	{
		return;
	}

	if ( gObjIsConnected(aIndex) == FALSE )
	{
		return;
	}

	if (btReturn == TRUE)
	{
		g_Log.Add("[UBF][DGAnsSetReceivedWinnerItem] Index:%d ID:%s Name:%s Received WinnerItem Success",
			aIndex, lpObj->AccountID, lpObj->Name);
	}

	else
	{
		g_Log.Add("[UBF][DGAnsSetReceivedWinnerItem] Index:%d ID:%s Name:%s WinnerItem Failed to complete the process ErrCode :%d",
			aIndex, lpObj->AccountID, lpObj->Name, btReturn);
	}
}

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

