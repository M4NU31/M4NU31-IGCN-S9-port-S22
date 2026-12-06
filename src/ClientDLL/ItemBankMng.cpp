//////////////////////////////////////////////////////////////////////
// ItemBankMng.cpp
#include "stdafx.h"
#include <memory>
#include "ItemBankMng.h"
#include "UIItemBank.h"
#include "NewUIManager.h"
#include "ServerInfo.h"
#include "Language.h"
#include <climits>
#include "..\Library\Pugixml\src\pugixml.hpp"

CItemBankInfo gItemBankInfo[MAX_ITEM_BANK_INFO];
CItemBankMng gItemBankMng;

// dump 10D36CB0
CItemBankInfo::CItemBankInfo()
{
	this->Clear();
}

// dump 10D36CD0 / 10D36CE0
CItemBankInfo::~CItemBankInfo()
{
}

// dump 10D36D00
void CItemBankInfo::Clear()
{
	this->m_bUsed = false;
	this->m_iType = -1;
	this->m_iLevel = -1;
	this->m_iCount = 0;
}

// dump 10D36D20
void CItemBankInfo::Set(int iType, int iLevel, int iCount)
{
	this->m_iType = iType;
	this->m_iLevel = iLevel;
	this->m_bUsed = true;
	this->m_iCount = iCount;
}

// dump 10D372D0
CItemBankMng::CItemBankMng()
{
}

// dump 10D37490 / 10D37520
CItemBankMng::~CItemBankMng()
{
}

// local part of 10D37770: "R;G;B" split at ';' (boost char_separator 10D36D40), each token by stoi into a byte; the
// missing tokens keep 0. The dump throws on a token that is not a number (stoi 10DA148F..10DA15D6); here it stops.
void CItemBankMng::ReadColor(const char* lpszText, BYTE* lpColor)
{
	memset(lpColor, 0, 3);

	std::string strText = lpszText;
	size_t iStart = 0;

	for (int n = 0; n < 3 && iStart <= strText.size(); n++)
	{
		size_t iEnd = strText.find(';', iStart);
		std::string strToken = strText.substr(iStart, (iEnd == std::string::npos) ? std::string::npos : iEnd - iStart);

		try
		{
			lpColor[n] = (BYTE)std::stoi(strToken);
		}
		catch (...)
		{
			return;
		}

		if (iEnd == std::string::npos)
		{
			return;
		}

		iStart = iEnd + 1;
	}
}

