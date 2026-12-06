//////////////////////////////////////////////////////////////////////
// ItemSellSystem.cpp
#include "stdafx.h"
#include <memory>
#include "ItemSellSystem.h"
#include "ItemExt.h"
#include "ServerInfo.h"
#include "HookManager.h"
#include "..\Library\Pugixml\src\pugixml.hpp"

CItemSellSystem gItemSellSystem;

static DWORD g_dwItemPriceSellNext = MAIN_ITEM_PRICE_SELL_NEXT;
static DWORD g_dwItemPriceBuyNext = MAIN_ITEM_PRICE_BUY_NEXT;
static DWORD g_dwItemPriceFound = MAIN_ITEM_PRICE_FOUND;
static DWORD g_dwCheckItemPrice = (DWORD)&CItemSellSystem::CheckItemPrice;

// dump 10D3A1B0 (call at 0xC91252): item [ebp + 0x10], [ebp + 0x14] == 1 buy price, else sell price; like the dump,
// the return address of the call and the two arguments stay on the stack for the main code that follows
static void __declspec(naked) ItemPriceHook()
{
	__asm
	{
		CMP DWORD PTR SS:[EBP + 0x14], 1;
		JNE SELL;
		PUSH ITEMSELL_MODE_BUY;
		PUSH DWORD PTR SS:[EBP + 0x10];
		CALL DWORD PTR DS:[g_dwCheckItemPrice];
		CMP EAX, 1;
		JE FOUND;
		JMP DWORD PTR DS:[g_dwItemPriceBuyNext];
	SELL:
		PUSH ITEMSELL_MODE_SELL;
		PUSH DWORD PTR SS:[EBP + 0x10];
		CALL DWORD PTR DS:[g_dwCheckItemPrice];
		CMP EAX, 1;
		JE FOUND;
		JMP DWORD PTR DS:[g_dwItemPriceSellNext];
	FOUND:
		JMP DWORD PTR DS:[g_dwItemPriceFound];
	}
}

// dump 10D39C10
CItemSellSystem::CItemSellSystem()
{
	this->m_bSellEnable = false;
	this->m_bSellOptionSpec = false;
	this->m_bBuyEnable = false;

	for (int i = 0; i < MAX_ITEMSELL_STRING; i++)
	{
		this->m_String[i].Id = 0;
		strcpy_s(this->m_String[i].Text, ITEMSELL_STRING_TEXT, "");
	}
}

// dump 10D39D80
CItemSellSystem::~CItemSellSystem()
{
}

// dump 10D3A1F0
void CItemSellSystem::Init()
{
	this->Load();

	this->InitHook();
}

// dump 10D3A190
void CItemSellSystem::InitHook()
{
	SetOp(MAIN_ITEM_PRICE_HOOK, ASM_CALL, (DWORD)&ItemPriceHook);
}

