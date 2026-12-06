//////////////////////////////////////////////////////////////////////
// CoinStealSystem.cpp
#include "stdafx.h"
#include "user.h"
#include "CoinStealSystem.h"
#include "GMMng.h"
#include "protocol.h"
#include "TLog.h"

CCoinStealSystem g_CoinStealSystem;

CCoinStealSystem::CCoinStealSystem()
{
	this->Init();
}

CCoinStealSystem::~CCoinStealSystem()
{
}

// dump 14009DF80
void CCoinStealSystem::Init()
{
	this->m_bEnable = false;
	this->m_iServerTax = 0;

	for (int i = 0; i < MAX_COINSTEAL_MAP; i++)
	{
		this->m_Map[i].wMapNumber = 0xFFFF;
		this->m_Map[i].iWCoinPercentage = 0;
		this->m_Map[i].iGPPercentage = 0;
		this->m_Map[i].iRuudPercentage = 0;
		this->m_Map[i].iZenPercentage = 0;
	}
}

// dump 14009DFB0
void CCoinStealSystem::Load(LPSTR szFile)
{
	this->Init();

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)	// 14009E00F: no message, the system stays disabled (file not shipped)
	{
		return;
	}

	pugi::xml_node main = file.child("CoinStealSystem");

	this->m_bEnable = main.attribute("Enable").as_bool(false);
	this->m_iServerTax = main.attribute("ServerTax").as_int(0);

	for (pugi::xml_node map = main.child("Maps").child("Map"); map; map = map.next_sibling())
	{
		int iMapNumber = (WORD)map.attribute("Number").as_int(0);

		if (iMapNumber >= MAX_COINSTEAL_MAP)
		{
			g_Log.MsgBox("[CoinStealSystem] Invalid MapNumber: %d", iMapNumber);
			continue;
		}

		// 14009E0F3: the dump also calls the virtualized 140508AA0 with the map; emulated, maps 147 and up need the IGC license
		// feature 23 (on in the port), so it filters nothing

		COINSTEAL_MAP & Info = this->m_Map[iMapNumber];

		Info.wMapNumber = iMapNumber;
		Info.iWCoinPercentage = map.attribute("WCoinPercentage").as_int(0);
		Info.iGPPercentage = map.attribute("GPPercentage").as_int(0);
		Info.iRuudPercentage = map.attribute("RuudPercentage").as_int(0);
		Info.iZenPercentage = map.attribute("ZenPercentage").as_int(0);
	}

	g_Log.Add("[CoinStealSystem] File Load OK: %s", szFile);
}

// stolen = value * percentage / 100 (the victim loses it), the killer gets stolen - stolen * ServerTax / 100.
// The dump multiplies in 32 bits (Zen * percentage overflows from ~21M Zen at 100%): done in 64 bits here.
int CCoinStealSystem::CalcSteal(int iValue, int iPercentage, int & iGain)
{
	int iSteal = (int)((__int64)iValue * iPercentage / 100);
	int iTax = (this->m_iServerTax > 0) ? (int)((__int64)iSteal * this->m_iServerTax / 100) : 0;

	iGain = iSteal - iTax;
	return iSteal;
}

