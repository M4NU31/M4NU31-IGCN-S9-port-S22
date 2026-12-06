//////////////////////////////////////////////////////////////////////
// ItemOptionTypeMng.cpp
#include "StdAfx.h"
#include "ItemOptionTypeMng.h"
#include "user.h"
#include "zzzitem.h"
#include "TLog.h"
#include "FormulaData.h"
#include "LargeRand.h"
#include "configread.h"

CItemOptionTypeMng g_ItemOptionTypeMng;

void CItemOptionTypeMng::Initialize()
{
	for (int iClearIndex = 0; iClearIndex < MAX_EXCELLENT_COMMON_OPTIONS; iClearIndex++)
	{
		this->m_CommonExtOptionType[iClearIndex].Clear();
	}

	for (int iClearIndex = 0; iClearIndex < MAX_EXCELLENT_WING_OPTIONS; iClearIndex++)
	{
		this->m_WingExtOptionType[iClearIndex].Clear();
	}
}

static void ReadExcOptionEffect(pugi::xml_node option, EXC_OPTION_EFFECT & Effect)
{
	Effect.btEtc = option.attribute("Etc").as_int(0);
	Effect.btRate = option.attribute("Rate").as_int(0);
	Effect.btAttack = option.attribute("Attack").as_int(0);
	Effect.btDefense = option.attribute("Defense").as_int(0);
	Effect.btLife = option.attribute("Life").as_int(0);
	Effect.btMana = option.attribute("Mana").as_int(0);
	Effect.btSkill = option.attribute("Skill").as_int(0);
}

bool CItemOptionTypeMng::LoadScript(char *pchFileName)
{
	this->Initialize();

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(pchFileName);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("Failed to load %s file (%s)", pchFileName, res.description());
		return false;
	}

	pugi::xml_node main = file.child("ExcellentOptions");
	int OptionCount = 0;
	char szTemp[32];

	for (pugi::xml_node option = main.child("Common").child("Option"); option && OptionCount < MAX_EXCELLENT_COMMON_OPTIONS; option = option.next_sibling())
	{
		COMMON_EXT_OPTION_TYPE * lpOption = &this->m_CommonExtOptionType[OptionCount++];

		lpOption->OptionID = option.attribute("ID").as_int(-1);

		for (int i = 0; i < MAX_EXCELLENT_KIND; i++)
		{
			sprintf(szTemp, "ItemKindA_%d", i + 1);
			lpOption->ItemKindA[i] = option.attribute(szTemp).as_int(-1);
		}

		lpOption->OptionNumber = option.attribute("Number").as_int(-1);
		lpOption->Operator = option.attribute("Operator").as_int(0);
		lpOption->FormulaID = option.attribute("FormulaID").as_int(-1);
		lpOption->OptionRate = option.attribute("Rate").as_int(0);
		lpOption->OptionValue = option.attribute("Value").as_int(0);
		strncpy(lpOption->OptionName, option.attribute("Name").as_string(""), sizeof(lpOption->OptionName) - 1);
	}

	for (pugi::xml_node option = main.child("CommonOptionEffect").child("Option"); option; option = option.next_sibling())
	{
		COMMON_EXT_OPTION_TYPE * lpOption = this->GetCommonExcOption(option.attribute("ID").as_int(-1));

		if (lpOption != NULL)
		{
			ReadExcOptionEffect(option, lpOption->Effect);
		}
	}

	OptionCount = 0;

	for (pugi::xml_node option = main.child("Wings").child("Option"); option && OptionCount < MAX_EXCELLENT_WING_OPTIONS; option = option.next_sibling())
	{
		WING_EXT_OPTION_TYPE * lpOption = &this->m_WingExtOptionType[OptionCount++];

		lpOption->OptionID = option.attribute("ID").as_int(-1);
		lpOption->ItemKindA = option.attribute("ItemKindA").as_int(-1);
		lpOption->ItemKindB = option.attribute("ItemKindB").as_int(-1);
		lpOption->OptionNumber = option.attribute("Number").as_int(-1);
		lpOption->Operator = option.attribute("Operator").as_int(0);
		lpOption->FormulaID = option.attribute("FormulaID").as_int(-1);
		lpOption->OptionRate = option.attribute("Rate").as_int(0);
		lpOption->OptionValue = option.attribute("Value").as_int(0);
		strncpy(lpOption->OptionName, option.attribute("Name").as_string(""), sizeof(lpOption->OptionName) - 1);
	}

	for (pugi::xml_node option = main.child("WingOptionEffect").child("Option"); option; option = option.next_sibling())
	{
		WING_EXT_OPTION_TYPE * lpOption = this->GetWingOption(option.attribute("ID").as_int(-1));

		if (lpOption != NULL)
		{
			ReadExcOptionEffect(option, lpOption->Effect);
		}
	}

	static const char * s_Counts[MAX_EXCELLENT_OPTION_COUNT + 1] = { "Zero", "One", "Two", "Three", "Four", "Five", "Six", "Seven", "Eight", "Nine" };

	this->m_mapCommonOptionRate.clear();
	this->m_mapWingOptionRate.clear();

	for (pugi::xml_node kind = main.child("OptionDropRate").child("Common").child("Kind"); kind; kind = kind.next_sibling())
	{
		EXC_OPTION_DROP_RATE Rate;
		Rate.iRate[0] = 0;

		for (int i = 1; i <= MAX_EXCELLENT_OPTION_COUNT; i++)
		{
			Rate.iRate[i] = kind.attribute(s_Counts[i]).as_int(0);
		}

		this->m_mapCommonOptionRate[kind.attribute("A").as_int(-1)] = Rate;
	}

	for (pugi::xml_node kind = main.child("OptionDropRate").child("Wing").child("Kind"); kind; kind = kind.next_sibling())
	{
		EXC_OPTION_DROP_RATE Rate;

		for (int i = 0; i <= MAX_EXCELLENT_OPTION_COUNT; i++)
		{
			Rate.iRate[i] = kind.attribute(s_Counts[i]).as_int(0);
		}

		this->m_mapWingOptionRate[(kind.attribute("A").as_int(-1) << 16) | (kind.attribute("B").as_int(-1) & 0xFFFF)] = Rate;
	}

	return true;
}

void CItemOptionTypeMng::Initialize_AccessoryItemOption()
{
	for (int iClearIndex = 0; iClearIndex < MAX_ACCESSORY_ITEM_OPTION; iClearIndex++)
	{
		this->m_AccessoryItemOptionValue[iClearIndex].Clear();
	}
}

