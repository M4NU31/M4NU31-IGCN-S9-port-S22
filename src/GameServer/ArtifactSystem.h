//////////////////////////////////////////////////////////////////////
// ArtifactSystem.h
// S22 Artifacts (dump ArtifactSystem.cpp, 14029D... .. 1402A4C30, Data\Items\Artifacts): artifact items (ItemList Type 9,
// KindA 28) are placed on a hexagonal board of 10 x 11 cells. The board of each artifact map comes from a .mab file and the
// shape of each of the 7 artifact types from a .mapack file. A placed artifact gives its 3 options (FormulaData ArtifactOption)
// and a full board gives the FullSetOptionIndex option. DataServer head C0 keeps the placed artifacts (IGC_ArtifactInfo).
//
// Artifact item fields: m_Level = artifact level (0..15), m_SocketOption[0]/[1] = option set 1 / value, [2]/[3] = set 2 / value,
// [4] = set 3, m_BonusSocketOption = value 3
#ifndef ARTIFACTSYSTEM_H
#define ARTIFACTSYSTEM_H

#include "prodef.h"
#include "zzzitem.h"
#include <map>
#include <vector>

#define ARTIFACT_MAX_TYPE			7
#define ARTIFACT_BOARD_ROWS			10
#define ARTIFACT_BOARD_COLS			11
#define ARTIFACT_BOARD_SIZE			110	// ARTIFACT_BOARD_ROWS * ARTIFACT_BOARD_COLS
#define ARTIFACT_MAX_OPTION_GRADE	10
#define ARTIFACT_MAX_LEVEL			15
#define ARTIFACT_KIND_A				28	// artifact
#define ARTIFACT_FRAGMENT_KIND_B	92	// fragment

enum ARTIFACT_CALC_PHASE	// dump 1402A3800 third argument (CalcCharacter / elemental damage)
{
	ARTIFACT_CALC_COMMON = 0,	// defense, life, mana, damage, speed
	ARTIFACT_CALC_STAT = 1,		// strength, agility, stamina, energy, command
	ARTIFACT_CALC_ELEMENT = 2,	// pentagram values
};

struct ARTIFACT_MAP_INFO	// ArtifactSystem.xml ArtifactMap + .mab / .mapack, 896+ bytes in the dump
{
	int iID;
	int iFullSetOptionIndex;
	int iFragmentCode;
	BYTE btSlot[ARTIFACT_BOARD_SIZE];	// usable cells of the board
	int iSlotCount;
	BYTE btShape[ARTIFACT_MAX_TYPE][ARTIFACT_BOARD_SIZE];	// cells of each artifact type
	int iShapeCount[ARTIFACT_MAX_TYPE];
};

struct ARTIFACT_ITEM_INFO	// ArtifactSystem.xml ArtifactItem
{
	int iItemCode;
	int iMapID;
	int iType;	// 1..7
	int iRate;
};

struct ARTIFACT_OPTION_SELECT	// ArtifactSystem.xml OptionSelect, 12 bytes in the dump
{
	int iMapID;
	int iType;
	BYTE btOptionSet[3];
	int iRate;
};

struct ARTIFACT_OPTION_SET	// ArtifactOption.xml OptionBaseValue, 96 bytes in the dump
{
	int iIndex;
	int iOptionType;
	BYTE btValue[ARTIFACT_MAX_OPTION_GRADE];
	int iRate[ARTIFACT_MAX_OPTION_GRADE];
	int iFormulaID;
};

struct ARTIFACT_UPGRADE_MIX	// ArtifactSystem.xml EnhancementMix / GradeUpgradeMix
{
	int iReq;	// ReqLevel / ReqGrade
	int iMapID;
	int iSuccessRate;	// n / 1000000
	int iItemCode[3];
	int iItemCount[3];
	int iReqMoney;
};

struct ARTIFACT_SLOT	// placed artifact, 32 bytes in the dump (USER_DATA +83864 + 32 * type)
{
	BYTE btPos;	// board position (pos % 10 = row from the bottom, pos / 10 = column), 0xFF = none
	BYTE btType;	// 0..6, 0xFF = empty
	BYTE btLevel;
	BYTE btOption[6];	// set 1, value 1, set 2, value 2, set 3, value 3
	BYTE btFlag;	// DataServer RI (dump slot+24): ItemRestriction.ini restricted item
	INT64 i64Serial;
};

struct ARTIFACT_PAGE	// 336 bytes in the dump
{
	ARTIFACT_SLOT Slot[ARTIFACT_MAX_TYPE];
	BYTE btBoard[ARTIFACT_BOARD_SIZE];	// type + 1 of the artifact on each cell, 0 = free
};

