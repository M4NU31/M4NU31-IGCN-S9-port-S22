//////////////////////////////////////////////////////////////////////
// ArtifactSystem.cpp
#include "stdafx.h"
#include "PersonalStore.h"
#include "GremoryCase.h"
#include "ArtifactSystem.h"
#include "ItemRestriction.h"
#include "user.h"
#include "GameMain.h"
#include "winutil.h"
#include "TLog.h"
#include "DSProtocol.h"
#include "FormulaData.h"
#include "ProtocolCodes.h"
#include "TRandomPoolMgr.h"
#include "ObjCalCharacter.h"
#include "CastleSiegeSync.h"
#include "LargeRand.h"
#include "configread.h"
#include "ChaosBox.h"

CArtifactSystem g_ArtifactSystem;

static_assert(sizeof(SDHP_REQ_ARTIFACT_LOAD) == 20, "SDHP_REQ_ARTIFACT_LOAD must be 20 bytes");
static_assert(sizeof(SDHP_ARTIFACT_INFO) == 32, "SDHP_ARTIFACT_INFO must be 32 bytes");
static_assert(sizeof(SDHP_REQ_ARTIFACT_DELETE) == 48, "SDHP_REQ_ARTIFACT_DELETE must be 48 bytes");
static_assert(sizeof(PMSG_ARTIFACT_LIST_ITEM) == 14, "PMSG_ARTIFACT_LIST_ITEM must be 14 bytes");

static const BYTE s_MapKey[3] = { 0xFC, 0xCF, 0xAB };	// dump byte_1409BDAB8

// dump 14029F9A0: checksum of the encrypted 110 bytes
static DWORD MapFileChecksum(const BYTE * lpData, WORD wKey)
{
	DWORD dwResult = wKey << 9;

	for (int i = 0; i <= 106; i += 4)
	{
		DWORD dwValue = *(const DWORD *)(lpData + i);

		if ((((i >> 2) + wKey) & 1) != 0)
		{
			dwResult += dwValue;
		}
		else
		{
			dwResult ^= dwValue;
		}

		if ((i & 0xF) == 0)
		{
			dwResult ^= (dwResult + wKey) >> (((i >> 2) & 7) + 1);
		}
	}

	return dwResult;
}

// dump 1406AF110 + 1402A3710: XOR with the 3 byte key, the rows are stored from the bottom
static void MapFileDecode(const BYTE * lpData, BYTE * lpGrid)
{
	BYTE btPlain[ARTIFACT_BOARD_SIZE];

	for (int i = 0; i < ARTIFACT_BOARD_SIZE; i++)
	{
		btPlain[i] = lpData[i] ^ s_MapKey[i % 3];
	}

	for (int r = 0; r < ARTIFACT_BOARD_ROWS; r++)
	{
		memcpy(&lpGrid[r * ARTIFACT_BOARD_COLS], &btPlain[(ARTIFACT_BOARD_ROWS - 1 - r) * ARTIFACT_BOARD_COLS], ARTIFACT_BOARD_COLS);
	}
}

// board coordinates (dump 14029FA00 / 14029FA20): offset row/column <-> axial
static void OffsetToAxial(int iRow, int iCol, int & iX, int & iY)
{
	iY = iCol;
	iX = iRow - (iCol & ~1) / 2;
}

static void AxialToOffset(int iX, int iY, int & iRow, int & iCol)
{
	iCol = iY;
	iRow = iX + (iY & ~1) / 2;
}

CArtifactSystem::CArtifactSystem()
{
	this->m_bGradeUpgradeEnable = false;
}

CArtifactSystem::~CArtifactSystem()
{
}

// dump 14029F420 (.mab, key 59338) / 14029F650 (.mapack, key 46845)
bool CArtifactSystem::LoadMapFile(const char * szFile, int iMapID, BYTE * lpGrid, int iGridCount, bool bShapes)
{
	FILE * fp = fopen(szFile, "rb");

	if (fp == NULL)
	{
		g_Log.MsgBox("[Artifact System] Map[%d] Load Map %s -> %s file not found", iMapID, bShapes ? "Item" : "Slot", szFile);
		return false;
	}

	DWORD dwVersion = 0;
	DWORD dwUnk = 0;
	DWORD dwCount = 1;
	bool bResult = false;

	if (fread(&dwVersion, 4, 1, fp) == 1 && (bShapes == false || (fread(&dwUnk, 4, 1, fp) == 1 && fread(&dwCount, 4, 1, fp) == 1)))
	{
		if (bShapes == false && dwVersion != 2)
		{
			g_Log.MsgBox("[Artifact System] Map[%d] Load Map Slot -> %s file version is invalid", iMapID, szFile);
		}
		else
		{
			bResult = true;

			for (DWORD n = 0; n < dwCount; n++)
			{
				BYTE btData[ARTIFACT_BOARD_SIZE + 2];
				DWORD dwCheck = 0;
				DWORD dwExtra = 0;

				memset(btData, 0, sizeof(btData));

				if (fread(btData, ARTIFACT_BOARD_SIZE, 1, fp) != 1 || fread(&dwCheck, 4, 1, fp) != 1 || (bShapes == true && fread(&dwExtra, 4, 1, fp) != 1))
				{
					g_Log.MsgBox("[Artifact System] Map[%d] Load Map %s -> %s file data read error", iMapID, bShapes ? "Item" : "Slot", szFile);
					bResult = false;
					break;
				}

				if (MapFileChecksum(btData, bShapes ? 46845 : 59338) != dwCheck)
				{
					g_Log.MsgBox("[Artifact System] Map[%d] Load Map %s -> %s file corrupted", iMapID, bShapes ? "Item" : "Slot", szFile);
					bResult = false;
					break;
				}

				if ((int)n < iGridCount)
				{
					MapFileDecode(btData, &lpGrid[n * ARTIFACT_BOARD_SIZE]);
				}
			}
		}
	}
	else
	{
		g_Log.MsgBox("[Artifact System] Map[%d] Load Map %s -> %s file data read error", iMapID, bShapes ? "Item" : "Slot", szFile);
	}

	fclose(fp);
	return bResult;
}

