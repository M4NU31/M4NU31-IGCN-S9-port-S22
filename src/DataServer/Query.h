// Query.h: interface for the CQuery class.
// S22: CQuery of the dump (RTTI .?AVCQuery@@, 0x7400 bytes, 1400657C0..140066BBD).
// Same interface as 9.5; the queries go to the SQL log file (CAsyncLog LOG_SQL) and, with
// [SQL] DisplayAllQueries = 1, also to the log view.
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_QUERY_H__8A3116E5_E735_4FF9_A61D_5566130C3610__INCLUDED_)
#define AFX_QUERY_H__8A3116E5_E735_4FF9_A61D_5566130C3610__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include <string>
#include <type_traits>

#define MAX_COLUMNS	100
#define MAX_BINARY_SIZE	10000

enum eQUERY_VALUE_TYPE
{
	QUERY_VALUE_NONE = 0,
	QUERY_VALUE_INT = 1,
	QUERY_VALUE_INT64 = 2,
	QUERY_VALUE_FLOAT = 3,
};

class CQuery
{
public:
	CQuery();					// 1400657C0
	virtual ~CQuery();			// 140065890

	BOOL Connect(LPTSTR lpszDNS, LPTSTR lpszUser, LPTSTR lpszPassword, LPSTR lpszServerName);	// 1400658F0
	BOOL ReConnect();			// 140065B90
	void Disconnect();			// 140066A10
	BOOL ExecQuery(LPTSTR lpszStatement, ...);	// 140065BC0
	SQLRETURN Fetch();			// 140066260
	void Close();				// 140066230
	int GetResult(int iIndex);	// 140066640
	void GetAsString(LPTSTR ColName, LPTSTR pOutBuffer, int size);	// 1400662F0
	DWORD GetAsInteger(LPTSTR ColName);		// 140066390
	INT64 GetAsInteger64(LPTSTR ColName);	// 1400663F0
	float GetAsFloat(LPTSTR ColName);		// 140066450
	int GetAsBinary(LPSTR lpszStatement, LPBYTE OUT lpszReturnBuffer, int size);	// 140066660
	void SetAsBinary(LPTSTR lpszStatement, LPBYTE lpBinaryBuffer, SQLUINTEGER BinaryBufferSize);	// 1400668B0
	SQLRETURN BindParameterBinaryOutput(int nCol, BYTE *nValue, int iSize, SQLLEN *lLength);
	void Diagnosis(bool &bReconnect);		// 1400664D0
	int FindIndex(LPTSTR ColName);			// 140066270
	void GetAsString(int iIndex, LPTSTR pOutBuffer, int size);	// 140066350
	DWORD GetAsInteger(int iIndex);			// 1400663C0
	INT64 GetAsInteger64(int iIndex);		// 140066420
	float GetAsFloat(int iIndex);			// 140066480
	short GetColCount() const { return this->m_ColCount; }
	LPTSTR GetColName(int iIndex) { return (LPTSTR)this->m_SQLColName[iIndex]; }

	static int GetValueType(const char * szValue);	// 140066A60 (used by LuaQuery)
	static std::string EscapeString(const char * szText, size_t iMaxLen, char cQuote = '\'');	// not in the dump, see SQL_ESCAPE

	SQLHANDLE m_hEnviroment;				// +0x0008
	SQLHANDLE m_hConnection;				// +0x0010
	SQLHANDLE m_hStmt;						// +0x0018
	TCHAR m_szDNS[64];						// +0x0020
	TCHAR m_szUser[64];						// +0x0060
	TCHAR m_szPassword[64];					// +0x00A0
	TCHAR m_szServer[64];					// +0x00E0
	SQLSMALLINT m_ColCount;					// +0x0120
	SQLTCHAR m_SQLColName[MAX_COLUMNS][30];	// +0x0122
	TCHAR m_SQLData[MAX_COLUMNS][256];		// +0x0CDA
	SQLLEN m_SQLDataLen[MAX_COLUMNS];		// +0x70E0
};

// Text values formatted into a statement with %s. The dump puts the strings of the client / GameServer (names, HWID,
// item names, titles, notes, search words, ...) straight into '%s' / "%s", so a quote ends the literal (broken
// query or SQL injection), and fields without terminator run into the next bytes of the packet.
// SQL_ESCAPE(x) gives x with every ' doubled for a '%s' literal; SQL_ESCAPE_DQ(x) doubles every " for a "%s" one.
// A char array is read up to its size (std::extent), a pointer up to its terminator. The result is a temporary
// std::string: it lives until the end of the ExecQuery / sprintf call that uses it. Text without quotes is unchanged.
#define SQL_ESCAPE(szText)		CQuery::EscapeString((szText), std::extent<std::remove_reference_t<decltype(szText)>>::value).c_str()
#define SQL_ESCAPE_DQ(szText)	CQuery::EscapeString((szText), std::extent<std::remove_reference_t<decltype(szText)>>::value, '"').c_str()

#endif // !defined(AFX_QUERY_H__8A3116E5_E735_4FF9_A61D_5566130C3610__INCLUDED_)
