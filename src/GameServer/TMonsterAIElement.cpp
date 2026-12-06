// TMonsterAIElement.cpp: implementation of the TMonsterAIElement class.
//	GS-N	1.00.18	JPN	0x0055D120	-	Completed
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "GodOfDarkness.h"
#include "TMonsterAIElement.h"
#include "TMonsterAIGroup.h"
#include "TMonsterSkillManager.h"
#include "TMonsterSkillUnit.h"
#include "TMonsterAIUtil.h"
#include "CrywolfUtil.h"
#include "KanturuUtil.h"
#include "KanturuMonsterMng.h"
#include "TLog.h"
#include "Gamemain.h"
#include "winutil.h"
#include "BuffEffectSlot.h"
#include "configread.h"

static CKanturuUtil KANTURU_UTIL;

bool TMonsterAIElement::s_bDataLoad = FALSE;
TMonsterAIElement TMonsterAIElement::s_MonsterAIElementArray[MAX_AI_ELEMENT];
TMonsterAIMovePath TMonsterAIElement::s_MonsterAIMovePath[MAX_NUMBER_MAP];

static CCrywolfUtil UTIL;
static TMonsterAIUtil MONSTER_UTIL;
//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

TMonsterAIElement::TMonsterAIElement()
{
	this->Reset();
}

TMonsterAIElement::~TMonsterAIElement()
{

}

void TMonsterAIElement::Reset()
{
	this->m_iElementClass = -1;
	this->m_iElementType = -1;
	this->m_iElementNumber = -1;
	this->m_iSuccessRate = -1;
	this->m_iDelayTime = -1;
	this->m_iTargetType = -1;
	this->m_iX = -1;
	this->m_iY = -1;
	memset(this->m_szElementName, 0, sizeof(this->m_szElementName));
}



// S22 IGC.GameServer_R_dump.exe sub_1406439F0: element catalog and per-map MovePath owners34/122.
// Local correction: bound names to the existing50-byte destination; native140643B50 copies untilNUL without a limit.
BOOL TMonsterAIElement::LoadData(LPSTR lpszFileName)
{
	TMonsterAIElement::s_bDataLoad = FALSE;

	if (lpszFileName == NULL || strcmp(lpszFileName, "") == 0)
	{
		g_Log.MsgBox("[Monster AI Element] - File load error : File Name Error");
		return FALSE;
	}

	try
	{
		pugi::xml_document file;
		pugi::xml_parse_result res = file.load_file(lpszFileName);

		if (res.status != pugi::status_ok)
		{
			g_Log.MsgBox("[Monster AI Element] - Can't Load %s (%s)", lpszFileName, res.description());
			return FALSE;
		}

		TMonsterAIElement::DelAllAIElement();

		pugi::xml_node main = file.child("MonsterAI");

		for (pugi::xml_node element = main.child("Element"); element; element = element.next_sibling())
		{
			char szElementName[50] = {0};
			strncpy_s(szElementName, sizeof(szElementName), element.attribute("Name").as_string(), _TRUNCATE);

			int iElementNumber = element.attribute("Number").as_int();
			int iElementClass = element.attribute("Class").as_int();
			int iElementType = element.attribute("Type").as_int();
			int iSuccessRate = element.attribute("SuccessRate").as_int();
			int iDelayTime = element.attribute("DelayTime").as_int();
			int iTargetType = element.attribute("TargetType").as_int();
			int iX = element.attribute("X").as_int();
			int iY = element.attribute("Y").as_int();

			if (iElementNumber < 0 || iElementNumber >= MAX_AI_ELEMENT)
			{
				g_Log.MsgBox("[Monster AI Element] - ElementNumber(%d) Error (%s) File. ", iElementNumber, lpszFileName);
				continue;
			}

			if (iElementClass < 0 || iElementClass >= MAX_AI_ELEMENT_CLASS)
			{
				g_Log.MsgBox("[Monster AI Element] - ElementClass(%d) Error (%s) File. ", iElementClass, lpszFileName);
				continue;
			}

			TMonsterAIElement *lpElement = &TMonsterAIElement::s_MonsterAIElementArray[iElementNumber];
			lpElement->m_iElementNumber = iElementNumber;
			lpElement->m_iElementClass = iElementClass;
			lpElement->m_iElementType = iElementType;
			lpElement->m_iSuccessRate = iSuccessRate;
			lpElement->m_iDelayTime = iDelayTime;
			lpElement->m_iTargetType = iTargetType;
			lpElement->m_iX = iX;
			lpElement->m_iY = iY;
			memcpy(lpElement->m_szElementName, szElementName, sizeof(szElementName));
		}

		g_Log.AddC(TColor::Red, "[Monster AI Element] - %s file is Loaded", lpszFileName);
		TMonsterAIElement::s_bDataLoad = TRUE;
	}

	catch (DWORD)
	{
		g_Log.MsgBox("[Monster AI Element] - Loading Exception Error (%s) File. ", lpszFileName);
	}

	TMonsterAIElement::s_MonsterAIMovePath[MAP_INDEX_CRYWOLF_FIRSTZONE].LoadData(g_ConfigRead.GetPath("\\Monsters\\AI\\Monster_AI_MovePath.xml"), "CryWolf");
	TMonsterAIElement::s_MonsterAIMovePath[GOD_OF_DARKNESS_MAP].LoadData(g_ConfigRead.GetPath("\\Monsters\\AI\\Monster_AI_MovePath.xml"), "SwampOfDarkness");
	return FALSE;
}



