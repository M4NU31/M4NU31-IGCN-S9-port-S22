//////////////////////////////////////////////////////////////////////
// BotSystem.cpp
#include "StdAfx.h"
#include "BotSystem.h"
#include "user.h"
#include "protocol.h"
#include "TLog.h"
#include "GameMain.h"
#include "ObjCalCharacter.h"
#include "configread.h"
#include "BuffEffectSlot.h"
#include "MapServerManager.h"
#include "DSProtocol.h"
#include "VipSys.h"
#include "ItemDropControl.h"
#include "EarringAttribute.h"
#include "ItemOptionTypeMng.h"
#include "ItemSocketOptionSystem.h"
#include "LargeRand.h"
#include "StaticOptionSystem.h"

CBotSystem g_BotSystem;

CBotSystem::CBotSystem()
{

}

CBotSystem::~CBotSystem()
{

}

void CBotSystem::Init()
{
	this->iCount = 0;
	this->LoadData(g_ConfigRead.GetPath("BotList.xml"));
}

void CBotSystem::LoadData(LPSTR szFile)
{
	this->m_BotData.clear();
	pugi::xml_document doc;
	pugi::xml_parse_result result = doc.load_file(szFile);

	if( result.status != pugi::status_ok )
	{
		g_Log.Add("[%s]::LoadFile() -> Failed!",szFile);
		return;
	}

	pugi::xml_node botsystem = doc.child("BotSystem");
	pugi::xml_node list = botsystem.child("List");
	for( pugi::xml_node bots = list.child("Bot"); bots; bots = bots.next_sibling())
	{
		_sBOT_SETTINGS sBot;
		sBot.wID = bots.attribute("Id").as_int();
		sBot.btType = bots.attribute("Type").as_int();
		sBot.btClass = bots.attribute("Class").as_int();
		sBot.btMap = bots.attribute("Map").as_int();
		sBot.btX = bots.attribute("PosX").as_int();
		sBot.btY = bots.attribute("PosY").as_int();
		sBot.btDir = bots.attribute("Dir").as_int();
		sBot.btVipType = bots.attribute("VipType").as_int();
		sBot.btCoinType = bots.attribute("CoinType").as_int();
		sBot.iCoinValue = bots.attribute("Money").as_int();
		sBot.wStrength = bots.attribute("Strength").as_int();
		sBot.wDexterity = bots.attribute("Dexterity").as_int();
		sBot.wVitality = bots.attribute("Vitality").as_int();
		sBot.wEnergy = bots.attribute("Energy").as_int();
		sBot.sName = bots.attribute("Name").as_string();
		sBot.sPathActionFile = bots.attribute("File").as_string();
		sBot.bEnabled = bots.attribute("Enable").as_bool();
		this->m_BotData.insert(std::pair<int, _sBOT_SETTINGS>(sBot.wID, sBot));
		this->iCount++;
	}

	for( pugi::xml_node botgear = botsystem.child("BotGear"); botgear; botgear = botgear.next_sibling())
	{
		WORD wBotId = botgear.attribute("Id").as_int();
		// TODO(S22): BotGear FlagCat / FlagIndex (flag item of the bot, 'Flag and Shop' plugin, -1 = none) are read by the
		// virtualized part of CBotSystem::LoadData (1402FEC9D) and used by the virtualized tail of the bot charset builder
		// (1403021F0); the port has no flag item slot to show them
		for( pugi::xml_node gear = botgear.child("Gear"); gear; gear = gear.next_sibling())
		{
			int Slot = gear.attribute("Slot").as_int();
			_sBOT_INVENTORY_WEAR_ITEMS *sItems = &this->m_BotData[wBotId].m_Items[Slot];
			sItems->wItemID = ITEMGET(gear.attribute("ItemCat").as_int(),gear.attribute("ItemIndex").as_int());
			sItems->btItemLv = gear.attribute("ItemLevel").as_int();
		}
	}
	this->SetAllBots();

}
bool CBotSystem::LoadBotSpecializationData(int aIndex, LPSTR szFile, BYTE type)
{
	pugi::xml_document doc;
	pugi::xml_parse_result result = doc.load_file(szFile);

	if( result.status != pugi::status_ok )
	{
		MessageBoxA(0,"Failed to load bot specialization. Check your configs","ERROR",0);
		return false;
	}
	LPOBJ lpObj = &gObj[aIndex];
	int iBuffCounter = 0;
	int wBotIndex = lpObj->m_PlayerData->wBotIndex;
	switch(type)
	{
		case BOT_BUFFER:
			{
				pugi::xml_node BuffList = doc.child("BuffList");
				for( pugi::xml_node buffs = BuffList.child("Buff"); buffs; buffs = buffs.next_sibling())
				{
					lpObj->m_BotBuffs[iBuffCounter].wBuffId = buffs.attribute("Id").as_int();
					lpObj->m_BotBuffs[iBuffCounter].wDuration = buffs.attribute("Duration").as_int();
					lpObj->m_BotBuffs[iBuffCounter].iEffect = buffs.attribute("EffectValue").as_int();
					lpObj->m_BotBuffs[iBuffCounter].wEffectType = buffs.attribute("EffectType").as_int();
					//gObjMagicAdd(lpObj,lpObj->m_BotBuffs[iBuffCounter].wBuffId ,0);
					iBuffCounter++;
					
				}

			}
			break;
		case BOT_TRADE:
			{
				// S22 <ItemList><CraftItem ID Cat Index Level Durability Skill Luck Option SetItem Elemental Exc Socket Count SuccessRate>
				//	<ReqItem ID Cat Index Durability MinLevel Skill Luck Option SetItem Elemental Exc Socket Count/> (dump 1402FEFE0)
				pugi::xml_node ItemList = doc.child("ItemList");
				for( pugi::xml_node craft = ItemList.child("CraftItem"); craft; craft = craft.next_sibling("CraftItem"))
				{
					sBOT_CRAFTING sCrafting;
					int iIdx = craft.attribute("ID").as_int(0);
					this->ReadCraftItem(craft, sCrafting.m_Reward, false);
					sCrafting.RewardCount = craft.attribute("Count").as_int(0);
					sCrafting.iSuccessRate = craft.attribute("SuccessRate").as_int(0);
					sCrafting.iReqCount = 0;
					sCrafting.iTotalReqCount = 0;

					for( pugi::xml_node requirements = craft.child("ReqItem"); requirements; requirements = requirements.next_sibling("ReqItem"))
					{
						s_BOT_CRAFTING_ITEM_STRUCT sReq;
						int iReqIdx = requirements.attribute("ID").as_int(0);
						this->ReadCraftItem(requirements, sReq, true);
						sCrafting.iReqCount++;
						sCrafting.iTotalReqCount += sReq.iCount;
						sCrafting.m_Requirements.insert(std::pair<int, s_BOT_CRAFTING_ITEM_STRUCT>(iReqIdx, sReq));
					}
					this->m_BotData[wBotIndex].m_Crafting.insert(std::pair<int,sBOT_CRAFTING>(iIdx,sCrafting));
				}
			}
			break;
		case BOT_SHOP:
			{
				sBOT_PSHOP sBotShop;
				ZeroMemory(&sBotShop,sizeof(sBotShop));
				
				int index = 0;
				pugi::xml_node xmlShopItemList = doc.child("ShopItemList");
				sBotShop.iCoinType = xmlShopItemList.attribute("CoinType").as_int();
				//sprintf(sBotShop.szBotShopName,"%s",doc.attribute("ShopTitle").as_string());
				sBotShop.szBotShopName = xmlShopItemList.attribute("ShopTitle").as_string();
				for( pugi::xml_node xmlItem = xmlShopItemList.child("Item"); xmlItem; xmlItem = xmlItem.next_sibling())
				{
					s_BOT_SHOP_ITEM sItem;
					WORD wItemCat = xmlItem.attribute("ItemCat").as_int();
					WORD wItemIdx = xmlItem.attribute("ItemIndex").as_int();
					sItem.wItemId = ITEMGET(wItemCat,wItemIdx);
					sItem.iValue = xmlItem.attribute("Value").as_int();
					sItem.btDur = xmlItem.attribute("Dur").as_int();
					sItem.btOpt = xmlItem.attribute("AddOption").as_int();
					sItem.btLuck = xmlItem.attribute("Luck").as_int();
					sItem.btSkill = xmlItem.attribute("Skill").as_int();
					sItem.btExc = xmlItem.attribute("Excellent").as_int();
					sItem.btAnc = xmlItem.attribute("Ancient").as_int();
					sItem.btSocket[0] = xmlItem.attribute("Socket1").as_int();
					sItem.btSocket[1] = xmlItem.attribute("Socket2").as_int();
					sItem.btSocket[2] = xmlItem.attribute("Socket3").as_int();
					sItem.btSocket[3] = xmlItem.attribute("Socket4").as_int();
					sItem.btSocket[4] = xmlItem.attribute("Socket5").as_int();
					sBotShop.pItems[index] = sItem;
					index++;
				}
				sBotShop.iItemCount = index;
				this->m_BotData[wBotIndex].m_Shop = sBotShop;
				this->StoreAddItems(wBotIndex);
				
			}
			break;
		default:
			g_Log.AddC(TColor::Red,"[UNKNOWN SPECIALIZATION] %s %d",this->m_BotData[aIndex].sName.c_str(),type);
			break;
	}
}

