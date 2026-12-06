//////////////////////////////////////////////////////////////////////
// FriendDB.cpp
// S22: CFriendDB of the dump (140045070..14004634D). Replaces the friend / mail SQL of the 9.5 Fprotocol.
#include "stdafx.h"
#include "FriendDB.h"
#include "FriendClass.h"
#include "GuildDB.h"
#include "EDSprotocol.h"
#include "TLog.h"
#include "winutil.h"

CFriendDB g_FriendDB;	// 14028CD20

// 140045070
CFriendDB::CFriendDB()
{
	InitializeCriticalSection(&this->m_FriendLock);
	InitializeCriticalSection(&this->m_MailLock);
}

// 140045100
CFriendDB::~CFriendDB()
{
	DeleteCriticalSection(&this->m_FriendLock);
	DeleteCriticalSection(&this->m_MailLock);
}

// 140045150
BOOL CFriendDB::Connect()
{
	if ( this->m_FriendDB.Connect((LPTSTR)g_Config.CharacterDB.c_str(), (LPTSTR)g_Config.User.c_str(), (LPTSTR)g_Config.Pass.c_str(), (LPSTR)g_Config.SQLServerName.c_str()) == FALSE )
	{
		g_Log.AddC(LOG_MAIN, RGB(0xFF, 0, 0), "[ERROR] - EXDATASERVER CANNOT CONNECT TO MSSQL (FRIEND)");
		return FALSE;
	}

	if ( this->m_MailDB.Connect((LPTSTR)g_Config.CharacterDB.c_str(), (LPTSTR)g_Config.User.c_str(), (LPTSTR)g_Config.Pass.c_str(), (LPSTR)g_Config.SQLServerName.c_str()) == FALSE )
	{
		g_Log.AddC(LOG_MAIN, RGB(0xFF, 0, 0), "[ERROR] - EXDATASERVER CANNOT CONNECT TO MSSQL (MAIL)");
		return FALSE;
	}

	return TRUE;
}

// 140045290
BOOL CFriendDB::CreateUserGuid(char * szName)
{
	EnterCriticalSection(&this->m_FriendLock);

	if ( this->m_FriendDB.ExecQuery("EXEC WZ_UserGuidCreate '%s'", SQL_ESCAPE(szName)) == FALSE )
	{
		this->m_FriendDB.Close();
		LeaveCriticalSection(&this->m_FriendLock);
		return FALSE;
	}

	this->m_FriendDB.Close();
	LeaveCriticalSection(&this->m_FriendLock);

	return TRUE;
}

// 140045320
int CFriendDB::GetUserGuid(char * szName, int * lpMemoTotal)
{
	EnterCriticalSection(&this->m_FriendLock);

	if ( this->m_FriendDB.ExecQuery("SELECT GUID, MemoTotal FROM T_FriendMain where Name = '%s'", SQL_ESCAPE(szName)) == TRUE )
	{
		short sqlRet = this->m_FriendDB.Fetch();

		if ( sqlRet != SQL_ERROR && sqlRet != SQL_NO_DATA )
		{
			int iGuid = this->m_FriendDB.GetAsInteger("GUID");
			*lpMemoTotal = this->m_FriendDB.GetAsInteger("MemoTotal");
			this->m_FriendDB.Close();
			LeaveCriticalSection(&this->m_FriendLock);
			return iGuid;
		}
	}

	this->m_FriendDB.Close();
	LeaveCriticalSection(&this->m_FriendLock);

	return -1;
}

