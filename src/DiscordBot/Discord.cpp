// Discord.cpp: Discord REST helpers and the gateway connection.
#include "Discord.h"
#include "Config.h"
#include "Log.h"
#include "Util.h"

#include <cstdlib>

DiscordRest g_Rest;
Gateway g_Gateway;

static const char* API = "/api/v10";

// ---------------------------------------------------------------------------------------------------
// REST

int DiscordRest::Call(const std::string& strMethod, const std::string& strPath, const std::string& strBody, Json& out, bool bAuth)
{
	for (int iAttempt = 0; iAttempt < 3; iAttempt++)
	{
		HttpResponse resp = m_Http.Request(strMethod, std::string(API) + strPath, strBody, bAuth ? g_Config.Token : std::string());
		LastError.clear();

		if (resp.Status == 0)
		{
			LastError = resp.Error;
			return 0;
		}

		if (resp.Status == 429)
		{
			Json j;
			double dWait = 1.0;
			if (Json::Parse(resp.Body, j) && j.Has("retry_after"))
			{
				dWait = j["retry_after"].AsNumber(1.0);
			}
			if (dWait > 30) dWait = 30;
			LogC(LOG_ORANGE, "[REST] rate limited on %s %s, waiting %.1f s", strMethod.c_str(), strPath.c_str(), dWait);
			Sleep((DWORD)(dWait * 1000) + 100);
			continue;
		}

		out = Json();
		if (!resp.Body.empty())
		{
			Json::Parse(resp.Body, out);
		}

		if (resp.Status >= 400)
		{
			std::string strMsg = out["message"].AsString();
			LastError = Fmt("HTTP %d %s", resp.Status, strMsg.c_str());
		}

		return resp.Status;
	}

	LastError = "rate limited";
	return 429;
}

int DiscordRest::CreateMessage(const std::string& strChannelId, const std::string& strJson, std::string* pMessageId)
{
	Json out;
	int iStatus = Call("POST", "/channels/" + strChannelId + "/messages", strJson, out);

	if (pMessageId && iStatus >= 200 && iStatus < 300)
	{
		*pMessageId = out["id"].AsString();
	}
	else if (iStatus < 200 || iStatus >= 300)
	{
		LogC(LOG_ORANGE, "[REST] cannot post to channel %s: %s", strChannelId.c_str(), LastError.c_str());
	}

	return iStatus;
}

int DiscordRest::EditMessage(const std::string& strChannelId, const std::string& strMessageId, const std::string& strJson)
{
	Json out;
	return Call("PATCH", "/channels/" + strChannelId + "/messages/" + strMessageId, strJson, out);
}

int DiscordRest::InteractionReply(const std::string& strInteractionId, const std::string& strInteractionToken, const std::string& strJson)
{
	Json out;
	int iStatus = Call("POST", "/interactions/" + strInteractionId + "/" + strInteractionToken + "/callback", strJson, out, false);

	if (iStatus < 200 || iStatus >= 300)
	{
		LogC(LOG_ORANGE, "[REST] interaction reply failed: %s", LastError.c_str());
	}

	return iStatus;
}

int DiscordRest::EditOriginalReply(const std::string& strInteractionToken, const std::string& strJson)
{
	Json out;
	return Call("PATCH", "/webhooks/" + g_Config.ApplicationId + "/" + strInteractionToken + "/messages/@original", strJson, out, false);
}

int DiscordRest::RegisterGuildCommands(const std::string& strAppId, const std::string& strGuildId, const std::string& strJson)
{
	Json out;
	return Call("PUT", "/applications/" + strAppId + "/guilds/" + strGuildId + "/commands", strJson, out);
}

int DiscordRest::SetNickname(const std::string& strGuildId, const std::string& strUserId, const std::string& strNickJson)
{
	Json out;
	return Call("PATCH", "/guilds/" + strGuildId + "/members/" + strUserId, strNickJson, out);
}

int DiscordRest::AddRole(const std::string& strGuildId, const std::string& strUserId, const std::string& strRoleId)
{
	Json out;
	return Call("PUT", "/guilds/" + strGuildId + "/members/" + strUserId + "/roles/" + strRoleId, "", out);
}

int DiscordRest::GetGatewayUrl(std::string& strUrl)
{
	Json out;
	int iStatus = Call("GET", "/gateway", "", out, false);

	if (iStatus == 200)
	{
		strUrl = out["url"].AsString();
	}

	return iStatus;
}