void CBotSystem::SetAllBots()
{
	g_Log.AddC(TColor::Aqua,"--- START OF SetAllBots() ---");

	DWORD dwStartTime = GetTickCount();
	int iCount = this->m_BotData.size();
	for(std::map<int,_sBOT_SETTINGS>::iterator It = this->m_BotData.begin(); It != this->m_BotData.end(); It++)
	{
		_sBOT_SETTINGS  * pBot = &It->second;

		if(!pBot->bEnabled)
		{
			continue;
		}

		if (g_MapServerManager.CheckMapCanMove(pBot->btMap) == FALSE) // check if map exists on curr gameserver
		{
			continue;
		}

		int iIndex = this->AddBot(*pBot);

		if (!ObjectMaxRange(iIndex))
		{
			continue;
		}

		pBot->aIndex = iIndex;
		this->LoadBotSpecializationData(pBot->aIndex,g_ConfigRead.GetPath((char*)pBot->sPathActionFile.c_str()),pBot->btType);
		g_Log.AddC(TColor::Aqua,"[%d] BOT [%s] Type: [%d] Added Map [%d][%d][%d]",pBot->wID,pBot->sName,pBot->btType,pBot->btMap,pBot->btX,pBot->btY);
	}

	DWORD dwLoadTime = GetTickCount() - dwStartTime;

	g_Log.AddC(TColor::Aqua,"-- END OF SetAllBots(). Loaded in %d msec ---",dwLoadTime);

}

// Local SDK integration of S22 IGC.GameServer_R_dump.exe sub_14042B660/sub_140662A70/sub_140670B20/sub_140683D70: shared QWORD object-clock producer; native DWORD duration arithmetic is sign-extended only at its QWORD store.
int CBotSystem::AddBot(_sBOT_SETTINGS pBot)
{
	//--- declare
	int aIndex = gObjAddMonster(pBot.btMap);
	LPOBJ lpBotObj = &gObj[aIndex];
	//--- valide
	if (aIndex == -1)
	{
		g_Log.AddC(TColor::Red, "[%d][%s] Failed to add bot", pBot.wID, pBot.sName);
		return aIndex;
	}

	if (pBot.sName.size() > 10)
	{
		MessageBoxA(0, "Max Name length is 10 characters", "Bot System", 0);
		return aIndex;
	}
	//--- assign
	strcpy(lpBotObj->Name, pBot.sName.c_str());
	lpBotObj->MapNumber = pBot.btMap;
	lpBotObj->X = pBot.btX;
	lpBotObj->Y = pBot.btY;
	lpBotObj->m_PlayerData = new USER_DATA();
	lpBotObj->ConnectCheckTime = GetTickCount64();
	lpBotObj->TargetNumber = -1;
	lpBotObj->TargetNpcNumber = -1;
	lpBotObj->m_RecallMon = -1;
	lpBotObj->Connected = PLAYER_PLAYING;
	lpBotObj->m_PlayerData->ISBOT = true;
	lpBotObj->Live = TRUE;
	lpBotObj->DieRegen = 0;
	lpBotObj->m_State = 1;
	lpBotObj->Type = OBJ_USER;
	lpBotObj->Class = pBot.btClass;
	lpBotObj->BufferIndex = pBot.wID;
	lpBotObj->m_PlayerData->bt_BotType = 0;
	lpBotObj->m_PlayerData->lpGuild = NULL;
	lpBotObj->TX = lpBotObj->X;
	lpBotObj->TY = lpBotObj->Y;
	lpBotObj->m_OldX = lpBotObj->X;
	lpBotObj->m_OldY = lpBotObj->Y;
	lpBotObj->Dir = pBot.btDir;
	lpBotObj->StartX = lpBotObj->X;
	lpBotObj->StartY = lpBotObj->Y;
	lpBotObj->Level = 400;
	lpBotObj->m_PlayerData->Energy = pBot.wEnergy;
	lpBotObj->m_PlayerData->Dexterity = pBot.wDexterity;
	lpBotObj->m_PlayerData->Strength = pBot.wStrength;
	lpBotObj->m_PlayerData->Vitality = pBot.wVitality;
	lpBotObj->m_PlayerData->m_MPSkillOpt.Clear();
	lpBotObj->Leadership = 0;
	lpBotObj->m_AttackSpeed = 30;
	lpBotObj->m_PlayerData->m_bSecurityCheck = true;
	lpBotObj->m_PlayerData->m_bItemLockCheck = true; // dump CBotSystem::AddBot: PD+248 / +256

	lpBotObj->MaxLife = DCInfo.DefClass[lpBotObj->Class].Life + ((lpBotObj->Level + lpBotObj->m_PlayerData->MasterLevel) - 1) * DCInfo.DefClass[lpBotObj->Class].LevelLife + ((lpBotObj->m_PlayerData->Vitality - DCInfo.DefClass[lpBotObj->Class].Vitality) * DCInfo.DefClass[lpBotObj->Class].VitalityToLife);
	lpBotObj->MaxMana = DCInfo.DefClass[lpBotObj->Class].Mana + ((lpBotObj->Level + lpBotObj->m_PlayerData->MasterLevel) - 1) * DCInfo.DefClass[lpBotObj->Class].LevelMana + ((lpBotObj->m_PlayerData->Energy - DCInfo.DefClass[lpBotObj->Class].Energy) * DCInfo.DefClass[lpBotObj->Class].EnergyToMana);

	lpBotObj->Life = lpBotObj->MaxLife;
	lpBotObj->Mana = lpBotObj->MaxMana;
	lpBotObj->m_PlayerData->wBotIndex = pBot.wID;
	if (pBot.btType == BOT_TRADE)
	{
		lpBotObj->Trade = new CItem[TRADE_BOX_SIZE];
		lpBotObj->TradeMap = new BYTE[TRADE_BOX_MAP_SIZE];

		// MUB-39: a bot lives in a monster slot, so its inventories / event inventories and maps point to the shared pTempInventory
		// and its skill backup (m_lpMagicBack) is NULL (gObjInit). gObjInventoryTrans (CGTradeResponseRecv) needs private copies,
		// otherwise it fails and leaves the player stuck with pTransaction == 1. The bot gear is not stored here (m_Items / charset).
		lpBotObj->Inventory1 = new CItem[INVENTORY_SIZE];
		lpBotObj->Inventory2 = new CItem[INVENTORY_SIZE];
		lpBotObj->InventoryMap1 = new BYTE[INVENTORY_MAP_SIZE];
		lpBotObj->InventoryMap2 = new BYTE[INVENTORY_MAP_SIZE];
		lpBotObj->pEventInventory1 = new CItem[EVENT_INVENTORY_SIZE];
		lpBotObj->pEventInventory2 = new CItem[EVENT_INVENTORY_SIZE];
		lpBotObj->pEventInventoryMap1 = new BYTE[EVENT_INVENTORY_MAP_SIZE];
		lpBotObj->pEventInventoryMap2 = new BYTE[EVENT_INVENTORY_MAP_SIZE];
		lpBotObj->m_lpMagicBack = new CMagicInf[MAGIC_SIZE];

		for (int n = 0; n < INVENTORY_SIZE; n++)
		{
			lpBotObj->Inventory1[n].Clear();
			lpBotObj->Inventory2[n].Clear();
		}

		for (int n = 0; n < EVENT_INVENTORY_SIZE; n++)
		{
			lpBotObj->pEventInventory1[n].Clear();
			lpBotObj->pEventInventory2[n].Clear();
		}

		memset(lpBotObj->InventoryMap1, (BYTE)-1, INVENTORY_MAP_SIZE);
		memset(lpBotObj->InventoryMap2, (BYTE)-1, INVENTORY_MAP_SIZE);
		memset(lpBotObj->pEventInventoryMap1, (BYTE)-1, EVENT_INVENTORY_MAP_SIZE);
		memset(lpBotObj->pEventInventoryMap2, (BYTE)-1, EVENT_INVENTORY_MAP_SIZE);

		lpBotObj->InventoryCount1 = 0;
		lpBotObj->InventoryCount2 = 0;
		gObjSetInventory1Pointer(lpBotObj);
		gObjSetEventInventory1Pointer(lpBotObj);
	}
	if (pBot.btType == BOT_SHOP)
	{
		lpBotObj->pInventoryMap = new BYTE[INVENTORY_SIZE];
		lpBotObj->Inventory1 = new CItem[INVENTORY_SIZE];
		for (int n = 0; n < INVENTORY_SIZE; n++)
		{
			lpBotObj->Inventory1[n].Clear();
		}
		memset(&lpBotObj->pInventoryMap[0], (BYTE)-1, INVENTORY_SIZE); //
	}
	this->MakePreviewCharSet(aIndex, pBot.m_Items);
	return aIndex;
}