// 1400453F0
BOOL CFriendDB::GetFriendList(char * szName, FRIEND_MASTER * lpMaster)
{
	int iMemoTotal = 0;
	int iGuid = this->GetUserGuid(szName, &iMemoTotal);

	if ( iGuid < 0 )
	{
		if ( this->CreateUserGuid(szName) == FALSE )
		{
			return FALSE;
		}

		iGuid = this->GetUserGuid(szName, &iMemoTotal);

		if ( iGuid < 0 )
		{
			return FALSE;
		}
	}

	for ( int i = 1; i < MAX_FRIEND; i++ )
	{
		lpMaster->m_sFriendNumber[i] = -1;
	}

	int iCount = 1;

	EnterCriticalSection(&this->m_FriendLock);

	lpMaster->m_iGUID = iGuid;

	if ( this->m_FriendDB.ExecQuery("SELECT FriendGuid, FriendName, Del FROM T_FriendList where GUID = %d", iGuid) == FALSE )
	{
		this->m_FriendDB.Close();
		LeaveCriticalSection(&this->m_FriendLock);
		return FALSE;
	}

	short sqlRet = this->m_FriendDB.Fetch();

	if ( sqlRet != SQL_ERROR )
	{
		while ( sqlRet != SQL_NO_DATA )
		{
			char szFriendName[11] = { 0 };

			int iFriendGuid = this->m_FriendDB.GetAsInteger("FriendGuid");
			this->m_FriendDB.GetAsString("FriendName", szFriendName, 11);

			lpMaster->m_sFriendNumber[iCount] = ( this->m_FriendDB.GetAsInteger("Del") == 1 ) ? FRIEND_NUMBER_DELETED : 1;

			if ( strlen(szFriendName) != 0 )
			{
				strncpy(lpMaster->m_szFriendName[iCount], szFriendName, 11);
				g_Log.Add(LOG_MAIN, "Guid:[%d] Name:[%s]", iFriendGuid, szFriendName);
				iCount++;

				if ( iCount >= MAX_FRIEND )
				{
					g_Log.Add(LOG_MAIN, "error-L1 : SQL Max friend (%d)", iCount);
					break;
				}
			}

			sqlRet = this->m_FriendDB.Fetch();

			if ( sqlRet == SQL_ERROR )
			{
				break;
			}
		}
	}

	lpMaster->m_iMemoTotal = iMemoTotal;
	lpMaster->m_btFriendCount = iCount;

	this->m_FriendDB.Close();
	LeaveCriticalSection(&this->m_FriendLock);

	return TRUE;
}

// 140045660
int CFriendDB::FriendAdd(char * szName, char * szFriendName)
{
	int iResult = 0;

	EnterCriticalSection(&this->m_FriendLock);

	if ( this->m_FriendDB.ExecQuery("EXEC WZ_FriendAdd '%s', '%s'", SQL_ESCAPE(szName), SQL_ESCAPE(szFriendName)) == TRUE )
	{
		short sqlRet = this->m_FriendDB.Fetch();

		if ( sqlRet == SQL_NO_DATA || sqlRet == SQL_ERROR )
		{
			g_Log.Add(LOG_MAIN, "error-L3 : Friend Add fail %s %s", szName, szFriendName);
			this->m_FriendDB.Close();
			LeaveCriticalSection(&this->m_FriendLock);
			return 0;
		}

		iResult = this->m_FriendDB.GetAsInteger(0);
		this->m_FriendDB.Close();

		g_Log.Add(LOG_MAIN, "Friend Add result %s %s %d", szName, szFriendName, iResult);
	}

	LeaveCriticalSection(&this->m_FriendLock);

	return iResult;
}

// 140045760
BOOL CFriendDB::GetWaitFriend(int iGuid, char * szFriendName)
{
	EnterCriticalSection(&this->m_FriendLock);

	if ( this->m_FriendDB.ExecQuery("SELECT FriendName FROM T_WaitFriend where GUID=%d", iGuid) == TRUE )
	{
		short sqlRet = this->m_FriendDB.Fetch();

		if ( sqlRet != SQL_NO_DATA && sqlRet != SQL_ERROR )
		{
			// the dump logs the output buffer before reading the column
			g_Log.Add(LOG_MAIN, "Wait Friend : [%d] %s", iGuid, szFriendName);
			this->m_FriendDB.GetAsString("FriendName", szFriendName, 10);
			this->m_FriendDB.Close();
			LeaveCriticalSection(&this->m_FriendLock);
			return TRUE;
		}
	}

	this->m_FriendDB.Close();
	LeaveCriticalSection(&this->m_FriendLock);

	return FALSE;
}