BOOL TMonsterAIElement::DelAllAIElement()
{
	for ( int i=0;i<MAX_AI_ELEMENT;i++)
	{
		TMonsterAIElement::s_MonsterAIElementArray[i].Reset();
	}

	for ( int j=0;j<MAX_NUMBER_MAP;j++)
	{
		TMonsterAIElement::s_MonsterAIMovePath[j].DelAllAIMonsterMovePath();
	}

	return FALSE;
}



// S22 IGC.GameServer_R_dump.exe sub_140643E70 (TMonsterAIUnit::LoadData): unsigned test Number <= 129, so -1 ("no AI
// class" in MonsterAIUnit) also gives NULL; the former -1 exception read s_MonsterAIElementArray[-1]
TMonsterAIElement * TMonsterAIElement::FindAIElement(int iElementNumber)
{
	if ( iElementNumber < 0 || iElementNumber >= MAX_AI_ELEMENT )
	{
		return NULL;
	}

	if ( TMonsterAIElement::s_MonsterAIElementArray[iElementNumber].m_iElementNumber == iElementNumber )
	{
		return &TMonsterAIElement::s_MonsterAIElementArray[iElementNumber];
	}
	return NULL;
}



BOOL TMonsterAIElement::ForceAIElement(int iIndex, int iTargetIndex, TMonsterAIState *pAIState)
{
	LPOBJ lpObj = &gObj[iIndex];

	if ( (rand()%100) > this->m_iSuccessRate )
		return FALSE;

	switch ( this->m_iElementType )
	{
		case MAE_TYPE_COMMON_NORMAL:
			this->ApplyElementCommon(iIndex, iTargetIndex, pAIState);
			break;
		case MAE_TYPE_MOVE_NORMAL:
			this->ApplyElementMove(iIndex, iTargetIndex, pAIState);
			break;
		case MAE_TYPE_MOVE_TARGET:
			this->ApplyElementMoveTarget(iIndex, iTargetIndex, pAIState);
			break;
		case MAE_TYPE_GROUP_MOVE:
			this->ApplyElementGroupMove(iIndex, iTargetIndex, pAIState);
			break;
		case MAE_TYPE_ATTACK_NORMAL:
			this->ApplyElementAttack(iIndex, iTargetIndex, pAIState);
			break;
		case MAE_TYPE_ATTACK_AREA:
			this->ApplyElementAttackArea(iIndex, iTargetIndex, pAIState);
			break;
		case MAE_TYPE_ATTACK_PENETRATION:
			this->ApplyElementAttackPenetration(iIndex, iTargetIndex, pAIState);
			break;
		case MAE_TYPE_HEAL_SELF:
			this->ApplyElementHealSelf(iIndex, iTargetIndex, pAIState);
			break;
		case MAE_TYPE_HEAL_GROUP:
			this->ApplyElementHealGroup(iIndex, iTargetIndex, pAIState);
			break;
		case MAE_TYPE_AVOID_NORMAL:
			this->ApplyElementAvoid(iIndex, iTargetIndex, pAIState);
			break;
		/*case MAE_TYPE_HELP_HP:
			this->ApplyElement(iIndex, iTargetIndex, pAIState);
			break;*/
		/*case MAE_TYPE_HELP_BUFF:
			this->ApplyElement(iIndex, iTargetIndex, pAIState);
			break;*/
		/*case MAE_TYPE_HELP_TARGET:
			this->ApplyElement(iIndex, iTargetIndex, pAIState);
			break;*/
		/*case MAE_TYPE_SPECIAL:
			this->ApplyElement(iIndex, iTargetIndex, pAIState);
			break;*/
		case MAE_TYPE_SPECIAL_SOMMON:
			this->ApplyElementSpecialSommon(iIndex, iTargetIndex, pAIState);
			break;
		case MAE_TYPE_SPECIAL_NIGHTMARE_SUMMON:
			this->ApplyElementNightmareSummon(iIndex, iTargetIndex, pAIState);
			break;
		case MAE_TYPE_SPECIAL_WARP:
			this->ApplyElementNightmareWarp(iIndex, iTargetIndex, pAIState);
			break;
		case MAE_TYPE_SPECIAL_SKILLATTACK:
			this->ApplyElementSkillAttack(iIndex, iTargetIndex, pAIState);
			break;
		case MAE_TYPE_SPECIAL_CHANGEAI:
			this->ApplyElementAIChange(iIndex, iTargetIndex, pAIState);
			break;
		case MAE_TYPE_HEAL_WATER_MONSTER:
			this->ApplyElementHealWaterMonster(iIndex, iTargetIndex, pAIState);
			break;
		/*case MAE_TYPE_EVENT:
			this->ApplyElement(iIndex, iTargetIndex, pAIState);
			break;*/
		case MAE_TYPE_SPECIAL_IMMUNE:
			this->ApplyElementSpecialImmune(iIndex, iTargetIndex, pAIState);
			break;
	}
	return TRUE;
}



