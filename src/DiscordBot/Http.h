// Http.h: HTTPS requests (Discord REST) and a TLS WebSocket client (Discord gateway), both with WinHTTP.
#pragma once

#include <windows.h>
#include <winhttp.h>

#include <string>
#include <vector>

struct HttpResponse
{
	int Status = 0;				// 0 = no response (network error)
	std::string Body;
	std::string RetryAfter;		// Retry-After header
	std::string Error;			// WinHTTP error text when Status == 0
};

class HttpClient
{
public:
	~HttpClient();
	// strPath is relative to https://discord.com, e.g. "/api/v10/gateway".
	HttpResponse Request(const std::string& strMethod, const std::string& strPath, const std::string& strBody,
		const std::string& strToken, const std::string& strContentType = "application/json");

private:
	HINTERNET m_hSession = NULL;
	HINTERNET m_hConnect = NULL;
	bool EnsureSession();
};

// Text WebSocket over TLS. Not thread safe: use it from one thread only.
class WebSocket
{
public:
	~WebSocket();
	bool Connect(const std::string& strHost, const std::string& strPath, std::string& strError);
	void Close();
	void Abort();		// closes the handles, unblocking a pending Receive (call from another thread only to stop)
	void Drop();		// closes the TCP connection without a WebSocket close handshake (1000/1001 would invalidate the Discord session)
	bool IsOpen() const { return m_hWebSocket != NULL; }

	bool SendText(const std::string& strText);

	enum ReceiveResult { Message, Timeout, Closed, Failed };
	// Waits up to iTimeoutMs for a complete text message.
	ReceiveResult Receive(std::string& out, int iTimeoutMs, std::string& strError, int* pCloseStatus = NULL);

private:
	HINTERNET m_hSession = NULL;
	HINTERNET m_hConnect = NULL;
	HINTERNET m_hWebSocket = NULL;
};