// 140045830: 1 = added (or already in the list), 5 / 6 = WZ_WaitFriendAdd result, 0 = error
int CFriendDB::WaitFriendAdd(char * szName, char * szFriendName)
{
	if ( PercentSyntaxCheck(szName) == FALSE || PercentSyntaxCheck(szFriendName) == FALSE )
	{
		return 0;
	}

	EnterCriticalSection(&this->m_FriendLock);

	if ( this->m_FriendDB.ExecQuery("EXEC WZ_WaitFriendAdd '%s', '%s', %d", SQL_ESCAPE(szName), SQL_ESCAPE(szFriendName), 6) == FALSE )
	{
		g_Log.Add(LOG_MAIN, "WZ_WaitFriendAdd run fail %s %s", szName, szFriendName);
		this->m_FriendDB.Close();
		LeaveCriticalSection(&this->m_FriendLock);
		return 0;
	}

	short sqlRet = this->m_FriendDB.Fetch();

	if ( sqlRet == SQL_NO_DATA || sqlRet == SQL_ERROR )
	{
		g_Log.Add(LOG_MAIN, "error-L3 : FriendWaitAdd fail %s %s", szName, szFriendName);
		this->m_FriendDB.Close();
		LeaveCriticalSection(&this->m_FriendLock);
		return 0;
	}

	int iResult = this->m_FriendDB.GetAsInteger(0);

	if ( iResult == 8 )
	{
		g_Log.Add(LOG_MAIN, "WZ_WaitFriendAdd already on list %s %s", szName, szFriendName);
	}
	else if ( iResult != 0 )
	{
		g_Log.Add(LOG_MAIN, "WZ_WaitFriendAdd fail %d", iResult);
		this->m_FriendDB.Close();
		LeaveCriticalSection(&this->m_FriendLock);

		if ( iResult == 5 || iResult == 6 )
		{
			return iResult;
		}

		return 0;
	}

	g_Log.Add(LOG_MAIN, "WZ_WaitFriendAdd success %s %s", szName, szFriendName);
	this->m_FriendDB.Close();
	LeaveCriticalSection(&this->m_FriendLock);

	return 1;
}

// 1400459E0 (the dump runs the procedure without EXEC)
BOOL CFriendDB::FriendDel(char * szName, char * szFriendName)
{
	EnterCriticalSection(&this->m_FriendLock);

	if ( this->m_FriendDB.ExecQuery("WZ_FriendDel '%s', '%s'", SQL_ESCAPE(szName), SQL_ESCAPE(szFriendName)) == FALSE )
	{
		g_Log.Add(LOG_MAIN, "WZ_FriendDel run fail %s %s", szName, szFriendName);
		this->m_FriendDB.Close();
		LeaveCriticalSection(&this->m_FriendLock);
		return FALSE;
	}

	short sqlRet = this->m_FriendDB.Fetch();

	if ( sqlRet == SQL_NO_DATA || sqlRet == SQL_ERROR )
	{
		g_Log.Add(LOG_MAIN, "error-L3 : WZ_FriendDel fail %s %s", szName, szFriendName);
		this->m_FriendDB.Close();
		LeaveCriticalSection(&this->m_FriendLock);
		return FALSE;
	}

	int iResult = this->m_FriendDB.GetAsInteger(0);
	this->m_FriendDB.Close();

	if ( iResult == 5 )
	{
		g_Log.Add(LOG_MAIN, "WZ_FriendDel unknown Friend Del %d", iResult);
	}
	else if ( iResult != 1 )
	{
		g_Log.Add(LOG_MAIN, "WZ_FriendDel fail #2 %d", iResult);
		this->m_FriendDB.Close();
		LeaveCriticalSection(&this->m_FriendLock);
		return FALSE;
	}

	g_Log.Add(LOG_MAIN, "WZ_FriendDel success %s %s", szName, szFriendName);
	this->m_FriendDB.Close();
	LeaveCriticalSection(&this->m_FriendLock);

	return TRUE;
}

// 140045B40 (the dump runs the procedure without EXEC)
BOOL CFriendDB::WaitFriendDel(char * szName, char * szFriendName)
{
	EnterCriticalSection(&this->m_FriendLock);

	if ( this->m_FriendDB.ExecQuery("WZ_WaitFriendDel '%s', '%s'", SQL_ESCAPE(szName), SQL_ESCAPE(szFriendName)) == FALSE )
	{
		g_Log.Add(LOG_MAIN, "WZ_WaitFriendDel run fail %s %s", szName, szFriendName);
		this->m_FriendDB.Close();
		LeaveCriticalSection(&this->m_FriendLock);
		return FALSE;
	}

	short sqlRet = this->m_FriendDB.Fetch();

	if ( sqlRet == SQL_NO_DATA || sqlRet == SQL_ERROR )
	{
		g_Log.Add(LOG_MAIN, "error-L3 : WZ_WaitFriendDel fail %s %s", szName, szFriendName);
		this->m_FriendDB.Close();
		LeaveCriticalSection(&this->m_FriendLock);
		return FALSE;
	}

	int iResult = this->m_FriendDB.GetAsInteger(0);
	this->m_FriendDB.Close();

	if ( iResult != 0 )
	{
		g_Log.Add(LOG_MAIN, "WZ_WaitFriendDel fail #2 %d", iResult);
		this->m_FriendDB.Close();
		LeaveCriticalSection(&this->m_FriendLock);
		return FALSE;
	}

	g_Log.Add(LOG_MAIN, "WZ_WaitFriendDel success %s %s ", szName, szFriendName);
	this->m_FriendDB.Close();
	LeaveCriticalSection(&this->m_FriendLock);

	return TRUE;
}

