//////////////////////////////////////////////////////////////////////
// ItemStaticOption.cpp
#include "stdafx.h"
#include <memory>
#include "ItemStaticOption.h"
#include "ItemExt.h"
#include "Language.h"
#include "ServerInfo.h"
#include "HookManager.h"
#include "CharacterSelect.h"
#include "ExpToolTip.h"
#include "..\Library\Pugixml\src\pugixml.hpp"
#include <limits.h>

CItemStaticOption gItemStaticOption;

// T4 CVTTSS2SI at 10D3E335/10D3E36C and 10D3F975/10D3F987.
// Preserve its signed32 result with invalid FP exceptions masked; this
// adapter does not reproduce MXCSR exception flags or unmasked traps.
static int TruncateStaticOptionFloat(float fValue)
{
	if (fValue >= -2147483648.0f && fValue < 2147483648.0f)
	{
		return (int)fValue;
	}

	return INT_MIN;
}

static std::string g_TooltipText;	// dump 10EDF968

static DWORD g_dwTooltip1Call = MAIN_LUA_CALL;			// dump 10EDF9A0: Lua call of the main (script, function, format, ...)
static DWORD g_dwTooltip1Next = 0x008E5F75;				// dump 10EDF9A4
static DWORD g_dwTooltip2Call = MAIN_LUA_CALL;			// dump 10EDF9A8
static DWORD g_dwTooltip2Next = 0x009631CE;				// dump 10EDF9AC
static DWORD g_dwBuildTooltipText = (DWORD)&CItemStaticOption::BuildTooltipText;
static DWORD g_dwGetTooltipText = (DWORD)&CItemStaticOption::GetTooltipText;

// dump 10D3FB20 (jmp at 0x8E5F47): text of eax with the option lines, then the main call with the joined text
static void __declspec(naked) Tooltip1()
{
	__asm
	{
		PUSH EAX;
		CALL DWORD PTR DS:[g_dwBuildTooltipText];
		ADD ESP, 4;
		CALL DWORD PTR DS:[g_dwGetTooltipText];
		PUSH EAX;
		PUSH DWORD PTR SS:[EBP - 0xD8];
		PUSH DWORD PTR SS:[EBP - 0xDC];
		PUSH DWORD PTR SS:[EBP - 0xE0];
		PUSH DWORD PTR SS:[EBP - 0xE4];
		PUSH 0x01D2FC20;
		PUSH 0x01D2FC30;
		PUSH DWORD PTR SS:[EBP - 0xA8];
		CALL DWORD PTR DS:[g_dwTooltip1Call];
		JMP DWORD PTR DS:[g_dwTooltip1Next];
	}
}

// dump 10D3FB70 (jmp at 0x9631A0): the same with the locals and strings of the second tooltip
static void __declspec(naked) Tooltip2()
{
	__asm
	{
		PUSH EAX;
		CALL DWORD PTR DS:[g_dwBuildTooltipText];
		ADD ESP, 4;
		CALL DWORD PTR DS:[g_dwGetTooltipText];
		PUSH EAX;
		PUSH DWORD PTR SS:[EBP - 0xC4];
		PUSH DWORD PTR SS:[EBP - 0xC8];
		PUSH DWORD PTR SS:[EBP - 0xCC];
		PUSH DWORD PTR SS:[EBP - 0xD0];
		PUSH 0x01D37030;
		PUSH 0x01D37040;
		PUSH DWORD PTR SS:[EBP - 0xA8];
		CALL DWORD PTR DS:[g_dwTooltip2Call];
		JMP DWORD PTR DS:[g_dwTooltip2Next];
	}
}

// dump 10D3CB10
CItemStaticOption::CItemStaticOption()
{
	this->m_bEnabled = false;
	this->m_bPrintNotice = false;
	this->m_btNoticeColor = 0;
}

// dump 10D3D220
CItemStaticOption::~CItemStaticOption()
{
}

// dump 10D3DDD0
void CItemStaticOption::Init()
{
	this->Load();

	this->InitHooks();
}

// dump 10D3DDA0
void CItemStaticOption::InitHooks()
{
	SetOp(0x008E5F47, ASM_JMP, (DWORD)&Tooltip1);
	SetOp(0x009631A0, ASM_JMP, (DWORD)&Tooltip2);
}