void CBotSystem::MakePreviewCharSet(int aIndex, _sBOT_INVENTORY_WEAR_ITEMS * pInv)
{
	if ( !ObjectMaxRange(aIndex ))
	{
		g_Log.Add("error : %s %d", __FILE__, __LINE__);
		return;
	}
	
	BYTE index;
	int itemindex;
	LPOBJ lpObj = &gObj[aIndex];
	
	BYTE OldCharSet[MAX_CHARSET_SIZE_OLD]; // 9.5 layout, converted to S22 at the end
	memset(OldCharSet, 0, sizeof(OldCharSet));

	if (g_ConfigRead.SeasonX == false)
	{
		OldCharSet[CS_CLASS] = CS_SET_CLASS(lpObj->Class);

		if (lpObj->m_PlayerData->ChangeUP == 1)
		{
			OldCharSet[CS_CLASS] |= CS_SET_CHANGEUP;
		}

		if (lpObj->m_PlayerData->ChangeUP >= 2)
		{
			OldCharSet[CS_CLASS] |= CS_SET_CHANGEUP;
			OldCharSet[CS_CLASS] |= CS_SET_CHANGEUP2;
		}
	}

	else
	{
		OldCharSet[CS_CLASS] = CS_SET_CLASS_SX(lpObj->Class);

		if (lpObj->m_PlayerData->ChangeUP == 1)
		{
			OldCharSet[CS_CLASS] |= CS_SET_CHANGEUP_SX;
		}

		if (lpObj->m_PlayerData->ChangeUP >= 2)
		{
			OldCharSet[CS_CLASS] |= CS_SET_CHANGEUP_SX;
			OldCharSet[CS_CLASS] |= CS_SET_CHANGEUP2_SX;
		}
	}

	// Set Class
	if (g_ConfigRead.SeasonX == false)
	{
		if ( lpObj->m_ActionNumber == 0x80 )
		{
			OldCharSet[CS_CLASS] |= 2;
		}
		else if ( lpObj->m_ActionNumber == 0x81 )
		{
			OldCharSet[CS_CLASS] |= 3;
		}

		else
		{
			OldCharSet[CS_CLASS] = OldCharSet[CS_CLASS];
		}
	}

	else
	{
		if ( lpObj->m_ActionNumber == 0x80 )
		{
			OldCharSet[CS_CLASS] |= 1;
		}
		else if ( lpObj->m_ActionNumber == 0x81 )
		{
			OldCharSet[CS_CLASS] |= 2;
		}

		else
		{
			OldCharSet[CS_CLASS] = OldCharSet[CS_CLASS];
		}
	}

	// Set Righth HAnd Item
	if(pInv[0].btItemLv > 0)
	{
		OldCharSet[CS_WEAPON1_DATA] |= DBI_GET_TYPE(pInv[0].wItemID);
		OldCharSet[CS_WEAPON1_TYPE] = DBI_GET_INDEX(pInv[0].wItemID);
	}
	else
	{
		OldCharSet[CS_WEAPON1_DATA] |= (BYTE)DBI_GET_INDEX(-1);
		OldCharSet[CS_WEAPON1_TYPE] = (BYTE)DBI_GET_INDEX(-1);
	}

	// Set Left Hand
	if(pInv[1].btItemLv > 0)
	{
		OldCharSet[CS_WEAPON2_DATA] |= DBI_GET_TYPE(pInv[1].wItemID);
		OldCharSet[CS_WEAPON2_TYPE] = DBI_GET_INDEX(pInv[1].wItemID);
	}
	else
	{
		OldCharSet[CS_WEAPON2_DATA] |= (BYTE)DBI_GET_TYPE(-1);
		OldCharSet[CS_WEAPON2_TYPE] = (BYTE)DBI_GET_INDEX(-1);
	}

	// Set Helmet
	if(pInv[2].btItemLv > 0)
	{
		OldCharSet[13] |= CS_SET_HELMET1(pInv[2].wItemID);
		OldCharSet[9]  |= CS_SET_HELMET2(pInv[2].wItemID);
		OldCharSet[3]  |= CS_SET_HELMET3(pInv[2].wItemID);
	}
	else
	{
		OldCharSet[13] |= CS_SET_HELMET1(-1);
		OldCharSet[9]  |= CS_SET_HELMET2(-1);
		OldCharSet[3]  |= CS_SET_HELMET3(-1);
	}
	// Set Armor
	if(pInv[3].btItemLv > 0)
	{
		OldCharSet[14] |= CS_SET_ARMOR1(pInv[3].wItemID);
		OldCharSet[9]  |= CS_SET_ARMOR2(pInv[3].wItemID);
		OldCharSet[3]  |= CS_SET_ARMOR3(pInv[3].wItemID);
	}
	else
	{
		OldCharSet[14] |= CS_SET_ARMOR1(-1);
		OldCharSet[9]  |= CS_SET_ARMOR2(-1);
		OldCharSet[3]  |= CS_SET_ARMOR3(-1);
	}

	// Set Pants
	if ( pInv[4].btItemLv > 0)
	{
		OldCharSet[14] |= CS_SET_PANTS1(pInv[4].wItemID);
		OldCharSet[9]  |= CS_SET_PANTS2(pInv[4].wItemID);
		OldCharSet[4]  |= CS_SET_PANTS3(pInv[4].wItemID);
	}
	else
	{	
		OldCharSet[14] |= CS_SET_PANTS1(-1);
		OldCharSet[9]  |= CS_SET_PANTS2(-1);
		OldCharSet[4]  |= CS_SET_PANTS3(-1);
	}

	// Set Gloves
	if (  pInv[5].btItemLv > 0)
	{
		OldCharSet[15] |= CS_SET_GLOVES1(pInv[5].wItemID);
		OldCharSet[9]  |= CS_SET_GLOVES2(pInv[5].wItemID);
		OldCharSet[4]  |= CS_SET_GLOVES3(pInv[5].wItemID);

	}
	else
	{
		OldCharSet[15] |= CS_SET_GLOVES1(-1);
		OldCharSet[9]  |= CS_SET_GLOVES2(-1);
		OldCharSet[4]  |= CS_SET_GLOVES3(-1);
	}

	// Set Boots
	if ( pInv[6].btItemLv > 0 )
	{
		OldCharSet[15] |= CS_SET_BOOTS1(pInv[6].wItemID);
		OldCharSet[9]  |= CS_SET_BOOTS2(pInv[6].wItemID);
		OldCharSet[5]  |= CS_SET_BOOTS3(pInv[6].wItemID);
	}
	else
	{
		OldCharSet[15] |= CS_SET_BOOTS1(-1);
		OldCharSet[9]  |= CS_SET_BOOTS2(-1);
		OldCharSet[5]  |= CS_SET_BOOTS3(-1);
	}

	index = 0;
	int helperid = pInv[8].wItemID;
	if ( helperid != ITEMGET(13,4) )
	{
		if ( helperid < ITEMGET(0,0) )
		{
			index |= CS_SET_HELPER(-1);
		}
		else
		{
			index |= CS_SET_HELPER(helperid);
		}
	}
	else
	{
		index |= CS_SET_HELPER(-1);
	}

	int levelindex;
	OldCharSet[5] |= index;

	levelindex = CS_SET_SMALLLEVEL_RH(LevelSmallConvert(pInv[0].btItemLv));
	levelindex |= CS_SET_SMALLLEVEL_LH(LevelSmallConvert(pInv[1].btItemLv));
	levelindex |= CS_SET_SMALLLEVEL_HELMET(LevelSmallConvert(pInv[2].btItemLv));
	levelindex |= CS_SET_SMALLLEVEL_ARMOR(LevelSmallConvert(pInv[3].btItemLv));
	levelindex |= CS_SET_SMALLLEVEL_PANTS(LevelSmallConvert(pInv[4].btItemLv));
	levelindex |= CS_SET_SMALLLEVEL_GLOVES(LevelSmallConvert(pInv[5].btItemLv));
	levelindex |= CS_SET_SMALLLEVEL_BOOTS(LevelSmallConvert(pInv[6].btItemLv));

	OldCharSet[6] = CS_SET_SMALLLEVEL1(levelindex);
	OldCharSet[7] = CS_SET_SMALLLEVEL2(levelindex);
	OldCharSet[8] = CS_SET_SMALLLEVEL3(levelindex);

	// Set Excellent Items
	OldCharSet[10] = 0;

	
	// Set Set Items
	OldCharSet[11] = 0;

	gObjCalCharacter.CalcCharacter(aIndex);

	if ( lpObj->m_PlayerData->IsFullSetItem != false )
		OldCharSet[11] |= 0x01;

	if ( (helperid & 0x03) != 0 )
	{
		if ( helperid > 0 )
		{
			OldCharSet[10] |= 0x01;
		}
	}

	if ( helperid == ITEMGET(13,4) )	// Dark Horse
	{
		OldCharSet[12] |= 0x01;
	}

	if ( helperid == ITEMGET(13,37) )	// Fenrir
	{
		OldCharSet[10] &= 0xFE;
		OldCharSet[12] &= 0xFE;
		OldCharSet[12] |= 0x04;
		OldCharSet[16] = 0;
		OldCharSet[17] = 0;
	}

	int wingtype = pInv[7].wItemID;
	if((wingtype >= ITEMGET(12,36) && wingtype <= ITEMGET(12,40)) || wingtype == ITEMGET(12,43) || wingtype == ITEMGET(12,50))
	{
		OldCharSet[5] |= CS_SET_WING1(-1);

		if(wingtype == ITEMGET(12,43))
		{
			OldCharSet[9] |= 6;
		}
		else if(wingtype == ITEMGET(12,50))
		{
			OldCharSet[9] |= 7;
		}
		else
		{
			OldCharSet[9] |= (wingtype - 35) & 7;
		}
	}
	else if ((wingtype >= ITEMGET(12,130) && wingtype <= ITEMGET(12,134)))
	{
		OldCharSet[5] |= 12;

		OldCharSet[17] |= 32 * (wingtype + 127) & 7;
	}
	else if (( wingtype >= ITEMGET(12,3) && wingtype <= ITEMGET(12,6)) || wingtype == ITEMGET(13,30) || wingtype == ITEMGET(12,42) || wingtype == ITEMGET(12,49))
	{
		OldCharSet[5] |= 8;

		if(wingtype == ITEMGET(13,30))
		{
			OldCharSet[9] |= 5;
		}
		else if(wingtype == ITEMGET(12,42))
		{
			OldCharSet[9] |= 6;
		}
		else if(wingtype == ITEMGET(12,49))
		{
			OldCharSet[9] |= 7;
		}
		else
		{
			OldCharSet[9] |= (wingtype - 2) & 7;
		}
	}
	else if ((wingtype >= ITEMGET(12,0) && wingtype <= ITEMGET(12,2)) || wingtype == ITEMGET(12,41))
	{
		OldCharSet[5] |= 4;

		if(wingtype == ITEMGET(12,41))
		{
			OldCharSet[9] |= 4;
		}
		else
		{
			OldCharSet[9] |= (wingtype + 1) & 7;
		}
	}

	itemindex = helperid;

	switch ( itemindex )
	{
		case ITEMGET(13,64):
			OldCharSet[16] |= 0x20;
			break;
		case ITEMGET(13,65):
			OldCharSet[16] |= 0x40;
			break;
		case ITEMGET(13,67):
			OldCharSet[5]  &= 0xFC;
			OldCharSet[10] |= 0x01;
			OldCharSet[16] |= 0x80;
			break;
		case ITEMGET(13,80):
			OldCharSet[16] |= 0xE0;
			break;
		case ITEMGET(13,106):
			OldCharSet[16] |= 0xA0;
			break;
		case ITEMGET(13,123):
			OldCharSet[16] |= 0x60;
			OldCharSet[5] -= 0x03;
			break;
		default:
			break;
	}

	gObjConvertCharSet(lpObj, OldCharSet);
}

