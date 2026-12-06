//////////////////////////////////////////////////////////////////////
// StatsSystem.cpp
// S22 Plugins\StatsSystem.xml (dump CStatsSystem, see StatsSystem.h for the file format)
#include "stdafx.h"
#include "StatsSystem.h"
#include "user.h"
#include "TLog.h"
#include "configread.h"
#include "GameMain.h"
#include "winutil.h"
#include "MonsterAttr.h"
#include "NoticeSystem.h"
#include "VipSys.h"
#include "SProtocol.h"
#include "GMMng.h"
#include "BagManager.h"

CStatsSystem g_StatsSystem;	// dump 141A46080 (static init 14049D680, destructor 14049D760)

CStatsSystem::CStatsSystem()
{
	this->m_bEnable = false;

	for (int i = 0; i < MAX_STATS_SYSTEM_SECTION; i++)
	{
		this->m_Section[i].bEnabled = false;
		this->m_Section[i].iEventBagReward = -1;
		this->m_Command[i].iId = 0;
		memset(this->m_Command[i].btRGB, 0, sizeof(this->m_Command[i].btRGB));
	}
}

CStatsSystem::~CStatsSystem()
{
}

// dump 14049D7B0: the commands, the titles and the switch keep their values
void CStatsSystem::ClearSections()
{
	for (int i = 0; i < MAX_STATS_SYSTEM_SECTION; i++)
	{
		this->m_Section[i].bEnabled = false;
		this->m_Section[i].iEventBagReward = -1;
		this->m_Section[i].vtData.clear();
	}
}

// dump 14049D8E0
void CStatsSystem::Load(LPSTR szFile)
{
	this->ClearSections();

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		return;	// dump 14049D965: no message, Enabled keeps its value
	}

	pugi::xml_node main = file.child("StatsSystem");

	for (pugi::xml_node command = main.child("Commands").child("Command"); command; command = command.next_sibling())
	{
		int iId = command.attribute("Id").as_int(0);

		// the dump indexes the 8 command slots with Id without a check
		if (iId < 0 || iId >= MAX_STATS_SYSTEM_SECTION)
		{
			g_Log.MsgBox("StatsSystem. Invalid Command ID %d", iId);
			continue;
		}

		STATS_SYSTEM_COMMAND * lpCommand = &this->m_Command[iId];

		lpCommand->iId = iId;
		lpCommand->strMessage = command.attribute("Message").as_string("");
		lpCommand->strTag = command.attribute("Tag").as_string("");

		std::string strRGB = command.attribute("RGB").as_string("");	// boost char_separator ";", empty tokens dropped, std::stoi
		size_t iPos = 0;
		int iColor = 0;

		while (iColor < 3 && iPos < strRGB.size())
		{
			size_t iEnd = strRGB.find(';', iPos);

			if (iEnd == std::string::npos)
			{
				iEnd = strRGB.size();
			}

			if (iEnd > iPos)
			{
				lpCommand->btRGB[iColor++] = (BYTE)atoi(strRGB.substr(iPos, iEnd - iPos).c_str());
			}

			iPos = iEnd + 1;
		}
	}

	for (pugi::xml_node section = main.child("StatsInfo").child("Section"); section; section = section.next_sibling())
	{
		int iId = section.attribute("Id").as_int(0);

		if (iId < 0 || iId >= MAX_STATS_SYSTEM_SECTION)
		{
			g_Log.MsgBox("StatsSystem. Invalid Section ID");	// dump 14049E18F: the load stops, Enabled keeps its value
			return;
		}

		STATS_SYSTEM_SECTION * lpSection = &this->m_Section[iId];

		lpSection->bEnabled = section.attribute("Enabled").as_bool(false);
		lpSection->iEventBagReward = section.attribute("EventBagReward").as_int(0);
		lpSection->strTitle = section.attribute("Title").as_string("");

		for (pugi::xml_node data = section.child("Data"); data; data = data.next_sibling())
		{
			STATS_SYSTEM_DATA Data;

			Data.iSection = data.attribute("Section").as_int(0);
			Data.iIndex = data.attribute("Index").as_int(0);
			Data.iCount = data.attribute("Count").as_int(0);
			Data.iAwardVIP = data.attribute("AwardVIP").as_int(0);
			Data.iVIPTime = data.attribute("VIPTime").as_int(0);
			Data.iCoinType = data.attribute("CoinType").as_int(0);
			Data.iCoinValue = data.attribute("CoinValue").as_int(0);
			Data.iEventBagReward = data.attribute("EventBagReward").as_int(0);

			lpSection->vtData.push_back(Data);
		}
	}

	this->m_bEnable = main.attribute("Enabled").as_bool(false);	// dump 14049E128
}