// dump 10D43C90: std::regex "Automatic\s+HP\s+Recovery\s+([1-7])\s*%?" (10E86D80, flags icase 0x100, a static of the
// function) searched in the text; the first match is replaced by "Automatic HP Recovery +" (10E86DB0) + std::to_string of
// the rate of the level truncated to int (cvttss2si, CItemExt +0x6C + 4 * level) + "%". Matched here without <regex> (the
// pattern has no alternative a backtracking could take: each \s+ / \s* ends at the next literal, %? is optional), same
// leftmost match, ECMAScript \s (space, \t \n \v \f \r) and letters compared without case.
static bool IsRegexSpace(char cChar)
{
	return cChar == ' ' || (cChar >= '\t' && cChar <= '\r');
}

static bool MatchWord(const std::string& strText, size_t& Pos, const char* lpszWord)
{
	for (size_t i = 0; lpszWord[i] != 0; i++, Pos++)
	{
		if (Pos >= strText.size() || tolower((BYTE)strText[Pos]) != lpszWord[i])
		{
			return false;
		}
	}

	return true;
}

static bool MatchSpaces(const std::string& strText, size_t& Pos, bool bOne)
{
	size_t Start = Pos;

	while (Pos < strText.size() && IsRegexSpace(strText[Pos]) != false)
	{
		Pos++;
	}

	return bOne == false || Pos > Start;
}

void CItemStaticOption::ApplyHPRecoveryRate(std::string& strText)
{
	for (size_t Start = 0; Start < strText.size(); Start++)
	{
		size_t Pos = Start;

		if (MatchWord(strText, Pos, "automatic") == false || MatchSpaces(strText, Pos, true) == false
			|| MatchWord(strText, Pos, "hp") == false || MatchSpaces(strText, Pos, true) == false
			|| MatchWord(strText, Pos, "recovery") == false || MatchSpaces(strText, Pos, true) == false)
		{
			continue;
		}

		if (Pos >= strText.size() || strText[Pos] < '1' || strText[Pos] > '7')
		{
			continue;
		}

		int iLevel = strText[Pos] - '0';

		Pos++;

		MatchSpaces(strText, Pos, false);

		if (Pos < strText.size() && strText[Pos] == '%')
		{
			Pos++;
		}

		std::string strRate = "Automatic HP Recovery +" + std::to_string(TruncateStaticOptionFloat(gItemExt.GetHPRecoveryLevel(iLevel - 1))) + "%";

		strText.replace(Start, Pos - Start, strRate);
		return;
	}
}

// dump 10D3F350: the text of the main, "<BR>" when there are lines (the first "<BR>" of the text goes with more than
// 8 lines) and every line formatted by CExpToolTip; the lines are cleared
void CItemStaticOption::BuildTooltipText(const char* lpszText)
{
	g_TooltipText = lpszText;

	CItemStaticOption::ApplyHPRecoveryRate(g_TooltipText);	// dump 10D3F3A1

	std::vector<ITEM_OPTION_LINE>& Line = gItemStaticOption.GetLines();

	if (Line.size() != 0)
	{
		g_TooltipText.append("<BR>", 4);
	}

	if (Line.size() > 8)
	{
		size_t Pos = g_TooltipText.find("<BR>");

		if (Pos != std::string::npos)
		{
			g_TooltipText.erase(Pos, 4);
		}
	}

	for (size_t i = 0; i < Line.size(); i++)
	{
		std::string Text;

		CExpToolTip::FormatLine(Line[i].Text.c_str(), &Text, Line[i].Color, false);

		g_TooltipText.append(Text);
	}

	Line.clear();
}

// dump 10D3DD80
const char* CItemStaticOption::GetTooltipText()
{
	return g_TooltipText.c_str();
}