// dump 140302660 (trade request to a buffer bot): the texts in the language of the user; VipType -1 serves everyone, else the
// user must be VIP (366) of that type or higher (636). The buffs of the bot (10): effect type 3 gives half of the value, buff 216
// shows its value. The dump also stores the halved value back in the bot (it would halve for every user): not copied
void CBotSystem::BuffPlayer(WORD  wBufferindex,short aIndex)
{
	if(gObj[aIndex].Type != OBJ_USER)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	_sBOT_SETTINGS *lpBot = &this->m_BotData[wBufferindex];
	LPOBJ gBotObj = &gObj[lpBot->aIndex];

	if(lpObj->m_PlayerData->Money < lpBot->iCoinValue)
	{
		GSProtocol.ChatTargetSend(gBotObj, Lang.GetText(lpObj->m_iLangID,364), aIndex);
		MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID,365), lpBot->iCoinValue);
		return;
	}

	if(lpBot->btVipType >= 0)
	{
		if(g_VipSystem.IsVipUser(lpObj) == false)
		{
			GSProtocol.ChatTargetSend(gBotObj, Lang.GetText(lpObj->m_iLangID,366), aIndex);
			return;
		}

		if(lpObj->m_PlayerData->VipType < lpBot->btVipType)
		{
			char szTemp[256];
			sprintf(szTemp, Lang.GetText(lpObj->m_iLangID,636), g_VipSystem.GetVipName(lpObj->m_iLangID, (BYTE)lpBot->btVipType));

			GSProtocol.ChatTargetSend(gBotObj, szTemp, aIndex);
			return;
		}
	}

	for(int i=0;i<MAX_BUFFS_PER_BOT;i++)
	{
		if(gBotObj->m_BotBuffs[i].wBuffId > 0)
		{
			if(gBotObj->m_BotBuffs[i].wEffectType == 3)
			{
				gBotObj->m_BotBuffs[i].iEffect /= 2;	// dump 14030287E..14030288D: halved and stored back, so it halves at every use (kept)
			}

			int iValue = gBotObj->m_BotBuffs[i].iEffect;

			gObjAddBuffEffect(lpObj, gBotObj->m_BotBuffs[i].wBuffId, gBotObj->m_BotBuffs[i].wEffectType, iValue, 0, 0, gBotObj->m_BotBuffs[i].wDuration, -1,
				(gBotObj->m_BotBuffs[i].wBuffId == 216) ? (WORD)iValue : 0);
		}
	}

	GSProtocol.ChatTargetSend(gBotObj, Lang.GetText(lpObj->m_iLangID,367), aIndex);
	lpObj->m_PlayerData->Money -= lpBot->iCoinValue;
	GSProtocol.GCMoneySend(aIndex,lpObj->m_PlayerData->Money);
}

