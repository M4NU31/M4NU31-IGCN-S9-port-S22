//////////////////////////////////////////////////////////////////////
// BlessingBoxEvent.cpp
#include "stdafx.h"
#include "BlessingBoxEvent.h"
#include "user.h"
#include "TLog.h"
#include "configread.h"
#include "BagManager.h"
#include "BuffEffect.h"
#include "BuffEffectSlot.h"
#include "DSProtocol.h"
#include "GameMain.h"
#include "protocol.h"
#include "giocp.h"
#include "winutil.h"
#include "MagicDamage.h"
#include "VipSys.h"
#include "MapClass.h"
#include "MapAttribute.h"

CBlessingBoxEvent g_BlessingBoxEvent;

#pragma pack (1)
struct SDHP_BLESSINGBOX_REGEN	// C1 7B:00 (8 bytes) / answer (12), 7B:01 save (12)
{
	PBMSG_HEAD2 h;
	int iServerCode;	// 4
	BYTE btRegen;	// 8
	BYTE unk9[3];
};

struct SDHP_BLESSINGBOX_USER	// C1 7B:02 (20 bytes) / answer
{
	PBMSG_HEAD2 h;
	int aIndex;	// 4
	char Name[MAX_ACCOUNT_LEN + 1];	// 8
	BYTE btAcquired;	// 13
};

struct SDHP_BLESSINGBOX_ADDUSER	// C1 7B:03 (16 bytes), 7B:04 spread count (15 bytes)
{
	PBMSG_HEAD2 h;
	char Name[MAX_ACCOUNT_LEN + 1];	// 4
	BYTE btSpread;	// F
};

struct BLESSINGBOX_RANKING	// 100 bytes, DataServer 14002B050
{
	char szFirstName[5][MAX_ACCOUNT_LEN + 1];	// 0: the first 5 that got the skill
	char szSpreaderName[3][MAX_ACCOUNT_LEN + 1];	// 55: the 3 best spreaders
	int iSpreadCount[3];	// 88
};

struct SDHP_BLESSINGBOX_RANKING	// C1 7B:05 (8 bytes) / answer 108 bytes
{
	PBMSG_HEAD2 h;
	int aIndex;	// 4
	BLESSINGBOX_RANKING Ranking;	// 8
};

struct PMSG_BLESSINGBOX_RANKING	// C1 C3:36, 104 bytes
{
	PBMSG_HEAD2 h;
	BLESSINGBOX_RANKING Ranking;	// 4
};

struct PMSG_REQ_BLESSINGBOX_USE_SKILL	// C1 02:2A: target and skill bytes mixed
{
	PBMSG_HEAD2 h;
	BYTE TargetH;	// 4
	BYTE SkillH;	// 5
	BYTE TargetL;	// 6
	BYTE SkillL;	// 7
};

struct PMSG_BLESSINGBOX_TARGET_DESTROY	// C1 06 14 01 {NumberH, NumberL}: the target leaves the caster viewport (dump 1402C2A35)
{
	PBMSG_COUNT h;
	PMSG_VIEWPORTDESTROY Target;	// 4
};
#pragma pack ()

static_assert(sizeof(SDHP_BLESSINGBOX_RANKING) == 108, "SDHP_BLESSINGBOX_RANKING");
static_assert(sizeof(PMSG_BLESSINGBOX_RANKING) == 104, "PMSG_BLESSINGBOX_RANKING");

CBlessingBoxEvent::CBlessingBoxEvent()
{
	this->m_bLoaded = false;
	this->m_bEnable = false;
	this->m_bRegenRequested = false;
	this->m_iMinLevel = 100;
	this->m_iMaxLevel = 0;
	this->m_sMinVipLevel = -1;
	this->m_iMinReset = 0;
	this->m_iMinGrandReset = 0;
	this->m_bSpread = true;
	this->m_iEffectValue = 35;
	this->m_iEffectTime = 1800;
	this->m_iMonsterType = -1;
	this->m_iResetRegen = 1;
	this->m_iItemBagID = 900;
	this->m_cServerSpawn = -1;
	memset(this->m_iMapEnable, 0, sizeof(this->m_iMapEnable));
}

