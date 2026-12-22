// Discord.h: Discord REST helpers and the gateway connection (identify, heartbeat, resume, reconnect).
#pragma once

#include "Http.h"
#include "Json.h"

#include <atomic>
#include <deque>
#include <mutex>
#include <string>
#include <thread>

class DiscordRest
{
public:
	// Returns the HTTP status (0 = network error). Retries once on 429.
	int Call(const std::string& strMethod, const std::string& strPath, const std::string& strBody, Json& out, bool bAuth = true);
	std::string LastError;

	int CreateMessage(const std::string& strChannelId, const std::string& strJson, std::string* pMessageId = NULL);
	int EditMessage(const std::string& strChannelId, const std::string& strMessageId, const std::string& strJson);
	int InteractionReply(const std::string& strInteractionId, const std::string& strInteractionToken, const std::string& strJson);
	int EditOriginalReply(const std::string& strInteractionToken, const std::string& strJson);
	int RegisterGuildCommands(const std::string& strAppId, const std::string& strGuildId, const std::string& strJson);
	int SetNickname(const std::string& strGuildId, const std::string& strUserId, const std::string& strNickJson);
	int AddRole(const std::string& strGuildId, const std::string& strUserId, const std::string& strRoleId);
	int GetGatewayUrl(std::string& strUrl);
	// Sends a direct message to a user (opens the DM channel first).
	int SendDirectMessage(const std::string& strUserId, const std::string& strJson);

private:
	HttpClient m_Http;
};

extern DiscordRest g_Rest;

// JSON builders (content is escaped)
std::string JsonMessage(const std::string& strContent);
std::string JsonEmbedMessage(const std::string& strEmbedJson);
std::string JsonEphemeral(const std::string& strContent);
// allowed_mentions none is added to every message by the callers through this helper
std::string NoMentions();

enum GatewayEventKind { GwReady, GwResumed, GwDisconnected, GwDispatch, GwFatal };

struct GatewayEvent
{
	GatewayEventKind Kind = GwDispatch;
	std::string Name;	// dispatch name
	std::string Data;	// dispatch payload JSON (d)
	std::string Info;	// text for logs
};

// Runs the gateway in its own thread and queues events for the worker thread.
class Gateway
{
public:
	void Start(const std::string& strToken);
	void Stop();
	void RequestReconnect();
	bool Pop(GatewayEvent& out);
	bool SendPresence(const std::string& strName, int iType, const std::string& strStatus);
	bool IsReady() const { return m_bReady; }
	std::string StateText();

private:
	void ThreadMain();
	bool RunSession(bool& bResume);
	void Push(GatewayEventKind kind, const std::string& strInfo, const std::string& strName = std::string(), const std::string& strData = std::string());
	bool Send(const std::string& strJson);
	std::string HeartbeatPayload();
	void HeartbeatMain(int iIntervalMs, double dJitter, std::atomic<bool>* pStop, std::atomic<bool>* pAcked);
	static void StopHeartbeat(std::thread& thread, std::atomic<bool>& bStop);

	std::string m_strToken;
	std::thread m_Thread;
	std::atomic<bool> m_bStop{ false };
	std::atomic<bool> m_bReconnect{ false };
	std::atomic<bool> m_bReady{ false };
	std::atomic<bool> m_bFatal{ false };	// set when the heartbeat thread cannot send
	std::mutex m_SendMutex;
	std::mutex m_QueueMutex;
	std::deque<GatewayEvent> m_Queue;
	WebSocket m_Socket;

	std::string m_strSessionId;
	std::string m_strResumeUrl;
	std::atomic<long long> m_iSequence{ -1 };	// read by the heartbeat thread, written by the gateway thread
	std::string m_strState = "Disconnected";
	std::mutex m_StateMutex;
	void SetState(const std::string& s);
};

extern Gateway g_Gateway;
