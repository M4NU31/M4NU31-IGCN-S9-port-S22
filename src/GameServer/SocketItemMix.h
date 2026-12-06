//////////////////////////////////////////////////////////////////////
// SocketItemMix.h
// S22 socket mixes in the inventory (dump CSocketItemMix 1404927E0..140495AD0 and CMixSystem::SeedExtractMix /
// SeedSphereCompositeMix, Items\Sockets\SocketItem_Upgrade.xml and SeedSphere_Upgrade.xml), client 78:01..07 with the seed
// NPC interface open; the materials come as inventory positions (0xFF = none), the stacked jewels count by durability over the
// lists and every listed jewel position pays the mix (only the jewels of the recipe are touched)
#ifndef SOCKETITEMMIX_H
#define SOCKETITEMMIX_H

#include "prodef.h"
#include <vector>

#define SOCKET_MIX_POS_LIST		9
#define MAX_SOCKET_UPGRADE_REQ	4

enum SOCKET_MIX_RESULT
{
	SOCKET_MIX_FAIL = 0,
	SOCKET_MIX_SUCCESS = 1,
	SOCKET_MIX_LOCKED = -2,
	SOCKET_MIX_PSHOP_OPEN = -3,	// the personal store is open (upgrade, dump 140491260)
	SOCKET_MIX_WRONG_ITEM_TYPE = -4,
	SOCKET_MIX_INVALID = -5,
	SOCKET_MIX_NO_SPACE = -6,
	SOCKET_MIX_NOT_ENOUGH_MONEY = -7,
};

struct SOCKET_UPGRADE_MATERIAL	// SocketItem_Upgrade.xml CombinationMaterials
{
	int iID;
	int iItemCode;
	int iMinLevel;
	int iMaxLevel;
	int iReqSkill;
	int iReqOption;
	int iAllowNonEmptySocket;
	int iMinSocketCount;
	int iReqMoney;
};

struct SOCKET_UPGRADE_REQUIREMENT	// CombinationRequirements
{
	int iStartID;
	int iEndID;
	int iItemCode;
	int iItemLevel;
	int iItemCount;
};

struct SOCKET_UPGRADE_RESULT	// CombinationResult
{
	int iID;
	int iSuccessRate;	// n / 10000
	int iItemCode;
	int iItemLevel;
	int iSkill;	// 0 none, 1 random, 2 from the material
	int iSkillRate;
	int iLuck;
	int iLuckRate;
	int iSlotCreateType;	// 0 keep the material slots, 1 random count
	int iSlotRate[5];
};

struct SOCKET_UPGRADE_FAIL	// CombinationFail
{
	int iID;
	int iFailType;	// 1 keeps the material item
	int iItemCode;
};

struct SEED_SPHERE_UPGRADE	// SeedSphere_Upgrade.xml
{
	int iID;
	int iMainItem;
	int iSubItemStart;
	int iSubItemEnd;
	int iMaterialItem;
	int iMaterialCount;
	int iSuccessRate;	// n / 10000
	int iReqMoney;
	int iResultItem;
};

#pragma pack (1)
struct PMSG_REQ_SOCKET_ITEM_UPGRADE	// C1 78:01 (dump 14061BCC0)
{
	PBMSG_HEAD2 h;
	BYTE btItemPos;	// 4
	BYTE btReqPos[MAX_SOCKET_UPGRADE_REQ][SOCKET_MIX_POS_LIST];	// 5
};

struct PMSG_REQ_SEED_EXTRACT	// C1 78:02 (dump 14061BE60)
{
	PBMSG_HEAD2 h;
	BYTE btSetItemPos;	// 4 (dump 14061BEDE -> SeedExtract r8b: IsSetItem / lucky check)
	BYTE btExcItemPos;	// 5 (dump 14061BEBB -> SeedExtract r9b: IsExtItem)
	BYTE btChaosPos[SOCKET_MIX_POS_LIST];	// 6
	BYTE btHarmonyPos[SOCKET_MIX_POS_LIST];	// 15
	BYTE btCreationPos[SOCKET_MIX_POS_LIST];	// 24
};

struct PMSG_REQ_SEED_SPHERE_SET	// C1 78:03 (dump 14061BFC0)
{
	PBMSG_HEAD2 h;
	BYTE btItemPos;	// 4
	BYTE btSlot;	// 5
	BYTE btSeedSpherePos;	// 6
	BYTE btChaosPos[SOCKET_MIX_POS_LIST];	// 7
	BYTE btCreationPos[SOCKET_MIX_POS_LIST];	// 16
};

struct PMSG_REQ_SEED_SPHERE_REMOVE	// C1 78:04 (dump 14061C120)
{
	PBMSG_HEAD2 h;
	BYTE btItemPos;	// 4
	BYTE btSlot;	// 5
	BYTE btGuardianPos[SOCKET_MIX_POS_LIST];	// 6
	BYTE btHarmonyPos[SOCKET_MIX_POS_LIST];	// 15
	BYTE btChaosPos[SOCKET_MIX_POS_LIST];	// 24
};

