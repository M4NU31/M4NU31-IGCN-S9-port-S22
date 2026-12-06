//////////////////////////////////////////////////////////////////////
// BuffToolTip.cpp
#include "stdafx.h"
#include "BuffToolTip.h"
#include "HookManager.h"
#include "Language.h"

CBuffToolTip gBuffToolTip;

typedef void (__cdecl* tTooltipLineSet)(BYTE* lpLine, const char* lpszText, DWORD dwColor, int iBold, int iValue);
typedef void (__cdecl* tTooltipLineAdd)(BYTE* lpLines, BYTE* lpLine);
typedef int (__thiscall* tBuffLineCount)(BYTE* lpList);
typedef BYTE* (__thiscall* tBuffLineGet)(BYTE* lpList, int iIndex);
typedef const char* (__thiscall* tBuffLineText)(BYTE* lpLine);

static DWORD g_dwBuffToolTipNext = MAIN_BUFF_TOOLTIP_NEXT;
static DWORD g_dwBuildLines = (DWORD)&CBuffToolTip::BuildLines;
static DWORD g_dwBuffToolTipSaved = 0;	// dump 10EFDEBC: [ebp - 0x74] of the main kept around the call
static char g_szBuffToolTipText[BUFF_TOOLTIP_TEXT_SIZE];	// dump 10EFDE54

// dump 10D24F10 (jmp at 0x8E5732): buff [ebp + 0x10], line [ebp - 0x28], lines of the buff [ebp - 0x9C], tooltip
// [ebp - 0x164]; the count goes to [ebp - 0x7C]
static void __declspec(naked) BuffToolTipHook()
{
	__asm
	{
		MOV BYTE PTR SS:[EBP - 4], 2;
		MOV EDX, DWORD PTR SS:[EBP - 0x74];
		MOV g_dwBuffToolTipSaved, EDX;
		LEA EAX, SS:[EBP - 0x164];
		PUSH EAX;
		LEA EAX, SS:[EBP - 0x9C];
		PUSH EAX;
		LEA EAX, SS:[EBP - 0x28];
		PUSH EAX;
		PUSH DWORD PTR SS:[EBP + 0x10];
		CALL DWORD PTR DS:[g_dwBuildLines];
		ADD ESP, 0x10;
		MOV EDX, g_dwBuffToolTipSaved;
		MOV DWORD PTR SS:[EBP - 0x74], EDX;
		MOV DWORD PTR SS:[EBP - 0x7C], EAX;
		JMP DWORD PTR DS:[g_dwBuffToolTipNext];
	}
}

// integration helper (no dump address): one line of 10D24F90 (0x6ACD61, then 0x67FBF8 into the tooltip)
static void AddLine(BYTE* lpLine, BYTE* lpTooltip, const char* lpszText, DWORD dwColor, int iBold)
{
	((tTooltipLineSet)MAIN_TOOLTIP_LINE_SET)(lpLine, lpszText, dwColor, iBold, 1);
	((tTooltipLineAdd)MAIN_TOOLTIP_LINE_ADD)(lpTooltip + 0x10, lpLine);
}

// integration helper (no dump address): CLanguage 9 / iIndex with one value (10D16E30, 100 bytes)
static const char* FormatText(int iIndex, int iValue)
{
	std::string Format = gLanguage.GetText(LANGUAGE_BUFF_TOOLTIP, iIndex);

	_snprintf_s(g_szBuffToolTipText, sizeof(g_szBuffToolTipText), _TRUNCATE, Format.c_str(), iValue);

	return g_szBuffToolTipText;
}

// dump 10D24B60
CBuffToolTip::CBuffToolTip()
{
	memset(this->m_iSetBonus, 0, sizeof(this->m_iSetBonus));
	memset(this->m_iLevelBonus, 0, sizeof(this->m_iLevelBonus));
	memset(this->m_iPlayBonus, 0, sizeof(this->m_iPlayBonus));
	memset(this->m_btText, 0, sizeof(this->m_btText));
	memset(this->m_szTitle, 0, sizeof(this->m_szTitle));
	memset(this->m_szName2, 0, sizeof(this->m_szName2));
	memset(this->m_szName1, 0, sizeof(this->m_szName1));
	this->m_iValue2 = 0;
	this->m_iValue1 = 0;
	memset(this->m_iGuildBonus, 0, sizeof(this->m_iGuildBonus));
	this->m_bHook = false;
}

void CBuffToolTip::InstallHook()
{
	if (this->m_bHook == false)
	{
		SetOp(MAIN_BUFF_TOOLTIP_HOOK, ASM_JMP, (DWORD)&BuffToolTipHook);
		this->m_bHook = true;
	}
}