// Items\Artifacts\ArtifactSystem.xml (dump 14029DF20). The dump also prints the board through 1402A4010 (L"LoadFile"), a debug
// output whose sink 1400A9070 is empty
void CArtifactSystem::Load(LPSTR szFile)
{
	this->m_mapMap.clear();
	this->m_mapItem.clear();
	this->m_vtSelect.clear();
	this->m_vtEnhance.clear();
	this->m_vtGrade.clear();
	this->m_bGradeUpgradeEnable = false;

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("[Artifact System] %s file load fail [%s]", szFile, res.description());
		return;
	}

	pugi::xml_node main = file.child("ArtifactSystem");

	for (pugi::xml_node map = main.child("ArtifactMap").child("Map"); map; map = map.next_sibling("Map"))
	{
		ARTIFACT_MAP_INFO Info;
		char szPath[MAX_PATH];

		memset(&Info, 0, sizeof(Info));
		Info.iID = map.attribute("ID").as_int(0);
		Info.iFullSetOptionIndex = map.attribute("FullSetOptionIndex").as_int(0);
		Info.iFragmentCode = ITEMGET(map.attribute("FragmentCat").as_int(0), map.attribute("FragmentIndex").as_int(0));

		sprintf(szPath, "\\Items\\Artifacts\\Maps\\%s.mab", map.attribute("MapSlotFile").as_string(""));

		if (this->LoadMapFile(g_ConfigRead.GetPath(szPath), Info.iID, Info.btSlot, 1, false) == false)
		{
			continue;
		}

		sprintf(szPath, "\\Items\\Artifacts\\Maps\\%s.mapack", map.attribute("MapItemFile").as_string(""));

		if (this->LoadMapFile(g_ConfigRead.GetPath(szPath), Info.iID, &Info.btShape[0][0], ARTIFACT_MAX_TYPE, true) == false)
		{
			continue;
		}

		for (int i = 0; i < ARTIFACT_BOARD_SIZE; i++)
		{
			if (Info.btSlot[i] != 0)
			{
				Info.iSlotCount++;
			}

			for (int t = 0; t < ARTIFACT_MAX_TYPE; t++)
			{
				if (Info.btShape[t][i] != 0)
				{
					Info.iShapeCount[t]++;
				}
			}
		}

		this->m_mapMap.insert(std::pair<int, ARTIFACT_MAP_INFO>(Info.iID, Info));	// dump: std::map insert, the first ID wins
	}

	for (pugi::xml_node item = main.child("ArtifactItem").child("Item"); item; item = item.next_sibling("Item"))
	{
		ARTIFACT_ITEM_INFO Info;

		Info.iItemCode = ITEMGET(item.attribute("Cat").as_int(0), item.attribute("Index").as_int(0));
		Info.iMapID = item.attribute("MapID").as_int(0);
		Info.iType = item.attribute("Type").as_int(0);
		Info.iRate = item.attribute("Rate").as_int(0);

		this->m_mapItem.insert(std::pair<int, ARTIFACT_ITEM_INFO>(Info.iItemCode, Info));	// dump: std::map insert, the first item wins
	}

	for (pugi::xml_node select = main.child("OptionSelect").child("Select"); select; select = select.next_sibling("Select"))
	{
		ARTIFACT_OPTION_SELECT Select;

		Select.iMapID = select.attribute("MapID").as_int(0);
		Select.iType = select.attribute("ArtifactType").as_int(0);
		Select.btOptionSet[0] = select.attribute("OptionSetID1").as_int(0);
		Select.btOptionSet[1] = select.attribute("OptionSetID2").as_int(0);
		Select.btOptionSet[2] = select.attribute("OptionSetID3").as_int(0);
		Select.iRate = select.attribute("Rate").as_int(0);

		this->m_vtSelect.push_back(Select);
	}

	for (int i = 0; i < 2; i++)
	{
		pugi::xml_node section = main.child(i == 0 ? "EnhancementMix" : "GradeUpgradeMix");

		if (i == 1)
		{
			this->m_bGradeUpgradeEnable = section.attribute("Enable").as_bool(false);	// dump: as_bool (1406EA4F0)
		}

		for (pugi::xml_node mix = section.first_child(); mix; mix = mix.next_sibling())
		{
			ARTIFACT_UPGRADE_MIX Mix;

			Mix.iReq = mix.attribute(i == 0 ? "ReqLevel" : "ReqGrade").as_int(-1);
			Mix.iMapID = mix.attribute("MapID").as_int(0);
			Mix.iSuccessRate = mix.attribute("SuccessRate").as_int(0);
			Mix.iReqMoney = mix.attribute("ReqMoney").as_int(0);

			for (int n = 0; n < 3; n++)
			{
				char szCat[16], szIndex[16], szCount[16];

				sprintf(szCat, "ItemCat%d", n + 1);
				sprintf(szIndex, "ItemIndex%d", n + 1);
				sprintf(szCount, "ItemCount%d", n + 1);

				int iCat = mix.attribute(szCat).as_int(-1);
				int iIndex = mix.attribute(szIndex).as_int(-1);

				Mix.iItemCode[n] = (iCat < 0 || iIndex < 0) ? -1 : ITEMGET(iCat, iIndex);
				Mix.iItemCount[n] = mix.attribute(szCount).as_int(0);
			}

			(i == 0 ? this->m_vtEnhance : this->m_vtGrade).push_back(Mix);
		}
	}
}

// Items\Artifacts\ArtifactOption.xml OptionBaseValue
void CArtifactSystem::LoadOption(LPSTR szFile)
{
	this->m_vtOptionSet.clear();

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("[Artifact System] %s file load fail [%s]", szFile, res.description());
		return;
	}

	for (pugi::xml_node set = file.child("ArtifactSystem").child("OptionBaseValue").child("OptionSet"); set; set = set.next_sibling("OptionSet"))
	{
		ARTIFACT_OPTION_SET Set;

		Set.iIndex = (BYTE)set.attribute("Index").as_int(0);
		Set.iOptionType = (BYTE)set.attribute("OptionType").as_int(0);

		for (int i = 0; i < ARTIFACT_MAX_OPTION_GRADE; i++)
		{
			char szValue[16], szRate[16];

			sprintf(szValue, "Value%d", i + 1);
			sprintf(szRate, "Rate%d", i + 1);

			int iValue = set.attribute(szValue).as_int(0);

			if (iValue > 255)	// dump 14029F0C0: the value becomes 0xFF and the set index is logged in red
			{
				iValue = -1;
				g_Log.AddC(TColor::Red, "[Artifact System] Option Index %d value set out of bound, max 255", Set.iIndex);
			}

			Set.btValue[i] = (BYTE)iValue;
			Set.iRate[i] = set.attribute(szRate).as_int(0);
		}

		Set.iFormulaID = set.attribute("FormulaID").as_int(0);

		this->m_vtOptionSet.push_back(Set);
	}
}

ARTIFACT_MAP_INFO * CArtifactSystem::GetMap(int iMapID)
{
	std::map<int, ARTIFACT_MAP_INFO>::iterator It = this->m_mapMap.find(iMapID);

	return (It == this->m_mapMap.end()) ? NULL : &It->second;
}

ARTIFACT_ITEM_INFO * CArtifactSystem::GetItemInfo(int iItemCode)
{
	std::map<int, ARTIFACT_ITEM_INFO>::iterator It = this->m_mapItem.find(iItemCode);

	return (It == this->m_mapItem.end()) ? NULL : &It->second;
}

// dump 1402A27C0
int CArtifactSystem::GetItemCode(int iMapID, int iType)
{
	for (std::map<int, ARTIFACT_ITEM_INFO>::iterator It = this->m_mapItem.begin(); It != this->m_mapItem.end(); It++)
	{
		if (It->second.iMapID == iMapID && It->second.iType == iType)
		{
			return It->first;
		}
	}

	return -1;
}

ARTIFACT_OPTION_SET * CArtifactSystem::GetOptionSet(int iIndex)
{
	for (std::vector<ARTIFACT_OPTION_SET>::iterator It = this->m_vtOptionSet.begin(); It != this->m_vtOptionSet.end(); It++)
	{
		if (It->iIndex == iIndex)
		{
			return &(*It);
		}
	}

	return NULL;
}

// dump 1402A2EA0: artifact map of a fragment (ArtifactMap FragmentCat / FragmentIndex), -1 = none
int CArtifactSystem::GetFragmentMapID(int iItemCode)
{
	for (std::map<int, ARTIFACT_MAP_INFO>::iterator It = this->m_mapMap.begin(); It != this->m_mapMap.end(); It++)
	{
		if (It->second.iFragmentCode == iItemCode)
		{
			return It->second.iID;
		}
	}

	return -1;
}

// dump 1402A28E0: ArtifactItemMix result, an ArtifactItem of any map by its Rate, -1 = none
int CArtifactSystem::GetMixResultItem()
{
	TRandomPoolMgr Pool;

	Pool.InitPool();

	for (std::map<int, ARTIFACT_ITEM_INFO>::iterator It = this->m_mapItem.begin(); It != this->m_mapItem.end(); It++)
	{
		Pool.AddValue(It->first, It->second.iRate);
	}

	int iItemCode = Pool.GetRandomValue(eRANDOMPOOL_BY_WEIGHT);

	return (iItemCode == 0) ? -1 : iItemCode;
}

// dump 1402A2E60: ItemKindA 28
bool CArtifactSystem::IsArtifactItem(int iItemCode)
{
	if (iItemCode < 0 || iItemCode >= MAX_ITEMS)
	{
		return false;
	}

	return ItemAttribute[iItemCode].ItemKindA == ARTIFACT_KIND_A;
}

// dump 1402A2CB0
BYTE CArtifactSystem::RollOptionValue(int iSet)
{
	ARTIFACT_OPTION_SET * lpSet = this->GetOptionSet(iSet);

	if (lpSet == NULL)
	{
		return 0;
	}

	int iRoll = GetLargeRand() % 1000000 + 1;
	int iSum = 0;

	for (int i = 0; i < ARTIFACT_MAX_OPTION_GRADE; i++)
	{
		iSum += lpSet->iRate[i];

		if (iRoll <= iSum)
		{
			return lpSet->btValue[i];
		}
	}

	return 0;
}

// dump 1402A2E10: 1-based grade of a value, 0 = not found
int CArtifactSystem::GetOptionGrade(int iSet, BYTE btValue)
{
	ARTIFACT_OPTION_SET * lpSet = this->GetOptionSet(iSet);

	if (lpSet == NULL)
	{
		return 0;
	}

	for (int i = 0; i < ARTIFACT_MAX_OPTION_GRADE; i++)
	{
		if (lpSet->btValue[i] == btValue)
		{
			return i + 1;
		}
	}

	return 0;
}