struct PMSG_REQ_SEED_SPHERE_COMPOSITE	// C1 78:05 (dump 14061C290)
{
	PBMSG_HEAD2 h;
	BYTE btSeedPos;	// 4
	BYTE btSpherePos;	// 5
	BYTE btChaosPos;	// 6
	BYTE btCreationPos;	// 7
};

struct PMSG_REQ_SEED_SPHERE_UPGRADE	// C1 78:06 (dump 14061C3E0)
{
	PBMSG_HEAD2 h;
	BYTE btMainPos;	// 4
	BYTE btSubPos;	// 5
	BYTE btMaterialPos;	// 6
};

struct PMSG_REQ_SOCKET_DELETE	// C1 78:07 (dump 14061C530)
{
	PBMSG_HEAD2 h;
	BYTE btItemPos;	// 4
	BYTE btChaosPos;	// 5
	BYTE btCreationPos;	// 6
};

struct PMSG_SOCKET_MIX_RESULT	// C1 78:01, 7 bytes (dump 14061BE20)
{
	PBMSG_HEAD2 h;
	BYTE btResult;	// 4
	BYTE btPad[2];
};
#pragma pack ()

class CSocketItemMix
{
public:
	CSocketItemMix();
	virtual ~CSocketItemMix();

	void LoadSocketItemUpgrade(LPSTR szFile);
	void LoadSeedSphereUpgrade(LPSTR szFile);

	void CGReqSocketItemMix(BYTE * aRecv, int aIndex);

private:
	int SocketItemUpgrade(struct OBJECTSTRUCT * lpObj, PMSG_REQ_SOCKET_ITEM_UPGRADE * lpMsg);
	int SeedExtract(struct OBJECTSTRUCT * lpObj, PMSG_REQ_SEED_EXTRACT * lpMsg);
	int SeedSphereSet(struct OBJECTSTRUCT * lpObj, PMSG_REQ_SEED_SPHERE_SET * lpMsg);
	int SeedSphereRemove(struct OBJECTSTRUCT * lpObj, PMSG_REQ_SEED_SPHERE_REMOVE * lpMsg);
	int SeedSphereComposite(struct OBJECTSTRUCT * lpObj, PMSG_REQ_SEED_SPHERE_COMPOSITE * lpMsg);
	int SeedSphereUpgrade(struct OBJECTSTRUCT * lpObj, PMSG_REQ_SEED_SPHERE_UPGRADE * lpMsg);
	int SocketDelete(struct OBJECTSTRUCT * lpObj, PMSG_REQ_SOCKET_DELETE * lpMsg);

	void GCSendResult(int aIndex, int iResult);
	class CItem * GetItem(struct OBJECTSTRUCT * lpObj, BYTE btPos);
	bool IsFirstListing(BYTE ** lpLists, int iListCount, int iList, int iIndex);
	int CountListItem(struct OBJECTSTRUCT * lpObj, BYTE ** lpLists, int iListCount, int iItemCode);
	int CountPairItem(struct OBJECTSTRUCT * lpObj, BYTE btPos1, BYTE btPos2, int iItemCode);
	void ConsumeLists(struct OBJECTSTRUCT * lpObj, BYTE ** lpLists, int iListCount, const float * lpAmount, const int * lpRecipe, int iRecipeCount,
		const char * szDeleteLog, const char * szMinusLog);
	void ConsumePos(struct OBJECTSTRUCT * lpObj, BYTE btPos, float fAmount, const char * szDeleteLog, const char * szMinusLog);
	void ConsumeListCount(struct OBJECTSTRUCT * lpObj, BYTE * lpList, int iItemCode, int iCount);
	void DeleteItem(struct OBJECTSTRUCT * lpObj, BYTE btPos, const char * szLog);
	void LogMixItem(struct OBJECTSTRUCT * lpObj, const char * szType, BYTE btPos1, BYTE btPos2, BYTE btPos3);	// dump 140490E70
	int GetMixMoney(struct OBJECTSTRUCT * lpObj, int iMoney, int * lpTax);
	void PayMoney(struct OBJECTSTRUCT * lpObj, int iCost, int iTax);
	void CreateItem(struct OBJECTSTRUCT * lpObj, int iItemCode, BYTE btLevel, BYTE btDur, int iLootIndex, BYTE btSkill, BYTE btLuck, BYTE btNewOption, BYTE btSetOption, BYTE * lpSocket, BYTE btBonusSocket);

	std::vector<SOCKET_UPGRADE_MATERIAL> m_vtMaterial;
	std::vector<SOCKET_UPGRADE_REQUIREMENT> m_vtRequirement;
	std::vector<SOCKET_UPGRADE_RESULT> m_vtResult;
	std::vector<SOCKET_UPGRADE_FAIL> m_vtFail;
	std::vector<SEED_SPHERE_UPGRADE> m_vtSeedSphereUpgrade;
};

extern CSocketItemMix g_SocketItemMix;

#endif