// 140045C80: one C2 71 packet per mail
BOOL CFriendDB::MemoListSend(int aIndex, char * szName, WORD wNumber, int iGuid)
{
	EnterCriticalSection(&this->m_MailLock);

	if ( this->m_MailDB.ExecQuery("SELECT MemoIndex, FriendName, wDate, Subject, bRead FROM T_FriendMail where GUID=%d", iGuid) == TRUE )
	{
		char szFriendName[11] = { 0 };
		char szDate[31] = { 0 };
		char szSubject[33] = { 0 };

		short sqlRet = this->m_MailDB.Fetch();

		while ( sqlRet != SQL_NO_DATA && sqlRet != SQL_ERROR )
		{
			int iMemoIndex = this->m_MailDB.GetAsInteger(0);
			this->m_MailDB.GetAsString(1, szFriendName, 11);
			this->m_MailDB.GetAsString(2, szDate, 30);
			this->m_MailDB.GetAsString(3, szSubject, 32);
			BYTE btRead = ( this->m_MailDB.GetAsInteger(4) != 0 ) ? 1 : 0;

			m_EXDSProtocol.FriendMemoListSend(aIndex, wNumber, iMemoIndex, szFriendName, szName, szDate, szSubject, btRead);

			sqlRet = this->m_MailDB.Fetch();
		}
	}

	this->m_MailDB.Close();
	LeaveCriticalSection(&this->m_MailLock);

	return TRUE;
}

// 140045E00: memo index, -2 / -3 / -6 = WZ_WriteMail error, -4 = bad text, -1 = error
int CFriendDB::WriteMail(char * szSendName, char * szRecvName, char * szSubject, char * szMemo, BYTE * lpPhoto, BYTE btDir, BYTE btAction)
{
	// The dump doubles the quotes in place first (SQLSyntexCheckConvert) and then rejects any quote (PercentSyntaxCheck),
	// so a text with quotes always ends in -4; the in-place doubling overflowed szSubject[33] of the caller (140033880).
	// Same result with the check first: the conversion has nothing left to change.
	if ( PercentSyntaxCheck(szSubject) == FALSE || PercentSyntaxCheck(szSendName) == FALSE || PercentSyntaxCheck(szRecvName) == FALSE ||
		SQLSyntexCheckConvert(szSubject) == FALSE || SQLSyntexCheckConvert(szSendName) == FALSE || SQLSyntexCheckConvert(szRecvName) == FALSE )
	{
		return -4;
	}

	EnterCriticalSection(&this->m_MailLock);

	if ( this->m_MailDB.ExecQuery("EXEC WZ_WriteMail '%s', '%s', '%s', %d, %d, %d", SQL_ESCAPE(szSendName), SQL_ESCAPE(szRecvName), SQL_ESCAPE(szSubject), btDir, btAction, 6) == FALSE )
	{
		g_Log.Add(LOG_MAIN, "error-L3 : %s %d", "FriendDB.cpp", 0x1AF);
		this->m_MailDB.Close();
		LeaveCriticalSection(&this->m_MailLock);
		return -1;
	}

	short sqlRet = this->m_MailDB.Fetch();

	if ( sqlRet == SQL_NO_DATA || sqlRet == SQL_ERROR )
	{
		g_Log.Add(LOG_MAIN, "error-L3 : %s %d", "FriendDB.cpp", 0x1BA);
		this->m_MailDB.Close();
		LeaveCriticalSection(&this->m_MailLock);
		return -1;
	}

	int iMemoIndex = this->m_MailDB.GetAsInteger(0);

	if ( iMemoIndex <= 10 )
	{
		int iResult;

		this->m_MailDB.Close();

		switch ( iMemoIndex )
		{
			case 2:
			case 3:
				iResult = -3;
				break;
			case 5:
				iResult = -2;
				break;
			case 6:
				iResult = -6;
				break;
			default:
				iResult = -1;
				break;
		}

		g_Log.Add(LOG_MAIN, "WZ_WriteMail return memoindex : %d", iMemoIndex);
		LeaveCriticalSection(&this->m_MailLock);
		return iResult;
	}

	int iGuid = this->m_MailDB.GetAsInteger(1);

	if ( iGuid < 0 )
	{
		g_Log.Add(LOG_MAIN, "WZ_WriteMail return userguid : %d", iGuid);
		this->m_MailDB.Close();
		LeaveCriticalSection(&this->m_MailLock);
		return -1;
	}

	this->m_MailDB.Close();

	char szQuery[256];

	sprintf(szQuery, "UPDATE T_FriendMail SET Photo=? where MemoIndex=%d AND GUID=%d", iMemoIndex, iGuid);
	this->m_MailDB.SetAsBinary(szQuery, lpPhoto, 20);

	sprintf(szQuery, "UPDATE T_FriendMail SET Memo=? where MemoIndex=%d AND GUID=%d", iMemoIndex, iGuid);
	this->m_MailDB.SetAsBinary(szQuery, (LPBYTE)szMemo, strlen(szMemo));

	LeaveCriticalSection(&this->m_MailLock);

	return iMemoIndex;
}

