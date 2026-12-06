// TMonsterAIGroup.cpp: implementation of the TMonsterAIGroup class.
//	GS-N	1.00.18	JPN	0x0055FB90	-	Completed
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "TMonsterAIGroup.h"
#include "user.h"
#include "Gamemain.h"
#include "TLog.h"

bool TMonsterAIGroup::s_bDataLoad = FALSE;
TMonsterAIGroupMember TMonsterAIGroup::s_MonsterAIGroupMemberArray[MAX_MONSTER_AI_GROUP][MAX_MONSTER_AI_GROUP_MEMBER];
int TMonsterAIGroup::s_iMonsterAIGroupMemberCount[MAX_MONSTER_AI_GROUP];

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

TMonsterAIGroup::TMonsterAIGroup()
{
	this->DelAllGroupInfo();
}

TMonsterAIGroup::~TMonsterAIGroup()
{
	return;
}


// S22 IGC.GameServer_R_dump.exe sub_1406457B0: retain SDK XML load; native upper bounds are group<50 (140645AC6) and GUID<100 (140645AE6).
// Local original-defect correction: reject negative indices as well, before any member/count access. CreateType policy and return contract remain unchanged.
// Local original-defect correction to140645BA3: members are indexed by GUID; keep the exclusive highest populated slot, so gaps and duplicate rows cannot omit members or exceed capacity.
bool TMonsterAIGroup::LoadData(LPSTR lpszFileName)
{
	TMonsterAIGroup::s_bDataLoad = FALSE;

	if (!lpszFileName || !strcmp(lpszFileName, ""))
	{
		g_Log.MsgBox("[Monster AI Group] - File load error : File Name Error");
		return FALSE;
	}

	try
	{
		pugi::xml_document file;
		pugi::xml_parse_result res = file.load_file(lpszFileName);

		if (res.status != pugi::status_ok)
		{
			g_Log.MsgBox("[Monster AI Group] - Can't Load %s (%s)", lpszFileName, res.description());
			return FALSE;
		}

		pugi::xml_node main = file.child("MonsterAI");

		for (pugi::xml_node group = main.child("Group"); group; group = group.next_sibling())
		{
			int iGroupNumber = group.attribute("Number").as_int();
			int iGuid = group.attribute("GUID").as_int();
			int iClass = group.attribute("MonsterIndex").as_int();
			int iRank = group.attribute("Rank").as_int();
			int iStartAI = group.attribute("StartAI").as_int();
			int iAI01 = group.attribute("AI01").as_int();
			int iAI02 = group.attribute("AI02").as_int();
			int iAI03 = group.attribute("AI03").as_int();
			int iCreateType = group.attribute("CreateType").as_int();
			int iMapNumber = group.attribute("MapNumber").as_int();
			int iStartX = group.attribute("StartX").as_int();
			int iStartY = group.attribute("StartY").as_int();
			int iStartDir = group.attribute("Dir").as_int();
			int iRegenType = group.attribute("RegenType").as_int();

			if (iGroupNumber < 0 || iGroupNumber >= MAX_MONSTER_AI_GROUP)
			{
				g_Log.MsgBox("[Monster AI Group] Exceed Max GroupNumber %d", iGroupNumber);
				continue;
			}

			if (iGuid < 0 || iGuid >= MAX_MONSTER_AI_GROUP_MEMBER)
			{
				g_Log.MsgBox("[Monster AI Group] Exceed Max GroupMember %d, %d ", iGroupNumber, iGuid);
				continue;
			}

			TMonsterAIGroupMember* lpMember = &TMonsterAIGroup::s_MonsterAIGroupMemberArray[iGroupNumber][iGuid];

			lpMember->m_iGroupNumber = iGroupNumber;
			lpMember->m_iGuid = iGuid;
			lpMember->m_iClass = iClass;
			lpMember->m_iRank = iRank;
			lpMember->m_iStartAI = iStartAI;
			lpMember->m_iAI01 = iAI01;
			lpMember->m_iAI02 = iAI02;
			lpMember->m_iAI03 = iAI03;
			lpMember->m_iCreateType = iCreateType;
			lpMember->m_iMapNumber = iMapNumber;
			lpMember->m_iStartX = iStartX;
			lpMember->m_iStartY = iStartY;
			lpMember->m_iStartDir = iStartDir;
			lpMember->m_iRegenType = iRegenType;
			if (TMonsterAIGroup::s_iMonsterAIGroupMemberCount[iGroupNumber] < iGuid + 1)
			{
				TMonsterAIGroup::s_iMonsterAIGroupMemberCount[iGroupNumber] = iGuid + 1;
			}
		}

		g_Log.AddC(TColor::Red, "[Monster AI Group ] - %s file is Loaded", lpszFileName);
		TMonsterAIGroup::s_bDataLoad = TRUE;
	}

	catch (DWORD)
	{
		g_Log.MsgBox("[Monster AI Group] - Loading Exception Error (%s) File. ", lpszFileName);
	}

	return FALSE;
}