#pragma pack (1)
struct SDHP_REQ_ARTIFACT_LOAD	// C1 C0:00, 20 bytes (dump 14029FF10)
{
	PBMSG_HEAD2 h;
	int iIndex;	// 4
	char szName[MAX_ACCOUNT_LEN + 1];	// 8
	BYTE btPad;
};

struct SDHP_ARTIFACT_INFO	// 32 bytes (IGC_ArtifactInfo)
{
	BYTE btPos;	// 0
	BYTE btPad[7];
	INT64 i64Serial;	// 8
	BYTE btLevel;	// 16
	BYTE btType;	// 17 - 0..6
	BYTE btOption[6];	// 18
	BYTE btInventoryType;	// 24
	BYTE btPage;	// 25
	BYTE btFlag;	// 26 - RI
	BYTE btPad2[5];
};

struct SDHP_ARTIFACT_LIST	// C2 C0:00 answer (dump 14029FFA0) / C2 C0:01 save (dump 14029FC70)
{
	PWMSG_HEAD2 h;	// C2:C0:00 DS -> GS load; C2:C0:01 GS -> DS save
	BYTE btPad[3];
	int iIndex;	// 8: current GameServer object index
	char szName[MAX_ACCOUNT_LEN + 1];	// 12: character identity
	BYTE btCount;	// 23: 0..7 rows; transmitted size is 24 + 32 * btCount
	SDHP_ARTIFACT_INFO Info[ARTIFACT_MAX_TYPE];	// 24
};

struct SDHP_REQ_ARTIFACT_DELETE	// C1 C0:02, 48 bytes (dump 14029FE40)
{
	PBMSG_HEAD2 h;
	char szName[MAX_ACCOUNT_LEN + 1];	// 4
	BYTE btMode;	// 15 - 0 delete
	BYTE btPos;	// 16
	BYTE btPad[7];
	INT64 i64Serial;	// 24
	BYTE btLevel;	// 32
	BYTE btType;	// 33
	BYTE btOption[6];	// 34
	BYTE btInventoryType;	// 40
	BYTE btPage;	// 41
	BYTE btPad2[6];
};

struct PMSG_ARTIFACT_LIST_ITEM	// 14 bytes
{
	BYTE btPage;
	BYTE btType;	// 1..7
	BYTE btPos;
	BYTE btLevel;
	BYTE btOption[6];
	BYTE btPad[4];
};

struct PMSG_ARTIFACT_LIST	// C2 71:FD (dump GCSendArtifactInventory 14029FA40)
{
	PWMSG_HEAD2 h;
	BYTE btCount;	// 5
	PMSG_ARTIFACT_LIST_ITEM Item[ARTIFACT_MAX_TYPE];	// 6
};

struct PMSG_ARTIFACT_RESULT	// C1 71:04 place / 05 full set / 14 grade / 17 level / 20 move / A0 to inventory, 6 bytes
{
	PBMSG_HEAD2 h;
	BYTE btResult;	// 4
	BYTE btValue;	// 5
};

struct PMSG_REQ_ARTIFACT_MOVE_TO_INVENTORY	// C1 83:00 (dump CGReqMoveArtifactToInventory 1402A0DB0)
{
	PBMSG_HEAD2 h;
	BYTE btPage;	// 4
	BYTE btType;	// 5 - 1..7
	BYTE btInventoryPos;	// 6
};

struct PMSG_REQ_ARTIFACT_GRADE	// C1 83:02 (dump 1402A1530)
{
	PBMSG_HEAD2 h;
	BYTE btItemPos;	// 4
	BYTE btSourcePos;	// 5 - artifact with the same options
	BYTE btMaterialPos;	// 6
};

struct PMSG_REQ_ARTIFACT_FULL_SET	// C1 83:11 (dump 1402A1460)
{
	PBMSG_HEAD2 h;
	BYTE btPage;	// 4
};

struct PMSG_REQ_ARTIFACT_LEVEL	// C1 83:18 (dump 1402A14D0)
{
	PBMSG_HEAD2 h;
	BYTE btItemPos;	// 4
	BYTE btMaterialPos;	// 5
};

struct PMSG_REQ_ARTIFACT_MOVE	// C1 83:A0 (dump CGReqMoveArtifact 1402A08F0)
{
	PBMSG_HEAD2 h;
	BYTE btPage;	// 4
	BYTE btType;	// 5 - 1..7
	BYTE btPos;	// 6
};