bool CItemOptionTypeMng::LoadAccessoryItemOptionScript(char *pchFileName)
{
	ACCESSORY_ITEM_OPTION_VALUE AccessoryItemOptionValue; 
	int iValueCount = 0; 

	this->Initialize_AccessoryItemOption();

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(pchFileName);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("[ItemOptionTypeMng] AccessoryItem Option Script file Load failed. (%s) (%s)", pchFileName, res.description());
		return false;
	}

	pugi::xml_node main = file.child("AccessoryItems");

	for (pugi::xml_node item = main.child("Item"); item; item = item.next_sibling())
	{
		if (iValueCount >= MAX_ACCESSORY_ITEM_OPTION)
		{
			g_Log.AddC(TColor::Red, "[ItemOptionTypeMng] AccessoryItem: more than %d items, the rest is ignored (%s)", MAX_ACCESSORY_ITEM_OPTION, pchFileName);
			break;
		}

		memset((char *)&AccessoryItemOptionValue, 0, sizeof(AccessoryItemOptionValue));
			
		AccessoryItemOptionValue.ItemType = item.attribute("Cat").as_int();
		AccessoryItemOptionValue.ItemIndex = item.attribute("Index").as_int();

		for (int i = 0; i < 16; i++)
		{
			char szTemp[256];
			sprintf(szTemp, "OptValue%d", i);

			AccessoryItemOptionValue.LevelValue[i] = item.attribute(szTemp).as_int();
		}

		memcpy(&this->m_AccessoryItemOptionValue[iValueCount], &AccessoryItemOptionValue, sizeof(AccessoryItemOptionValue));
		iValueCount++;
	}

	return true;
}

// dump 1404E1AE0: the option ID applies to the KindA of the item; 100 = Blessed Archangel items (ItemList Type 8), 101 = never
// on them
bool CItemOptionTypeMng::IsExcOptionKind(COMMON_EXT_OPTION_TYPE * lpOption, int iItemType)
{
	LPITEM_ATTRIBUTE lpAttr = GetItemAttr(iItemType);

	if (lpOption == NULL || lpOption->OptionID == -1 || lpAttr == NULL)
	{
		return false;
	}

	bool bBlessed = lpAttr->ItemCategory == ITEMTYPE_BLESSED_ARCHANGEL;

	for (int i = 0; i < MAX_EXCELLENT_KIND; i++)
	{
		if (lpOption->ItemKindA[i] == EXC_KIND_NOT_BLESSED_ARCHANGEL && bBlessed == true)
		{
			return false;
		}
	}

	for (int i = 0; i < MAX_EXCELLENT_KIND; i++)
	{
		if ((lpOption->ItemKindA[i] == EXC_KIND_BLESSED_ARCHANGEL && bBlessed == true) || lpOption->ItemKindA[i] == lpAttr->ItemKindA)
		{
			return true;
		}
	}

	return false;
}

// dump 1404E1A90: numbers 0..5 are the bits of m_NewOption (0 = 0x20 .. 5 = 0x01), 6.. are kept in m_SocketOption[0..2]
bool CItemOptionTypeMng::HasExcOption(BYTE btNewOption, const BYTE * lpSocketOption, int iNumber)
{
	if (iNumber < 0)
	{
		return false;
	}

	if (iNumber < 6)
	{
		return (btNewOption & (1 << (5 - iNumber))) != 0;
	}

	for (int i = 0; i < MAX_EXCELLENT_SOCKET_SLOT && lpSocketOption != NULL; i++)
	{
		if (lpSocketOption[i] == iNumber)
		{
			return true;
		}
	}

	return false;
}

// socket items (ItemList Type 2) keep every number in m_NewOption (dump 1404DF1F0)
bool CItemOptionTypeMng::AddExcOption(int iItemType, BYTE & btNewOption, BYTE * lpSocketOption, int iNumber)
{
	if (iNumber < 0)
	{
		return false;
	}

	LPITEM_ATTRIBUTE lpAttr = GetItemAttr(iItemType);

	if (iNumber < 6 || (lpAttr != NULL && lpAttr->ItemCategory == ITEMTYPE_SOCKET))
	{
		if (iNumber > 5)
		{
			return false;
		}

		btNewOption |= 1 << (5 - iNumber);
		return true;
	}

	if (lpSocketOption == NULL)
	{
		return false;
	}

	for (int i = 0; i < MAX_EXCELLENT_SOCKET_SLOT; i++)
	{
		if (lpSocketOption[i] == iNumber)
		{
			return true;
		}
	}

	for (int i = 0; i < MAX_EXCELLENT_SOCKET_SLOT; i++)
	{
		if (lpSocketOption[i] == 0xFF)
		{
			lpSocketOption[i] = iNumber;
			return true;
		}
	}

	return false;
}

int CItemOptionTypeMng::GetExcOptionCandidates(int iItemType, BYTE btNewOption, const BYTE * lpSocketOption, int * lpNumbers, int * lpRates)
{
	int iCount = 0;

	for (int i = 0; i < MAX_EXCELLENT_COMMON_OPTIONS; i++)
	{
		COMMON_EXT_OPTION_TYPE * lpOption = &this->m_CommonExtOptionType[i];

		if (this->IsExcOptionKind(lpOption, iItemType) == false || lpOption->OptionRate == 0 ||
			this->HasExcOption(btNewOption, lpSocketOption, lpOption->OptionNumber) == true)
		{
			continue;
		}

		bool bFound = false;

		for (int n = 0; n < iCount; n++)
		{
			if (lpNumbers[n] == lpOption->OptionNumber)
			{
				bFound = true;	// the first option of a number wins
			}
		}

		if (bFound == false && iCount < MAX_EXCELLENT_OPTION_COUNT)
		{
			lpNumbers[iCount] = lpOption->OptionNumber;
			lpRates[iCount] = lpOption->OptionRate;
			iCount++;
		}
	}

	return iCount;
}

// dump 1404DF550: iCount options drawn by their Rate (n / 10000)
int CItemOptionTypeMng::MakeExcOptionCount(int iItemType, int iCount, BYTE & btNewOption, BYTE * lpSocketOption)
{
	LPITEM_ATTRIBUTE lpAttr = GetItemAttr(iItemType);

	if (lpAttr == NULL || (lpAttr->ItemCategory == ITEMTYPE_SOCKET && lpAttr->ItemKindA != ITEM_KIND_A_PENDANT))
	{
		return 0;
	}

	int iNumbers[MAX_EXCELLENT_OPTION_COUNT];
	int iRates[MAX_EXCELLENT_OPTION_COUNT];
	int iCandidates = this->GetExcOptionCandidates(iItemType, btNewOption, lpSocketOption, iNumbers, iRates);

	return this->DrawExcOptions(iItemType, iCount, iNumbers, iRates, iCandidates, btNewOption, lpSocketOption);
}

// iCount of the candidate options, each one taken when its Rate (n / 10000) passes
int CItemOptionTypeMng::DrawExcOptions(int iItemType, int iCount, int * lpNumbers, int * lpRates, int iCandidates, BYTE & btNewOption, BYTE * lpSocketOption)
{
	int iAdded = 0;

	iCount = min(iCount, iCandidates);

	for (int n = 0; n < 4096 && iAdded < iCount && iCandidates > 0; n++)
	{
		int iPick = rand() % iCandidates;

		if ((int)(GetLargeRand() % 10000) + 1 > lpRates[iPick])
		{
			continue;
		}

		if (this->AddExcOption(iItemType, btNewOption, lpSocketOption, lpNumbers[iPick]) == true)
		{
			iAdded++;
		}

		lpNumbers[iPick] = lpNumbers[--iCandidates];
		lpRates[iPick] = lpRates[iCandidates];
	}

	return iAdded;
}