// S22 IGC.GameServer_R_dump.exe sub_140645C50: preserve valid-member selection and order semantics.
// SDK integration: bound group/member/object indices before role binding; failed Init allocation leaves object index -1.
// Native already validates ObjectMaxRange at140645C9E; retain that missing SDK check.
// Local original-defect correction: member object indices may be reused; require the original group/GUID ownership before acting on the slot.
void TMonsterAIGroup::ChangeAIOrder(int iGroupNumber, int iAIOrder)
{
	if (iGroupNumber < 0 || iGroupNumber >= MAX_MONSTER_AI_GROUP)
	{
		g_Log.Add("[Monster AI Group] ChangeAIOrder() Error - (GroupNumber=%d)", iGroupNumber);
		return;
	}

	TMonsterAIGroupMember* lpMember = NULL;

	for (int j = 0; j < TMonsterAIGroup::s_iMonsterAIGroupMemberCount[iGroupNumber] && j < MAX_MONSTER_AI_GROUP_MEMBER; j++)
	{
		lpMember = &TMonsterAIGroup::s_MonsterAIGroupMemberArray[iGroupNumber][j];

		if (lpMember->m_iGroupNumber == iGroupNumber)
		{
			if (ObjectMaxRange(lpMember->m_iObjIndex) == FALSE)
			{
				continue;
			}

			LPOBJ lpMonster = &gObj[lpMember->m_iObjIndex];

			if (lpMonster->m_iGroupNumber != iGroupNumber || lpMonster->m_iGroupMemberGuid != lpMember->m_iGuid)
			{
				continue;
			}

			if (iAIOrder == 0)
			{
				lpMonster->m_iBasicAI = lpMember->m_iStartAI;
				lpMonster->m_iCurrentAI = lpMember->m_iStartAI;
			}
			else if (iAIOrder == 1)
			{
				lpMonster->m_iBasicAI = lpMember->m_iAI01;
				lpMonster->m_iCurrentAI = lpMember->m_iAI01;
			}
			else if (iAIOrder == 2)
			{
				lpMonster->m_iBasicAI = lpMember->m_iAI02;
				lpMonster->m_iCurrentAI = lpMember->m_iAI02;
			}
			else if (iAIOrder == 3)
			{
				lpMonster->m_iBasicAI = lpMember->m_iAI03;
				lpMonster->m_iCurrentAI = lpMember->m_iAI03;
			}
		}
	}
}



// S22 IGC.GameServer_R_dump.exe sub_140645D90: validate object index (140645DE7), delete through140665450 and invalidate stored index (140645E01).
// Local original-defect correction: a reused slot must still belong to this group/GUID; clear stale references without deleting a foreign object.
bool TMonsterAIGroup::DelGroupInstance(int iGroupNumber)
{
	if (iGroupNumber < 0 || iGroupNumber >= MAX_MONSTER_AI_GROUP)
	{
		g_Log.Add("[Monster AI Group] DelGroup() Error - (GroupNumber=%d)", iGroupNumber);
		return FALSE;
	}

	for (int j = 0; j < TMonsterAIGroup::s_iMonsterAIGroupMemberCount[iGroupNumber] && j < MAX_MONSTER_AI_GROUP_MEMBER; j++)
	{
		TMonsterAIGroupMember* lpMember = &TMonsterAIGroup::s_MonsterAIGroupMemberArray[iGroupNumber][j];

		if (lpMember->m_iGroupNumber != iGroupNumber)
		{
			continue;
		}

		int iMonsterIndex = lpMember->m_iObjIndex;

		if (ObjectMaxRange(iMonsterIndex) == FALSE)
		{
			lpMember->m_iObjIndex = -1;
			continue;
		}

		LPOBJ lpMonster = &gObj[iMonsterIndex];

		if (lpMonster->m_iGroupNumber != iGroupNumber || lpMonster->m_iGroupMemberGuid != lpMember->m_iGuid)
		{
			lpMember->m_iObjIndex = -1;
			continue;
		}

		gObjDel(iMonsterIndex);
		lpMember->m_iObjIndex = -1;
	}

	return FALSE;
}



