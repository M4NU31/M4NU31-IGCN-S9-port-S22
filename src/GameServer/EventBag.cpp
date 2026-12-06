//////////////////////////////////////////////////////////////////////
// EventBag.cpp
#include "stdafx.h"
#include "GMMng.h"
#include "EventBag.h"
#include "TLog.h"
#include "user.h"
#include "LuaBag.h"
#include "GremoryCase.h"
#include "MapClass.h"
#include "GameMain.h"

CEventBag::CEventBag()
{
}

CEventBag::~CEventBag()
{
}

void CEventBag::SetBagInfo(int EventID, int iParam2)
{
	this->EventID = EventID;
}

bool CEventBag::CheckCondition(int aIndex, int EventID, int iParam2)
{
	if (rand() % 10000 >= this->m_BagData.dwBagUseRate)
	{
		return false;
	}

	if (this->EventID != EventID)
	{
		return false;
	}

	return true;
}

bool CEventBag::IsBag(int aIndex, int EventID, int iParam2)
{
	if (this->EventID != EventID)
	{
		return false;
	}

	return true;
}

// dump CEventBag::UseBag 1403E6B80: BagUseType 1 needs 4x4 free inventory space, 2 sends the reward to the Gremory Case
bool CEventBag::UseBag(int aIndex, int iMonsterIndex, int iPartyCount)
{
	if (ObjectMaxRange(aIndex) == false || ObjectMaxRange(iMonsterIndex) == false || gObj[aIndex].Type != OBJ_USER)
	{
		return false;
	}

	if (this->m_BagData.iBagUseType == 1 && CheckInventoryEmptySpace(&gObj[aIndex], 4, 4) == FALSE)
	{
		GSProtocol.GCServerMsgStringSend(Lang.GetText(gObj[aIndex].m_iLangID,834), aIndex, 1);
		return false;
	}

	// dump 1403E6C9C: type 2 keeps the same flow (party share, VipOtherDrop and coin included) with the Gremory Case target
	BAG_GREMORY_INFO Gremory;
	BAG_GREMORY_INFO * lpGremory = NULL;

	if (this->m_BagData.iBagUseType == 2)
	{
		int iStorage = (this->m_BagData.iGCStorageType >= 1 && this->m_BagData.iGCStorageType <= 2) ? this->m_BagData.iGCStorageType : 2;
		int iReward = (this->m_BagData.iGCRewardType >= 1 && this->m_BagData.iGCRewardType <= 100) ? this->m_BagData.iGCRewardType : 17;

		Gremory.btStorageType = (BYTE)iStorage;
		Gremory.btRewardSource = (BYTE)iReward;
		Gremory.iExpireDays = g_GremoryCase.GetRewardExpiryTime(iReward);
		lpGremory = &Gremory;
	}

	LPOBJ lpMonsterObj = &gObj[iMonsterIndex];

	// dump 1403E6F7D: <VipOtherDrop> ItemCount is added to every drop section, as in CCommonBag::UseBag
	bool bResult = this->DropBagPreItems(aIndex, lpMonsterObj->X, lpMonsterObj->Y, iPartyCount, lpGremory) != 0 ||
		this->DropBagSections(aIndex, iMonsterIndex, iPartyCount, lpGremory, true) > 0 || this->m_BagData.dwRuudGainRate != 0;

	// dump 1403E76A1..1403E76EF: after a drop the VIP player gets <VipOtherDrop> CoinValue of CoinType (CGMMng::CoinAdd 1402D3860)
	if (bResult == true && this->IsVipOtherDrop(aIndex) == true && this->m_BagData.iVipOtherDropCoinValue > 0)
	{
		cManager.CoinAdd(aIndex, this->m_BagData.btVipOtherDropCoinType, this->m_BagData.iVipOtherDropCoinValue, "CEventBag::UseBag", 0);
	}

	return bResult;
}

bool CEventBag::UseBag_GremoryCase(int aIndex, int iMonsterIndex, BYTE btStorageType, BYTE btRewardSource, int iExpireDays)
{
	if (ObjectMaxRange(aIndex) == false || ObjectMaxRange(iMonsterIndex) == false || gObj[aIndex].Type != OBJ_USER)
	{
		return false;
	}

	BAG_GREMORY_INFO Gremory;
	Gremory.btStorageType = btStorageType;
	Gremory.btRewardSource = btRewardSource;
	Gremory.iExpireDays = iExpireDays;

	LPOBJ lpMonsterObj = &gObj[iMonsterIndex];

	if (this->DropBagPreItems(aIndex, lpMonsterObj->X, lpMonsterObj->Y, 0, &Gremory) != 0)
	{
		return true;
	}

	return this->DropBagSections(aIndex, iMonsterIndex, 0, &Gremory) > 0;
}

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

