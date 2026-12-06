//////////////////////////////////////////////////////////////////////
// ServerListDisplay.cpp
#include "stdafx.h"
#include <memory>
#include "ServerListDisplay.h"
#include "Language.h"
#include "ServerInfo.h"
#include "HookManager.h"
#include "..\Library\Pugixml\src\pugixml.hpp"

CServerListDisplay gServerListDisplay;

typedef BYTE* (__thiscall* tServerEntryCreate)(BYTE* lpEntry);
typedef DWORD (__thiscall* tServerGroupValue)(BYTE* lpGroup);
typedef void (__thiscall* tServerGroupAdd)(BYTE* lpGroup, BYTE* lpEntry);
typedef char* (__thiscall* tGlobalText)(void* lpThis, int iIndex);

static char g_szBattleTag[SERVER_DISPLAY_TAG_SIZE] = "Battle";	// dump 10FDB408

static DWORD g_dwServerTextNext = 0x00E0C3A0;		// dump 10EDFCE4
static DWORD g_dwGetColors = (DWORD)&CServerListDisplay::GetColors;

// dump 10D80580 (jmp at 0xE0C365): entry [ebp - 0x94], item [ebp - 0x88] + [ebp - 0x98] * 0xE0 + 0x1620, default
// colors of the type at [ebp - 0x84 + type * 16]; then 0x6C4B4B (item, entry text +0x15, colors)
static void __declspec(naked) ServerTextHook()
{
	__asm
	{
		IMUL EAX, DWORD PTR SS:[EBP - 0x98], 0xE0;
		MOV ECX, DWORD PTR SS:[EBP - 0x88];
		LEA ECX, DWORD PTR DS:[ECX + EAX + 0x1620];
		PUSH ECX;
		MOV EDX, DWORD PTR SS:[EBP - 0x94];
		MOVZX EAX, BYTE PTR DS:[EDX + 0x14];
		SHL EAX, 4;
		LEA EAX, DWORD PTR SS:[EBP + EAX - 0x84];
		PUSH EAX;
		MOVZX EAX, BYTE PTR DS:[EDX + 0x14];
		PUSH EAX;
		PUSH DWORD PTR DS:[EDX + 0xC];
		CALL DWORD PTR DS:[g_dwGetColors];
		POP ECX;
		PUSH EAX;
		MOV EDX, DWORD PTR SS:[EBP - 0x94];
		ADD EDX, 0x15;
		PUSH EDX;
		MOV EDX, MAIN_SERVER_SET_TEXT;
		CALL EDX;
		JMP DWORD PTR DS:[g_dwServerTextNext];
	}
}

// dump 10D803D0
CServerListDisplay::CServerListDisplay()
{
	this->m_bEnable = false;
}

// dump 10D80400
CServerListDisplay::~CServerListDisplay()
{
	for (size_t i = 0; i < this->m_Server.size(); i++)
	{
		delete this->m_Server[i];
	}

	this->m_Server.clear();
}

