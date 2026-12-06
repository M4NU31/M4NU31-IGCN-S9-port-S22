//////////////////////////////////////////////////////////////////////
// HuntingRecord.cpp
#include "stdafx.h"
#include "HuntingRecord.h"
#include "user.h"
#include "protocol.h"
#include "DSProtocol.h"
#include "TLog.h"
#include "winutil.h"
#include "GameMain.h"
#include "InstanceSystem.h"
#include "MasterLevelSkillTreeSystem.h"

CHuntingRecord g_HuntingRecord;

#pragma pack (1)
struct SDHP_HUNTING_RECORD_ENTRY	// 91 bytes, BC:10 answer and BC:11 (DataServer 140023DA0 / 1400241F0)
{
	BYTE btMapIndex;
	int iYear;
	BYTE btMonth;
	BYTE btDay;
	int iCurrentLevel;
	int iHuntingAccrueSecond;
	INT64 i64NormalAccrueDamage;
	INT64 i64PentagramAccrueDamage;
	int iHealAccrueValue;
	int iMonsterKillCount;
	INT64 i64AccrueExp;
	INT64 i64BaseExp;
	INT64 i64BonusExp;
	int iClass;
	int iMaxNormalDamage;
	int iMinNormalDamage;
	int iMaxPentagramDamage;
	int iMinPentagramDamage;
	int iGetNormalAccrueDamage;
	int iGetPentagramAccrueDamage;
};

struct SDHP_HUNTING_RECORD_TODAY	// C2 BC:14 answer, 112 bytes
{
	PWMSG_HEAD h;
	BYTE subcode;	// 4
	BYTE btPad5[3];
	int aIndex;	// 8
	BYTE btAccrue;	// C: 1 = history list
	BYTE btCount;	// D
	BYTE btMapIndex;	// E
	BYTE btPadF;
	int iYear;	// 10
	BYTE btMonth;	// 14
	BYTE btDay;	// 15
	BYTE btPad16[2];
	int iCurrentLevel;	// 18
	int iHuntingAccrueSecond;	// 1C
	INT64 i64NormalAccrueDamage;	// 20
	INT64 i64PentagramAccrueDamage;	// 28
	int iHealAccrueValue;	// 30
	int iMonsterKillCount;	// 34
	INT64 i64AccrueExp;	// 38
	INT64 i64BaseExp;	// 40
	INT64 i64BonusExp;	// 48
	int iClass;	// 50
	int iMaxNormalDamage;	// 54
	int iMinNormalDamage;	// 58
	int iMaxPentagramDamage;	// 5C
	int iMinPentagramDamage;	// 60
	int iGetNormalAccrueDamage;	// 64
	int iGetPentagramAccrueDamage;	// 68
	BYTE btPad6C[4];
};

struct PMSG_HUNTING_RECORD_INFO	// C1 C5:60, 67 bytes
{
	PBMSG_HEAD2 h;
	BYTE btResult;	// 4
	int iYear;	// 5
	BYTE btMonth;	// 9
	BYTE btDay;	// A
	int iCurrentLevel;	// B
	int iHuntingAccrueSecond;	// F
	INT64 i64NormalAccrueDamage;	// 13
	INT64 i64PentagramAccrueDamage;	// 1B
	int iHealAccrueValue;	// 23
	int iMonsterKillCount;	// 27
	UINT64 ui64AccrueExp;	// 2B, big endian
	UINT64 ui64BonusExp;	// 33, big endian
	UINT64 ui64BaseExp;	// 3B, big endian
};

struct PMSG_HUNTING_RECORD_CACHE	// C1 C5:63, 56 bytes
{
	PBMSG_HEAD2 h;
	int iHuntingAccrueSecond;	// 4
	INT64 i64NormalAccrueDamage;	// 8
	INT64 i64PentagramAccrueDamage;	// 10
	int iHealAccrueValue;	// 18
	int iMonsterKillCount;	// 1C
	UINT64 ui64AccrueExp;	// 20, big endian
	UINT64 ui64BonusExp;	// 28
	UINT64 ui64BaseExp;	// 30
};

struct PMSG_HUNTING_RECORD_ACCRUE	// C5:95 entry, 66 bytes
{
	int iMapIndex;
	int iYear;
	BYTE btMonth;
	BYTE btDay;
	int iCurrentLevel;
	int iHuntingAccrueSecond;
	INT64 i64NormalAccrueDamage;
	INT64 i64PentagramAccrueDamage;
	int iHealAccrueValue;
	int iMonsterKillCount;
	UINT64 ui64AccrueExp;	// big endian
	UINT64 ui64BonusExp;
	UINT64 ui64BaseExp;
};

struct PMSG_HUNTING_RECORD_ACCRUE_LIST	// C2 C5:95, PMSG_HUNTING_RECORD_ACCRUE entries follow (the days before today)
{
	PWMSG_HEAD2 h;
	BYTE btReserved;	// 5
	BYTE btCount;	// 6
	BYTE btUserOpen;	// 7
};

struct PMSG_HUNTING_RECORD_USER_OPEN	// C1 C5:00, 5 bytes
{
	PBMSG_HEAD2 h;
	BYTE btUserOpen;	// 4
};

struct PMSG_REQ_HUNTING_RECORD_WND_OPEN	// C1 61:74
{
	PBMSG_HEAD2 h;
	BYTE btMapIndex;	// 4
	int iTargetIndex;	// 5
};

struct PMSG_REQ_HUNTING_RECORD_USER_OPEN	// C1 61:03
{
	PBMSG_HEAD2 h;
	BYTE btUserOpen;	// 4: 0 not public, 1 public
};

struct PMSG_REQ_HUNTING_RECORD_USER_OPEN_GET	// C1 61:96
{
	PBMSG_HEAD2 h;
	int iUserIndex;	// 4
};

struct SDHP_REQ_HUNTING_RECORD_LOAD	// C1 BC:10, 36 bytes (DataServer 140023DA0, IGC_HuntingRecordLoad, up to 200 rows)
{
	PBMSG_HEAD2 h;
	char AccountID[MAX_ACCOUNT_LEN + 1];	// 4: owner of the record
	char Name[MAX_ACCOUNT_LEN + 1];	// 15
	BYTE btReserved[2];	// 26
	int aIndex;	// 28: requester
	BYTE btMapIndex;	// 32
	BYTE btLoadOnly;	// 33: copied to the answer, 1 = no packet to the client
	BYTE btAnother;	// 34: the record of another user
	BYTE btReserved3;	// 35
};

struct SDHP_ANS_HUNTING_RECORD_LOAD	// C2 BC:10, SDHP_HUNTING_RECORD_ENTRY entries follow
{
	PWMSG_HEAD2 h;
	BYTE btReserved;	// 5
	BYTE btCount;	// 6
	BYTE btMapIndex;	// 7
	BYTE btLoadOnly;	// 8
	BYTE btAnother;	// 9
	BYTE btReserved2[2];	// 10
	int aIndex;	// 12
};

struct SDHP_REQ_HUNTING_RECORD_SAVE	// C2 BC:11, SDHP_HUNTING_RECORD_ENTRY entries follow (today's records of the included maps; DataServer 1400241F0, IGC_HuntingRecordInfoSave per entry)
{
	PWMSG_HEAD2 h;
	BYTE btCount;	// 5
	char AccountID[MAX_ACCOUNT_LEN + 1];	// 6
	char Name[MAX_ACCOUNT_LEN + 1];	// 17
};

struct SDHP_REQ_HUNTING_RECORD_USER_OPEN_LOAD	// C1 BC:12, 32 bytes (DataServer 140024360, IGC_HuntingRecordInfoUserOpenLoad)
{
	PBMSG_HEAD2 h;
	char AccountID[MAX_ACCOUNT_LEN + 1];	// 4
	char Name[MAX_ACCOUNT_LEN + 1];	// 15
	BYTE btReserved[2];	// 26
	int aIndex;	// 28
};

struct SDHP_ANS_HUNTING_RECORD_USER_OPEN_LOAD	// C1 BC:12, 16 bytes (DataServer 140024360, sent only when the row exists)
{
	PBMSG_HEAD2 h;
	BYTE btResult;	// 4: 1
	BYTE btReserved[3];	// 5
	int aIndex;	// 8
	BYTE btUserOpen;	// 12
	BYTE btReserved2[3];	// 13
};

