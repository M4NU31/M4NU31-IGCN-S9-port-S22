//////////////////////////////////////////////////////////////////////
// MonsterKillCount.cpp
// S22: kill count per monster and character (MuOnline.dbo.C_Monster_KillCount), loaded when the character joins and
// saved every SaveDelay seconds / on character save (GameServer dump 140547010 / 1405470C0, DataServer head FE)
#include "StdAfx.h"
#include "user.h"
#include "MonsterKillCount.h"
#include "DSProtocol.h"
#include "TLog.h"
#include "configread.h"
#include "GameMain.h"
#include "winutil.h"

CKillCountMng g_KillCountMng;

CKillCountMng::CKillCountMng()
{
	memset(this->m_bMonsterEnable, 0, sizeof(this->m_bMonsterEnable));
	this->m_iSaveDelay = 120;
}

CKillCountMng::~CKillCountMng()
{

}

void CKillCountMng::ReadConfig(LPSTR szFile)
{
	memset(this->m_bMonsterEnable, 0, sizeof(this->m_bMonsterEnable));
	this->m_iSaveDelay = 120;

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("Error loading %s file (%s)", szFile, res.description());
		return;
	}

	pugi::xml_node main = file.child("MonsterKillCount");

	this->m_iSaveDelay = main.attribute("SaveDelay").as_int(120);

	for (pugi::xml_node monster = main.child("Monster"); monster; monster = monster.next_sibling())
	{
		int iMonsterIndex = monster.attribute("Index").as_int(-1);

		if (iMonsterIndex >= 0 && iMonsterIndex < MAX_MONSTER_TYPE)
		{
			this->m_bMonsterEnable[iMonsterIndex] = monster.attribute("Enable").as_bool();
		}
	}
}

void CKillCountMng::CheckMonsterKillCount(int monsterid, LPOBJ lpObj)	// dump 1405474F0
{
	if (g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE)	// dump 1405474F6
	{
		return;
	}

	if (monsterid < 0 || monsterid >= MAX_MONSTER_TYPE || this->m_bMonsterEnable[monsterid] == false)
	{
		return;
	}

	if (lpObj->Type != OBJ_USER || lpObj->m_PlayerData->m_bMonsterKillCountLoaded == false)
	{
		return;
	}

	std::map<int, int> & mapKillCount = lpObj->m_PlayerData->m_mapMonsterKillCount;

	if (mapKillCount.find(monsterid) == mapKillCount.end() && mapKillCount.size() >= MAX_MONSTER_KILLCOUNT_DATA)
	{
		return;
	}

	mapKillCount[monsterid]++;
	lpObj->m_PlayerData->m_bMonsterKillCountChanged = true;
}

void CKillCountMng::Run(LPOBJ lpObj)
{
	if (lpObj->Type != OBJ_USER || lpObj->m_PlayerData->m_bMonsterKillCountChanged == false)
	{
		return;
	}

	if (time(NULL) - lpObj->m_PlayerData->m_tMonsterKillCountSaveTime >= this->m_iSaveDelay)
	{
		this->GDReqSave(lpObj);
	}
}

void CKillCountMng::GDReqLoad(int aIndex)
{
	if (g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE || ObjectMaxRange(aIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER || lpObj->m_PlayerData->m_bMonsterKillCountLoaded == true)
	{
		return;
	}

	PMSG_REQ_MONSTER_KILLCOUNT_LOAD pMsg;

	PHeadSubSetB((LPBYTE)&pMsg, 0xFE, 0x00, sizeof(pMsg));
	pMsg.aIndex = aIndex;
	pMsg.DbNumber = lpObj->m_PlayerData->m_iCharacterDbNumber;

	wsDataCli.DataSend((char *)&pMsg, pMsg.h.size);
}

void CKillCountMng::DGAnsLoad(PMSG_ANS_MONSTER_KILLCOUNT_LOAD * lpMsg)
{
	if (g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE || ObjectMaxRange(lpMsg->aIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpObj = &gObj[lpMsg->aIndex];

	if (lpObj->Type != OBJ_USER || lpObj->Connected != PLAYER_PLAYING || lpObj->m_PlayerData->m_bMonsterKillCountLoaded == true)
	{
		return;
	}

	lpObj->m_PlayerData->m_mapMonsterKillCount.clear();

	for (int i = 0; i < lpMsg->Count && i < MAX_MONSTER_KILLCOUNT_DATA; i++)
	{
		lpObj->m_PlayerData->m_mapMonsterKillCount[lpMsg->Data[i].MonsterIndex] = lpMsg->Data[i].KillCount;
	}

	lpObj->m_PlayerData->m_tMonsterKillCountSaveTime = time(NULL);
	lpObj->m_PlayerData->m_bMonsterKillCountLoaded = true;

	g_Log.Add("[MonsterKillCount][%s][%s] Load MonsterKillCount Info [Count:%d]", lpObj->AccountID, lpObj->Name, lpObj->m_PlayerData->m_mapMonsterKillCount.size());
}

void CKillCountMng::GDReqSave(LPOBJ lpObj)
{
	if (lpObj->Type != OBJ_USER || lpObj->m_PlayerData->m_bMonsterKillCountLoaded == false || lpObj->m_PlayerData->m_bMonsterKillCountChanged == false)
	{
		return;
	}

	PMSG_REQ_MONSTER_KILLCOUNT_SAVE pMsg;

	pMsg.DbNumber = lpObj->m_PlayerData->m_iCharacterDbNumber;
	pMsg.Count = 0;

	for (std::map<int, int>::iterator it = lpObj->m_PlayerData->m_mapMonsterKillCount.begin(); it != lpObj->m_PlayerData->m_mapMonsterKillCount.end() && pMsg.Count < MAX_MONSTER_KILLCOUNT_DATA; it++)
	{
		pMsg.Data[pMsg.Count].MonsterIndex = it->first;
		pMsg.Data[pMsg.Count].KillCount = it->second;
		pMsg.Count++;
	}

	int iSize = sizeof(pMsg) - sizeof(pMsg.Data) + pMsg.Count * sizeof(MONSTER_KILLCOUNT_DATA);

	PHeadSubSetW((LPBYTE)&pMsg, 0xFE, 0x01, iSize);

	wsDataCli.DataSend((char *)&pMsg, iSize);

	lpObj->m_PlayerData->m_bMonsterKillCountChanged = false;
	lpObj->m_PlayerData->m_tMonsterKillCountSaveTime = time(NULL);
}