int DiscordRest::SendDirectMessage(const std::string& strUserId, const std::string& strJson)
{
	Json out;
	int iStatus = Call("POST", "/users/@me/channels", "{\"recipient_id\":" + JsonQuote(strUserId) + "}", out);
	std::string strChannel = out["id"].AsString();

	if (iStatus / 100 != 2 || strChannel.empty())
	{
		return iStatus;
	}

	return CreateMessage(strChannel, strJson);
}

std::string NoMentions()
{
	return "\"allowed_mentions\":{\"parse\":[]}";
}

std::string JsonMessage(const std::string& strContent)
{
	return "{\"content\":" + JsonQuote(Utf8Limit(strContent, 1990)) + "," + NoMentions() + "}";
}

std::string JsonEmbedMessage(const std::string& strEmbedJson)
{
	return "{\"embeds\":[" + strEmbedJson + "]," + NoMentions() + "}";
}

std::string JsonEphemeral(const std::string& strContent)
{
	return "{\"content\":" + JsonQuote(Utf8Limit(strContent, 1990)) + ",\"flags\":64," + NoMentions() + "}";
}

// ---------------------------------------------------------------------------------------------------
// Gateway

void Gateway::SetState(const std::string& s)
{
	std::lock_guard<std::mutex> lock(m_StateMutex);
	m_strState = s;
}

std::string Gateway::StateText()
{
	std::lock_guard<std::mutex> lock(m_StateMutex);
	return m_strState;
}

void Gateway::Push(GatewayEventKind kind, const std::string& strInfo, const std::string& strName, const std::string& strData)
{
	GatewayEvent ev;
	ev.Kind = kind;
	ev.Info = strInfo;
	ev.Name = strName;
	ev.Data = strData;

	std::lock_guard<std::mutex> lock(m_QueueMutex);
	m_Queue.push_back(ev);

	while (m_Queue.size() > 1000)
	{
		m_Queue.pop_front();
	}
}

bool Gateway::Pop(GatewayEvent& out)
{
	std::lock_guard<std::mutex> lock(m_QueueMutex);

	if (m_Queue.empty())
	{
		return false;
	}

	out = m_Queue.front();
	m_Queue.pop_front();
	return true;
}

bool Gateway::Send(const std::string& strJson)
{
	std::lock_guard<std::mutex> lock(m_SendMutex);
	return m_Socket.SendText(strJson);
}

bool Gateway::SendPresence(const std::string& strName, int iType, const std::string& strStatus)
{
	std::string strJson = "{\"op\":3,\"d\":{\"since\":null,\"activities\":[{\"name\":" + JsonQuote(strName) +
		",\"type\":" + Fmt("%d", iType) + "}],\"status\":" + JsonQuote(strStatus) + ",\"afk\":false}}";

	// Check ready and send under the same lock: the gateway thread clears m_bReady (under m_SendMutex)
	// before it closes the socket, so a presence can never be written to a new connection that has
	// not identified yet (Discord closes such a connection with 4003 Not authenticated).
	std::lock_guard<std::mutex> lock(m_SendMutex);
	if (!m_bReady)
	{
		return false;
	}
	return m_Socket.SendText(strJson);
}

void Gateway::Start(const std::string& strToken)
{
	m_strToken = strToken;
	m_bStop = false;
	m_Thread = std::thread(&Gateway::ThreadMain, this);
}

void Gateway::Stop()
{
	m_bStop = true;

	if (m_Thread.joinable())
	{
		m_Thread.join();
	}
}

void Gateway::RequestReconnect()
{
	m_bReconnect = true;
}

static void SleepStop(std::atomic<bool>& bStop, int iMs)
{
	for (int i = 0; i < iMs && !bStop; i += 100)
	{
		Sleep(100);
	}
}

void Gateway::ThreadMain()
{
	int iBackoff = g_Config.ReconnectMinSeconds;
	bool bResume = false;

	while (!m_bStop)
	{
		m_bReconnect = false;
		SetState("Connecting");
		bool bFatal = false;
		bool bWasReady = RunSession(bResume);

		{
			std::lock_guard<std::mutex> lock(m_SendMutex);
			m_bReady = false;

			if (bResume && !m_bStop)
			{
				// keep the session alive so the next connection can Resume it
				m_Socket.Drop();
			}
			else
			{
				m_Socket.Close();
			}
		}

		if (m_bStop)
		{
			break;
		}

		(void)bFatal;

		if (bWasReady)
		{
			iBackoff = g_Config.ReconnectMinSeconds;
		}

		if (m_bReconnect)
		{
			iBackoff = 1;
		}

		SetState("Disconnected");
		Push(GwDisconnected, Fmt("reconnecting in %d s%s", iBackoff, bResume ? " (resume)" : ""));
		SleepStop(m_bStop, iBackoff * 1000);

		if (!bWasReady && !m_bReconnect)
		{
			iBackoff *= 2;
			if (iBackoff > g_Config.ReconnectMaxSeconds)
			{
				iBackoff = g_Config.ReconnectMaxSeconds;
			}
		}
	}

	SetState("Stopped");
}