CBlessingBoxEvent::~CBlessingBoxEvent()
{
}

// dump 1402C1BB0
void CBlessingBoxEvent::Load(LPSTR szFile)
{
	this->m_bLoaded = false;
	this->m_bEnable = false;
	this->m_vtSpawn.clear();
	memset(this->m_iMapEnable, 0, sizeof(this->m_iMapEnable));

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		g_Log.MsgBox("[Blessing Box Event] Error loading %s file [%s]", szFile, res.description());
		return;
	}

	pugi::xml_node main = file.child("BlessingBox");
	this->m_bEnable = main.attribute("Enable").as_bool(false);
	this->m_iMinLevel = main.attribute("MinLevel").as_int(0);

	if (strcmp(main.attribute("MaxLevel").as_string(""), "MAX") == 0)
	{
		this->m_iMaxLevel = g_ConfigRead.data.common.UserMaxLevel + g_ConfigRead.data.common.MLUserMaxLevel;
	}
	else
	{
		this->m_iMaxLevel = main.attribute("MaxLevel").as_int(0);
	}

	this->m_sMinVipLevel = main.attribute("MinVipLevel").as_int(0);
	this->m_iMinReset = main.attribute("MinReset").as_int(0);
	this->m_iMinGrandReset = main.attribute("MinGrandReset").as_int(0);

	pugi::xml_node buff = main.child("Buff");
	this->m_bSpread = buff.attribute("Spread").as_bool(false);
	this->m_iEffectValue = buff.attribute("EffectValue").as_int(0);
	this->m_iEffectTime = buff.attribute("EffectTime").as_int(0);

	for (pugi::xml_node map = buff.child("Map"); map; map = map.next_sibling())
	{
		int iMap = map.attribute("Number").as_int(0);

		if (MAX_MAP_RANGE(iMap))
		{
			this->m_iMapEnable[iMap] = map.attribute("Enable").as_int(1);
		}
	}

	pugi::xml_node monster = main.child("Monster");
	this->m_iMonsterType = monster.attribute("Type").as_int(0);
	this->m_iResetRegen = monster.attribute("ResetRegen").as_int(0);
	this->m_iItemBagID = monster.attribute("ItemBagID").as_int(0);

	for (pugi::xml_node spawn = monster.child("Spawn"); spawn; spawn = spawn.next_sibling())
	{
		BLESSINGBOX_SPAWN Spawn;
		Spawn.wMapNumber = spawn.attribute("MapNumber").as_int(0);
		Spawn.btStartX = spawn.attribute("StartX").as_int(0);
		Spawn.btStartY = spawn.attribute("StartY").as_int(0);
		Spawn.btEndX = spawn.attribute("EndX").as_int(0);
		Spawn.btEndY = spawn.attribute("EndY").as_int(0);
		Spawn.btDir = spawn.attribute("Dir").as_int(0);
		this->m_vtSpawn.push_back(Spawn);
	}

	// a ServerSpawnSet value for this server code forces the regen flag once, then the file is saved back with -1
	bool bSave = false;

	for (pugi::xml_node server = main.child("ServerSpawnSet").child("Server"); server; server = server.next_sibling())
	{
		if (server.attribute("Code").as_int(0) == g_ConfigRead.server.GetGameServerCode())
		{
			int iEnable = server.attribute("Enable").as_int(0);

			if (iEnable != -1)
			{
				this->m_cServerSpawn = iEnable;

				if (iEnable != 0)
				{
					server.attribute("Enable").set_value(-1);
					bSave = true;
				}
			}
		}
	}

	if (bSave == true)
	{
		file.save_file(szFile, "\t");
	}

	this->m_bLoaded = true;
}

// dump 1402C30A0: an instance map of the instance server (MAX_MAP_RANGE 140508A60, 14043D390) uses its base map (MapC +0xCC4)
bool CBlessingBoxEvent::IsBuffMap(int iMapNumber)
{
	if (MAX_MAP_RANGE(iMapNumber) == FALSE)
	{
		return false;
	}

	iMapNumber = g_MapAttr.GetBaseMap(iMapNumber);

	if (iMapNumber >= MAX_NUMBER_MAP)	// guard: an instance slot without its instance object keeps its own number
	{
		return false;
	}

	return this->m_iMapEnable[iMapNumber] == 1;
}

