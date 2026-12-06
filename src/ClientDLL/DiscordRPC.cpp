//////////////////////////////////////////////////////////////////////
// DiscordRPC.cpp
#include "stdafx.h"
#include "DiscordRPC.h"
#include "GameProtocol.h"
#include "MapAttrExt.h"
#include "ServerInfo.h"
#include <ctime>

CDiscordRPC gDiscordRPC;

static std::string JsonEscape(const std::string& strText)
{
	std::string strOut;

	for (size_t i = 0; i < strText.size(); i++)
	{
		unsigned char c = (unsigned char)strText[i];

		if (c == '"' || c == '\\')
		{
			strOut += '\\';
			strOut += (char)c;
		}
		else if (c < 0x20)
		{
			char szCode[8];
			sprintf_s(szCode, sizeof(szCode), "\\u%04X", c);
			strOut += szCode;
		}
		else
		{
			strOut += (char)c;
		}
	}

	return strOut;
}

CDiscordRPC::CDiscordRPC()
{
	InitializeCriticalSection(&this->m_cs);
	this->m_hPipe = INVALID_HANDLE_VALUE;
	this->m_bPlaying = false;
	this->m_iLevel = 0;
	this->m_iMasterLevel = 0;
	this->m_iReset = 0;
	this->m_iMap = -1;
	this->m_lDirty = 1;
	this->m_llStart = 0;
	this->m_iNonce = 0;
}

void CDiscordRPC::Init()
{
	if (g_ServerInfo.GetDiscordEnabled() == false)
	{
		return;
	}

	this->m_llStart = (long long)time(NULL);

	HANDLE hThread = CreateThread(NULL, 0, &CDiscordRPC::WorkerThread, this, 0, NULL);

	if (hThread != NULL)
	{
		CloseHandle(hThread);
	}
}

void CDiscordRPC::SetMenu()
{
	EnterCriticalSection(&this->m_cs);
	this->m_bPlaying = false;
	LeaveCriticalSection(&this->m_cs);

	InterlockedExchange(&this->m_lDirty, 1);
}

void CDiscordRPC::SetCharacter(const wchar_t* lpszName, int iLevel, int iMasterLevel, int iReset)
{
	char szName[64] = { 0 };

	WideCharToMultiByte(CP_UTF8, 0, lpszName, -1, szName, sizeof(szName) - 1, NULL, NULL);

	EnterCriticalSection(&this->m_cs);
	bool bChanged = this->m_bPlaying == false || this->m_strName != szName || this->m_iLevel != iLevel || this->m_iMasterLevel != iMasterLevel || this->m_iReset != iReset;
	this->m_bPlaying = true;
	this->m_strName = szName;
	this->m_iLevel = iLevel;
	this->m_iMasterLevel = iMasterLevel;
	this->m_iReset = iReset;
	LeaveCriticalSection(&this->m_cs);

	if (bChanged)
	{
		InterlockedExchange(&this->m_lDirty, 1);
	}
}

DWORD WINAPI CDiscordRPC::WorkerThread(LPVOID lpParam)
{
	((CDiscordRPC*)lpParam)->Run();
	return 0;
}

void CDiscordRPC::Run()
{
	DWORD dwLastTry = 0;

	while (true)
	{
		Sleep(1000);

		if (this->m_hPipe == INVALID_HANDLE_VALUE)
		{
			if (dwLastTry != 0 && GetTickCount() - dwLastTry < DISCORD_RETRY_SECONDS * 1000)
			{
				continue;
			}

			dwLastTry = GetTickCount();

			if (this->Connect() == false)
			{
				continue;
			}

			InterlockedExchange(&this->m_lDirty, 1);
		}

		this->DrainPipe();

		int iMap = *(int*)MAIN_MAP_NUMBER;

		if (iMap != this->m_iMap)
		{
			this->m_iMap = iMap;
			InterlockedExchange(&this->m_lDirty, 1);
		}

		if (InterlockedExchange(&this->m_lDirty, 0) != 0)
		{
			if (this->WriteFrame(1, this->BuildActivity()) == false)
			{
				this->Disconnect();
			}
		}
	}
}

