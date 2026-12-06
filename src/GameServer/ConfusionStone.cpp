//////////////////////////////////////////////////////////////////////
// ConfusionStone.cpp
#include "stdafx.h"
#include "ConfusionStone.h"
#include "user.h"
#include "protocol.h"
#include "TLog.h"
#include "GameMain.h"
#include "MagicInf.h"
#include "BuffEffectSlot.h"
#include "PartyClass.h"
#include "FormulaData.h"
#include "MonsterAttr.h"
#include "configread.h"
#include "MagicDamage.h"
#include "MasterLevelSkillTreeSystem.h"

CConfusionStone g_ConfusionStone;

CConfusionStone::CConfusionStone()
{
	this->m_iDisappearTime = 60;
	this->m_iMonsterRegenTime = 10;
	this->m_iGiveExpMode = CONFUSION_STONE_EXP_ANY;
}

CConfusionStone::~CConfusionStone()
{
}

void CConfusionStone::Load(LPSTR szFile)
{
	this->m_mapMonster.clear();

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(szFile);

	if (res.status != pugi::status_ok)
	{
		// dump 14009E71D: MsgBox "Error loading %s file [%s]"
		g_Log.MsgBox("Error loading %s file [%s]", szFile, res.description());
		return;
	}

	pugi::xml_node main = file.child("ConfusionStone");

	this->m_iDisappearTime = main.attribute("DisappearTime").as_int(60);
	this->m_iMonsterRegenTime = main.attribute("MonsterRegenTime").as_int(10);
	this->m_iGiveExpMode = main.attribute("GiveExpMode").as_int(CONFUSION_STONE_EXP_ANY);

	// dump 14009E650 / 14009E6A0: per map monster table of 200 entries preset to -1; Number > 199 (unsigned, so negative too) logs
	// Invalid MapNumber and is skipped (14009E803 / 14009E850); MonsterIndex defaults to 0. The dump also calls the virtualized
	// 140508AA0 with the map (14009E80D); emulated, maps 147 and up need the IGC license feature 23 (on in the port), so it
	// filters nothing
	for (pugi::xml_node map = main.child("Map"); map; map = map.next_sibling())
	{
		int iMapNumber = map.attribute("Number").as_int(0);

		if ((unsigned int)iMapNumber > MAX_NUMBER_MAP - 1)
		{
			g_Log.MsgBox("[ConfusionStone][%s] Invalid MapNumber [%d]", szFile, iMapNumber);
			continue;
		}

		this->m_mapMonster[iMapNumber] = map.attribute("MonsterIndex").as_int(0);
	}

	// dump 14009E892
	g_Log.Add("[ConfusionStone][%s] File load OK", szFile);
}

int CConfusionStone::GetMapMonster(int iMapNumber)
{
	std::map<int, int>::iterator it = this->m_mapMonster.find(iMapNumber);
	return it == this->m_mapMonster.end() ? -1 : it->second;
}

bool CConfusionStone::HasStone(int aIndex)
{
	return this->FindByOwner(aIndex) != NULL;
}

CONFUSION_STONE_INFO * CConfusionStone::FindByOwner(int aIndex)
{
	for (size_t i = 0; i < this->m_vtStone.size(); i++)
	{
		if (this->m_vtStone[i].iOwner == aIndex)
		{
			return &this->m_vtStone[i];
		}
	}

	return NULL;
}

CONFUSION_STONE_INFO * CConfusionStone::FindByMonster(int aIndex)
{
	for (size_t i = 0; i < this->m_vtStone.size(); i++)
	{
		if (this->m_vtStone[i].iMonster == aIndex)
		{
			return &this->m_vtStone[i];
		}
	}

	return NULL;
}

bool CConfusionStone::IsOwnerParty(int iOwner, int aIndex)
{
	if (iOwner == aIndex)
	{
		return true;
	}

	if (ObjectMaxRange(iOwner) == false || gObj[iOwner].PartyNumber < 0)
	{
		return false;
	}

	return gObj[iOwner].PartyNumber == gObj[aIndex].PartyNumber;
}