// S22 IGC.GameServer_R_dump.exe sub_1402C3060 (TimerProcQueue 140539105, each second while not requested and the DataServer is
// connected): the ServerSpawnSet regen flag (1402C22D0) then the regen request 7B:00 (1402C2200), then the requested flag
void CBlessingBoxEvent::GDReqRegenInfo()
{
	if (this->m_bRegenRequested == true)
	{
		return;
	}

	this->m_bRegenRequested = true;

	if (this->m_bEnable == false || g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE)
	{
		return;
	}

	if (this->m_cServerSpawn != -1)
	{
		this->GDReqSaveRegen(this->m_cServerSpawn);
	}

	SDHP_BLESSINGBOX_REGEN pMsg;
	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0x7B, 0x00, 8);
	pMsg.iServerCode = g_ConfigRead.server.GetGameServerCode();
	wsDataCli.DataSend((char *)&pMsg, 8);
}

void CBlessingBoxEvent::GDReqSaveRegen(BYTE btRegen)
{
	if (this->m_bEnable == false || g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE)
	{
		return;
	}

	SDHP_BLESSINGBOX_REGEN pMsg;
	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0x7B, 0x01, sizeof(pMsg));
	pMsg.iServerCode = g_ConfigRead.server.GetGameServerCode();
	pMsg.btRegen = btRegen;
	wsDataCli.DataSend((char *)&pMsg, sizeof(pMsg));
}

void CBlessingBoxEvent::DGAnsRegenInfo(LPBYTE aRecv)
{
	SDHP_BLESSINGBOX_REGEN * lpMsg = (SDHP_BLESSINGBOX_REGEN *)aRecv;

	if (lpMsg->iServerCode != g_ConfigRead.server.GetGameServerCode())
	{
		return;
	}

	if (lpMsg->btRegen == 0)
	{
		g_Log.Add("[BlessingBoxEvent] Monster Regen OFF.");
		return;
	}

	int iCount = this->SpawnMonsters();

	if (iCount == -1)
	{
		g_Log.Add("[BlessingBoxEvent] Monster Regen Error.");
	}
	else
	{
		g_Log.Add("[BlessingBoxEvent] Monster Regen OK. [Count:%d]", iCount);
	}

	if (this->m_iResetRegen == 1)
	{
		this->GDReqSaveRegen(0);
	}
}

int CBlessingBoxEvent::SpawnMonsters()
{
	int iCount = 0;

	for (std::vector<BLESSINGBOX_SPAWN>::iterator it = this->m_vtSpawn.begin(); it != this->m_vtSpawn.end(); it++)
	{
		if (MAX_MAP_RANGE(it->wMapNumber) == FALSE || it->btEndX <= it->btStartX || it->btEndY <= it->btStartY)
		{
			continue;
		}

		int iIndex = gObjAddMonster(it->wMapNumber);

		if (iIndex < 0)
		{
			return -1;
		}

		LPOBJ lpObj = &gObj[iIndex];
		gObjSetMonster(iIndex, this->m_iMonsterType);
		lpObj->MapNumber = it->wMapNumber;
		lpObj->X = it->btStartX;
		lpObj->Y = it->btStartY;

		for (int n = 0; n < 100; n++)
		{
			int x = it->btStartX + rand() % (it->btEndX - it->btStartX);
			int y = it->btStartY + rand() % (it->btEndY - it->btStartY);

			if ((MapC[lpObj->MapNumber].GetAttr(x, y) & 0x0D) == 0)
			{
				lpObj->X = x;
				lpObj->Y = y;
				break;
			}
		}

		lpObj->TX = lpObj->X;
		lpObj->TY = lpObj->Y;
		lpObj->m_OldX = lpObj->X;
		lpObj->m_OldY = lpObj->Y;
		lpObj->StartX = (BYTE)lpObj->X;
		lpObj->StartY = (BYTE)lpObj->Y;
		lpObj->Dir = (it->btDir == -1) ? rand() % 8 : it->btDir;
		lpObj->m_PosNum = -1;
		iCount++;
	}

	return iCount;
}