struct SDHP_REQ_HUNTING_RECORD_USER_OPEN_SAVE	// C1 BC:13, 36 bytes (DataServer 140024440, IGC_HuntingRecordInfoUserOpenSave)
{
	PBMSG_HEAD2 h;
	char AccountID[MAX_ACCOUNT_LEN + 1];	// 4
	char Name[MAX_ACCOUNT_LEN + 1];	// 15
	BYTE btReserved[2];	// 26
	int aIndex;	// 28
	BYTE btUserOpen;	// 32
	BYTE btReserved2[3];	// 33
};

struct SDHP_REQ_HUNTING_RECORD_TODAY	// C1 BC:14, 44 bytes (DataServer 140024480, IGC_HuntingRecordLoad_Current)
{
	PBMSG_HEAD2 h;
	char AccountID[MAX_ACCOUNT_LEN + 1];	// 4
	char Name[MAX_ACCOUNT_LEN + 1];	// 15
	BYTE btReserved[2];	// 26
	int aIndex;	// 28
	BYTE btMapIndex;	// 32
	BYTE btReserved2[3];	// 33
	int iYear;	// 36
	BYTE btMonth;	// 40
	BYTE btDay;	// 41
	BYTE btAccrue;	// 42: copied to the answer, 1 = history list
	BYTE btReserved3;	// 43
};
#pragma pack ()

static_assert(sizeof(PMSG_HUNTING_RECORD_ACCRUE_LIST) == 8, "PMSG_HUNTING_RECORD_ACCRUE_LIST");
static_assert(sizeof(SDHP_REQ_HUNTING_RECORD_LOAD) == 36, "SDHP_REQ_HUNTING_RECORD_LOAD");
static_assert(sizeof(SDHP_ANS_HUNTING_RECORD_LOAD) == 16, "SDHP_ANS_HUNTING_RECORD_LOAD");
static_assert(sizeof(SDHP_REQ_HUNTING_RECORD_SAVE) == 28, "SDHP_REQ_HUNTING_RECORD_SAVE");
static_assert(sizeof(SDHP_REQ_HUNTING_RECORD_USER_OPEN_LOAD) == 32, "SDHP_REQ_HUNTING_RECORD_USER_OPEN_LOAD");
static_assert(sizeof(SDHP_ANS_HUNTING_RECORD_USER_OPEN_LOAD) == 16, "SDHP_ANS_HUNTING_RECORD_USER_OPEN_LOAD");
static_assert(sizeof(SDHP_REQ_HUNTING_RECORD_USER_OPEN_SAVE) == 36, "SDHP_REQ_HUNTING_RECORD_USER_OPEN_SAVE");
static_assert(sizeof(SDHP_REQ_HUNTING_RECORD_TODAY) == 44, "SDHP_REQ_HUNTING_RECORD_TODAY");

static void HuntingRecordToday(int & iYear, BYTE & btMonth, BYTE & btDay)
{
	time_t tNow = time(NULL);
	struct tm * lpTime = localtime(&tNow);

	iYear = lpTime->tm_year + 1900;
	btMonth = lpTime->tm_mon + 1;
	btDay = lpTime->tm_mday;
}

static UINT64 HuntingRecordSwap(INT64 i64Value)
{
	return _byteswap_uint64((UINT64)i64Value);
}

template <class T> static void HuntingRecordFillUser(T * lpMsg, LPOBJ lpObj)
{
	memcpy(lpMsg->AccountID, lpObj->AccountID, MAX_ACCOUNT_LEN + 1);
	memcpy(lpMsg->Name, lpObj->Name, MAX_ACCOUNT_LEN + 1);
}

static bool HuntingRecordIsPlaying(int aIndex)
{
	return ObjectMaxRange(aIndex) == true && gObjIsConnected(aIndex) == TRUE && gObj[aIndex].Type == OBJ_USER;
}

CHuntingRecord::CHuntingRecord()
{
	this->m_bEnable = false;

	for (int i = 0; i < MAX_HUNTING_RECORD_MAP; i++)
	{
		this->m_iMapList[i] = -1;
	}

	for (int i = 0; i < MAX_HUNTING_RECORD_EXCEPT_MONSTER; i++)
	{
		this->m_iExceptMonsterList[i] = -1;
	}
}

CHuntingRecord::~CHuntingRecord()
{
}

bool CHuntingRecord::Load(LPSTR szFile)
{
	this->m_bEnable = false;

	for (int i = 0; i < MAX_HUNTING_RECORD_MAP; i++)
	{
		this->m_iMapList[i] = -1;
	}

	for (int i = 0; i < MAX_HUNTING_RECORD_EXCEPT_MONSTER; i++)
	{
		this->m_iExceptMonsterList[i] = -1;
	}

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("[HuntingRecord] HuntingRecord Script file Load failed. (%s) (%s)", szFile, res.description());
		return false;
	}

	pugi::xml_node main = file.child("HuntingRecord");

	if (main.attribute("Enable").as_bool(false) == false)
	{
		return false;
	}

	int iCount = 0;

	for (pugi::xml_node map = main.child("MapIncluded").child("Map"); map && iCount < MAX_HUNTING_RECORD_MAP; map = map.next_sibling())
	{
		this->m_iMapList[iCount++] = map.attribute("Index").as_int(0);
	}

	iCount = 0;

	for (pugi::xml_node monster = main.child("MonstersExcluded").child("Monster"); monster && iCount < MAX_HUNTING_RECORD_EXCEPT_MONSTER; monster = monster.next_sibling())
	{
		this->m_iExceptMonsterList[iCount++] = monster.attribute("Index").as_int(0);
	}

	this->m_bEnable = true;
	return true;
}

bool CHuntingRecord::IsRecordMap(int iMapNumber)
{
	for (int i = 0; i < MAX_HUNTING_RECORD_MAP; i++)
	{
		if (this->m_iMapList[i] == iMapNumber)
		{
			return true;
		}
	}

	return false;
}

bool CHuntingRecord::IsExceptMonster(int iClass)
{
	for (int i = 0; i < MAX_HUNTING_RECORD_EXCEPT_MONSTER; i++)
	{
		if (this->m_iExceptMonsterList[i] == iClass)
		{
			return true;
		}
	}

	return false;
}

// the instance server (ServerType 5, but the Quest Zone Entrance 114) records the base map of the instance:
// Labyrinth (S22 maps 5000..5999) 115, 4th quest (6000..6999) and 5th quest (11000..11999) 121, any other map -1
int CHuntingRecord::GetRecordMapNumber(LPOBJ lpObj)
{
	int iMapNumber = lpObj->MapNumber;

	if (IsInstanceSystemServer() == FALSE || iMapNumber == MAP_INDEX_QUEST_ZONE_ENTRANCE)
	{
		return iMapNumber;
	}

	if (IS_INSTANCE_MAP(iMapNumber) && g_InstanceSystemMgr != NULL)
	{
		InstanceObject * lpInstance = g_InstanceSystemMgr->GetInstanceObject(iMapNumber - INSTANCE_MAP_BASE);

		if (lpInstance != NULL)
		{
			switch (lpInstance->GetContentsType())
			{
				case EN_INSTANCE_CONTENTS_TYPE_LABYRINTH:
					return MAP_INDEX_LABYRINTH_OF_DIMENSIONS;
				case EN_INSTANCE_CONTENTS_TYPE_4TH_QUEST:
				case EN_INSTANCE_CONTENTS_TYPE_5TH_QUEST:
					return MAP_INDEX_4TH_QUEST;
			}
		}
	}

	return -1;
}