BYTE CBotSystem::GetBotType(int aIndex)
{
	for(int i=0;i<this->iCount;i++)
	{
		if(this->m_BotData[i].aIndex == aIndex)
			return this->m_BotData[i].btType;
	}

	return 0;	// dump 140302980: not a bot (the function ended without a return value)
}

int CBotSystem::GetSkillTime(int aIndex, WORD wSkill)
{
	LPOBJ lpObj = &gObj[aIndex];

	if(!lpObj)
		return 0;

	for(int i=0;i<MAX_BUFFS_PER_BOT;i++)
	{
		if(lpObj->m_BotBuffs[i].wBuffId == wSkill)
		{
			return lpObj->m_BotBuffs[i].wDuration;
		}
	}
	return 0;
}
static void BotReadTokens(const char * szValue, std::vector<int> & vtValues)
{
	vtValues.clear();
	std::string strValue = szValue;
	size_t iStart = 0;

	while (iStart <= strValue.size())
	{
		size_t iEnd = strValue.find(';', iStart);
		std::string strToken = strValue.substr(iStart, (iEnd == std::string::npos) ? std::string::npos : iEnd - iStart);

		if (strToken.empty() == false)
		{
			vtValues.push_back(atoi(strToken.c_str()));
		}

		if (iEnd == std::string::npos)
		{
			break;
		}

		iStart = iEnd + 1;
	}

	if (vtValues.empty() == true)
	{
		vtValues.push_back(-1);
	}
}

// dump 1402FEFE0: the attributes shared by <CraftItem> and <ReqItem> (the ReqItem level is MinLevel)
void CBotSystem::ReadCraftItem(pugi::xml_node & node, s_BOT_CRAFTING_ITEM_STRUCT & Item, bool bRequirement)
{
	Item.wItemId = ITEMGET(node.attribute("Cat").as_int(0), node.attribute("Index").as_int(0));
	Item.iLevel = node.attribute(bRequirement ? "MinLevel" : "Level").as_int(0);
	Item.iDurability = node.attribute("Durability").as_int(0);
	Item.iSkill = node.attribute("Skill").as_int(0);
	Item.iLuck = node.attribute("Luck").as_int(0);
	Item.iOption = node.attribute("Option").as_int(0);
	Item.iSetItem = node.attribute("SetItem").as_int(0);
	Item.iElemental = node.attribute("Elemental").as_int(-1);

	if (ItemDropIsElementalItem(Item.wItemId) == false)	// dump 1402FF870 / 140300387: 0 for an item that is not elemental
	{
		Item.iElemental = 0;
	}
	BotReadTokens(node.attribute("Exc").as_string(""), Item.vtExc);
	BotReadTokens(node.attribute("Socket").as_string(""), Item.vtSocket);
	Item.iCount = bRequirement ? node.attribute("Count").as_int(0) : 1;
}

// S22 IGC.GameServer_R_dump.exe sub_140302DE0 (tramo 140302F53..1403030D4 of gObjGetItemCountInTradeWindow): the Exc tokens of a
// <ReqItem>, stored by the loader 1402FEFE0 as 9 bytes (0xFF unused): -1 any item; -2 any option (earring options 1403D47B0,
// guardian options 1404E2870 or an excellent item); -3;N at least N options; else every listed number: 0..5 (any number on an
// item of group 2) the excellent bit 1 << (5 - N) of m_NewOption (x64 shift count & 31), other numbers the first three socket
// bytes equal to N. -3;N asks more than N earring / guardian options (setg) but at least N excellent options (jl), as the dump
static bool BotCheckReqExcOption(CItem * lpItem, const std::vector<int> & vtExc)
{
	BYTE btExc[9];
	int iGuardianNumber = 0;
	int iCount = 0;

	memset(btExc, 0xFF, sizeof(btExc));

	for (size_t i = 0; i < vtExc.size() && i < 9; i++)
	{
		btExc[i] = (BYTE)vtExc[i];
	}

	if (btExc[0] == 0xFF)
	{
		return true;
	}

	if (btExc[0] == 0xFE || btExc[0] == 0xFD)
	{
		bool bExcellent = false;

		if (g_EarringAttribute.IsEarring(lpItem->m_Type) == true)
		{
			iCount = g_EarringAttribute.GetOptionCount(lpItem->m_SocketOption);
		}
		else if ((iGuardianNumber = g_ItemOptionTypeMng.GetGuardianNumber(lpItem->m_Type)) > 0)
		{
			iCount = g_ItemOptionTypeMng.GetGuardianOptionCount(iGuardianNumber, lpItem->m_SocketOption);
		}
		else if (lpItem->IsExtItem() == FALSE)
		{
			return false;
		}
		else if (btExc[0] == 0xFE)
		{
			return true;
		}
		else
		{
			iCount = GetItemExcellentOptionCount(lpItem);
			bExcellent = true;
		}

		if (btExc[0] == 0xFE)
		{
			return iCount > 0;
		}

		return (bExcellent == true) ? (iCount >= btExc[1]) : (iCount > btExc[1]);	// dump 140302DE0 (-3: setg / jl)
	}

	for (int i = 0; i < 9; i++)
	{
		if (btExc[i] == 0xFF)
		{
			continue;
		}

		if (btExc[i] < 6 || GetItemGroup(lpItem->m_Type) == 2)
		{
			DWORD dwBit = 1u << ((5 - btExc[i]) & 0x1F);

			if ((lpItem->m_NewOption & dwBit) != dwBit)
			{
				return false;
			}
		}
		else
		{
			for (int j = 0; j < 3; j++)
			{
				if (lpItem->m_SocketOption[j] != btExc[i])
				{
					return false;
				}
			}
		}
	}

	return true;
}

// S22 IGC.GameServer_R_dump.exe sub_140302DE0 (tramo 1403030D4..1403031A0 of gObjGetItemCountInTradeWindow): the Socket tokens
// of a <ReqItem> (loader bytes +0x21 / +0x22): -1 any item; -2 at least one used slot of the 5 (byte != 0xFF); -3;N at least N
// used slots. Any other Socket value never counts the item (the dump default case leaves it 0, so that recipe never completes)
static bool BotCheckReqSocketOption(CItem * lpItem, const std::vector<int> & vtSocket)
{
	BYTE btSocket = vtSocket.empty() ? 0xFF : (BYTE)vtSocket[0];
	BYTE btSocketCount = (vtSocket.size() > 1) ? (BYTE)vtSocket[1] : 0xFF;
	int iCount = 0;

	if (btSocket != 0xFE && btSocket != 0xFD)
	{
		return btSocket == 0xFF;
	}

	for (int i = 0; i < 5; i++)
	{
		if (lpItem->m_SocketOption[i] != 0xFF)
		{
			iCount++;
		}
	}

	return (btSocket == 0xFE) ? (iCount > 0) : (iCount >= btSocketCount);
}