void CBlessingBoxEvent::OnCharacterLoad(int aIndex)
{
	if (this->m_bEnable == false || g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE)
	{
		return;
	}

	GSProtocol.GCSendEventBanner(aIndex, BLESSINGBOX_EVENT_BANNER);
	this->GDReqUserInfo(aIndex);
}

void CBlessingBoxEvent::GDReqUserInfo(int aIndex)
{
	SDHP_BLESSINGBOX_USER pMsg;
	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0x7B, 0x02, sizeof(pMsg));
	pMsg.aIndex = aIndex;
	memcpy(pMsg.Name, gObj[aIndex].Name, MAX_ACCOUNT_LEN);
	wsDataCli.DataSend((char *)&pMsg, sizeof(pMsg));
}

void CBlessingBoxEvent::DGAnsUserInfo(LPBYTE aRecv)
{
	SDHP_BLESSINGBOX_USER * lpMsg = (SDHP_BLESSINGBOX_USER *)aRecv;

	if (ObjectMaxRange(lpMsg->aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[lpMsg->aIndex];

	if (strncmp(lpObj->Name, lpMsg->Name, MAX_ACCOUNT_LEN) != 0)
	{
		g_Log.Add("[BlessingBoxEvent][DGAnsBlessingBoxUserInfo] Name is MisMatch");
		return;
	}

	if (lpObj->Connected < PLAYER_LOGGED || lpObj->Type != OBJ_USER)
	{
		return;
	}

	if (lpMsg->btAcquired == 0)
	{
		g_Log.Add("[BlessingBoxEvent][%s][%s] User Not Acquired Blessing of Experience Skill.", lpObj->AccountID, lpObj->Name);
		return;
	}

	this->GiveSkill(lpMsg->aIndex, true, true);
}

// S22 IGC.GameServer_R_dump.exe sub_1402C24A0: C1 7B:03, 16 bytes, name (11 bytes) and spread flag to the DataServer
void CBlessingBoxEvent::GDReqAddUser(int aIndex, bool bSpread)
{
	SDHP_BLESSINGBOX_ADDUSER pMsg;
	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0x7B, 0x03, sizeof(pMsg));
	memcpy(pMsg.Name, gObj[aIndex].Name, MAX_ACCOUNT_LEN);
	pMsg.btSpread = bSpread;
	wsDataCli.DataSend((char *)&pMsg, sizeof(pMsg));
}

void CBlessingBoxEvent::GDReqIncSpread(int aIndex)
{
	SDHP_BLESSINGBOX_ADDUSER pMsg;
	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0x7B, 0x04, 15);
	memcpy(pMsg.Name, gObj[aIndex].Name, MAX_ACCOUNT_LEN);
	wsDataCli.DataSend((char *)&pMsg, 15);
}

