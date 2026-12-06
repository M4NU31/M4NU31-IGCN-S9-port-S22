// ------------------------------
// Decompiled by Deathway
// Date : 2007-03-09
// ------------------------------
// WinUtil.cpp
//	GS-N	1.00.18	JPN	0x004A4E40	-	Completed

#include "stdafx.h"
#include "winutil.h"

static unsigned char bBuxCode[3]={0xFC, 0xCF, 0xAB};	// Xox Key for some interesthing things :)

void BuxConvert(char* buf, int size)
{
	int n;
	for (n=0;n<size;n++)
	{
		buf[n]^=bBuxCode[n%3] ;		// Nice trick from WebZen
	}
}

BOOL SpaceSyntexCheck(char* string)
{
	char* temp;
	
	temp = strchr(string, 32);
	if (temp ==0 )
	{
		return TRUE;
	}
	else
	{
		return FALSE;
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1406AF160: TRUE when the text has neither a quote (0x27) nor a space (0x20); the guild name
// of CGGuildMasterInfoSave and the search word of GDReqGetPartyMatchingList go to the database
BOOL QuoteSpaceSyntexCheck(char* string)
{
	if (strchr(string, 0x27) != NULL || strchr(string, 0x20) != NULL)
	{
		return FALSE;
	}

	return TRUE;
}

BOOL PercentSyntaxCheck(char* string)
{
	char* temp;

	temp = strchr(string, 37);
	if (temp == 0)
	{
		return TRUE;
	}
	else
	{
		return FALSE;
	}
}

// S22 IGC.GameServer_R_dump.exe sub_1406AF2F0: account (CSPJoinIdPassRequest) and personal store title
// (CPersonalStore::CGReqState) must not hold any of the 5 characters . ; ~ % '
BOOL SQLSyntexCheck(char* string)
{
	static const char szBadChar[5] = { '.', ';', '~', '%', '\'' };

	for (int i = 0; i < _countof(szBadChar); i++)
	{
		if (strchr(string, szBadChar[i]) != NULL)
		{
			return FALSE;
		}
	}

	return TRUE;
}

// S22 IGC.GameServer_R_dump.exe sub_1406AF1A0: doubles every quote of the string for the SQL text of the DataServer
// (CUnityBattleField::GDReqCancelUnityBattleField), FALSE only for a NULL string. The dump builds the result in a 256 byte
// buffer and copies it back over the source without a limit; here iSize bounds the copy back (the dump could write past the
// name of the client packet), the result is cut at iSize - 1 characters.
BOOL SQLQuoteEscape(char* string, int iSize)
{
	if (string == NULL)
	{
		return FALSE;
	}

	char szTemp[256];
	int iLen = 0;

	for (char * lpChar = string; *lpChar != 0; lpChar++)
	{
		if (iLen >= (int)sizeof(szTemp) - 2)
		{
			break;
		}

		szTemp[iLen++] = *lpChar;

		if (*lpChar == '\'')
		{
			szTemp[iLen++] = '\'';
		}
	}

	szTemp[iLen] = 0;

	if (iSize > 0)
	{
		int iCopy = (iLen < iSize - 1) ? iLen : iSize - 1;

		memcpy(string, szTemp, iCopy);
		string[iCopy] = 0;
	}

	return TRUE;
}

// S22 IGC.GameServer_R_dump.exe sub_1406AF370
BOOL IsFile(char* filename)
{
	FILE *fp;
	
	fp=fopen(filename,"rb");
	if (fp==0)
	{
		return FALSE;
	}
	else
	{
		fclose(fp);
		return TRUE;
	}
}

void PHeadSetB(LPBYTE lpBuf, BYTE head, int size)
{
	lpBuf[0] =0xC1;		// Packets
	lpBuf[1] =size;
	lpBuf[2] =head;
}
	

void PHeadSubSetB(LPBYTE lpBuf, BYTE head, BYTE sub, int size)
{
	lpBuf[0] =0xC1;	// Packets
	lpBuf[1] =size;
	lpBuf[2] =head;
	lpBuf[3] =sub;
}

void PHeadSetW(LPBYTE lpBuf, BYTE head,  int size) 
{
	lpBuf[0] = 0xC2;	// Packets Header
	lpBuf[1]= SET_NUMBERH(size);
	lpBuf[2]= SET_NUMBERL(size);
	lpBuf[3]= head;
}

void PHeadSubSetW(LPBYTE lpBuf, BYTE head, BYTE sub,  int size)
{
	lpBuf[0]=0xC2;	// packet header
	lpBuf[1]=SET_NUMBERH(size);
	lpBuf[2]=SET_NUMBERL(size);
	lpBuf[3]=head;
	lpBuf[4]=sub;
}

void PHeadSetBE( LPBYTE lpBuf, BYTE head,int size)
{
	lpBuf[0] =0xC3;
	lpBuf[1] =size;
	lpBuf[2] =head;
}

void PHeadSubSetBE(LPBYTE lpBuf, BYTE head,BYTE sub, int size)
{
	lpBuf[0] =0xC3;
	lpBuf[1] =size;
	lpBuf[2] =head;
	lpBuf[3] =sub;
}

void PHeadSubSetWE(LPBYTE lpBuf, BYTE head, BYTE sub, int size)
{
	lpBuf[0] = 0xC4;	// packet header
	lpBuf[1] = SET_NUMBERH(size);
	lpBuf[2] = SET_NUMBERL(size);
	lpBuf[3] = head;
	lpBuf[4] = sub;
}

void SystemTimeToUnixTime(SYSTEMTIME *systemTime, time_t *unixTime)
{
	LARGE_INTEGER jan1970FT = { 0 };
	jan1970FT.QuadPart = 116444736000000000I64; // january 1st 1970

	LARGE_INTEGER utcFT = { 0 };
	SystemTimeToFileTime(systemTime, (FILETIME*)&utcFT);

	unsigned __int64 utcDosTime = (utcFT.QuadPart - jan1970FT.QuadPart) / 10000000;

	*unixTime = (time_t)utcDosTime;
}

DWORD CalcFileSize(char * szFilePath)
{
	DWORD dwLength = 0;
	HANDLE hFile = NULL;

	hFile = CreateFile(szFilePath, 0, FILE_SHARE_READ, 0, OPEN_EXISTING, 0, 0);

	if (hFile != INVALID_HANDLE_VALUE)
	{
		dwLength = GetFileSize(hFile, 0);

		CloseHandle(hFile);
	}

	return dwLength;
}

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