BOOL TMonsterAIElement::ApplyElementCommon(int iIndex, int iTargetIndex, TMonsterAIState * pAIState)
{
	return FALSE;
}

BOOL TMonsterAIElement::ApplyElementMove(int iIndex, int iTargetIndex, TMonsterAIState * pAIState)
{
	LPOBJ lpObj = &gObj[iIndex];
	UTIL.SendCrywolfChattingMsg(iIndex, "Element-이동");

	if ( lpObj->PathStartEnd )
		return FALSE;

	BOOL bFindXY = FALSE;

	if ( pAIState->m_iTransitionType == 2 )
		bFindXY = MONSTER_UTIL.GetXYToChase(lpObj);
	else
		bFindXY = MONSTER_UTIL.GetXYToPatrol(lpObj);

	if ( bFindXY )
		MONSTER_UTIL.FindPathToMoveMonster(lpObj, lpObj->MTX, lpObj->MTY, 5, 1);

	return FALSE;
}

// S22 IGC.GameServer_R_dump.exe sub_1406440F0: the instance server refuses this element on an instance map (log + return,
// 1406441A1..1406441F4) and the move path is read from the monster's own map (1406441F5: s_MonsterAIMovePath[MapNumber],
// also for the spot list). The MapNumber < MAX_NUMBER_MAP check is kept: the path array has MAX_NUMBER_MAP entries
BOOL TMonsterAIElement::ApplyElementMoveTarget(int iIndex, int iTargetIndex, TMonsterAIState * pAIState)
{
	LPOBJ lpObj = &gObj[iIndex];
	UTIL.SendCrywolfChattingMsg(iIndex, "Element-타겟이동");

	if ( lpObj->PathStartEnd )
		return FALSE;

	if ( lpObj->X == this->m_iX &&
		 lpObj->Y == this->m_iY )
	{
		this->ApplyElementMove(iIndex, iTargetIndex, pAIState);
		return FALSE;
	}

	BOOL bFindXY = TRUE;
	int iTargetX = this->m_iX;
	int iTargetY = this->m_iY;
	int iTargetDistance = sqrt( static_cast<float>( ((lpObj->X - iTargetX)*(lpObj->X - iTargetX))+ ((lpObj->Y - iTargetY)*(lpObj->Y - iTargetY)) ));

	if ( g_ConfigRead.server.GetServerType() == SERVER_INSTANCE && IS_INSTANCE_MAP(lpObj->MapNumber) )
	{
		g_Log.Add("[INSTANCE][ERROR] Not used ApplyElementMoveTarget, in Instance server area.(%s)(%d)", "TMonsterAIElement.cpp", __LINE__);
		return FALSE;
	}

	if ( lpObj->MapNumber < MAX_NUMBER_MAP && TMonsterAIElement::s_MonsterAIMovePath[lpObj->MapNumber].m_bDataLoad )
	{
		if ( iTargetDistance > 10 )
		{
			int iMinCost = 1000000;
			int iMidX = -1;
			int iMidY = -1;
			int iSpotNum = -1;

			for ( int i=0;i<MAX_MONSTER_AI_MOVE_PATH;i++)
			{
				TMonsterAIMovePathInfo & PathInfo = TMonsterAIElement::s_MonsterAIMovePath[lpObj->MapNumber].m_MovePathInfo[i];
				float fDistX = lpObj->X - PathInfo.m_iPathX;
				float fDistY = lpObj->Y - PathInfo.m_iPathY;
				int iPathSpotDist =  sqrt( (fDistX*fDistX) + (fDistY*fDistY) );

				if ( iPathSpotDist < 20 )
				{
					fDistX = iTargetX - PathInfo.m_iPathX;
					fDistY = iTargetY - PathInfo.m_iPathY;
					int iMidDist = sqrt( (fDistX*fDistX) + (fDistY*fDistY) );

					if ( iMinCost > iMidDist )
					{
						if ( iMidDist )
						{
							iMinCost = iMidDist;
							iMidX = PathInfo.m_iPathX;
							iMidY = PathInfo.m_iPathY;
							iSpotNum = i;
						}
					}
				}
			}

			if ( iMinCost != 1000000 )
			{
				iTargetX = iMidX;
				iTargetY = iMidY;
			}
		}
	}

	if ( bFindXY )
	{
		if ( MONSTER_UTIL.FindPathToMoveMonster(lpObj, iTargetX, iTargetY, 7, FALSE) )
			lpObj->PathStartEnd = 1;
		else
			lpObj->PathStartEnd = 0;
	}

	return FALSE;
}


