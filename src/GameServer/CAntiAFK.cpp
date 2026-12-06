//////////////////////////////////////////////////////////////////////
// CAntiAFK.cpp
#include "stdafx.h"
#include "CAntiAFK.h"
#include "user.h"
#include "TLog.h"
#include "configread.h"
#include "TNotice.h"
#include "MapClass.h"
#include "LargeRand.h"

CAntiAFK g_AntiAFK;

CAntiAFK::CAntiAFK()
{
	this->Init();
}

CAntiAFK::~CAntiAFK()
{
}

void CAntiAFK::Init()
{
	this->m_bFileLoad = false;
	this->m_bEnable = false;
	memset(this->m_bMapEnable, 0, sizeof(this->m_bMapEnable));
	this->m_iExecuteMin = -1;
	this->m_iExecuteMax = -1;
	this->m_iPasswordLength = 4;
	this->m_strAlphaNum = "0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ";
	this->m_iNoticeRepeat = -1;
	this->m_iNoticeMax = -1;
	this->m_iKickGate = 17;

	for (int i = 0; i < MAX_ANTIAFK_NOTICE; i++)
	{
		this->m_strNotice[i].clear();
	}
}

// dump 14030DA50: only with Common.ini [Custom] IsGlory (g_ConfigRead +1366, it gates Monsters\MonsterStatCalcCustom.xml too)
void CAntiAFK::Load(LPSTR szFile)
{
	this->Init();

	if (g_ConfigRead.data.common.IsGlory == false)
	{
		return;
	}

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("Error loading %s file [%s]", szFile, res.description());
		return;
	}

	pugi::xml_node main = file.child("AntiAFK");

	this->m_bEnable = main.attribute("Enable").as_bool(false);

	pugi::xml_node maplist = main.child("MapList");

	this->m_iKickGate = maplist.attribute("KickGate").as_int(0);

	for (pugi::xml_node map = maplist.child("Map"); map; map = map.next_sibling())
	{
		int iMapNumber = map.attribute("Number").as_int(0);

		if (iMapNumber < 0 || iMapNumber >= MAX_ANTIAFK_MAP)
		{
			g_Log.MsgBox("[AntiAFK] Wrong Map Number [%d]", iMapNumber);
			continue;
		}

		if (MapNumberCheck(iMapNumber) == FALSE)
		{
			continue;
		}

		this->m_bMapEnable[iMapNumber] = map.attribute("Enable").as_bool(false);
	}

	pugi::xml_node time = main.child("Time");

	this->m_iExecuteMin = time.attribute("ExecuteMin").as_int(0);
	this->m_iExecuteMax = time.attribute("ExecuteMax").as_int(0);
	this->m_iNoticeRepeat = time.attribute("NoticeRepeat").as_int(0);
	this->m_iNoticeMax = time.attribute("NoticeMax").as_int(0);

	pugi::xml_node password = main.child("Password");

	this->m_iPasswordLength = password.attribute("MaxCharacters").as_int(4);
	this->m_strAlphaNum = password.attribute("AlphaNum").as_string("");

	for (pugi::xml_node notice = main.child("NoticeList").child("Notice"); notice; notice = notice.next_sibling())
	{
		int iNotice = notice.attribute("ID").as_int(0);

		if (iNotice < 0 || iNotice >= MAX_ANTIAFK_NOTICE)
		{
			g_Log.MsgBox("[AntiAFK] Wrong Notice ID [%d]", iNotice);
			continue;
		}

		this->m_strNotice[iNotice] = notice.attribute("Text").as_string("");
	}

	this->m_bFileLoad = true;
}

const char * CAntiAFK::GetNotice(int iNotice)
{
	return this->m_strNotice[iNotice].c_str();
}

// dump 14030E110
bool CAntiAFK::IsAntiAFKMap(int iMapNumber)
{
	if (iMapNumber < 0 || iMapNumber >= MAX_ANTIAFK_MAP)
	{
		return false;
	}

	return this->m_bMapEnable[iMapNumber];
}

// dump 14030E2A0: MaxCharacters random characters of AlphaNum
std::string CAntiAFK::MakePassword()
{
	std::string strPassword;

	if (this->m_strAlphaNum.empty() == true)	// the dump divides by the length without a check
	{
		return strPassword;
	}

	for (int i = 0; i < this->m_iPasswordLength; i++)
	{
		strPassword.push_back(this->m_strAlphaNum[rand() % this->m_strAlphaNum.size()]);
	}

	return strPassword;
}

// dump 14030E4D0: notices 3 and 4 with the password, golden center notice
void CAntiAFK::SendPasswordNotice(int aIndex, const std::string & strPassword)
{
	PMSG_NOTICE pNotice;

	TNotice::MakeNoticeMsgEx(&pNotice, 0, (LPSTR)this->GetNotice(ANTIAFK_NOTICE_PASSWORD_1), strPassword.c_str());
	TNotice::SendNoticeToUser(aIndex, &pNotice);

	TNotice::MakeNoticeMsgEx(&pNotice, 0, (LPSTR)this->GetNotice(ANTIAFK_NOTICE_PASSWORD_2), strPassword.c_str());
	TNotice::SendNoticeToUser(aIndex, &pNotice);
}

