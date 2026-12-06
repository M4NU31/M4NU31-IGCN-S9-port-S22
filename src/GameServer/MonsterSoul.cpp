//////////////////////////////////////////////////////////////////////
// MonsterSoul.cpp
#include "stdafx.h"
#include "MonsterSoul.h"
#include "MasteryItem.h"
#include "user.h"
#include "protocol.h"
#include "TLog.h"
#include "GameMain.h"
#include "DSProtocol.h"
#include "LuaBag.h"
#include "Lang.h"
#include "winutil.h"
#include "configread.h"
#include "LargeRand.h"
#include "PartyClass.h"
#include "PeriodItemEx.h"
#include "ItemDropControl.h"
#include "SetItemOption.h"
#include "ItemSocketOptionSystem.h"
#include "PentagramSystem.h"
#include "PentagramMixSystem.h"

CMonsterSoul g_MonsterSoul;

CMonsterSoul::CMonsterSoul()
{
	this->m_bLoad = false;
	this->m_iWeeklyPurchases = 3;
	this->m_iResetDay = 4;
	this->m_iResetHour = 10;
	this->m_iResetMinute = 30;
	this->m_iResetSecond = 0;
	this->m_iWeekState = 0;
	this->m_bBuyPossible = true;
	this->m_i64WeekEnd = 0;
	memset(this->m_ConverterInfo, 0, sizeof(this->m_ConverterInfo));

	for (int i = 0; i < MAX_MONSTER_SOUL_LEVEL; i++)
	{
		for (int j = 0; j < MAX_MONSTER_SOUL_GAIN; j++)
		{
			this->m_iWeekArea[i][j] = -1;
		}
	}
}

CMonsterSoul::~CMonsterSoul()
{
}

void CMonsterSoul::LoadConversion(LPSTR szFile)
{
	this->m_bLoad = false;
	this->m_iWeeklyPurchases = 3;	// dump 140451098: reset to the default of each load
	memset(this->m_ConverterInfo, 0, sizeof(this->m_ConverterInfo));

	for (int i = 0; i < MAX_MONSTER_SOUL_LEVEL; i++)
	{
		for (int j = 0; j < MAX_MONSTER_SOUL_AREA; j++)
		{
			this->m_ConverterInfo[i].Area[j].iID = -1;
		}
	}

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("Error loading %s file (%s)", szFile, res.description());
		return;
	}

	pugi::xml_node main = file.child("MonsterSoulConversion");

	this->m_iWeeklyPurchases = main.attribute("WeeklyPurchasesNumber").as_int(3);

	pugi::xml_node reset = main.child("WeeklyReset");

	this->m_iResetDay = reset.attribute("Day").as_int(4);
	this->m_iResetHour = reset.attribute("Hour").as_int(10);
	this->m_iResetMinute = reset.attribute("Minute").as_int(30);
	this->m_iResetSecond = reset.attribute("Second").as_int(0);

	for (pugi::xml_node converter = main.child("ConverterSettings").child("Converter"); converter; converter = converter.next_sibling())
	{
		int iLevel = converter.attribute("Level").as_int();

		if (iLevel < 1 || iLevel > MAX_MONSTER_SOUL_LEVEL)
		{
			continue;
		}

		MONSTER_SOUL_CONVERTER_INFO & Info = this->m_ConverterInfo[iLevel - 1];

		Info.iLevel = iLevel;
		Info.iItemCode = ITEMGET(converter.attribute("Cat").as_int(), converter.attribute("Index").as_int());
		Info.iReqSoulNumber = converter.attribute("ReqSoulNumber").as_int();
	}

	for (pugi::xml_node converter = main.child("MonsterSettings").child("Converter"); converter; converter = converter.next_sibling())
	{
		int iLevel = converter.attribute("Level").as_int();
		MONSTER_SOUL_CONVERTER_INFO * lpInfo = this->GetConverterInfo(iLevel);

		if (lpInfo == NULL)
		{
			g_Log.MsgBox("[MonsterSoul] Error - Not found config for %d level converter", iLevel);
			continue;
		}

		for (pugi::xml_node area = converter.child("Area"); area; area = area.next_sibling())
		{
			int iID = area.attribute("ID").as_int();

			if (iID < 0 || iID >= MAX_MONSTER_SOUL_AREA)
			{
				continue;
			}

			MONSTER_SOUL_AREA & Area = lpInfo->Area[iID];

			Area.iID = iID;
			Area.iMapNumber = area.attribute("MapNumber").as_int();
			Area.iMonsterIndex = area.attribute("MonsterIndex").as_int();
			Area.iReqSoulNumber = area.attribute("ReqSoulNumber").as_int();
			Area.iDropRate = area.attribute("DropRate").as_int();
		}
	}

	this->m_bLoad = true;
	g_Log.Add("[MonsterSoul] %s file is Loaded", szFile);
}

void CMonsterSoul::LoadReward(LPSTR szFile)
{
	for (int i = 0; i < MAX_MONSTER_SOUL_LEVEL; i++)
	{
		this->m_mapReward[i].clear();
	}

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("Error loading %s file (%s)", szFile, res.description());
		return;
	}

	for (pugi::xml_node converter = file.child("MonsterSoulReward").child("Converter"); converter; converter = converter.next_sibling())
	{
		int iLevel = converter.attribute("Level").as_int();

		if (iLevel < 1 || iLevel > MAX_MONSTER_SOUL_LEVEL)
		{
			continue;
		}

		for (pugi::xml_node category = converter.child("Category"); category; category = category.next_sibling())
		{
			int iCategory = category.attribute("Number").as_int();
			MONSTER_SOUL_REWARD_CATEGORY & Category = this->m_mapReward[iLevel - 1][iCategory];

			for (pugi::xml_node kind = category.child("RewardKind"); kind; kind = kind.next_sibling())
			{
				int iKind = kind.attribute("Number").as_int();

				if (iKind < 0 || iKind >= MAX_MONSTER_SOUL_CATEGORY_KIND)
				{
					continue;
				}

				for (pugi::xml_node reward = kind.child("Reward"); reward; reward = reward.next_sibling())
				{
					MONSTER_SOUL_REWARD Reward;
					memset(&Reward, 0, sizeof(Reward));

					Reward.Item.btItemType = reward.attribute("ItemCat").as_int();
					Reward.Item.wItemIndex = reward.attribute("ItemIndex").as_int();
					Reward.Item.btItemMinLevel = reward.attribute("ItemMinLevel").as_int();
					Reward.Item.btItemMaxLevel = reward.attribute("ItemMaxLevel").as_int();
					Reward.Item.btItemDur = reward.attribute("Durability").as_int();
					Reward.Item.btIsSkill = reward.attribute("Skill").as_int();
					Reward.Item.btIsLuck = reward.attribute("Luck").as_int();
					Reward.Item.btIsOption = reward.attribute("Option").as_int();
					BagReadTokens(reward.attribute("Exc").as_string("-1"), Reward.Item.iExc, MAX_BAG_ITEM_EXC);
					Reward.Item.btIsExItem = Reward.Item.iExc[0];
					BagReadTokens("", Reward.Item.iSocketOption, MAX_BAG_ITEM_SOCKET);
					BagReadTokens("", Reward.Item.iOptSlot, MAX_BAG_ITEM_OPTSLOT);
					Reward.Item.iErrtelRank = 1;
					Reward.Item.btIsSetItem = reward.attribute("SetItem").as_int();
					Reward.Item.btIsSocketItem = reward.attribute("SocketCount").as_int();
					Reward.Item.btIsElementalItem = reward.attribute("ElementalItem").as_int();
					Reward.Item.btMuunEvolutionItemType = 0xFF;
					Reward.Item.wMuunEvolutionItemIndex = 0xFFFF;
					Reward.iRate = reward.attribute("Rate").as_int();

					if (ItemGetNumberMake(Reward.Item.btItemType, Reward.Item.wItemIndex) == -1)
					{
						g_Log.MsgBox("Error [%s] Invalid Item [%d/%d] CategoryNumber:%d KindNum:%d", szFile,
							Reward.Item.btItemType, Reward.Item.wItemIndex, iCategory, iKind);
						continue;
					}

					Category.vtKind[iKind].push_back(Reward);
				}
			}
		}
	}

	g_Log.Add("[MonsterSoul] %s file is Loaded", szFile);
}