// dump 10D24D20 (C1 FA:B3)
void CBuffToolTip::GCSetBonusRecv(PMSG_BUFF_SET_BONUS_RECV* lpMsg)
{
	this->InstallHook();

	memcpy(this->m_iSetBonus, lpMsg->iValue, sizeof(this->m_iSetBonus));
}

// dump 10D24CA0 (C1 FA:B5): kept in the order of the dump (BuildLines reads 0, 1, 2, 3, 7, 5)
void CBuffToolTip::GCLevelBonusRecv(PMSG_BUFF_LEVEL_BONUS_RECV* lpMsg)
{
	this->InstallHook();

	this->m_iLevelBonus[0] = lpMsg->iValue[0];
	this->m_iLevelBonus[2] = lpMsg->iValue[2];
	this->m_iLevelBonus[1] = lpMsg->iValue[1];
	this->m_iLevelBonus[3] = lpMsg->iValue[3];
	this->m_iLevelBonus[4] = lpMsg->iValue[5];
	this->m_iLevelBonus[5] = lpMsg->iValue[7];
	this->m_iLevelBonus[6] = lpMsg->iValue[6];
	this->m_iLevelBonus[7] = lpMsg->iValue[4];
}

// dump 10D24D80 (C1 FA:B6)
void CBuffToolTip::GCPlayBonusRecv(PMSG_BUFF_PLAY_BONUS_RECV* lpMsg)
{
	this->InstallHook();

	memcpy(this->m_iPlayBonus, lpMsg->iValue, sizeof(this->m_iPlayBonus));
}

// dump 10D24DF0 (C1 FA:B8)
void CBuffToolTip::GCGuildBonusRecv(PMSG_BUFF_GUILD_BONUS_RECV* lpMsg)
{
	this->InstallHook();

	memcpy(this->m_iGuildBonus, lpMsg->iValue, sizeof(lpMsg->iValue));
	this->m_iGuildBonus[7] = lpMsg->iBonus;
}

// S22 IGC_dump.dll sub_10D24E70 (C2:FA:B7): fixed frame retained; physical checks and stored-string termination are local corrections.
void CBuffToolTip::GCCustomTextRecv(PMSG_BUFF_CUSTOM_TEXT_RECV* lpMsg, int iSize)
{
	if (lpMsg == NULL || iSize != sizeof(PMSG_BUFF_CUSTOM_TEXT_RECV))
	{
		return;
	}

	if (lpMsg->h.c != 0xC2 || MAKEWORD(lpMsg->h.sizeL, lpMsg->h.sizeH) != iSize || lpMsg->h.headcode != 0xFA || lpMsg->h.subcode != 0xB7)
	{
		return;
	}

	this->InstallHook();

	this->m_iValue2 = lpMsg->iValue2;
	this->m_iValue1 = lpMsg->iValue1;
	memcpy(this->m_btText, lpMsg->btText, sizeof(this->m_btText));
	memcpy(this->m_szTitle, lpMsg->szTitle, sizeof(this->m_szTitle));
	memcpy(this->m_szName2, lpMsg->szName2, sizeof(this->m_szName2));
	memcpy(this->m_szName1, lpMsg->szName1, sizeof(this->m_szName1));
	this->m_szTitle[sizeof(this->m_szTitle) - 1] = 0;
	this->m_szName1[sizeof(this->m_szName1) - 1] = 0;
	this->m_szName2[sizeof(this->m_szName2) - 1] = 0;

	for (int i = 0; i < MAX_BUFF_TOOLTIP_TEXT; i++)
	{
		this->m_btText[i][BUFF_TOOLTIP_TEXT_SIZE] = 0;
	}
}