BOOL TMonsterAIElement::ApplyElementGroupMove(int iIndex, int iTargetIndex, TMonsterAIState * pAIState)
{
	LPOBJ lpObj = &gObj[iIndex];
	UTIL.SendCrywolfChattingMsg(iIndex, "Element-그룹이동");

	if ( lpObj->PathStartEnd )
		return FALSE;

	BOOL bFindXY = FALSE;
	BOOL bFoundLeader = TRUE;
	int iLeaderIndex = -1;
	iLeaderIndex = TMonsterAIGroup::FindGroupLeader(lpObj->m_iGroupNumber);

	if ( iLeaderIndex == -1 || gObj[iLeaderIndex].Live == FALSE )
		bFoundLeader = FALSE;

	if ( bFoundLeader && gObjCalDistance(lpObj, &gObj[iLeaderIndex]) > 6 )
	{
		lpObj->TargetNumber = iLeaderIndex;
		bFindXY = MONSTER_UTIL.GetXYToChase(lpObj);
	}
	else if ( pAIState->m_iTransitionType == 2 )
	{
		bFindXY = MONSTER_UTIL.GetXYToChase(lpObj);
	}
	else
	{
		bFindXY = MONSTER_UTIL.GetXYToPatrol(lpObj);
	}

	if ( bFindXY )
	{
		if ( MONSTER_UTIL.FindPathToMoveMonster(lpObj, lpObj->MTX, lpObj->MTY, 5, TRUE) )
		{

		}
		else
		{
			MONSTER_UTIL.GetXYToPatrol(lpObj);
			MONSTER_UTIL.FindPathToMoveMonster(lpObj, lpObj->MTX, lpObj->MTY, 5, TRUE);
		}
	}

	return FALSE;
}