bool CMonsterSoul::IsConverter(int iItemCode)
{
	return this->GetConverterInfoByItem(iItemCode) != NULL;
}

MONSTER_SOUL_CONVERTER_INFO * CMonsterSoul::GetConverterInfo(int iLevel)
{
	for (int i = 0; i < MAX_MONSTER_SOUL_LEVEL; i++)
	{
		if (this->m_ConverterInfo[i].iLevel != 0 && this->m_ConverterInfo[i].iLevel == iLevel)
		{
			return &this->m_ConverterInfo[i];
		}
	}

	return NULL;
}

MONSTER_SOUL_CONVERTER_INFO * CMonsterSoul::GetConverterInfoByItem(int iItemCode)
{
	for (int i = 0; i < MAX_MONSTER_SOUL_LEVEL; i++)
	{
		if (this->m_ConverterInfo[i].iLevel != 0 && this->m_ConverterInfo[i].iItemCode == iItemCode)
		{
			return &this->m_ConverterInfo[i];
		}
	}

	return NULL;
}

// the converters can't be bought from 10 minutes before the weekly reset until 30 seconds after it
bool CMonsterSoul::IsBuyTime(time_t tNow)
{
	tm * lpTime = localtime(&tNow);

	if (lpTime == NULL || lpTime->tm_wday != this->m_iResetDay)
	{
		return true;
	}

	int iMinutes = lpTime->tm_hour * 60 + lpTime->tm_min;
	int iReset = this->m_iResetHour * 60 + this->m_iResetMinute;

	return iMinutes < iReset - 10 || iMinutes > iReset + 1;
}

void CMonsterSoul::Run()
{
	if (this->m_bLoad == false || this->m_iWeekState != 2 || g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE)
	{
		return;
	}

	time_t tNow = time(NULL);
	bool bBuyTime = this->IsBuyTime(tNow);

	if (bBuyTime != this->m_bBuyPossible)
	{
		this->m_bBuyPossible = bBuyTime;
		g_Log.Add(bBuyTime == true ? "[MonsterSoul] Buy Possible TimeLimit Over -> Enable" : "[MonsterSoul] Buy Possible TimeLimit -> Disable");

		for (int n = g_ConfigRead.server.GetObjectStartUserIndex(); n < g_ConfigRead.server.GetObjectMax(); n++)
		{
			if (gObj[n].Connected == PLAYER_PLAYING && gObj[n].Type == OBJ_USER)
			{
				this->GCSendValue(n, 0x2C, this->m_bBuyPossible);
			}
		}
	}

	// converters of the past week
	for (int n = g_ConfigRead.server.GetObjectStartUserIndex(); n < g_ConfigRead.server.GetObjectMax(); n++)
	{
		LPOBJ lpObj = &gObj[n];

		if (lpObj->Connected < PLAYER_LOGGED || lpObj->Type != OBJ_USER || lpObj->m_PlayerData->m_bMonsterSoulLoaded == false)
		{
			continue;
		}

		for (int i = 0; i < MAX_MONSTER_SOUL_CONVERTER; i++)
		{
			MONSTER_SOUL_CONVERTER & Converter = lpObj->m_PlayerData->m_MonsterSoulConverter[i];

			if (Converter.bUse == false || Converter.iStatus != MONSTER_SOUL_STATUS_COLLECT || Converter.i64ExpireTime > tNow)
			{
				continue;
			}

			int iPos = this->FindItemPos(lpObj, Converter.wItemCode, Converter.i64Serial);

			if (iPos == -1)
			{
				continue;
			}

			Converter.iStatus = MONSTER_SOUL_STATUS_EXPIRED;
			this->GCSendConverter(lpObj, iPos);
			this->GDUpdateConverter(lpObj, Converter.wItemCode, Converter.i64Serial, 0xFF, 1);
		}
	}
}

// S22 IGC.GameServer_R_dump.exe sub_140452B70 (TimerProcQueue 1405390F8, each second while the week state is 0 and the
// DataServer is connected): 4D:00 except on the Battle Core server; the state goes to requested in every server type
void CMonsterSoul::GDReqWeekInfo()
{
	if (g_ConfigRead.server.GetServerType() != SERVER_BATTLECORE)
	{
		PBMSG_HEAD2 pMsg;
		PHeadSubSetB((LPBYTE)&pMsg, 0x4D, 0x00, sizeof(pMsg));
		wsExDbCli.DataSend((char *)&pMsg, pMsg.size);
	}

	this->m_iWeekState = 1;
}

void CMonsterSoul::DGAnsWeekInfo(SDHP_MONSTERSOUL_WEEK_INFO * lpMsg)
{
	if (lpMsg->btResult != 1)
	{
		g_Log.Add("[MonsterSoul] recv Current Week Info Error -> Disable MonsterSoul");
		this->m_bBuyPossible = false;
		return;
	}

	this->m_i64WeekEnd = lpMsg->i64WeekEnd;
	memcpy(this->m_iWeekArea, lpMsg->iArea, sizeof(this->m_iWeekArea));

	if (lpMsg->btReset == 1)
	{
		for (int n = g_ConfigRead.server.GetObjectStartUserIndex(); n < g_ConfigRead.server.GetObjectMax(); n++)
		{
			if (gObj[n].Connected >= PLAYER_LOGGED && gObj[n].Type == OBJ_USER && gObj[n].m_PlayerData->m_bMonsterSoulLoaded == true)
			{
				gObj[n].m_PlayerData->m_iMonsterSoulPurchases = this->m_iWeeklyPurchases;
				this->GCSendValue(n, 0x46, this->m_iWeeklyPurchases);
			}
		}
	}

	g_Log.Add("[MonsterSoul] Recv Current Week Info.");
	this->m_iWeekState = 2;
}

void CMonsterSoul::AddUser(LPOBJ lpObj)
{
	if (lpObj->Type != OBJ_USER || this->m_bLoad == false || g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE)
	{
		return;
	}

	memset(lpObj->m_PlayerData->m_MonsterSoulConverter, 0, sizeof(lpObj->m_PlayerData->m_MonsterSoulConverter));
	lpObj->m_PlayerData->m_iMonsterSoulPurchases = this->m_iWeeklyPurchases;
	lpObj->m_PlayerData->m_bMonsterSoulLoaded = true;

	this->GCSendValue(lpObj->m_Index, 0x2C, this->m_bBuyPossible);
	this->GDReqPurchases(lpObj);
	this->GDReqConverterList(lpObj);
}