// dump 1404DF8F0 (Jewel of Kondar): every missing option 0..5 of the item kind and, of the missing socket ones (6..), all of them
// when they are 3 or less, otherwise 3 drawn by their Rate
bool CItemOptionTypeMng::MakeFullExcOption(int iItemType, BYTE & btNewOption, BYTE * lpSocketOption)
{
	LPITEM_ATTRIBUTE lpAttr = GetItemAttr(iItemType);

	if (lpAttr == NULL || (lpAttr->ItemCategory == ITEMTYPE_SOCKET && lpAttr->ItemKindA != ITEM_KIND_A_PENDANT))
	{
		return false;
	}

	int iBits[MAX_EXCELLENT_OPTION_COUNT];
	int iBitCount = 0;
	int iSocket[MAX_EXCELLENT_COMMON_OPTIONS];
	int iSocketRate[MAX_EXCELLENT_COMMON_OPTIONS];
	int iSocketCount = 0;

	for (int i = 0; i < MAX_EXCELLENT_COMMON_OPTIONS; i++)
	{
		COMMON_EXT_OPTION_TYPE * lpOption = &this->m_CommonExtOptionType[i];

		if (lpOption->OptionID == -1 || lpOption->OptionRate == 0 || this->IsExcOptionKind(lpOption, iItemType) == false ||
			this->HasExcOption(btNewOption, lpSocketOption, lpOption->OptionNumber) == true)
		{
			continue;
		}

		int * lpList = (lpOption->OptionNumber >= 6) ? iSocket : iBits;
		int & iListCount = (lpOption->OptionNumber >= 6) ? iSocketCount : iBitCount;
		bool bFound = false;

		for (int n = 0; n < iListCount; n++)
		{
			if (lpList[n] == lpOption->OptionNumber)
			{
				bFound = true;
			}
		}

		if (bFound == true || iListCount >= ((lpOption->OptionNumber >= 6) ? MAX_EXCELLENT_COMMON_OPTIONS : MAX_EXCELLENT_OPTION_COUNT))
		{
			continue;
		}

		if (lpOption->OptionNumber >= 6)
		{
			iSocketRate[iSocketCount] = lpOption->OptionRate;
		}

		lpList[iListCount++] = lpOption->OptionNumber;
	}

	if (iSocketCount > MAX_EXCELLENT_SOCKET_SLOT)
	{
		int iPicked = 0;

		for (int n = 0; n < MAX_EXCELLENT_SOCKET_SLOT; n++)
		{
			int iSum = 0;

			for (int k = iPicked; k < iSocketCount; k++)
			{
				iSum += iSocketRate[k];
			}

			if (iSum <= 0)
			{
				break;
			}

			int iRand = GetLargeRand() % iSum + 1;
			int iAcc = 0;

			for (int k = iPicked; k < iSocketCount; k++)
			{
				iAcc += iSocketRate[k];

				if (iRand <= iAcc)
				{
					std::swap(iSocket[iPicked], iSocket[k]);
					std::swap(iSocketRate[iPicked], iSocketRate[k]);
					iPicked++;
					break;
				}
			}
		}

		iSocketCount = iPicked;
	}

	if (iBitCount + iSocketCount == 0)
	{
		return false;
	}

	for (int n = 0; n < iBitCount; n++)
	{
		this->AddExcOption(iItemType, btNewOption, lpSocketOption, iBits[n]);
	}

	for (int n = 0; n < iSocketCount; n++)
	{
		this->AddExcOption(iItemType, btNewOption, lpSocketOption, iSocket[n]);
	}

	return true;
}

// dump 1404DFE40: the options the item kind can get, the socket ones (Operator 100) count up to 3
int CItemOptionTypeMng::GetExcOptionMaxCount(int iItemType)
{
	int iCommon = 0;
	int iSocket = 0;

	for (int i = 0; i < MAX_EXCELLENT_COMMON_OPTIONS; i++)
	{
		COMMON_EXT_OPTION_TYPE * lpOption = &this->m_CommonExtOptionType[i];

		if (lpOption->OptionID == -1 || this->IsExcOptionKind(lpOption, iItemType) == false || lpOption->OptionRate == 0)
		{
			continue;
		}

		if (lpOption->Operator == EXC_OPERATOR_FORMULA)
		{
			iSocket = min(iSocket + 1, MAX_EXCELLENT_SOCKET_SLOT);
		}
		else
		{
			iCommon++;
		}

		if (iCommon + iSocket > MAX_EXCELLENT_OPTION_COUNT)
		{
			return MAX_EXCELLENT_OPTION_COUNT;
		}
	}

	return iCommon + iSocket;
}

bool CItemOptionTypeMng::IsWingExcOptionItem(int iItemType)
{
	LPITEM_ATTRIBUTE lpAttr = GetItemAttr(iItemType);

	return lpAttr != NULL && lpAttr->ItemKindA == ITEM_KIND_A_WING;
}

// the Wings options of the KindA / KindB of the item with a Rate (bSkipOwned: not the ones the item already has)
int CItemOptionTypeMng::GetWingExcOptionCandidates(int iItemType, bool bSkipOwned, BYTE btNewOption, const BYTE * lpSocketOption, int * lpNumbers, int * lpRates)
{
	LPITEM_ATTRIBUTE lpAttr = GetItemAttr(iItemType);
	int iCount = 0;

	if (lpAttr == NULL)
	{
		return 0;
	}

	for (int i = 0; i < MAX_EXCELLENT_WING_OPTIONS && iCount < MAX_EXCELLENT_OPTION_COUNT; i++)
	{
		WING_EXT_OPTION_TYPE * lpOption = &this->m_WingExtOptionType[i];

		if (lpOption->OptionID == -1 || lpOption->ItemKindA != lpAttr->ItemKindA || lpOption->ItemKindB != lpAttr->ItemKindB || lpOption->OptionRate == 0)
		{
			continue;
		}

		if (bSkipOwned == true && this->HasExcOption(btNewOption, lpSocketOption, lpOption->OptionNumber) == true)
		{
			continue;
		}

		lpNumbers[iCount] = lpOption->OptionNumber;
		lpRates[iCount] = lpOption->OptionRate;
		iCount++;
	}

	return iCount;
}

// dump 1404DFEF0
int CItemOptionTypeMng::GetWingExcOptionMaxCount(int iItemType)
{
	int iNumbers[MAX_EXCELLENT_OPTION_COUNT];
	int iRates[MAX_EXCELLENT_OPTION_COUNT];

	return this->GetWingExcOptionCandidates(iItemType, false, 0, NULL, iNumbers, iRates);
}