// S22 IGC.GameServer_R_dump.exe sub_140644B40: ordinary, configured-skill and God of Darkness attacks.
// Local safety correction: validate both indices before resolving their objects; native checks only negative skill targets.
BOOL TMonsterAIElement::ApplyElementAttack(int iIndex, int iTargetIndex, TMonsterAIState *pAIState)
{
	if (ObjectMaxRange(iIndex) == FALSE)
	{
		return FALSE;
	}

	LPOBJ lpObj = &gObj[iIndex];
	bool bGodOfDarkness = g_GodOfDarkness.IsZoneMonster(lpObj->Class);
	BOOL bMonsterSkill = (bGodOfDarkness == false && TMonsterSkillManager::CheckMonsterSkill(lpObj->Class));
	int iTargetNumber = lpObj->TargetNumber;

	if (ObjectMaxRange(iTargetNumber) == FALSE)
	{
		if (bGodOfDarkness || bMonsterSkill)
		{
			lpObj->TargetNumber = -1;
			lpObj->m_ActState.Emotion = 0;
			lpObj->m_ActState.Attack = 0;
			lpObj->m_ActState.Move = 0;
			lpObj->NextActionTime = 1000;
		}

		return FALSE;
	}

	LPOBJ lpTarget = &gObj[iTargetNumber];

	if ((bGodOfDarkness || bMonsterSkill) && (lpTarget->Live == FALSE || lpTarget->Teleport != 0 || lpTarget->Connected <= PLAYER_LOGGED || lpTarget->CloseCount != -1))
	{
		lpObj->TargetNumber = -1;
		lpObj->m_ActState.Emotion = 0;
		lpObj->m_ActState.Attack = 0;
		lpObj->m_ActState.Move = 0;
		lpObj->NextActionTime = 1000;
		return FALSE;
	}

	lpObj->Dir = GetPathPacketDirPos(lpTarget->X - lpObj->X, lpTarget->Y - lpObj->Y);

	if (bGodOfDarkness)
	{
		g_GodOfDarkness.MonsterAttack(lpObj, iTargetNumber);
		return FALSE;
	}

	if (bMonsterSkill)
	{
		if ((rand() % 4) == 0)
		{
			GSProtocol.GCActionSend(lpObj, 0x78, lpObj->m_Index, iTargetNumber);
			gObjAttack(lpObj, lpTarget, 0, 0, 0, 0, 0, 0, 0);
		}
		else
		{
			TMonsterSkillManager::UseMonsterSkill(lpObj->m_Index, iTargetNumber, 0, -1, NULL);
		}

		lpObj->m_ActState.Attack = 0;
		return FALSE;
	}

	PMSG_ATTACK pMsg{};
	pMsg.AttackAction = 0x78;
	pMsg.DirDis = lpObj->Dir;
	pMsg.NumberH = SET_NUMBERH(iTargetNumber);
	pMsg.NumberL = SET_NUMBERL(iTargetNumber);

	GSProtocol.CGAttack(&pMsg, lpObj->m_Index);
	GSProtocol.GCActionSend(lpObj, 0x78, lpObj->m_Index, lpTarget->m_Index);
	gObjAttack(lpObj, lpTarget, 0, 0, 0, 0, 0, 0, 0);
	return FALSE;
}




