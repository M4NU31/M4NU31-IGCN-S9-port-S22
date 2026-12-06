#ifndef DYNAMICOPTIONSYSTEM_H
#define DYNAMICOPTIONSYSTEM_H

#include <map>
#include <string>
#include <vector>
#include "prodef.h"

#define MAX_DYNAMIC_OPTION_SLOT 5
#define MAX_DYNAMIC_OPTION_LEVEL 10
#define DYNAMIC_OPTION_DATA_SIZE 10

// CDynamicOptionSystem::LoadFile, IGC.GameServer_R_dump.exe sub_1402D8690.
// These are configuration records, not native STL layouts or network records.
// Rate / Probability are kept as the integers in the XML: their scale has not
// been established by a generation/calculation consumer.
struct DYNAMIC_OPTION_JEWEL
{
	WORD wItemType;
	BYTE btOptionIndex;
	BYTE btMaxOptionLevel;
	int iRate;
	int iGetDisplay;	// XML attribute Getdisplay (lowercase d).
};

struct DYNAMIC_OPTION_ITEM
{
	int iCategory;
	int iIndex;
	BYTE btMinLevel;
	BYTE btExcellent;
	BYTE btOptionId[MAX_DYNAMIC_OPTION_SLOT];	// First five semicolon-separated Items/Item@ID values.
	BYTE btMaxArticle;
};

struct DYNAMIC_OPTION_ERRTEL
{
	WORD wItemType;
	BYTE btRank;
	BYTE btOptionNum;
	BYTE btLevel;
};

struct DYNAMIC_OPTION_PENTAGRAM
{
	WORD wItemType;
	BYTE btMinLevel;
	BYTE btMaxLevel;
	BYTE btErrtel;
	DYNAMIC_OPTION_ERRTEL Errtel[MAX_DYNAMIC_OPTION_SLOT];
};

struct DYNAMIC_OPTION_INFO
{
	BYTE btId;
	int iValue[MAX_DYNAMIC_OPTION_LEVEL];
	int iProbability[MAX_DYNAMIC_OPTION_LEVEL];
	std::string strName;
};

#pragma pack(push, 1)
// GS -> DLL, C4:FA:C0 (C2 after decryption). Count rows follow this 7-byte prefix.
struct PMSG_DYNAMIC_OPTION_LIST_SEND
{
	PWMSG_HEAD2 header;	// C4:FA:C0
	BYTE btCount;	// 0..239 inventory records.
	BYTE btUnused;	// Ignored by sub_10D2E100; native sender leaked a stack byte here.
};

struct PMSG_DYNAMIC_OPTION_ITEM_SEND
{
	BYTE btPosition;
	BYTE btOptionData[DYNAMIC_OPTION_DATA_SIZE];	// CItem+270..279 verbatim; no gameplay interpretation here.
	BYTE btUnused;	// Ignored by the DLL; native sender left it uninitialized.
	WORD wItemType;
};

// GS -> DLL, successful gObjInventoryMove result (0), sub_1405D9161.
struct PMSG_DYNAMIC_OPTION_MOVE_SEND
{
	PBMSG_HEAD2 header;	// C1:FA:C1
	BYTE btSourcePosition;
	BYTE btTargetPosition;
	BYTE btSourceWindow;	// Original PMSG_INVENTORYITEMMOVE.sFlag, not a result.
	BYTE btTargetWindow;	// Original PMSG_INVENTORYITEMMOVE.tFlag.
};
#pragma pack(pop)

class CDynamicOptionSystem
{
public:
	CDynamicOptionSystem();
	~CDynamicOptionSystem();

	void Clear();
	void LoadFile(const char* lpszFile);
	bool IsEnabled() const;
	void GCSendOptions(int aIndex);
	void GCSendItemMove(int aIndex, BYTE btSourcePosition, BYTE btTargetPosition, BYTE btSourceWindow, BYTE btTargetWindow);

private:
	bool m_bEnabled;
	bool m_bItemsEnabled;
	int m_iGetDisplay;
	std::map<int, DYNAMIC_OPTION_ITEM> m_Item;	// Sequential XML row number, not item type.
	std::vector<DYNAMIC_OPTION_JEWEL> m_Jewel;
	std::vector<DYNAMIC_OPTION_PENTAGRAM> m_Pentagram;
	std::vector<DYNAMIC_OPTION_INFO> m_Option;
};

extern CDynamicOptionSystem g_DynamicOptionSystem;

#endif