bool TMonsterAIGroup::DelAllGroupInfo()
{
	for ( int i=0;i<MAX_MONSTER_AI_GROUP;i++)
	{
		for ( int j=0;j<MAX_MONSTER_AI_GROUP_MEMBER;j++)
		{
			TMonsterAIGroup::s_MonsterAIGroupMemberArray[i][j].Reset();
		}

		TMonsterAIGroup::s_iMonsterAIGroupMemberCount[i] = 0;
	}

	TMonsterAIGroup::s_bDataLoad = FALSE;
	return FALSE;
}

int TMonsterAIGroup::FindGroupLeader(int iGroupNumber)
{
	if ( iGroupNumber < 0 || iGroupNumber >= MAX_MONSTER_AI_GROUP )
	{
		g_Log.Add("[Monster AI Group] FindGroupLeader() Error - (GroupNumber=%d)", iGroupNumber);
		return -1;
	}

	for ( int i=0;i<MAX_MONSTER_AI_GROUP_MEMBER;i++)
	{
		if ( TMonsterAIGroup::s_MonsterAIGroupMemberArray[iGroupNumber][i].m_iRank == 0 )
		{
			return TMonsterAIGroup::s_MonsterAIGroupMemberArray[iGroupNumber][i].m_iObjIndex;
		}
	}

	return -1;
}



int TMonsterAIGroup::FindGroupMemberObjectIndex(int iGroupNumber, int iGuid)
{
	if ( iGroupNumber < 0 || iGroupNumber >= MAX_MONSTER_AI_GROUP )
	{
		g_Log.Add("[Monster AI Group] FindGroupMemberObjectIndex() Error - (GroupNumber=%d Guid=%d)", iGroupNumber, iGuid);
		return -1;
	}

	for ( int i=0;i<MAX_MONSTER_AI_GROUP_MEMBER;i++)
	{
		if ( TMonsterAIGroup::s_MonsterAIGroupMemberArray[iGroupNumber][i].m_iGuid == iGuid )
		{
			return TMonsterAIGroup::s_MonsterAIGroupMemberArray[iGroupNumber][i].m_iObjIndex;
		}
	}

	return -1;
}