// dump 10D37770 (virtualized): rebuilt loader of ItemBank.bmd (see ItemBankMng.h for the evidence)
void CItemBankMng::Init()
{
	FILE* hFile = fopen(ITEM_BANK_FILE, "rb");

	if (hFile == NULL)
	{
		MessageBoxA(NULL, "ItemBank.bmd file not found", "Error", MB_ICONERROR);
		ExitProcess(0);
	}

	// Close the ordinary file if the existing vector allocation unwinds.
	std::unique_ptr<FILE, int(*)(FILE*)> FileOwner(hFile, &fclose);

	fseek(hFile, 0, SEEK_END);
	long lSize = ftell(hFile);
	fseek(hFile, 0, SEEK_SET);

	std::vector<BYTE> vtData((lSize > 0) ? lSize : 0);

	if (lSize > 0)
	{
		fread(&vtData[0], 1, lSize, hFile);
	}

	FileOwner.reset();

	ServerInfoDecodeBMD(vtData);	// XOR with 10EDF86C

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_buffer(vtData.empty() ? "" : (const char*)&vtData[0], vtData.size(), pugi::parse_default, pugi::encoding_auto);

	if (res.status != pugi::status_ok)
	{
		MessageBoxA(NULL, "ItemBank.bmd file corrupted", "Error", MB_ICONERROR);
		ExitProcess(0);
	}

	this->m_Bank.clear();

	for (pugi::xml_node Bank = file.child("ItemBank").child("BankList").child("Bank"); Bank; Bank = Bank.next_sibling())
	{
		ITEM_BANK_DATA Info;

		Info.bEnable = Bank.attribute("Enable").as_int(0) != 0;
		Info.strName = Bank.attribute("Name").as_string("");
		Info.iType = Bank.attribute("Type").as_int(0);
		Info.wItem = (WORD)(((DWORD)Bank.attribute("ItemCat").as_int(0) << 9) + (DWORD)Bank.attribute("ItemIndex").as_int(0));
		Info.btItemLevel = (BYTE)Bank.attribute("ItemLevel").as_int(0);
		Info.iBaseMaxItemCount = Bank.attribute("BaseMaxItemCount").as_int(0);
		Info.btPurchaseCoinType = (BYTE)Bank.attribute("PurchaseCoinType").as_int(-1);
		Info.iPurchasePrice = Bank.attribute("PurchasePrice").as_int(0);

		CItemBankMng::ReadColor(Bank.attribute("TextColor").as_string(ITEM_BANK_TEXT_COLOR), Info.btTextColor);

		pugi::xml_node Withdraw = Bank.child("Withdraw");

		Info.btCommissionCoinType = (BYTE)Withdraw.attribute("CommissionCoinType").as_int(-1);
		Info.iCommissionValue = Withdraw.attribute("CommissionValue").as_int(0);

		for (pugi::xml_node Upgrade = Bank.child("UpgradeList").child("Upgrade"); Upgrade; Upgrade = Upgrade.next_sibling())
		{
			ITEM_BANK_UPGRADE Level;

			Level.iLevel = Upgrade.attribute("Level").as_int(0);
			Level.iMaxItemCount = Upgrade.attribute("MaxItemCount").as_int(0);
			Level.btCoinType = (BYTE)Upgrade.attribute("CoinType").as_int(-1);
			Level.iPrice = Upgrade.attribute("Price").as_int(0);

			CItemBankMng::ReadColor(Upgrade.attribute("TextColor").as_string(ITEM_BANK_TEXT_COLOR), Level.btTextColor);

			Info.Upgrade[Level.iLevel] = Level;
		}

		this->m_Bank[Info.iType] = Info;
	}
}

// dump 10D376B0
ITEM_BANK_DATA* CItemBankMng::GetBank(int iType)
{
	std::map<int, ITEM_BANK_DATA>::iterator it = this->m_Bank.find(iType);

	return (it == this->m_Bank.end()) ? NULL : &it->second;
}

// dump 10D37700
ITEM_BANK_UPGRADE* CItemBankMng::GetUpgrade(int iType, int iLevel)
{
	ITEM_BANK_DATA* lpBank = this->GetBank(iType);

	if (lpBank == NULL)
	{
		return NULL;
	}

	std::map<int, ITEM_BANK_UPGRADE>::iterator it = lpBank->Upgrade.find(iLevel);

	return (it == lpBank->Upgrade.end()) ? NULL : &it->second;
}

// dump 10D37680: the withdraw commission of a bank
bool CItemBankMng::GetCommission(int iType, BYTE* lpCoinType, int* lpValue)
{
	ITEM_BANK_DATA* lpBank = this->GetBank(iType);

	if (lpBank == NULL)
	{
		return false;
	}

	*lpCoinType = lpBank->btCommissionCoinType;
	*lpValue = lpBank->iCommissionValue;
	return true;
}

// dump 10D37620
std::string CItemBankMng::GetCoinText(BYTE btCoinType)
{
	int iText = ITEM_BANK_TEXT_INVALID_COIN;

	if (btCoinType == ITEM_BANK_COIN_FREE)
	{
		iText = ITEM_BANK_TEXT_FREE;
	}
	else if (btCoinType <= ITEM_BANK_COIN_RUUD)
	{
		iText = ITEM_BANK_TEXT_ZEN + btCoinType;
	}

	return gLanguage.GetText(LANGUAGE_ITEM_BANK, iText);
}

// dump 10D37540: "FREE" for no value or a free coin, else "value coin"
std::string CItemBankMng::GetPriceText(int iValue, BYTE btCoinType)
{
	if (iValue <= 0 || btCoinType == ITEM_BANK_COIN_FREE)
	{
		return CItemBankMng::GetCoinText(ITEM_BANK_COIN_FREE);
	}

	return std::to_string(iValue) + " " + CItemBankMng::GetCoinText(btCoinType);	// dump 10E86850
}

