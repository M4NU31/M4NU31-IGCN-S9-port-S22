//////////////////////////////////////////////////////////////////////
// CharacterItemDrop.cpp
#include "stdafx.h"
#include "CharacterItemDrop.h"
#include "user.h"
#include "gObjMonster.h"
#include "GameMain.h"
#include "ExpManager.h"
#include "MapClass.h"
#include "configread.h"
#include "LargeRand.h"
#include "winutil.h"
#include "TLog.h"

CCharacterItemDrop g_CharacterItemDrop;

CCharacterItemDrop::CCharacterItemDrop()
{
}

CCharacterItemDrop::~CCharacterItemDrop()
{
}

void CCharacterItemDrop::LoadFile(char * szFile)
{
	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	this->m_System = _tagLimitDropSystem();

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("[CharacterItemDrop] Error loading %s file (%s)", szFile, res.description());
		return;
	}

	pugi::xml_node main = file.child("CharacterItemDrop");
	g_ItemDropControl.ReadLimitDropSystem(&main, this->m_System, "CharacterItemDrop");

	g_Log.Add("[CharacterItemDrop] File load completed.");
}

// not on the BattleCore and instance servers
bool CCharacterItemDrop::IsServerActive()
{
	int iServerType = g_ConfigRead.server.GetServerType();

	return iServerType != SERVER_BATTLECORE && iServerType != SERVER_INSTANCE;
}