// dump 10D3DDE0
void CItemStaticOption::Load()
{
	FILE* hFile = fopen(ITEMSTATICOPTION_FILE, "rb");

	if (hFile == NULL)
	{
		MessageBoxA(NULL, "ItemOptionSystem_Exc.bmd file not found", "Error", MB_ICONERROR);
		ExitProcess(0);
	}

	// Close the ordinary file if the existing vector allocation unwinds.
	std::unique_ptr<FILE, int(*)(FILE*)> FileOwner(hFile, &fclose);

	fseek(hFile, 0, SEEK_END);
	long lSize = ftell(hFile);
	fseek(hFile, 0, SEEK_SET);

	std::vector<BYTE> vtData((lSize > 0) ? lSize : 0);

	if (lSize > 0)
	{
		fread(&vtData[0], 1, lSize, hFile);
	}

	FileOwner.reset();

	ServerInfoDecodeBMD(vtData);	// dump 10D3DE90: XOR with 10EDF980 (the same 32 bytes as 10EDF86C)

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_buffer(vtData.empty() ? "" : (const char*)&vtData[0], vtData.size(), pugi::parse_default, pugi::encoding_auto);

	if (res.status != pugi::status_ok)
	{
		return;	// dump 10D3DED4: corrupted -> nothing loaded, no message
	}

	this->m_ItemOption.clear();
	this->m_MuunOption.clear();
	this->m_SocketOption.clear();
	this->m_String.clear();
	this->m_Requirement.clear();

	pugi::xml_node ItemOptionSystem = file.child("ItemOptionSystem");
	pugi::xml_node Notices = ItemOptionSystem.child("Notices");

	this->m_bEnabled = ItemOptionSystem.attribute("Enabled").as_bool(false);
	this->m_bPrintNotice = Notices.attribute("PrintRequirementNotice").as_bool(false);
	this->m_btNoticeColor = (BYTE)Notices.attribute("ColorID").as_int(0);

	for (pugi::xml_node String = Notices.child("Strings").child("String"); String; String = String.next_sibling())
	{
		this->m_String.push_back(String.attribute("Text").as_string(""));
	}

	for (pugi::xml_node Req = Notices.child("Requirements").child("Req"); Req; Req = Req.next_sibling())
	{
		this->m_Requirement.push_back(Req.attribute("Text").as_string(""));
	}

	for (pugi::xml_node Item = ItemOptionSystem.child("Items").child("Item"); Item; Item = Item.next_sibling())
	{
		ITEM_STATIC_OPTION Option;

		memset(&Option, 0, sizeof(Option));

		short sItem = (short)(WORD)(((unsigned int)Item.attribute("Cat").as_int(0) << 9) + (unsigned int)Item.attribute("Index").as_int(0));

		Option.OptionIndex = Item.attribute("OptionIndex").as_int(0);
		Option.OptionValue = TruncateStaticOptionFloat(Item.attribute("OptionValue").as_float(0));
		Option.OptionProbability = TruncateStaticOptionFloat(Item.attribute("OptionProbability").as_float(0));
		Option.Ancient = (short)Item.attribute("Ancient").as_int(0);
		Option.Excellent = (BYTE)Item.attribute("Excellent").as_int(0);
		Option.MinLevel = (BYTE)Item.attribute("MinLevel").as_int(0);
		Option.SocketCount = (BYTE)Item.attribute("SocketCount").as_int(0);
		Option.SpecialOpt = (BYTE)Item.attribute("SpecialOpt").as_int(0);
		Option.LegendaryWeapon = (BYTE)Item.attribute("LegendaryWeapon").as_int(0);

		this->m_ItemOption[sItem].push_back(Option);
	}

	for (pugi::xml_node Item = ItemOptionSystem.child("Muun").child("Item"); Item; Item = Item.next_sibling())
	{
		MUUN_STATIC_OPTION Option;

		memset(&Option, 0, sizeof(Option));

		short sItem = (short)(WORD)(((unsigned int)Item.attribute("Cat1").as_int(0) << 9) + (unsigned int)Item.attribute("Index1").as_int(0));

		Option.OptionIndex = Item.attribute("OptionIndex").as_int(0);
		Option.OptionValue = Item.attribute("OptionValue").as_float(0);
		Option.OptionProbability = Item.attribute("OptionProbability").as_float(0);
		Option.MinLevel1 = (BYTE)Item.attribute("MinLevel1").as_int(0);
		Option.MaxLevel1 = (BYTE)Item.attribute("MaxLevel1").as_int(0);
		Option.IsGrouped = Item.attribute("IsGrouped").as_bool(false);
		Option.Item2 = (WORD)(((unsigned int)Item.attribute("Cat2").as_int(0) << 9) + (unsigned int)Item.attribute("Index2").as_int(0));
		Option.Item3 = (WORD)(((unsigned int)Item.attribute("Cat3").as_int(0) << 9) + (unsigned int)Item.attribute("Index3").as_int(0));
		Option.MinLevel2 = (BYTE)Item.attribute("MinLevel2").as_int(0);
		Option.MaxLevel2 = (BYTE)Item.attribute("MaxLevel2").as_int(0);
		Option.MinLevel3 = (BYTE)Item.attribute("MinLevel3").as_int(0);
		Option.MaxLevel3 = (BYTE)Item.attribute("MaxLevel3").as_int(0);

		this->m_MuunOption[sItem].push_back(Option);
	}

	for (pugi::xml_node Item = ItemOptionSystem.child("Socket").child("Item"); Item; Item = Item.next_sibling())
	{
		SOCKET_STATIC_OPTION Option;

		memset(&Option, 0, sizeof(Option));

		short sItem = (short)(WORD)(((unsigned int)Item.attribute("Cat").as_int(0) << 9) + (unsigned int)Item.attribute("Index").as_int(0));

		Option.OptionIndex = Item.attribute("OptionIndex").as_int(0);
		Option.OptionValue = Item.attribute("OptionValue").as_float(0);
		Option.OptionProbability = Item.attribute("OptionProbability").as_float(0);
		Option.MinLevel = (BYTE)Item.attribute("MinLevel").as_int(0);
		Option.MaxLevel = (BYTE)Item.attribute("MaxLevel").as_int(0);
		Option.SeedMinLevel = (BYTE)Item.attribute("SeedMinLevel").as_int(0);
		Option.SeedMaxLevel = (BYTE)Item.attribute("SeedMaxLevel").as_int(0);
		Option.SeedCount[0] = (BYTE)Item.attribute("SeedCountFire").as_int(0);
		Option.SeedCount[1] = (BYTE)Item.attribute("SeedCountWater").as_int(0);
		Option.SeedCount[2] = (BYTE)Item.attribute("SeedCountIce").as_int(0);
		Option.SeedCount[3] = (BYTE)Item.attribute("SeedCountWind").as_int(0);
		Option.SeedCount[4] = (BYTE)Item.attribute("SeedCountLight").as_int(0);
		Option.SeedCount[5] = (BYTE)Item.attribute("SeedCountEarth").as_int(0);

		this->m_SocketOption[sItem].push_back(Option);
	}
}