// dump 1404DFF40: the option count from OptionDropRate Wing (Zero..Nine by KindA / KindB), the socket bytes start empty
BYTE CItemOptionTypeMng::MakeRandomWingExcOption(int iItemType, BYTE * lpSocketOption)
{
	LPITEM_ATTRIBUTE lpAttr = GetItemAttr(iItemType);

	if (lpAttr == NULL)
	{
		return 0;
	}

	int iNumbers[MAX_EXCELLENT_OPTION_COUNT];
	int iRates[MAX_EXCELLENT_OPTION_COUNT];
	int iCandidates = this->GetWingExcOptionCandidates(iItemType, false, 0, NULL, iNumbers, iRates);

	std::map<int, EXC_OPTION_DROP_RATE>::iterator it = this->m_mapWingOptionRate.find((lpAttr->ItemKindA << 16) | (lpAttr->ItemKindB & 0xFFFF));

	if (iCandidates <= 0 || it == this->m_mapWingOptionRate.end())
	{
		return 0;
	}

	int iRand = GetLargeRand() % 10001;
	int iSum = 0;
	int iCount = -1;

	for (int i = 0; i <= MAX_EXCELLENT_OPTION_COUNT; i++)
	{
		iSum += it->second.iRate[i];

		if (iRand <= iSum)
		{
			iCount = i;
			break;
		}
	}

	if (iCount <= 0)
	{
		return 0;
	}

	BYTE btNewOption = 0;
	memset(lpSocketOption, 0xFF, MAX_SOCKET_OPTION);
	this->DrawExcOptions(iItemType, iCount, iNumbers, iRates, iCandidates, btNewOption, lpSocketOption);
	return btNewOption;
}

// dump 1404E0300: iCount more options (Jewel of Excess on wings), the socket bytes are reset
bool CItemOptionTypeMng::MakeWingExcOptionCount(int iItemType, int iCount, BYTE & btNewOption, BYTE * lpSocketOption)
{
	int iNumbers[MAX_EXCELLENT_OPTION_COUNT];
	int iRates[MAX_EXCELLENT_OPTION_COUNT];
	int iCandidates = this->GetWingExcOptionCandidates(iItemType, true, btNewOption, lpSocketOption, iNumbers, iRates);

	if (iCount <= 0)
	{
		return false;
	}

	if (iCandidates > 0)	// the dump resets them also without candidates (the core slot of a 4th wing)
	{
		memset(lpSocketOption, 0xFF, MAX_SOCKET_OPTION);
		this->DrawExcOptions(iItemType, iCount, iNumbers, iRates, iCandidates, btNewOption, lpSocketOption);
	}

	return true;
}

// dump 1404E0520: iMin..iMax options (Conqueror Wings mix)
BYTE CItemOptionTypeMng::MakeWingExcOptionRange(int iItemType, int iMin, int iMax, BYTE * lpSocketOption)
{
	int iNumbers[MAX_EXCELLENT_OPTION_COUNT];
	int iRates[MAX_EXCELLENT_OPTION_COUNT];
	int iCandidates = this->GetWingExcOptionCandidates(iItemType, false, 0, NULL, iNumbers, iRates);

	if (iMin <= 0 || iMax <= 0)
	{
		return 0;
	}

	if (iMax < iMin)
	{
		iMax = iMin;
	}

	BYTE btNewOption = 0;
	memset(lpSocketOption, 0xFF, MAX_SOCKET_OPTION);
	this->DrawExcOptions(iItemType, iMin + rand() % (iMax - iMin + 1), iNumbers, iRates, iCandidates, btNewOption, lpSocketOption);
	return btNewOption;
}

// dump 1404DFC90 (Jewel of Kondar on wings): every option of the wing kind
bool CItemOptionTypeMng::MakeFullWingExcOption(int iItemType, BYTE & btNewOption, BYTE * lpSocketOption)
{
	int iNumbers[MAX_EXCELLENT_OPTION_COUNT];
	int iRates[MAX_EXCELLENT_OPTION_COUNT];
	int iCandidates = this->GetWingExcOptionCandidates(iItemType, true, btNewOption, lpSocketOption, iNumbers, iRates);

	if (iCandidates <= 0)
	{
		return false;
	}

	for (int i = 0; i < iCandidates; i++)
	{
		this->AddExcOption(iItemType, btNewOption, lpSocketOption, iNumbers[i]);
	}

	return true;
}

// dump 1404DF1F0: the option count from OptionDropRate Common (by KindA), then MakeExcOptionCount
int CItemOptionTypeMng::MakeRandomExcOption(int iItemType, BYTE & btNewOption, BYTE * lpSocketOption)
{
	LPITEM_ATTRIBUTE lpAttr = GetItemAttr(iItemType);

	if (lpAttr == NULL)
	{
		return 0;
	}

	std::map<int, EXC_OPTION_DROP_RATE>::iterator it = this->m_mapCommonOptionRate.find(lpAttr->ItemKindA);

	if (it == this->m_mapCommonOptionRate.end())
	{
		return 0;
	}

	int iRand = GetLargeRand() % 10001;
	int iSum = 0;
	int iCount = 0;

	for (int i = 1; i <= MAX_EXCELLENT_OPTION_COUNT; i++)
	{
		iSum += it->second.iRate[i];

		if (iRand <= iSum)
		{
			iCount = i;
			break;
		}
	}

	if (iCount == 0)
	{
		return 0;
	}

	return this->MakeExcOptionCount(iItemType, iCount, btNewOption, lpSocketOption);
}

// the m_NewOption part only, for the callers that keep no sockets
int CItemOptionTypeMng::CommonExcOptionRand(int ItemKindA)
{
	for (int iType = 0; iType < MAX_ITEMS; iType++)
	{
		if (ItemAttribute[iType].HaveItemInfo == TRUE && ItemAttribute[iType].ItemKindA == ItemKindA && ItemAttribute[iType].ItemCategory != ITEMTYPE_BLESSED_ARCHANGEL)
		{
			BYTE btNewOption = 0;
			BYTE btSocket[MAX_EXCELLENT_SOCKET_SLOT] = { 0xFE, 0xFE, 0xFE };	// full: numbers 6.. are not drawn
			this->MakeRandomExcOption(iType, btNewOption, btSocket);
			return btNewOption;
		}
	}

	return 0;
}