// inlined in GameProtocol 10D78DE0 / 10D79030 / 10D791F0: the used bank of a type
CItemBankInfo* CItemBankMng::FindInfo(int iType)
{
	for (int n = 0; n < MAX_ITEM_BANK_INFO; n++)
	{
		if (gItemBankInfo[n].m_bUsed == true && gItemBankInfo[n].m_iType == iType)
		{
			return &gItemBankInfo[n];
		}
	}

	return NULL;
}

// dump 10D38B70: the rows of the window: a row per bank of the character (its upgrade gives the slots, the price and the
// color), then a row per enabled bank of the file to buy (level -1) or to upgrade to the next level (no row without one).
// The dump reads the window without a check; the packets reach it also without the window here, so it is checked.
void CItemBankMng::UpdateWindow()
{
	UIItemBank* lpWindow = gNewUIManager.m_ItemBank.get();

	if (lpWindow == NULL)
	{
		return;
	}

	lpWindow->ClearRows(false);

	for (int n = 0; n < MAX_ITEM_BANK_INFO; n++)
	{
		CItemBankInfo* lpInfo = &gItemBankInfo[n];

		if (lpInfo->m_bUsed == false)
		{
			continue;
		}

		ITEM_BANK_DATA* lpBank = this->GetBank(lpInfo->m_iType);

		if (lpBank == NULL)
		{
			continue;
		}

		int iMaxCount = lpBank->iBaseMaxItemCount;
		std::string strPrice = this->GetPriceText(lpBank->iPurchasePrice, lpBank->btPurchaseCoinType);
		BYTE btColor[3];

		memcpy(btColor, lpBank->btTextColor, sizeof(btColor));

		if (lpInfo->m_iLevel > 0)
		{
			ITEM_BANK_UPGRADE* lpUpgrade = this->GetUpgrade(lpInfo->m_iType, lpInfo->m_iLevel);

			if (lpUpgrade != NULL)
			{
				iMaxCount = lpUpgrade->iMaxItemCount;
				strPrice = this->GetPriceText(lpUpgrade->iPrice, lpUpgrade->btCoinType);

				memcpy(btColor, lpUpgrade->btTextColor, sizeof(btColor));
			}
		}

		lpWindow->AddItemRow(lpBank->strName, strPrice, lpInfo->m_iCount, iMaxCount, lpInfo->m_iType, btColor);	// dump 10D9B7B0
	}

	for (std::map<int, ITEM_BANK_DATA>::iterator it = this->m_Bank.begin(); it != this->m_Bank.end(); it++)
	{
		ITEM_BANK_DATA* lpBank = &it->second;

		if (lpBank->bEnable == false)
		{
			continue;
		}

		CItemBankInfo* lpInfo = CItemBankMng::FindInfo(lpBank->iType);

		if (lpInfo == NULL)
		{
			std::string strPrice = this->GetPriceText(lpBank->iPurchasePrice, lpBank->btPurchaseCoinType);

			lpWindow->AddOptionRow(lpBank->iType, -1, 0, lpBank->iBaseMaxItemCount, lpBank->iBaseMaxItemCount, lpBank->strName, strPrice, lpBank->btTextColor);	// dump 10D9C480
			continue;
		}

		int iMaxCount = lpBank->iBaseMaxItemCount;

		if (lpInfo->m_iLevel > 0)
		{
			ITEM_BANK_UPGRADE* lpUpgrade = this->GetUpgrade(lpBank->iType, lpInfo->m_iLevel);

			if (lpUpgrade == NULL)
			{
				continue;
			}

			iMaxCount = lpUpgrade->iMaxItemCount;
		}

		if (lpInfo->m_iLevel == INT_MAX)
		{
			continue;	// There is no representable next upgrade level.
		}

		ITEM_BANK_UPGRADE* lpNext = this->GetUpgrade(lpBank->iType, lpInfo->m_iLevel + 1);

		if (lpNext == NULL)
		{
			continue;
		}

		std::string strPrice = this->GetPriceText(lpNext->iPrice, lpNext->btCoinType);

		lpWindow->AddOptionRow(lpBank->iType, lpInfo->m_iLevel, lpNext->iLevel, iMaxCount, lpNext->iMaxItemCount, lpBank->strName, strPrice, lpNext->btTextColor);	// dump 10D9C480
	}
}