// dump 10D3F620
void CItemStaticOption::ApplyNoNotice(BYTE* lpItem)
{
	this->Apply(lpItem, false);
}

// dump 10D3F630
void CItemStaticOption::ApplyNotice(BYTE* lpItem)
{
	this->Apply(lpItem, true);
}

// dump 10D3F640: the lines of the item options (Muun options when the owner object +0x250 is 0x0C)
void CItemStaticOption::Apply(BYTE* lpItem, bool bNotice)
{
	short sItem = *(short*)(lpItem + 0x10);
	BYTE btLevel = (BYTE)((*(int*)(lpItem + 0x14) >> 3) & 0x0F);
	char szRequirement[ITEMOPTION_REQ_SIZE];

	if ((*(BYTE**)lpItem)[0x250] != 0x0C)
	{
		std::map<short, std::vector<ITEM_STATIC_OPTION> >::iterator it = this->m_ItemOption.find(sItem);

		if (it == this->m_ItemOption.end())
		{
			return;
		}

		for (size_t i = 0; i < it->second.size(); i++)
		{
			ITEM_STATIC_OPTION* lpOption = &it->second[i];
			int iCheck = this->CheckRequirements(lpOption, lpItem, btLevel, bNotice);

			if (iCheck == ITEMOPTION_CHECK_SKIP)
			{
				continue;
			}

			ITEM_OPTION_LINE Line;

			Line.Failed = iCheck == ITEMOPTION_CHECK_FAILED;
			Line.Color = this->GetOptionColor((BYTE)lpOption->OptionIndex);
			Line.Text = this->GetOptionText((BYTE)lpOption->OptionIndex, lpOption->OptionValue, lpOption->OptionProbability);

			if (Line.Failed != false)
			{
				this->GetRequirementText(*lpOption, szRequirement);

				Line.Text += szRequirement;
				Line.Color = this->m_btNoticeColor;
			}

			this->m_Line.push_back(Line);
		}

		return;
	}

	std::map<short, std::vector<MUUN_STATIC_OPTION> >::iterator it = this->m_MuunOption.find(sItem);

	if (it == this->m_MuunOption.end())
	{
		return;
	}

	for (size_t i = 0; i < it->second.size(); i++)
	{
		MUUN_STATIC_OPTION* lpOption = &it->second[i];
		ITEM_OPTION_LINE Line;

		Line.Failed = btLevel < lpOption->MinLevel1 || btLevel > lpOption->MaxLevel1;
		Line.Color = this->GetOptionColor((BYTE)lpOption->OptionIndex);
		Line.Text = this->GetOptionText((BYTE)lpOption->OptionIndex, TruncateStaticOptionFloat(lpOption->OptionValue), TruncateStaticOptionFloat(lpOption->OptionProbability));

		if (Line.Failed != false)
		{
			this->GetMuunRequirementText(*lpOption, szRequirement);

			Line.Text += szRequirement;
			Line.Color = this->m_btNoticeColor;
		}

		this->m_Line.push_back(Line);
	}
}