// dump 1404E0AD0
int CItemOptionTypeMng::GetExcOptionValue(OBJECTSTRUCT * lpObj, int iBase, int iOperator, int iValue, int iFormulaID, CItem * lpItem)
{
	switch (iOperator)
	{
		case EXC_OPERATOR_ADD:
			return iValue;
		case EXC_OPERATOR_PERCENT:
			return iValue * iBase / 100;
		case EXC_OPERATOR_LEVEL:
			return iValue * (lpObj->Level + lpObj->m_PlayerData->MasterLevel) / 20;
		case EXC_OPERATOR_LIFE:
			return (iValue != 0) ? (int)((lpObj->MaxLife + lpObj->AddLife) / iValue) : 0;
		case EXC_OPERATOR_MANA:
			return (iValue != 0) ? (int)((lpObj->MaxMana + lpObj->AddMana) / iValue) : 0;
		case EXC_OPERATOR_ITEM_LEVEL:
			return iValue + 5 * lpItem->m_Level;
		case EXC_OPERATOR_FORMULA:
		{
			if (iFormulaID < 0)
			{
				return iValue;
			}

			double dArgs[2] = { (double)ItemAttribute[lpItem->m_Type].Level, (double)(lpObj->Level + lpObj->m_PlayerData->MasterLevel) };
			double dResult = 0.0;
			g_FormulaData.GetValue(FORMULA_TYPE_EXCELLENT_OPTION, iFormulaID, dArgs, 2, dResult);
			return (int)dResult;
		}
	}

	return 0;
}

// dump 1404E0CB0 .. 1404E17E0
void CItemOptionTypeMng::ApplyExcOptionEffect(OBJECTSTRUCT * lpObj, const EXC_OPTION_EFFECT & Effect, int iValue, int iOperator, int iFormulaID, int iPos)
{
	CItem * lpItem = &lpObj->pInventory[iPos];
	int iKindB = ItemAttribute[lpItem->m_Type].ItemKindB;

	switch (Effect.btEtc)
	{
		case 1:	// zen per kill
			lpObj->MonsterDieGetMoney += this->GetExcOptionValue(lpObj, iValue, iOperator, iValue, iFormulaID, lpItem);
			break;
		case 2:	// obsidian
			lpObj->m_PlayerData->m_wLegendaryObsidian = this->GetExcOptionValue(lpObj, iValue, iOperator, iValue, iFormulaID, lpItem);
			break;
	}

	int iRateValue = this->GetExcOptionValue(lpObj, 1, EXC_OPERATOR_ADD, iValue, iFormulaID, lpItem);

	switch (Effect.btRate)	// dump 1404E0E70 (ExcellentOptions.xml Wing: 4 true damage, 5 full life, 6 full mana, 7 return damage, 8 double damage; 3 unused)
	{
		case 1: lpObj->m_ExcelentDamage += iRateValue; break;
		case 2: lpObj->m_CriticalDamage += iRateValue; break;
		case 4: lpObj->m_PlayerData->m_WingExcOption.iWingOpIgnoreEnemyDefense = iRateValue; break;
		case 5: lpObj->m_PlayerData->m_WingExcOption.iWingOpRecoveryHP = iRateValue; break;
		case 6: lpObj->m_PlayerData->m_WingExcOption.iWingOpRecoveryMana = iRateValue; break;
		case 7: lpObj->m_PlayerData->m_WingExcOption.iWingOpReturnEnemyDamage = iRateValue; break;
		case 8: lpObj->m_PlayerData->m_WingExcOption.iWingOpAddDoubleDamage = iRateValue; break;
	}

	switch (Effect.btAttack)
	{
		case 1:	// damage
			if (iKindB == 12 || iKindB == 13 || iKindB == 30 || iKindB == 78 || iKindB == 84 || iKindB == 89 || iKindB == 90 || iKindB == 114 || iKindB == 115)
			{
				lpObj->m_MagicDamageMax += this->GetExcOptionValue(lpObj, lpObj->m_MagicDamageMax, iOperator, iValue, iFormulaID, lpItem);
				lpObj->m_MagicDamageMin += this->GetExcOptionValue(lpObj, lpObj->m_MagicDamageMin, iOperator, iValue, iFormulaID, lpItem);
			}
			else if (iKindB == 14)
			{
				lpObj->m_CurseDamageMax += this->GetExcOptionValue(lpObj, lpObj->m_CurseDamageMax, iOperator, iValue, iFormulaID, lpItem);
				lpObj->m_CurseDamageMin += this->GetExcOptionValue(lpObj, lpObj->m_CurseDamageMin, iOperator, iValue, iFormulaID, lpItem);
			}
			else
			{
				lpObj->m_AttackDamageMinRight += this->GetExcOptionValue(lpObj, lpObj->m_AttackDamageMinRight, iOperator, iValue, iFormulaID, lpItem);
				lpObj->m_AttackDamageMaxRight += this->GetExcOptionValue(lpObj, lpObj->m_AttackDamageMaxRight, iOperator, iValue, iFormulaID, lpItem);
				lpObj->m_AttackDamageMinLeft += this->GetExcOptionValue(lpObj, lpObj->m_AttackDamageMinLeft, iOperator, iValue, iFormulaID, lpItem);
				lpObj->m_AttackDamageMaxLeft += this->GetExcOptionValue(lpObj, lpObj->m_AttackDamageMaxLeft, iOperator, iValue, iFormulaID, lpItem);
			}
			break;
		case 2:	// attack speed, capped (CalcCharacter.ini MaxAttackSpeed)
		{
			int iMaxSpeed = g_ConfigRead.calc.MaxAttackSpeed[lpObj->Class];

			lpObj->m_AttackSpeed = min(lpObj->m_AttackSpeed + this->GetExcOptionValue(lpObj, lpObj->m_AttackSpeed, iOperator, iValue, iFormulaID, lpItem), iMaxSpeed);
			lpObj->m_MagicSpeed = min(lpObj->m_MagicSpeed + this->GetExcOptionValue(lpObj, lpObj->m_MagicSpeed, iOperator, iValue, iFormulaID, lpItem), iMaxSpeed);
		}
			break;
		case 3:	// reflect
			lpObj->DamageReflect += iRateValue;
			break;
	}

	switch (Effect.btDefense)
	{
		case 1:
			lpObj->DamageMinus += iRateValue;
			break;
		case 2:
			lpObj->m_SuccessfulBlocking += this->GetExcOptionValue(lpObj, lpObj->m_SuccessfulBlocking, iOperator, iValue, iFormulaID, lpItem);

			if (g_ConfigRead.calc.ExcDefenseSuccessRateAffectsPvP == true)	// dump 1404E15A1: same option on the PvP defense rate
			{
				lpObj->m_PlayerData->m_DefenseRatePvP += this->GetExcOptionValue(lpObj, (int)lpObj->m_PlayerData->m_DefenseRatePvP, iOperator, iValue, iFormulaID, lpItem);
			}
			break;
		case 3:
			lpObj->m_iDamageDecrease += this->GetExcOptionValue(lpObj, 1, iOperator, iValue, iFormulaID, lpItem);
			break;
		case 4:
			lpObj->m_PlayerData->m_wSetOpAddDefense2 += this->GetExcOptionValue(lpObj, 1, iOperator, iValue, iFormulaID, lpItem);
			break;
		case 5:
			lpObj->m_PlayerData->m_wLegendaryElementalDefense += this->GetExcOptionValue(lpObj, 1, iOperator, iValue, iFormulaID, lpItem);
			break;
	}

	switch (Effect.btLife)
	{
		case 1: lpObj->MonsterDieGetLife++; break;
		case 2: lpObj->AddLife += this->GetExcOptionValue(lpObj, (int)lpObj->MaxLife, iOperator, iValue, iFormulaID, lpItem); break;
		case 3: lpObj->AddLife += this->GetExcOptionValue(lpObj, 1, iOperator, iValue, iFormulaID, lpItem); break;
	}

	switch (Effect.btMana)
	{
		case 1: lpObj->MonsterDieGetMana++; break;
		case 2: lpObj->AddMana += this->GetExcOptionValue(lpObj, (int)lpObj->MaxMana, iOperator, iValue, iFormulaID, lpItem); break;
		case 3: lpObj->AddMana += this->GetExcOptionValue(lpObj, 1, iOperator, iValue, iFormulaID, lpItem); break;
	}

	switch (Effect.btSkill)
	{
		case 1: lpObj->AddBP += iRateValue; break;
		case 2: lpObj->AddLeadership += iRateValue; break;
	}
}