// today's record of the current map; a new one restarts the session timer and the session record
HUNTING_RECORD_DATA * CHuntingRecord::GetTodayRecord(LPOBJ lpObj, bool bCreate)
{
	int iYear;
	BYTE btMonth, btDay;
	HuntingRecordToday(iYear, btMonth, btDay);

	HUNTING_RECORD_DATA * lpRecord = lpObj->m_PlayerData->m_HuntingRecordData;
	int iMapNumber = this->GetRecordMapNumber(lpObj);

	for (int i = 0; i < MAX_HUNTING_RECORD_DATA; i++)
	{
		if (lpRecord[i].iMapIndex == iMapNumber && lpRecord[i].iYear == iYear && lpRecord[i].btMonth == btMonth && lpRecord[i].btDay == btDay)
		{
			return &lpRecord[i];
		}
	}

	if (bCreate == false)
	{
		return NULL;
	}

	HUNTING_RECORD_DATA * lpNew = NULL;

	for (int i = 0; i < MAX_HUNTING_RECORD_DATA; i++)
	{
		if (lpRecord[i].iMapIndex == -1)
		{
			lpNew = &lpRecord[i];
			lpNew->iMapIndex = iMapNumber;
			lpNew->iYear = iYear;
			lpNew->btMonth = btMonth;
			lpNew->btDay = btDay;
			lpNew->iCurrentLevel = lpObj->Level + lpObj->m_PlayerData->MasterLevel;
			lpNew->iHuntingAccrueSecond = 0;
			lpObj->m_PlayerData->m_ui64HuntingRecordTickStart = GetTickCount64();
			lpObj->m_PlayerData->m_iHuntingRecordSecond = 0;
			break;
		}
	}

	lpObj->m_PlayerData->m_HuntingRecordCacheData.Clear();
	return lpNew;
}