bool CConfusionStone::UseSkill(int aIndex, CMagicInf * lpMagic)
{
	if (ObjectMaxRange(aIndex) == false)
	{
		return false;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (gObjCheckUsedBuffEffect(lpObj, BUFFTYPE_CONFUSION_STONE) == TRUE || this->FindByOwner(aIndex) != NULL)
	{
		return false;
	}

	// one stone for the whole party
	if (lpObj->PartyNumber >= 0)
	{
		for (int i = 0; i < MAX_USER_IN_PARTY; i++)
		{
			int iMember = gParty.m_PartyS[lpObj->PartyNumber].Number[i];

			if (iMember >= 0 && iMember != aIndex && this->FindByOwner(iMember) != NULL)
			{
				GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aIndex, FALSE);
				return false;
			}
		}
	}

	if ((MapC[lpObj->MapNumber].GetAttr(lpObj->X, lpObj->Y) & 1) != 0)	// safe zone
	{
		GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aIndex, FALSE);
		return false;
	}

	int iMonsterClass = this->GetMapMonster(lpObj->MapNumber);
	short x = lpObj->X;
	short y = lpObj->Y;

	if (iMonsterClass == -1 || gMAttr.GetAttr(CONFUSION_STONE_CLASS) == NULL)
	{
		GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aIndex, FALSE);
		return false;
	}

	MapC[lpObj->MapNumber].GetRandomLengthPos(x, y, 2);

	if ((MapC[lpObj->MapNumber].GetAttr(x, y) & 4) != 0)
	{
		GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aIndex, FALSE);
		return false;
	}

	int iStone = gObjAddCallMon();

	if (iStone < 0)
	{
		GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aIndex, FALSE);
		return false;
	}

	LPOBJ lpStone = &gObj[iStone];

	lpStone->MapNumber = lpObj->MapNumber;
	lpStone->X = x;
	lpStone->Y = y;
	lpStone->TX = x;
	lpStone->TY = y;
	lpStone->MTX = x;
	lpStone->MTY = y;
	lpStone->StartX = (BYTE)x;
	lpStone->StartY = (BYTE)y;
	lpStone->m_PosNum = -1;

	if (gObjSetMonster(iStone, CONFUSION_STONE_CLASS) == FALSE)
	{
		g_Log.Add("[Alchemist][%s][%s][CONFUSIONSTONE] Use Fail!! MonsterClass : [%d], MonsterIndex : [%d], Map[%d], X[%d], Y[%d]",
			lpObj->AccountID, lpObj->Name, CONFUSION_STONE_CLASS, iStone, lpObj->MapNumber, x, y);
		gObjDel(iStone);
		GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aIndex, FALSE);
		return false;
	}

	lpStone->Level = 2;
	lpStone->Dir = rand() % 8;
	lpStone->m_RecallMon = aIndex;	// owner (dump +4360)
	lpStone->m_iPentagramMainAttribute = lpObj->m_iPentagramMainAttribute;

	double dArg = lpObj->m_PlayerData->Vitality + lpObj->AddVitality;
	double dRate = 100.0;
	g_FormulaData.GetValue(FORMULA_TYPE_CHARACTER, 57, &dArg, 1, dRate);

	int iRate = (int)dRate;

	if (lpMagic->m_Skill == 906)	// Mastery: + its master value
	{
		iRate = (int)(g_MasterLevelSkillTreeSystem.GetMasterSkillValue(MagicDamageC.SkillGet(906), lpMagic->m_Level) + (float)iRate);
	}

	int iRegenTime = (lpMagic->m_Skill == 2090) ? this->m_iMonsterRegenTime : this->m_iMonsterRegenTime / 2;	// 905 / 906: half

	CONFUSION_STONE_INFO Info;
	Info.iStone = iStone;
	Info.iOwner = aIndex;
	Info.iMonster = -1;
	Info.iMonsterClass = iMonsterClass;
	Info.iRate = min(iRate, 100);
	Info.iElement = lpObj->m_iPentagramMainAttribute;
	Info.iRegenTime = iRegenTime;
	Info.i64EndTick = GetTickCount64() + this->m_iDisappearTime * 1000;
	Info.i64NextSpawnTick = GetTickCount64() + iRegenTime * 1000 * 2 - 2000;	// dump 1405A5BD4 base now - 2 s + regen, spawn at base + regen (1405A6059)
	Info.i64DeadTick = 0;
	this->m_vtStone.push_back(Info);

	gObjAddBuffEffect(lpObj, BUFFTYPE_CONFUSION_STONE, 0, 0, 0, 0, MagicDamageC.GetSkillKeepTime(lpMagic->m_Skill) / 1000);	// dump 1405061D0
	GSProtocol.GCMagicAttackNumberSend(lpObj, lpMagic->m_Skill, aIndex, TRUE);

	g_Log.Add("[Alchemist][%s][%s][CONFUSIONSTONE] Use Success!! MonsterClass : [%d], MonsterIndex : [%d], Map[%d], X[%d], Y[%d]",
		lpObj->AccountID, lpObj->Name, CONFUSION_STONE_CLASS, iStone, lpStone->MapNumber, lpStone->X, lpStone->Y);
	return true;
}