// dump 10D80990: the file, then InitHooks
void CServerListDisplay::Init()
{
	FILE* hFile = fopen(SERVERLISTDISPLAY_FILE, "rb");

	if (hFile == NULL)
	{
		MessageBoxA(NULL, "ServerListDisplay.bmd file not found", "Error", MB_ICONERROR);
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

	ServerInfoDecodeBMD(vtData);	// dump 10D80A40: XOR with 10EDFCC4 (the same 32 bytes as 10EDF86C)

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_buffer(vtData.empty() ? "" : (const char*)&vtData[0], vtData.size(), pugi::parse_default, pugi::encoding_auto);

	if (res.status != pugi::status_ok)
	{
		MessageBoxA(NULL, "ServerListDisplay.bmd file corrupted", "Error", MB_ICONERROR);
		ExitProcess(0);
	}

	pugi::xml_node ServerListDisplay = file.child("ServerListDisplay");

	this->m_bEnable = ServerListDisplay.attribute("Enable").as_bool(true);

	strncpy(g_szBattleTag, ServerListDisplay.attribute("BattleCoreIdentifierTag").as_string("Battle"), SERVER_DISPLAY_TAG_SIZE - 1);
	g_szBattleTag[SERVER_DISPLAY_TAG_SIZE - 1] = 0;

	for (pugi::xml_node Server = ServerListDisplay.child("Server"); Server; Server = Server.next_sibling())
	{
		SERVER_LIST_DISPLAY* lpInfo = new SERVER_LIST_DISPLAY;

		memset(lpInfo->Color, 0, sizeof(lpInfo->Color));	// the dump leaves the colors of the missing states as new returns them

		lpInfo->Code = Server.attribute("Code").as_int(0);
		lpInfo->Type = (BYTE)Server.attribute("Type").as_int(0);
		lpInfo->DisplayCode = Server.attribute("DisplayCode").as_bool(false);
		lpInfo->DisplayGroupName = Server.attribute("DisplayGroupName").as_bool(false);
		lpInfo->DisplayStatusText = Server.attribute("DisplayStatusText").as_bool(false);
		lpInfo->Text = Server.attribute("Text").as_string("");

		for (pugi::xml_node Color = Server.child("Color"); Color; Color = Color.next_sibling())
		{
			BYTE btState = (BYTE)Color.attribute("State").as_int(0);

			if (btState >= MAX_SERVER_DISPLAY_STATE)
			{
				continue;
			}

			BYTE btR = (BYTE)Color.attribute("R").as_int(0);
			BYTE btG = (BYTE)Color.attribute("G").as_int(0);
			BYTE btB = (BYTE)Color.attribute("B").as_int(0);
			BYTE btA = (BYTE)Color.attribute("A").as_int(0);

			lpInfo->Color[btState] = (btA << 24) | (btB << 16) | (btG << 8) | btR;
		}

		lpInfo->Color[MAX_SERVER_DISPLAY_STATE] = 0;

		this->m_Server.push_back(lpInfo);
	}

	this->InitHooks();
}

// dump 10D80930
void CServerListDisplay::InitHooks()
{
	DWORD dwBattleTag = (DWORD)g_szBattleTag;

	SetOp(0x00E0848E, ASM_CALL, (DWORD)&CServerListDisplay::AddServer);
	SetOp(0x00E0C365, ASM_JMP, (DWORD)&ServerTextHook);
	SetMemory(0x00E0C623, &dwBattleTag, 4);
	SetMemory(0x00E0CEE4, &dwBattleTag, 4);
}

// dump 10D804F0
SERVER_LIST_DISPLAY* CServerListDisplay::Find(int iCode, BYTE btType)
{
	if (this->m_bEnable == false)
	{
		return NULL;
	}

	for (size_t i = 0; i < this->m_Server.size(); i++)
	{
		if (this->m_Server[i]->Code == iCode && this->m_Server[i]->Type == btType)
		{
			return this->m_Server[i];
		}
	}

	return NULL;
}

// dump 10D80530
DWORD* __stdcall CServerListDisplay::GetColors(int iCode, BYTE btType, DWORD* lpDefault)
{
	SERVER_LIST_DISPLAY* lpInfo = gServerListDisplay.Find(iCode, btType);

	return (lpInfo != NULL) ? lpInfo->Color : lpDefault;
}

// dump 10D80620 (call at 0xE0848E): the entry of the main for the server iIndex of the group with its load
void __cdecl CServerListDisplay::AddServer(BYTE* lpGroup, int iIndex, int iLoad)
{
	BYTE* lpEntry = ((tServerEntryCreate)MAIN_SERVER_ENTRY_CREATE)((BYTE*)malloc(MAIN_SERVER_ENTRY_SIZE));

	*(DWORD*)(lpEntry + 0x04) = ((tServerGroupValue)MAIN_SERVER_GROUP_VALUE)(lpGroup);
	*(int*)(lpEntry + 0x0C) = iIndex;
	*(int*)(lpEntry + 0x08) = iIndex % 20 + 1;
	*(int*)(lpEntry + 0x10) = iLoad;
	lpEntry[0x14] = lpGroup[*(int*)(lpEntry + 0x08) + 0x1B];

	int iStatusText = (iLoad >= 0x80) ? 0x230 : ((iLoad < 100) ? 0x232 : 0x231);
	char* lpszText = (char*)(lpEntry + 0x15);
	char szTemp[256];

	memset(lpszText, 0, SERVER_DISPLAY_TEXT_SIZE);

	SERVER_LIST_DISPLAY* lpInfo = gServerListDisplay.Find(iIndex, lpEntry[0x14]);

	if (lpInfo != NULL)
	{
		if (lpInfo->DisplayGroupName == 1)
		{
			sprintf_s(szTemp, "%s", (char*)(lpGroup + 0x30));
			strcat_s(lpszText, SERVER_DISPLAY_TEXT_SIZE, szTemp);
		}

		if (lpInfo->DisplayCode == 1)
		{
			sprintf_s(szTemp, "-%d", *(int*)(lpEntry + 0x08));
			strcat_s(lpszText, SERVER_DISPLAY_TEXT_SIZE, szTemp);
		}

		if (lpInfo->Text.size() != 0)
		{
			sprintf_s(szTemp, " %s", lpInfo->Text.c_str());
			strcat_s(lpszText, SERVER_DISPLAY_TEXT_SIZE, szTemp);
		}

		if (lpInfo->DisplayStatusText == 1)
		{
			sprintf_s(szTemp, " %s", ((tGlobalText)MAIN_GLOBAL_TEXT)((void*)MAIN_GLOBAL_TEXT_OBJECT, iStatusText));
			strcat_s(lpszText, SERVER_DISPLAY_TEXT_SIZE, szTemp);
		}
	}
	else if (lpEntry[0x14] <= 3)
	{
		int iFormatIndex = 0xFA2 + lpEntry[0x14];
		char* lpszStatus = ((tGlobalText)MAIN_GLOBAL_TEXT)((void*)MAIN_GLOBAL_TEXT_OBJECT, iStatusText);
		int iNumber = *(int*)(lpEntry + 0x08);
		char* lpszFormat = ((tGlobalText)MAIN_GLOBAL_TEXT)((void*)MAIN_GLOBAL_TEXT_OBJECT, iFormatIndex);

		sprintf_s(lpszText, SERVER_DISPLAY_TEXT_SIZE, lpszFormat, (char*)(lpGroup + 0x30), iNumber, lpszStatus);
	}

	((tServerGroupAdd)MAIN_SERVER_GROUP_ADD)(lpGroup, lpEntry);
}