// dump 1402A29B0 / 1402A2BD0: options of a new artifact by OptionSelect of its type
void CArtifactSystem::RollItemOption(int iItemCode, LPBYTE lpSocketOption, BYTE & btBonusOption)
{
	ARTIFACT_ITEM_INFO * lpInfo = this->GetItemInfo(iItemCode);

	memset(lpSocketOption, 0xFF, 5);
	btBonusOption = 0xFF;

	if (lpInfo == NULL)
	{
		return;
	}

	int iRoll = GetLargeRand() % 1000000 + 1;
	int iSum = 0;

	for (std::vector<ARTIFACT_OPTION_SELECT>::iterator It = this->m_vtSelect.begin(); It != this->m_vtSelect.end(); It++)
	{
		if (It->iType != lpInfo->iType)
		{
			continue;
		}

		iSum += It->iRate;

		if (iRoll > iSum)
		{
			continue;
		}

		BYTE * lpValue[3] = { &lpSocketOption[1], &lpSocketOption[3], &btBonusOption };

		for (int i = 0; i < 3; i++)
		{
			if (It->btOptionSet[i] != 0)
			{
				lpSocketOption[i * 2] = It->btOptionSet[i];
				*lpValue[i] = this->RollOptionValue(It->btOptionSet[i]);
			}
		}

		return;
	}
}

// dump 1402A29B0: Exc tokens of a script artifact (shops, bags, RuudStore, StarterInventory): -2 random set by OptionSelect,
// else X;Y pairs (option type, value index 1..10). An option already on the item is skipped, the third one goes to the bonus byte.
void CArtifactSystem::MakeScriptOption(int iItemCode, const int * lpTokens, int iTokenCount, LPBYTE lpSocketOption, BYTE & btBonusOption)
{
	if (this->GetItemInfo(iItemCode) == NULL || iTokenCount <= 0 || lpTokens[0] == -1)
	{
		return;
	}

	if (lpTokens[0] == -2)
	{
		this->RollItemOption(iItemCode, lpSocketOption, btBonusOption);
		return;
	}

	for (int i = 0; i < 3 && i * 2 + 1 < iTokenCount; i++)
	{
		ARTIFACT_OPTION_SET * lpSet = (lpTokens[i * 2] >= 0) ? this->GetOptionSet(lpTokens[i * 2]) : NULL;

		if (lpSet == NULL)
		{
			continue;
		}

		BYTE btOption = lpTokens[i * 2];
		BYTE btValueIdx = (BYTE)(lpTokens[i * 2 + 1] - 1);

		if (btValueIdx >= ARTIFACT_MAX_OPTION_GRADE)
		{
			btValueIdx = ARTIFACT_MAX_OPTION_GRADE - 1;
		}

		if (lpSocketOption[0] == btOption || lpSocketOption[2] == btOption || lpSocketOption[4] == btOption)
		{
			continue;
		}

		BYTE btValue = lpSet->btValue[btValueIdx];

		if (lpSocketOption[0] == 0xFF)
		{
			lpSocketOption[0] = btOption;
			lpSocketOption[1] = btValue;
		}
		else if (lpSocketOption[2] == 0xFF)
		{
			lpSocketOption[2] = btOption;
			lpSocketOption[3] = btValue;
		}
		else if (lpSocketOption[4] == 0xFF)
		{
			lpSocketOption[4] = btOption;
			btBonusOption = btValue;
		}
	}
}

// dump 1402A4B70 + DGLoadArtifactInfo: cells outside the board are blocked with 0xFF
void CArtifactSystem::ClearPage(ARTIFACT_PAGE * lpPage)
{
	ARTIFACT_MAP_INFO * lpMap = this->GetMap(0);

	for (int i = 0; i < ARTIFACT_MAX_TYPE; i++)
	{
		memset(&lpPage->Slot[i], 0xFF, sizeof(lpPage->Slot[i]));
		lpPage->Slot[i].btFlag = 0;
		lpPage->Slot[i].i64Serial = 0;
	}

	for (int i = 0; i < ARTIFACT_BOARD_SIZE; i++)
	{
		lpPage->btBoard[i] = (lpMap != NULL && lpMap->btSlot[i] != 0) ? 0 : 0xFF;
	}
}

// dump 1402A32E0 / 1402A33C0 / 1402A34C0: the shape is anchored on its rightmost cell (first row on ties) and moved on the
// hexagonal grid to the position
bool CArtifactSystem::PlaceShape(ARTIFACT_MAP_INFO * lpMap, ARTIFACT_PAGE * lpPage, int iType, int iPos)
{
	if (lpMap == NULL || iType < 0 || iType >= ARTIFACT_MAX_TYPE || iPos < 0 || iPos >= ARTIFACT_BOARD_SIZE || lpMap->iShapeCount[iType] == 0 ||
		lpPage->Slot[iType].btPos != 0xFF)
	{
		return false;
	}

	BYTE * lpShape = lpMap->btShape[iType];
	int iAnchorRow = -1;
	int iAnchorCol = -1;

	for (int r = 0; r < ARTIFACT_BOARD_ROWS; r++)
	{
		for (int c = 0; c < ARTIFACT_BOARD_COLS; c++)
		{
			if (lpShape[r * ARTIFACT_BOARD_COLS + c] != 0 && c > iAnchorCol)
			{
				iAnchorCol = c;
				iAnchorRow = r;
			}
		}
	}

	if (iAnchorCol == -1)
	{
		return false;
	}

	int iPosX, iPosY, iAnchorX, iAnchorY;

	OffsetToAxial(iPos % 10, iPos / 10, iPosX, iPosY);
	OffsetToAxial(ARTIFACT_BOARD_ROWS - 1 - iAnchorRow, iAnchorCol, iAnchorX, iAnchorY);

	int iDX = iPosX - iAnchorX;
	int iDY = iPosY - iAnchorY;
	int iCells[ARTIFACT_BOARD_SIZE];
	int iCellCount = 0;

	for (int r = 0; r < ARTIFACT_BOARD_ROWS; r++)
	{
		for (int c = 0; c < ARTIFACT_BOARD_COLS; c++)
		{
			if (lpShape[r * ARTIFACT_BOARD_COLS + c] == 0)
			{
				continue;
			}

			int iX, iY, iRow, iCol;

			OffsetToAxial(ARTIFACT_BOARD_ROWS - 1 - r, c, iX, iY);
			AxialToOffset(iDX + iX, iDY + iY, iRow, iCol);

			if (iRow < 0 || iRow >= ARTIFACT_BOARD_ROWS || iCol < 0 || iCol >= ARTIFACT_BOARD_COLS)
			{
				return false;
			}

			int iCell = iCol + ARTIFACT_BOARD_COLS * (ARTIFACT_BOARD_ROWS - 1 - iRow);

			if (lpMap->btSlot[iCell] == 0 || lpPage->btBoard[iCell] != 0)
			{
				return false;
			}

			iCells[iCellCount++] = iCell;
		}
	}

	for (int i = 0; i < iCellCount; i++)
	{
		lpPage->btBoard[iCells[i]] = iType + 1;
	}

	lpPage->Slot[iType].btPos = iPos;
	return true;
}

// dump 1402A3620: removes the artifact covering the position
bool CArtifactSystem::RemoveShape(ARTIFACT_PAGE * lpPage, int iPos)
{
	if (iPos < 0 || iPos >= ARTIFACT_BOARD_SIZE)
	{
		return false;
	}

	BYTE btType = lpPage->btBoard[(iPos / 10) + ARTIFACT_BOARD_COLS * (ARTIFACT_BOARD_ROWS - 1 - iPos % 10)];

	if (btType == 0 || btType > ARTIFACT_MAX_TYPE)
	{
		return false;
	}

	for (int i = 0; i < ARTIFACT_BOARD_SIZE; i++)
	{
		if (lpPage->btBoard[i] == btType)
		{
			lpPage->btBoard[i] = 0;
		}
	}

	lpPage->Slot[btType - 1].btPos = 0xFF;
	return true;
}

// dump 1402A2F40: the placed shapes cover the whole board
bool CArtifactSystem::IsFullSet(LPOBJ lpObj)
{
	ARTIFACT_MAP_INFO * lpMap = this->GetMap(0);

	if (lpMap == NULL)
	{
		return false;
	}

	int iCount = 0;

	for (int i = 0; i < ARTIFACT_MAX_TYPE; i++)
	{
		if (lpObj->m_PlayerData->m_ArtifactPage.Slot[i].btType != 0xFF)
		{
			iCount += lpMap->iShapeCount[i];
		}
	}

	return iCount == lpMap->iSlotCount;
}