// dump 14009E220
void CCoinStealSystem::CoinSteal(LPOBJ lpObj, LPOBJ lpTargetObj)
{
	if (this->m_bEnable == false)
	{
		return;
	}

	if (lpObj->Type != OBJ_USER || lpTargetObj->Type != OBJ_USER)
	{
		return;
	}

	if (gObjIsConnectedEx(lpObj->m_Index) == FALSE || gObjIsConnectedEx(lpTargetObj->m_Index) == FALSE)	// dump 14009E254 / 14009E264: 140665CD0, playing and not leaving (CloseCount < 0)
	{
		return;
	}

	if (lpObj->MapNumber != lpTargetObj->MapNumber || lpObj->MapNumber < 0 || lpObj->MapNumber >= MAX_COINSTEAL_MAP)
	{
		return;
	}

	COINSTEAL_MAP & Info = this->m_Map[lpObj->MapNumber];

	if (Info.wMapNumber != lpObj->MapNumber)	// 14009E2A3
	{
		return;
	}

	int iGain = 0;
	int iSteal = 0;

	// WCoin (coin 0, PlayerData +0x178)
	if (lpTargetObj->m_PlayerData->m_WCoinC > 0 && Info.iWCoinPercentage > 0)
	{
		iSteal = this->CalcSteal(lpTargetObj->m_PlayerData->m_WCoinC, Info.iWCoinPercentage, iGain);
		cManager.CoinCharge(lpTargetObj->m_Index, 0, iSteal, "CCoinStealSystem::CoinSteal", 0);	// 14009E334

		if (iGain > 0)
		{
			cManager.CoinAdd(lpObj->m_Index, 0, iGain, "CCoinStealSystem::CoinSteal", 0);	// 14009E34F
		}
	}

	// Goblin Points (coin 1, PlayerData +0x17C)
	if (lpTargetObj->m_PlayerData->m_GoblinPoint > 0 && Info.iGPPercentage > 0)
	{
		iSteal = this->CalcSteal(lpTargetObj->m_PlayerData->m_GoblinPoint, Info.iGPPercentage, iGain);
		cManager.CoinCharge(lpTargetObj->m_Index, 1, iSteal, "CCoinStealSystem::CoinSteal", 0);	// 14009E3C7

		if (iGain > 0)
		{
			cManager.CoinAdd(lpObj->m_Index, 1, iGain, "CCoinStealSystem::CoinSteal", 0);	// 14009E3E5
		}
	}

	// Ruud (PlayerData +0x11838), max 2000000000
	if (lpTargetObj->m_PlayerData->Ruud > 0 && Info.iRuudPercentage > 0)
	{
		iSteal = this->CalcSteal(lpTargetObj->m_PlayerData->Ruud, Info.iRuudPercentage, iGain);

		lpTargetObj->m_PlayerData->Ruud -= iSteal;

		if (lpTargetObj->m_PlayerData->Ruud < 0)
		{
			lpTargetObj->m_PlayerData->Ruud = 0;
		}

		GSProtocol.GCSendRuud(lpTargetObj->m_Index, lpTargetObj->m_PlayerData->Ruud, 0, false);	// 14009E48D

		if (iGain > 0)
		{
			if ((__int64)lpObj->m_PlayerData->Ruud + iGain > 2000000000)
			{
				iGain = 2000000000 - lpObj->m_PlayerData->Ruud;	// 14009E4AF: the amount shown is the real gain
				lpObj->m_PlayerData->Ruud = 2000000000;
			}
			else
			{
				lpObj->m_PlayerData->Ruud += iGain;
			}

			GSProtocol.GCSendRuud(lpObj->m_Index, lpObj->m_PlayerData->Ruud, iGain, true);	// 14009E4E5
		}
	}

	// Zen (PlayerData +0x70), max 2000000000
	if (lpTargetObj->m_PlayerData->Money > 0 && Info.iZenPercentage > 0)
	{
		iSteal = this->CalcSteal(lpTargetObj->m_PlayerData->Money, Info.iZenPercentage, iGain);

		lpTargetObj->m_PlayerData->Money -= iSteal;

		if (lpTargetObj->m_PlayerData->Money < 0)
		{
			lpTargetObj->m_PlayerData->Money = 0;
		}

		GSProtocol.GCMoneySend(lpTargetObj->m_Index, lpTargetObj->m_PlayerData->Money);	// 14009E576

		if (iGain > 0)
		{
			__int64 i64Money = (__int64)lpObj->m_PlayerData->Money + iGain;

			lpObj->m_PlayerData->Money = (i64Money > 2000000000) ? 2000000000 : (int)i64Money;
			GSProtocol.GCMoneySend(lpObj->m_Index, lpObj->m_PlayerData->Money);	// 14009E5A2
		}
	}
}