// dump 10D3A200
void CItemSellSystem::Load()
{
	FILE* hFile = fopen(ITEMSELLSYSTEM_FILE, "rb");

	if (hFile == NULL)
	{
		MessageBoxA(NULL, "ItemPriceSystem.bmd file not found", "Error", MB_ICONERROR);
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

	ServerInfoDecodeBMD(vtData);	// dump 10D3A2C0: XOR with 10EDF93C (the same 32 bytes as 10EDF86C)

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_buffer(vtData.empty() ? "" : (const char*)&vtData[0], vtData.size(), pugi::parse_default, pugi::encoding_auto);

	if (res.status != pugi::status_ok)
	{
		return;	// dump 10D3A309: corrupted -> nothing loaded, no message
	}

	pugi::xml_node ItemPriceSystem = file.child("ItemPriceSystem");
	pugi::xml_node ItemSell = ItemPriceSystem.child("ItemSell");

	this->m_bSellEnable = ItemSell.attribute("Enable").as_bool(false);
	this->m_bSellOptionSpec = ItemSell.attribute("SellOptionSpec").as_bool(false);

	if (this->m_bSellEnable != false)
	{
		for (pugi::xml_node Item = ItemSell.child("Item"); Item; Item = Item.next_sibling())
		{
			ITEM_SELL_INFO Info;

			Info.Cat = (BYTE)Item.attribute("Cat").as_int(0);
			Info.Index = (WORD)Item.attribute("Index").as_int(0);
			Info.Level = (WORD)Item.attribute("Level").as_int(0);
			Info.CoinType = (BYTE)Item.attribute("CoinType").as_int(0);
			Info.CoinValue = Item.attribute("CoinValue").as_int(0);
			Info.PriceMode = Item.attribute("PriceMode").as_bool(false);
			Info.ExcOption = (BYTE)Item.attribute("ExcOption").as_int(0);
			Info.SetOption = (BYTE)Item.attribute("SetOption").as_int(0);
			Info.ExcCode = Item.attribute("ExcCode").as_string("");
			Info.SetTier = (BYTE)Item.attribute("SetTier").as_int(0);
			Info.SocketCount = (BYTE)Item.attribute("SocketCount").as_int(0);

			this->m_Sell.push_back(Info);
		}
	}

	pugi::xml_node ItemBuy = ItemPriceSystem.child("ItemBuy");

	this->m_bBuyEnable = ItemBuy.attribute("Enable").as_bool(false);

	if (this->m_bBuyEnable != false)
	{
		for (pugi::xml_node Item = ItemBuy.child("Item"); Item; Item = Item.next_sibling())
		{
			ITEM_BUY_INFO Info;

			Info.Cat = (BYTE)Item.attribute("Cat").as_int(0);
			Info.Index = (WORD)Item.attribute("Index").as_int(0);
			Info.ItemMinLevel = (WORD)Item.attribute("ItemMinLevel").as_int(0);
			Info.ItemMaxLevel = (WORD)Item.attribute("ItemMaxLevel").as_int(0);
			Info.CoinType = (BYTE)Item.attribute("CoinType").as_int(0);
			Info.CoinValue = Item.attribute("CoinValue").as_int(0);
			Info.PriceMode = Item.attribute("PriceMode").as_bool(false);

			this->m_Buy.push_back(Info);
		}
	}

	for (pugi::xml_node String = ItemPriceSystem.child("Strings").child("String"); String; String = String.next_sibling())
	{
		DWORD dwId = (DWORD)String.attribute("Id").as_int(0);

		if (dwId >= MAX_ITEMSELL_STRING)
		{
			char szText[256];

			memset(szText, 0, sizeof(szText));
			sprintf_s(szText, "String ID out of bound: Min 0, Max %d", MAX_ITEMSELL_STRING - 1);
			MessageBoxA(NULL, szText, "Error", MB_OK);
			return;
		}

		this->m_String[dwId].Id = dwId;
		strcpy_s(this->m_String[dwId].Text, ITEMSELL_STRING_TEXT, String.attribute("Text").as_string(""));
	}
}

// dump 10D39F00: first item of the list that matches type, level and the option requirements
bool CItemSellSystem::SetSellPriceText(BYTE* lpItem)
{
	if (this->m_bSellEnable == false)
	{
		return false;
	}

	WORD wLevel = (WORD)((*(int*)(lpItem + 0x14) >> 3) & 0x0F);

	for (size_t i = 0; i < this->m_Sell.size(); i++)
	{
		ITEM_SELL_INFO* lpInfo = &this->m_Sell[i];

		if (lpInfo->CoinType >= MAX_ITEMSELL_STRING)
		{
			continue;
		}

		if ((WORD)(lpInfo->Cat * 512 + lpInfo->Index) != *(int*)(lpItem + 0x10))
		{
			continue;
		}

		if (lpInfo->Level != wLevel && lpInfo->Level != ITEMSELL_LEVEL_ANY)
		{
			continue;
		}

		if (this->m_bSellOptionSpec == false)
		{
			if (lpInfo->ExcOption != 0 && lpInfo->ExcOption > CItemExt::CountExtraOptions(lpItem))
			{
				continue;
			}

			if (lpInfo->SetOption > 0 && CItemExt::GetOptionBits(lpItem[0x3B]) == 0)
			{
				continue;
			}
		}
		else
		{
			if (lpInfo->ExcOption == 1 && CItemExt::GetExcellentCode(lpItem[0x3A], lpItem + 0x73) != lpInfo->ExcCode)
			{
				continue;
			}

			if (lpInfo->SetOption > 0 && CItemExt::GetSetTier(CItemExt::GetOptionBits(lpItem[0x3B])) != lpInfo->SetTier)
			{
				continue;
			}
		}

		if (lpInfo->SocketCount > 0 && CItemExt::CountSocketOptions(lpItem + 0x73, lpItem[0x3B], lpItem[0x3A]) < lpInfo->SocketCount)
		{
			continue;
		}

		this->SetPriceText(ITEMSELL_STRING_SELL, CItemSellSystem::GetItemPrice(lpItem, lpInfo->CoinValue, lpInfo->PriceMode), lpInfo->CoinType);
		return true;
	}

	return false;
}

// dump 10D39E20: first item of the list with the type of the item
bool CItemSellSystem::SetBuyPriceText(BYTE* lpItem)
{
	if (this->m_bBuyEnable == false)
	{
		return false;
	}

	for (size_t i = 0; i < this->m_Buy.size(); i++)
	{
		ITEM_BUY_INFO* lpInfo = &this->m_Buy[i];

		if (lpInfo->CoinType >= MAX_ITEMSELL_STRING)
		{
			continue;
		}

		if ((WORD)(lpInfo->Cat * 512 + lpInfo->Index) != *(int*)(lpItem + 0x10))
		{
			continue;
		}

		this->SetPriceText(ITEMSELL_STRING_BUY, CItemSellSystem::GetItemPrice(lpItem, lpInfo->CoinValue, lpInfo->PriceMode), lpInfo->CoinType);
		return true;
	}

	return false;
}

// dump 10D3AA30
int CItemSellSystem::CheckItemPrice(BYTE* lpItem, int iMode)
{
	if (iMode == ITEMSELL_MODE_SELL)
	{
		return gItemSellSystem.SetSellPriceText(lpItem);
	}

	return gItemSellSystem.SetBuyPriceText(lpItem);
}

// integration helper (no dump address): price of 10D39E87 / 10D3A123, times the durability of overlap items (owner
// +0x2AF) unless PriceMode is set
int CItemSellSystem::GetItemPrice(BYTE* lpItem, int iCoinValue, bool bPriceMode)
{
	if ((*(BYTE**)lpItem)[0x2AF] > 0 && bPriceMode == false && lpItem[0x38] != 0)
	{
		DWORD dwPrice = (DWORD)iCoinValue * (DWORD)lpItem[0x38];
		int iPrice;
		memcpy(&iPrice, &dwPrice, sizeof(iPrice));
		return iPrice;
	}

	return iCoinValue;
}

// integration helper (no dump address): text of 10D39EB3 / 10D3A150 into the entry 0 of the CItemExt text table
void CItemSellSystem::SetPriceText(int iFormat, int iPrice, BYTE btCoinType)
{
	char szText[ITEMSELL_PRICE_TEXT];

	sprintf_s(szText, this->m_String[iFormat].Text, iPrice, this->m_String[btCoinType].Text);

	gItemExt.SetItemText(0, szText, -1, -1);
}