// dump 14049E1B0: section 0 counts the kills of the monster class iIndex, the other sections ignore iIndex
void CStatsSystem::AddCount(int aIndex, int iSection, int iIndex)
{
	if (this->m_bEnable == false)
	{
		return;
	}

	if (iSection < 0 || iSection >= MAX_STATS_SYSTEM_SECTION)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER)
	{
		return;
	}

	STATS_SYSTEM_SECTION * lpSection = &this->m_Section[iSection];

	if (lpSection->bEnabled == false)
	{
		return;
	}

	std::vector<STATS_SYSTEM_USER_DATA> & vtUser = lpObj->m_PlayerData->m_vtStatsSystem[iSection];

	for (std::vector<STATS_SYSTEM_USER_DATA>::iterator itUser = vtUser.begin(); itUser != vtUser.end(); itUser++)
	{
		if (itUser->bRewarded == true)
		{
			continue;
		}

		// as the dump, the loop goes on after a reward (every <Data> with the same Section counts)
		for (std::vector<STATS_SYSTEM_DATA>::iterator itData = lpSection->vtData.begin(); itData != lpSection->vtData.end(); itData++)
		{
			if (itUser->iSection != itData->iSection)
			{
				continue;
			}

			if (iSection == STATS_SECTION_MONSTER_KILL && iIndex != itData->iIndex)
			{
				continue;
			}

			itUser->iCount++;

			if (itUser->iCount >= itData->iCount)
			{
				this->Reward(aIndex, iSection, itData->iSection);
				itUser->bRewarded = true;
			}
		}
	}
}

// dump 14049E870: every <Data> of the section with that Section id is given
bool CStatsSystem::Reward(int aIndex, int iSection, int iDataSection)
{
	if (this->m_bEnable == false)
	{
		return false;
	}

	LPOBJ lpObj = &gObj[aIndex];
	STATS_SYSTEM_SECTION * lpSection = &this->m_Section[iSection];

	for (std::vector<STATS_SYSTEM_DATA>::iterator it = lpSection->vtData.begin(); it != lpSection->vtData.end(); it++)
	{
		if (it->iSection != iDataSection)
		{
			continue;
		}

		if (it->iAwardVIP > 0)
		{
			GJVipBuy(lpObj->AccountID, it->iAwardVIP, it->iVIPTime);	// dump 14063FBD0 (JoinServer D3)
			g_VipSystem.SetVipForUser(lpObj, it->iAwardVIP);	// dump 1404B6430
			g_Log.AddC(TColor::Pink, "[StatsSystem][%d][%s][%s] VIP Upgrade to Type %d", aIndex, lpObj->AccountID, lpObj->Name,
				g_VipSystem.GetVipLevel(lpObj->m_PlayerData->VipType));	// dump 1404B65F0
		}

		if (it->iCoinValue > 0)
		{
			cManager.CoinAdd(lpObj->m_Index, it->iCoinType, it->iCoinValue, "CStatsSystem::Reward", 502);	// dump CoinMng 1402D3860
			g_Log.AddC(TColor::Pink, "[StatsSystem][%d][%s][%s] Reward %d Coins (Type :%d)", aIndex, lpObj->AccountID, lpObj->Name,
				it->iCoinValue, it->iCoinType);
		}

		if (it->iEventBagReward > 0)
		{
			g_BagManager.SearchAndUseBag(lpObj->m_Index, BAG_EVENT, it->iEventBagReward, lpObj->m_Index);	// dump 14049E9C8: bag type 3, the ItemBagScript event bag
		}

		if (lpSection->iEventBagReward > 0)	// the bag of the section, once per rewarded <Data>
		{
			g_BagManager.SearchAndUseBag(lpObj->m_Index, BAG_EVENT, lpSection->iEventBagReward, lpObj->m_Index);	// dump 14049E9E3: bag type 3 (event bag)
		}
	}

	return false;	// dump: always 0
}

// dump 14049EC50: Index of the first <Data> of section 0 with that Section id
int CStatsSystem::GetMonsterIndex(int iDataSection)
{
	std::vector<STATS_SYSTEM_DATA> & vtData = this->m_Section[STATS_SECTION_MONSTER_KILL].vtData;

	for (std::vector<STATS_SYSTEM_DATA>::iterator it = vtData.begin(); it != vtData.end(); it++)
	{
		if (it->iSection == iDataSection)
		{
			return it->iIndex;
		}
	}

	return 0;
}

