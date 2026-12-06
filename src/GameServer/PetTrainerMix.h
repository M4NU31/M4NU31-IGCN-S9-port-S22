//////////////////////////////////////////////////////////////////////
// PetTrainerMix.h
// Pet Trainer inventory mixes, Data\GuardianItemMix.xml (dump CPetTrainerMix 1402764A0 / PetTrainerMixInventory 140279110).
// The client sends the mix type, the recipe ID, the main item position and up to 15 positions for each of the 5
// material kinds (C1 97:3B); the answer is C1 34:0B (type, result).
//   0 PetItemCreation (resurrect Dark Horse / Dark Raven from their spirits), 1 GuardianItemCreation,
//   2 GuardianItemLevelUp (recipe ID = current level, FailType 0 keep / 1 level -1 / 2 level 0),
//   4 GuardianItemUpgrade (guardian into the next one; GuardianItemUpgradeSpecial may give another result, a failure takes the
//   level of the guardian to 0), 6 PetItemUpgrade (Dark Horse / Dark Raven of a minimum pet level into another item, result
//   -1 = drawn from PetItemUpgradeSpecial of the recipe).
// Also the guardian repair with a Jewel of Bless (97:11, dump 14061F080) and the guardian option change (97:35, dump 14061EFF0:
// GuardianItemOptChange, the elite option set of the guardian drawn again with one sub item, answer C1 34:03).
#ifndef PETTRAINERMIX_H
#define PETTRAINERMIX_H

#pragma once

#include <vector>
#include "prodef.h"

#define PETTRAINER_MIX_MATERIAL	5
#define PETTRAINER_MIX_SLOT		15

enum PETTRAINER_MIX_TYPE
{
	PETTRAINER_MIX_PET_CREATION = 0,
	PETTRAINER_MIX_GUARDIAN_CREATION = 1,
	PETTRAINER_MIX_GUARDIAN_LEVELUP = 2,
	PETTRAINER_MIX_GUARDIAN_UPGRADE = 4,
	PETTRAINER_MIX_PET_UPGRADE = 6,
};

enum PETTRAINER_MIX_RESULT
{
	PETTRAINER_RESULT_SUCCESS = 0,
	PETTRAINER_RESULT_FAIL = 1,
	PETTRAINER_RESULT_MONEY = 2,
	PETTRAINER_RESULT_INVENTORY = 3,
	PETTRAINER_RESULT_MATERIAL = 4,
	PETTRAINER_RESULT_ERROR = 5,
	PETTRAINER_RESULT_FAIL_LEVEL_DOWN = 6,
	PETTRAINER_RESULT_FAIL_LEVEL_ZERO = 7,
};

struct PETTRAINER_MATERIAL
{
	int iItemCode;	// -1 none
	int iCount;	// durability / stack
};

struct PETTRAINER_CREATION_MIX
{
	int iID;
	int iMainItem;
	int iMainItemLevel;
	int iMainItemDur;
	PETTRAINER_MATERIAL Material[PETTRAINER_MIX_MATERIAL];
	int iReqMoney;
	int iSuccessRate;	// n/1000000
	int iResultItem;
	int iResultItemLevel;
};

struct PETTRAINER_LEVELUP_MIX
{
	int iReqLevel;
	PETTRAINER_MATERIAL Material[PETTRAINER_MIX_MATERIAL];
	int iReqMoney;
	int iSuccessRate;	// n/1000000
	int iFailType;
};

struct PETTRAINER_UPGRADE_SPECIAL	// GuardianItemUpgradeSpecial::Result (dump 1410B1908, 16 bytes)
{
	int iGuardianNum;	// guardian number of the normal result
	int iItemCode;
	int iProbability;	// n/1000000
};

struct PETTRAINER_PET_UPGRADE_SPECIAL	// PetItemUpgradeSpecial::Result (dump 1410B1A4C, 16 bytes)
{
	int iMixID;
	int iItemCode;
	int iProbability;	// n/1000000, the entries of a MixID add up to 1000000
};

#define MAX_PETTRAINER_OPT_CHANGE	8

struct PETTRAINER_OPT_CHANGE	// GuardianItemOptChange::Mix (dump 1410AFE20, 8 x 16 bytes)
{
	int iGuardianNum;	// +0 - CItemOptionTypeMng::GetGuardianNumber, -1 none
	int iSubItemCat;	// +4 - not checked by the dump
	int iSubItemIndex;	// +8 - not checked by the dump
	int iMaxOptCount;	// +12 - the new elite option set is rand() % MaxOptCount
};