// dump 140455510, called by GJSetCharacterInfo (1403B67A5): the gains of every converter in use are saved on each character save
// (periodic, map server move and close), not only when the character leaves
void CMonsterSoul::SaveConverters(LPOBJ lpObj)
{
	if (lpObj == NULL || lpObj->Type != OBJ_USER || lpObj->Connected < PLAYER_LOGGED || lpObj->m_PlayerData->m_bMonsterSoulLoaded == false)
	{
		return;
	}

	for (int i = 0; i < MAX_MONSTER_SOUL_CONVERTER; i++)
	{
		if (lpObj->m_PlayerData->m_MonsterSoulConverter[i].bUse == true)
		{
			this->GDSaveGain(lpObj, &lpObj->m_PlayerData->m_MonsterSoulConverter[i]);
		}
	}
}

// dump 140452940 (CMonsterSoul::DeleteUser): the user data is released after GJSetCharacterInfo already saved it
void CMonsterSoul::DelUser(LPOBJ lpObj)
{
	if (lpObj->Type != OBJ_USER || lpObj->m_PlayerData->m_bMonsterSoulLoaded == false)
	{
		return;
	}

	lpObj->m_PlayerData->m_bMonsterSoulLoaded = false;
}

// S22 IGC.GameServer_R_dump.exe sub_140453090
void CMonsterSoul::DGAnsConverterList(BYTE * aRecv)
{
	SDHP_MONSTERSOUL_CONVERTER_LIST * lpMsg = (SDHP_MONSTERSOUL_CONVERTER_LIST *)aRecv;
	SDHP_MONSTERSOUL_CONVERTER_ENTRY * lpEntry = (SDHP_MONSTERSOUL_CONVERTER_ENTRY *)&aRecv[sizeof(SDHP_MONSTERSOUL_CONVERTER_LIST)];
	int aIndex = lpMsg->aIndex;

	if (ObjectMaxRange(aIndex) == false)	// port guard: the dump indexes gObj with the DataServer index unchecked
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	// dump 1404530DC..140453147: the three map server move states, each with its own log
	if (lpObj->m_bMapSvrMoveReq == true)
	{
		g_Log.Add("[MonsterSoul][DGAnsConverterItemLoad] #1 MapServerMove User. Can't Load MonsterSoul. return!! [%s], IP [%s] ",
			lpObj->AccountID, lpObj->m_PlayerData->Ip_addr);
		return;
	}

	if (lpObj->m_State == 32)
	{
		g_Log.Add("[MonsterSoul][DGAnsConverterItemLoad] #2 MapServerMove User. Can't Load MonsterSoul. return!! [%s], IP [%s] ",
			lpObj->AccountID, lpObj->m_PlayerData->Ip_addr);
		return;
	}

	if (lpObj->m_bMapSvrMoveQuit == true)
	{
		g_Log.Add("[MonsterSoul][DGAnsConverterItemLoad] #3 MapServerMove User. Can't Load MonsterSoul. return!! [%s], IP [%s] ",
			lpObj->AccountID, lpObj->m_PlayerData->Ip_addr);
		return;
	}

	if (gObjIsAccontConnect(aIndex, lpObj->AccountID) == FALSE)
	{
		g_Log.Add("error-L1 : Request to receive MonsterSoul ConverterItem information doesn't match the user. [%s][%d]", lpObj->AccountID, aIndex);
		return;
	}

	if (lpObj->m_PlayerData->m_bMonsterSoulLoaded == false)
	{
		return;
	}

	if (lpMsg->btResult == 0)	// dump 1404531B4: any failed answer
	{
		g_Log.Add("[MonsterSoul][Error][DGAnsConverterItemLoad] MonsterSoul ConverterItem Load Fail!! [%s][%s] %s %d", lpObj->AccountID, lpObj->Name, __FILE__, __LINE__);
		return;
	}

	if (lpMsg->btCount > 50)	// dump 140453207: MAX_MONSTER_SOUL_CONVERTER_MONSTER_CONFIG_INFO
	{
		g_Log.Add("[MonsterSoul][Error][DGAnsConverterItemLoad] higher than MAX_MONSTER_SOUL_CONVERTER_MONSTER_CONFIG_INFO [%s][%s][%d] %s %d",
			lpObj->AccountID, lpObj->Name, lpMsg->btCount, __FILE__, __LINE__);
		return;
	}

	int iCount = min(lpMsg->btCount, MAX_MONSTER_SOUL_CONVERTER);	// port guard: the user slots of the port hold MAX_MONSTER_SOUL_CONVERTER
	bool bIncorrect = false;

	for (int i = 0; i < iCount; i++)
	{
		// dump 1404532AD..1404532D6: a converter (140455E60) of the inventory with that code and serial
		if (this->IsConverter(lpEntry[i].wItemCode) == false || this->FindItemPos(lpObj, lpEntry[i].wItemCode, lpEntry[i].i64Serial) == -1)
		{
			// the converter of the DataServer is not in the inventory any more
			LPITEM_ATTRIBUTE lpAttr = GetItemAttr(lpEntry[i].wItemCode);

			if (lpAttr != NULL)
			{
				g_Log.Add("[MonsterSoul][IncorrectInfo] [%s][%s] Item:[%d(%s)] Sn:[%I64d]", lpObj->AccountID, lpObj->Name, lpEntry[i].wItemCode, lpAttr->Name, lpEntry[i].i64Serial);
			}
			else
			{
				g_Log.Add("[MonsterSoul][Error][DGAnsConverterItemLoad] [%s][%s] pItemAttribute is NULL [%s, %d]", lpObj->AccountID, lpObj->Name, __FILE__, __LINE__);
			}

			this->GDUpdateConverter(lpObj, lpEntry[i].wItemCode, lpEntry[i].i64Serial, 0xFF, 0);
			bIncorrect = true;
		}
	}

	if (bIncorrect == true)
	{
		this->GDReqConverterList(lpObj);
		g_Log.Add("[MonsterSoul][IncorrectInfo] ReqConverterItemLoad [%s][%s]", lpObj->AccountID, lpObj->Name);	// dump 140453090 after 140452FF0
		return;
	}

	memset(lpObj->m_PlayerData->m_MonsterSoulConverter, 0, sizeof(lpObj->m_PlayerData->m_MonsterSoulConverter));

	for (int i = 0; i < iCount; i++)
	{
		MONSTER_SOUL_CONVERTER & Converter = lpObj->m_PlayerData->m_MonsterSoulConverter[i];

		Converter.bUse = true;
		Converter.wItemCode = lpEntry[i].wItemCode;
		Converter.btLevel = lpEntry[i].iLevel;
		Converter.i64Serial = lpEntry[i].i64Serial;
		Converter.iStatus = (char)lpEntry[i].btStatus;
		Converter.i64ExpireTime = lpEntry[i].i64ExpireTime;

		for (int j = 0; j < MAX_MONSTER_SOUL_GAIN; j++)
		{
			Converter.Gain[j].iAreaID = lpEntry[i].iGain[j * 2];
			Converter.Gain[j].iCount = lpEntry[i].iGain[j * 2 + 1];
			Converter.Gain[j].bUse = Converter.Gain[j].iAreaID != -1;
		}
	}

	this->GCSendInventoryList(lpObj);
	g_Log.Add("[MonsterSoul] [%s][%s] Count:[%d] MonsterSoul Converter Info Load Complete.", lpObj->AccountID, lpObj->Name, iCount);
}