// S22 IGC.GameServer_R_dump.exe sub_140303200 (inlined there; ConfirmMixSuccess 140302A50 has its own plain block): the reward of a recipe.
// Elemental items get Elemental 1..5 | 0x10 (-1 none, other values a random element 1..5); the Exc tokens (max 9, as the
// loader 1402FEFE0 stores them) go to the earring options (1403D4770: -2 random, -3;N N options), the guardian options
// (1404E29D0, guardian number > 0) or else the excellent options (1404E1890 = MakeBagExcOption); Socket is the slot count of
// a socket item: -1 / -2 random (GetMakeSocketSlotCount), -3;N N empty slots, else none. Durability: the file value for a stack
// item, else ItemGetDurability. Port: the options are made before Convert (the dump writes them into the converted item), so
// the item stats include them; SetItem -1 is kept as 0 (the dump passes the raw byte 0xFF as set option)
void CBotSystem::MakeCraftReward(s_BOT_CRAFTING_ITEM_STRUCT & Reward, CItem & Item)
{
	int iExcTokens[9];
	int iExcCount = 0;
	BYTE btSocket[MAX_SOCKET_OPTION];
	BYTE btBonus = 0xFF;
	BYTE btNewOption = 0;
	int iOption1 = Reward.iSkill;
	int iOption2 = Reward.iLuck;

	memset(btSocket, 0xFF, sizeof(btSocket));

	for (int i = 0; i < 9; i++)
	{
		iExcTokens[i] = (i < (int)Reward.vtExc.size()) ? Reward.vtExc[i] : -1;
	}

	iExcCount = min((int)Reward.vtExc.size(), 9);

	if (ItemDropIsElementalItem(Reward.wItemId) == true)	// 1405C3420
	{
		if (Reward.iElemental >= 1 && Reward.iElemental <= 5)
		{
			btBonus = Reward.iElemental | 0x10;
		}
		else if (Reward.iElemental != -1)
		{
			btBonus = ((GetLargeRand() % 5) + 1) | 0x10;	// dump LegendaryRand(1, 5)
		}
	}

	if (g_EarringAttribute.IsEarring(Reward.wItemId) == true)	// 1403D38F0 / 1403D4770
	{
		if (iExcTokens[0] == ITEMDROP_EXC_RANDOM)
		{
			g_EarringAttribute.MakeRandomOptions(Reward.wItemId, btSocket);
		}
		else if (iExcTokens[0] == ITEMDROP_EXC_RANDOM_COUNT)
		{
			g_EarringAttribute.MakeOptions(Reward.wItemId, btSocket, (iExcCount > 1 && iExcTokens[1] > 0) ? iExcTokens[1] : 1, false);
		}
	}
	else if (g_ItemOptionTypeMng.GetGuardianNumber(Reward.wItemId) > 0)	// 1404E2500
	{
		if (iExcTokens[0] != -1)
		{
			g_ItemDropControl.MakeBagGuardianOption(iExcTokens, iExcCount, Reward.wItemId, btSocket);	// 1404E29D0
		}
	}
	else
	{
		btNewOption = g_ItemDropControl.MakeBagExcOption(iExcTokens, iExcCount, Reward.wItemId, iOption1, iOption2, btSocket);	// 1404E1890
	}

	Item.Convert(Reward.wItemId, iOption1, iOption2, Reward.iOption > 0 ? Reward.iOption : 0, btNewOption, Reward.iSetItem > 0 ? Reward.iSetItem : 0, 0,
		btSocket, btBonus, 0, CURRENT_DB_VERSION);
	Item.m_Level = Reward.iLevel;

	if (IsOverlapItem(Item.m_Type) != FALSE && Reward.iDurability > 0)
	{
		Item.m_Durability = (float)Reward.iDurability;
	}
	else
	{
		Item.m_Durability = (float)ItemGetDurability(Item.m_Type, Item.m_Level, Item.IsExtItem(), Item.IsSetItem());
	}

	if (g_SocketOptionSystem.IsEnableSocketItem(&Item) == true)	// 1404E49D0
	{
		int iSlotCount = 0;
		BYTE btSocketToken = (Reward.vtSocket.empty() == false) ? (BYTE)Reward.vtSocket[0] : 0xFF;

		if (btSocketToken == 0xFE || btSocketToken == 0xFF)
		{
			iSlotCount = g_SocketOptionSystem.GetMakeSocketSlotCount(Item.m_Type);	// 1404E65C0
		}
		else if (btSocketToken == 0xFD)
		{
			iSlotCount = (Reward.vtSocket.size() > 1) ? (BYTE)Reward.vtSocket[1] : 0;
		}

		Item.m_BonusSocketOption = 0xFF;

		for (int i = 0; i < MAX_SOCKET_OPTION; i++)
		{
			Item.m_SocketOption[i] = (i < iSlotCount) ? 0xFE : 0xFF;
		}
	}
}

// dump 140302A50: the first recipe whose total ReqItem count is the number of items in the user trade window and whose matched
// ReqItem count (140302DE0 == Count) reaches iReqCount, checked after each ReqItem as the dump
sBOT_CRAFTING * CBotSystem::FindCraft(int aIndex, int botIndex)
{
	int iTradeCount = this->AlchemistTradeItemCount(aIndex);	// 1403036F0

	for (std::map<int,sBOT_CRAFTING>::iterator It = this->m_BotData[botIndex].m_Crafting.begin(); It != this->m_BotData[botIndex].m_Crafting.end(); It++)
	{
		if (It->second.iTotalReqCount != iTradeCount)
		{
			continue;
		}

		int iFound = 0;

		for (std::map<int,s_BOT_CRAFTING_ITEM_STRUCT>::iterator ItReq = It->second.m_Requirements.begin(); ItReq != It->second.m_Requirements.end(); ItReq++)
		{
			if (gObjGetItemCountInTradeWindow(aIndex, ItReq->second) == ItReq->second.iCount)	// 140302DE0
			{
				iFound++;
			}

			if (iFound == It->second.iReqCount)
			{
				return &It->second;
			}
		}
	}

	return NULL;
}

// S22 IGC.GameServer_R_dump.exe sub_140302A50 (no direct caller: the virtualized AlchemistTradeOk 140303AA0), botIndex = the bot
// index (wBotIndex). The reward is the plain block of this function, not the 140303200 one (MakeCraftReward): Convert
// (140302C54) with Skill / Luck / Option / SetItem as the loaded bytes, no excellent byte, no socket bytes and Elemental | 0x10 as
// loaded (0x10 for an item that is not elemental), then the level and the file durability (no stack / ItemGetDurability rule),
// then the options written into the converted item: earring options (1403D4770), guardian options (1404E29D0) or the excellent
// options (1404E1890 into m_NewOption / m_SocketOption / m_Option1 / m_Option2), and the empty socket slots (1404E49D0 / 1404E65C0)
sBOT_REWARD_STRUCT CBotSystem::ConfirmMixSuccess(int aIndex, int botIndex)
{
	sBOT_REWARD_STRUCT m_MixResult;
	m_MixResult.iCount = 0;
	m_MixResult.iSuccessRate = 0;

	sBOT_CRAFTING * lpCraft = this->FindCraft(aIndex, botIndex);

	if (lpCraft == NULL)
	{
		return m_MixResult;
	}

	s_BOT_CRAFTING_ITEM_STRUCT & Reward = lpCraft->m_Reward;
	CItem & Item = m_MixResult.m_Reward;
	int iExcTokens[9];
	int iExcCount = min((int)Reward.vtExc.size(), 9);

	for (int i = 0; i < 9; i++)
	{
		iExcTokens[i] = (i < (int)Reward.vtExc.size()) ? Reward.vtExc[i] : -1;
	}

	Item.Convert(Reward.wItemId, (BYTE)Reward.iSkill, (BYTE)Reward.iLuck, (BYTE)Reward.iOption, 0, (BYTE)Reward.iSetItem, 0, NULL,
		(BYTE)Reward.iElemental | 0x10, 0, 0);
	Item.m_Level = (BYTE)Reward.iLevel;
	Item.m_Durability = (float)Reward.iDurability;

	if (g_EarringAttribute.IsEarring(Item.m_Type) == true)	// 1403D38F0 / 1403D4770
	{
		if (iExcTokens[0] == ITEMDROP_EXC_RANDOM)
		{
			g_EarringAttribute.MakeRandomOptions(Item.m_Type, Item.m_SocketOption);
		}
		else if (iExcTokens[0] == ITEMDROP_EXC_RANDOM_COUNT)
		{
			g_EarringAttribute.MakeOptions(Item.m_Type, Item.m_SocketOption, (iExcCount > 1 && iExcTokens[1] > 0) ? iExcTokens[1] : 1, false);
		}
	}
	else if (g_ItemOptionTypeMng.GetGuardianNumber(Item.m_Type) > 0)	// 1404E2500
	{
		g_ItemDropControl.MakeBagGuardianOption(iExcTokens, iExcCount, Item.m_Type, Item.m_SocketOption);	// 1404E29D0
	}
	else
	{
		int iOption1 = Item.m_Option1;
		int iOption2 = Item.m_Option2;

		Item.m_NewOption = g_ItemDropControl.MakeBagExcOption(iExcTokens, iExcCount, Item.m_Type, iOption1, iOption2, Item.m_SocketOption);	// 1404E1890
		Item.m_Option1 = iOption1;
		Item.m_Option2 = iOption2;
	}

	if (g_SocketOptionSystem.IsEnableSocketItem(&Item) == true)	// 1404E49D0
	{
		int iSlotCount = 0;
		BYTE btSocketToken = (Reward.vtSocket.empty() == false) ? (BYTE)Reward.vtSocket[0] : 0xFF;

		if (btSocketToken > 0xFD)
		{
			iSlotCount = g_SocketOptionSystem.GetMakeSocketSlotCount(Item.m_Type);	// 1404E65C0
		}
		else if (btSocketToken == 0xFD)
		{
			iSlotCount = (Reward.vtSocket.size() > 1) ? (BYTE)Reward.vtSocket[1] : 0;
		}

		Item.m_BonusSocketOption = 0xFF;

		for (int i = 0; i < MAX_SOCKET_OPTION; i++)
		{
			Item.m_SocketOption[i] = (i < iSlotCount) ? 0xFE : 0xFF;
		}
	}

	m_MixResult.iCount = lpCraft->RewardCount;
	m_MixResult.iSuccessRate = lpCraft->iSuccessRate;

	return m_MixResult;
}