// S22 IGC.GameServer_R_dump.exe sub_140645F70: preserve valid-member selection and order semantics.
// SDK integration: bound group/member/object indices before role binding; failed Init allocation leaves object index -1.
// Local original-defect correction: reject invalid actor/target/group indices (native derives pointers before null checks).
// Local original-defect correction: member object indices may be reused; require the original group/GUID ownership before acting on the slot.
TMonsterAIGroupMember* TMonsterAIGroup::FindGroupMemberToHeal(int iObjIndex, int iGroupNumber, int iGuid, int iDistance)
{
	if (iGroupNumber < 0 || iGroupNumber >= MAX_MONSTER_AI_GROUP || ObjectMaxRange(iObjIndex) == FALSE)
	{
		return NULL;
	}

	LPOBJ lpMonster = &gObj[iObjIndex];

	if (TMonsterAIGroup::s_iMonsterAIGroupMemberCount[iGroupNumber] == 0)
	{
		return NULL;
	}

	int iMinHPGuid = -1;
	int iMinHP = 100000000;
	int iCount = TMonsterAIGroup::s_iMonsterAIGroupMemberCount[iGroupNumber];

	for (int i = 0; i < iCount && i < MAX_MONSTER_AI_GROUP_MEMBER; i++)
	{
		TMonsterAIGroupMember* lpMember = &TMonsterAIGroup::s_MonsterAIGroupMemberArray[iGroupNumber][i];

		if (lpMember->m_iGroupNumber == iGroupNumber)
		{
			if (ObjectMaxRange(lpMember->m_iObjIndex) == FALSE)
			{
				continue;
			}

			LPOBJ lpTarget = &gObj[lpMember->m_iObjIndex];

			if (lpTarget->m_iGroupNumber != iGroupNumber || lpTarget->m_iGroupMemberGuid != lpMember->m_iGuid)
			{
				continue;
			}

			if (lpTarget->Live == false)
			{
				continue;
			}

			if (gObjCalDistance(lpMonster, lpTarget) > iDistance)
			{
				continue;
			}

			int iMemberGuid = lpTarget->m_iGroupMemberGuid;

			if (iMemberGuid < 0 || iMemberGuid >= MAX_MONSTER_AI_GROUP_MEMBER)
			{
				continue;
			}

			int iMaxLife = lpTarget->MaxLife + 1.0f;
			int iPercentHP = lpTarget->Life * 100.0f / iMaxLife;

			if (iPercentHP < 60)
			{
				if (lpTarget->m_Index == iObjIndex)
				{
					iPercentHP = 1;
				}

				if (iPercentHP < iMinHP)
				{
					iMinHP = iPercentHP;
					iMinHPGuid = iMemberGuid;
				}
			}
		}
	}

	if (iMinHPGuid != -1)
	{
		return &TMonsterAIGroup::s_MonsterAIGroupMemberArray[iGroupNumber][iMinHPGuid];
	}

	return NULL;
}


// S22 IGC.GameServer_R_dump.exe sub_1406460F0: preserve valid-member selection and order semantics.
// SDK integration: bound group/member/object indices before role binding; failed Init allocation leaves object index -1.
// Local original-defect correction: reject invalid actor/target/group indices (native derives pointers before null checks).
// Local original-defect correction: member object indices may be reused; require the original group/GUID ownership before acting on the slot.
TMonsterAIGroupMember* TMonsterAIGroup::FindGroupMemberToSommon(int iObjIndex, int iGroupNumber, int iGuid)
{
	if (iGroupNumber < 0 || iGroupNumber >= MAX_MONSTER_AI_GROUP || ObjectMaxRange(iObjIndex) == FALSE)
	{
		return NULL;
	}

	if (TMonsterAIGroup::s_iMonsterAIGroupMemberCount[iGroupNumber] == 0)
	{
		return NULL;
	}

	int iCount = TMonsterAIGroup::s_iMonsterAIGroupMemberCount[iGroupNumber];

	for (int i = 0; i < iCount && i < MAX_MONSTER_AI_GROUP_MEMBER; i++)
	{
		TMonsterAIGroupMember* lpMember = &TMonsterAIGroup::s_MonsterAIGroupMemberArray[iGroupNumber][i];

		if (lpMember->m_iGroupNumber == iGroupNumber)
		{
			if (ObjectMaxRange(lpMember->m_iObjIndex) == FALSE)
			{
				continue;
			}

			LPOBJ lpTarget = &gObj[lpMember->m_iObjIndex];

			if (lpTarget->m_iGroupNumber != iGroupNumber || lpTarget->m_iGroupMemberGuid != lpMember->m_iGuid)
			{
				continue;
			}

			if (lpTarget->m_Index == iObjIndex)
			{
				continue;
			}

			if (lpTarget->m_iRegenType == -1)
			{
				continue;
			}

			if (lpTarget->Live == FALSE)
			{
				return lpMember;
			}
		}
	}

	return NULL;
}