// dump 1404E0760
void CItemOptionTypeMng::CalcExcOptionEffect(LPOBJ lpObj)
{
	for (int i = 0; i < INVETORY_WEAR_SIZE; i++)
	{
		CItem * lpItem = &lpObj->pInventory[i];

		if (lpItem->IsItem() == FALSE || lpItem->m_Durability == 0.0f || lpItem->m_IsValidItem == false || lpItem->IsExtItem() == FALSE)
		{
			continue;
		}

		bool bSocket = ItemAttribute[lpItem->m_Type].ItemCategory == ITEMTYPE_SOCKET;

		for (int j = 0; j < MAX_EXCELLENT_COMMON_OPTIONS; j++)
		{
			COMMON_EXT_OPTION_TYPE * lpOption = &this->m_CommonExtOptionType[j];

			if (this->IsExcOptionKind(lpOption, lpItem->m_Type) == false)
			{
				continue;
			}

			if (lpOption->OptionNumber >= 6 && bSocket == true)
			{
				continue;
			}

			if (this->HasExcOption(lpItem->m_NewOption, lpItem->m_SocketOption, lpOption->OptionNumber) == true)
			{
				this->ApplyExcOptionEffect(lpObj, lpOption->Effect, lpOption->OptionValue, lpOption->Operator, lpOption->FormulaID, i);
			}
		}
	}
}

COMMON_EXT_OPTION_TYPE * CItemOptionTypeMng::GetCommonExcOption(int ExcOptionID)
{
	for (int i = 0; i < MAX_EXCELLENT_COMMON_OPTIONS; i++)
	{
		if (this->m_CommonExtOptionType[i].OptionID != -1 && this->m_CommonExtOptionType[i].OptionID == ExcOptionID)
		{
			return &this->m_CommonExtOptionType[i];
		}
	}

	return NULL;
}

// the Value of the "obtains (life / x) per kill" option (Life / Mana effect 1)
int CItemOptionTypeMng::GetMonsterDieRecoveryValue(bool bMana)
{
	for (int i = 0; i < MAX_EXCELLENT_COMMON_OPTIONS; i++)
	{
		COMMON_EXT_OPTION_TYPE * lpOption = &this->m_CommonExtOptionType[i];

		if (lpOption->OptionID != -1 && ((bMana == false && lpOption->Effect.btLife == 1) || (bMana == true && lpOption->Effect.btMana == 1)))
		{
			return lpOption->OptionValue;
		}
	}

	return 0;
}

// dump 1404E0960: the wing in slot 7 by KindA / KindB
void CItemOptionTypeMng::CalcWingOptionEffect(LPOBJ lpObj)
{
	CItem * lpItem = &lpObj->pInventory[7];

	if (lpItem->IsItem() == FALSE || lpItem->m_Durability == 0.0f || lpItem->m_IsValidItem == false || lpItem->IsExtItem() == FALSE)
	{
		return;
	}

	LPITEM_ATTRIBUTE lpAttr = GetItemAttr(lpItem->m_Type);

	if (lpAttr == NULL)
	{
		return;
	}

	for (int i = 0; i < MAX_EXCELLENT_WING_OPTIONS; i++)
	{
		WING_EXT_OPTION_TYPE * lpOption = &this->m_WingExtOptionType[i];

		if (lpOption->OptionID == -1 || lpOption->ItemKindA != lpAttr->ItemKindA || lpOption->ItemKindB != lpAttr->ItemKindB)
		{
			continue;
		}

		if (this->HasExcOption(lpItem->m_NewOption, lpItem->m_SocketOption, lpOption->OptionNumber) == true)
		{
			this->ApplyExcOptionEffect(lpObj, lpOption->Effect, lpOption->OptionValue, lpOption->Operator, lpOption->FormulaID, 7);
		}
	}
}

WING_EXT_OPTION_TYPE * CItemOptionTypeMng::GetWingOption(int ExcOptionID)
{
	for (int i = 0; i < MAX_EXCELLENT_WING_OPTIONS; i++)
	{
		if (this->m_WingExtOptionType[i].OptionID != -1 && this->m_WingExtOptionType[i].OptionID == ExcOptionID)
		{
			return &this->m_WingExtOptionType[i];
		}
	}

	return NULL;
}

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