// S22 IGC.GameServer_R_dump.exe sub_140644E40: random impact point, notification below ten tiles and damage below six.
// Local integration: sequence sign before magnitude as in the native RNG calls; packet type belongs to this header.
BOOL TMonsterAIElement::ApplyElementAttackArea(int iIndex, int iTargetIndex, TMonsterAIState *pAIState)
{
	if (ObjectMaxRange(iIndex) == FALSE)
	{
		return FALSE;
	}

	LPOBJ lpObj = &gObj[iIndex];
	int iSignX = ((rand() % 2) == 0) ? 1 : -1;
	int iTargetX = this->m_iX + (rand() % 5) * iSignX;
	int iSignY = ((rand() % 2) == 0) ? 1 : -1;
	int iTargetY = this->m_iY + (rand() % 5) * iSignY;

	for (int i = g_ConfigRead.server.GetObjectStartUserIndex(); i < g_ConfigRead.server.GetObjectMax(); i++)
	{
		if (gObjIsConnected(i) == FALSE)
		{
			continue;
		}

		LPOBJ lpTarget = &gObj[i];

		if (lpObj->Live == FALSE || lpObj->MapNumber != lpTarget->MapNumber)
		{
			continue;
		}

		int iDistanceX = lpTarget->X - iTargetX;
		int iDistanceY = lpTarget->Y - iTargetY;
		int iTargetDistance = static_cast<int>(sqrt(static_cast<float>(iDistanceX * iDistanceX + iDistanceY * iDistanceY)));

		if (iTargetDistance < 10)
		{
			PMSG_NOTIFY_REGION_MONSTER_ATTACK pMsg{};
			PHeadSubSetB((LPBYTE)&pMsg, S2C_CRYWOLF, S2C_CRYWOLF_ELEMENT_ATTACK_AREA, sizeof(pMsg));
			pMsg.btObjClassH = SET_NUMBERH(lpObj->Class);
			pMsg.btObjClassL = SET_NUMBERL(lpObj->Class);
			pMsg.btSourceX = lpObj->X;
			pMsg.btSourceY = lpObj->Y;
			pMsg.btPointX = iTargetX;
			pMsg.btPointY = iTargetY;

			IOCP.DataSend(lpTarget->m_Index, (LPBYTE)&pMsg, sizeof(pMsg));
		}

		if (iTargetDistance < 6)
		{
			gObjAttack(lpObj, lpTarget, 0, 0, 0, 0, 0, 0, 0);
		}
	}

	return FALSE;
}

// S22 IGC.GameServer_R_dump.exe sub_140645080: use type two against the current living target.
// Local safety correction: native rejects only -1 before dereferencing the target; validate the full index range.
BOOL TMonsterAIElement::ApplyElementAttackPenetration(int iIndex, int iTargetIndex, TMonsterAIState *pAIState)
{
	if (ObjectMaxRange(iIndex) == FALSE)
	{
		return FALSE;
	}

	LPOBJ lpObj = &gObj[iIndex];
	int iTargetNumber = lpObj->TargetNumber;

	if (ObjectMaxRange(iTargetNumber) == FALSE)
	{
		return FALSE;
	}

	LPOBJ lpTarget = &gObj[iTargetNumber];

	if (lpTarget->Live == FALSE)
	{
		return FALSE;
	}

	TMonsterSkillManager::UseMonsterSkill(iIndex, iTargetNumber, 2, -1, NULL);
	return FALSE;
}


BOOL TMonsterAIElement::ApplyElementAvoid(int iIndex, int iTargetIndex, TMonsterAIState * pAIState)
{
	LPOBJ lpObj = &gObj[iIndex];
	UTIL.SendCrywolfChattingMsg(iIndex, "Element-회피");

	BOOL bFindXY = MONSTER_UTIL.GetXYToEascape(lpObj);

	if ( bFindXY )
	{
		MONSTER_UTIL.FindPathToMoveMonster(lpObj, lpObj->MTX, lpObj->MTY, 5, 1);
	}

	return FALSE;
}


BOOL TMonsterAIElement::ApplyElementHealSelf(int iIndex, int iTargetIndex, TMonsterAIState * pAIState)
{
	LPOBJ lpObj = &gObj[iIndex];
	UTIL.SendCrywolfChattingMsg(iIndex, "Element-셀프치료");

	lpObj->Life += lpObj->Life * 20.0f / 100.0f;
	UTIL.SendCrywolfChattingMsg(iIndex, "HP : %d", (int)lpObj->Life);
	//lpObj->m_ViewSkillState |= 8;
	//GCStateInfoSend(lpObj, 1, lpObj->m_ViewSkillState);

	return FALSE;
}