void CCharacterItemDrop::MonsterDie(LPOBJ lpMonster)
{
	if (this->m_System.bEnable == false || this->IsServerActive() == false)
	{
		return;
	}

	int aIndex = gObjMonsterTopHitDamageUser(lpMonster);

	if (ObjectMaxRange(aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (gParty.GetCount(lpObj->PartyNumber) > 0)
	{
		this->PartyDrop(lpMonster, lpObj);
		return;
	}

	int iDropID = this->DrawDropID(lpMonster, lpObj);

	if (iDropID == -1)
	{
		return;
	}

	g_ItemDropControl.CreateLimitDropItem(lpObj, this->m_System, iDropID, "CharacterItemDrop");
	g_Log.Add("[CharacterItemDrop] Drop Item (Solo) [%s]: [%s][%s] DropID:%d", lpMonster->Name, lpObj->AccountID, lpObj->Name, iDropID);

	if (this->IsCountOnPickUp() == false)
	{
		this->AddCount(lpObj, iDropID);
	}
}

// each party member on the map of the top damage user within the party exp range and out of the safe zone
void CCharacterItemDrop::PartyDrop(LPOBJ lpMonster, LPOBJ lpObj)
{
	if (lpObj->PartyNumber < 0)
	{
		return;
	}

	for (int i = 0; i < MAX_USER_IN_PARTY; i++)
	{
		int iMember = gParty.m_PartyS[lpObj->PartyNumber].Number[i];

		if (ObjectMaxRange(iMember) == false)
		{
			continue;
		}

		LPOBJ lpMember = &gObj[iMember];

		if (lpMember->MapNumber != lpObj->MapNumber || gObjCalDistance(lpMember, lpObj) > g_ExpManager.GetPartyExpGainRange() ||
			(MapC[lpMember->MapNumber].GetAttr(lpMember->X, lpMember->Y) & 1) != 0)
		{
			continue;
		}

		int iDropID = this->DrawDropID(lpMonster, lpMember);

		if (iDropID == -1)
		{
			continue;
		}

		g_ItemDropControl.CreateLimitDropItem(lpMember, this->m_System, iDropID, "CharacterItemDrop");
		g_Log.Add("[CharacterItemDrop] Drop Item (Party) [%s]: [%s][%s] DropID:%d", lpMonster->Name, lpMember->AccountID, lpMember->Name, iDropID);

		if (this->IsCountOnPickUp() == false)
		{
			this->AddCount(lpMember, iDropID);
		}
	}
}

// the first DropID (ascending) of the monster whose rate draw passes and the limit still allows
int CCharacterItemDrop::DrawDropID(LPOBJ lpMonster, LPOBJ lpObj)
{
	for (std::map<int, std::map<int, int> >::iterator it = this->m_System.mapMonsters.begin(); it != this->m_System.mapMonsters.end(); it++)
	{
		std::map<int, int>::iterator itMonster = it->second.find(lpMonster->Class);

		if (itMonster == it->second.end())
		{
			continue;
		}

		if ((int)(GetLargeRand() % 1000000) < itMonster->second &&
			(this->m_System.nCheckType == CHARDROP_CHECK_OBTAIN || this->CanDrop(lpObj, it->first) == true))
		{
			return it->first;
		}
	}

	return -1;
}

bool CCharacterItemDrop::CanDrop(LPOBJ lpObj, int iDropID)
{
	if (this->IsServerActive() == false || lpObj->Type != OBJ_USER || lpObj->m_PlayerData->m_bCharacterItemDropLoaded == false)
	{
		return false;
	}

	std::map<int, _tagLimitDropItem>::iterator itItem = this->m_System.mapItems.find(iDropID);

	if (itItem == this->m_System.mapItems.end())
	{
		return false;
	}

	std::map<int, CHARACTER_ITEM_DROP_COUNT>::iterator it = lpObj->m_PlayerData->m_mapCharacterItemDrop.find(iDropID);

	return it == lpObj->m_PlayerData->m_mapCharacterItemDrop.end() || it->second.iCount < itItem->second.nMaxCount;
}

bool CCharacterItemDrop::CanLoot(LPOBJ lpObj, int iDropID)
{
	if (this->m_System.bEnable == false || this->IsServerActive() == false || lpObj->Type != OBJ_USER ||
		lpObj->m_PlayerData->m_bCharacterItemDropLoaded == false)
	{
		return false;
	}

	std::map<int, _tagLimitDropItem>::iterator itItem = this->m_System.mapItems.find(iDropID);

	if (itItem == this->m_System.mapItems.end())
	{
		return false;
	}

	if (this->m_System.nCheckType == CHARDROP_CHECK_DROP_FOR)
	{
		return true;
	}

	std::map<int, CHARACTER_ITEM_DROP_COUNT>::iterator it = lpObj->m_PlayerData->m_mapCharacterItemDrop.find(iDropID);

	return it == lpObj->m_PlayerData->m_mapCharacterItemDrop.end() || it->second.iCount < itItem->second.nMaxCount;
}

void CCharacterItemDrop::PickUp(LPOBJ lpObj, int iDropID)
{
	if (this->IsCountOnPickUp() == true)
	{
		this->AddCount(lpObj, iDropID);
	}
}

void CCharacterItemDrop::CancelPickUp(LPOBJ lpObj, int iDropID)
{
	if (this->IsCountOnPickUp() == true)
	{
		this->SubCount(lpObj, iDropID);
	}
}

void CCharacterItemDrop::AddCount(LPOBJ lpObj, int iDropID)
{
	if (this->IsServerActive() == false || lpObj->Type != OBJ_USER || lpObj->m_PlayerData->m_bCharacterItemDropLoaded == false)
	{
		return;
	}

	std::map<int, _tagLimitDropItem>::iterator itItem = this->m_System.mapItems.find(iDropID);

	if (itItem == this->m_System.mapItems.end())
	{
		return;
	}

	CHARACTER_ITEM_DROP_COUNT & Count = lpObj->m_PlayerData->m_mapCharacterItemDrop[iDropID];	// a new entry starts at 0

	Count.iCount = min(Count.iCount + 1, itItem->second.nMaxCount);
	Count.bChanged = true;
}

void CCharacterItemDrop::SubCount(LPOBJ lpObj, int iDropID)
{
	if (this->IsServerActive() == false || lpObj->Type != OBJ_USER || lpObj->m_PlayerData->m_bCharacterItemDropLoaded == false ||
		this->m_System.mapItems.find(iDropID) == this->m_System.mapItems.end())
	{
		return;
	}

	std::map<int, CHARACTER_ITEM_DROP_COUNT>::iterator it = lpObj->m_PlayerData->m_mapCharacterItemDrop.find(iDropID);

	if (it != lpObj->m_PlayerData->m_mapCharacterItemDrop.end())
	{
		it->second.iCount = max(it->second.iCount - 1, 0);
		it->second.bChanged = true;
	}
}

void CCharacterItemDrop::GDReqLoad(LPOBJ lpObj)
{
	if (this->IsServerActive() == false || lpObj->Type != OBJ_USER || lpObj->m_PlayerData->m_bCharacterItemDropLoaded == true)
	{
		return;
	}

	PMSG_REQ_CHARACTER_ITEM_DROP_LOAD pMsg;
	PHeadSubSetB((LPBYTE)&pMsg, 0x4E, 0x10, sizeof(pMsg));
	pMsg.aIndex = lpObj->m_Index;
	pMsg.iCharacterId = lpObj->m_PlayerData->m_iCharacterDbNumber;

	wsExDbCli.DataSend((char *)&pMsg, pMsg.h.size);
}

void CCharacterItemDrop::DGAnsLoad(PMSG_ANS_CHARACTER_ITEM_DROP_LOAD * lpMsg)
{
	if (this->IsServerActive() == false || ObjectMaxRange(lpMsg->aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[lpMsg->aIndex];

	if (lpObj->Type != OBJ_USER || lpObj->m_PlayerData->m_bCharacterItemDropLoaded == true)
	{
		return;
	}

	lpObj->m_PlayerData->m_mapCharacterItemDrop.clear();

	for (int i = 0; i < lpMsg->iCount && i < MAX_CHARACTER_ITEM_DROP_COUNT; i++)
	{
		CHARACTER_ITEM_DROP_COUNT Count;
		Count.iCount = lpMsg->Data[i].iCount;
		Count.bChanged = false;

		lpObj->m_PlayerData->m_mapCharacterItemDrop.insert(std::pair<int, CHARACTER_ITEM_DROP_COUNT>(lpMsg->Data[i].iDropID, Count));
	}

	lpObj->m_PlayerData->m_bCharacterItemDropLoaded = true;

	g_Log.Add("[CharacterItemDrop][%s][%s] Load Character ItemDrop Info [Count:%d]", lpObj->AccountID, lpObj->Name,
		lpObj->m_PlayerData->m_mapCharacterItemDrop.size());
}

// the changed counts only
void CCharacterItemDrop::GDReqSave(LPOBJ lpObj)
{
	if (this->IsServerActive() == false || lpObj->Type != OBJ_USER || lpObj->m_PlayerData->m_bCharacterItemDropLoaded == false)
	{
		return;
	}

	BYTE btBuffer[sizeof(PMSG_REQ_CHARACTER_ITEM_DROP_SAVE) + sizeof(CHARACTER_ITEM_DROP_DS) * MAX_CHARACTER_ITEM_DROP_COUNT];
	PMSG_REQ_CHARACTER_ITEM_DROP_SAVE * lpMsg = (PMSG_REQ_CHARACTER_ITEM_DROP_SAVE *)btBuffer;
	CHARACTER_ITEM_DROP_DS * lpData = (CHARACTER_ITEM_DROP_DS *)(btBuffer + sizeof(PMSG_REQ_CHARACTER_ITEM_DROP_SAVE));

	memset(btBuffer, 0, sizeof(PMSG_REQ_CHARACTER_ITEM_DROP_SAVE));
	lpMsg->iCharacterId = lpObj->m_PlayerData->m_iCharacterDbNumber;

	for (std::map<int, CHARACTER_ITEM_DROP_COUNT>::iterator it = lpObj->m_PlayerData->m_mapCharacterItemDrop.begin();
		it != lpObj->m_PlayerData->m_mapCharacterItemDrop.end() && lpMsg->iCount < MAX_CHARACTER_ITEM_DROP_COUNT; it++)
	{
		if (it->second.bChanged == false)
		{
			continue;
		}

		it->second.bChanged = false;
		lpData[lpMsg->iCount].iDropID = it->first;
		lpData[lpMsg->iCount].iCount = it->second.iCount;
		lpMsg->iCount++;
	}

	int iSize = sizeof(PMSG_REQ_CHARACTER_ITEM_DROP_SAVE) + sizeof(CHARACTER_ITEM_DROP_DS) * lpMsg->iCount;
	PHeadSubSetW(btBuffer, 0x4E, 0x11, iSize);

	wsExDbCli.DataSend((char *)btBuffer, iSize);
}

// the daily reset: every online character starts again from 0 (saved as changed)
void CCharacterItemDrop::DGResetAll()
{
	for (int n = g_ConfigRead.server.GetObjectStartUserIndex(); n < g_ConfigRead.server.GetObjectMax(); n++)
	{
		LPOBJ lpObj = &gObj[n];

		if (lpObj->Connected < PLAYER_LOGGED || lpObj->Type != OBJ_USER || lpObj->m_PlayerData->m_bCharacterItemDropLoaded == false)
		{
			continue;
		}

		for (std::map<int, CHARACTER_ITEM_DROP_COUNT>::iterator it = lpObj->m_PlayerData->m_mapCharacterItemDrop.begin();
			it != lpObj->m_PlayerData->m_mapCharacterItemDrop.end(); it++)
		{
			it->second.iCount = 0;
			it->second.bChanged = true;
		}
	}

	g_Log.Add("[CharacterItemDrop] drop limits reset");
}