// S22 IGC.GameServer_R_dump.exe sub_14029FF10. An explicit load resets the existing persistence gate.
void CArtifactSystem::GDReqLoad(LPOBJ lpObj)
{
	if (lpObj == NULL || ObjectMaxRange(lpObj->m_Index) == FALSE || lpObj->Type != OBJ_USER || lpObj->Connected != PLAYER_PLAYING ||
		lpObj->m_PlayerData == NULL)
	{
		return;
	}

	lpObj->m_PlayerData->m_bArtifactLoaded = false;

	SDHP_REQ_ARTIFACT_LOAD pMsg{};

	this->ClearPage(&lpObj->m_PlayerData->m_ArtifactPage);

	PHeadSubSetB((LPBYTE)&pMsg, 0xC0, 0x00, sizeof(pMsg));
	pMsg.iIndex = lpObj->m_Index;
	memcpy(pMsg.szName, lpObj->Name, MAX_ACCOUNT_LEN);

	wsDataCli.DataSend((char *)&pMsg, sizeof(pMsg));
}

// S22 IGC.GameServer_R_dump.exe sub_14029FFA0. Local correction: validate identity/count before clearing and ignore duplicate completion.
void CArtifactSystem::DGAnsLoad(LPBYTE lpRecv)
{
	SDHP_ARTIFACT_LIST * lpMsg = (SDHP_ARTIFACT_LIST *)lpRecv;
	int iSize = MAKE_NUMBERW(lpMsg->h.sizeH, lpMsg->h.sizeL);
	int iBaseSize = sizeof(*lpMsg) - sizeof(lpMsg->Info);

	if (lpMsg->h.c != 0xC2 || iSize < iBaseSize || lpMsg->h.headcode != 0xC0 || lpMsg->h.subcode != 0x00)
	{
		return;
	}

	if (lpMsg->btCount > ARTIFACT_MAX_TYPE || lpMsg->btCount > (iSize - iBaseSize) / sizeof(SDHP_ARTIFACT_INFO) ||
		ObjectMaxRange(lpMsg->iIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpObj = &gObj[lpMsg->iIndex];
	int aIndex = lpObj->m_Index;

	if (lpObj->Type != OBJ_USER || lpObj->Connected != PLAYER_PLAYING || lpObj->m_PlayerData == NULL || lpObj->CloseCount >= 0 ||
		lpObj->m_bMapSvrMoveReq == true || lpObj->m_bMapSvrMoveQuit == true || lpObj->m_State == 32)
	{
		return;
	}

	if (strncmp(lpObj->Name, lpMsg->szName, MAX_ACCOUNT_LEN) != 0 || lpObj->m_PlayerData->m_bArtifactLoaded == true)
	{
		return;
	}

	ARTIFACT_PAGE * lpPage = &lpObj->m_PlayerData->m_ArtifactPage;
	ARTIFACT_MAP_INFO * lpMap = this->GetMap(0);

	if (lpMap == NULL)
	{
		return;
	}

	this->ClearPage(lpPage);

	for (int n = 0; n < lpMsg->btCount; n++)
	{
		SDHP_ARTIFACT_INFO * lpInfo = &lpMsg->Info[n];

		if (lpInfo->btPage != 0 || lpInfo->btType >= ARTIFACT_MAX_TYPE)
		{
			continue;
		}

		if (this->PlaceShape(lpMap, lpPage, lpInfo->btType, lpInfo->btPos) == true)
		{
			ARTIFACT_SLOT * lpSlot = &lpPage->Slot[lpInfo->btType];

			lpSlot->btType = lpInfo->btType;
			lpSlot->btLevel = lpInfo->btLevel;
			lpSlot->i64Serial = lpInfo->i64Serial;
			lpSlot->btFlag = lpInfo->btFlag;
			memcpy(lpSlot->btOption, lpInfo->btOption, sizeof(lpSlot->btOption));
		}
	}

	lpObj->m_PlayerData->m_bArtifactLoaded = true;

	this->GCSendInventory(aIndex);
	gObjCalCharacter.CalcCharacter(aIndex);

	g_Log.Add("[ArtifactSystem] (%d)[%s][%s] Data Received. Count: %d", aIndex, lpObj->AccountID, lpObj->Name, lpMsg->btCount);
}

// dump 14029FC70
void CArtifactSystem::GDReqSave(LPOBJ lpObj)
{
	if (lpObj->m_PlayerData->m_bArtifactLoaded == false)
	{
		return;
	}

	SDHP_ARTIFACT_LIST pMsg;
	ARTIFACT_PAGE * lpPage = &lpObj->m_PlayerData->m_ArtifactPage;
	int iCount = 0;

	memset(&pMsg, 0, sizeof(pMsg));
	pMsg.iIndex = lpObj->m_Index;
	memcpy(pMsg.szName, lpObj->Name, MAX_ACCOUNT_LEN);

	for (int i = 0; i < ARTIFACT_MAX_TYPE; i++)
	{
		ARTIFACT_SLOT * lpSlot = &lpPage->Slot[i];

		if (lpSlot->btType == 0xFF)
		{
			continue;
		}

		SDHP_ARTIFACT_INFO * lpInfo = &pMsg.Info[iCount++];

		lpInfo->btPos = lpSlot->btPos;
		lpInfo->i64Serial = lpSlot->i64Serial;
		lpInfo->btLevel = lpSlot->btLevel;
		lpInfo->btType = lpSlot->btType;
		memcpy(lpInfo->btOption, lpSlot->btOption, sizeof(lpInfo->btOption));
		lpInfo->btFlag = lpSlot->btFlag;
	}

	int iSize = sizeof(pMsg) - sizeof(pMsg.Info) + iCount * sizeof(SDHP_ARTIFACT_INFO);

	pMsg.btCount = iCount;
	PHeadSubSetW((LPBYTE)&pMsg, 0xC0, 0x01, iSize);

	wsDataCli.DataSend((char *)&pMsg, iSize);
}

// dump 14029FE40: the artifact left the board (by serial)
void CArtifactSystem::GDReqDelete(LPOBJ lpObj, int iType)
{
	SDHP_REQ_ARTIFACT_DELETE pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xC0, 0x02, sizeof(pMsg));
	memcpy(pMsg.szName, lpObj->Name, MAX_ACCOUNT_LEN);
	pMsg.btMode = 0;
	pMsg.i64Serial = lpObj->m_PlayerData->m_ArtifactPage.Slot[iType].i64Serial;
	pMsg.btPos = 0xFF;
	pMsg.btType = 0xFF;
	memset(pMsg.btOption, 0xFF, sizeof(pMsg.btOption));

	wsDataCli.DataSend((char *)&pMsg, sizeof(pMsg));
}

// dump GCSendArtifactInventory 14029FA40
void CArtifactSystem::GCSendInventory(int aIndex)
{
	PMSG_ARTIFACT_LIST pMsg;
	ARTIFACT_PAGE * lpPage = &gObj[aIndex].m_PlayerData->m_ArtifactPage;
	int iCount = 0;

	memset(&pMsg, 0, sizeof(pMsg));

	for (int i = 0; i < ARTIFACT_MAX_TYPE; i++)
	{
		ARTIFACT_SLOT * lpSlot = &lpPage->Slot[i];

		if (lpSlot->btType == 0xFF)
		{
			continue;
		}

		PMSG_ARTIFACT_LIST_ITEM * lpItem = &pMsg.Item[iCount++];

		lpItem->btPage = 0;
		lpItem->btType = lpSlot->btType + 1;
		lpItem->btPos = lpSlot->btPos;
		lpItem->btLevel = lpSlot->btLevel;
		memcpy(lpItem->btOption, lpSlot->btOption, sizeof(lpItem->btOption));
	}

	int iSize = sizeof(pMsg) - sizeof(pMsg.Item) + iCount * sizeof(PMSG_ARTIFACT_LIST_ITEM);

	pMsg.btCount = iCount;
	PHeadSubSetW((LPBYTE)&pMsg, S2C_ABILITY_CARD, 0xFD, iSize);

	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, iSize);
}