// S22 IGC.GameServer_R_dump.exe sub_140453500
void CMonsterSoul::DGAnsPurchases(SDHP_MONSTERSOUL_PURCHASES * lpMsg)
{
	int aIndex = lpMsg->aIndex;

	if (ObjectMaxRange(aIndex) == false)	// port guard: the dump indexes gObj with the DataServer index unchecked
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	// dump 14045354E..1404535B9: the three map server move states, each with its own log
	if (lpObj->m_bMapSvrMoveReq == true)
	{
		g_Log.Add("[MonsterSoul][DGAnsUserPurchasesSelect] #1 MapServerMove User. Can't Load MonsterSoul. return!! [%s], IP [%s] ",
			lpObj->AccountID, lpObj->m_PlayerData->Ip_addr);
		return;
	}

	if (lpObj->m_State == 32)
	{
		g_Log.Add("[MonsterSoul][DGAnsUserPurchasesSelect] #2 MapServerMove User. Can't Load MonsterSoul. return!! [%s], IP [%s] ",
			lpObj->AccountID, lpObj->m_PlayerData->Ip_addr);
		return;
	}

	if (lpObj->m_bMapSvrMoveQuit == true)
	{
		g_Log.Add("[MonsterSoul][DGAnsUserPurchasesSelect] #3 MapServerMove User. Can't Load MonsterSoul. return!! [%s], IP [%s] ",
			lpObj->AccountID, lpObj->m_PlayerData->Ip_addr);
		return;
	}

	if (gObjIsAccontConnect(aIndex, lpObj->AccountID) == FALSE)
	{
		g_Log.Add("error-L1 : Request to receive MonsterSoul UserPurchases information doesn't match the user. [%s][%d]", lpObj->AccountID, aIndex);
		return;
	}

	// IsCorrectUser 140452A70 (the user slot of the object); the name check is a port guard (original defect: the answer is matched
	// by the object index only, a reused index would take the purchases of another character)
	if (lpObj->m_PlayerData->m_bMonsterSoulLoaded == false || strncmp(lpObj->Name, lpMsg->szName, MAX_ACCOUNT_LEN) != 0)
	{
		return;
	}

	if (lpMsg->btResult == 1)
	{
		g_Log.Add("[MonsterSoul][%s][%s] User Purchases Left (%d)", lpObj->AccountID, lpObj->Name, lpMsg->iAvailablePurchases);
		lpObj->m_PlayerData->m_iMonsterSoulPurchases = lpMsg->iAvailablePurchases;
	}

	else if (lpMsg->btResult == 0)	// dump 140453652: any other result keeps the value, it is only sent
	{
		lpObj->m_PlayerData->m_iMonsterSoulPurchases = this->m_iWeeklyPurchases;
		this->GDSavePurchases(lpObj);
		g_Log.Add("[MonsterSoul][%s][%s] User Purchases No Info -> Reset (%d)", lpObj->AccountID, lpObj->Name, this->m_iWeeklyPurchases);
	}

	this->GCSendValue(aIndex, 0x46, lpObj->m_PlayerData->m_iMonsterSoulPurchases);
}

// S22 IGC.GameServer_R_dump.exe CRuudStore::CGReqBuyItem 140540BFA..140540C3E: 0xF8 converter already in the inventory,
// 0xFE out of the buy time or no purchase left. sub_140455E80 gives the purchases left of the user slot (+0x28), and a
// member of g_MonsterSoul (+0x14) when the user has no valid slot yet: here a user whose purchases were not loaded cannot
// buy, otherwise the purchase would not be counted against his weekly limit
bool CMonsterSoul::CanBuyConverter(LPOBJ lpObj, int iItemCode, BYTE & btResult)
{
	if (this->IsConverter(iItemCode) == false)
	{
		return true;
	}

	for (int i = 0; i < MAIN_INVENTORY_SIZE; i++)
	{
		if (lpObj->pInventory[i].IsItem() == TRUE && lpObj->pInventory[i].m_Type == iItemCode)
		{
			btResult = 0xF8;
			return false;
		}
	}

	if (this->IsBuyTime(time(NULL)) == false || lpObj->m_PlayerData->m_bMonsterSoulLoaded == false || lpObj->m_PlayerData->m_iMonsterSoulPurchases <= 0)
	{
		btResult = 0xFE;
		return false;
	}

	return true;
}

void CMonsterSoul::AddConverter(LPOBJ lpObj, int iPos)
{
	if (lpObj->Type != OBJ_USER || lpObj->m_PlayerData->m_bMonsterSoulLoaded == false || iPos < 0 || iPos >= MAIN_INVENTORY_SIZE)
	{
		return;
	}

	CItem * lpItem = &lpObj->pInventory[iPos];
	MONSTER_SOUL_CONVERTER_INFO * lpInfo = this->GetConverterInfoByItem(lpItem->m_Type);

	if (lpInfo == NULL)
	{
		return;
	}

	MONSTER_SOUL_CONVERTER * lpConverter = NULL;

	for (int i = 0; i < MAX_MONSTER_SOUL_CONVERTER; i++)
	{
		if (lpObj->m_PlayerData->m_MonsterSoulConverter[i].bUse == false)
		{
			lpConverter = &lpObj->m_PlayerData->m_MonsterSoulConverter[i];
			break;
		}
	}

	if (lpConverter == NULL)
	{
		return;
	}

	memset(lpConverter, 0, sizeof(MONSTER_SOUL_CONVERTER));
	lpConverter->bUse = true;
	lpConverter->btLevel = lpInfo->iLevel;
	lpConverter->wItemCode = lpItem->m_Type;
	lpConverter->i64Serial = lpItem->m_Number;
	lpConverter->iStatus = MONSTER_SOUL_STATUS_COLLECT;
	lpConverter->i64ExpireTime = this->m_i64WeekEnd;

	int iGain = 0;

	for (int j = 0; j < MAX_MONSTER_SOUL_GAIN; j++)
	{
		lpConverter->Gain[j].iAreaID = -1;
	}

	for (int j = 0; j < MAX_MONSTER_SOUL_GAIN && iGain < lpInfo->iReqSoulNumber; j++)
	{
		if (this->m_iWeekArea[lpInfo->iLevel - 1][j] != -1)
		{
			lpConverter->Gain[iGain].bUse = true;
			lpConverter->Gain[iGain].iAreaID = this->m_iWeekArea[lpInfo->iLevel - 1][j];
			lpConverter->Gain[iGain].iCount = 0;
			iGain++;
		}
	}

	this->GDInsertConverter(lpObj, lpConverter);
	this->GCSendConverter(lpObj, iPos);

	// one purchase of the week used
	lpObj->m_PlayerData->m_iMonsterSoulPurchases--;
	this->GCSendValue(lpObj->m_Index, 0x46, lpObj->m_PlayerData->m_iMonsterSoulPurchases);
	this->GDSavePurchases(lpObj);
}

