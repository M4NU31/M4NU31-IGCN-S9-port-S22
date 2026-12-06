// KanturuUtil.h: interface for the CKanturuUtil class.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_KANTURUUTIL_H__F4F5A116_190C_42DA_9D05_982E6BCD73D5__INCLUDED_)
#define AFX_KANTURUUTIL_H__F4F5A116_190C_42DA_9D05_982E6BCD73D5__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

class CKanturuUtil  
{

public:

	CKanturuUtil();
	virtual ~CKanturuUtil();

	void NotifyKanturuChangeState(int iState, int iDetailState);
	void NotifyKanturuEntranceReqResult(int iIndex, int iResult);
	void NotifyKanturuSuccessValue(int iSuccessValue);
	void NotifyKanturuCurrentState(int iIndex, int iState, int iDetailState);
	void NotifyKanturuBattleTime(int iBattleTime);
	void NotifyKanturuWideAreaAttack(int iIndex, int iTargetIndex, int iSkillType);
	void NotifyKanturuUserMonsterCount(int iMonsterCount, int iUserCount);
	void SendDataKanturuBattleUser(LPBYTE lpMsg, int iSize);
	void SendDataKanturuBossMapUser(unsigned char* lpMsg, int iSize);
	void __cdecl SendMsgKauturuMapUserLang(int iTextID, ...);	// Lang text in the language of each user
	void __cdecl SendMsgKanturuBattleUserLang(int iTextID, ...);
	void __cdecl SendMsgAllUser(LPSTR lpszMsg, ...);
	void SendDataToUser(int iIndex, unsigned char* lpMsg, int iSize);

};

#endif // !defined(AFX_KANTURUUTIL_H__F4F5A116_190C_42DA_9D05_982E6BCD73D5__INCLUDED_)


//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