#pragma pack (1)
struct PMSG_REQ_PETTRAINER_MIX	// C1 97:3B
{
	PBMSG_HEAD2 h;
	BYTE btMixType;	// 4
	BYTE btMixID;	// 5
	BYTE btMainPos;	// 6
	BYTE btMaterialPos[PETTRAINER_MIX_MATERIAL][PETTRAINER_MIX_SLOT];	// 7
};

struct PMSG_REQ_GUARDIAN_REPAIR	// C1 97:11
{
	PBMSG_HEAD2 h;
	int iGuardianPos;	// 4
	int iJewelPos;	// 8
};

struct PMSG_REQ_GUARDIAN_OPT_CHANGE	// C1 97:35 (dump 14061EFF0)
{
	PBMSG_HEAD2 h;
	BYTE btGuardianNum;	// 4
	BYTE btGuardianPos;	// 5
	BYTE btMaterialPos;	// 6
};

struct PMSG_ANS_GUARDIAN_OPT_CHANGE	// C1 34:03, 5 bytes (dump 14061F040)
{
	PBMSG_HEAD2 h;
	BYTE btResult;	// 4 - PETTRAINER_MIX_RESULT
};
#pragma pack ()

struct OBJECTSTRUCT;

class CPetTrainerMix
{
public:
	CPetTrainerMix();
	virtual ~CPetTrainerMix();

	void Load(LPSTR szFile);
	void CGReqMix(PMSG_REQ_PETTRAINER_MIX * lpMsg, int aIndex);	// dump 14061EF00
	void CGReqGuardianRepair(PMSG_REQ_GUARDIAN_REPAIR * lpMsg, int aIndex);	// dump 14061F080
	void CGReqGuardianOptChange(PMSG_REQ_GUARDIAN_OPT_CHANGE * lpMsg, int aIndex);	// dump 14061EFF0

private:
	BYTE Mix(OBJECTSTRUCT * lpObj, PMSG_REQ_PETTRAINER_MIX * lpMsg);	// dump PetTrainerMixInventory
	bool CheckMaterial(OBJECTSTRUCT * lpObj, PMSG_REQ_PETTRAINER_MIX * lpMsg, PETTRAINER_MATERIAL * lpMaterial);
	void DeleteMaterial(OBJECTSTRUCT * lpObj, PMSG_REQ_PETTRAINER_MIX * lpMsg, PETTRAINER_MATERIAL * lpMaterial, const char * szMix);
	bool PayMoney(OBJECTSTRUCT * lpObj, int iMoney, const char * szMix);
	void DeleteMainItem(OBJECTSTRUCT * lpObj, int iPos, const char * szMix);
	void ReadMaterial(pugi::xml_node & mix, PETTRAINER_MATERIAL * lpMaterial, const char * szCat, const char * szIndex, const char * szCount);
	BYTE GuardianOptChange(OBJECTSTRUCT * lpObj, int iGuardianNum, int iGuardianPos, int iMaterialPos);	// dump 14027F6D0
	BYTE GuardianUpgradeMix(OBJECTSTRUCT * lpObj, PMSG_REQ_PETTRAINER_MIX * lpMsg);	// dump 140279110 type 4
	BYTE PetUpgradeMix(OBJECTSTRUCT * lpObj, PMSG_REQ_PETTRAINER_MIX * lpMsg);	// dump 140279110 type 6

	std::vector<PETTRAINER_CREATION_MIX> m_vtPetCreation;
	std::vector<PETTRAINER_CREATION_MIX> m_vtGuardianCreation;
	std::vector<PETTRAINER_LEVELUP_MIX> m_vtGuardianLevelUp;
	std::vector<PETTRAINER_CREATION_MIX> m_vtGuardianUpgrade;
	std::vector<PETTRAINER_UPGRADE_SPECIAL> m_vtGuardianUpgradeSpecial;
	std::vector<PETTRAINER_CREATION_MIX> m_vtPetUpgrade;
	std::vector<PETTRAINER_PET_UPGRADE_SPECIAL> m_vtPetUpgradeSpecial;
	PETTRAINER_OPT_CHANGE m_GuardianOptChange[MAX_PETTRAINER_OPT_CHANGE];
};

extern CPetTrainerMix g_PetTrainerMix;

#endif