struct PMSG_REQ_ARTIFACT_PLACE	// C1 83:FA (dump CGReqPlaceArtifact 1402A03B0)
{
	PBMSG_HEAD2 h;
	int iInventoryPos;	// 4
	BYTE btPos;	// 8
};
#pragma pack ()

class CArtifactSystem
{
public:
	CArtifactSystem();
	virtual ~CArtifactSystem();

	void Load(LPSTR szFile);
	void LoadOption(LPSTR szFile);

	bool IsArtifactItem(int iItemCode);
	int GetFragmentMapID(int iItemCode);	// dump 1402A2EA0
	int GetMixResultItem();	// dump 1402A28E0
	ARTIFACT_ITEM_INFO * GetItemInfo(int iItemCode);	// dump 1402A2840 (inline): the ArtifactItem entry of an item code, NULL = none
	void RollItemOption(int iItemCode, LPBYTE lpSocketOption, BYTE & btBonusOption);
	void MakeScriptOption(int iItemCode, const int * lpTokens, int iTokenCount, LPBYTE lpSocketOption, BYTE & btBonusOption);	// dump 1402A29B0

	// DataServer (head C0)
	void GDReqLoad(struct OBJECTSTRUCT * lpObj);
	void DGAnsLoad(LPBYTE lpRecv);
	void GDReqSave(struct OBJECTSTRUCT * lpObj);
	void GDReqDelete(struct OBJECTSTRUCT * lpObj, int iType);

	// client
	void GCSendInventory(int aIndex);
	void CGReqPlace(PMSG_REQ_ARTIFACT_PLACE * lpMsg, int aIndex);
	void CGReqMove(PMSG_REQ_ARTIFACT_MOVE * lpMsg, int aIndex);
	void CGReqMoveToInventory(PMSG_REQ_ARTIFACT_MOVE_TO_INVENTORY * lpMsg, int aIndex);
	void CGReqFullSetOption(PMSG_REQ_ARTIFACT_FULL_SET * lpMsg, int aIndex);
	void CGReqUpgradeLevel(PMSG_REQ_ARTIFACT_LEVEL * lpMsg, int aIndex);
	void CGReqUpgradeGrade(PMSG_REQ_ARTIFACT_GRADE * lpMsg, int aIndex);

	void CalcArtifact(struct OBJECTSTRUCT * lpObj, int iPhase);
	void ClearPage(ARTIFACT_PAGE * lpPage);	// dump 1402A4B70, also from the USER_DATA constructor (140652416)

private:
	bool LoadMapFile(const char * szFile, int iMapID, BYTE * lpGrid, int iGridCount, bool bShapes);
	ARTIFACT_MAP_INFO * GetMap(int iMapID);
	int GetItemCode(int iMapID, int iType);
	ARTIFACT_OPTION_SET * GetOptionSet(int iIndex);
	BYTE RollOptionValue(int iSet);
	int GetOptionGrade(int iSet, BYTE btValue);
	bool CanUse(struct OBJECTSTRUCT * lpObj, const char * szFunc);
	bool PlaceShape(ARTIFACT_MAP_INFO * lpMap, ARTIFACT_PAGE * lpPage, int iType, int iPos);
	bool RemoveShape(ARTIFACT_PAGE * lpPage, int iPos);
	bool IsFullSet(struct OBJECTSTRUCT * lpObj);
	void ApplyOption(struct OBJECTSTRUCT * lpObj, int iOptionType, int iValue, int iPhase);
	void SendResult(int aIndex, BYTE btSub, BYTE btResult, BYTE btValue);
	int CollectMaterial(struct OBJECTSTRUCT * lpObj, int iMaterialPos, int iItemCode, int iCount, int * lpSlots);
	void ConsumeMaterial(struct OBJECTSTRUCT * lpObj, int * lpSlots, int iExtra, const char * szSystem);
	BYTE UpgradeLevel(struct OBJECTSTRUCT * lpObj, int iItemPos, int iMaterialPos);
	BYTE UpgradeGrade(struct OBJECTSTRUCT * lpObj, int iItemPos, int iSourcePos, int iMaterialPos);

	std::map<int, ARTIFACT_MAP_INFO> m_mapMap;
	std::map<int, ARTIFACT_ITEM_INFO> m_mapItem;
	std::vector<ARTIFACT_OPTION_SELECT> m_vtSelect;
	std::vector<ARTIFACT_OPTION_SET> m_vtOptionSet;
	std::vector<ARTIFACT_UPGRADE_MIX> m_vtEnhance;
	std::vector<ARTIFACT_UPGRADE_MIX> m_vtGrade;
	bool m_bGradeUpgradeEnable;
};

extern CArtifactSystem g_ArtifactSystem;

#endif