BOOL TMonsterAIElement::ApplyElementHealGroup(int iIndex, int iTargetIndex, TMonsterAIState * pAIState)
{
	LPOBJ lpObj = &gObj[iIndex];
	UTIL.SendCrywolfChattingMsg(iIndex, "Element-그룹치료");
	TMonsterAIGroupMember * pMemb = TMonsterAIGroup::FindGroupMemberToHeal(lpObj->m_Index, lpObj->m_iGroupNumber, lpObj->m_iGroupMemberGuid, 6);

	if ( pMemb )
	{
		LPOBJ lpTargetObj = &gObj[pMemb->m_iObjIndex];

		if ( lpTargetObj->Live == 0 )
			return FALSE;

		TMonsterSkillUnit * lpSkillUnit = NULL;

		if(lpObj->Class == 519)
		{
			TMonsterSkillManager::UseMonsterSkill(iIndex, pMemb->m_iObjIndex, 44, -1, NULL);
		}
		else
		{
			lpSkillUnit = TMonsterSkillManager::FindMonsterSkillUnit(lpObj->m_Index, 21);
		}

		if ( lpSkillUnit )
		{
			lpSkillUnit->RunSkill(iIndex, lpTargetObj->m_Index);
		}

		UTIL.SendCrywolfChattingMsg(iIndex, "그룹치료 HP : %d", (int)lpTargetObj->Life);
		UTIL.SendCrywolfChattingMsg(lpTargetObj->m_Index, "HP : %d", (int)lpTargetObj->Life);
	}

	return FALSE;
}


BOOL TMonsterAIElement::ApplyElementSpecialSommon(int iIndex, int iTargetIndex, TMonsterAIState * pAIState)
{
	LPOBJ lpObj = &gObj[iIndex];
	UTIL.SendCrywolfChattingMsg(iIndex, "Element-특수소환");
	TMonsterAIGroupMember * pMemb = TMonsterAIGroup::FindGroupMemberToSommon(lpObj->m_Index, lpObj->m_iGroupNumber, lpObj->m_iGroupMemberGuid);

	if ( pMemb )
	{
		LPOBJ lpTargetObj = &gObj[pMemb->m_iObjIndex];

		if ( lpTargetObj->Live != 0 )
			return FALSE;

		TMonsterSkillUnit * lpSkillUnit = TMonsterSkillManager::FindMonsterSkillUnit(lpObj->m_Index, 30);

		if ( lpSkillUnit )
		{
			lpSkillUnit->RunSkill(iIndex, lpTargetObj->m_Index);
		}
	}

	return FALSE;
}

BOOL TMonsterAIElement::ApplyElementSpecialImmune(int iIndex, int iTargetIndex, TMonsterAIState * pAIState)
{
	LPOBJ lpObj = &gObj[iIndex];
	
	this->m_iX = 10;
	this->m_iY = 10;

	gObjAddBuffEffect(lpObj, BUFFTYPE_MONSTER_MAGIC_IMMUNE, 0, 0, 0, 0, 10);
	gObjAddBuffEffect(lpObj, BUFFTYPE_MONSTER_MELEE_IMMUNE, 0, 0, 0, 0, 10);

	return FALSE;
}

BOOL TMonsterAIElement::ApplyElementNightmareSummon(int iIndex, int iTargetIndex, TMonsterAIState * pAIState)
{
	LPOBJ lpObj = &gObj[iIndex];

	if ( lpObj->TargetNumber == -1 )
		iTargetIndex = lpObj->m_Index;

	iTargetIndex = lpObj->TargetNumber;

	if (iTargetIndex == -1)
	{
		return FALSE;
	}

	TMonsterSkillUnit * lpSkillUnit = TMonsterSkillManager::FindMonsterSkillUnit(lpObj->m_Index, 30); 

	if (lpSkillUnit)
	{
		GSProtocol.GCUseMonsterSkillSend(&gObj[iIndex], &gObj[iTargetIndex], lpSkillUnit->m_iUnitNumber);

		if (g_ConfigRead.server.GetServerType() != SERVER_CASTLE)
		{
			int iRegenMonster = g_KanturuMonsterMng.SetKanturuMonster(6);
		}
	}

	return FALSE;
}