void CBlessingBoxEvent::GCSendSkillResult(int aIndex, BYTE btResult)
{
	PMSG_RESULT pMsg;

	PHeadSubSetB((LPBYTE)&pMsg, 0xC3, 0x12, sizeof(pMsg));
	pMsg.result = btResult;
	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

// bLoaded: the DataServer says the character already has it (no save, no message)
bool CBlessingBoxEvent::GiveSkill(int aIndex, bool bSpread, bool bLoaded)
{
	if (ObjectMaxRange(aIndex) == false || gObj[aIndex].Type != OBJ_USER)
	{
		return false;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (gObjGetMagicSearch(lpObj, BLESSINGBOX_SKILL) != NULL)
	{
		g_Log.Add("[BlessingBoxEvent][%s][%s] Blessing of Experience Skill already exists", lpObj->AccountID, lpObj->Name);
		return false;
	}

	int iLevel = lpObj->Level + (g_ConfigRead.calc.NotAddMasterLevelToLevel == true ? 0 : lpObj->m_PlayerData->MasterLevel);	// dump 1402C2ECB

	if (iLevel < this->m_iMinLevel || iLevel > this->m_iMaxLevel)
	{
		this->GCSendSkillResult(aIndex, 2);
		return false;
	}

	// dump 1402C2F14..1402C2F4A: the VIP level of the character (1404B65F0, -1 without a VIP entry) against MinVipLevel (-1 any
	// player), the text 823 with the name of the required VIP level (1404B6740)
	if (g_VipSystem.GetVipLevel(lpObj->m_PlayerData->VipType) < this->m_sMinVipLevel)
	{
		MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 823), g_VipSystem.GetVipName(lpObj->m_iLangID, this->m_sMinVipLevel));
		return false;
	}

	// dump 1402C2F7C..1402C2FB7: texts 824 / 825 with the required resets / grand resets
	if (lpObj->m_PlayerData->m_iResets < this->m_iMinReset)
	{
		MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 824), this->m_iMinReset);
		return false;
	}

	if (lpObj->m_PlayerData->m_iGrandResets < this->m_iMinGrandReset)
	{
		MsgOutput(aIndex, Lang.GetText(lpObj->m_iLangID, 825), this->m_iMinGrandReset);
		return false;
	}

	int iPos = gObjMagicAdd(lpObj, BLESSINGBOX_SKILL, 0);

	if (iPos < 0)
	{
		g_Log.Add("[BlessingBoxEvent][%s][%s] Fail - Add Blessing of Experience Skill", lpObj->AccountID, lpObj->Name);
		return false;
	}

	g_Log.Add("[BlessingBoxEvent][%s][%s] Add Blessing of Experience Skill", lpObj->AccountID, lpObj->Name);
	GSProtocol.GCMagicListOneSend(aIndex, iPos, BLESSINGBOX_SKILL, 0, 0, 0);

	if (bLoaded == false)
	{
		this->GDReqAddUser(aIndex, bSpread);
		this->GCSendSkillResult(aIndex, 1);
	}

	return true;
}

void CBlessingBoxEvent::MonsterDie(LPOBJ lpObj, LPOBJ lpKiller)
{
	if (this->m_bEnable == false || lpObj->Class != this->m_iMonsterType || lpKiller->Type != OBJ_USER)
	{
		return;
	}

	if (this->m_iItemBagID > -1)
	{
		g_BagManager.SearchAndUseBag(lpKiller->m_Index, BAG_EVENT, this->m_iItemBagID, lpObj->m_Index);
	}

	this->GiveSkill(lpKiller->m_Index, false, false);
}