// dump 10D24F90: lines of the tooltip of the buff, returns the count the main uses
int __cdecl CBuffToolTip::BuildLines(int iBuff, BYTE* lpLine, BYTE* lpBuffLines, BYTE* lpTooltip)
{
	CBuffToolTip* lpThis = &gBuffToolTip;
	char szFormat[0x200];
	int iCount = 0;

	memset(szFormat, 0, sizeof(szFormat));

	if (iBuff == BUFF_SET_BONUS)
	{
		gLanguage.CopyText(szFormat, sizeof(szFormat), LANGUAGE_BUFF_TOOLTIP, 0);
		AddLine(lpLine, lpTooltip, szFormat, BUFF_TOOLTIP_TITLE_COLOR, 1);

		for (int i = 0; i < 6; i++)
		{
			AddLine(lpLine, lpTooltip, FormatText(1 + i, lpThis->m_iSetBonus[i]), BUFF_TOOLTIP_LINE_COLOR, 0);
		}

		iCount = 6;
	}
	else if (iBuff == BUFF_LEVEL_BONUS)
	{
		static const int iLevelIndex[6] = { 0, 1, 2, 3, 7, 5 };	// dump 10D2522C..10D25367

		gLanguage.CopyText(szFormat, sizeof(szFormat), LANGUAGE_BUFF_TOOLTIP, 7);
		AddLine(lpLine, lpTooltip, szFormat, BUFF_TOOLTIP_TITLE_COLOR, 1);

		for (int i = 0; i < 6; i++)
		{
			AddLine(lpLine, lpTooltip, FormatText(8 + i, lpThis->m_iLevelBonus[iLevelIndex[i]]), BUFF_TOOLTIP_LINE_COLOR, 0);
		}

		iCount = 6;
	}
	else if (iBuff == BUFF_PLAY_BONUS)
	{
		gLanguage.CopyText(szFormat, sizeof(szFormat), LANGUAGE_BUFF_TOOLTIP, 14);
		AddLine(lpLine, lpTooltip, szFormat, BUFF_TOOLTIP_TITLE_COLOR, 1);

		std::string Format = gLanguage.GetText(LANGUAGE_BUFF_TOOLTIP, 15);
		_snprintf_s(g_szBuffToolTipText, sizeof(g_szBuffToolTipText), _TRUNCATE, Format.c_str(), lpThis->m_iPlayBonus[0], lpThis->m_iPlayBonus[1]);
		AddLine(lpLine, lpTooltip, g_szBuffToolTipText, BUFF_TOOLTIP_LINE_COLOR, 0);

		for (int i = 2; i < 6; i++)
		{
			AddLine(lpLine, lpTooltip, FormatText(14 + i, lpThis->m_iPlayBonus[i]), BUFF_TOOLTIP_LINE_COLOR, 0);
		}

		return 5;
	}
	else if (iBuff == BUFF_GUILD_BONUS)
	{
		static const int iGuildIndex[7] = { 0, 1, 2, 4, 3, 5, 6 };	// dump 10D25563..10D256DD

		AddLine(lpLine, lpTooltip, FormatText(20, lpThis->m_iGuildBonus[7]), BUFF_TOOLTIP_TITLE_COLOR, 1);

		for (int i = 0; i < 7; i++)
		{
			AddLine(lpLine, lpTooltip, FormatText(21 + i, lpThis->m_iGuildBonus[iGuildIndex[i]]), BUFF_TOOLTIP_LINE_COLOR, 0);
		}

		return 7;
	}
	else if (iBuff == BUFF_CUSTOM_TEXT)
	{
		_snprintf_s(g_szBuffToolTipText, sizeof(g_szBuffToolTipText), _TRUNCATE, "%s", lpThis->m_szTitle);
		AddLine(lpLine, lpTooltip, g_szBuffToolTipText, BUFF_TOOLTIP_TITLE_COLOR, 1);

		_snprintf_s(g_szBuffToolTipText, sizeof(g_szBuffToolTipText), _TRUNCATE, "%s: %d", lpThis->m_szName1, lpThis->m_iValue1);
		AddLine(lpLine, lpTooltip, g_szBuffToolTipText, 0xFF00BFFF, 0);

		_snprintf_s(g_szBuffToolTipText, sizeof(g_szBuffToolTipText), _TRUNCATE, "%s: %d", lpThis->m_szName2, lpThis->m_iValue2);
		AddLine(lpLine, lpTooltip, g_szBuffToolTipText, 0xFF7F00FF, 0);

		iCount = 2;

		for (int i = 0; i < MAX_BUFF_TOOLTIP_TEXT; i++)
		{
			if (lpThis->m_btText[i][0] == 0)
			{
				continue;
			}

			AddLine(lpLine, lpTooltip, (char*)&lpThis->m_btText[i][1], 0xFF32CD32, 0);
			iCount++;
		}

		return iCount;
	}

	// dump 10D251A7: the lines of the main (the first one as title when no line came before)
	for (int i = 0; i < ((tBuffLineCount)MAIN_BUFF_LINE_COUNT)(lpBuffLines); i++)
	{
		const char* lpszText = ((tBuffLineText)MAIN_BUFF_LINE_TEXT)(((tBuffLineGet)MAIN_BUFF_LINE_GET)(lpBuffLines, i));

		if (iCount == 0)
		{
			AddLine(lpLine, lpTooltip, lpszText, BUFF_TOOLTIP_TITLE_COLOR, 1);
		}
		else
		{
			AddLine(lpLine, lpTooltip, lpszText, BUFF_TOOLTIP_LINE_COLOR, 0);
		}

		iCount++;
	}

	return iCount;
}