void CHuntingRecord::CGReqWndOpen(LPBYTE aRecv, int aIndex)
{
	PMSG_REQ_HUNTING_RECORD_WND_OPEN * lpMsg = (PMSG_REQ_HUNTING_RECORD_WND_OPEN *)aRecv;
	BYTE btMapIndex = lpMsg->btMapIndex;
	int iTargetIndex = lpMsg->iTargetIndex;

	if (HuntingRecordIsPlaying(aIndex) == false || ObjectMaxRange(iTargetIndex) == false || gObj[iTargetIndex].Type != OBJ_USER ||
		gObjIsConnected(iTargetIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->CloseType != -1)
	{
		return;
	}

	if (aIndex == iTargetIndex)
	{
		lpObj->m_PlayerData->m_bHuntingRecordWndOpen = true;
		lpObj->m_PlayerData->m_wHuntingRecordWndOpenMapIndex = btMapIndex;
	}

	if (lpObj->m_PlayerData->m_btHuntingRecordInfoUserOpen == 0xFF)
	{
		lpObj->m_PlayerData->m_btHuntingRecordInfoUserOpen = 1;
	}

	this->GDReqRecordLoad(lpObj, &gObj[iTargetIndex], btMapIndex);
	g_Log.Add("[HuntingRecord][%s][%s] : Hunting Record Window - MapIndex:%d", lpObj->AccountID, lpObj->Name, btMapIndex);
}

void CHuntingRecord::CGReqWndClose(int aIndex)
{
	if (HuntingRecordIsPlaying(aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	lpObj->m_PlayerData->m_bHuntingRecordWndOpen = false;
	lpObj->m_PlayerData->m_wHuntingRecordWndOpenMapIndex = 0;
	g_Log.Add("[HuntingRecord][%s][%s] : Hunting Record Window Close.", lpObj->AccountID, lpObj->Name);
}

void CHuntingRecord::CGReqUserOpen(LPBYTE aRecv, int aIndex)
{
	if (HuntingRecordIsPlaying(aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	PMSG_REQ_HUNTING_RECORD_USER_OPEN * lpMsg = (PMSG_REQ_HUNTING_RECORD_USER_OPEN *)aRecv;

	lpObj->m_PlayerData->m_btHuntingRecordInfoUserOpen = lpMsg->btUserOpen;
	this->GDReqUserOpenSave(lpObj);
	g_Log.Add("[HuntingRecord][%s][%s] : Hunting Record Info User Open : %d(0:NotOpen, 1:Open)", lpObj->AccountID, lpObj->Name, lpMsg->btUserOpen);
}

void CHuntingRecord::CGReqUserOpenGet(LPBYTE aRecv, int aIndex)
{
	int iUserIndex = ((PMSG_REQ_HUNTING_RECORD_USER_OPEN_GET *)aRecv)->iUserIndex;

	if (HuntingRecordIsPlaying(aIndex) == false || HuntingRecordIsPlaying(iUserIndex) == false)
	{
		return;
	}

	LPOBJ lpTargetObj = &gObj[iUserIndex];
	PMSG_HUNTING_RECORD_USER_OPEN pMsg;

	PHeadSubSetB((LPBYTE)&pMsg, 0xC5, 0x00, sizeof(pMsg));
	pMsg.btUserOpen = lpTargetObj->m_PlayerData->m_btHuntingRecordInfoUserOpen;
	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));

	g_Log.Add("[HuntingRecord][%s][%s] : Hunting Record Info User Open Get[%s][%s]: %d(0:NotOpen, 1:Open)", gObj[aIndex].AccountID, gObj[aIndex].Name,
		lpTargetObj->AccountID, lpTargetObj->Name, lpTargetObj->m_PlayerData->m_btHuntingRecordInfoUserOpen);
}

void CHuntingRecord::MacroStart(int aIndex)
{
	if (HuntingRecordIsPlaying(aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	for (int i = 0; i < MAX_HUNTING_RECORD_DATA; i++)
	{
		lpObj->m_PlayerData->m_HuntingRecordData[i].Clear();
	}

	int iMapNumber = this->GetRecordMapNumber(lpObj);

	if (this->IsRecordMap(iMapNumber) == true)	// recording starts when the DataServer answers today's record
	{
		this->GDReqRecordLoadToday(lpObj, iMapNumber);
	}

	if (lpObj->m_PlayerData->m_btHuntingRecordInfoUserOpen == 0xFF)
	{
		lpObj->m_PlayerData->m_btHuntingRecordInfoUserOpen = 1;
		this->GDReqUserOpenSave(lpObj);
	}

	lpObj->m_PlayerData->m_HuntingRecordCacheData.Clear();
}

void CHuntingRecord::MacroEnd(int aIndex)
{
	if (HuntingRecordIsPlaying(aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->m_PlayerData->m_bHuntingRecordMacroStart == true)
	{
		this->GDReqRecordSave(aIndex);
	}

	for (int i = 0; i < MAX_HUNTING_RECORD_DATA; i++)
	{
		lpObj->m_PlayerData->m_HuntingRecordData[i].Clear();
	}

	lpObj->m_PlayerData->m_HuntingRecordCacheData.Clear();
	lpObj->m_PlayerData->m_bHuntingRecordMacroStart = false;
	lpObj->m_PlayerData->m_iHuntingRecordSecond = 0;
	lpObj->m_PlayerData->m_ui64HuntingRecordTickStart = 0;
	lpObj->m_PlayerData->m_ui64HuntingRecordTickProcess = 0;
}

// the helper may stop in many places (death, duel, zen, reset...): the record closes here once it is off
void CHuntingRecord::MacroProc(int aIndex)
{
	if (HuntingRecordIsPlaying(aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->m_PlayerData->m_bHuntingRecordMacroStart == false)
	{
		return;
	}

	if (lpObj->m_PlayerData->m_MuBotEnable == false)
	{
		this->MacroEnd(aIndex);
		return;
	}

	lpObj->m_PlayerData->m_ui64HuntingRecordTickProcess = GetTickCount64();

	HUNTING_RECORD_DATA * lpRecord = this->GetTodayRecord(lpObj, false);

	if (lpRecord != NULL)
	{
		lpRecord->iCurrentLevel = lpObj->Level + lpObj->m_PlayerData->MasterLevel;
		lpRecord->iHuntingAccrueSecond = lpObj->m_PlayerData->m_iHuntingRecordSecond +
			(int)((lpObj->m_PlayerData->m_ui64HuntingRecordTickProcess - lpObj->m_PlayerData->m_ui64HuntingRecordTickStart) / 1000);

		if (lpRecord->iHuntingAccrueSecond >= 86397)
		{
			lpRecord->iHuntingAccrueSecond = 86400;
		}
	}
	else
	{
		this->GetTodayRecord(lpObj, true);
	}

	lpObj->m_PlayerData->m_HuntingRecordCacheData.iHuntingAccrueSecond =
		(int)((lpObj->m_PlayerData->m_ui64HuntingRecordTickProcess - lpObj->m_PlayerData->m_ui64HuntingRecordTickStart) / 1000);
	this->GCSendCacheRecordInfo(aIndex);

	int iMapNumber = this->GetRecordMapNumber(lpObj);

	if (lpObj->m_PlayerData->m_bHuntingRecordWndOpen == true && lpObj->m_PlayerData->m_wHuntingRecordReqMapIndex == iMapNumber &&
		lpObj->m_PlayerData->m_wHuntingRecordWndOpenMapIndex == iMapNumber)
	{
		this->GCSendRecordInfo(aIndex);
	}
}

void CHuntingRecord::AddNormalDamage(int aIndex, int aTargetIndex, int iDamage)
{
	if (iDamage <= 0 || HuntingRecordIsPlaying(aIndex) == false || ObjectMaxRange(aTargetIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->m_PlayerData->m_bHuntingRecordMacroStart == false || this->IsExceptMonster(gObj[aTargetIndex].Class) == true)
	{
		return;
	}

	HUNTING_RECORD_DATA * lpRecord = this->GetTodayRecord(lpObj, false);
	bool bNew = (lpRecord == NULL);

	if (bNew == true)
	{
		lpRecord = this->GetTodayRecord(lpObj, true);
	}

	if (lpRecord != NULL)
	{
		lpRecord->i64NormalAccrueDamage += iDamage;

		if (bNew == true || lpRecord->iMaxNormalDamage < iDamage)
		{
			lpRecord->iMaxNormalDamage = iDamage;
		}

		if (bNew == true || lpRecord->iMinNormalDamage == 0 || lpRecord->iMinNormalDamage > iDamage)
		{
			lpRecord->iMinNormalDamage = iDamage;
		}
	}

	lpObj->m_PlayerData->m_HuntingRecordCacheData.i64NormalAccrueDamage += iDamage;
}

void CHuntingRecord::AddPentagramDamage(int aIndex, int aTargetIndex, int iDamage)
{
	if (iDamage <= 0 || HuntingRecordIsPlaying(aIndex) == false || ObjectMaxRange(aTargetIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->m_PlayerData->m_bHuntingRecordMacroStart == false || this->IsExceptMonster(gObj[aTargetIndex].Class) == true)
	{
		return;
	}

	HUNTING_RECORD_DATA * lpRecord = this->GetTodayRecord(lpObj, false);
	bool bNew = (lpRecord == NULL);

	if (bNew == true)
	{
		lpRecord = this->GetTodayRecord(lpObj, true);
	}

	if (lpRecord != NULL)
	{
		lpRecord->i64PentagramAccrueDamage += iDamage;

		if (bNew == true || lpRecord->iMaxPentagramDamage < iDamage)
		{
			lpRecord->iMaxPentagramDamage = iDamage;
		}

		if (bNew == true || lpRecord->iMinPentagramDamage == 0 || lpRecord->iMinPentagramDamage > iDamage)
		{
			lpRecord->iMinPentagramDamage = iDamage;
		}
	}

	lpObj->m_PlayerData->m_HuntingRecordCacheData.i64PentagramAccrueDamage += iDamage;
}

void CHuntingRecord::AddGetNormalDamage(int aIndex, int aTargetIndex, int iDamage)
{
	if (iDamage <= 0 || HuntingRecordIsPlaying(aIndex) == false || ObjectMaxRange(aTargetIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->m_PlayerData->m_bHuntingRecordMacroStart == false || this->IsExceptMonster(gObj[aTargetIndex].Class) == true)
	{
		return;
	}

	HUNTING_RECORD_DATA * lpRecord = this->GetTodayRecord(lpObj, true);

	if (lpRecord != NULL)
	{
		lpRecord->iGetNormalAccrueDamage += iDamage;
	}
}

void CHuntingRecord::AddGetPentagramDamage(int aIndex, int aTargetIndex, int iDamage)
{
	if (iDamage <= 0 || HuntingRecordIsPlaying(aIndex) == false || ObjectMaxRange(aTargetIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->m_PlayerData->m_bHuntingRecordMacroStart == false || this->IsExceptMonster(gObj[aTargetIndex].Class) == true)
	{
		return;
	}

	HUNTING_RECORD_DATA * lpRecord = this->GetTodayRecord(lpObj, true);

	if (lpRecord != NULL)
	{
		lpRecord->iGetPentagramAccrueDamage += iDamage;
	}
}

void CHuntingRecord::AddHealValue(int aIndex, int iValue)
{
	if (iValue <= 0 || HuntingRecordIsPlaying(aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->m_PlayerData->m_bHuntingRecordMacroStart == false)
	{
		return;
	}

	HUNTING_RECORD_DATA * lpRecord = this->GetTodayRecord(lpObj, true);

	if (lpRecord != NULL)
	{
		lpRecord->iHealAccrueValue += iValue;
	}

	lpObj->m_PlayerData->m_HuntingRecordCacheData.iHealAccrueValue += iValue;
}

// S22 IGC.GameServer_R_dump.exe sub_14043C250 (gObjMonsterStateProc 140428A0A, TMonsterAI 140641F7B): with the helper running and a
// monster out of the exception list, one kill on today's record of the map (a new record restarts the session) and on the session
void CHuntingRecord::AddMonsterKillCount(int aIndex, int aMonsterIndex)
{
	if (HuntingRecordIsPlaying(aIndex) == false || ObjectMaxRange(aMonsterIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->m_PlayerData->m_bHuntingRecordMacroStart == false || this->IsExceptMonster(gObj[aMonsterIndex].Class) == true)
	{
		return;
	}

	HUNTING_RECORD_DATA * lpRecord = this->GetTodayRecord(lpObj, true);

	if (lpRecord != NULL)
	{
		lpRecord->iMonsterKillCount++;
	}

	lpObj->m_PlayerData->m_HuntingRecordCacheData.iMonsterKillCount++;
}

void CHuntingRecord::AddGainExp(int aIndex, int iMonsterClass, INT64 i64Exp, INT64 i64BonusExp, INT64 i64BaseExp)
{
	if (HuntingRecordIsPlaying(aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->m_PlayerData->m_bHuntingRecordMacroStart == false || this->IsExceptMonster(iMonsterClass) == true)
	{
		return;
	}

	HUNTING_RECORD_DATA * lpRecord = this->GetTodayRecord(lpObj, true);

	if (lpRecord != NULL)
	{
		lpRecord->i64AccrueExp += i64Exp;
		lpRecord->i64BonusExp += i64BonusExp;
		lpRecord->i64BaseExp += i64BaseExp;
	}

	lpObj->m_PlayerData->m_HuntingRecordCacheData.i64AccrueExp += i64Exp;
	lpObj->m_PlayerData->m_HuntingRecordCacheData.i64BonusExp += i64BonusExp;
	lpObj->m_PlayerData->m_HuntingRecordCacheData.i64BaseExp += i64BaseExp;
}

// dump 1405F3FB0: a summoned monster counts for its owner (the attacker as the dealer, the target as the receiver).
// The dump passes the attacker first to 14043B9B0, so S22 never records the received normal damage; the port passes
// the receiver like the pentagram one (14043BCA0).
void CHuntingRecord::DamageSend(int aIndex, int aTargetIndex, int iDamage)
{
	if (iDamage <= 0 || ObjectMaxRange(aIndex) == false || ObjectMaxRange(aTargetIndex) == false)
	{
		return;
	}

	if (gObj[aIndex].Type == OBJ_MONSTER && ObjectMaxRange(gObj[aIndex].m_RecallMon) == true)
	{
		aIndex = gObj[aIndex].m_RecallMon;
	}

	if (gObj[aTargetIndex].Type == OBJ_MONSTER && ObjectMaxRange(gObj[aTargetIndex].m_RecallMon) == true)
	{
		aTargetIndex = gObj[aTargetIndex].m_RecallMon;
	}

	if (gObj[aTargetIndex].Type == OBJ_USER && gObj[aIndex].Type == OBJ_MONSTER)
	{
		this->AddGetNormalDamage(aTargetIndex, aIndex, iDamage);
	}

	if (gObj[aIndex].Type == OBJ_USER && gObj[aTargetIndex].Type == OBJ_MONSTER)
	{
		this->AddNormalDamage(aIndex, aTargetIndex, iDamage);
	}
}

// dump 140606AE0: only the target is replaced by the owner of a summon
void CHuntingRecord::ElementalDamageSend(int aIndex, int aTargetIndex, int iDamage)
{
	if (iDamage <= 0 || ObjectMaxRange(aIndex) == false || ObjectMaxRange(aTargetIndex) == false)
	{
		return;
	}

	int iReceiver = aTargetIndex;

	if (gObj[iReceiver].Type == OBJ_MONSTER && ObjectMaxRange(gObj[iReceiver].m_RecallMon) == true)
	{
		iReceiver = gObj[iReceiver].m_RecallMon;
	}

	if (gObj[iReceiver].Type == OBJ_USER && gObj[aIndex].Type == OBJ_MONSTER)
	{
		this->AddGetPentagramDamage(iReceiver, aIndex, iDamage);
	}

	if (gObj[iReceiver].Type == OBJ_MONSTER)
	{
		this->AddPentagramDamage(aIndex, aTargetIndex, iDamage);
	}
}

// dump 1405F4280: every exp packet counts, the monster class comes from the target or the caller (-1 for quests / events)
void CHuntingRecord::ExpSend(int aIndex, int aTargetIndex, INT64 i64Exp, INT64 i64BonusExp, INT64 i64BaseExp, int iMonsterClass)
{
	if (ObjectMaxRange(aTargetIndex) == true && gObj[aTargetIndex].Type == OBJ_MONSTER)
	{
		iMonsterClass = gObj[aTargetIndex].Class;
	}

	this->AddGainExp(aIndex, iMonsterClass, i64Exp, i64BonusExp, i64BaseExp);
}

// dump 14066F450 / 14066FC80: a level up sends no exp packet, the record gets the exp up to the next level
void CHuntingRecord::LevelUpExp(LPOBJ lpObj, int iMonsterClass, UINT64 ui64Exp, UINT64 ui64BaseExp)
{
	if (lpObj->Type != OBJ_USER)
	{
		return;
	}

	UINT64 ui64Current, ui64Next;

	if (g_MasterLevelSkillTreeSystem.IsMasterLevelUser(lpObj))
	{
		ui64Current = lpObj->m_PlayerData->MasterExperience;
		ui64Next = lpObj->m_PlayerData->MasterNextExp;
	}
	else
	{
		ui64Current = lpObj->m_PlayerData->Experience;
		ui64Next = lpObj->m_PlayerData->NextExp;
	}

	if (ui64Next > ui64Current + ui64Exp)
	{
		return;
	}

	this->AddGainExp(lpObj->m_Index, iMonsterClass, ui64Next - ui64Current, ui64Exp - ui64BaseExp, ui64BaseExp);
}

// S22 IGC.GameServer_R_dump.exe sub_14043C890 (MacroProc): C5:60 from the live record of the requested map
void CHuntingRecord::GCSendRecordInfo(int aIndex)
{
	if (ObjectMaxRange(aIndex) == false || gObjIsConnected(aIndex) == FALSE)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJ_USER)
	{
		return;
	}

	PMSG_HUNTING_RECORD_INFO pMsg;
	int iYear;
	BYTE btMonth, btDay;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xC5, 0x60, sizeof(pMsg));
	pMsg.btResult = 0xFF;
	HuntingRecordToday(iYear, btMonth, btDay);

	for (int i = 0; i < MAX_HUNTING_RECORD_DATA; i++)
	{
		HUNTING_RECORD_DATA * lpRecord = &lpObj->m_PlayerData->m_HuntingRecordData[i];

		if (lpRecord->iMapIndex == lpObj->m_PlayerData->m_wHuntingRecordReqMapIndex && lpRecord->iYear == iYear && lpRecord->btMonth == btMonth && lpRecord->btDay == btDay)
		{
			pMsg.btResult = 1;
			pMsg.iYear = lpRecord->iYear;
			pMsg.btMonth = lpRecord->btMonth;
			pMsg.btDay = lpRecord->btDay;
			pMsg.iCurrentLevel = lpObj->Level + lpObj->m_PlayerData->MasterLevel;
			pMsg.iHuntingAccrueSecond = lpRecord->iHuntingAccrueSecond;
			pMsg.i64NormalAccrueDamage = lpRecord->i64NormalAccrueDamage;
			pMsg.i64PentagramAccrueDamage = lpRecord->i64PentagramAccrueDamage;
			pMsg.iHealAccrueValue = lpRecord->iHealAccrueValue;
			pMsg.iMonsterKillCount = lpRecord->iMonsterKillCount;
			pMsg.ui64AccrueExp = HuntingRecordSwap(lpRecord->i64AccrueExp);
			pMsg.ui64BonusExp = HuntingRecordSwap(lpRecord->i64BonusExp);
			pMsg.ui64BaseExp = HuntingRecordSwap(lpRecord->i64BaseExp);
		}
	}

	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// C5:60 from the record loaded for the map (the other user's ones are dropped after being shown)
void CHuntingRecord::GCSendRecordInfoToday(int aIndex, int iMapIndex, int iAnotherUser)
{
	LPOBJ lpObj = &gObj[aIndex];
	PMSG_HUNTING_RECORD_INFO pMsg;
	int iYear;
	BYTE btMonth, btDay;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xC5, 0x60, sizeof(pMsg));
	HuntingRecordToday(iYear, btMonth, btDay);

	for (int i = 0; i < MAX_HUNTING_RECORD_DATA; i++)
	{
		HUNTING_RECORD_DATA * lpRecord = &lpObj->m_PlayerData->m_HuntingRecordData[i];

		if (lpRecord->iMapIndex == iMapIndex && lpRecord->iYear == iYear && lpRecord->btMonth == btMonth && lpRecord->btDay == btDay &&
			lpRecord->iAnotherRecord == iAnotherUser)
		{
			pMsg.btResult = 1;
			pMsg.iYear = lpRecord->iYear;
			pMsg.btMonth = lpRecord->btMonth;
			pMsg.btDay = lpRecord->btDay;
			pMsg.iCurrentLevel = lpObj->Level + lpObj->m_PlayerData->MasterLevel;
			pMsg.iHuntingAccrueSecond = lpRecord->iHuntingAccrueSecond;
			pMsg.i64NormalAccrueDamage = lpRecord->i64NormalAccrueDamage;
			pMsg.i64PentagramAccrueDamage = lpRecord->i64PentagramAccrueDamage;
			pMsg.iHealAccrueValue = lpRecord->iHealAccrueValue;
			pMsg.iMonsterKillCount = lpRecord->iMonsterKillCount;
			pMsg.ui64AccrueExp = HuntingRecordSwap(lpRecord->i64AccrueExp);
			pMsg.ui64BonusExp = HuntingRecordSwap(lpRecord->i64BonusExp);
			pMsg.ui64BaseExp = HuntingRecordSwap(lpRecord->i64BaseExp);
		}
	}

	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));

	if (iAnotherUser == 0)
	{
		return;
	}

	for (int i = 0; i < MAX_HUNTING_RECORD_DATA; i++)
	{
		HUNTING_RECORD_DATA * lpRecord = &lpObj->m_PlayerData->m_HuntingRecordData[i];

		if (lpRecord->iMapIndex == iMapIndex && lpRecord->iYear == iYear && lpRecord->btMonth == btMonth && lpRecord->btDay == btDay &&
			lpRecord->iAnotherRecord == iAnotherUser)
		{
			lpRecord->Clear();
		}
	}
}

// C2 C5:95
void CHuntingRecord::GCSendRecordAccrueInfo(int aIndex)
{
	LPOBJ lpObj = &gObj[aIndex];
	BYTE btBuf[sizeof(PMSG_HUNTING_RECORD_ACCRUE_LIST) + sizeof(PMSG_HUNTING_RECORD_ACCRUE) * MAX_HUNTING_RECORD_DATA];
	PMSG_HUNTING_RECORD_ACCRUE_LIST * lpMsg = (PMSG_HUNTING_RECORD_ACCRUE_LIST *)btBuf;
	PMSG_HUNTING_RECORD_ACCRUE * lpList = (PMSG_HUNTING_RECORD_ACCRUE *)&btBuf[sizeof(PMSG_HUNTING_RECORD_ACCRUE_LIST)];
	int iYear;
	BYTE btMonth, btDay;

	memset(btBuf, 0, sizeof(btBuf));
	HuntingRecordToday(iYear, btMonth, btDay);

	for (int i = 0; i < MAX_HUNTING_RECORD_DATA; i++)
	{
		HUNTING_RECORD_DATA * lpRecord = &lpObj->m_PlayerData->m_HuntingRecordAccrueData[i];

		if (lpRecord->iMapIndex == -1 || (lpRecord->iYear == iYear && lpRecord->btMonth == btMonth && lpRecord->btDay == btDay))
		{
			continue;
		}

		PMSG_HUNTING_RECORD_ACCRUE * lpEntry = &lpList[lpMsg->btCount];

		lpEntry->iMapIndex = lpRecord->iMapIndex;
		lpEntry->iYear = lpRecord->iYear;
		lpEntry->btMonth = lpRecord->btMonth;
		lpEntry->btDay = lpRecord->btDay;
		lpEntry->iCurrentLevel = lpRecord->iCurrentLevel;
		lpEntry->iHuntingAccrueSecond = lpRecord->iHuntingAccrueSecond;
		lpEntry->i64NormalAccrueDamage = lpRecord->i64NormalAccrueDamage;
		lpEntry->i64PentagramAccrueDamage = lpRecord->i64PentagramAccrueDamage;
		lpEntry->iHealAccrueValue = lpRecord->iHealAccrueValue;
		lpEntry->iMonsterKillCount = lpRecord->iMonsterKillCount;
		lpEntry->ui64AccrueExp = HuntingRecordSwap(lpRecord->i64AccrueExp);
		lpEntry->ui64BonusExp = HuntingRecordSwap(lpRecord->i64BonusExp);
		lpEntry->ui64BaseExp = HuntingRecordSwap(lpRecord->i64BaseExp);
		lpMsg->btCount++;

		g_Log.Add("[GCHuntingRecordAccrueInfo][%s][%s] : Send Hunting Record - MapIndex:%d, Date:%d.%d.%d, Level:%d, Second:%d, NormalDamage:%I64d, PentagramDamage:%I64d, HealValue:%d, MonsterKillCount:%d, AccrueExp:%I64d, BonusExp:%I64d, BaseExp:%I64d,",
			lpObj->AccountID, lpObj->Name, lpRecord->iMapIndex, lpRecord->iYear, lpRecord->btMonth, lpRecord->btDay, lpRecord->iCurrentLevel,
			lpRecord->iHuntingAccrueSecond, lpRecord->i64NormalAccrueDamage, lpRecord->i64PentagramAccrueDamage, lpRecord->iHealAccrueValue,
			lpRecord->iMonsterKillCount, lpRecord->i64AccrueExp, lpRecord->i64BonusExp, lpRecord->i64BaseExp);
	}

	int iSize = sizeof(PMSG_HUNTING_RECORD_ACCRUE_LIST) + lpMsg->btCount * sizeof(PMSG_HUNTING_RECORD_ACCRUE);
	PHeadSubSetW(btBuf, 0xC5, 0x95, iSize);
	lpMsg->btUserOpen = lpObj->m_PlayerData->m_btHuntingRecordInfoUserOpen;
	IOCP.DataSend(aIndex, btBuf, iSize);
}

void CHuntingRecord::GCSendCacheRecordInfo(int aIndex)
{
	HUNTING_RECORD_DATA * lpCache = &gObj[aIndex].m_PlayerData->m_HuntingRecordCacheData;
	PMSG_HUNTING_RECORD_CACHE pMsg;

	PHeadSubSetB((LPBYTE)&pMsg, 0xC5, 0x63, sizeof(pMsg));
	pMsg.iHuntingAccrueSecond = lpCache->iHuntingAccrueSecond;
	pMsg.i64NormalAccrueDamage = lpCache->i64NormalAccrueDamage;
	pMsg.i64PentagramAccrueDamage = lpCache->i64PentagramAccrueDamage;
	pMsg.iHealAccrueValue = lpCache->iHealAccrueValue;
	pMsg.iMonsterKillCount = lpCache->iMonsterKillCount;
	pMsg.ui64AccrueExp = HuntingRecordSwap(lpCache->i64AccrueExp);
	pMsg.ui64BonusExp = HuntingRecordSwap(lpCache->i64BonusExp);
	pMsg.ui64BaseExp = HuntingRecordSwap(lpCache->i64BaseExp);
	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// C1 BC:10
void CHuntingRecord::GDReqRecordLoad(LPOBJ lpObj, LPOBJ lpTargetObj, BYTE btMapIndex)
{
	SDHP_REQ_HUNTING_RECORD_LOAD pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xBC, 0x10, sizeof(pMsg));
	HuntingRecordFillUser(&pMsg, lpTargetObj);
	pMsg.aIndex = lpObj->m_Index;
	pMsg.btMapIndex = btMapIndex;
	pMsg.btAnother = lpObj->m_Index != lpTargetObj->m_Index;

	if (pMsg.btAnother != 0)
	{
		for (int i = 0; i < MAX_HUNTING_RECORD_DATA; i++)
		{
			if (lpObj->m_PlayerData->m_HuntingRecordData[i].iAnotherRecord == 1)
			{
				lpObj->m_PlayerData->m_HuntingRecordData[i].Clear();
			}
		}
	}

	wsDataCli.DataSend((char *)&pMsg, sizeof(pMsg));
}

// C2 BC:10
void CHuntingRecord::DGAnsRecordLoad(LPBYTE aRecv)
{
	SDHP_ANS_HUNTING_RECORD_LOAD * lpMsg = (SDHP_ANS_HUNTING_RECORD_LOAD *)aRecv;
	int aIndex = lpMsg->aIndex;

	if (ObjectMaxRange(aIndex) == false || gObj[aIndex].Type != OBJ_USER || gObj[aIndex].m_PlayerData == NULL)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	BYTE btCount = lpMsg->btCount;
	BYTE btMapIndex = lpMsg->btMapIndex;
	BYTE btAnother = lpMsg->btAnother;
	int iYear;
	BYTE btMonth, btDay;
	SDHP_HUNTING_RECORD_ENTRY * lpEntry = (SDHP_HUNTING_RECORD_ENTRY *)&aRecv[sizeof(SDHP_ANS_HUNTING_RECORD_LOAD)];

	HuntingRecordToday(iYear, btMonth, btDay);

	for (int i = 0; i < MAX_HUNTING_RECORD_DATA; i++)
	{
		lpObj->m_PlayerData->m_HuntingRecordAccrueData[i].Clear();
	}

	for (int n = 0; n < btCount && n < MAX_HUNTING_RECORD_DATA; n++, lpEntry++)
	{
		bool bToday = lpEntry->iYear == iYear && lpEntry->btMonth == btMonth && lpEntry->btDay == btDay;

		// the own record of the map being recorded right now stays the live one
		if (bToday == true && btAnother == 0 && lpObj->m_PlayerData->m_bHuntingRecordMacroStart == true &&
			lpObj->m_PlayerData->m_wHuntingRecordReqMapIndex == btMapIndex)
		{
			continue;
		}

		HUNTING_RECORD_DATA Record;

		Record.Clear();
		Record.iMapIndex = lpEntry->btMapIndex;
		Record.iYear = lpEntry->iYear;
		Record.btMonth = lpEntry->btMonth;
		Record.btDay = lpEntry->btDay;
		Record.iCurrentLevel = lpEntry->iCurrentLevel;
		Record.iHuntingAccrueSecond = lpEntry->iHuntingAccrueSecond;
		Record.i64NormalAccrueDamage = lpEntry->i64NormalAccrueDamage;
		Record.i64PentagramAccrueDamage = lpEntry->i64PentagramAccrueDamage;
		Record.iHealAccrueValue = lpEntry->iHealAccrueValue;
		Record.iMonsterKillCount = lpEntry->iMonsterKillCount;
		Record.i64AccrueExp = lpEntry->i64AccrueExp;
		Record.i64BaseExp = lpEntry->i64BaseExp;
		Record.i64BonusExp = lpEntry->i64BonusExp;
		Record.iClass = lpEntry->iClass;
		Record.iMaxNormalDamage = lpEntry->iMaxNormalDamage;
		Record.iMinNormalDamage = lpEntry->iMinNormalDamage;
		Record.iMaxPentagramDamage = lpEntry->iMaxPentagramDamage;
		Record.iMinPentagramDamage = lpEntry->iMinPentagramDamage;
		Record.iGetNormalAccrueDamage = lpEntry->iGetNormalAccrueDamage;
		Record.iGetPentagramAccrueDamage = lpEntry->iGetPentagramAccrueDamage;

		if (bToday == true)
		{
			HUNTING_RECORD_DATA * lpSlot = NULL;

			for (int i = 0; i < MAX_HUNTING_RECORD_DATA && lpSlot == NULL; i++)
			{
				if (lpObj->m_PlayerData->m_HuntingRecordData[i].iMapIndex == Record.iMapIndex && lpObj->m_PlayerData->m_HuntingRecordData[i].iAnotherRecord == btAnother)
				{
					lpSlot = &lpObj->m_PlayerData->m_HuntingRecordData[i];
				}
			}

			for (int i = 0; i < MAX_HUNTING_RECORD_DATA && lpSlot == NULL; i++)
			{
				if (lpObj->m_PlayerData->m_HuntingRecordData[i].iMapIndex == -1)
				{
					lpSlot = &lpObj->m_PlayerData->m_HuntingRecordData[i];
				}
			}

			if (lpSlot != NULL)	// dump 1403CC290 keeps the class, max / min and received damage of the slot
			{
				lpSlot->iMapIndex = Record.iMapIndex;
				lpSlot->iYear = Record.iYear;
				lpSlot->btMonth = Record.btMonth;
				lpSlot->btDay = Record.btDay;
				lpSlot->iCurrentLevel = Record.iCurrentLevel;
				lpSlot->iHuntingAccrueSecond = Record.iHuntingAccrueSecond;
				lpSlot->i64NormalAccrueDamage = Record.i64NormalAccrueDamage;
				lpSlot->i64PentagramAccrueDamage = Record.i64PentagramAccrueDamage;
				lpSlot->iHealAccrueValue = Record.iHealAccrueValue;
				lpSlot->iMonsterKillCount = Record.iMonsterKillCount;
				lpSlot->i64AccrueExp = Record.i64AccrueExp;
				lpSlot->i64BaseExp = Record.i64BaseExp;
				lpSlot->i64BonusExp = Record.i64BonusExp;
				lpSlot->iAnotherRecord = btAnother;
			}
		}

		lpObj->m_PlayerData->m_HuntingRecordAccrueData[n] = Record;
	}

	if (lpMsg->btLoadOnly != 1)
	{
		this->GCSendRecordInfoToday(aIndex, btMapIndex, btAnother);
		this->GCSendRecordAccrueInfo(aIndex);
	}
}

// C2 BC:11
void CHuntingRecord::GDReqRecordSave(int aIndex)
{
	LPOBJ lpObj = &gObj[aIndex];
	static BYTE btBuf[sizeof(SDHP_REQ_HUNTING_RECORD_SAVE) + sizeof(SDHP_HUNTING_RECORD_ENTRY) * MAX_HUNTING_RECORD_DATA];
	SDHP_REQ_HUNTING_RECORD_SAVE * lpMsg = (SDHP_REQ_HUNTING_RECORD_SAVE *)btBuf;
	SDHP_HUNTING_RECORD_ENTRY * lpList = (SDHP_HUNTING_RECORD_ENTRY *)&btBuf[sizeof(SDHP_REQ_HUNTING_RECORD_SAVE)];

	memset(btBuf, 0, sizeof(btBuf));

	for (int i = 0; i < MAX_HUNTING_RECORD_DATA; i++)
	{
		HUNTING_RECORD_DATA * lpRecord = &lpObj->m_PlayerData->m_HuntingRecordData[i];

		if (lpRecord->iMapIndex == -1 || lpRecord->iAnotherRecord != 0 || this->IsRecordMap(lpRecord->iMapIndex) == false)
		{
			continue;
		}

		SDHP_HUNTING_RECORD_ENTRY * lpEntry = &lpList[lpMsg->btCount];

		lpEntry->btMapIndex = lpRecord->iMapIndex;
		lpEntry->iYear = lpRecord->iYear;
		lpEntry->btMonth = lpRecord->btMonth;
		lpEntry->btDay = lpRecord->btDay;
		lpEntry->iCurrentLevel = lpRecord->iCurrentLevel;
		lpEntry->iHuntingAccrueSecond = lpRecord->iHuntingAccrueSecond;
		lpEntry->i64NormalAccrueDamage = lpRecord->i64NormalAccrueDamage;
		lpEntry->i64PentagramAccrueDamage = lpRecord->i64PentagramAccrueDamage;
		lpEntry->iHealAccrueValue = lpRecord->iHealAccrueValue;
		lpEntry->iMonsterKillCount = lpRecord->iMonsterKillCount;
		lpEntry->i64AccrueExp = lpRecord->i64AccrueExp;
		lpEntry->i64BaseExp = lpRecord->i64BaseExp;
		lpEntry->i64BonusExp = lpRecord->i64BonusExp;
		lpEntry->iClass = lpObj->Class;
		lpEntry->iMaxNormalDamage = lpRecord->iMaxNormalDamage;
		lpEntry->iMinNormalDamage = lpRecord->iMinNormalDamage;
		lpEntry->iMaxPentagramDamage = lpRecord->iMaxPentagramDamage;
		lpEntry->iMinPentagramDamage = lpRecord->iMinPentagramDamage;
		lpEntry->iGetNormalAccrueDamage = lpRecord->iGetNormalAccrueDamage;
		lpEntry->iGetPentagramAccrueDamage = lpRecord->iGetPentagramAccrueDamage;
		lpMsg->btCount++;

		g_Log.Add("[GDReqHuntingRecordInfoSave][%s][%s] DB Save Hunting Record Info - MapIndex:%d, Date:%d.%d.%d, Level:%d, Second:%d, NormalDamage:%I64d, PentagramDamage:%I64d, HealValue:%d, MonsterKillCount:%d, AccrueExp:%I64d, BonusExp:%I64d, BaseExp:%I64d, Class:%d",
			lpObj->AccountID, lpObj->Name, lpRecord->iMapIndex, lpRecord->iYear, lpRecord->btMonth, lpRecord->btDay, lpRecord->iCurrentLevel,
			lpRecord->iHuntingAccrueSecond, lpRecord->i64NormalAccrueDamage, lpRecord->i64PentagramAccrueDamage, lpRecord->iHealAccrueValue,
			lpRecord->iMonsterKillCount, lpRecord->i64AccrueExp, lpRecord->i64BonusExp, lpRecord->i64BaseExp, lpObj->Class);
	}

	if (lpMsg->btCount == 0)
	{
		return;
	}

	int iSize = sizeof(SDHP_REQ_HUNTING_RECORD_SAVE) + lpMsg->btCount * sizeof(SDHP_HUNTING_RECORD_ENTRY);
	PHeadSubSetW(btBuf, 0xBC, 0x11, iSize);
	HuntingRecordFillUser(lpMsg, lpObj);
	wsDataCli.DataSend((char *)btBuf, iSize);
}

// C1 BC:12
void CHuntingRecord::GDReqUserOpenLoad(int aIndex)
{
	if (this->m_bEnable == false || ObjectMaxRange(aIndex) == false || gObj[aIndex].Type != OBJ_USER)
	{
		return;
	}

	SDHP_REQ_HUNTING_RECORD_USER_OPEN_LOAD pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xBC, 0x12, sizeof(pMsg));
	HuntingRecordFillUser(&pMsg, &gObj[aIndex]);
	pMsg.aIndex = aIndex;
	wsDataCli.DataSend((char *)&pMsg, sizeof(pMsg));
}

// C1 BC:12
void CHuntingRecord::DGAnsUserOpenLoad(LPBYTE aRecv)
{
	SDHP_ANS_HUNTING_RECORD_USER_OPEN_LOAD * lpMsg = (SDHP_ANS_HUNTING_RECORD_USER_OPEN_LOAD *)aRecv;
	int aIndex = lpMsg->aIndex;

	if (ObjectMaxRange(aIndex) == false || gObj[aIndex].Type != OBJ_USER || gObj[aIndex].m_PlayerData == NULL)
	{
		return;
	}

	gObj[aIndex].m_PlayerData->m_btHuntingRecordInfoUserOpen = lpMsg->btUserOpen;
	g_Log.Add("[DGAnsHuntingRecordInfoUserOpen][%s][%s] : Get HuntingRecordInfoUserOpen Flag - %d (0:NotOpen, 1:Open)", gObj[aIndex].AccountID,
		gObj[aIndex].Name, lpMsg->btUserOpen);
}

// S22 IGC.GameServer_R_dump.exe sub_1403CCDF0: C1 BC:13 of 0x24 bytes (header written as the dword 0x13BC24C1).
// The IGC.DataServer also has BC:15 (IGC_HuntingRecordDelete / IGC_HuntingRecordDeleteMapAll, DS 140024790), but no native code
// of the GS dump builds a BC:15 header: kept as the dump, the GameServer never deletes hunting records
void CHuntingRecord::GDReqUserOpenSave(LPOBJ lpObj)
{
	if (lpObj->m_PlayerData->m_btHuntingRecordInfoUserOpen == 0xFF)
	{
		return;
	}

	SDHP_REQ_HUNTING_RECORD_USER_OPEN_SAVE pMsg;

	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xBC, 0x13, sizeof(pMsg));
	HuntingRecordFillUser(&pMsg, lpObj);
	pMsg.aIndex = lpObj->m_Index;
	pMsg.btUserOpen = lpObj->m_PlayerData->m_btHuntingRecordInfoUserOpen;
	wsDataCli.DataSend((char *)&pMsg, sizeof(pMsg));
}

// C1 BC:14
void CHuntingRecord::GDReqRecordLoadToday(LPOBJ lpObj, int iMapIndex)
{
	SDHP_REQ_HUNTING_RECORD_TODAY pMsg;
	int iYear;
	BYTE btMonth, btDay;

	HuntingRecordToday(iYear, btMonth, btDay);
	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0xBC, 0x14, sizeof(pMsg));
	HuntingRecordFillUser(&pMsg, lpObj);
	pMsg.aIndex = lpObj->m_Index;
	pMsg.btMapIndex = iMapIndex;
	pMsg.iYear = iYear;
	pMsg.btMonth = btMonth;
	pMsg.btDay = btDay;
	wsDataCli.DataSend((char *)&pMsg, sizeof(pMsg));
}

// today's record of the helper map: recording starts here
void CHuntingRecord::DGAnsRecordLoadToday(LPBYTE aRecv)
{
	SDHP_HUNTING_RECORD_TODAY * lpMsg = (SDHP_HUNTING_RECORD_TODAY *)aRecv;

	if (ObjectMaxRange(lpMsg->aIndex) == false || gObj[lpMsg->aIndex].Type != OBJ_USER || gObj[lpMsg->aIndex].Connected != PLAYER_PLAYING)
	{
		return;
	}

	LPOBJ lpObj = &gObj[lpMsg->aIndex];

	if (lpMsg->btAccrue == 1)	// the record goes to the history list
	{
		for (int i = 0; i < MAX_HUNTING_RECORD_DATA; i++)
		{
			lpObj->m_PlayerData->m_HuntingRecordAccrueData[i].Clear();
		}

		HUNTING_RECORD_DATA * lpAccrue = &lpObj->m_PlayerData->m_HuntingRecordAccrueData[0];

		lpAccrue->iMapIndex = lpMsg->btMapIndex;
		lpAccrue->iYear = lpMsg->iYear;
		lpAccrue->btMonth = lpMsg->btMonth;
		lpAccrue->btDay = lpMsg->btDay;
		lpAccrue->iCurrentLevel = lpMsg->iCurrentLevel;
		lpAccrue->iHuntingAccrueSecond = lpMsg->iHuntingAccrueSecond;
		lpAccrue->i64NormalAccrueDamage = lpMsg->i64NormalAccrueDamage;
		lpAccrue->i64PentagramAccrueDamage = lpMsg->i64PentagramAccrueDamage;
		lpAccrue->iHealAccrueValue = lpMsg->iHealAccrueValue;
		lpAccrue->iMonsterKillCount = lpMsg->iMonsterKillCount;
		lpAccrue->i64AccrueExp = lpMsg->i64AccrueExp;
		lpAccrue->i64BaseExp = lpMsg->i64BaseExp;
		lpAccrue->i64BonusExp = lpMsg->i64BonusExp;
		lpAccrue->iClass = lpMsg->iClass;
		lpAccrue->iMaxNormalDamage = lpMsg->iMaxNormalDamage;
		lpAccrue->iMinNormalDamage = lpMsg->iMinNormalDamage;
		lpAccrue->iMaxPentagramDamage = lpMsg->iMaxPentagramDamage;
		lpAccrue->iMinPentagramDamage = lpMsg->iMinPentagramDamage;
		lpAccrue->iGetNormalAccrueDamage = lpMsg->iGetNormalAccrueDamage;
		lpAccrue->iGetPentagramAccrueDamage = lpMsg->iGetPentagramAccrueDamage;
		return;
	}

	HUNTING_RECORD_DATA * lpRecord = lpObj->m_PlayerData->m_HuntingRecordData;
	HUNTING_RECORD_DATA * lpSlot = NULL;

	for (int i = 0; i < MAX_HUNTING_RECORD_DATA; i++)
	{
		if (lpRecord[i].iMapIndex == lpMsg->btMapIndex)
		{
			g_Log.Add("[DGAnsHuntingRecordInfo_Current][%s][%s] %s: [0xBC][0x14] Packet Error!!", lpObj->AccountID, lpObj->Name, lpMsg->btCount > 0 ? "A" : "B");
			return;
		}

		if (lpSlot == NULL && lpRecord[i].iMapIndex == -1)
		{
			lpSlot = &lpRecord[i];
		}
	}

	if (lpSlot != NULL)
	{
		lpSlot->Clear();
		lpSlot->iMapIndex = lpMsg->btMapIndex;

		if (lpMsg->btCount > 0)
		{
			lpSlot->iYear = lpMsg->iYear;
			lpSlot->btMonth = lpMsg->btMonth;
			lpSlot->btDay = lpMsg->btDay;
			lpSlot->iCurrentLevel = lpMsg->iCurrentLevel;
			lpSlot->iHuntingAccrueSecond = lpMsg->iHuntingAccrueSecond;
			lpSlot->i64NormalAccrueDamage = lpMsg->i64NormalAccrueDamage;
			lpSlot->i64PentagramAccrueDamage = lpMsg->i64PentagramAccrueDamage;
			lpSlot->iHealAccrueValue = lpMsg->iHealAccrueValue;
			lpSlot->iMonsterKillCount = lpMsg->iMonsterKillCount;
			lpSlot->i64AccrueExp = lpMsg->i64AccrueExp;
			lpSlot->i64BaseExp = lpMsg->i64BaseExp;
			lpSlot->i64BonusExp = lpMsg->i64BonusExp;
			lpSlot->iClass = lpMsg->iClass;
			lpSlot->iMaxNormalDamage = lpMsg->iMaxNormalDamage;
			lpSlot->iMinNormalDamage = lpMsg->iMinNormalDamage;
			lpSlot->iMaxPentagramDamage = lpMsg->iMaxPentagramDamage;
			lpSlot->iMinPentagramDamage = lpMsg->iMinPentagramDamage;
			lpSlot->iGetNormalAccrueDamage = lpMsg->iGetNormalAccrueDamage;
			lpSlot->iGetPentagramAccrueDamage = lpMsg->iGetPentagramAccrueDamage;
			lpObj->m_PlayerData->m_iHuntingRecordSecond = lpMsg->iHuntingAccrueSecond;

			g_Log.Add("[DGAnsHuntingRecordInfo_Current][%s][%s] DB Hunting Record Info Load - MapIndex:%d, Date:%d.%d.%d, Level:%d, Second:%d, NormalDamage:%I64d, PentagramDamage:%I64d, HealAccrueValue:%d, MonsterKillCount:%d, AccrueExp:%I64d, BonusExp:%I64d, BaseExp:%I64d",
				lpObj->AccountID, lpObj->Name, lpMsg->btMapIndex, lpMsg->iYear, lpMsg->btMonth, lpMsg->btDay, lpMsg->iCurrentLevel, lpMsg->iHuntingAccrueSecond,
				lpMsg->i64NormalAccrueDamage, lpMsg->i64PentagramAccrueDamage, lpMsg->iHealAccrueValue, lpMsg->iMonsterKillCount, lpMsg->i64AccrueExp,
				lpMsg->i64BonusExp, lpMsg->i64BaseExp);
		}
		else
		{
			HuntingRecordToday(lpSlot->iYear, lpSlot->btMonth, lpSlot->btDay);
			lpSlot->iCurrentLevel = lpObj->Level + lpObj->m_PlayerData->MasterLevel;
		}

		lpObj->m_PlayerData->m_wHuntingRecordReqMapIndex = lpObj->MapNumber;
	}

	lpObj->m_PlayerData->m_bHuntingRecordMacroStart = true;
	lpObj->m_PlayerData->m_ui64HuntingRecordTickStart = GetTickCount64();
}