// 02:2A, dump 1402C2780: the event enable flag is read only at the skill 298 step; any target object (the skill of the target
// is given only to users by GiveSkill)
void CBlessingBoxEvent::CGReqUseSkill(BYTE * aRecv, int aIndex)
{
	if (ObjectMaxRange(aIndex) == false)
	{
		return;
	}

	PMSG_REQ_BLESSINGBOX_USE_SKILL * lpMsg = (PMSG_REQ_BLESSINGBOX_USE_SKILL *)aRecv;
	WORD wSkill = MAKE_NUMBERW(lpMsg->SkillH, lpMsg->SkillL);
	int iTarget = MAKE_NUMBERW(lpMsg->TargetH, lpMsg->TargetL);

	if (ObjectMaxRange(iTarget) == false)
	{
		g_Log.Add("error :%s %d %d", __FILE__, __LINE__, iTarget);
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	LPOBJ lpTargetObj = &gObj[iTarget];

	// dump 1402C27F9..1402C2A8D: a target that is not logged in leaves the caster viewport (C1 06 14 01) and is logged; a dead
	// logged one is ignored
	if (lpTargetObj->Connected < PLAYER_LOGGED)
	{
		PMSG_BLESSINGBOX_TARGET_DESTROY pMsg;

		PHeadSetB((LPBYTE)&pMsg.h, 0x14, sizeof(pMsg));
		pMsg.h.count = 1;
		pMsg.Target.NumberH = SET_NUMBERH(iTarget);
		pMsg.Target.NumberL = SET_NUMBERL(iTarget);

		IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));

		g_Log.Add("Invalid User CGReqBlessingBoxUseSkill (%s),(%s), userNumber:%d, Live:%d, Connected:%d", lpObj->AccountID, lpObj->Name,
			iTarget, lpTargetObj->Live, lpTargetObj->Connected);
		return;
	}

	if (lpTargetObj->Live == FALSE)
	{
		return;
	}

	// dump 1402C2821: nothing while the caster is leaving the game (CloseCount, obj+0xB)
	if (lpObj->CloseCount >= 0)
	{
		return;
	}

	// dump 1402C282B..1402C2849: a locked account (security check) is ignored unless CustomLockCaoz
	if (lpObj->Type == OBJ_USER && lpObj->m_PlayerData->m_bSecurityCheck == false && g_ConfigRead.data.common.CustomLockCaoz == false)
	{
		return;
	}

	// dump 1402C285B: gObjCheckAttackArea, logged; with bIsIgnorePacketSpeedHackDetect the request stops there
	int iAttackRet = gObjCheckAttackArea(aIndex, iTarget);

	if (iAttackRet != 0)
	{
		g_Log.Add("[%s][%s] Try Attack In Not Attack Area [Protocol] (%s:%d,%d) errortype = %d", lpObj->AccountID, lpObj->Name,
			Lang.GetMap(0, lpObj->MapNumber), lpObj->X, lpObj->Y, iAttackRet);

		if (bIsIgnorePacketSpeedHackDetect)
		{
			return;
		}
	}

	// dump 1402C28D2: users only (for any other object the dump reads an uninitialized magic pointer)
	if (lpObj->Type != OBJ_USER)
	{
		return;
	}

	// dump 1402C28E3 / 1402C292C: the requested skill must be learned and usable by the class
	CMagicInf * lpMagic = gObjGetMagicSearch(lpObj, wSkill);

	if (lpMagic == NULL || MagicDamageC.SkillGetRequireClass(lpObj->Class, lpObj->m_PlayerData->ChangeUP, lpMagic->m_Skill) < 1)
	{
		return;
	}

	// dump 1402C297C..1402C298C: only skill 298 while the event is enabled
	if (lpMagic->m_Skill != BLESSINGBOX_SKILL || this->m_bEnable == false)
	{
		return;
	}

	// dump 1402C29C1: buff 377 with effect type 0, the value and time of the event
	gObjAddBuffEffect(lpTargetObj, BLESSINGBOX_BUFF, 0, this->m_iEffectValue, 0, 0, this->m_iEffectTime);

	if (this->m_bSpread == true && lpObj->m_Index != lpTargetObj->m_Index)
	{
		if (this->GiveSkill(lpTargetObj->m_Index, true, false) == true)
		{
			this->GDReqIncSpread(aIndex);
		}
	}

	GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, lpTargetObj->m_Index, 1);	// dump 1402C29FC
}

// 02:2B -> DataServer 7B:05 (dump 1402C2AC0: users only)
void CBlessingBoxEvent::CGReqRanking(int aIndex)
{
	if (ObjectMaxRange(aIndex) == false || this->m_bEnable == false || g_ConfigRead.server.GetServerType() == SERVER_BATTLECORE ||
		gObj[aIndex].Type != OBJ_USER)
	{
		return;
	}

	SDHP_BLESSINGBOX_RANKING pMsg;
	memset(&pMsg, 0, sizeof(pMsg));
	PHeadSubSetB((LPBYTE)&pMsg, 0x7B, 0x05, 8);
	pMsg.aIndex = aIndex;
	wsDataCli.DataSend((char *)&pMsg, 8);
}

// -> client C3:36, 104 bytes
void CBlessingBoxEvent::DGAnsRanking(LPBYTE aRecv)
{
	SDHP_BLESSINGBOX_RANKING * lpMsg = (SDHP_BLESSINGBOX_RANKING *)aRecv;

	if (ObjectMaxRange(lpMsg->aIndex) == false || gObj[lpMsg->aIndex].Type != OBJ_USER || gObj[lpMsg->aIndex].Connected < PLAYER_LOGGED)
	{
		return;
	}

	PMSG_BLESSINGBOX_RANKING pMsg;

	PHeadSubSetB((LPBYTE)&pMsg, 0xC3, 0x36, sizeof(pMsg));
	pMsg.Ranking = lpMsg->Ranking;
	IOCP.DataSend(lpMsg->aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}