// dump 10D3D860: OK / FAILED (or SKIP when the caller does not show requirements) / SKIP
int CItemStaticOption::CheckRequirements(const ITEM_STATIC_OPTION* lpOption, BYTE* lpItem, BYTE btLevel, bool bNotice)
{
	int iFailed = (bNotice != false) ? ITEMOPTION_CHECK_FAILED : ITEMOPTION_CHECK_SKIP;

	if (lpOption->LegendaryWeapon > 0)
	{
		if (CItemExt::IsItemCheck2D(lpItem) == false)
		{
			return ITEMOPTION_CHECK_SKIP;
		}

		if (CItemExt::CountSlotBits(lpItem + 0x73) >= lpOption->LegendaryWeapon)
		{
			return ITEMOPTION_CHECK_OK;
		}

		return iFailed;
	}

	if (lpOption->Excellent != 0 && CItemExt::HasExtraOptions(lpItem) == false)
	{
		return iFailed;
	}

	int iExtraOptions = CItemExt::CountExtraOptions(lpItem);

	if (lpOption->Excellent > iExtraOptions)
	{
		return iFailed;
	}

	if (lpOption->SocketCount > 0 && ((bool(__thiscall*)(void*, int))MAIN_ITEM_CHECK)(lpItem, 2) != false)
	{
		if (lpOption->SocketCount > CItemExt::CountSocketOptions(lpItem + 0x73, lpItem[0x3B], lpItem[0x3A]))
		{
			return iFailed;
		}
	}

	if (lpOption->Ancient > 0)
	{
		if (lpItem[0x3B] == 0)
		{
			return iFailed;
		}
	}
	else if (lpOption->Ancient == 0 && lpItem[0x3B] > 0)
	{
		return iFailed;
	}

	if (lpOption->MinLevel != 0 && btLevel < lpOption->MinLevel)
	{
		return iFailed;
	}

	if (lpOption->SpecialOpt != 0 && (lpItem[0x3A] & lpOption->SpecialOpt) != lpOption->SpecialOpt)
	{
		return ITEMOPTION_CHECK_SKIP;
	}

	return ITEMOPTION_CHECK_OK;
}

