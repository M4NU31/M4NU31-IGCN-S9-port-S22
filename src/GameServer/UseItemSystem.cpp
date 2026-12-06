//////////////////////////////////////////////////////////////////////
// UseItemSystem.cpp
#include "stdafx.h"
#include "UseItemSystem.h"
#include "user.h"
#include "protocol.h"
#include "TLog.h"
#include "BuffEffectSlot.h"
#include "ItemAddOption.h"

CUseItemSystem g_UseItemSystem;

CUseItemSystem::CUseItemSystem()
{
	this->m_bEnable = false;
	this->m_wMaxConcurrentUse = 1;
}

CUseItemSystem::~CUseItemSystem()
{
}

void CUseItemSystem::Load(LPSTR szFile)
{
	this->m_bEnable = false;
	this->m_vtItem.clear();

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		return;
	}

	pugi::xml_node main = file.child("UseItemSystem");

	this->m_bEnable = main.attribute("Enabled").as_bool(false);
	this->m_wMaxConcurrentUse = main.attribute("MaxConcurrentUse").as_int(1);
	this->m_strErrorMessage = main.attribute("ErrorMessage").as_string("");
	this->m_strErrorMessage2 = main.attribute("ErrorMessage2").as_string("");

	for (pugi::xml_node item = main.child("Item"); item; item = item.next_sibling("Item"))
	{
		this->m_vtItem.push_back(ITEMGET(item.attribute("Cat").as_int(0), item.attribute("Index").as_int(0)));
	}
}

bool CUseItemSystem::IsUseItem(int iItemType)
{
	if (this->m_bEnable == false)
	{
		return false;
	}

	for (std::vector<WORD>::iterator It = this->m_vtItem.begin(); It != this->m_vtItem.end(); It++)
	{
		if (*It == iItemType)
		{
			return true;
		}
	}

	return false;
}

// dump 1402E97C0: 0xFE wears the item (254) when no item of the same kind is worn and MaxConcurrentUse allows it, 0xFF takes it off (255)
int CUseItemSystem::Toggle(OBJECTSTRUCT * lpObj, int iPos, BYTE btValue)
{
	CItem * lpItem = &lpObj->pInventory[iPos];

	if (btValue == 0xFE)
	{
		int iActive = 0;

		for (int n = INVETORY_WEAR_SIZE; n < MAIN_INVENTORY_SIZE; n++)
		{
			if (n == iPos || lpObj->pInventory[n].IsItem() == FALSE || lpObj->pInventory[n].m_Durability != 254.0f || this->IsUseItem(lpObj->pInventory[n].m_Type) == false)
			{
				continue;
			}

			if (lpObj->pInventory[n].m_Type == lpItem->m_Type)
			{
				MsgOutput(lpObj->m_Index, (char *)this->m_strErrorMessage2.c_str());
				return 0;
			}

			iActive++;
		}

		if (iActive >= this->m_wMaxConcurrentUse)
		{
			MsgOutput(lpObj->m_Index, (char *)this->m_strErrorMessage.c_str(), this->m_wMaxConcurrentUse);
			return 0;
		}

		if (lpItem->m_Durability == 255.0f)
		{
			lpItem->m_Durability = 254.0f;
			return 0xFE;
		}

		return 0;
	}

	if (lpItem->m_Durability == 254.0f)
	{
		lpItem->m_Durability = 255.0f;

		LPBUFF_EFFECT_DATE lpEffect = g_BuffEffectSlot.GetEffectDataFromItemCode(lpItem->m_Type);

		if (lpEffect != NULL)
		{
			gObjRemoveBuffEffect(lpObj, lpEffect->BuffIndex);
		}

		return 0xFF;
	}

	return 0;
}

// dump gObjInventoryEquipment: the worn items keep their buff with the ItemOptionManager effect values
void CUseItemSystem::ApplyBuffs(OBJECTSTRUCT * lpObj)
{
	if (this->m_bEnable == false || lpObj->Type != OBJ_USER)
	{
		return;
	}

	for (int n = INVETORY_WEAR_SIZE; n < MAIN_INVENTORY_SIZE; n++)
	{
		CItem * lpItem = &lpObj->pInventory[n];

		if (lpItem->IsItem() == FALSE || this->IsUseItem(lpItem->m_Type) == false)
		{
			continue;
		}

		LPBUFF_EFFECT_DATE lpEffect = g_BuffEffectSlot.GetEffectDataFromItemCode(lpItem->m_Type);

		if (lpEffect == NULL)
		{
			continue;
		}

		if (lpItem->m_Durability != 254.0f)
		{
			continue;
		}

		if (gObjCheckUsedBuffEffect(lpObj, lpEffect->BuffIndex) == true)
		{
			continue;
		}

		if (g_ItemAddOption.IsValidEffect(lpItem->m_Type) == true)
		{
			LPITEMEFFECT lpItemEffect = g_ItemAddOption.GetItemEffectData(lpItem->m_Type);

			gObjAddBuffEffect(lpObj, lpEffect->BuffIndex, lpItemEffect->wEffectType1, lpItemEffect->iEffectValue1, lpItemEffect->wEffectType2, lpItemEffect->iEffectValue2, -10);
		}
		else
		{
			gObjAddBuffEffect(lpObj, lpEffect->BuffIndex);
		}
	}
}
