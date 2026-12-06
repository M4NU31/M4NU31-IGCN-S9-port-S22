//////////////////////////////////////////////////////////////////////
// BotSystem.h
#ifndef BOTSYSTEM_H
#define BOTSYSTEM_H

#include "user.h"

#define MAX_BUFFS_PER_BOT 10

struct _sBOT_INVENTORY_WEAR_ITEMS
{
	WORD wItemID;
	BYTE btItemLv;
	BYTE btItemExc;
};

enum BOT_TYPE
{
	BOT_BUFFER = 0,
	BOT_HIDENSEEK = 1,
	BOT_TRADE = 2,
	BOT_SHOP = 3
};

// S22 Bots\*_Trade.xml <CraftItem> / <ReqItem> (dump CBotSystem::LoadBotSpecializationData 1402FEFE0, match 140302DE0)
struct s_BOT_CRAFTING_ITEM_STRUCT
{
	WORD wItemId;
	int iLevel;	// CraftItem Level / ReqItem MinLevel
	int iDurability;	// stack size / durability (0 = the item default, a ReqItem 0 = any)
	int iSkill;	// ReqItem: -1 any
	int iLuck;
	int iOption;
	int iSetItem;	// ReqItem: > 0 the exact m_SetOption, -1 any ancient item, 0 no check (dump +0x28)
	int iElemental;	// pentagram element, -1 none / any
	std::vector<int> vtExc;	// Exc="a;b;c" option numbers (dump: 9 bytes +0x18), -1 none / any; ReqItem -2 any option, -3;N at least N options
	std::vector<int> vtSocket;	// Socket="a;b;c" seed options (dump: 5 bytes +0x21), -1 none / any; ReqItem -2 any used slot, -3;N at least N slots
	int iCount;
};

struct s_BOT_SHOP_ITEM
{
	int iValue;
	WORD wItemId;
	BYTE btLevel;
	BYTE btOpt;
	BYTE btLuck;
	BYTE btSkill;
	BYTE btDur;
	BYTE btExc;
	BYTE btAnc;
	BYTE btSocket[5];
};

struct sBOT_PSHOP
{
	s_BOT_SHOP_ITEM pItems[32];
	int iCoinType;
	std::string szBotShopName;
	int iItemCount;
};

struct sBOT_CRAFTING
{
		std::map<int,s_BOT_CRAFTING_ITEM_STRUCT> m_Requirements;	// by ReqItem ID
		s_BOT_CRAFTING_ITEM_STRUCT m_Reward;
		int RewardCount;
		int iSuccessRate;
		int iReqCount;
		int iTotalReqCount;
};

struct sBOT_REWARD_STRUCT
{
	CItem m_Reward;
	int iCount;
	int iSuccessRate;
};

struct _sBOT_SETTINGS
{
	_sBOT_SETTINGS()
	{
		this->wID = -1;
		this->btType = -1;
		this->bEnabled = -1;
		this->sName = "Empty";
		this->btMap = -1;
		this->btX = 0;
		this->btY = 0;
		this->btDir = -1;
		this->sPathActionFile = "Empty";
		this->wStrength = 0;
		this->wDexterity = 0;
		this->wVitality = 0;
		this->wEnergy = 0;
		this->btClass = 0;
		this->btVipType = 0;
		this->btCoinType = 0;
		this->iCoinValue = 0;
		memset(this->m_Items,0,sizeof(m_Items));
	}
//-- General Settings
	WORD wID;
	BYTE btType;
	BOOL bEnabled;
	short btVipType;	// S22 BotList.xml VipType: minimum VIP type, -1 = also for non VIP users (dump 140302765, signed word)
	BYTE btCoinType;
	int iCoinValue;
//-- Bot Class & Stats
	BYTE btClass;
	WORD wStrength;
	WORD wDexterity;
	WORD wVitality;
	WORD wEnergy;
//-- Bot Wear
	_sBOT_INVENTORY_WEAR_ITEMS m_Items[INVETORY_WEAR_SIZE];
//--
	std::string sName;
//-- Location
	BYTE btMap;
	BYTE btX;
	BYTE btY;
	BYTE btDir;
//--
	std::string sPathActionFile;
//-- index in gObj
	int aIndex;
//-- Bot Count for reference
	std::map<int,sBOT_CRAFTING> m_Crafting;
	sBOT_PSHOP m_Shop;
};


class CBotSystem
{
	public:
	CBotSystem();
	~CBotSystem();

	void Init();
	void LoadData(LPSTR szFile);
	bool LoadBotSpecializationData(int aIndex, LPSTR szFile, BYTE type);
	void SetAllBots();
	int AddBot(_sBOT_SETTINGS pBot); 
	void BuffPlayer(WORD  wBufferindex,short aIndex);
	void MakePreviewCharSet(int aIndex,_sBOT_INVENTORY_WEAR_ITEMS * pInv);
	BYTE GetBotType(int aIndex);
	int GetSkillTime(int aIndex, WORD wSkillId);
	bool CheckAlchemist(int aIndex, int botIndex );	// dump 140303200, botIndex = the bot object index
	void AlchemistTradeClear(int aIndex, int botIndex);	// dump 140303740
	bool AlchemistTradeAddReward(int aIndex, int botIndex, int iCount, CItem & Item);	// dump 140303800
	int AlchemistTradeItemCount(int aIndex);
	void AlchemistTradeOpen(int aIndex, int botIndex);
	void AlchemistTradeOk(int aIndex, int botIndex);
	sBOT_REWARD_STRUCT ConfirmMixSuccess(int aIndex,int botIndex);
	void ReadCraftItem(pugi::xml_node & node, s_BOT_CRAFTING_ITEM_STRUCT & Item, bool bRequirement);
	void MakeCraftReward(s_BOT_CRAFTING_ITEM_STRUCT & Reward, CItem & Item);
	sBOT_CRAFTING * FindCraft(int aIndex, int botIndex);
	bool StoreAddItems(int botIndex);
	BYTE PShopCheckSpace(LPOBJ lpObj, int type, BYTE * TempMap);
	std::map<int,_sBOT_SETTINGS> m_BotData;
private:

	int iCount;
};
extern CBotSystem g_BotSystem;

BYTE gObjTempPShopRectCheck(BYTE * TempMap, int sx, int sy, int width, int height);
int gObjGetItemCountInTradeWindow(int aIndex, s_BOT_CRAFTING_ITEM_STRUCT & ReqItem);
#endif

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