void CArtifactSystem::SendResult(int aIndex, BYTE btSub, BYTE btResult, BYTE btValue)
{
	PMSG_ARTIFACT_RESULT pMsg;

	PHeadSubSetB((LPBYTE)&pMsg, S2C_ABILITY_CARD, btSub, sizeof(pMsg));
	pMsg.btResult = btResult;
	pMsg.btValue = btValue;

	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// state checks of CGReqPlaceArtifact / CGReqMoveArtifact / CGReqMoveArtifactToInventory (text 521, 561)
bool CArtifactSystem::CanUse(LPOBJ lpObj, const char * szFunc)
{
	if (lpObj->Type != OBJ_USER || lpObj->m_PlayerData->m_bArtifactLoaded == false)
	{
		return false;
	}

	if (lpObj->m_PlayerData->m_bSecurityCheck == false)
	{
		GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID,521), lpObj->m_Index, 1);
		return false;
	}

	if (lpObj->m_bMapSvrMoveQuit == true || lpObj->m_bMapSvrMoveReq == true)
	{
		g_Log.Add("[%s] MapServerMove User. Can't Use. return!! [%s]", szFunc, lpObj->AccountID);
		return false;
	}

	if (lpObj->CloseType != -1 || lpObj->m_IfState.use == 1 || lpObj->m_PlayerData->m_bPStoreOpen == true ||
		lpObj->m_PlayerData->m_bIsMining == true)	// dump 1402A03B0 / 1402A08F0 / 1402A0DB0: not while mining
	{
		return false;
	}

	if (g_GremoryCase.IsWaitingItemReward(lpObj) == true)	// dump 1402A04D6 / 1402A09B5 / 1402A0E83: the caller sends the fail result
	{
		g_Log.Add("[GremoryCase][DebugLog][%s][%s] Waiting Item Reward(%s)", lpObj->AccountID, lpObj->Name, szFunc);
		GSProtocol.GCServerMsgStringSend(Lang.GetText(lpObj->m_iLangID,561), lpObj->m_Index, 1);
		return false;
	}

	if (g_PersonalStore.IsTransaction(lpObj) == true)
	{
		g_Log.Add("[PersonalStore][DebugLog][%s][%s] Waiting DB Transaction(%s)", lpObj->AccountID, lpObj->Name, szFunc);
		GSProtocol.GCServerMsgStringSend("Private Store transaction processing, please wait", lpObj->m_Index, 1);
		return false;
	}

	if (lpObj->pTransaction == 1)
	{
		g_Log.Add("[%s][%s] %s() Failed : Transaction == 1, IF_TYPE : %d", lpObj->AccountID, lpObj->Name, szFunc, lpObj->m_IfState.type);
		return false;
	}

	return true;
}

// dump CGReqPlaceArtifact 1402A03B0: the artifact item leaves the inventory for the board
void CArtifactSystem::CGReqPlace(PMSG_REQ_ARTIFACT_PLACE * lpMsg, int aIndex)
{
	if (ObjectMaxRange(aIndex) == FALSE || lpMsg->iInventoryPos < 0 || lpMsg->iInventoryPos >= MAIN_INVENTORY_SIZE ||
		lpMsg->btPos >= ARTIFACT_BOARD_SIZE)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (this->CanUse(lpObj, "CGReqPlaceArtifact") == false)
	{
		this->SendResult(aIndex, 0x04, 0, 0);
		return;
	}

	CItem * lpItem = &lpObj->pInventory[lpMsg->iInventoryPos];
	ARTIFACT_ITEM_INFO * lpInfo = (lpItem->IsItem() == TRUE) ? this->GetItemInfo(lpItem->m_Type) : NULL;
	ARTIFACT_MAP_INFO * lpMap = this->GetMap(0);
	ARTIFACT_PAGE * lpPage = &lpObj->m_PlayerData->m_ArtifactPage;

	if (lpInfo == NULL || lpMap == NULL || lpInfo->iMapID != 0 || lpInfo->iType < 1 || lpInfo->iType > ARTIFACT_MAX_TYPE ||
		lpObj->Level + lpObj->m_PlayerData->MasterLevel < ItemAttribute[lpItem->m_Type].RequireLevel)
	{
		this->SendResult(aIndex, 0x04, 0, 0);
		return;
	}

	int iType = lpInfo->iType - 1;

	if (lpPage->Slot[iType].btType != 0xFF || this->PlaceShape(lpMap, lpPage, iType, lpMsg->btPos) == false)
	{
		this->SendResult(aIndex, 0x04, 0, 0);
		return;
	}

	ARTIFACT_SLOT * lpSlot = &lpPage->Slot[iType];

	lpSlot->btType = iType;
	lpSlot->btLevel = lpItem->m_Level;
	lpSlot->i64Serial = lpItem->m_Number;
	lpSlot->btOption[0] = lpItem->m_SocketOption[0];
	lpSlot->btOption[1] = (lpItem->m_SocketOption[0] != 0xFF) ? lpItem->m_SocketOption[1] : 0;
	lpSlot->btOption[2] = lpItem->m_SocketOption[2];
	lpSlot->btOption[3] = (lpItem->m_SocketOption[2] != 0xFF) ? lpItem->m_SocketOption[3] : 0;
	lpSlot->btOption[4] = lpItem->m_SocketOption[4];
	lpSlot->btOption[5] = (lpItem->m_SocketOption[4] != 0xFF) ? lpItem->m_BonusSocketOption : 0;
	lpSlot->btFlag = lpItem->m_bRestricted == true ? 1 : 0;	// dump 1402A03B0: ItemRestriction.ini restricted item (RI)

	this->SendResult(aIndex, 0x04, 1, lpMsg->btPos);

	g_Log.Add("[ArtifactSystem][%s][%s] Place Artifact Type:%d Pos:%d Level:%d Serial:%I64d", lpObj->AccountID, lpObj->Name, iType + 1,
		lpMsg->btPos, lpSlot->btLevel, lpSlot->i64Serial);

	gObjInventoryDeleteItem(aIndex, lpMsg->iInventoryPos);
	GSProtocol.GCInventoryItemDeleteSend(aIndex, lpMsg->iInventoryPos, 1);
	gObjCalCharacter.CalcCharacter(aIndex);
	this->GDReqSave(lpObj);
}

