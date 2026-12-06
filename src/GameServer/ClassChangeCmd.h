//////////////////////////////////////////////////////////////////////
// ClassChangeCmd.h
// Hidden chat commands of the class quests (dump CGMMng::ManagementProc 14040A0D0): ClassUPCMD (514) clears the class quests of the
// next class change, ChangeClassCMD (516) turns the character into another class (Strings.xml ChangeClassCMD tags) keeping its
// class changes. Prices and levels in Common.ini [Custom] (CUSTOM_COMMAND_CONFIG)
#ifndef CLASSCHANGECMD_H
#define CLASSCHANGECMD_H

#include "prodef.h"

#pragma pack (1)
struct PMSG_CLASSUP_QUEST_RESULT	// C1 S2C_QUEST_SET_STATE (F1, 9.5 A2), 6 bytes (dump ManagementProc 514)
{
	PBMSG_HEAD h;
	BYTE btQuestIndex;	// 3
	BYTE btResult;	// 4
	BYTE btState;	// 5
};
#pragma pack ()

static_assert(sizeof(PMSG_CLASSUP_QUEST_RESULT) == 6, "PMSG_CLASSUP_QUEST_RESULT size");

class CClassChangeCmd
{
public:
	CClassChangeCmd();
	virtual ~CClassChangeCmd();

	void ClassUpCommand(struct OBJECTSTRUCT * lpObj);	// dump ManagementProc 514
	void ChangeClassCommand(struct OBJECTSTRUCT * lpObj, LPSTR szClassTag);	// dump ManagementProc 516
	void AddClassSkills(struct OBJECTSTRUCT * lpObj, int iClass);	// dump 140424900

private:
	bool CheckLevel(struct OBJECTSTRUCT * lpObj, int iLevel, bool bTotalLevel);
	void ClearQuests(struct OBJECTSTRUCT * lpObj, int iFirst, int iLast);
};

extern CClassChangeCmd g_ClassChangeCmd;

#endif