// S22 IGC.GameServer_R_dump.exe sub_1404552E0 (CGSellRequestRecv): a logged user and a converter item (IsConverter 140455E60); the
// converter of that item and serial is only cleared in memory. The DataServer is not told: the next converter load drops the
// entries whose item is gone (DGAnsConverterItemLoad), and a sold converter bought back keeps its record
bool CMonsterSoul::DelConverter(LPOBJ lpObj, WORD wItemCode, UINT64 i64Serial)
{
	if (lpObj == NULL || lpObj->Type != OBJ_USER || lpObj->Connected < PLAYER_LOGGED || this->IsConverter(wItemCode) == false)
	{
		return false;
	}

	MONSTER_SOUL_CONVERTER * lpConverter = this->FindConverter(lpObj, wItemCode, i64Serial);

	if (lpConverter == NULL)
	{
		return false;
	}

	memset(lpConverter, 0, sizeof(MONSTER_SOUL_CONVERTER));
	return true;
}

void CMonsterSoul::UseConverter(LPOBJ lpObj, int iPos, int iCategory)
{
	if (lpObj->Type != OBJ_USER || iPos < 0 || iPos >= MAIN_INVENTORY_SIZE || lpObj->m_PlayerData->m_bMonsterSoulLoaded == false)
	{
		return;
	}

	if (CheckInventoryEmptySpace(lpObj, 4, 4) == FALSE)
	{
		GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID,834), lpObj->m_Index, 1);
		return;
	}

	CItem * lpItem = &lpObj->pInventory[iPos];
	MONSTER_SOUL_CONVERTER * lpConverter = this->FindConverter(lpObj, lpItem->m_Type, lpItem->m_Number);

	if (lpConverter == NULL || lpConverter->iStatus != MONSTER_SOUL_STATUS_COMPLETE || lpConverter->btLevel < 1 || lpConverter->btLevel > MAX_MONSTER_SOUL_LEVEL)
	{
		return;
	}

	int iLevel = lpConverter->btLevel;
	std::map<int, MONSTER_SOUL_REWARD_CATEGORY>::iterator it = this->m_mapReward[iLevel - 1].find(iCategory - 1);

	if (it == this->m_mapReward[iLevel - 1].end())
	{
		return;
	}

	// one reward of every RewardKind, by Rate
	std::vector<MONSTER_SOUL_REWARD *> vtReward;

	for (int k = 0; k < MAX_MONSTER_SOUL_CATEGORY_KIND; k++)
	{
		int iRoll = GetLargeRand() % 1000000 + 1;
		int iRate = 0;

		for (size_t i = 0; i < it->second.vtKind[k].size(); i++)
		{
			iRate += it->second.vtKind[k][i].iRate;

			if (iRoll <= iRate)
			{
				vtReward.push_back(&it->second.vtKind[k][i]);
				break;
			}
		}
	}

	for (size_t i = 0; i < vtReward.size(); i++)
	{
		int iItemCode = this->MakeRewardItem(lpObj, vtReward[i]);

		if (iItemCode == -1)
		{
			continue;
		}

		PMSG_MONSTERSOUL_REWARD pMsg;
		PHeadSubSetB((LPBYTE)&pMsg, 0xC3, 0x34, sizeof(pMsg));
		pMsg.iLevel = iLevel;
		pMsg.iCategory = iCategory;
		pMsg.iItemCode = iItemCode;
		pMsg.iCount = ItemAttribute[iItemCode].Durability > 0 ? vtReward[i]->Item.btItemDur : 1;
		pMsg.iLast = i + 1 >= vtReward.size();
		IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);

		g_Log.Add("[MonsterSoul][%s][%s] Converter Level %d Category %d Reward Item %d", lpObj->AccountID, lpObj->Name, iLevel, iCategory, iItemCode);
	}

	lpConverter->iStatus = MONSTER_SOUL_STATUS_EXPIRED;
	this->GDUpdateConverter(lpObj, lpConverter->wItemCode, lpConverter->i64Serial, 0xFF, 1);
	memset(lpConverter, 0, sizeof(MONSTER_SOUL_CONVERTER));

	gObjInventoryDeleteItem(lpObj->m_Index, iPos);
	GSProtocol.GCInventoryItemDeleteSend(lpObj->m_Index, iPos, 1);
}

// S22 IGC.GameServer_R_dump.exe sub_140454840: the reward of MonsterSoulReward.xml is made in C++ (no ItemBag Lua call): level in
// [ItemMinLevel, ItemMaxLevel] (140454EC0), Skill / Luck / Option -1 random, SetItem by GenSetOption, then the special items
// (earrings, graded wings, guardians, artifacts, legendary weapons), socket items, pentagrams / errtels / mithril, the Exc tokens
// and the legendary / mastery bonus; created in the inventory (map 235) with the wing options (1403B7980)
int CMonsterSoul::MakeRewardItem(LPOBJ lpObj, MONSTER_SOUL_REWARD * lpReward)
{
	BAG_ITEM * lpItem = &lpReward->Item;
	int iType = ItemGetNumberMake(lpItem->btItemType, lpItem->wItemIndex);	// dump 140454891

	if (iType == -1)
	{
		return -1;
	}

	// 140454EC0 divides by max - min + 1 also with a max under the min (0 with max = min - 1): such a row keeps the min level
	BYTE btLevel = (lpItem->btItemMaxLevel <= lpItem->btItemMinLevel) ? lpItem->btItemMinLevel : lpItem->btItemMinLevel + rand() % (lpItem->btItemMaxLevel - lpItem->btItemMinLevel + 1);
	int Option1 = (lpItem->btIsSkill == 0xFF) ? rand() % 2 : lpItem->btIsSkill;
	int Option2 = (lpItem->btIsLuck == 0xFF) ? rand() % 2 : lpItem->btIsLuck;
	int Option3 = (lpItem->btIsOption == 0xFF) ? rand() % (g_ConfigRead.data.common.Is28Opt == true ? 8 : 5) : lpItem->btIsOption;
	BYTE btNewOption = 0;
	BYTE btSetOption = 0;
	BYTE btSocketOption[MAX_SOCKET_OPTION];
	BYTE btExtOption[MAX_ITEM_EXTOPTION];
	BYTE btMainAttribute = 0;

	memset(btSocketOption, 0xFF, sizeof(btSocketOption));
	memset(btExtOption, 0xFF, sizeof(btExtOption));

	if (lpItem->btIsSetItem != 0)	// dump 14045495F
	{
		btSetOption = gSetItemOption.GenSetOption(iType);
	}

	if (g_ItemDropControl.MakeBagSpecialOption(lpItem->iExc, MAX_BAG_ITEM_EXC, iType, btSocketOption, btExtOption, &btMainAttribute) == true)
	{
		// earrings, graded wings (5th wings with the core slot empty), guardians, artifacts and legendary weapons (dump 14045496F..140454A8A)
	}
	else if (g_SocketOptionSystem.IsEnableSocketItem(iType) == true)	// dump 140454A8F: SocketCount 1..5 = up to that many slots, else SocketSystem rates
	{
		int iSocketCount = (lpItem->btIsSocketItem >= 1 && lpItem->btIsSocketItem <= MAX_SOCKET_OPTION) ? rand() % lpItem->btIsSocketItem + 1 : g_SocketOptionSystem.GetMakeSocketSlotCount(iType);

		for (int i = 0; i < iSocketCount && i < MAX_SOCKET_OPTION; i++)
		{
			btSocketOption[i] = 0xFE;
		}

		btMainAttribute = 0xFF;
		btSetOption = 0;
		btNewOption = g_ItemDropControl.MakeBagExcOption(lpItem->iExc, MAX_BAG_ITEM_EXC, iType, Option1, Option2, btSocketOption);
	}
	else if (g_PentagramSystem.IsKindPentagram(iType) == true || g_PentagramSystem.IsErrtel(iType) == true || g_PentagramSystem.IsMithril(iType) == true)	// dump 140454B47
	{
		BYTE btElement = (lpItem->btIsElementalItem != 0 && lpItem->btIsElementalItem != 0xFF) ? lpItem->btIsElementalItem : 1 + rand() % 5;

		btMainAttribute = btElement | 0x10;

		if (g_PentagramSystem.IsKindPentagram(iType) == true)	// SocketCount -2 = PentagramOption rates, else that many slots (0 = 1)
		{
			BYTE btEnableSlot[MAX_SOCKET_OPTION] = { 0, 0, 0, 0, 0 };

			if (lpItem->btIsSocketItem == 0xFE)
			{
				g_PentagramSystem.GetMakePentagramSlotCountNKind(btEnableSlot, iType);	// 1405BE340
			}
			else
			{
				memset(btEnableSlot, TRUE, max(1, min((lpItem->btIsSocketItem == 0xFF) ? 0 : lpItem->btIsSocketItem, MAX_SOCKET_OPTION)));
			}

			for (int i = 0; i < MAX_SOCKET_OPTION; i++)
			{
				btSocketOption[i] = (btEnableSlot[i] == TRUE) ? 0xFE : 0xFF;
			}
		}
		else if (g_PentagramSystem.IsErrtel(iType) == true)
		{
			g_PentagramMixSystem.MakeJewelOption(iType, btElement, btLevel, btSocketOption, btMainAttribute, 1);	// 1405C30B0
			btMainAttribute |= 0x10;
			btLevel = 0;	// dump 140454D95: the level is the one of the rank 1 option
		}
	}
	else
	{
		btNewOption = g_ItemDropControl.MakeBagExcOption(lpItem->iExc, MAX_BAG_ITEM_EXC, iType, Option1, Option2, btSocketOption);	// 1404E1890
	}

	MakeItemBonusOption(iType, btSocketOption[MASTERY_SOCKET_BONUS_OPTION]);	// dump 140454BA6: legendary / mastery bonus

	ItemCreateEx(lpObj->m_Index, 235, 0, 0, iType, btLevel, lpItem->btItemDur, Option1, Option2, Option3, lpObj->m_Index, btNewOption, btSetOption, 0,
		btSocketOption, btMainAttribute, btExtOption);	// dump 140454E8C (1403B7980)

	return iType;
}