bool CDiscordRPC::Connect()
{
	for (int i = 0; i < 10; i++)
	{
		char szPipe[64];

		sprintf_s(szPipe, sizeof(szPipe), "\\\\.\\pipe\\discord-ipc-%d", i);

		HANDLE hPipe = CreateFileA(szPipe, GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, NULL);

		if (hPipe == INVALID_HANDLE_VALUE)
		{
			continue;
		}

		this->m_hPipe = hPipe;

		if (this->WriteFrame(0, "{\"v\":1,\"client_id\":\"" + JsonEscape(g_ServerInfo.GetDiscordAppID()) + "\"}") == false)
		{
			this->Disconnect();
			continue;
		}

		return true;
	}

	return false;
}

void CDiscordRPC::Disconnect()
{
	if (this->m_hPipe != INVALID_HANDLE_VALUE)
	{
		CloseHandle(this->m_hPipe);
		this->m_hPipe = INVALID_HANDLE_VALUE;
	}
}

bool CDiscordRPC::WriteFrame(int iOpcode, const std::string& strJson)
{
	std::string strFrame(8, '\0');
	int iLength = (int)strJson.size();

	memcpy(&strFrame[0], &iOpcode, 4);
	memcpy(&strFrame[4], &iLength, 4);
	strFrame += strJson;

	DWORD dwWritten = 0;

	return WriteFile(this->m_hPipe, strFrame.data(), (DWORD)strFrame.size(), &dwWritten, NULL) != FALSE && dwWritten == strFrame.size();
}

// Discord answers every frame (READY, SET_ACTIVITY result): read them so the pipe never fills
void CDiscordRPC::DrainPipe()
{
	DWORD dwAvailable = 0;

	while (PeekNamedPipe(this->m_hPipe, NULL, 0, NULL, &dwAvailable, NULL) != FALSE && dwAvailable > 0)
	{
		char szBuffer[1024];
		DWORD dwRead = 0;

		if (ReadFile(this->m_hPipe, szBuffer, min(dwAvailable, (DWORD)sizeof(szBuffer)), &dwRead, NULL) == FALSE || dwRead == 0)
		{
			break;
		}
	}

	if (GetLastError() == ERROR_BROKEN_PIPE)
	{
		this->Disconnect();
	}
}

std::string CDiscordRPC::BuildActivity()
{
	std::string strDetails;
	std::string strState;

	EnterCriticalSection(&this->m_cs);

	if (this->m_bPlaying)
	{
		char szText[128];

		if (this->m_iReset > 0)
			sprintf_s(szText, sizeof(szText), "Lv %d | ML %d | Resets %d", this->m_iLevel, this->m_iMasterLevel, this->m_iReset);
		else
			sprintf_s(szText, sizeof(szText), "Lv %d | ML %d", this->m_iLevel, this->m_iMasterLevel);

		strDetails = this->m_strName + " - " + szText;
	}
	else
	{
		strDetails = g_ServerInfo.GetDiscordMenuText();
	}

	bool bPlaying = this->m_bPlaying;

	LeaveCriticalSection(&this->m_cs);

	if (bPlaying && this->m_iMap >= 0 && g_ServerInfo.GetDiscordShowMap() != false)
	{
		strState = "Map: " + GameProtocol::GetMapText(this->m_iMap);
	}

	char szHead[64];

	sprintf_s(szHead, sizeof(szHead), "{\"cmd\":\"SET_ACTIVITY\",\"args\":{\"pid\":%u,\"activity\":{", GetCurrentProcessId());

	std::string strJson = szHead;

	strJson += "\"details\":\"" + JsonEscape(strDetails) + "\"";

	if (strState.size() >= 2)
	{
		strJson += ",\"state\":\"" + JsonEscape(strState) + "\"";
	}

	strJson += ",\"timestamps\":{\"start\":" + std::to_string(this->m_llStart) + "}";
	if (g_ServerInfo.GetDiscordLargeImage().empty() == false)
	{
		strJson += ",\"assets\":{\"large_image\":\"" + JsonEscape(g_ServerInfo.GetDiscordLargeImage()) + "\"";

		if (g_ServerInfo.GetDiscordLargeText().size() >= 2)
		{
			strJson += ",\"large_text\":\"" + JsonEscape(g_ServerInfo.GetDiscordLargeText()) + "\"";
		}

		strJson += "}";
	}
	strJson += "}},\"nonce\":\"" + std::to_string(++this->m_iNonce) + "\"}";

	return strJson;
}