// dump 14049EA40 (PChatProc 1405CEF97, after LimitedUseCommand and before ManagementProc): the whole chat text against the
// Tag of every command (std::tolower compare); true when it is a StatsSystem command. The dump does not check Enabled.
bool CStatsSystem::ChatCommand(int aIndex, LPCSTR szText)
{
	int iCommand = -1;

	for (int i = 0; i < MAX_STATS_SYSTEM_SECTION; i++)
	{
		if (_stricmp(this->m_Command[i].strTag.c_str(), szText) == 0)	// dump 14049EC80
		{
			iCommand = i;
			break;
		}
	}

	if (iCommand == -1)
	{
		return false;
	}

	LPOBJ lpObj = &gObj[aIndex];
	STATS_SYSTEM_COMMAND * lpCommand = &this->m_Command[iCommand];
	std::vector<STATS_SYSTEM_USER_DATA> & vtUser = lpObj->m_PlayerData->m_vtStatsSystem[iCommand];
	char szMsg[256];

	if (iCommand == STATS_SECTION_MONSTER_KILL)
	{
		// every monster achievement: Message (monster name, count)
		for (std::vector<STATS_SYSTEM_USER_DATA>::iterator it = vtUser.begin(); it != vtUser.end(); it++)
		{
			LPMONSTER_ATTRIBUTE lpAttr = gMAttr.GetAttr(this->GetMonsterIndex(it->iSection));

			if (lpAttr == NULL)
			{
				continue;
			}

			_snprintf(szMsg, sizeof(szMsg) - 1, lpCommand->strMessage.c_str(), lpAttr->m_Name, it->iCount);
			szMsg[sizeof(szMsg) - 1] = 0;
			g_NoticeSystem.SendColorNotice(aIndex, szMsg, lpCommand->btRGB);	// dump 14040A010
		}
	}
	else
	{
		// the first achievement not rewarded yet: Message (count)
		for (std::vector<STATS_SYSTEM_USER_DATA>::iterator it = vtUser.begin(); it != vtUser.end(); it++)
		{
			if (it->bRewarded == true)
			{
				continue;
			}

			_snprintf(szMsg, sizeof(szMsg) - 1, lpCommand->strMessage.c_str(), it->iCount);
			szMsg[sizeof(szMsg) - 1] = 0;
			g_NoticeSystem.SendColorNotice(aIndex, szMsg, lpCommand->btRGB);	// dump 14040A010
			break;
		}
	}

	return true;
}

// dump 14049E300: one counter at 0 for every <Data> of every section (new character)
void CStatsSystem::ZeroUserDataSet(LPOBJ lpObj)
{
	if (this->m_bEnable == false)
	{
		return;
	}

	for (int i = 0; i < MAX_STATS_SYSTEM_SECTION; i++)
	{
		for (std::vector<STATS_SYSTEM_DATA>::iterator it = this->m_Section[i].vtData.begin(); it != this->m_Section[i].vtData.end(); it++)
		{
			STATS_SYSTEM_USER_DATA User;

			User.iCount = 0;
			User.iGoal = it->iCount;
			User.iSection = it->iSection;
			User.bRewarded = false;

			lpObj->m_PlayerData->m_vtStatsSystem[i].push_back(User);
		}
	}

	g_Log.AddC(TColor::Azure, "(%d)[%s][%s][StatsSystem] Zero User Data Set", lpObj->m_Index, lpObj->AccountID, lpObj->Name);
}

// dump 14049E420: C2 C3:91 with every counter of the character (gObjGameClose and after the zero set)
void CStatsSystem::GDReqSaveUserData(LPOBJ lpObj)
{
	if (this->m_bEnable == false)
	{
		return;
	}

	BYTE btBuffer[0x1000];
	memset(btBuffer, 0, sizeof(btBuffer));

	SDHP_STATS_SYSTEM * lpMsg = (SDHP_STATS_SYSTEM *)btBuffer;
	int iSize = sizeof(SDHP_STATS_SYSTEM);

	memcpy(lpMsg->szName, lpObj->Name, MAX_ACCOUNT_LEN);
	lpMsg->szName[MAX_ACCOUNT_LEN] = 0;

	for (int i = 0; i < MAX_STATS_SYSTEM_SECTION; i++)
	{
		std::vector<STATS_SYSTEM_USER_DATA> & vtUser = lpObj->m_PlayerData->m_vtStatsSystem[i];

		lpMsg->iCount[i] = 0;

		for (std::vector<STATS_SYSTEM_USER_DATA>::iterator it = vtUser.begin(); it != vtUser.end(); it++)
		{
			// the dump has no limit (stack buffer of 0x1000 bytes)
			if (iSize + (int)sizeof(STATS_SYSTEM_ENTRY) > (int)sizeof(btBuffer))
			{
				g_Log.AddC(TColor::Red, "(%d)[%s][%s][StatsSystem] Too many counters to save", lpObj->m_Index, lpObj->AccountID, lpObj->Name);
				break;
			}

			STATS_SYSTEM_ENTRY * lpEntry = (STATS_SYSTEM_ENTRY *)&btBuffer[iSize];

			lpEntry->iSectionIndex = i;
			lpEntry->iCount = it->iCount;
			lpEntry->iGoal = 0;
			lpEntry->iSection = it->iSection;
			lpEntry->btRewarded = it->bRewarded;

			iSize += sizeof(STATS_SYSTEM_ENTRY);
			lpMsg->iCount[i]++;
		}
	}

	lpMsg->aIndex = lpObj->m_Index;	// uninitialized stack value in the dump, not read by the DataServer
	PHeadSubSetW((LPBYTE)lpMsg, 0xC3, 0x91, iSize);

	g_Log.AddC(TColor::Azure, "(%d)[%s][%s][StatsSystem] Send Save User Data Set", lpObj->m_Index, lpObj->AccountID, lpObj->Name);

	wsDataCli.DataSend((char *)btBuffer, iSize);
}

