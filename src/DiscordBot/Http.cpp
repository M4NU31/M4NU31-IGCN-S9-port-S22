// Http.cpp: HTTPS requests and TLS WebSocket client with WinHTTP (Windows 8 or later for WebSockets).
#include "Http.h"
#include "Util.h"

#include <winhttp.h>

#pragma comment(lib, "winhttp.lib")

static const wchar_t* USER_AGENT = L"DiscordBot (IGC.DiscordBot, 1.0.0)";

static std::wstring Widen(const std::string& strText)
{
	if (strText.empty())
	{
		return std::wstring();
	}

	int iLen = MultiByteToWideChar(CP_UTF8, 0, strText.data(), (int)strText.size(), NULL, 0);
	std::wstring out(iLen, L'\0');
	MultiByteToWideChar(CP_UTF8, 0, strText.data(), (int)strText.size(), &out[0], iLen);
	return out;
}

static std::string WinError(const char* szWhere)
{
	return Fmt("%s failed (WinHTTP error %lu)", szWhere, GetLastError());
}

// ---------------------------------------------------------------------------------------------------
// HTTP

HttpClient::~HttpClient()
{
	if (m_hConnect) WinHttpCloseHandle(m_hConnect);
	if (m_hSession) WinHttpCloseHandle(m_hSession);
}

