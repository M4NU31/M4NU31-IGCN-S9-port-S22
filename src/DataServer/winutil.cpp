// ------------------------------
// Decompiled by Deathway
// Date : 2007-03-09
// ------------------------------
// WinUtil.cpp
//	GS-N	1.00.18	JPN	0x004A4E40	-	Completed

#include "stdafx.h"
#include "winutil.h"
#include "TLog.h"
#include <WS2tcpip.h>

static unsigned char bBuxCode[3]={0xFC, 0xCF, 0xAB};	// Xox Key for some interesthing things :)

// 1400718A0
void BuxConvert(char* buf, int size)
{
	int n;

	for (n=0;n<size;n++)
	{
		buf[n]^=bBuxCode[n%3] ;		// Nice trick from WebZen
	}
}

// 1400718F0
BOOL QuoteSpaceSyntexCheck(char* string)
{
     char* temp;
     
     temp = strchr(string, 39);
     if (temp == 0 )
     {
          return SpaceSyntexCheck(string);
     }
     else
     {
          return  FALSE;
     }
}

// 140071920 (party matching title, 140036BB0)
BOOL QuoteSyntexCheck(char* string)
{
	return strchr(string, '\'') == NULL;
}

// 140071940: FALSE when the text has one of the characters . ; ~ % and quote (9.5 only rejected %).
// The JoinServer login checks the account with it; the ExDataServer (friends, mail, guild / party matching) and the
// DataServer (character rename, cash shop search) every name and text.
BOOL PercentSyntaxCheck(char* string)
{
	static const char szChars[5] = { '.', ';', '~', '%', '\'' };

	for ( int i = 0; i < 5; i++ )
	{
		if ( strchr(string, szChars[i]) != NULL )
		{
			return FALSE;
		}
	}

	return TRUE;
}
		


// 1400719C0
BOOL SQLSyntexCheck(char* SQLString)
{
	char* temp;

	temp=strchr(SQLString, 39);
	if (temp==0)
	{
		temp=strchr(SQLString, 32);
		if (temp==0)
		{
			return TRUE;
		}
		else
		{
			return FALSE;
		}
	}
	else
	{
		return FALSE;
	}
}

// 140071A00 (the dump stops with __report_rangecheckfailure past 256 bytes; the only caller, CFriendDB::WriteMail, runs it
// on texts that PercentSyntaxCheck already accepted, so there is no quote to double)
BOOL SQLSyntexCheckConvert(char* SQLString)
{
	char tempSQL[256];
	char* temp;
	char* temp2;

	temp2 = SQLString;
	int lOfs=0;
	int tOfs=0;
	int sOfs=0;

	

	if (SQLString==0)
	{
		return FALSE;
	}
	while (true)
	{
		temp = strchr(temp2, 39);
		if (temp != 0 )
		{
			if (temp - temp2 != 0)
			{
				memcpy(&tempSQL[tOfs], temp2, temp-temp2);
			}
			lOfs = temp - (temp2 + sOfs);
			tOfs += lOfs;
			temp2 += lOfs;

			tempSQL[tOfs]=0;

			tOfs += 2;
			temp2++;

			strcat(tempSQL, "''");
			
		}
		else
		{
			strcpy(&tempSQL[tOfs], temp2);
			break;
		}
	}

	
	strcpy(SQLString, tempSQL);		// Strange unseless jump here
	return TRUE;
}

// 140071B50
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

// 140071BD0
void PHeadSetB(LPBYTE lpBuf, BYTE head, int size)
{
	lpBuf[0] =0xC1;		// Packets
	lpBuf[1] =size;
	lpBuf[2] =head;
}
	

// 140071BE0
void PHeadSubSetB(LPBYTE lpBuf, BYTE head, BYTE sub, int size)
{
	lpBuf[0] =0xC1;	// Packets
	lpBuf[1] =size;
	lpBuf[2] =head;
	lpBuf[3] =sub;
}

// 140071BF0
void PHeadSetW(LPBYTE lpBuf, BYTE head,  int size) 
{
	lpBuf[0] = 0xC2;	// Packets Header
	lpBuf[1]= SET_NUMBERH(size);
	lpBuf[2]= SET_NUMBERL(size);
	lpBuf[3]= head;
}

// 140071C10
void PHeadSubSetW(LPBYTE lpBuf, BYTE head, BYTE sub,  int size)
{
	lpBuf[0]=0xC2;	// packet header
	lpBuf[1]=SET_NUMBERH(size);
	lpBuf[2]=SET_NUMBERL(size);
	lpBuf[3]=head;
	lpBuf[4]=sub;
}

// 140071C30 (no native caller in the dump). The dump returns the buffer of a std::string that is already
// destroyed when the hostname is resolved; here the resolved address is kept in a static buffer.
char* ValidateAndResolveIP(char* input)
{
	static char szResolved[16];
	struct sockaddr_in sa;

	if ( inet_pton(AF_INET, input, &(sa.sin_addr)) != 0 )
	{
		g_Log.Add(LOG_MAIN, "IP Address %s valid, no resolving required", input);
		return input;
	}

	hostent * host = gethostbyname(input);

	if ( host == NULL )
	{
		g_Log.Add(LOG_MAIN, "IP Address %s invalid, please configure WANIP in config.ini with proper hostname or IP address", input);
		return input;
	}

	std::string ip_address = inet_ntoa(*(in_addr *)host->h_addr_list[0]);

	g_Log.Add(LOG_MAIN, "IP Address %s invalid, attempted to resolve hostname to %s", input, ip_address.c_str());
	strcpy_s(szResolved, ip_address.c_str());
	return szResolved;
}

// 140071D90: name of the server kind of a GameServer (login logs of the DataServer 140013B90, JoinServer 140069210 and
// ExDataServer 140030980)
const char * GetServerKindName(int iKind)
{
	switch ( iKind )
	{
		case 0:
			return "Normal";
		case 1:
			return "Siege";
		case 2:
			return "Arca";
		case 3:
			return "Market";
		case 4:
			return "Battle Core";
		case 5:
			return "Instance";
	}

	return "Unknown";
}

//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

