//////////////////////////////////////////////////////////////////////
// MuunInfoMng.h
// S22 Muun data (dump CMuunInfoMng 140548E50..14054E820): MuunInfo.xml (400), MuunOption.xml (200 rows),
// MuunAddOption.xml (20 rows); options are picked by the player level (Level + MasterLevel).
#ifndef MUUNINFOMNG_H
#define MUUNINFOMNG_H

#include "MuunInfo.h"

#define MAX_MUUN_ITEM 400
#define MAX_MUUN_OPTION 200
#define MAX_MUUN_ADD_OPTION 20

class CMuunInfoMng
{
public:
	CMuunInfoMng();
	~CMuunInfoMng();

	bool LoadScriptMuunSystemInfo(char *lpszFileName);
	bool LoadScriptMuunSystemOption(const char *lpszFileName);
	bool LoadScriptMuunAddOption(const char *lpszFileName);
	time_t ConvertStringToTime(const char *pchTime);
	CMuunInfo * GetMuunItemNumToMuunInfo(int iMuunItemNum);
	CMuunOpt * GetMuunOpt(int iOptIndex, int iPlayerLevel);	// dump 14054E6F0
	CMuunAddOpt * GetMuunAddOpt(int iAddOptIndex, int iPlayerLevel);	// dump 14054E760
	int GetBeforeEvolutionMuunItemIndex(int iItemNum);

private:
	int ReadLevelValue(const char * szValue, int iDefault);

	CMuunInfo m_MuunInfo[MAX_MUUN_ITEM];	// fixed arrays, the effect lists keep pointers to the rows
	int m_iMuunInfoCount;
	CMuunOpt m_MuunOpt[MAX_MUUN_OPTION];
	int m_iMuunOptCount;
	CMuunAddOpt m_MuunAddOpt[MAX_MUUN_ADD_OPTION];
	int m_iMuunAddOptCount;
};

#endif