// dump 1405A6000: the monster of the stone on a free spot near it; the rate scales its experience level (no spawn chance),
// its element follows the stone element when the monster has one
void CConfusionStone::SpawnMonster(CONFUSION_STONE_INFO & Info)
{
	LPOBJ lpStone = &gObj[Info.iStone];
	BYTE x = (BYTE)lpStone->X;
	BYTE y = (BYTE)lpStone->Y;

	if (gObjGetRandomFreeLocation(lpStone->MapNumber, x, y, 2, 2, 30) == FALSE)
	{
		return;
	}

	int iMonster = gObjAddMonster(lpStone->MapNumber);

	if (iMonster < 0)
	{
		return;
	}

	LPOBJ lpMonster = &gObj[iMonster];

	lpMonster->X = x;
	lpMonster->Y = y;
	lpMonster->m_PosNum = -1;
	lpMonster->MTX = x;
	lpMonster->MTY = y;
	lpMonster->TX = x;
	lpMonster->TY = y;
	lpMonster->StartX = x;
	lpMonster->StartY = y;
	lpMonster->MapNumber = lpStone->MapNumber;
	lpMonster->Dir = 1;

	if (gObjSetMonster(iMonster, Info.iMonsterClass) == FALSE)	// the dump ignores the result
	{
		gObjDel(iMonster);
		return;
	}

	lpMonster->m_Attribute = 60;
	lpMonster->MaxRegenTime = 0;	// dump obj+0x908 (see GMMng.cpp:4534)
	lpMonster->Dir = rand() % 8;
	lpMonster->m_iExpLevel = Info.iRate * lpMonster->m_iExpLevel / 100;	// dump obj+0x106C

	if (lpMonster->m_iPentagramMainAttribute > 0)
	{
		static const int s_Element[6] = { 0, 5, 1, 2, 3, 4 };

		if (Info.iElement >= 1 && Info.iElement <= 5)
		{
			lpMonster->m_iPentagramMainAttribute = s_Element[Info.iElement];
		}
	}

	Info.iMonster = iMonster;
}

void CConfusionStone::Remove(CONFUSION_STONE_INFO & Info)
{
	if (ObjectMaxRange(Info.iMonster) == true && gObj[Info.iMonster].Class == Info.iMonsterClass)
	{
		gObjDel(Info.iMonster);
	}

	if (ObjectMaxRange(Info.iStone) == true && gObj[Info.iStone].Class == CONFUSION_STONE_CLASS)
	{
		gObjDel(Info.iStone);
	}

	g_Log.Add("[Alchemist][ConfusionStoneTimeout] FieldClass : [%d], FieldIndex : [%d]", CONFUSION_STONE_CLASS, Info.iStone);
}

void CConfusionStone::Run()
{
	ULONGLONG i64Now = GetTickCount64();

	for (std::vector<CONFUSION_STONE_INFO>::iterator it = this->m_vtStone.begin(); it != this->m_vtStone.end();)
	{
		CONFUSION_STONE_INFO & Info = *it;
		LPOBJ lpStone = &gObj[Info.iStone];
		bool bOwner = ObjectMaxRange(Info.iOwner) == true && gObj[Info.iOwner].Connected == PLAYER_PLAYING && gObj[Info.iOwner].MapNumber == lpStone->MapNumber;

		if (i64Now >= Info.i64EndTick || bOwner == false || lpStone->Class != CONFUSION_STONE_CLASS || lpStone->Live == FALSE)
		{
			this->Remove(Info);
			it = this->m_vtStone.erase(it);
			continue;
		}

		if (Info.iMonster != -1 && (ObjectMaxRange(Info.iMonster) == false || gObj[Info.iMonster].Class != Info.iMonsterClass))
		{
			Info.iMonster = -1;
		}

		if (Info.iMonster != -1 && gObj[Info.iMonster].Live == FALSE && Info.i64DeadTick != 0 && i64Now - Info.i64DeadTick >= 2000)
		{
			gObjDel(Info.iMonster);
			Info.iMonster = -1;
			Info.i64DeadTick = 0;
		}

		if (Info.iMonster == -1 && i64Now >= Info.i64NextSpawnTick)
		{
			this->SpawnMonster(Info);
			Info.i64NextSpawnTick = i64Now + Info.iRegenTime * 1000;
		}

		it++;
	}
}

void CConfusionStone::MonsterDie(LPOBJ lpMonster)
{
	CONFUSION_STONE_INFO * lpInfo = this->FindByMonster(lpMonster->m_Index);

	if (lpInfo == NULL)
	{
		return;
	}

	// the stone removes the dead monster and makes the next one its regen time later
	lpInfo->i64DeadTick = GetTickCount64();
	lpInfo->i64NextSpawnTick = lpInfo->i64DeadTick + lpInfo->iRegenTime * 1000;
}

bool CConfusionStone::IsVisible(LPOBJ lpViewer, LPOBJ lpObj)
{
	if (lpObj->Type != OBJ_MONSTER || lpObj->Class != CONFUSION_STONE_CLASS)
	{
		return true;
	}

	int iOwner = lpObj->m_RecallMon;

	if (ObjectMaxRange(iOwner) == false || gObj[iOwner].Type != OBJ_USER || lpViewer->Type != OBJ_USER)
	{
		return false;
	}

	return this->IsOwnerParty(iOwner, lpViewer->m_Index);
}

bool CConfusionStone::CanGetExp(LPOBJ lpMonster, LPOBJ lpObj)
{
	if (this->m_iGiveExpMode == CONFUSION_STONE_EXP_ANY)
	{
		return true;
	}

	CONFUSION_STONE_INFO * lpInfo = this->FindByMonster(lpMonster->m_Index);

	if (lpInfo == NULL)
	{
		return true;
	}

	if (this->m_iGiveExpMode == CONFUSION_STONE_EXP_CASTER)
	{
		return lpObj->m_Index == lpInfo->iOwner;
	}

	return this->IsOwnerParty(lpInfo->iOwner, lpObj->m_Index);
}