bool CItemOptionTypeMng::LoadGuardianItemOption(char * pchFileName)
{
	// S22 IGC.GameServer_R_dump.exe sub_1404DECC0: 40 option / elite entries set to -1, rates cleared
	for (int i = 0; i < MAX_GUARDIAN_OPTION_DATA; i++)
	{
		memset(&this->m_GuardianOption[i], -1, sizeof(this->m_GuardianOption[i]));
		memset(&this->m_GuardianEliteOption[i], -1, sizeof(this->m_GuardianEliteOption[i]));
	}

	memset(this->m_iGuardianOptionRate, 0, sizeof(this->m_iGuardianOptionRate));
	this->m_iGuardianHPRecoveryOptRate = 3;

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(pchFileName);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("[ItemOptionTypeMng] GuardianItemOption Script file Load failed. (%s) (%s)", pchFileName, res.description());
		return false;
	}

	pugi::xml_node main = file.child("GuardianItemOption");
	pugi::xml_node settings = main.child("OptionSettings");
	int iCount = 0;

	this->m_iGuardianHPRecoveryOptRate = settings.attribute("HPRecoveryOptRate").as_int(3);

	for (pugi::xml_node guardian = settings.child("Guardian"); guardian && iCount < MAX_GUARDIAN_OPTION_DATA; guardian = guardian.next_sibling())
	{
		GUARDIAN_OPTION_DATA & Data = this->m_GuardianOption[iCount++];

		Data.iNumber = guardian.attribute("Number").as_int(0);
		Data.iOptionNumber = guardian.attribute("OptionNumber").as_int(0);
		Data.iFormulaID = guardian.attribute("FormulaID").as_int(0);
		Data.iLowerBound = guardian.attribute("LowerBound").as_int(0);
		Data.iUpperBound = guardian.attribute("UpperBound").as_int(0);
	}

	pugi::xml_node rate = main.child("OptionRate");

	this->m_iGuardianOptionRate[0] = rate.attribute("One").as_int(0);
	this->m_iGuardianOptionRate[1] = rate.attribute("Two").as_int(0);
	this->m_iGuardianOptionRate[2] = rate.attribute("Three").as_int(0);
	this->m_iGuardianOptionRate[3] = rate.attribute("Four").as_int(0);

	iCount = 0;

	for (pugi::xml_node guardian = main.child("EliteOptionSettings").child("Guardian"); guardian && iCount < MAX_GUARDIAN_OPTION_DATA; guardian = guardian.next_sibling())
	{
		GUARDIAN_ELITE_OPTION_DATA & Data = this->m_GuardianEliteOption[iCount++];

		Data.iNumber = guardian.attribute("Number").as_int(0);
		Data.iOptionSet = guardian.attribute("OptionSet").as_int(0);
		Data.iOptionNumber[0] = guardian.attribute("OptionNumber1").as_int(0);
		Data.iFormulaID[0] = guardian.attribute("FormulaID1").as_int(0);
		Data.iValueType[0] = guardian.attribute("ValueType1").as_int(0);
		Data.iOptionNumber[1] = guardian.attribute("OptionNumber2").as_int(0);
		Data.iFormulaID[1] = guardian.attribute("FormulaID2").as_int(0);
		Data.iValueType[1] = guardian.attribute("ValueType2").as_int(0);
	}

	return true;
}

// guardian number of the OptionSettings / EliteOptionSettings by item (dump: fixed item codes)
int CItemOptionTypeMng::GetGuardianNumber(int iItemCode)
{
	switch (iItemCode)
	{
		case 6615: return 1;
		case 6627: case 6628: return 2;
		case 6219: case 6220: return 3;
		case 6227: case 6228: return 4;
		case 6237: case 6238: return 5;
		case 6195: case 6196: return 6;
		case 6197: case 6198: return 7;
		case 6199: case 6200: return 8;
	}

	return -1;
}

// S22 IGC.GameServer_R_dump.exe sub_1404E25C0: 40 entries of 0x14 bytes at this+0x1A298
GUARDIAN_OPTION_DATA * CItemOptionTypeMng::GetGuardianOption(int iNumber, int iOptionNumber)
{
	for (int i = 0; i < MAX_GUARDIAN_OPTION_DATA; i++)
	{
		if (this->m_GuardianOption[i].iNumber == iNumber && this->m_GuardianOption[i].iOptionNumber == iOptionNumber)
		{
			return &this->m_GuardianOption[i];
		}
	}

	return NULL;
}

GUARDIAN_ELITE_OPTION_DATA * CItemOptionTypeMng::GetGuardianEliteOption(int iNumber, int iOptionSet)
{
	for (int i = 0; i < MAX_GUARDIAN_OPTION_DATA; i++)
	{
		if (this->m_GuardianEliteOption[i].iNumber == iNumber && this->m_GuardianEliteOption[i].iOptionSet == iOptionSet)
		{
			return &this->m_GuardianEliteOption[i];
		}
	}

	return NULL;
}

int CItemOptionTypeMng::GetGuardianOptionCount(int iNumber, LPBYTE lpSocketOption)
{
	if (lpSocketOption == NULL)
	{
		return 0;
	}

	int iCount = 0;

	for (int i = 0; i < MAX_GUARDIAN_OPTION; i++)
	{
		if (lpSocketOption[i] != 0xFF && this->GetGuardianOption(iNumber, lpSocketOption[i]) != NULL)
		{
			iCount++;
		}
	}

	return iCount;
}

// iCount <= 0 (or iMode 2): count by OptionRate, iMode 2 keeps at least iCount; iMode >= 1 also draws the elite option set 0..4
bool CItemOptionTypeMng::MakeGuardianOption(int iItemCode, LPBYTE lpSocketOption, int iCount, int iMode)
{
	int iNumber = this->GetGuardianNumber(iItemCode);

	if (iNumber == -1 || lpSocketOption == NULL)
	{
		return false;
	}

	int iOptionCount = 0;

	if (iCount <= 0 || iMode == 2)
	{
		int iRand = rand() % 10000 + 1;
		int iSum = 0;

		for (int i = 0; i < MAX_GUARDIAN_OPTION; i++)
		{
			if (iRand >= iSum && iRand <= iSum + this->m_iGuardianOptionRate[i])
			{
				iOptionCount = i + 1;
				break;
			}

			iSum += this->m_iGuardianOptionRate[i];
		}

		if (iMode == 2 && iOptionCount < iCount)
		{
			iOptionCount = iCount;
		}
	}
	else
	{
		iOptionCount = (iCount > MAX_GUARDIAN_OPTION) ? MAX_GUARDIAN_OPTION : iCount;
	}

	if (iOptionCount <= 0)
	{
		return false;
	}

	int iAvailable = 0;

	for (int i = 0; i < MAX_GUARDIAN_OPTION_DATA; i++)
	{
		if (this->m_GuardianOption[i].iNumber == iNumber && this->m_GuardianOption[i].iOptionNumber != -1)
		{
			iAvailable++;
		}
	}

	if (iAvailable == 0)
	{
		return false;
	}

	if (iOptionCount > iAvailable)
	{
		iOptionCount = iAvailable;
	}

	memset(lpSocketOption, 0xFF, MAX_GUARDIAN_OPTION);

	while (iOptionCount > 0)
	{
		BYTE btOption = rand() % iAvailable;
		bool bExist = false;

		for (int i = 0; i < MAX_GUARDIAN_OPTION; i++)
		{
			if (lpSocketOption[i] == btOption)
			{
				bExist = true;
				break;
			}
		}

		if (bExist == true)
		{
			continue;
		}

		for (int i = 0; i < MAX_GUARDIAN_OPTION; i++)
		{
			if (lpSocketOption[i] == 0xFF)
			{
				lpSocketOption[i] = btOption;
				break;
			}
		}

		iOptionCount--;
	}

	if (iMode >= 1)
	{
		lpSocketOption[4] = (rand() % 5) & 0x0F;
	}

	return true;
}