// dump 14030DE90
void CAntiAFK::Run()
{
	if (this->m_bFileLoad == false || this->m_bEnable == false)
	{
		return;
	}

	for (int n = g_ConfigRead.server.GetObjectStartUserIndex(); n < g_ConfigRead.server.GetObjectMax(); n++)
	{
		LPOBJ lpObj = &gObj[n];

		if (lpObj->Connected < PLAYER_PLAYING || lpObj->m_PlayerData == NULL || lpObj->m_PlayerData->ISBOT == true)
		{
			continue;
		}

		USER_DATA * lpUser = lpObj->m_PlayerData;

		if (lpUser->m_iAntiAFKState == ANTIAFK_STATE_WAIT)
		{
			if (GetTickCount64() >= lpUser->m_dwAntiAFKTime)
			{
				lpUser->m_strAntiAFKPassword = this->MakePassword();
				lpUser->m_dwAntiAFKTime = GetTickCount64() + 1000 * this->m_iNoticeMax;
				lpUser->m_dwAntiAFKNoticeTime = GetTickCount64() + 1000 * this->m_iNoticeRepeat;
				lpUser->m_iAntiAFKState = ANTIAFK_STATE_PASSWORD;
				this->SendPasswordNotice(n, lpUser->m_strAntiAFKPassword);
			}
		}
		else if (lpUser->m_iAntiAFKState == ANTIAFK_STATE_PASSWORD)
		{
			if (GetTickCount64() >= lpUser->m_dwAntiAFKNoticeTime)
			{
				lpUser->m_dwAntiAFKNoticeTime = GetTickCount64() + 1000 * this->m_iNoticeRepeat;
				this->SendPasswordNotice(n, lpUser->m_strAntiAFKPassword);
			}

			if (GetTickCount64() >= lpUser->m_dwAntiAFKTime)
			{
				MsgOutput(n, (char *)this->GetNotice(ANTIAFK_NOTICE_KICK));
				gObjMoveGate(n, this->m_iKickGate);	// the new map resets the state (CheckMap)
			}
		}
	}
}

// dump 14030E130: on every gate move the check starts again on the maps of the list
void CAntiAFK::CheckMap(int aIndex)
{
	if (this->m_bFileLoad == false || this->m_bEnable == false || ObjectMaxRange(aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER || lpObj->m_PlayerData == NULL)
	{
		return;
	}

	if (this->IsAntiAFKMap(lpObj->MapNumber) == true)
	{
		int iSeconds = this->m_iExecuteMin;

		if (this->m_iExecuteMax - this->m_iExecuteMin + 1 > 0)	// dump 1406AFB90
		{
			iSeconds += GetLargeRand() % (this->m_iExecuteMax - this->m_iExecuteMin + 1);
		}

		lpObj->m_PlayerData->m_dwAntiAFKTime = GetTickCount64() + 1000 * iSeconds;
		lpObj->m_PlayerData->m_iAntiAFKState = ANTIAFK_STATE_WAIT;

		g_Log.Add("[AntiAFK][%s][%s] Map[%d] with AntiAFK System. Time:[%d seconds]", lpObj->AccountID, lpObj->Name, lpObj->MapNumber, iSeconds);
	}
	else
	{
		lpObj->m_PlayerData->m_iAntiAFKState = ANTIAFK_STATE_OFF;
		lpObj->m_PlayerData->m_dwAntiAFKTime = 0;
		lpObj->m_PlayerData->m_dwAntiAFKNoticeTime = 0;

		g_Log.Add("[AntiAFK][%s][%s] Map[%d] without AntiAFK System", lpObj->AccountID, lpObj->Name, lpObj->MapNumber);
	}
}

// dump 14030E3A0, Commands.ini AntiAFKCMD <password>
void CAntiAFK::CommandPassword(int aIndex, LPSTR szPassword)
{
	if (this->m_bFileLoad == false || this->m_bEnable == false || ObjectMaxRange(aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER || lpObj->m_PlayerData == NULL)
	{
		return;
	}

	if (lpObj->m_PlayerData->m_iAntiAFKState != ANTIAFK_STATE_PASSWORD)
	{
		MsgOutput(aIndex, (char *)this->GetNotice(ANTIAFK_NOTICE_NOT_ASKED));
		return;
	}

	if (lpObj->m_PlayerData->m_strAntiAFKPassword != std::string((szPassword != NULL) ? szPassword : ""))
	{
		MsgOutput(aIndex, (char *)this->GetNotice(ANTIAFK_NOTICE_WRONG_PASSWORD));
		return;
	}

	g_Log.Add("[AntiAFK][%s][%s] Map[%d] Password OK -> Reset Time", lpObj->AccountID, lpObj->Name, lpObj->MapNumber);
	MsgOutput(aIndex, (char *)this->GetNotice(ANTIAFK_NOTICE_PASSWORD_OK));
	this->CheckMap(aIndex);
}