// dump 10D3D960: String 0, then Req 0 (level), Req 2 (extra options), Req 1 (ancient), Req 3 (sockets)
void CItemStaticOption::GetRequirementText(ITEM_STATIC_OPTION Option, char* lpszText)
{
	if (lpszText == NULL)
	{
		return;
	}

	lpszText[0] = 0;

	if (this->m_String.empty()
		|| (Option.MinLevel != 0 && this->m_Requirement.size() < 1)
		|| (Option.Excellent != 0 && this->m_Requirement.size() < 3)
		|| (Option.Ancient > 0 && this->m_Requirement.size() < 2)
		|| (Option.SocketCount != 0 && this->m_Requirement.size() < 4))
	{
		return;
	}

	char szText[ITEMOPTION_REQ_SIZE];

	_snprintf_s(lpszText, ITEMOPTION_REQ_SIZE, _TRUNCATE, this->m_String[0].c_str());

	if (Option.MinLevel != 0)
	{
		_snprintf_s(szText, sizeof(szText), _TRUNCATE, this->m_Requirement[0].c_str(), Option.MinLevel);
		strncat_s(lpszText, ITEMOPTION_REQ_SIZE, szText, _TRUNCATE);
	}

	if (Option.Excellent != 0)
	{
		_snprintf_s(szText, sizeof(szText), _TRUNCATE, this->m_Requirement[2].c_str(), Option.Excellent);
		strncat_s(lpszText, ITEMOPTION_REQ_SIZE, szText, _TRUNCATE);
	}

	if (Option.Ancient > 0)
	{
		_snprintf_s(szText, sizeof(szText), _TRUNCATE, this->m_Requirement[1].c_str(), (int)Option.Ancient);
		strncat_s(lpszText, ITEMOPTION_REQ_SIZE, szText, _TRUNCATE);
	}

	if (Option.SocketCount != 0)
	{
		_snprintf_s(szText, sizeof(szText), _TRUNCATE, this->m_Requirement[3].c_str(), Option.SocketCount);
		strncat_s(lpszText, ITEMOPTION_REQ_SIZE, szText, _TRUNCATE);
	}
}

// dump 10D3DB40: String 0, Req 0 (minimum level), Req 2 (maximum level) and ")" (10E86D6C)
void CItemStaticOption::GetMuunRequirementText(MUUN_STATIC_OPTION Option, char* lpszText)
{
	if (lpszText == NULL)
	{
		return;
	}

	lpszText[0] = 0;

	if (this->m_String.empty()
		|| (Option.MinLevel1 != 0 && this->m_Requirement.size() < 1)
		|| (Option.MaxLevel1 != 0 && this->m_Requirement.size() < 3))
	{
		return;
	}

	char szText[ITEMOPTION_REQ_SIZE];

	_snprintf_s(lpszText, ITEMOPTION_REQ_SIZE, _TRUNCATE, this->m_String[0].c_str());

	if (Option.MinLevel1 != 0)
	{
		_snprintf_s(szText, sizeof(szText), _TRUNCATE, this->m_Requirement[0].c_str(), Option.MinLevel1);
		strncat_s(lpszText, ITEMOPTION_REQ_SIZE, szText, _TRUNCATE);
	}

	if (Option.MaxLevel1 != 0)
	{
		_snprintf_s(szText, sizeof(szText), _TRUNCATE, this->m_Requirement[2].c_str(), Option.MaxLevel1);
		strncat_s(lpszText, ITEMOPTION_REQ_SIZE, szText, _TRUNCATE);
	}

	strncat_s(lpszText, ITEMOPTION_REQ_SIZE, ")", _TRUNCATE);
}

// dump 10D3DC60
int CItemStaticOption::GetOptionColor(BYTE btOption)
{
	return gLanguage.GetColor(LANGUAGE_OPTION_TEXT, btOption);
}

// dump 10D3DC80: CLanguage section 12 text of the option with value / probability, or the error text past 0x38
std::string CItemStaticOption::GetOptionText(BYTE btOption, int iValue, int iProbability)
{
	char szText[ITEMOPTION_TEXT_SIZE];

	memset(szText, 0, sizeof(szText));

	if (btOption <= ITEMOPTION_MAX_TEXT_OPTION)
	{
		std::string strFormat = gLanguage.GetText(LANGUAGE_OPTION_TEXT, btOption);

		_snprintf_s(szText, sizeof(szText), _TRUNCATE, strFormat.c_str(), iValue, iProbability);
	}
	else
	{
		_snprintf_s(szText, sizeof(szText), _TRUNCATE, "Error: Option : %d Rate %d", btOption, iProbability);
	}

	return std::string(szText);
}