int CItemOptionTypeMng::GetGuardianOptionValue(LPOBJ lpObj, int iType, int iOption)
{
	if (lpObj->Type != OBJ_USER || lpObj->m_btGuardianPetPos >= INVENTORY_SIZE)
	{
		return 0;
	}

	CItem * lpItem = &lpObj->pInventory[lpObj->m_btGuardianPetPos];

	// dump 1404E26BC..1404E26CD: a guardian mount (KindB 79) that is ridden (CItem+248, the port's m_JewelOfHarmonyOption flag 1)
	if (lpItem->IsItem() == FALSE || lpItem->m_Durability <= 0.0f || (lpItem->IsPeriodItem() == TRUE && lpItem->IsPeriodItemExpire() == TRUE) ||
		ItemAttribute[lpItem->m_Type].ItemKindB != 79 || lpItem->m_JewelOfHarmonyOption != 1)
	{
		return 0;
	}

	int iNumber = this->GetGuardianNumber(lpItem->m_Type);

	if (iNumber == -1)
	{
		return 0;
	}

	if (iType == GUARDIAN_VALUE_BASE)
	{
		return (iOption == 0) ? 7 : 0;
	}

	if (iType == GUARDIAN_VALUE_OPTION)
	{
		for (int i = 0; i < MAX_GUARDIAN_OPTION; i++)
		{
			if (lpItem->m_SocketOption[i] == 0xFF || lpItem->m_SocketOption[i] != iOption)
			{
				continue;
			}

			GUARDIAN_OPTION_DATA * lpData = this->GetGuardianOption(iNumber, iOption);

			if (lpData == NULL)
			{
				continue;
			}

			double dArg = lpItem->m_Level;
			double dValue = 0.0;

			g_FormulaData.GetValue(FORMULA_TYPE_GUARDIAN_ITEM, lpData->iFormulaID, &dArg, 1, dValue);

			if (iOption == GUARDIAN_OPT_DEFENSE_PER_LEVEL || iOption == GUARDIAN_OPT_DAMAGE_PER_LEVEL)
			{
				int iLevel = lpObj->Level + (g_ConfigRead.calc.NotAddMasterLevelToLevel == true ? 0 : lpObj->m_PlayerData->MasterLevel);	// dump 1404E2785

				if (iLevel <= lpData->iLowerBound)
				{
					return (int)dValue;
				}

				int iCap = (lpData->iUpperBound > 0 && iLevel > lpData->iUpperBound) ? lpData->iUpperBound : iLevel;
				int iLevels = (lpData->iLowerBound > 0) ? iCap - lpData->iLowerBound : iCap;

				if (iLevels > 0)
				{
					return (int)((float)iLevels * (float)dValue / 20.0f);
				}
			}

			return (int)dValue;
		}

		return 0;
	}

	if (iType == GUARDIAN_VALUE_ELITE && lpItem->m_SocketOption[4] != 0xFF)
	{
		GUARDIAN_ELITE_OPTION_DATA * lpData = this->GetGuardianEliteOption(iNumber, lpItem->m_SocketOption[4]);

		if (lpData == NULL)
		{
			return 0;
		}

		for (int i = 0; i < 2; i++)
		{
			if (lpData->iOptionNumber[i] == iOption)
			{
				double dArg = lpItem->m_Level;
				double dValue = 0.0;

				g_FormulaData.GetValue(FORMULA_TYPE_GUARDIAN_ITEM, lpData->iFormulaID[i], &dArg, 1, dValue);
				return (int)dValue;
			}
		}
	}

	return 0;
}

// dump 140688C60: option 4 of the guardian of a user hit by an attack (CObjAttack::Attack, after the damage, when the item of
// m_btGuardianPetPos is a guardian): HPRecoveryOptRate % chance (1..100) to recover the option value, up to MaxLife + AddLife.
// The life is sent in any case.
// Called from CObjAttack::Attack when the target wears a guardian.
void CItemOptionTypeMng::GuardianHPRecovery(LPOBJ lpObj)
{
	if (lpObj->Type != OBJ_USER)
	{
		return;
	}

	if ((int)(GetLargeRand() % 100 + 1) <= this->m_iGuardianHPRecoveryOptRate && lpObj->m_btGuardianPetPos < INVENTORY_SIZE &&
		ItemAttribute[lpObj->pInventory[lpObj->m_btGuardianPetPos].m_Type].ItemKindB == 79)
	{
		int iValue = this->GetGuardianOptionValue(lpObj, GUARDIAN_VALUE_OPTION, GUARDIAN_OPT_HP_RECOVERY);

		if (iValue > 0)
		{
			lpObj->Life = min(lpObj->Life + iValue, lpObj->MaxLife + lpObj->AddLife);
		}
	}

	GSProtocol.GCReFillSend(lpObj->m_Index, (int)lpObj->Life, 0xFF, 0, lpObj->iShield);
}

// dump 14057C120: attack / wizardry / curse damage, defense and the base attack speed of the equipped guardian
void CItemOptionTypeMng::CalcGuardianOption(LPOBJ lpObj)
{
	if (lpObj->Type != OBJ_USER || lpObj->m_btGuardianPetPos >= INVENTORY_SIZE || lpObj->pInventory[lpObj->m_btGuardianPetPos].IsItem() == FALSE ||
		ItemAttribute[lpObj->pInventory[lpObj->m_btGuardianPetPos].m_Type].ItemKindB != 79)
	{
		return;
	}

	int iDamage = this->GetGuardianOptionValue(lpObj, GUARDIAN_VALUE_OPTION, GUARDIAN_OPT_DAMAGE_PER_LEVEL);
	int iDefense = this->GetGuardianOptionValue(lpObj, GUARDIAN_VALUE_OPTION, GUARDIAN_OPT_DEFENSE_PER_LEVEL);
	int iSpeed = this->GetGuardianOptionValue(lpObj, GUARDIAN_VALUE_BASE, 0);

	lpObj->m_AttackDamageMinLeft += iDamage;
	lpObj->m_AttackDamageMaxLeft += iDamage;
	lpObj->m_AttackDamageMinRight += iDamage;
	lpObj->m_AttackDamageMaxRight += iDamage;
	lpObj->m_MagicDamageMin += iDamage;
	lpObj->m_MagicDamageMax += iDamage;
	lpObj->m_CurseDamageMin += iDamage;
	lpObj->m_CurseDamageMax += iDamage;
	lpObj->m_Defense += iDefense;
	lpObj->m_AttackSpeed += iSpeed;
	lpObj->m_MagicSpeed += iSpeed;
}

// dump 1404E1BB0: the old bits 0x10 / 0x08 of m_NewOption become the option numbers 6 / 7 in the first free of the
// sockets 0..2 (nothing if the number is already there)
void CItemOptionTypeMng::ConvertOldExcOption(BYTE & btExcOption, BYTE * btSocket)
{
	static const BYTE btOldBit[2] = { 0x10, 0x08 };
	static const BYTE btNumber[2] = { 6, 7 };

	for (int n = 0; n < 2; n++)
	{
		if ((btExcOption & btOldBit[n]) == 0)
		{
			continue;
		}

		btExcOption &= ~btOldBit[n];

		if (btSocket[0] == btNumber[n] || btSocket[1] == btNumber[n] || btSocket[2] == btNumber[n])
		{
			continue;
		}

		for (int i = 0; i < 3; i++)
		{
			if (btSocket[i] == 0xFF)
			{
				btSocket[i] = btNumber[n];
				break;
			}
		}
	}
}