// 1400460C0
BOOL CFriendDB::ReadMail(int iMemoIndex, int iGuid, char * szMemo, BYTE * lpPhoto, BYTE * lpDir, BYTE * lpAction, int * lpMemoSize)
{
	EnterCriticalSection(&this->m_MailLock);

	if ( this->m_MailDB.ExecQuery("SELECT bRead, Dir, Act FROM T_FriendMail where MemoIndex=%d AND GUID=%d", iMemoIndex, iGuid) == FALSE )
	{
		this->m_MailDB.Close();
		LeaveCriticalSection(&this->m_MailLock);
		return FALSE;
	}

	int iRead = 0;
	short sqlRet = this->m_MailDB.Fetch();

	if ( sqlRet != SQL_NO_DATA && sqlRet != SQL_ERROR )
	{
		iRead = this->m_MailDB.GetAsInteger(0);

		int iValue = this->m_MailDB.GetAsInteger(1);

		if ( iValue >= 0 )
		{
			*lpDir = iValue;
		}

		iValue = this->m_MailDB.GetAsInteger(2);

		if ( iValue >= 0 )
		{
			*lpAction = iValue;
		}
	}

	this->m_MailDB.Close();

	char szQuery[256];

	sprintf(szQuery, "SELECT Photo FROM T_FriendMail where MemoIndex='%d' AND GUID=%d", iMemoIndex, iGuid);
	memset(lpPhoto, 0, 20);
	this->m_MailDB.GetAsBinary(szQuery, lpPhoto, 20);

	sprintf(szQuery, "SELECT Memo FROM T_FriendMail where MemoIndex='%d' AND GUID=%d", iMemoIndex, iGuid);
	*lpMemoSize = this->m_MailDB.GetAsBinary(szQuery, (LPBYTE)szMemo, 1000);

	if ( iRead == 0 )
	{
		this->m_MailDB.ExecQuery("UPDATE T_FriendMail SET bRead = 1 where MemoIndex=%d AND GUID=%d", iMemoIndex, iGuid);
		this->m_MailDB.Close();
	}

	LeaveCriticalSection(&this->m_MailLock);

	return TRUE;
}

// 140046290
BOOL CFriendDB::DelMail(char * szName, int iMemoIndex)
{
	EnterCriticalSection(&this->m_MailLock);

	if ( this->m_MailDB.ExecQuery("EXEC WZ_DelMail '%s', %d", SQL_ESCAPE(szName), iMemoIndex) == TRUE )
	{
		short sqlRet = this->m_MailDB.Fetch();

		if ( sqlRet != SQL_NO_DATA && sqlRet != SQL_ERROR )
		{
			int iResult = this->m_MailDB.GetAsInteger(0);
			this->m_MailDB.Close();

			if ( iResult == 1 )
			{
				this->m_MailDB.Close();
				LeaveCriticalSection(&this->m_MailLock);
				return TRUE;
			}
		}
	}

	this->m_MailDB.Close();
	LeaveCriticalSection(&this->m_MailLock);

	return FALSE;
}