// S22 IGC.GameServer_R_dump.exe sub_1406461B0: original QWORD regen-clock producer, with single validated role bindings.
// Local original-defect correction: initialize dormant CreateType-1 coordinates from the configured start instead of caller shadow bytes (1406461E8/1406461FB).
// Native random order is signX, magnitudeX, signY, magnitudeY (140646292..140646337); retain it explicitly.
void TMonsterAIGroup::Init(int iGroupNumber, int iElement)
{
	if (iGroupNumber < 0 || iGroupNumber >= MAX_MONSTER_AI_GROUP)
	{
		return;
	}

	if (TMonsterAIGroup::s_iMonsterAIGroupMemberCount[iGroupNumber] == 0)
	{
		return;
	}

	TMonsterAIGroup::DelGroupInstance(iGroupNumber);

	for (int j = 0; j < MAX_MONSTER_AI_GROUP_MEMBER; j++)
	{
		TMonsterAIGroupMember* lpMember = &TMonsterAIGroup::s_MonsterAIGroupMemberArray[iGroupNumber][j];

		if (lpMember->m_iGuid == -1)
		{
			continue;
		}

		int iResult = gObjAddMonster(lpMember->m_iMapNumber);

		if (ObjectMaxRange(iResult) == TRUE)
		{
			LPOBJ lpMonster = &gObj[iResult];

			lpMonster->m_PosNum = -1;
			lpMonster->MapNumber = lpMember->m_iMapNumber;
			lpMonster->Live = TRUE;

			gObjViewportListProtocolDestroy(lpMonster);
			gObjViewportClose(lpMonster);

			BYTE cX = lpMember->m_iStartX;
			BYTE cY = lpMember->m_iStartY;

			if (lpMember->m_iCreateType == 1)
			{
				int iRadius = 10;
				BOOL bGetPosition = FALSE;
				int iCount = 100;

				while (iCount-- != 0)
				{
					int iSignX = (rand() % 2 == 0) ? -1 : 1;
					int iDistanceX = rand() % (iRadius + 1);
					cX = iSignX * iDistanceX + lpMember->m_iStartX;
					int iSignY = (rand() % 2 == 0) ? -1 : 1;
					int iDistanceY = rand() % (iRadius + 1);
					cY = iSignY * iDistanceY + lpMember->m_iStartY;

					BYTE btMapAttr = MapC[lpMember->m_iMapNumber].GetAttr(cX, cY);

					if (btMapAttr == 0)
					{
						bGetPosition = TRUE;
						break;
					}
				}

				if (bGetPosition == FALSE)
				{
					lpMonster->Live = FALSE;
					lpMonster->m_State = 4;
					lpMonster->RegenTime = GetTickCount64();
					lpMonster->DieRegen = 1;

					return;
				}
			}
			else if (lpMember->m_iCreateType == 0)
			{
				cX = lpMember->m_iStartX;
				cY = lpMember->m_iStartY;
			}

			lpMonster->X = cX;
			lpMonster->Y = cY;
			lpMonster->MTX = lpMonster->X;
			lpMonster->MTY = lpMonster->Y;
			lpMonster->TX = lpMonster->X;
			lpMonster->TY = lpMonster->Y;
			lpMonster->StartX = lpMonster->X;
			lpMonster->StartY = lpMonster->Y;

			gObjSetMonster(iResult, lpMember->m_iClass);

			lpMonster->m_iGroupNumber = lpMember->m_iGroupNumber;
			lpMonster->m_iGroupMemberGuid = lpMember->m_iGuid;
			lpMonster->m_iCurrentAI = lpMember->m_iStartAI;
			lpMonster->m_iBasicAI = lpMember->m_iStartAI;
			lpMonster->m_iRegenType = lpMember->m_iRegenType;
			lpMonster->Dir = lpMember->m_iStartDir;
			lpMonster->m_State = 1;
			lpMonster->DieRegen = 0;
			lpMember->m_iObjIndex = iResult;

			if (iElement != 0)
			{
				lpMonster->m_iPentagramMainAttribute = iElement;
			}

			if (lpMember->m_iCreateType == -1)
			{
				lpMonster->Live = FALSE;
				lpMonster->m_State = 4;
				lpMonster->RegenTime = GetTickCount64();
				lpMonster->DieRegen = 1;

				continue;
			}

			g_Log.Add("[ AI SetMonster ] %s(Index:%d ObjIndex:%d) Map:%d-[%d][%d]",
					  lpMonster->Name, lpMonster->Class, iResult, lpMonster->MapNumber,
					  lpMonster->X, lpMonster->Y);
		}
	}
}


//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