// Splits wss://host/path
static void SplitUrl(const std::string& strUrl, std::string& strHost, std::string& strPath)
{
	std::string s = strUrl;
	size_t iScheme = s.find("://");
	if (iScheme != std::string::npos) s = s.substr(iScheme + 3);
	size_t iSlash = s.find('/');
	strHost = iSlash == std::string::npos ? s : s.substr(0, iSlash);
	strPath = iSlash == std::string::npos ? "/" : s.substr(iSlash);
	size_t iQuery = strPath.find('?');
	strPath = (iQuery == std::string::npos ? strPath : strPath.substr(0, iQuery)) + "?v=10&encoding=json";
}

std::string Gateway::HeartbeatPayload()
{
	long long iSeq = m_iSequence.load();
	return iSeq >= 0 ? Fmt("{\"op\":1,\"d\":%lld}", iSeq) : std::string("{\"op\":1,\"d\":null}");
}

// Sends Opcode 1 Heartbeat on its own schedule, independent of the receive loop.
void Gateway::HeartbeatMain(int iIntervalMs, double dJitter, std::atomic<bool>* pStop, std::atomic<bool>* pAcked)
{
	ULONGLONG ullNext = GetTickCount64() + (ULONGLONG)(iIntervalMs * dJitter);

	while (!*pStop && !m_bStop)
	{
		if (GetTickCount64() >= ullNext)
		{
			*pAcked = false;

			if (!Send(HeartbeatPayload()))
			{
				if (!*pStop)
				{
					m_bFatal = true;
				}
				return;
			}

			ullNext = GetTickCount64() + (ULONGLONG)iIntervalMs;
		}

		Sleep(100);
	}
}

void Gateway::StopHeartbeat(std::thread& thread, std::atomic<bool>& bStop)
{
	bStop = true;

	if (thread.joinable())
	{
		thread.join();
	}
}