BOOL TMonsterAIElement::ApplyElementNightmareWarp(int iIndex, int iTargetIndex, TMonsterAIState * pAIState)
{
	LPOBJ lpObj = &gObj[iIndex];

	BYTE x = this->m_iX;
	BYTE y = this->m_iY;

	PMSG_MAGICATTACK_RESULT pAttack;

	PHeadSetBE((unsigned char *)&pAttack,S2C_MAGIC_ATTACK,sizeof(pAttack));
	WORD MagicNumber = 6;
	pAttack.MagicNumberH = HIBYTE(MagicNumber);
	pAttack.MagicNumberL = LOBYTE(MagicNumber);
	pAttack.SourceNumberH = SET_NUMBERH(iIndex);
	pAttack.SourceNumberL = SET_NUMBERL(iIndex);
	pAttack.TargetNumberH = SET_NUMBERH(iIndex);
	pAttack.TargetNumberL = SET_NUMBERL(iIndex);

	if ( lpObj->Type == OBJ_USER )
		IOCP.DataSend(iIndex,(unsigned char *)&pAttack,pAttack.h.size);

	GSProtocol.MsgSendV2(lpObj,(unsigned char*)&pAttack,pAttack.h.size);

	g_Log.AddC(TColor::Pink,  "[%s] Warp [%d,%d] -> [%d,%d]",
		lpObj->Name, lpObj->X, lpObj->Y, x, y);

	gObjTeleportMagicUse(iIndex,x,y);
	lpObj->TargetNumber = -1;

	return FALSE;
}



// S22 IGC.GameServer_R_dump.exe sub_140645500: weighted types zero/one/two and common invalid-target reset.
// Local safety correction: resolve the actor and target only after their index checks.
BOOL TMonsterAIElement::ApplyElementSkillAttack(int iIndex, int iTargetIndex, TMonsterAIState *pAIState)
{
	if (ObjectMaxRange(iIndex) == FALSE)
	{
		return FALSE;
	}

	LPOBJ lpObj = &gObj[iIndex];

	if (TMonsterSkillManager::CheckMonsterSkill(lpObj->Class) == FALSE)
	{
		return FALSE;
	}

	int iTargetNumber = lpObj->TargetNumber;

	if (ObjectMaxRange(iTargetNumber) == FALSE)
	{
		lpObj->TargetNumber = -1;
		lpObj->m_ActState.Emotion = 0;
		lpObj->m_ActState.Attack = 0;
		lpObj->m_ActState.Move = 0;
		lpObj->NextActionTime = 1000;
		return FALSE;
	}

	LPOBJ lpTarget = &gObj[iTargetNumber];

	if (lpTarget->Live == FALSE || lpTarget->Teleport != 0 || lpTarget->Connected <= PLAYER_LOGGED || lpTarget->CloseCount != -1)
	{
		lpObj->TargetNumber = -1;
		lpObj->m_ActState.Emotion = 0;
		lpObj->m_ActState.Attack = 0;
		lpObj->m_ActState.Move = 0;
		lpObj->NextActionTime = 1000;
		return FALSE;
	}

	lpObj->Dir = GetPathPacketDirPos(lpTarget->X - lpObj->X, lpTarget->Y - lpObj->Y);
	int iRate1 = this->m_iTargetType;
	int iRate2 = this->m_iX;
	int iRate3 = this->m_iY;
	int iRandom = rand() % 100;

	if (iRandom < iRate1)
	{
		TMonsterSkillManager::UseMonsterSkill(lpObj->m_Index, iTargetNumber, 0, -1, NULL);
	}
	else if (iRandom < (iRate1 + iRate2))
	{
		TMonsterSkillManager::UseMonsterSkill(lpObj->m_Index, iTargetNumber, 1, -1, NULL);
	}
	else if (iRandom < (iRate1 + iRate2 + iRate3))
	{
		TMonsterSkillManager::UseMonsterSkill(lpObj->m_Index, iTargetNumber, 2, -1, NULL);
	}

	lpObj->m_ActState.Attack = 0;
	return FALSE;
}
		

BOOL TMonsterAIElement::ApplyElementAIChange(int iIndex, int iTargetIndex, TMonsterAIState * pAIState)
{
	TMonsterAIGroup::ChangeAIOrder(this->m_iTargetType, this->m_iX);
	g_Log.AddC(TColor::Red,  "[AI Change] Group %d AI Order %d",
		this->m_iTargetType, this->m_iX);

	return FALSE;
}


//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////


// dump 1406456E0
int TMonsterAIElement::ApplyElementHealWaterMonster(int iIndex, int iTargetIndex, TMonsterAIState * pAIState)
{
	g_GodOfDarkness.WaterMonsterHeal(&gObj[iIndex], this->m_iX);	// dump 14064571A: heal percent = element X
	return FALSE;
}