// souls of the killed monster for the converters of the killer, or of the party members within 15 tiles (dump 140455B20)
void CMonsterSoul::MonsterDie(LPOBJ lpObj, LPOBJ lpMonster)
{
	if (this->m_bLoad == false || lpObj == NULL || lpObj->Type != OBJ_USER || lpObj->Connected < PLAYER_LOGGED)
	{
		return;
	}

	if (lpObj->PartyNumber < 0)
	{
		this->GainSoul(lpObj, lpMonster);
		return;
	}

	for (int i = 0; i < MAX_USER_IN_PARTY; i++)
	{
		int iMember = gParty.m_PartyS[lpObj->PartyNumber].Number[i];

		if (iMember < 0 || gObj[iMember].Type != OBJ_USER || gObj[iMember].MapNumber != lpObj->MapNumber || gObjCalDistance(lpObj, &gObj[iMember]) >= 15)
		{
			continue;
		}

		this->GainSoul(&gObj[iMember], lpMonster);
	}
}

void CMonsterSoul::GainSoul(LPOBJ lpObj, LPOBJ lpMonster)
{
	if (lpObj->m_PlayerData->m_bMonsterSoulLoaded == false)
	{
		return;
	}

	for (int i = 0; i < MAX_MONSTER_SOUL_CONVERTER; i++)
	{
		MONSTER_SOUL_CONVERTER & Converter = lpObj->m_PlayerData->m_MonsterSoulConverter[i];

		if (Converter.bUse == false || Converter.iStatus != MONSTER_SOUL_STATUS_COLLECT)
		{
			continue;
		}

		int iPos = this->FindItemPos(lpObj, Converter.wItemCode, Converter.i64Serial);
		MONSTER_SOUL_CONVERTER_INFO * lpInfo = this->GetConverterInfo(Converter.btLevel);

		if (iPos == -1 || lpInfo == NULL)
		{
			continue;
		}

		for (int j = 0; j < MAX_MONSTER_SOUL_GAIN; j++)
		{
			MONSTER_SOUL_GAIN & Gain = Converter.Gain[j];

			if (Gain.bUse == false || Gain.iAreaID < 0 || Gain.iAreaID >= MAX_MONSTER_SOUL_AREA)
			{
				continue;
			}

			MONSTER_SOUL_AREA & Area = lpInfo->Area[Gain.iAreaID];

			if (Area.iID != Gain.iAreaID || Area.iMonsterIndex != lpMonster->Class || Gain.iCount >= Area.iReqSoulNumber)
			{
				continue;
			}

			if ((int)(GetLargeRand() % 1000000) >= Area.iDropRate)
			{
				continue;
			}

			GSProtocol.GCMagicAttackNumberSend(lpObj, 296, lpMonster->m_Index, 1);
			Gain.iCount++;

			if (Gain.iCount >= Area.iReqSoulNumber && this->IsComplete(lpObj, &Converter) == true)
			{
				Converter.iStatus = MONSTER_SOUL_STATUS_COMPLETE;
				this->GDSaveGain(lpObj, &Converter);
			}

			this->GCSendConverter(lpObj, iPos);
		}
	}
}

bool CMonsterSoul::IsComplete(LPOBJ lpObj, MONSTER_SOUL_CONVERTER * lpConverter)
{
	MONSTER_SOUL_CONVERTER_INFO * lpInfo = this->GetConverterInfo(lpConverter->btLevel);

	if (lpInfo == NULL)
	{
		return false;
	}

	int iComplete = 0;

	for (int j = 0; j < MAX_MONSTER_SOUL_GAIN; j++)
	{
		MONSTER_SOUL_GAIN & Gain = lpConverter->Gain[j];

		if (Gain.bUse == true && Gain.iAreaID >= 0 && Gain.iAreaID < MAX_MONSTER_SOUL_AREA && Gain.iCount >= lpInfo->Area[Gain.iAreaID].iReqSoulNumber)
		{
			iComplete++;
		}
	}

	return iComplete == lpInfo->iReqSoulNumber;
}

void CMonsterSoul::ItemMove(LPOBJ lpObj, int iSourcePos, int iTargetPos)
{
	if (iTargetPos < 0 || iTargetPos >= INVENTORY_SIZE || this->IsConverter(lpObj->pInventory[iTargetPos].m_Type) == false)
	{
		return;
	}

	if (this->FindConverter(lpObj, lpObj->pInventory[iTargetPos].m_Type, lpObj->pInventory[iTargetPos].m_Number) == NULL)
	{
		return;
	}

	PMSG_MONSTERSOUL_MOVE pMsg;
	PHeadSubSetB((LPBYTE)&pMsg, 0xC3, 0x23, sizeof(pMsg));
	pMsg.iSourcePos = iSourcePos;
	pMsg.iTargetPos = iTargetPos;
	IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
}