// S22 IGC.GameServer_R_dump.exe sub_140303200: called by gObjTradeInventoryMove / gObjInventoryTradeMove with the user and the
// bot object index (TargetNumber). The recipes of the bot (m_PlayerData->wBotIndex) whose total ReqItem count is the number of
// items in the user trade window; when the matched ReqItem count reaches iReqCount (checked after each ReqItem, as the dump) the
// bot trade window is emptied and RewardCount rewards are placed in it. A reward that does not fit tries the next ReqItem /
// recipe; without a placed reward the bot trade window ends empty. False only for an invalid user / bot
bool CBotSystem::CheckAlchemist(int aIndex, int botIndex)
{
	if (ObjectMaxRange(aIndex) == false || gObj[aIndex].Type != OBJ_USER || ObjectMaxRange(botIndex) == false)
	{
		return false;
	}

	LPOBJ lpBot = &gObj[botIndex];
	int iTradeCount = this->AlchemistTradeItemCount(aIndex);	// 1403036F0
	std::map<int,sBOT_CRAFTING> & Crafting = this->m_BotData[lpBot->m_PlayerData->wBotIndex].m_Crafting;

	for (std::map<int,sBOT_CRAFTING>::iterator It = Crafting.begin(); It != Crafting.end(); It++)
	{
		if (It->second.iTotalReqCount != iTradeCount)
		{
			continue;
		}

		int iFound = 0;

		for (std::map<int,s_BOT_CRAFTING_ITEM_STRUCT>::iterator ItReq = It->second.m_Requirements.begin(); ItReq != It->second.m_Requirements.end(); ItReq++)
		{
			if (gObjGetItemCountInTradeWindow(aIndex, ItReq->second) == ItReq->second.iCount)	// 140302DE0
			{
				iFound++;
			}

			if (iFound != It->second.iReqCount)
			{
				continue;
			}

			CItem RewardItem;

			this->MakeCraftReward(It->second.m_Reward, RewardItem);
			this->AlchemistTradeClear(aIndex, botIndex);

			if (this->AlchemistTradeAddReward(aIndex, botIndex, It->second.RewardCount, RewardItem) == true)
			{
				return true;
			}
		}
	}

	this->AlchemistTradeClear(aIndex, botIndex);
	return true;
}

// S22 IGC.GameServer_R_dump.exe sub_140303740: empties the bot trade window, GCTradeOtherDel to the user for each item
void CBotSystem::AlchemistTradeClear(int aIndex, int botIndex)
{
	LPOBJ lpBot = &gObj[botIndex];

	for (int n = 0; n < TRADE_BOX_SIZE; n++)
	{
		if (lpBot->Trade[n].IsItem() == FALSE)
		{
			continue;
		}

		int iWidth = 0;
		int iHeight = 0;

		lpBot->Trade[n].GetSize(iWidth, iHeight);
		gObjTradeItemBoxSet(botIndex, n, iWidth, iHeight, 0xFF);
		lpBot->Trade[n].Clear();

		GSProtocol.GCTradeOtherDel(aIndex, n);
	}
}

// S22 IGC.GameServer_R_dump.exe sub_140303800: iCount copies of the reward in the bot trade window (first free position,
// 1406A0F10), each one sent to the user with GCTradeOtherAdd at its position. False when a copy does not fit; a position whose
// first cell is taken skips that copy (as the dump)
bool CBotSystem::AlchemistTradeAddReward(int aIndex, int botIndex, int iCount, CItem & Item)
{
	LPOBJ lpBot = &gObj[botIndex];

	for (int i = 0; i < iCount; i++)
	{
		int iWidth = 0;
		int iHeight = 0;

		Item.GetSize(iWidth, iHeight);

		BYTE btBlank = gObjTradeInsertItemTemp(lpBot, &Item);

		if (btBlank == 0xFF)
		{
			return false;
		}

		int x = btBlank % 8;
		int y = btBlank / 8;

		if (ExtentCheck(x, y, 8, 4) == FALSE)
		{
			return false;
		}

		if (lpBot->TradeMap[y * 8 + x] != 0xFF)
		{
			continue;
		}

		BYTE btPos = gObjTradeRectCheck(botIndex, x, y, iWidth, iHeight);

		if (btPos == 0xFF)
		{
			return false;
		}

		lpBot->Trade[btPos] = Item;
		gObjTradeItemBoxSet(botIndex, btPos, iWidth, iHeight, (BYTE)lpBot->Trade[btPos].m_Type);

		BYTE ItemBuf[MAX_ITEM_INFO];

		ItemByteConvert(ItemBuf, lpBot->Trade[btPos]);
		GSProtocol.GCTradeOtherAdd(aIndex, btPos, ItemBuf);
	}

	return true;
}
int CBotSystem::AlchemistTradeItemCount(int aIndex)
{
	int Count=0;

	for(int n = 0; n < TRADE_BOX_SIZE; n++)
	{
		if(gObj[aIndex].Trade[n].IsItem() == 1)
		{
			Count++;
		}
	}
	return Count;
}

void CBotSystem::AlchemistTradeOk(int aIndex, int botIndex)
{
	LPOBJ lpBot = &gObj[botIndex];
	LPOBJ lpObj = &gObj[aIndex];

	if(!lpObj || !lpBot)
		return;
	sBOT_REWARD_STRUCT reward = ConfirmMixSuccess(aIndex,gObj[botIndex].m_PlayerData->wBotIndex);
	if(reward.m_Reward.m_Type > 0)
	{
		int iEmptyCount = CheckInventoryEmptySpaceCount(&gObj[aIndex], ItemAttribute[reward.m_Reward.m_Type].Width, ItemAttribute[reward.m_Reward.m_Type].Height);

		if(iEmptyCount < reward.iCount)
		{
			MsgOutput(aIndex,"No space in inventory");
			return;
		}
		if(rand()%100 > reward.iSuccessRate)
		{
			MsgOutput(aIndex,"Combination failed! ");
			return;
		}
		for(int i=0;i<reward.iCount;i++)
		{
			ItemSerialCreateSend(aIndex, 235, gObj[aIndex].X, gObj[aIndex].Y, reward.m_Reward.m_Type, reward.m_Reward.m_Level, 0, reward.m_Reward.m_Option1,reward.m_Reward.m_Option2, reward.m_Reward.m_Option3, aIndex, reward.m_Reward.m_NewOption, reward.m_Reward.m_SetOption, 0, 0, 0);
		}
		gObjInventoryCommit(aIndex);
		gObjMakePreviewCharSet(aIndex);
		GJSetCharacterInfo(&gObj[aIndex],aIndex,0);
		gObjItemTextSave(&gObj[aIndex]);
		gObjStatTextSave(&gObj[aIndex]);
		gObjSavePetItemInfo(aIndex, 0);
		gObj[aIndex].TargetNumber = -1;
		gObj[aIndex].m_IfState.use = 0;
		gObj[aIndex].TradeOk = 0;
		gObj[aIndex].TradeMoney = 0;
		GSProtocol.CGTradeResult(aIndex,1);
	}
	else
	{

	}

}
void CBotSystem::AlchemistTradeOpen(int aIndex, int botIndex)
{
	LPOBJ lpObj = &gObj[aIndex];
	LPOBJ lpBot = &gObj[botIndex];

	gObjSetIfState(lpObj->m_Index, 1, 0, 1, __FUNCTION__);	// dump 1403040A8
	lpObj->TargetNumber = botIndex;
	lpObj->m_InterfaceTime = GetTickCount64();
	lpObj->TradeMoney = 0;
	lpBot->TargetNumber = aIndex;
	PMSG_TRADE_RESPONSE tr;
	tr.Response = true;
	GSProtocol.CGTradeResponseRecv(&tr,botIndex);

}