bool HttpClient::EnsureSession()
{
	if (m_hSession && m_hConnect)
	{
		return true;
	}

	m_hSession = WinHttpOpen(USER_AGENT, WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);

	if (!m_hSession)
	{
		// automatic proxy needs Windows 8.1+; fall back to the default proxy
		m_hSession = WinHttpOpen(USER_AGENT, WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
	}

	if (!m_hSession)
	{
		return false;
	}

	WinHttpSetTimeouts(m_hSession, 10000, 10000, 15000, 20000);
	m_hConnect = WinHttpConnect(m_hSession, L"discord.com", INTERNET_DEFAULT_HTTPS_PORT, 0);
	return m_hConnect != NULL;
}

HttpResponse HttpClient::Request(const std::string& strMethod, const std::string& strPath, const std::string& strBody,
	const std::string& strToken, const std::string& strContentType)
{
	HttpResponse resp;

	if (!EnsureSession())
	{
		resp.Error = WinError("WinHttpOpen/Connect");
		return resp;
	}

	HINTERNET hRequest = WinHttpOpenRequest(m_hConnect, Widen(strMethod).c_str(), Widen(strPath).c_str(), NULL,
		WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE);

	if (!hRequest)
	{
		resp.Error = WinError("WinHttpOpenRequest");
		return resp;
	}

	std::wstring strHeaders;
	if (!strToken.empty())
	{
		strHeaders += L"Authorization: Bot " + Widen(strToken) + L"\r\n";
	}
	if (!strBody.empty() || strMethod == "POST" || strMethod == "PATCH" || strMethod == "PUT")
	{
		strHeaders += L"Content-Type: " + Widen(strContentType) + L"\r\n";
	}

	BOOL bSent = WinHttpSendRequest(hRequest, strHeaders.empty() ? WINHTTP_NO_ADDITIONAL_HEADERS : strHeaders.c_str(),
		strHeaders.empty() ? 0 : (DWORD)-1L, strBody.empty() ? WINHTTP_NO_REQUEST_DATA : (LPVOID)strBody.data(),
		(DWORD)strBody.size(), (DWORD)strBody.size(), 0);

	if (!bSent || !WinHttpReceiveResponse(hRequest, NULL))
	{
		resp.Error = WinError("WinHttpSendRequest/ReceiveResponse");
		WinHttpCloseHandle(hRequest);
		return resp;
	}

	DWORD dwStatus = 0;
	DWORD dwSize = sizeof(dwStatus);
	WinHttpQueryHeaders(hRequest, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX,
		&dwStatus, &dwSize, WINHTTP_NO_HEADER_INDEX);
	resp.Status = (int)dwStatus;

	wchar_t szRetry[64] = {};
	DWORD dwRetry = sizeof(szRetry);
	if (WinHttpQueryHeaders(hRequest, WINHTTP_QUERY_CUSTOM, L"Retry-After", szRetry, &dwRetry, WINHTTP_NO_HEADER_INDEX))
	{
		resp.RetryAfter = Fmt("%d", _wtoi(szRetry));
	}

	for (;;)
	{
		DWORD dwAvail = 0;
		if (!WinHttpQueryDataAvailable(hRequest, &dwAvail) || dwAvail == 0)
		{
			break;
		}

		std::vector<char> buffer(dwAvail);
		DWORD dwRead = 0;
		if (!WinHttpReadData(hRequest, &buffer[0], dwAvail, &dwRead) || dwRead == 0)
		{
			break;
		}

		resp.Body.append(&buffer[0], dwRead);

		if (resp.Body.size() > 16 * 1024 * 1024)
		{
			break;
		}
	}

	WinHttpCloseHandle(hRequest);
	return resp;
}

// ---------------------------------------------------------------------------------------------------
// WebSocket

WebSocket::~WebSocket()
{
	Close();
}

bool WebSocket::Connect(const std::string& strHost, const std::string& strPath, std::string& strError)
{
	Close();

	m_hSession = WinHttpOpen(USER_AGENT, WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
	if (!m_hSession)
	{
		m_hSession = WinHttpOpen(USER_AGENT, WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
	}
	if (!m_hSession)
	{
		strError = WinError("WinHttpOpen");
		return false;
	}

	// receive timeout is set per wait in Receive
	WinHttpSetTimeouts(m_hSession, 10000, 10000, 15000, 15000);

	m_hConnect = WinHttpConnect(m_hSession, Widen(strHost).c_str(), INTERNET_DEFAULT_HTTPS_PORT, 0);
	if (!m_hConnect)
	{
		strError = WinError("WinHttpConnect");
		Close();
		return false;
	}

	HINTERNET hRequest = WinHttpOpenRequest(m_hConnect, L"GET", Widen(strPath).c_str(), NULL, WINHTTP_NO_REFERER,
		WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE);
	if (!hRequest)
	{
		strError = WinError("WinHttpOpenRequest");
		Close();
		return false;
	}

	bool bOk = false;

	if (!WinHttpSetOption(hRequest, WINHTTP_OPTION_UPGRADE_TO_WEB_SOCKET, NULL, 0))
	{
		strError = WinError("UPGRADE_TO_WEB_SOCKET");
	}
	else if (!WinHttpSendRequest(hRequest, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0))
	{
		strError = WinError("WinHttpSendRequest");
	}
	else if (!WinHttpReceiveResponse(hRequest, NULL))
	{
		strError = WinError("WinHttpReceiveResponse");
	}
	else
	{
		DWORD dwStatus = 0;
		DWORD dwSize = sizeof(dwStatus);
		WinHttpQueryHeaders(hRequest, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX,
			&dwStatus, &dwSize, WINHTTP_NO_HEADER_INDEX);

		m_hWebSocket = WinHttpWebSocketCompleteUpgrade(hRequest, 0);

		if (!m_hWebSocket)
		{
			strError = Fmt("WebSocket upgrade refused (HTTP %lu, error %lu)", dwStatus, GetLastError());
		}
		else
		{
			bOk = true;
		}
	}

	WinHttpCloseHandle(hRequest);

	if (!bOk)
	{
		Close();
	}

	return bOk;
}

void WebSocket::Close()
{
	if (m_hWebSocket)
	{
		WinHttpWebSocketClose(m_hWebSocket, WINHTTP_WEB_SOCKET_SUCCESS_CLOSE_STATUS, NULL, 0);
		WinHttpCloseHandle(m_hWebSocket);
		m_hWebSocket = NULL;
	}
	Abort();
}

void WebSocket::Drop()
{
	// Drop the TCP connection without sending a WebSocket close frame: Discord keeps the session
	// resumable then, while a close handshake with code 1000 or 1001 invalidates the session.
	Abort();
}

void WebSocket::Abort()
{
	if (m_hWebSocket)
	{
		WinHttpCloseHandle(m_hWebSocket);
		m_hWebSocket = NULL;
	}
	if (m_hConnect)
	{
		WinHttpCloseHandle(m_hConnect);
		m_hConnect = NULL;
	}
	if (m_hSession)
	{
		WinHttpCloseHandle(m_hSession);
		m_hSession = NULL;
	}
}

bool WebSocket::SendText(const std::string& strText)
{
	if (!m_hWebSocket)
	{
		return false;
	}

	return WinHttpWebSocketSend(m_hWebSocket, WINHTTP_WEB_SOCKET_UTF8_MESSAGE_BUFFER_TYPE,
		strText.empty() ? NULL : (PVOID)strText.data(), (DWORD)strText.size()) == NO_ERROR;
}

WebSocket::ReceiveResult WebSocket::Receive(std::string& out, int iTimeoutMs, std::string& strError, int* pCloseStatus)
{
	out.clear();

	if (!m_hWebSocket)
	{
		strError = "socket closed";
		return Failed;
	}

	if (iTimeoutMs < 1)
	{
		iTimeoutMs = 1;
	}

	WinHttpSetTimeouts(m_hSession, 10000, 10000, 15000, (DWORD)iTimeoutMs);
	{
		DWORD dwReceiveTimeout = (DWORD)iTimeoutMs;
		WinHttpSetOption(m_hWebSocket, WINHTTP_OPTION_RECEIVE_TIMEOUT, &dwReceiveTimeout, sizeof(dwReceiveTimeout));
	}

	std::vector<char> buffer(65536);
	ULONGLONG ullStart = GetTickCount64();

	for (;;)
	{
		DWORD dwRead = 0;
		WINHTTP_WEB_SOCKET_BUFFER_TYPE type;
		DWORD dwErr = WinHttpWebSocketReceive(m_hWebSocket, &buffer[0], (DWORD)buffer.size(), &dwRead, &type);

		if (dwErr == ERROR_WINHTTP_TIMEOUT)
		{
			if (!out.empty())
			{
				// partial message: keep waiting a little
				WinHttpSetTimeouts(m_hSession, 10000, 10000, 15000, 15000);
				DWORD dwPartialTimeout = 15000;
				WinHttpSetOption(m_hWebSocket, WINHTTP_OPTION_RECEIVE_TIMEOUT, &dwPartialTimeout, sizeof(dwPartialTimeout));
				continue;
			}
			return Timeout;
		}

		if (dwErr != NO_ERROR)
		{
			strError = Fmt("WinHttpWebSocketReceive error %lu", dwErr);
			return Failed;
		}

		if (type == WINHTTP_WEB_SOCKET_CLOSE_BUFFER_TYPE)
		{
			USHORT usStatus = 0;
			DWORD dwReason = 0;
			char szReason[128] = {};
			WinHttpWebSocketQueryCloseStatus(m_hWebSocket, &usStatus, szReason, sizeof(szReason) - 1, &dwReason);
			if (pCloseStatus) *pCloseStatus = usStatus;
			strError = Fmt("closed by Discord (code %u %s)", usStatus, szReason);
			return Closed;
		}

		out.append(&buffer[0], dwRead);

		if (type == WINHTTP_WEB_SOCKET_UTF8_MESSAGE_BUFFER_TYPE || type == WINHTTP_WEB_SOCKET_BINARY_MESSAGE_BUFFER_TYPE)
		{
			return Message;
		}

		if (out.size() > 32 * 1024 * 1024)
		{
			strError = "message too large";
			return Failed;
		}

		if (GetTickCount64() - ullStart > 60000)
		{
			strError = "message not completed in 60 s";
			return Failed;
		}
	}
}
