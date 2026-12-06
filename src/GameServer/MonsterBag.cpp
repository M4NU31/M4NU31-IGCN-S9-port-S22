//////////////////////////////////////////////////////////////////////
// MonsterBag.cpp
#include "stdafx.h"
#include "MonsterBag.h"
#include "TLog.h"
#include "user.h"
#include "LuaBag.h"
#include "MapClass.h"
#include "GameMain.h"
#include "GMMng.h"

CMonsterBag::CMonsterBag()
{
}

CMonsterBag::~CMonsterBag()
{
}

void CMonsterBag::SetBagInfo(int iParam1, int MonsterClass)
{
	this->m_BagMonsterClass = MonsterClass;
}

bool CMonsterBag::CheckCondition(int aIndex, int MonsterClass, int iParam2)
{
	if (rand() % 10000 >= this->m_BagData.dwBagUseRate)
	{
		return false;
	}

	if (this->m_BagMonsterClass == MonsterClass)
	{
		return true;
	}

	return false;
}

bool CMonsterBag::IsBag(int aIndex, int MonsterClass, int iParam2)
{
	if (this->m_BagMonsterClass == MonsterClass)
	{
		return true;
	}

	return false;
}

// dump CMonsterBag::UseBag 140544E10
bool CMonsterBag::UseBag(int aIndex, int iMonsterIndex, int iPartyCount)
{
	if (ObjectMaxRange(aIndex) == false || ObjectMaxRange(iMonsterIndex) == false || gObj[aIndex].Type != OBJ_USER)
	{
		return false;
	}

	LPOBJ lpMonsterObj = &gObj[iMonsterIndex];
	bool bUnderUser = g_ConfigRead.data.common.DropMonsterBagUnderChar;	// dump 14054523B: the items drop under the killer
	BYTE btX = bUnderUser == true ? (BYTE)gObj[aIndex].X : (BYTE)lpMonsterObj->X;
	BYTE btY = bUnderUser == true ? (BYTE)gObj[aIndex].Y : (BYTE)lpMonsterObj->Y;

	bool bResult = true;

	if (this->DropBagPreItems(aIndex, btX, btY, iPartyCount, NULL) == 0)
	{
		// <VipOtherDrop> ItemCount on the drop count of the sections for the VIP player (dump 140544E10, the PlayerMinVipLevel check
		// with 1404B65F0)
		this->m_bDropUnderUser = bUnderUser;
		bResult = this->DropBagSections(aIndex, iMonsterIndex, iPartyCount, NULL, true) > 0 || this->m_BagData.dwRuudGainRate != 0;
		this->m_bDropUnderUser = false;
	}

	// dump 1405458FF: <VipOtherDrop> CoinValue of CoinType for the VIP player after a drop of any kind
	if (bResult == true && this->IsVipOtherDrop(aIndex) == true && this->m_BagData.iVipOtherDropCoinValue > 0)
	{
		cManager.CoinAdd(aIndex, this->m_BagData.btVipOtherDropCoinType, this->m_BagData.iVipOtherDropCoinValue, "CMonsterBag::UseBag", 0);
	}

	return bResult;
}

bool CMonsterBag::UseBag_GremoryCase(int aIndex, int iMonsterIndex, BYTE btStorageType, BYTE btRewardSource, int iExpireDays)
{
	return false;
}

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