// dump 14049E720 (DSProtocol 1403B2B13): counters of the character, sent by the DataServer after the character info
void CStatsSystem::DGAnsUserData(SDHP_STATS_SYSTEM * lpMsg)
{
	if (this->m_bEnable == false)
	{
		return;
	}

	int aIndex = lpMsg->aIndex;

	if (ObjectMaxRange(aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER)
	{
		return;
	}

	// the dump copies the character name to the received packet (not used afterwards)

	// the dump adds iCount[0..6] only and drops the entries of section 7 (> 6), so the 5th wing counters (and the entries
	// after them) were lost at every login although the save sends the 8 sections and the loader accepts Id 7
	int iEntries = 0;

	for (int i = 0; i < MAX_STATS_SYSTEM_SECTION; i++)
	{
		iEntries += lpMsg->iCount[i];
	}

	int iLoaded = 0;

	if (iEntries > 0)
	{
		STATS_SYSTEM_ENTRY * lpEntry = (STATS_SYSTEM_ENTRY *)((LPBYTE)lpMsg + sizeof(SDHP_STATS_SYSTEM));
		int iMaxEntries = (MAKE_NUMBERW(lpMsg->h.sizeH, lpMsg->h.sizeL) - (int)sizeof(SDHP_STATS_SYSTEM)) / (int)sizeof(STATS_SYSTEM_ENTRY);

		if (iEntries > iMaxEntries)
		{
			iEntries = iMaxEntries;
		}

		for (int i = 0; i < iEntries; i++)
		{
			if (lpEntry[i].iSectionIndex < 0 || lpEntry[i].iSectionIndex >= MAX_STATS_SYSTEM_SECTION)
			{
				continue;
			}

			STATS_SYSTEM_USER_DATA User;

			User.iCount = lpEntry[i].iCount;
			User.iGoal = lpEntry[i].iGoal;
			User.iSection = lpEntry[i].iSection;
			User.bRewarded = lpEntry[i].btRewarded != 0;

			lpObj->m_PlayerData->m_vtStatsSystem[lpEntry[i].iSectionIndex].push_back(User);
			iLoaded++;
		}
	}

	if (iEntries <= 0 || iLoaded == 0)
	{
		this->ZeroUserDataSet(lpObj);	// dump 14049E840
		this->GDReqSaveUserData(lpObj);	// dump 14049E848
		return;
	}

	// the dump only creates the counters of a character without any saved row: the <Data> added to the file later never
	// counted for the characters created before. Their counters start at 0 here (saved with the character).
	for (int i = 0; i < MAX_STATS_SYSTEM_SECTION; i++)
	{
		std::vector<STATS_SYSTEM_USER_DATA> & vtUser = lpObj->m_PlayerData->m_vtStatsSystem[i];

		for (std::vector<STATS_SYSTEM_DATA>::iterator itData = this->m_Section[i].vtData.begin(); itData != this->m_Section[i].vtData.end(); itData++)
		{
			bool bFound = false;

			for (std::vector<STATS_SYSTEM_USER_DATA>::iterator itUser = vtUser.begin(); itUser != vtUser.end(); itUser++)
			{
				if (itUser->iSection == itData->iSection)
				{
					bFound = true;
					break;
				}
			}

			if (bFound == false)
			{
				STATS_SYSTEM_USER_DATA User;

				User.iCount = 0;
				User.iGoal = itData->iCount;
				User.iSection = itData->iSection;
				User.bRewarded = false;

				vtUser.push_back(User);
			}
		}
	}
}