// dump CGReqMoveArtifact 1402A08F0
void CArtifactSystem::CGReqMove(PMSG_REQ_ARTIFACT_MOVE * lpMsg, int aIndex)	// dump 1402A08F0
{
	if (ObjectMaxRange(aIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (this->CanUse(lpObj, "CGReqMoveArtifact") == false || lpMsg->btPage != 0 || lpMsg->btType < 1 || lpMsg->btType > ARTIFACT_MAX_TYPE ||
		lpMsg->btPos >= ARTIFACT_BOARD_SIZE)
	{
		this->SendResult(aIndex, 0x20, 0, 0);
		return;
	}

	int iItemCode = this->GetItemCode(0, lpMsg->btType);

	if (iItemCode == -1)
	{
		this->SendResult(aIndex, 0x20, 0, 0);
		return;
	}

	if (lpObj->Level + lpObj->m_PlayerData->MasterLevel < ItemAttribute[iItemCode].RequireLevel)
	{
		GSProtocol.GCServerMsgStringSend(Lang.GetText(gObj[aIndex].m_iLangID,821), aIndex, 1);
		this->SendResult(aIndex, 0x20, 0, 0);
		return;
	}

	ARTIFACT_MAP_INFO * lpMap = this->GetMap(0);
	ARTIFACT_PAGE * lpPage = &lpObj->m_PlayerData->m_ArtifactPage;
	int iType = lpMsg->btType - 1;
	ARTIFACT_SLOT * lpSlot = &lpPage->Slot[iType];

	if (lpMap == NULL || lpSlot->btType == 0xFF)
	{
		this->SendResult(aIndex, 0x20, 0, 0);
		return;
	}

	for (int i = 0; i < ARTIFACT_MAX_TYPE; i++)
	{
		if (lpPage->Slot[i].btPos == lpMsg->btPos)
		{
			this->SendResult(aIndex, 0x20, 0, 0);
			return;
		}
	}

	BYTE btOldPos = lpSlot->btPos;

	if (this->RemoveShape(lpPage, btOldPos) == false)
	{
		lpSlot->btPos = btOldPos;
		this->SendResult(aIndex, 0x20, 0, 0);
		return;
	}

	if (this->PlaceShape(lpMap, lpPage, iType, lpMsg->btPos) == false)
	{
		this->PlaceShape(lpMap, lpPage, iType, btOldPos);
		this->SendResult(aIndex, 0x20, 0, 0);
		return;
	}

	this->SendResult(aIndex, 0x20, 1, lpMsg->btPos);
	gObjCalCharacter.CalcCharacter(aIndex);
	this->GDReqSave(lpObj);
}

// dump CGReqMoveArtifactToInventory 1402A0DB0: the artifact goes back to the inventory as an item
void CArtifactSystem::CGReqMoveToInventory(PMSG_REQ_ARTIFACT_MOVE_TO_INVENTORY * lpMsg, int aIndex)	// dump 1402A0DB0
{
	if (ObjectMaxRange(aIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	int iInventoryPos = lpMsg->btInventoryPos;

	if (this->CanUse(lpObj, "CGReqMoveArtifactToInventory") == false || iInventoryPos >= MAIN_INVENTORY_SIZE ||
		lpObj->pInventory[iInventoryPos].IsItem() == TRUE || lpMsg->btPage != 0 || lpMsg->btType < 1 || lpMsg->btType > ARTIFACT_MAX_TYPE)
	{
		this->SendResult(aIndex, 0xA0, 0, 0);
		return;
	}

	int iItemCode = this->GetItemCode(0, lpMsg->btType);

	if (iItemCode == -1)
	{
		this->SendResult(aIndex, 0xA0, 0, 0);
		return;
	}

	if (lpObj->Level + lpObj->m_PlayerData->MasterLevel < ItemAttribute[iItemCode].RequireLevel)
	{
		GSProtocol.GCServerMsgStringSend(Lang.GetText(gObj[aIndex].m_iLangID,821), aIndex, 1);
		this->SendResult(aIndex, 0xA0, 0, 0);
		return;
	}

	ARTIFACT_PAGE * lpPage = &lpObj->m_PlayerData->m_ArtifactPage;
	int iType = lpMsg->btType - 1;
	ARTIFACT_SLOT * lpSlot = &lpPage->Slot[iType];

	BYTE btOldPos = lpSlot->btPos;

	if (lpSlot->btType != 0xFF && lpSlot->btFlag == 1 && g_ItemRestriction.IsEnable() == true && g_ItemRestriction.m_bAllowArtifactOut == false)	// dump 1402A1108
	{
		MsgOutput(aIndex, Lang.GetText(gObj[aIndex].m_iLangID,846));
		this->SendResult(aIndex, 0xA0, 0, 0);
		return;
	}

	if (lpSlot->btType == 0xFF || this->RemoveShape(lpPage, btOldPos) == false)
	{
		this->SendResult(aIndex, 0xA0, 0, 0);
		return;
	}

	CItem Item;
	BYTE SocketOption[5] = { lpSlot->btOption[0], lpSlot->btOption[1], lpSlot->btOption[2], lpSlot->btOption[3], lpSlot->btOption[4] };

	Item.m_Level = lpSlot->btLevel;
	Item.m_Durability = ItemGetDurability(iItemCode, lpSlot->btLevel, 0, 0);
	Item.Convert(iItemCode, 0, 0, 0, 0, 0, 0, SocketOption, lpSlot->btOption[5], 0, CURRENT_DB_VERSION);
	Item.m_Number = lpSlot->i64Serial;

	BYTE btPos = gObjInventoryInsertItemAtPos(aIndex, Item, iInventoryPos);	// dump 140676070

	if (btPos == 0xFF)
	{
		this->PlaceShape(this->GetMap(0), lpPage, iType, btOldPos);	// back on the board (the dump loses it)
		this->SendResult(aIndex, 0xA0, 0, 0);
		return;
	}

	GSProtocol.GCInventoryItemOneSend(aIndex, btPos);
	this->GDReqDelete(lpObj, iType);

	g_Log.Add("[ArtifactSystem][%s][%s] Artifact Type:%d to inventory Pos:%d Serial:%I64d", lpObj->AccountID, lpObj->Name, iType + 1, btPos,
		lpSlot->i64Serial);

	memset(lpSlot, 0xFF, sizeof(*lpSlot));
	lpSlot->btFlag = 0;
	lpSlot->i64Serial = 0;

	this->SendResult(aIndex, 0xA0, 1, btPos);
	gObjCalCharacter.CalcCharacter(aIndex);
}

// dump 1402A1460 / 1402A3060: every cell of the board is covered
void CArtifactSystem::CGReqFullSetOption(PMSG_REQ_ARTIFACT_FULL_SET * lpMsg, int aIndex)	// dump 1402A1460
{
	if (ObjectMaxRange(aIndex) == FALSE || gObj[aIndex].Type != OBJ_USER || lpMsg->btPage != 0)
	{
		return;
	}

	ARTIFACT_MAP_INFO * lpMap = this->GetMap(0);
	ARTIFACT_PAGE * lpPage = &gObj[aIndex].m_PlayerData->m_ArtifactPage;
	BYTE btFull = (lpMap != NULL) ? 1 : 0;

	for (int i = 0; i < ARTIFACT_BOARD_SIZE && btFull == 1; i++)
	{
		if (lpMap->btSlot[i] != 0 && lpPage->btBoard[i] == 0)
		{
			btFull = 0;
		}
	}

	this->SendResult(aIndex, 0x05, btFull, lpMsg->btPage);
}

// dump 1402A16C0 (level) / 1402A1FCF (grade), inline: the material at iMaterialPos is the mix item, then the items of that type in
// slots 0..203 are taken in order (their durability added, no other counter) until iCount is reached; returns the amount taken,
// lpSlots gets the slots taken (-1 = none)
int CArtifactSystem::CollectMaterial(LPOBJ lpObj, int iMaterialPos, int iItemCode, int iCount, int * lpSlots)
{
	for (int i = 0; i < MAIN_INVENTORY_SIZE; i++)
	{
		lpSlots[i] = -1;
	}

	if (iMaterialPos >= MAIN_INVENTORY_SIZE || lpObj->pInventory[iMaterialPos].IsItem() == FALSE || lpObj->pInventory[iMaterialPos].m_Type != iItemCode)
	{
		return 0;
	}

	int iTotal = 0;
	int iTaken = 0;

	for (int n = 0; n < MAIN_INVENTORY_SIZE; n++)
	{
		CItem * lpItem = &lpObj->pInventory[n];

		if (lpItem->IsItem() == TRUE && lpItem->m_Type == iItemCode)
		{
			iTotal = (int)((float)iTotal + lpItem->m_Durability);
			lpSlots[iTaken++] = n;

			if (iTotal >= iCount)
			{
				break;
			}
		}
	}

	return iTotal;
}

// dump 1402A1870 (level) / 1402A2200 (grade), after the roll on success or failure: the slots taken are deleted, what was taken
// over the count comes back as a new stack of ITEMGET(20,94) (the dump creates 10334 whatever the material is)
void CArtifactSystem::ConsumeMaterial(LPOBJ lpObj, int * lpSlots, int iExtra, const char * szSystem)
{
	for (int i = 0; i < MAIN_INVENTORY_SIZE; i++)
	{
		int iPos = lpSlots[i];

		if (iPos < 0 || iPos >= MAIN_INVENTORY_SIZE)
		{
			continue;
		}

		g_Log.Add("[%s] [%s][%s] Delete ItemName : %s, InventoryPos : %d, Serial : %I64d", szSystem, lpObj->AccountID, lpObj->Name,
			ItemAttribute[lpObj->pInventory[iPos].m_Type].Name, iPos, lpObj->pInventory[iPos].m_Number);
		gObjInventoryDeleteItem(lpObj->m_Index, iPos);
		GSProtocol.GCInventoryItemDeleteSend(lpObj->m_Index, iPos, 1);
	}

	if (iExtra <= 0)
	{
		return;
	}

	CItem Item;

	Item.m_Level = 0;
	Item.m_Durability = (float)iExtra;
	Item.Convert(ITEMGET(20,94), 0, 0, 0, 0, 0, 0, NULL, 0xFF, 0, CURRENT_DB_VERSION);

	BYTE btPos = gObjInventoryInsertItem(lpObj->m_Index, Item);

	if (btPos == 0xFF)
	{
		return;	// the dump sends slot 0xFF
	}

	GSProtocol.GCInventoryItemOneSend(lpObj->m_Index, btPos);
	g_Log.Add("[%s] [%s][%s] Refund ItemName : %s, InventoryPos : %d, Count : %d", szSystem, lpObj->AccountID, lpObj->Name,
		ItemAttribute[Item.m_Type].Name, btPos, iExtra);
}

// dump UpgradeArtifactItemLevelInventory 1402A1590: +1 level, -1 level on failure; 0 ok, 1 fail, 2 zen, 7 wrong
BYTE CArtifactSystem::UpgradeLevel(LPOBJ lpObj, int iItemPos, int iMaterialPos)
{
	if (iItemPos >= MAIN_INVENTORY_SIZE || iMaterialPos >= MAIN_INVENTORY_SIZE)
	{
		g_Log.Add("[UpgradeArtifactItemLevelInventory][%s][%s] UpgradeArtifactItemLevel Invalid Item Position", lpObj->AccountID, lpObj->Name);
		return 7;
	}

	CItem * lpItem = &lpObj->pInventory[iItemPos];

	if (lpItem->IsItem() == FALSE || this->IsArtifactItem(lpItem->m_Type) == false)
	{
		return 7;
	}

	ARTIFACT_UPGRADE_MIX * lpMix = NULL;

	for (std::vector<ARTIFACT_UPGRADE_MIX>::iterator It = this->m_vtEnhance.begin(); It != this->m_vtEnhance.end(); It++)
	{
		if (It->iReq == lpItem->m_Level)
		{
			lpMix = &(*It);
			break;
		}
	}

	if (lpMix == NULL)
	{
		return 7;
	}

	int iSlots[MAIN_INVENTORY_SIZE];
	int iTaken = this->CollectMaterial(lpObj, iMaterialPos, lpMix->iItemCode[0], lpMix->iItemCount[0], iSlots);

	if (iTaken < lpMix->iItemCount[0])
	{
		return 7;
	}

	int iTax = (int)((__int64)lpMix->iReqMoney * g_CastleSiegeSync.GetTaxRateChaos(lpObj->m_Index) / 100);
	int iMoney = lpMix->iReqMoney + ((iTax > 0) ? iTax : 0);

	if (lpObj->m_PlayerData->Money < iMoney)
	{
		return 2;
	}

	g_Log.Add("[UpgradeArtifactItemLevel][%s][%s] UpgradeArtifactItemLevel Start", lpObj->AccountID, lpObj->Name);
	g_MixSystem.LogChaosItem(lpObj, "UpgradeArtifactItemLevelInventory");	// dump 1402A180F

	lpObj->m_PlayerData->Money -= iMoney;
	g_CastleSiegeSync.AddTributeMoney((iTax > 0) ? iTax : 0);
	GSProtocol.GCMoneySend(lpObj->m_Index, lpObj->m_PlayerData->Money);
	this->ConsumeMaterial(lpObj, iSlots, iTaken - lpMix->iItemCount[0], "UpgradeArtifactItemLevel");

	bool bSuccess = (int)(GetLargeRand() % 1000000) < lpMix->iSuccessRate;

	if (bSuccess == true)
	{
		lpItem->m_Level = (lpItem->m_Level + 1 >= ARTIFACT_MAX_LEVEL) ? ARTIFACT_MAX_LEVEL : lpItem->m_Level + 1;
	}
	else
	{
		lpItem->m_Level = (lpItem->m_Level > 0) ? lpItem->m_Level - 1 : 0;
	}

	GSProtocol.GCInventoryItemOneSend(lpObj->m_Index, iItemPos);
	g_Log.Add("[UpgradeArtifactItemLevel][%s][%s] UpgradeArtifactItemLevel %s Level:%d Serial:%I64d", lpObj->AccountID, lpObj->Name,
		bSuccess ? "Success" : "Failed", lpItem->m_Level, lpItem->m_Number);

	return bSuccess ? 0 : 1;
}

// dump UpgradeArtifactItemGradeInventory 1402A1D30: two artifacts with the same options, the options of the first one go to the
// next grade of their sets (ArtifactOption.xml ValueX), the second one is consumed; 0 ok, 1 fail, 2 zen, 7 wrong
BYTE CArtifactSystem::UpgradeGrade(LPOBJ lpObj, int iItemPos, int iSourcePos, int iMaterialPos)
{
	if (iItemPos >= MAIN_INVENTORY_SIZE || iSourcePos >= MAIN_INVENTORY_SIZE || iMaterialPos >= MAIN_INVENTORY_SIZE || iItemPos == iSourcePos)
	{
		g_Log.Add("[UpgradeArtifactItemGradeInventory][%s][%s] UpgradeArtifactItemGradeInventory Invalid Item Position", lpObj->AccountID,
			lpObj->Name);
		return 7;
	}

	CItem * lpItem = &lpObj->pInventory[iItemPos];
	CItem * lpSource = &lpObj->pInventory[iSourcePos];

	if (this->m_bGradeUpgradeEnable == false || lpItem->IsItem() == FALSE || lpSource->IsItem() == FALSE || this->IsArtifactItem(lpItem->m_Type) == false ||
		lpItem->m_Type != lpSource->m_Type)
	{
		return 7;
	}

	BYTE btItem[6] = { lpItem->m_SocketOption[0], lpItem->m_SocketOption[1], lpItem->m_SocketOption[2], lpItem->m_SocketOption[3],
		lpItem->m_SocketOption[4], lpItem->m_BonusSocketOption };
	BYTE btSource[6] = { lpSource->m_SocketOption[0], lpSource->m_SocketOption[1], lpSource->m_SocketOption[2], lpSource->m_SocketOption[3],
		lpSource->m_SocketOption[4], lpSource->m_BonusSocketOption };

	if (memcmp(btItem, btSource, sizeof(btItem)) != 0)
	{
		return 7;
	}

	int iGrade = this->GetOptionGrade(btItem[0], btItem[1]);
	ARTIFACT_UPGRADE_MIX * lpMix = NULL;

	for (std::vector<ARTIFACT_UPGRADE_MIX>::iterator It = this->m_vtGrade.begin(); It != this->m_vtGrade.end(); It++)
	{
		if (It->iReq == iGrade)
		{
			lpMix = &(*It);
			break;
		}
	}

	if (lpMix == NULL)
	{
		return 7;
	}

	int iSlots[MAIN_INVENTORY_SIZE];
	int iTaken = this->CollectMaterial(lpObj, iMaterialPos, lpMix->iItemCode[0], lpMix->iItemCount[0], iSlots);

	if (iTaken < lpMix->iItemCount[0])
	{
		return 7;
	}

	int iTax = (int)((__int64)lpMix->iReqMoney * g_CastleSiegeSync.GetTaxRateChaos(lpObj->m_Index) / 100);
	int iMoney = lpMix->iReqMoney + ((iTax > 0) ? iTax : 0);

	if (lpObj->m_PlayerData->Money < iMoney)
	{
		return 2;
	}

	g_Log.Add("[UpgradeArtifactItemGrade][%s][%s] UpgradeArtifactItemGrade Start", lpObj->AccountID, lpObj->Name);
	g_MixSystem.LogChaosItem(lpObj, "UpgradeArtifactItemGradeInventory");	// dump 1402A2107

	lpObj->m_PlayerData->Money -= iMoney;
	g_CastleSiegeSync.AddTributeMoney((iTax > 0) ? iTax : 0);
	GSProtocol.GCMoneySend(lpObj->m_Index, lpObj->m_PlayerData->Money);

	g_Log.Add("[UpgradeArtifactItemGrade] [%s][%s] Delete InventoryPos : %d, Serial : %I64d", lpObj->AccountID, lpObj->Name, iSourcePos,
		lpSource->m_Number);
	gObjInventoryDeleteItem(lpObj->m_Index, iSourcePos);
	GSProtocol.GCInventoryItemDeleteSend(lpObj->m_Index, iSourcePos, 1);
	this->ConsumeMaterial(lpObj, iSlots, iTaken - lpMix->iItemCount[0], "UpgradeArtifactItemGrade");

	if ((int)(GetLargeRand() % 1000000) >= lpMix->iSuccessRate)
	{
		g_Log.Add("[UpgradeArtifactItemGrade][%s][%s] UpgradeArtifactItemGrade Failed", lpObj->AccountID, lpObj->Name);
		return 1;
	}

	BYTE * lpValue[3] = { &lpItem->m_SocketOption[1], &lpItem->m_SocketOption[3], &lpItem->m_BonusSocketOption };

	for (int i = 0; i < 3; i++)
	{
		BYTE btSet = lpItem->m_SocketOption[i * 2];
		ARTIFACT_OPTION_SET * lpSet = (btSet != 0xFF) ? this->GetOptionSet(btSet) : NULL;

		if (lpSet == NULL)
		{
			continue;
		}

		int iNext = this->GetOptionGrade(btSet, *lpValue[i]);

		if (iNext >= ARTIFACT_MAX_OPTION_GRADE)
		{
			iNext = ARTIFACT_MAX_OPTION_GRADE - 1;
		}

		*lpValue[i] = lpSet->btValue[iNext];
	}

	GSProtocol.GCInventoryItemOneSend(lpObj->m_Index, iItemPos);
	g_Log.Add("[UpgradeArtifactItemGrade][%s][%s] UpgradeArtifactItemGrade Success Serial:%I64d", lpObj->AccountID, lpObj->Name, lpItem->m_Number);
	return 0;
}

// dump 1402A14D0: C1 71:17 result
void CArtifactSystem::CGReqUpgradeLevel(PMSG_REQ_ARTIFACT_LEVEL * lpMsg, int aIndex)	// dump 1402A14D0
{
	if (ObjectMaxRange(aIndex) == FALSE || gObj[aIndex].Type != OBJ_USER || gObj[aIndex].ChaosLock == TRUE)
	{
		return;
	}

	gObj[aIndex].bIsChaosMixCompleted = true;	// dump 1402A14D0
	gObj[aIndex].ChaosLock = TRUE;
	BYTE btResult = this->UpgradeLevel(&gObj[aIndex], lpMsg->btItemPos, lpMsg->btMaterialPos);
	gObj[aIndex].ChaosLock = FALSE;

	this->SendResult(aIndex, 0x17, 0, btResult);
}

// dump 1402A1530: C1 71:14 result
void CArtifactSystem::CGReqUpgradeGrade(PMSG_REQ_ARTIFACT_GRADE * lpMsg, int aIndex)	// dump 1402A1530
{
	if (ObjectMaxRange(aIndex) == FALSE || gObj[aIndex].Type != OBJ_USER || gObj[aIndex].ChaosLock == TRUE)
	{
		return;
	}

	gObj[aIndex].bIsChaosMixCompleted = true;	// dump 1402A1530
	gObj[aIndex].ChaosLock = TRUE;
	BYTE btResult = this->UpgradeGrade(&gObj[aIndex], lpMsg->btItemPos, lpMsg->btSourcePos, lpMsg->btMaterialPos);
	gObj[aIndex].ChaosLock = FALSE;

	this->SendResult(aIndex, 0x14, 0, btResult);
}

// dump 1402A3A90 (ArtifactOption.xml OptionsList Type)
void CArtifactSystem::ApplyOption(LPOBJ lpObj, int iOptionType, int iValue, int iPhase)
{
	if (iPhase == ARTIFACT_CALC_ELEMENT)
	{
		switch (iOptionType)
		{
			case 18: lpObj->m_iPentagramDefense += iValue; break;	// elemental defense
			case 19: lpObj->m_iPentagramAttackMin += iValue; lpObj->m_iPentagramAttackMax += iValue; break;	// elemental attack
			case 20: lpObj->m_iPentagramDefenseRating += iValue; break;	// elemental defense success rate
			case 21: lpObj->m_iPentagramAttackRating += iValue; break;	// elemental attack success rate
		}

		return;
	}

	if (iPhase == ARTIFACT_CALC_STAT)
	{
		switch (iOptionType)
		{
			case 5: lpObj->AddStrength += iValue; break;
			case 6: lpObj->AddDexterity += iValue; break;
			case 7: lpObj->AddVitality += iValue; break;
			case 8: lpObj->AddEnergy += iValue; break;
			case 9: lpObj->AddLeadership += iValue; break;
			case 28:	// all stats
				lpObj->AddStrength += iValue;
				lpObj->AddDexterity += iValue;
				lpObj->AddVitality += iValue;
				lpObj->AddEnergy += iValue;

				if (lpObj->Class == CLASS_DARKLORD)
				{
					lpObj->AddLeadership += iValue;
				}
				break;
		}

		return;
	}

	switch (iOptionType)
	{
		case 1: lpObj->m_Defense += iValue; break;
		case 2: lpObj->m_SuccessfulBlocking += iValue; break;
		case 3: lpObj->m_Defense += iValue; break;	// base armor (own field in S22, USER_DATA +42962)
		case 4: lpObj->DamageMinus += iValue; break;	// damage reduction
		// dump 1402A3CE3..1402A3E4F: the new maximum (0xFE) and the current value (0xFF) of life / shield and mana / AG go to the client
		case 10:
		case 13:
			if (iOptionType == 10)
			{
				lpObj->AddLife += iValue;
			}
			else
			{
				lpObj->iAddShield += iValue;
			}

			GSProtocol.GCReFillSend(lpObj->m_Index, (int)(lpObj->AddLife + lpObj->MaxLife), 0xFE, 0, lpObj->iMaxShield + lpObj->iAddShield);
			GSProtocol.GCReFillSend(lpObj->m_Index, (int)lpObj->Life, 0xFF, 0, lpObj->iShield);
			break;
		case 11:
		case 12:
			if (iOptionType == 11)
			{
				lpObj->AddMana += iValue;
			}
			else
			{
				lpObj->AddBP += iValue;
			}

			GSProtocol.GCManaSend(lpObj->m_Index, (int)(lpObj->AddMana + lpObj->MaxMana), 0xFE, 0, lpObj->MaxBP + lpObj->AddBP);
			GSProtocol.GCManaSend(lpObj->m_Index, (int)lpObj->Mana, 0xFF, 0, lpObj->BP);
			break;
		case 14: lpObj->m_PlayerData->SetOpAddExDamage += iValue; break;
		case 15: lpObj->m_PlayerData->SetOpAddCriticalDamage += iValue; break;
		case 16: lpObj->m_AttackSpeed += iValue; lpObj->m_MagicSpeed += iValue; break;
		case 17: lpObj->m_PlayerData->SetOpAddSkillAttack += iValue; break;
		case 22:	// max attack / wizardry
			lpObj->m_AttackDamageMaxLeft += iValue;
			lpObj->m_AttackDamageMaxRight += iValue;
			lpObj->m_MagicDamageMax += iValue;
			break;
		case 23:	// min attack / wizardry
			lpObj->m_AttackDamageMinLeft += iValue;
			lpObj->m_AttackDamageMinRight += iValue;
			lpObj->m_MagicDamageMin += iValue;
			break;
		case 24:	// attack / wizardry
			lpObj->m_AttackDamageMinLeft += iValue;
			lpObj->m_AttackDamageMinRight += iValue;
			lpObj->m_AttackDamageMaxLeft += iValue;
			lpObj->m_AttackDamageMaxRight += iValue;
			lpObj->m_MagicDamageMin += iValue;
			lpObj->m_MagicDamageMax += iValue;
			break;
		case 25: lpObj->m_CurseDamageMax += iValue; break;
		case 26: lpObj->m_CurseDamageMin += iValue; break;
		case 27: lpObj->m_CurseDamageMin += iValue; lpObj->m_CurseDamageMax += iValue; break;
	}
}

// dump 1402A3800: the 3 options of every placed artifact (value through FormulaData ArtifactOption with the artifact level) and
// the FullSetOptionIndex option of a full board
void CArtifactSystem::CalcArtifact(LPOBJ lpObj, int iPhase)
{
	if (lpObj->Type != OBJ_USER || lpObj->m_PlayerData->m_bArtifactLoaded == false)
	{
		return;
	}

	ARTIFACT_PAGE * lpPage = &lpObj->m_PlayerData->m_ArtifactPage;

	for (int i = 0; i < ARTIFACT_MAX_TYPE; i++)
	{
		ARTIFACT_SLOT * lpSlot = &lpPage->Slot[i];

		if (lpSlot->btType == 0xFF)
		{
			continue;
		}

		for (int n = 0; n < 3; n++)
		{
			ARTIFACT_OPTION_SET * lpSet = this->GetOptionSet(lpSlot->btOption[n * 2]);

			if (lpSet == NULL || lpSet->iOptionType < 1 || lpSet->iOptionType > 254)
			{
				continue;
			}

			int iValue = lpSlot->btOption[n * 2 + 1];

			if (lpSlot->btLevel != 0 && lpSet->iFormulaID >= 0)
			{
				double dArgs[4] = { (double)iValue, (double)lpSlot->btLevel, (double)iValue, (double)lpSlot->btLevel };
				double dValue = iValue;

				if (g_FormulaData.GetValue(FORMULA_TYPE_ARTIFACT_OPTION, lpSet->iFormulaID, dArgs, 4, dValue) == true)
				{
					iValue = (int)dValue;
				}
			}

			this->ApplyOption(lpObj, lpSet->iOptionType, iValue, iPhase);
		}
	}

	ARTIFACT_MAP_INFO * lpMap = this->GetMap(0);

	if (lpMap != NULL && this->IsFullSet(lpObj) == true)
	{
		ARTIFACT_OPTION_SET * lpSet = this->GetOptionSet(lpMap->iFullSetOptionIndex);

		if (lpSet != NULL)
		{
			this->ApplyOption(lpObj, lpSet->iOptionType, lpSet->btValue[0], iPhase);
		}
	}
}