void CMonsterSoul::GCSendShopInfo(LPOBJ lpObj)
{
	if (this->m_bLoad == false || lpObj->Type != OBJ_USER)
	{
		return;
	}

	BYTE btBuffer[sizeof(PMSG_MONSTERSOUL_LIST) + MAX_MONSTER_SOUL_LEVEL * (sizeof(PMSG_MONSTERSOUL_SHOP_ENTRY) + MAX_MONSTER_SOUL_GAIN * sizeof(PMSG_MONSTERSOUL_GAIN_ENTRY))];
	memset(btBuffer, 0, sizeof(btBuffer));

	int iSize = sizeof(PMSG_MONSTERSOUL_LIST);
	int iCount = 0;

	for (int iLevel = 1; iLevel <= MAX_MONSTER_SOUL_LEVEL; iLevel++)
	{
		MONSTER_SOUL_CONVERTER_INFO * lpInfo = this->GetConverterInfo(iLevel);

		if (lpInfo == NULL)
		{
			g_Log.AddC(TColor::Red, "[MonsterSoul][Error] GCSendMonsterSoulInfo_RuudShop Not found config for %d level converter!!!", iLevel);
			continue;
		}

		PMSG_MONSTERSOUL_SHOP_ENTRY * lpEntry = (PMSG_MONSTERSOUL_SHOP_ENTRY *)&btBuffer[iSize];
		lpEntry->iLevel = lpInfo->iLevel;
		lpEntry->iItemCode = lpInfo->iItemCode;
		lpEntry->iWeekEnd = (int)this->m_i64WeekEnd;
		lpEntry->iReqSoulNumber = lpInfo->iReqSoulNumber;
		lpEntry->iUnk28 = -1;
		iSize += sizeof(PMSG_MONSTERSOUL_SHOP_ENTRY);

		int iGain = 0;

		for (int j = 0; j < MAX_MONSTER_SOUL_GAIN && iGain < lpInfo->iReqSoulNumber; j++)
		{
			if (this->m_iWeekArea[iLevel - 1][j] == -1)
			{
				continue;
			}

			PMSG_MONSTERSOUL_GAIN_ENTRY * lpGain = (PMSG_MONSTERSOUL_GAIN_ENTRY *)&btBuffer[iSize];
			lpGain->iAreaID = this->m_iWeekArea[iLevel - 1][j];
			lpGain->iCount = 0;
			iSize += sizeof(PMSG_MONSTERSOUL_GAIN_ENTRY);
			iGain++;
		}

		iCount++;
	}

	PMSG_MONSTERSOUL_LIST * lpMsg = (PMSG_MONSTERSOUL_LIST *)btBuffer;
	PHeadSubSetW((LPBYTE)lpMsg, 0xC3, 0x2E, iSize);
	lpMsg->iCount = iCount;
	IOCP.DataSend(lpObj->m_Index, btBuffer, iSize);
}

void CMonsterSoul::GCSendInventoryList(LPOBJ lpObj)
{
	BYTE btBuffer[sizeof(PMSG_MONSTERSOUL_LIST) + MAX_MONSTER_SOUL_CONVERTER * (sizeof(PMSG_MONSTERSOUL_INVENTORY_ENTRY) + MAX_MONSTER_SOUL_GAIN * sizeof(PMSG_MONSTERSOUL_GAIN_ENTRY))];
	memset(btBuffer, 0, sizeof(btBuffer));

	int iSize = sizeof(PMSG_MONSTERSOUL_LIST);
	int iCount = 0;

	for (int i = 0; i < MAX_MONSTER_SOUL_CONVERTER; i++)
	{
		MONSTER_SOUL_CONVERTER & Converter = lpObj->m_PlayerData->m_MonsterSoulConverter[i];

		if (Converter.bUse == false)
		{
			continue;
		}

		int iGainCount = 0;

		for (int j = 0; j < MAX_MONSTER_SOUL_GAIN; j++)
		{
			iGainCount += Converter.Gain[j].bUse == true;
		}

		PMSG_MONSTERSOUL_INVENTORY_ENTRY * lpEntry = (PMSG_MONSTERSOUL_INVENTORY_ENTRY *)&btBuffer[iSize];
		lpEntry->iLevel = Converter.btLevel;
		lpEntry->iItemCode = Converter.wItemCode;
		lpEntry->iLevel2 = Converter.btLevel;
		lpEntry->i64ExpireTime = (DWORD)Converter.i64ExpireTime;
		lpEntry->iGainCount = iGainCount;
		lpEntry->iStatus = Converter.iStatus;
		lpEntry->iPos = this->FindItemPos(lpObj, Converter.wItemCode, Converter.i64Serial);
		iSize += sizeof(PMSG_MONSTERSOUL_INVENTORY_ENTRY);

		for (int j = 0; j < MAX_MONSTER_SOUL_GAIN; j++)
		{
			if (Converter.Gain[j].bUse == false)
			{
				continue;
			}

			PMSG_MONSTERSOUL_GAIN_ENTRY * lpGain = (PMSG_MONSTERSOUL_GAIN_ENTRY *)&btBuffer[iSize];
			lpGain->iAreaID = Converter.Gain[j].iAreaID;
			lpGain->iCount = Converter.Gain[j].iCount;
			iSize += sizeof(PMSG_MONSTERSOUL_GAIN_ENTRY);
		}

		iCount++;
	}

	PMSG_MONSTERSOUL_LIST * lpMsg = (PMSG_MONSTERSOUL_LIST *)btBuffer;
	PHeadSubSetW((LPBYTE)lpMsg, 0xC3, 0x0F, iSize);
	lpMsg->iCount = iCount;
	IOCP.DataSend(lpObj->m_Index, btBuffer, iSize);
}

void CMonsterSoul::GCSendConverter(LPOBJ lpObj, int iPos)
{
	if (iPos < 0 || iPos >= INVENTORY_SIZE)
	{
		return;
	}

	MONSTER_SOUL_CONVERTER * lpConverter = this->FindConverter(lpObj, lpObj->pInventory[iPos].m_Type, lpObj->pInventory[iPos].m_Number);

	if (lpConverter == NULL)
	{
		g_Log.AddC(TColor::Red, "[MonsterSoul][Error] GCSendMonsterSoulInfo_InventoryOne Not found config for %d iItemPos converter!!!", iPos);
		return;
	}

	PMSG_MONSTERSOUL_CONVERTER pMsg;
	memset(&pMsg, 0, sizeof(pMsg));

	int iSize = offsetof(PMSG_MONSTERSOUL_CONVERTER, Gain);

	pMsg.iLevel = lpConverter->btLevel;
	pMsg.iItemCode = lpConverter->wItemCode;
	pMsg.iExpireTime = (int)lpConverter->i64ExpireTime;
	pMsg.iStatus = lpConverter->iStatus;
	pMsg.iPos = iPos;

	for (int j = 0; j < MAX_MONSTER_SOUL_GAIN; j++)
	{
		if (lpConverter->Gain[j].bUse == true)
		{
			pMsg.Gain[pMsg.iGainCount].iAreaID = lpConverter->Gain[j].iAreaID;
			pMsg.Gain[pMsg.iGainCount].iCount = lpConverter->Gain[j].iCount;
			pMsg.iGainCount++;
			iSize += sizeof(PMSG_MONSTERSOUL_GAIN_ENTRY);
		}
	}

	PHeadSubSetB((LPBYTE)&pMsg, 0xC3, 0x2D, iSize);
	IOCP.DataSend(lpObj->m_Index, (LPBYTE)&pMsg, iSize);
}

