// DiscordLink.cpp: DISCORDLINK - in-game command /discord <code> for the account linking of IGC.DiscordBot.
#include "stdafx.h"
#include "DiscordLink.h"
#include "user.h"
#include "TNotice.h"	// not used: messages go through MsgOutput

#include <stdio.h>
#include <string.h>

DiscordLink g_DiscordLink;

namespace
{
	// Player messages (Spanish by default, editable in DiscordLink.ini [Messages]).
	struct Messages
	{
		char Usage[128];
		char Disabled[128];
		char Pending[128];
	};

	void ExeFolder(char* szOut, int iSize)
	{
		GetModuleFileNameA(NULL, szOut, iSize);
		char* p = strrchr(szOut, '\\');
		if (p != NULL)
		{
			p[1] = 0;
		}
	}

	void ReadIni(const char* szFile, const char* szSection, const char* szKey, const char* szDefault, char* szOut, int iSize)
	{
		GetPrivateProfileStringA(szSection, szKey, szDefault, szOut, iSize, szFile);
	}

	// Keeps only letters and digits, upper case. Returns the length.
	int NormalizeCode(const char* szCode, char* szOut, int iSize)
	{
		int n = 0;

		if (szCode == NULL)
		{
			szOut[0] = 0;
			return 0;
		}

		for (const char* p = szCode; *p != 0 && n < iSize - 1; p++)
		{
			char c = *p;

			if (c >= 'a' && c <= 'z')
			{
				c = (char)(c - 'a' + 'A');
			}

			if ((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9'))
			{
				szOut[n++] = c;
			}
		}

		szOut[n] = 0;
		return n;
	}

	void Tell(int aIndex, const char* szText)
	{
		MsgOutput(aIndex, (char*)szText);
	}
}

void DiscordLink::Command(int aIndex, const char* szCode)
{
	LPOBJ lpObj = &gObj[aIndex];

	char szFolder[MAX_PATH] = {};
	ExeFolder(szFolder, MAX_PATH);
	char szIni[MAX_PATH] = {};
	_snprintf_s(szIni, sizeof(szIni), _TRUNCATE, "%sDiscordLink.ini", szFolder);

	if (GetPrivateProfileIntA("DiscordLink", "Enable", 1, szIni) == 0)
	{
		char szDisabled[128];
		ReadIni(szIni, "Messages", "Disabled", "La vinculacion con Discord esta desactivada.", szDisabled, sizeof(szDisabled));
		Tell(aIndex, szDisabled);
		return;
	}

	Messages msg;
	ReadIni(szIni, "Messages", "Usage", "Uso: /discord <codigo>. Pide el codigo en Discord con /vincular.", msg.Usage, sizeof(msg.Usage));
	ReadIni(szIni, "Messages", "Pending", "Solicitud enviada. Revisa Discord en unos segundos.", msg.Pending, sizeof(msg.Pending));

	char szNorm[20];
	int iLen = NormalizeCode(szCode, szNorm, sizeof(szNorm));

	if (iLen < 4 || iLen > 12)
	{
		Tell(aIndex, msg.Usage);
		return;
	}

	char szQueue[MAX_PATH] = {};
	ReadIni(szIni, "DiscordLink", "QueuePath", "..\\DiscordBot\\linkqueue", szQueue, sizeof(szQueue));

	char szQueueFull[MAX_PATH] = {};
	if ((szQueue[0] != 0 && szQueue[1] == ':') || szQueue[0] == '\\')
	{
		strcpy_s(szQueueFull, szQueue);
	}
	else
	{
		_snprintf_s(szQueueFull, sizeof(szQueueFull), _TRUNCATE, "%s%s", szFolder, szQueue);
	}


	char szRedeemDir[MAX_PATH], szRedeem[MAX_PATH], szTmp[MAX_PATH];
	_snprintf_s(szRedeemDir, sizeof(szRedeemDir), _TRUNCATE, "%s\\redeem", szQueueFull);
	_snprintf_s(szRedeem, sizeof(szRedeem), _TRUNCATE, "%s\\%s_%lu.txt", szRedeemDir, szNorm, GetTickCount());
	_snprintf_s(szTmp, sizeof(szTmp), _TRUNCATE, "%s.tmp", szRedeem);

	if (GetFileAttributesA(szRedeemDir) == INVALID_FILE_ATTRIBUTES)
	{
		g_Log.AddC(TColor::Red, "[DiscordLink] queue folder %s not found (start IGC.DiscordBot once, or check QueuePath in DiscordLink.ini)", szRedeemDir);
		Tell(aIndex, msg.Pending);
		return;
	}

	FILE* fp = NULL;
	if (fopen_s(&fp, szTmp, "w") != 0 || fp == NULL)
	{
		g_Log.AddC(TColor::Red, "[DiscordLink] cannot write %s", szTmp);
		Tell(aIndex, msg.Pending);
		return;
	}

	fprintf(fp, "[Redeem]\nCode=%s\nAccount=%s\nCharacter=%s\n", szNorm, lpObj->AccountID, lpObj->Name);
	fclose(fp);

	if (!MoveFileExA(szTmp, szRedeem, MOVEFILE_REPLACE_EXISTING))
	{
		DeleteFileA(szTmp);
		g_Log.AddC(TColor::Red, "[DiscordLink] cannot create %s", szRedeem);
		Tell(aIndex, msg.Pending);
		return;
	}

	g_Log.Add("[DiscordLink] link request from [%s][%s]", lpObj->AccountID, lpObj->Name);

	// No wait here: this runs on the GameServer's main thread. The DiscordBot checks the code and answers the player
	// privately in Discord (/vincular reply and nickname); the result file is only for diagnostics.
	Tell(aIndex, msg.Pending);
}

