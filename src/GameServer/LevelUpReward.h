//////////////////////////////////////////////////////////////////////
// LevelUpReward.h
// S22 Plugins\LevelUpReward.xml (dump LevelUpRewardCMD 1412D8B70, 0x68 bytes, vtable 140A03DB8; loader 140348570, check
// 1403491A0, reward 1403492A0): coins and items given once per character when it reaches the Level of a <Condition>.
// The step reached is kept in the quest bytes of the character (PlayerData m_Quest[98], dump PlayerData+0xA9B4, saved
// with the character): 0xFF (new character) is taken as 0, every <Condition> (ascending Level) whose Level <= the
// character level and whose position >= the step is given and the step becomes its position + 1. Checked at
// gObjSetCharacter (dump 14066147E) and after every normal level up (gObjLevelUp 14066896F, gObjExpPotionLevelUp
// 1406A41AF); the master levels do not count.
//
// The file is not shipped with the S22 suite; its format, as read by the loader 140348570:
//
// <LevelUpReward Enabled="1" Message="You received %d %s for your level up!" ItemRewardMsg="You received %s for your level up!" RewardRGB="255;200;0">
//     <!-- Enabled: false = nothing else is read (the dump reads Message, ItemRewardMsg and RewardRGB first).
//          Message: printf format (coin value, coin name), sent when RewardCoinValue > 0.
//          ItemRewardMsg: printf format (item name), sent for every item.
//          RewardRGB: "R;G;B" of the colored notices (FA:10 type 2).
//          Condition: Level = character level (the key: a repeated Level is ignored), RewardCoinType = the CoinMng coin
//          type + 1 (Strings.xml TransferCMD names: 1 WCoin, 2 Goblin Points, ...), RewardCoinValue (> 0 to give).
//          Item: Cat / Index, ItemMinLevel..ItemMaxLevel (the level is ItemMinLevel + rand() % (Max - Min), Max excluded),
//          Durability (0 = default), Skill, Luck, Option, Exc (excellent options), SetItem (1 = random set option),
//          SocketCount (empty socket slots, the socket necklaces 3 at most), ElementalItem (pentagram element).
//          The items are created by the DataServer as the MiracleBoxShop rewards (map 213). -->
//     <Condition Level="50" RewardCoinType="1" RewardCoinValue="100">
//         <RewardItems>
//             <Item Cat="14" Index="13" ItemMinLevel="0" ItemMaxLevel="0" Durability="0" Skill="0" Luck="0" Option="0" Exc="0" SetItem="0" SocketCount="0" ElementalItem="0" />
//         </RewardItems>
//     </Condition>
// </LevelUpReward>
#ifndef LEVELUPREWARD_H
#define LEVELUPREWARD_H

#include <map>
#include <vector>
#include <string>

class OBJECTSTRUCT;

#define LEVELUP_REWARD_QUEST_BYTE	98	// m_Quest[98] (dump PlayerData+0xA9B4 = m_Quest +0x62)

struct LEVELUP_REWARD_ITEM	// 12 bytes in the dump
{
	WORD wItemID;	// +0
	BYTE btMinLevel;	// +2
	BYTE btMaxLevel;	// +3
	BYTE btDurability;	// +4
	BYTE btSkill;	// +5
	BYTE btLuck;	// +6
	BYTE btOption;	// +7
	BYTE btExc;	// +8
	BYTE btSetItem;	// +9
	BYTE btSocketCount;	// +10
	BYTE btElemental;	// +11
};

struct LEVELUP_REWARD_CONDITION	// std::map<int, ...> node value in the dump (node +0x28)
{
	int iLevel;
	int iCoinType;
	int iCoinValue;
	std::vector<LEVELUP_REWARD_ITEM> vtItems;
};

class CLevelUpRewardCMD
{
public:
	CLevelUpRewardCMD();
	virtual ~CLevelUpRewardCMD();

	void LoadFile(LPSTR szFile);	// dump 140348570
	void CheckReward(OBJECTSTRUCT * lpObj);	// dump 1403491A0
	void Reward(OBJECTSTRUCT * lpObj, int iLevel);	// dump 1403492A0

private:
	bool m_bEnabled;	// +8
	std::string m_strMessage;	// +0x10
	std::string m_strItemRewardMsg;	// +0x30
	BYTE m_btRGB[3];	// +0x50
	std::map<int, LEVELUP_REWARD_CONDITION> m_mapCondition;	// +0x58
};

extern CLevelUpRewardCMD g_LevelUpReward;

#endif