bool Gateway::RunSession(bool& bResume)
{
	std::string strUrl;

	if (bResume && !m_strResumeUrl.empty())
	{
		strUrl = m_strResumeUrl;
	}
	else
	{
		bResume = false;
		int iStatus = g_Rest.GetGatewayUrl(strUrl);

		if (iStatus != 200 || strUrl.empty())
		{
			Push(GwDisconnected, "cannot get the gateway address: " + g_Rest.LastError);
			return false;
		}
	}

	std::string strHost, strPath, strError;
	SplitUrl(strUrl, strHost, strPath);

	{
		std::lock_guard<std::mutex> lock(m_SendMutex);
		if (!m_Socket.Connect(strHost, strPath, strError))
		{
			Push(GwDisconnected, "gateway connection failed: " + strError);
			bResume = false;
			return false;
		}
	}

	int iHeartbeatMs = 41250;
	std::atomic<bool> bAcked{ true };
	std::atomic<bool> bHeartbeatStop{ false };
	ULONGLONG ullLastAckCheck = 0;
	bool bReady = false;
	bool bHello = false;
	m_bFatal = false;
	std::thread heartbeatThread;

	while (!m_bStop && !m_bReconnect)
	{
		if (m_bFatal)
		{
			Push(GwDisconnected, "heartbeat send failed");
			StopHeartbeat(heartbeatThread, bHeartbeatStop);
			return bReady;
		}

		// zombie check: no ACK since the last heartbeat
		if (bHello && ullLastAckCheck != 0 && GetTickCount64() - ullLastAckCheck >= (ULONGLONG)iHeartbeatMs)
		{
			if (!bAcked)
			{
				Push(GwDisconnected, "no heartbeat ACK from Discord");
				StopHeartbeat(heartbeatThread, bHeartbeatStop);
				return bReady;
			}
			ullLastAckCheck = GetTickCount64();
		}

		int iWait = 1000;

		std::string strMsg;
		int iClose = 0;
		WebSocket::ReceiveResult rr = m_Socket.Receive(strMsg, iWait, strError, &iClose);

		if (rr == WebSocket::Timeout)
		{
			continue;
		}

		if (rr != WebSocket::Message)
		{
			// 4004 authentication failed, 4010-4014 invalid parameters: do not retry forever silently
			if (rr == WebSocket::Closed && (iClose == 4004 || iClose == 4010 || iClose == 4011 || iClose == 4012 || iClose == 4013 || iClose == 4014))
			{
				Push(GwFatal, "Discord refused the connection: " + strError + ". Check the bot token in DiscordBot.ini.");
				bResume = false;
				SleepStop(m_bStop, 60000);
				StopHeartbeat(heartbeatThread, bHeartbeatStop);
				return false;
			}

			if (rr == WebSocket::Closed && (iClose == 4007 || iClose == 4009))
			{
				bResume = false;	// invalid seq / session timed out
			}

			if (rr == WebSocket::Closed && iClose == 4003)
			{
				// Not authenticated: the session has been invalidated, resuming it would only
				// be answered with Invalid Session. Start a new session with Identify.
				bResume = false;
				m_strSessionId.clear();
			}

			Push(GwDisconnected, "gateway " + strError);
			StopHeartbeat(heartbeatThread, bHeartbeatStop);
			return bReady;
		}

		Json msg;
		if (!Json::Parse(strMsg, msg))
		{
			continue;
		}

		int iOp = (int)msg["op"].AsInt64(-1);

		if (!msg["s"].IsNull())
		{
			m_iSequence = msg["s"].AsInt64(m_iSequence.load());
		}

		switch (iOp)
		{
			case 10:	// Hello
				{
					iHeartbeatMs = (int)msg["d"]["heartbeat_interval"].AsInt64(41250);
					if (iHeartbeatMs < 1000) iHeartbeatMs = 41250;
					bAcked = true;
					bHello = true;
					ullLastAckCheck = GetTickCount64();

					// Heartbeats are sent from their own thread. The receive loop cannot be relied on to
					// wake up every second (a blocking WinHttpWebSocketReceive would delay heartbeats),
					// and Discord invalidates a session that stops sending heartbeats (close 4003).
					if (!heartbeatThread.joinable())
					{
						double dJitter = 0.2 + (rand() % 50) / 100.0;
						heartbeatThread = std::thread(&Gateway::HeartbeatMain, this, iHeartbeatMs, dJitter, &bHeartbeatStop, &bAcked);
					}

					if (bResume && !m_strSessionId.empty())
					{
						std::string strResume = "{\"op\":6,\"d\":{\"token\":" + JsonQuote(m_strToken) + ",\"session_id\":" +
							JsonQuote(m_strSessionId) + ",\"seq\":" + Fmt("%lld", m_iSequence.load()) + "}}";
						Send(strResume);
					}
					else
					{
						// intents: GUILDS (1). Slash commands and components do not need other intents.
						std::string strIdentify = "{\"op\":2,\"d\":{\"token\":" + JsonQuote(m_strToken) +
							",\"intents\":1,\"properties\":{\"os\":\"windows\",\"browser\":\"IGC.DiscordBot\",\"device\":\"IGC.DiscordBot\"}}}";
						Send(strIdentify);
					}

				}
				break;

			case 11:	// Heartbeat ACK
				bAcked = true;
				ullLastAckCheck = GetTickCount64();
				break;

			case 1:		// Heartbeat request
				Send(HeartbeatPayload());
				break;

			case 7:		// Reconnect
				bResume = true;
				Push(GwDisconnected, "Discord asked to reconnect");
				StopHeartbeat(heartbeatThread, bHeartbeatStop);
				return bReady;

			case 9:		// Invalid session
				bResume = msg["d"].AsBool(false) && !m_strSessionId.empty();
				if (!bResume) m_strSessionId.clear();
				Push(GwDisconnected, "invalid session");
				SleepStop(m_bStop, 2000);
				StopHeartbeat(heartbeatThread, bHeartbeatStop);
				return bReady;

			case 0:		// Dispatch
				{
					std::string strName = msg["t"].AsString();
					const Json& d = msg["d"];

					if (strName == "READY")
					{
						m_strSessionId = d["session_id"].AsString();
						m_strResumeUrl = d["resume_gateway_url"].AsString();
						bReady = true;
						bResume = true;
						m_bReady = true;
						SetState("Connected");

						std::string strUser = d["user"]["username"].AsString();
						if (g_Config.ApplicationId.empty())
						{
							g_Config.ApplicationId = d["application"]["id"].AsString();
						}

						Push(GwReady, "connected to Discord as " + strUser, strName, "");
					}
					else if (strName == "RESUMED")
					{
						bReady = true;
						bResume = true;
						m_bReady = true;
						SetState("Connected");
						Push(GwResumed, "session resumed", strName, "");
					}
					else if (strName == "INTERACTION_CREATE")
					{
						// re-serialize only what we need: pass the raw message and let the worker parse it again
						Push(GwDispatch, "", strName, strMsg);
					}
				}
				break;
		}
	}

	bResume = bReady;
	StopHeartbeat(heartbeatThread, bHeartbeatStop);
	return bReady;
}