bool CBotSystem::StoreAddItems(int botIndex)
{
	int aIndex = this->m_BotData[botIndex].aIndex;
	for(int i=0;i<this->m_BotData[botIndex].m_Shop.iItemCount;i++)
	{
		BYTE blank = this->PShopCheckSpace(&gObj[aIndex],this->m_BotData[botIndex].m_Shop.pItems[i].wItemId,&gObj[aIndex].pInventoryMap[PSHOP_START_RANGE]);
		
		if(blank != 255)
		{
			CItem item;
			item.m_Level = this->m_BotData[botIndex].m_Shop.pItems[i].btLevel;
			item.m_Option1 = this->m_BotData[botIndex].m_Shop.pItems[i].btSkill;
			item.m_Option2 = this->m_BotData[botIndex].m_Shop.pItems[i].btLuck;
			item.m_Option3 = this->m_BotData[botIndex].m_Shop.pItems[i].btOpt;
			item.m_JewelOfHarmonyOption = 0;
			item.m_NewOption = this->m_BotData[botIndex].m_Shop.pItems[i].btExc;
			item.m_SetOption = this->m_BotData[botIndex].m_Shop.pItems[i].btAnc;
			item.m_SocketOption[0] = this->m_BotData[botIndex].m_Shop.pItems[i].btSocket[0];
			item.m_SocketOption[1] = this->m_BotData[botIndex].m_Shop.pItems[i].btSocket[1];
			item.m_SocketOption[2] = this->m_BotData[botIndex].m_Shop.pItems[i].btSocket[2];
			item.m_SocketOption[3] = this->m_BotData[botIndex].m_Shop.pItems[i].btSocket[3];
			item.m_SocketOption[4] = this->m_BotData[botIndex].m_Shop.pItems[i].btSocket[4];
			item.m_iPShopValue = this->m_BotData[botIndex].m_Shop.pItems[i].iValue;
			item.Convert(this->m_BotData[botIndex].m_Shop.pItems[i].wItemId,item.m_Option1,item.m_Option2,item.m_Option3,0,item.m_SetOption,item.m_NewOption,item.m_SocketOption,0,0,3);
			gObj[aIndex].Inventory1[blank+PSHOP_START_RANGE-INVETORY_WEAR_SIZE] = item;
			
		}
		else
		{
			g_Log.MsgBox(1,"ERROR","Bot Shop id:[%d] OUT OF SPACE",botIndex);
		}
	}
	gObj[aIndex].m_PlayerData->m_bPStoreOpen = true;
	if(this->m_BotData[botIndex].m_Shop.szBotShopName.size() > 36)
	{
		MessageBoxA(0,"Max Shop name length is 36 characters","Bot System",0);
		ExitProcess(0);
	}
	strncpy(gObj[aIndex].m_PlayerData->m_szPStoreTitle, this->m_BotData[botIndex].m_Shop.szBotShopName.c_str(), MAX_PSTORE_TITLE-1);
	return true;
}

BYTE CBotSystem::PShopCheckSpace(LPOBJ lpObj, int type, BYTE * TempMap)
{
	int w,h,iwidth,iheight;
	BYTE blank = 0;

	iwidth=ItemAttribute[type].Width  ;
	iheight=ItemAttribute[type].Height  ;

	for(h = 0; h < 4; h++)
	{
		for(w = 0; w < 8; w++)
		{
			if(*(BYTE*)(TempMap + h * 8 + w) == 255)
			{
				blank = gObjTempPShopRectCheck(TempMap,w,h,iwidth,iheight);

				if(blank == 254)
				{
					goto GOTO_EndFunc;
				}
				if(blank != 255)
				{
					gObjTempInventoryItemBoxSet(TempMap,blank,iwidth,iheight,type);
					return blank;
				}
			}
		}
	}
GOTO_EndFunc:
	return -1;
}

BYTE gObjTempPShopRectCheck(BYTE * TempMap, int sx, int sy, int width, int height)
{
	int x,y,blank = 0;

	if(sx + width > 12)
	{
		return -1;
	}
	if(sy + height > 8)
	{
		return -2;
	}

	for(y = 0; y < height; y++)
	{
		for(x = 0; x < width; x++)
		{
			if(*(BYTE*)(TempMap + (sy+y)*8 + (sx+x))!= 255)
			{
				blank += 1;
				return -1;
			}
		}
	}
	if(blank == 0)
	{
		return sx+sy*8+INVETORY_WEAR_SIZE;
	}
	return -1;
}
/*
		lpReqItem.btLevel == TradeItem.m_Level && 
		lpReqItem.btSkill == TradeItem.m_Option1 && 
		lpReqItem.btLuck == TradeItem.m_Option2 && 
		lpReqItem.btOpt == TradeItem.m_Option3 &&
		lpReqItem.btSetItem == TradeItem.m_SetOption &&
		lpReqItem.btExc == TradeItem.m_NewOption)
*/

// S22 IGC.GameServer_R_dump.exe sub_140302DE0: the trade window items of the type with at least MinLevel; Skill / Luck / Option
// exact unless -1; SetItem > 0 the exact set option (sub_140636F30), -1 any ancient item; Durability > 0 the stack size of an
// overlap item; Elemental; Exc (BotCheckReqExcOption) and Socket (BotCheckReqSocketOption)
int gObjGetItemCountInTradeWindow(int aIndex, s_BOT_CRAFTING_ITEM_STRUCT & ReqItem)
{
	int Count=0;
	LPOBJ lpObj = &gObj[aIndex];

	for(int n = 0; n < TRADE_BOX_SIZE; n++)
	{
		CItem * lpItem = &lpObj->Trade[n];

		if (lpItem->IsItem() == FALSE || lpItem->m_Type != ReqItem.wItemId || lpItem->m_Level < ReqItem.iLevel)
		{
			continue;
		}

		if ((ReqItem.iSkill != -1 && lpItem->m_Option1 != ReqItem.iSkill) || (ReqItem.iLuck != -1 && lpItem->m_Option2 != ReqItem.iLuck) ||
			(ReqItem.iOption != -1 && lpItem->m_Option3 != ReqItem.iOption))
		{
			continue;
		}

		// dump 140302EAD: SetItem > 0 compares m_SetOption with the value (sub_140636F30: a == b), -1 any ancient item, else no check
		if (ReqItem.iSetItem > 0)
		{
			if (lpItem->m_SetOption != ReqItem.iSetItem)
			{
				continue;
			}
		}
		else if (ReqItem.iSetItem == -1 && lpItem->IsSetItem() == FALSE)
		{
			continue;
		}

		// dump 140302EFF: the Durability is the stack size, only compared on an overlap item
		if (IsOverlapItem(lpItem->m_Type) != FALSE && ReqItem.iDurability > 0 && lpItem->m_Durability != (float)ReqItem.iDurability)
		{
			continue;
		}

		if (BotCheckReqExcOption(lpItem, ReqItem.vtExc) == false || BotCheckReqSocketOption(lpItem, ReqItem.vtSocket) == false)
		{
			continue;
		}

		// dump 140302F30 sub_1405C33D0: the element is only compared on an unexpired elemental item (pentagram, errtel, mastery
		// errtel, mithril) and with Elemental > 0; any other item or Elemental <= 0 matches
		if (ReqItem.iElemental > 0 && ItemDropIsElementalItem(lpItem->m_Type) == true && lpItem->IsPeriodItemExpire() == FALSE &&
			lpItem->m_BonusSocketOption != (ReqItem.iElemental | 0x10))
		{
			continue;
		}

		Count++;
	}
	return Count;
}


//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

