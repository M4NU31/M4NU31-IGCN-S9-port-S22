// TMonsterAIGroup.h: interface for the TMonsterAIGroup class.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_TMONSTERAIGROUP_H__4F35CBBB_1AB6_46C7_8622_F4DE25E7149F__INCLUDED_)
#define AFX_TMONSTERAIGROUP_H__4F35CBBB_1AB6_46C7_8622_F4DE25E7149F__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "TMonsterAIGroupMember.h"

#define MAX_MONSTER_AI_GROUP		(50)	// Array index Number: 0..49, validated before member/count access.
#define MAX_MONSTER_AI_GROUP_MEMBER	(100)	// Array index GUID: 0..99; -1 is only the unused-member sentinel.

class TMonsterAIGroup  
{

public:

	TMonsterAIGroup();
	virtual ~TMonsterAIGroup();

	static void Init(int iGroupNumber, int iElement = 0);	// iElement: pentagram element of the members (S22 Crywolf boss)
	static bool LoadData(char* lpszFileName);
	static bool DelAllGroupInfo();
	static bool DelGroupInstance(int iGroupNumber);
	static void ChangeAIOrder(int iGroupNumber, int iAIOrder);
	static TMonsterAIGroupMember* FindGroupMemberToSommon(int iObjIndex, int iGroupNumber, int iGuid);
	static TMonsterAIGroupMember* FindGroupMemberToHeal(int iObjIndex, int iGroupNumber, int iGuid, int iDistance);
	static int FindGroupLeader(int iGroupNumber);
	static int FindGroupMemberObjectIndex(int iGroupNumber, int iGuid);
	static bool s_bDataLoad;
	static TMonsterAIGroupMember s_MonsterAIGroupMemberArray[MAX_MONSTER_AI_GROUP][MAX_MONSTER_AI_GROUP_MEMBER];
	// Exclusive populated GUID bound (max GUID + 1), 0..100. Unused slots keep m_iGuid=-1; duplicate XML rows overwrite without increasing this bound.
	static int s_iMonsterAIGroupMemberCount[MAX_MONSTER_AI_GROUP];

private:

};

#endif // !defined(AFX_TMONSTERAIGROUP_H__4F35CBBB_1AB6_46C7_8622_F4DE25E7149F__INCLUDED_)


//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