// S22 IGC.GameServer_R_dump.exe sub_1404542A0 (C3:2C, 5 bytes with the BYTE value at +4) and the C3:46 sender
void CMonsterSoul::GCSendValue(int aIndex, BYTE btSubCode, int iValue)
{
	PMSG_MONSTERSOUL_VALUE pMsg;
	int iSize = btSubCode == 0x2C ? 5 : sizeof(pMsg);

	PHeadSubSetB((LPBYTE)&pMsg, 0xC3, btSubCode, iSize);
	pMsg.iValue = iValue;
	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, iSize);
}

MONSTER_SOUL_CONVERTER * CMonsterSoul::FindConverter(LPOBJ lpObj, WORD wItemCode, UINT64 i64Serial)
{
	if (lpObj->Type != OBJ_USER || lpObj->m_PlayerData->m_bMonsterSoulLoaded == false)
	{
		return NULL;
	}

	for (int i = 0; i < MAX_MONSTER_SOUL_CONVERTER; i++)
	{
		MONSTER_SOUL_CONVERTER & Converter = lpObj->m_PlayerData->m_MonsterSoulConverter[i];

		if (Converter.bUse == true && Converter.wItemCode == wItemCode && Converter.i64Serial == i64Serial)
		{
			return &Converter;
		}
	}

	return NULL;
}

int CMonsterSoul::FindItemPos(LPOBJ lpObj, WORD wItemCode, UINT64 i64Serial)
{
	for (int i = 0; i < MAIN_INVENTORY_SIZE; i++)
	{
		if (lpObj->pInventory[i].IsItem() == TRUE && lpObj->pInventory[i].m_Type == wItemCode && lpObj->pInventory[i].m_Number == i64Serial)
		{
			return i;
		}
	}

	return -1;
}

// S22 IGC.GameServer_R_dump.exe sub_140452D20: C1:4D:02 only for a connected object; iExpireDateConvert is the time left
// (CPeriodItemEx::GetLeftDate 14043A260 of the expire time)
void CMonsterSoul::GDInsertConverter(LPOBJ lpObj, MONSTER_SOUL_CONVERTER * lpConverter)
{
	if (ObjectMaxRange(lpObj->m_Index) == false || gObjIsConnected(lpObj->m_Index) == FALSE)
	{
		return;
	}

	SDHP_MONSTERSOUL_CONVERTER_INSERT pMsg;
	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0x4D, 0x02, sizeof(pMsg));
	pMsg.aIndex = lpObj->m_Index;
	memcpy(pMsg.szName, lpObj->Name, MAX_ACCOUNT_LEN);
	pMsg.wItemCode = lpConverter->wItemCode;
	pMsg.btStatus = lpConverter->iStatus;
	pMsg.i64Serial = lpConverter->i64Serial;
	pMsg.iExpireDateConvert = (int)g_PeriodItemEx.GetLeftDate(lpConverter->i64ExpireTime);
	pMsg.i64ExpireTime = lpConverter->i64ExpireTime;
	pMsg.iLevel = lpConverter->btLevel;

	for (int j = 0; j < MAX_MONSTER_SOUL_GAIN; j++)
	{
		pMsg.iGain[j * 2] = lpConverter->Gain[j].bUse == true ? lpConverter->Gain[j].iAreaID : -1;
		pMsg.iGain[j * 2 + 1] = lpConverter->Gain[j].iCount;
	}

	wsDataCli.DataSend((char *)&pMsg, pMsg.h.size);
}

// S22 IGC.GameServer_R_dump.exe sub_140452E30: C1:4D:03 only for a connected object (140452E5D / 140452E66)
void CMonsterSoul::GDUpdateConverter(LPOBJ lpObj, WORD wItemCode, UINT64 i64Serial, BYTE btStatus, BYTE btFlag)
{
	if (ObjectMaxRange(lpObj->m_Index) == false || gObjIsConnected(lpObj->m_Index) == FALSE)
	{
		return;
	}

	SDHP_MONSTERSOUL_CONVERTER_UPDATE pMsg;
	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0x4D, 0x03, sizeof(pMsg));
	memcpy(pMsg.szName, lpObj->Name, MAX_ACCOUNT_LEN);
	pMsg.aIndex = lpObj->m_Index;
	pMsg.wItemCode = wItemCode;
	pMsg.btStatus = btStatus;
	pMsg.i64Serial = i64Serial;
	pMsg.btFlag = btFlag;

	wsDataCli.DataSend((char *)&pMsg, pMsg.h.size);
}

// S22 IGC.GameServer_R_dump.exe sub_140452EF0: C1:4D:04 only for a connected object
void CMonsterSoul::GDSaveGain(LPOBJ lpObj, MONSTER_SOUL_CONVERTER * lpConverter)
{
	if (ObjectMaxRange(lpObj->m_Index) == false || gObjIsConnected(lpObj->m_Index) == FALSE)
	{
		return;
	}

	SDHP_MONSTERSOUL_CONVERTER_GAIN pMsg;
	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0x4D, 0x04, sizeof(pMsg));
	memcpy(pMsg.szName, lpObj->Name, MAX_ACCOUNT_LEN);
	pMsg.aIndex = lpObj->m_Index;
	pMsg.wItemCode = lpConverter->wItemCode;
	pMsg.btStatus = lpConverter->iStatus;
	pMsg.i64Serial = lpConverter->i64Serial;

	for (int j = 0; j < MAX_MONSTER_SOUL_GAIN; j++)
	{
		pMsg.iGain[j * 2] = lpConverter->Gain[j].bUse == true ? lpConverter->Gain[j].iAreaID : -1;
		pMsg.iGain[j * 2 + 1] = lpConverter->Gain[j].iCount;
	}

	wsDataCli.DataSend((char *)&pMsg, pMsg.h.size);
}

void CMonsterSoul::GDReqConverterList(LPOBJ lpObj)
{
	SDHP_MONSTERSOUL_REQ pMsg;
	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0x4D, 0x05, sizeof(pMsg));
	memcpy(pMsg.szName, lpObj->Name, MAX_ACCOUNT_LEN);
	pMsg.aIndex = lpObj->m_Index;

	wsDataCli.DataSend((char *)&pMsg, pMsg.h.size);
}

void CMonsterSoul::GDReqPurchases(LPOBJ lpObj)
{
	SDHP_MONSTERSOUL_REQ pMsg;
	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0x4D, 0x06, sizeof(pMsg));
	memcpy(pMsg.szName, lpObj->Name, MAX_ACCOUNT_LEN);
	pMsg.aIndex = lpObj->m_Index;

	wsDataCli.DataSend((char *)&pMsg, pMsg.h.size);
}

void CMonsterSoul::GDSavePurchases(LPOBJ lpObj)
{
	SDHP_MONSTERSOUL_PURCHASES pMsg;
	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0x4D, 0x07, sizeof(pMsg));
	memcpy(pMsg.szName, lpObj->Name, MAX_ACCOUNT_LEN);
	pMsg.aIndex = lpObj->m_Index;
	pMsg.iAvailablePurchases = lpObj->m_PlayerData->m_iMonsterSoulPurchases;

	wsDataCli.DataSend((char *)&pMsg, pMsg.h.size);
}
