// TMonsterAIUtil.h: interface for the TMonsterAIUtil class.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_TMONSTERAIUTIL_H__D2E082C2_05F0_49E5_9177_3592AAF616E7__INCLUDED_)
#define AFX_TMONSTERAIUTIL_H__D2E082C2_05F0_49E5_9177_3592AAF616E7__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "user.h"

class TMonsterAIUtil  
{

public:

	TMonsterAIUtil();
	virtual ~TMonsterAIUtil();

	BOOL FindPathToMoveMonster(LPOBJ lpObj, int iTargetX, int iTargetY, int iMaxPathCount, BOOL bPreventOverMoving);
	BOOL SendMonsterMoveMsg(LPOBJ lpObj);
	BOOL CheckMovingCondition(LPOBJ lpObj);
	void SendMonsterV2Msg(LPOBJ lpObj, unsigned char* lpMsg, int size);
	BOOL GetXYToPatrol(LPOBJ lpObj);
	BOOL GetXYToEascape(LPOBJ lpObj);
	BOOL GetXYToChase(LPOBJ lpObj);
	BOOL FindMonViewportObj(int iObjIndex, int iTargetObjIndex);

};

#endif // !defined(AFX_TMONSTERAIUTIL_H__D2E082C2_05F0_49E5_9177_3592AAF616E7__INCLUDED_)


//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

