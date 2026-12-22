// Bot.cpp: worker thread of the DiscordBot: periodic tasks, slash commands, account linking, notifications.
#include "Bot.h"
#include "BotWindow.h"
#include "Config.h"
#include "Database.h"
#include "Discord.h"
#include "Events.h"
#include "LinkQueue.h"
#include "Log.h"
#include "LogWatcher.h"
#include "Util.h"

#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>

#include <map>
#include <thread>
#include <cstring>
#include <cstdlib>
#include <set>
#include <vector>

#pragma comment(lib, "ws2_32.lib")

Bot g_Bot;

// Discord user id + "|" + wanted nickname -> tick when Discord refused it with 403 (worker thread only)
static std::map<std::string, ULONGLONG> g_NickRefused;
static const int NickRetryMinutes = 60;

std::string IniPath() { return ExeFolder() + "DiscordBot.ini"; }
std::string NotificationsPath() { return ExeFolder() + "DiscordBot_notifications.ini"; }
static std::string StatePath() { return ExeFolder() + "DiscordBot_state.ini"; }

namespace
{
	ULONGLONG g_ullStarted = 0;
	bool g_bDbOk = false;
	bool g_bLinkTables = false;
	bool g_bGatewayStarted = false;
	int g_iOnline = -1;
	int g_iLinked = 0;
	bool g_bCommandsRegistered = false;

	std::map<std::string, std::string> g_Announced;	// event name|start -> 1
	time_t g_tLastEventCheck = 0;

	// ------------------------------------------------------------------------------------------
	// state file (message ids of the status / ranking messages)

	// Permanent panel messages (status, ranking, upcoming events). The ids are kept in [Panels] of
	// DiscordBot.ini; ids written by older versions in DiscordBot_state.ini are still read as a fallback.
	std::string* PanelIdField(const char* szKey)
	{
		std::string k = szKey;
		if (k == "StatusMessageId") return &g_Config.StatusMessageId;
		if (k == "StatusChannelId") return &g_Config.StatusMessageChannelId;
		if (k == "RankingMessageId") return &g_Config.RankingMessageId;
		if (k == "RankingChannelId") return &g_Config.RankingMessageChannelId;
		if (k == "EventsPanelMessageId") return &g_Config.EventsPanelMessageId;
		if (k == "EventsPanelChannelId") return &g_Config.EventsPanelMessageChannelId;
		return NULL;
	}

	std::string StateGet(const char* szKey)
	{
		std::string* pField = PanelIdField(szKey);
		if (pField && !pField->empty())
		{
			return *pField;
		}

		char szValue[64] = {};
		GetPrivateProfileStringA("Messages", szKey, "", szValue, sizeof(szValue), StatePath().c_str());
		return Trim(szValue);
	}

	void StateSet(const char* szKey, const std::string& strValue)
	{
		std::string* pField = PanelIdField(szKey);
		if (pField)
		{
			*pField = strValue;
		}
		SaveIniValue(IniPath(), "Panels", szKey, strValue);
		// keep the old state file in step, it is only a fallback for ids of older versions
		WritePrivateProfileStringA("Messages", szKey, strValue.c_str(), StatePath().c_str());
	}

	// ------------------------------------------------------------------------------------------
	// database

	bool EnsureDb()
	{
		if (g_Database.IsConnected())
		{
			return true;
		}

		static ULONGLONG ullLastAttempt = 0;
		if (ullLastAttempt != 0 && GetTickCount64() - ullLastAttempt < 15000)
		{
			return false;
		}
		ullLastAttempt = GetTickCount64();

		if (!g_Database.Connect())
		{
			if (g_bDbOk || ullLastAttempt == 0)
			{
			}
			LogC(LOG_RED, "[Database] cannot connect to %s / %s: %s", g_Config.DbServer.c_str(), g_Config.DbDatabase.c_str(), g_Database.LastError().c_str());
			g_bDbOk = false;
			return false;
		}

		LogC(LOG_GREEN, "[Database] connected to %s / %s (%s)", g_Config.DbServer.c_str(), g_Config.DbDatabase.c_str(),
			g_Config.DbTrusted ? "Windows authentication" : "SQL login");
		g_bDbOk = true;

		bool bExist = false;
		if (g_Database.LinkTablesExist(bExist))
		{
			g_bLinkTables = bExist;
			if (!bExist && g_Config.AccountLink)
			{
				LogC(LOG_ORANGE, "[Link] tables IGC_DiscordLink / IGC_DiscordLinkCode not found: run sql\\IGC_DiscordLink.sql. Account linking is off.");
			}
		}

		return true;
	}

	void DbFailed(const char* szWhat)
	{
		LogC(LOG_RED, "[Database] %s failed: %s", szWhat, g_Database.LastError().c_str());
		if (!g_Database.IsConnected())
		{
			g_bDbOk = false;
		}
	}

	// ------------------------------------------------------------------------------------------
	// TCP check of the servers

	bool TcpCheck(const std::string& strHost, int iPort, int iTimeoutMs)
	{
		addrinfo hints = {};
		hints.ai_family = AF_UNSPEC;
		hints.ai_socktype = SOCK_STREAM;
		hints.ai_protocol = IPPROTO_TCP;
		addrinfo* pResult = NULL;

		if (getaddrinfo(strHost.c_str(), Fmt("%d", iPort).c_str(), &hints, &pResult) != 0 || !pResult)
		{
			return false;
		}

		bool bOk = false;

		for (addrinfo* p = pResult; p && !bOk; p = p->ai_next)
		{
			SOCKET s = socket(p->ai_family, p->ai_socktype, p->ai_protocol);
			if (s == INVALID_SOCKET) continue;

			u_long ulNonBlocking = 1;
			ioctlsocket(s, FIONBIO, &ulNonBlocking);
			int rc = connect(s, p->ai_addr, (int)p->ai_addrlen);

			if (rc == 0)
			{
				bOk = true;
			}
			else if (WSAGetLastError() == WSAEWOULDBLOCK)
			{
				fd_set wset, eset;
				FD_ZERO(&wset); FD_ZERO(&eset);
				FD_SET(s, &wset); FD_SET(s, &eset);
				timeval tv = { iTimeoutMs / 1000, (iTimeoutMs % 1000) * 1000 };

				if (select(0, NULL, &wset, &eset, &tv) > 0 && FD_ISSET(s, &wset) && !FD_ISSET(s, &eset))
				{
					bOk = true;
				}
			}

			closesocket(s);
		}

		freeaddrinfo(pResult);
		return bOk;
	}

	// ------------------------------------------------------------------------------------------
	// text helpers

	std::string Srv() { return EscapeMarkdown(g_Config.ServerName); }

	std::string ResetsSuffix(int iResets)
	{
		if (!g_Config.ResetsEnabled)
		{
			return std::string();
		}
		return Format1(T("link_done_resets"), "resets", Fmt("%d", iResets));
	}

	std::string Field(const std::string& strName, const std::string& strValue, bool bInline)
	{
		return "{\"name\":" + JsonQuote(strName) + ",\"value\":" + JsonQuote(strValue.empty() ? "-" : strValue) + ",\"inline\":" + (bInline ? "true" : "false") + "}";
	}

	// ------------------------------------------------------------------------------------------
	// presence and status embed

	void UpdatePresence()
	{
		if (!g_Config.Presence || !g_Gateway.IsReady())
		{
			return;
		}

		std::string strText;
		std::string strStatus = "online";

		if (g_iOnline < 0)
		{
			strText = T("presence_offline");
			strStatus = "dnd";
		}
		else
		{
			strText = g_Config.PresenceText.empty() ? T("presence") : g_Config.PresenceText;
			strText = Format1(strText, "online", Fmt("%d", g_iOnline));
			strText = Format1(strText, "server", g_Config.ServerName);
		}

		g_Gateway.SendPresence(Utf8Limit(strText, 120), g_Config.PresenceType, strStatus);
	}

	bool RefreshOnline()
	{
		int iCount = -1;

		if (EnsureDb() && g_Database.OnlineCount(iCount))
		{
			bool bChanged = iCount != g_iOnline;
			g_iOnline = iCount;
			return bChanged;
		}

		if (g_Database.IsConnected())
		{
			DbFailed("online count");
		}
		g_iOnline = -1;
		return true;
	}

	// returns false when the panel message could not be edited or created
	bool UpdateStatusEmbed()
	{
		if (!g_Config.StatusEmbed || g_Config.StatusChannelId.empty() || !g_Gateway.IsReady())
		{
			return false;
		}

		std::string strServers;
		bool bAnyUp = false;
		for (size_t i = 0; i < g_Config.Servers.size(); i++)
		{
			const ServerCheck& sc = g_Config.Servers[i];
			bool bUp = TcpCheck(sc.Host, sc.Port, g_Config.ServerCheckTimeoutMs);
			bAnyUp = bAnyUp || bUp;
			strServers += (bUp ? "\xF0\x9F\x9F\xA2 " : "\xF0\x9F\x94\xB4 ") + EscapeMarkdown(sc.Name) + ": " + (bUp ? T("status_up") : T("status_down")) + "\n";
		}

		std::string strOnline = g_iOnline >= 0 ? Fmt("%d", g_iOnline) : T("status_db_down");
		long long iUptime = (long long)((GetTickCount64() - g_ullStarted) / 1000);

		std::string strEmbed = "{\"title\":" + JsonQuote(Format1(T("status_title"), "server", g_Config.ServerName)) +
			",\"color\":" + ((bAnyUp || g_Config.Servers.empty()) && g_iOnline >= 0 ? "3066993" : "15158332") +
			",\"fields\":[" + Field(T("status_online"), strOnline, true) + "," +
			Field(T("status_uptime"), DurationText(iUptime), true);

		if (!strServers.empty())
		{
			strEmbed += "," + Field(T("status_servers"), strServers, false);
		}

		strEmbed += "],\"footer\":{\"text\":" + JsonQuote(T("status_updated") + ": " + LocalTimeText()) + "}}";
		std::string strJson = JsonEmbedMessage(strEmbed);

		std::string strId = StateGet("StatusMessageId");
		std::string strChannel = StateGet("StatusChannelId");

		if (!strId.empty() && strChannel == g_Config.StatusChannelId)
		{
			int iStatus = g_Rest.EditMessage(g_Config.StatusChannelId, strId, strJson);
			if (iStatus >= 200 && iStatus < 300)
			{
				return true;
			}
			if (iStatus != 404)
			{
				LogC(LOG_ORANGE, "[Status] cannot edit the status message: %s", g_Rest.LastError.c_str());
				return false;
			}
		}

		std::string strNew;
		if (g_Rest.CreateMessage(g_Config.StatusChannelId, strJson, &strNew) / 100 == 2)
		{
			StateSet("StatusMessageId", strNew);
			StateSet("StatusChannelId", g_Config.StatusChannelId);
			Log("[Status] status message created in channel %s", g_Config.StatusChannelId.c_str());
			return true;
		}

		return false;
	}

	std::string TopText(const std::vector<CharInfo>& vTop)
	{
		std::string strSortText = g_Config.TopSort == "resets" ? T("top_by_resets") :
			(g_Config.TopSort == "grandresets" ? T("top_by_grandresets") : T("top_by_level"));
		std::string strTitle = Format1(T("top_title"), "count", Fmt("%d", g_Config.TopCount));
		strTitle = Format1(strTitle, "server", g_Config.ServerName);

		std::string strDesc;
		for (size_t i = 0; i < vTop.size(); i++)
		{
			std::string line = T("top_line");
			line = Format1(line, "pos", Fmt("%d", (int)i + 1));
			line = Format1(line, "name", EscapeMarkdown(vTop[i].Name));
			line = Format1(line, "class", ClassName(vTop[i].Class));
			line = Format1(line, "level", Fmt("%d", vTop[i].TotalLevel(g_Config.TopAddMasterLevel)));
			line = Format1(line, "resets", Fmt("%d", vTop[i].Resets));
			line = Format1(line, "grandresets", Fmt("%d", vTop[i].GrandResets));

			if (g_Config.ResetsEnabled)
			{
				std::string r = T("top_line_resets");
				r = Format1(r, "resets", Fmt("%d", vTop[i].Resets));
				r = Format1(r, "grandresets", Fmt("%d", vTop[i].GrandResets));
				line += r;
			}

			strDesc += line + "\n";
		}

		if (vTop.empty())
		{
			strDesc = T("top_empty");
		}

		return "{\"title\":" + JsonQuote(strTitle + " " + strSortText) + ",\"color\":15844367,\"description\":" + JsonQuote(Utf8Limit(strDesc, 4000)) +
			",\"footer\":{\"text\":" + JsonQuote(T("status_updated") + ": " + LocalTimeText()) + "}}";
	}

	bool UpdateRankingMessage()
	{
		if (!g_Config.RankingMessage || g_Config.RankingChannelId.empty() || !g_Gateway.IsReady() || !EnsureDb())
		{
			return false;
		}

		std::vector<CharInfo> vTop;
		if (!g_Database.Top(g_Config.TopSort, g_Config.TopCount, g_Config.TopAddMasterLevel, vTop))
		{
			DbFailed("ranking");
			return false;
		}

		std::string strJson = JsonEmbedMessage(TopText(vTop));
		std::string strId = StateGet("RankingMessageId");

		if (!strId.empty() && StateGet("RankingChannelId") == g_Config.RankingChannelId)
		{
			int iStatus = g_Rest.EditMessage(g_Config.RankingChannelId, strId, strJson);
			if (iStatus >= 200 && iStatus < 300)
			{
				return true;
			}
			if (iStatus != 404)
			{
				LogC(LOG_ORANGE, "[Ranking] cannot edit the ranking message: %s", g_Rest.LastError.c_str());
				return false;
			}
		}

		std::string strNew;
		if (g_Rest.CreateMessage(g_Config.RankingChannelId, strJson, &strNew) / 100 == 2)
		{
			StateSet("RankingMessageId", strNew);
			StateSet("RankingChannelId", g_Config.RankingChannelId);
			Log("[Ranking] ranking message created in channel %s", g_Config.RankingChannelId.c_str());
			return true;
		}

		return false;
	}


	// Upcoming events text, shared by /eventos and the permanent events panel.
	std::string UpcomingEventsEmbed()
	{
		time_t tNow = time(NULL);
		std::vector<UpcomingEvent> vUp;
		g_Events.Upcoming(tNow, vUp);
		std::string strDesc;
		int iShown = 0;
		for (size_t i = 0; i < vUp.size() && iShown < g_Config.UpcomingCount; i++, iShown++)
		{
			std::string line = T("events_line");
			line = Format1(line, "event", EscapeMarkdown(vUp[i].Name));
			line = Format1(line, "time", EventTimeText(vUp[i].Start, tNow));
			line = Format1(line, "minutes", Fmt("%d", MinutesUntil(vUp[i].Start, tNow)));
			strDesc += line + "\n";
		}
		if (strDesc.empty()) strDesc = T("events_none");
		return "{\"title\":" + JsonQuote(Format1(T("events_title"), "server", g_Config.ServerName)) +
			",\"color\":15844367,\"description\":" + JsonQuote(strDesc) +
			",\"footer\":{\"text\":" + JsonQuote(T("status_updated") + ": " + LocalTimeText()) + "}}";
	}

	bool UpdateEventsPanel()
	{
		if (!g_Config.EventsPanel || g_Config.EventsPanelChannelId.empty() || !g_Gateway.IsReady())
		{
			return false;
		}

		std::string strJson = JsonEmbedMessage(UpcomingEventsEmbed());
		std::string strId = StateGet("EventsPanelMessageId");

		if (!strId.empty() && StateGet("EventsPanelChannelId") == g_Config.EventsPanelChannelId)
		{
			int iStatus = g_Rest.EditMessage(g_Config.EventsPanelChannelId, strId, strJson);
			if (iStatus >= 200 && iStatus < 300)
			{
				return true;
			}
			if (iStatus != 404)
			{
				LogC(LOG_ORANGE, "[Events] cannot edit the events panel: %s", g_Rest.LastError.c_str());
				return false;
			}
		}

		std::string strNew;
		if (g_Rest.CreateMessage(g_Config.EventsPanelChannelId, strJson, &strNew) / 100 == 2)
		{
			StateSet("EventsPanelMessageId", strNew);
			StateSet("EventsPanelChannelId", g_Config.EventsPanelChannelId);
			Log("[Events] events panel created in channel %s", g_Config.EventsPanelChannelId.c_str());
			return true;
		}

		return false;
	}

	// ------------------------------------------------------------------------------------------
	// command registration

	std::string Opt(const char* szName, const char* szDesc, bool bRequired)
	{
		return std::string("{\"type\":3,\"name\":") + JsonQuote(szName) + ",\"description\":" + JsonQuote(szDesc) +
			",\"required\":" + (bRequired ? "true" : "false") + "}";
	}

	void RegisterCommands()
	{
		if (!g_Config.Commands || g_bCommandsRegistered)
		{
			return;
		}

		if (g_Config.ApplicationId.empty() || g_Config.GuildId.empty())
		{
			LogC(LOG_ORANGE, "[Commands] ApplicationId or GuildId missing in DiscordBot.ini, slash commands not registered");
			g_bCommandsRegistered = true;
			return;
		}

		// Admin commands are registered with default_member_permissions = 8 (ADMINISTRATOR), so Discord
		// hides them from members without Administrator (server admins can change this in Integrations).
		const char* szAdmin = "\"default_member_permissions\":\"8\"";
		std::string strCanalOpt = ",\"options\":[{\"type\":7,\"name\":\"canal\",\"description\":\"Canal donde se publica el mensaje permanente (por defecto, este canal)\",\"required\":false,\"channel_types\":[0,5]}]";

		std::string j = "[";
		// commands for every member
		j += "{\"name\":\"personaje\",\"description\":\"Informacion publica de un personaje\",\"options\":[" + Opt("nombre", "Nombre del personaje", true) + "]}";
		if (g_Config.AccountLink)
		{
			j += ",{\"name\":\"vincular\",\"description\":\"Vincula tu cuenta del juego con Discord\"}";
			j += ",{\"name\":\"desvincular\",\"description\":\"Quita la vinculacion de tu cuenta\"}";
			j += ",{\"name\":\"personaje-principal\",\"description\":\"Elige el personaje que se muestra en tu apodo\"}";
			j += ",{\"name\":\"micuenta\",\"description\":\"Muestra tu cuenta vinculada\"}";
		}
		// administrator commands
		j += ",{\"name\":\"online\",\"description\":\"[Admin] Jugadores conectados\"," + std::string(szAdmin) + "}";
		j += ",{\"name\":\"estado\",\"description\":\"[Admin] Publica el estado del servidor en un canal permanente\"," + std::string(szAdmin) + strCanalOpt + "}";
		j += ",{\"name\":\"top\",\"description\":\"[Admin] Publica el ranking en un canal permanente\"," + std::string(szAdmin) + strCanalOpt + "}";
		j += ",{\"name\":\"eventos\",\"description\":\"[Admin] Publica los proximos eventos en un canal permanente\"," + std::string(szAdmin) + strCanalOpt + "}";
		j += ",{\"name\":\"canal\",\"description\":\"[Admin] Elige el canal de un tipo de notificacion\"," + std::string(szAdmin) +
			",\"options\":["
			"{\"type\":3,\"name\":\"tipo\",\"description\":\"Tipo de notificacion\",\"required\":true,\"choices\":["
			"{\"name\":\"vinculaciones\",\"value\":\"links\"},"
			"{\"name\":\"eventos\",\"value\":\"events\"},"
			"{\"name\":\"bosses\",\"value\":\"bosses\"},"
			"{\"name\":\"anuncios\",\"value\":\"announcements\"}]},"
			"{\"type\":7,\"name\":\"canal\",\"description\":\"Canal de las notificaciones (por defecto, este canal)\",\"required\":false,\"channel_types\":[0,5]},"
			"{\"type\":5,\"name\":\"activo\",\"description\":\"Activar (si) o desactivar (no) este tipo de notificacion\",\"required\":false}]}";
		j += "]";

		int iStatus = g_Rest.RegisterGuildCommands(g_Config.ApplicationId, g_Config.GuildId, j);

		if (iStatus >= 200 && iStatus < 300)
		{
			LogC(LOG_GREEN, "[Commands] slash commands registered in guild %s", g_Config.GuildId.c_str());
		}
		else
		{
			LogC(LOG_RED, "[Commands] cannot register slash commands: %s (check ApplicationId, GuildId and the applications.commands scope)", g_Rest.LastError.c_str());
		}

		g_bCommandsRegistered = true;
	}

	// ------------------------------------------------------------------------------------------
	// account linking helpers

	// Picks the character shown for a link: the chosen main character, else the highest level one.
	bool LinkCharacter(const LinkInfo& li, CharInfo& out, std::vector<CharInfo>* pAll = NULL)
	{
		std::vector<CharInfo> vChars;
		if (!g_Database.AccountCharacters(li.Account, vChars) || vChars.empty())
		{
			return false;
		}

		out = vChars[0];
		for (size_t i = 0; i < vChars.size(); i++)
		{
			if (!li.MainCharacter.empty() && vChars[i].Name == li.MainCharacter)
			{
				out = vChars[i];
			}
		}

		if (pAll) *pAll = vChars;
		return true;
	}

	std::string NickFor(const CharInfo& ci)
	{
		std::string strFormat;
		if (g_Config.ResetsEnabled)
		{
			strFormat = g_Config.NicknameFormat.empty() ? T("nick_format") : g_Config.NicknameFormat;
		}
		else
		{
			strFormat = g_Config.NicknameFormatNoResets.empty() ? T("nick_format_noresets") : g_Config.NicknameFormatNoResets;
		}

		strFormat = Format1(strFormat, "name", ci.Name);
		strFormat = Format1(strFormat, "level", Fmt("%d", ci.TotalLevel(true)));
		strFormat = Format1(strFormat, "resets", Fmt("%d", ci.Resets));
		strFormat = Format1(strFormat, "grandresets", Fmt("%d", ci.GrandResets));
		strFormat = Format1(strFormat, "class", ClassName(ci.Class));
		return Utf8Limit(strFormat, 32);
	}

	void ApplyDiscordProfile(const LinkInfo& li, const CharInfo& ci, bool bForce)
	{
		if (g_Config.GuildId.empty())
		{
			return;
		}

		if (g_Config.NicknameSync && (!g_Config.NicknameOnlyOnline || ci.Online))
		{
			std::string strNick = NickFor(ci);

			// A nickname Discord refused with 403 (for example the server owner, whose nickname no bot may
			// change) is not retried until the wanted nickname changes or NickRetryMinutes have passed,
			// so the log is not filled with the same 403 after every reconnect.
			std::string strRefusedKey = li.DiscordId + "|" + strNick;
			bool bRefused = false;
			{
				auto itRefused = g_NickRefused.find(strRefusedKey);
				if (itRefused != g_NickRefused.end())
				{
					if (GetTickCount64() - itRefused->second < (ULONGLONG)NickRetryMinutes * 60000)
					{
						bRefused = true;
					}
					else
					{
						g_NickRefused.erase(itRefused);
					}
				}
			}

			if (!bRefused && (bForce || strNick != li.LastNick))
			{
				int iStatus = g_Rest.SetNickname(g_Config.GuildId, li.DiscordId, "{\"nick\":" + JsonQuote(strNick) + "}");

				if (iStatus >= 200 && iStatus < 300)
				{
					g_Database.SetLastNick(li.DiscordId, strNick);
					Log("[Link] nickname of Discord user %s set to '%s'", li.DiscordId.c_str(), strNick.c_str());
				}
				else if (iStatus == 404)
				{
					// member left the guild
				}
				else
				{
				if (iStatus == 403)
				{
					g_NickRefused[strRefusedKey] = GetTickCount64();
				}

				LogC(LOG_ORANGE, "[Link] cannot set the nickname of Discord user %s: %s (needs Manage Nicknames and the bot role above the member; Discord never allows changing the nickname of the server owner. The account link itself is saved)",
					li.DiscordId.c_str(), g_Rest.LastError.c_str());
				}
			}
		}

		if (g_Config.LinkedRole && !g_Config.LinkedRoleId.empty())
		{
			int iStatus = g_Rest.AddRole(g_Config.GuildId, li.DiscordId, g_Config.LinkedRoleId);
			if (iStatus >= 400 && iStatus != 404)
			{
				LogC(LOG_ORANGE, "[Link] cannot give the linked role to %s: %s (needs Manage Roles, and the bot role above the linked role)",
					li.DiscordId.c_str(), g_Rest.LastError.c_str());
			}
		}
	}

	void RefreshLinks()
	{
		if (!g_Config.AccountLink || !g_bLinkTables || !EnsureDb())
		{
			return;
		}

		std::vector<LinkInfo> vLinks;
		if (!g_Database.AllLinks(vLinks))
		{
			DbFailed("links");
			return;
		}

		g_iLinked = (int)vLinks.size();

		if (!g_Gateway.IsReady())
		{
			return;
		}

		for (size_t i = 0; i < vLinks.size(); i++)
		{
			CharInfo ci;
			if (LinkCharacter(vLinks[i], ci))
			{
				ApplyDiscordProfile(vLinks[i], ci, false);
			}
		}
	}

	// Processes the codes typed in game (/discord <code>), written by the GameServer into the queue folder.
	void PostLinkNotification(const std::string& strText);
	void ProcessRedeems()
	{
		if (!g_Config.AccountLink || !g_bLinkTables || !EnsureDb())
		{
			return;
		}

		std::vector<RedeemRequest> vReq;
		g_LinkQueue.ReadRequests(vReq);

		for (size_t i = 0; i < vReq.size(); i++)
		{
			const RedeemRequest& r = vReq[i];
			const char* szResult = "error";
			std::string strDiscordId;

			if (r.Code.empty() || r.Account.empty())
			{
				szResult = "invalid";
			}
			else
			{
				std::vector<std::vector<std::string>> rows;
				// look up the code: unused and not expired
				
				int iState = 0;	// 0 missing, 1 valid, 2 expired/used
				if (!g_Database.LookupCode(r.Code, strDiscordId, iState))
				{
					DbFailed("code lookup");
					continue;	// try again later
				}

				if (iState == 0) szResult = "invalid";
				else if (iState == 2) szResult = "expired";
				else
				{
					LinkInfo existing;
					bool bFound = false;
					bool bTaken = false;
					g_Database.GetLink(strDiscordId, existing, bFound);

					if (!g_Database.AccountLinkedToOther(r.Account, strDiscordId, bTaken))
					{
						DbFailed("link check");
						continue;
					}

					if (bTaken)
					{
						szResult = "taken";
					}
					else if (bFound && !g_Config.AllowRelink && existing.Account != r.Account)
					{
						szResult = "taken";
					}
					else
					{
						// main character: the one that typed the command
						if (g_Database.SetLink(strDiscordId, r.Account, r.Character))
						{
							szResult = "ok";
						}
						else
						{
							DbFailed("set link");
							continue;
						}
					}
				}

				g_Database.MarkCodeUsed(r.Code, r.Account, r.Character, szResult);
			}

			g_LinkQueue.WriteResult(r.Code, szResult);
			g_LinkQueue.DeleteRequest(r);

			if (strcmp(szResult, "ok") == 0 && !strDiscordId.empty() && EnsureDb())
			{
				LinkInfo liDone;
				bool bFoundDone = false;
				CharInfo ciDone;
				if (g_Database.GetLink(strDiscordId, liDone, bFoundDone) && bFoundDone && LinkCharacter(liDone, ciDone))
				{
					std::string strDone = T("link_done");
					strDone = Format1(strDone, "name", EscapeMarkdown(ciDone.Name));
					strDone = Format1(strDone, "level", Fmt("%d", ciDone.TotalLevel(true)));
					strDone = Format1(strDone, "resets", ResetsSuffix(ciDone.Resets));
					if (g_Gateway.IsReady()) g_Rest.SendDirectMessage(strDiscordId, JsonMessage(strDone));
				}
			}
			else if (!strDiscordId.empty() && g_Gateway.IsReady())
			{
				const char* szKey = strcmp(szResult, "expired") == 0 ? "link_dm_expired" : (strcmp(szResult, "taken") == 0 ? "link_account_taken" : "link_dm_invalid");
				g_Rest.SendDirectMessage(strDiscordId, JsonMessage(T(szKey)));
			}

			if (strcmp(szResult, "ok") == 0)
			{
				LogC(LOG_GREEN, "[Link] Discord user %s linked to character %s", strDiscordId.c_str(), r.Character.c_str());

				LinkInfo li;
				bool bFound = false;
				CharInfo ci;
				if (g_Database.GetLink(strDiscordId, li, bFound) && bFound && LinkCharacter(li, ci))
				{
					ApplyDiscordProfile(li, ci, true);
				}

				PostLinkNotification(Format1(Format1(T("link_notify_linked"), "user", strDiscordId), "name", EscapeMarkdown(r.Character)));
			}
			else
			{
				LogC(LOG_ORANGE, "[Link] code %s from character %s: %s", r.Code.c_str(), r.Character.c_str(), szResult);
			}
		}
	}

	// Posts an account link/unlink update in the [Notifications] links channel (nothing if not set or disabled).
	void PostLinkNotification(const std::string& strText)
	{
		std::string strChannel = g_Config.NotifyChannelFor("links");

		if (strChannel.empty() || !g_Gateway.IsReady())
		{
			return;
		}

		if (g_Rest.CreateMessage(strChannel, JsonMessage(strText)) / 100 == 2)
		{
			Log("[Link] update posted in channel %s", strChannel.c_str());
		}
	}

	// ------------------------------------------------------------------------------------------
	// interactions

	struct Interaction
	{
		std::string Id;
		std::string Token;
		std::string Name;		// command name or custom_id
		int Type = 0;			// 2 command, 3 component
		std::string UserId;
		std::string UserName;
		std::map<std::string, std::string> Options;
		std::vector<std::string> Values;
		std::string ChannelId;			// channel where the interaction was used
		unsigned long long Permissions = 0;	// member permissions in that channel (member.permissions)
	};

	bool IsAdmin(const Interaction& in)
	{
		return (in.Permissions & 0x8ULL) != 0;	// ADMINISTRATOR
	}

	// Target channel of an admin panel/notification command: option "canal", else the current channel.
	std::string TargetChannel(const Interaction& in)
	{
		std::map<std::string, std::string>::const_iterator it = in.Options.find("canal");
		if (it != in.Options.end() && !it->second.empty())
		{
			return it->second;
		}
		return in.ChannelId;
	}

	void SavePanelSetting(const char* szFeatureKey, bool bEnable, const char* szChannelKey, const std::string& strChannel)
	{
		SaveIniValue(IniPath(), "Features", szFeatureKey, bEnable ? "1" : "0");
		SaveIniValue(IniPath(), "Channels", szChannelKey, strChannel);
	}

	void Reply(const Interaction& in, const std::string& strContent, bool bEphemeral = true)
	{
		std::string j = bEphemeral ? JsonEphemeral(strContent) : JsonMessage(strContent);
		g_Rest.InteractionReply(in.Id, in.Token, "{\"type\":4,\"data\":" + j + "}");
	}

	void ReplyEmbed(const Interaction& in, const std::string& strEmbed)
	{
		g_Rest.InteractionReply(in.Id, in.Token, "{\"type\":4,\"data\":" + JsonEmbedMessage(strEmbed) + "}");
	}

	bool ValidCharName(const std::string& s)
	{
		if (s.empty() || s.size() > 10)
		{
			return false;
		}
		for (size_t i = 0; i < s.size(); i++)
		{
			unsigned char c = (unsigned char)s[i];
			if (c < 0x21 || c == '\'' || c == '"' || c == ';' || c == '\\')
			{
				return false;
			}
		}
		return true;
	}

	std::string SelectMenu(const std::string& strCustomId, const std::vector<CharInfo>& vChars, const std::string& strPlaceholder)
	{
		std::string j = "[{\"type\":1,\"components\":[{\"type\":3,\"custom_id\":" + JsonQuote(strCustomId) + ",\"placeholder\":" + JsonQuote(strPlaceholder) + ",\"options\":[";
		for (size_t i = 0; i < vChars.size() && i < 25; i++)
		{
			if (i) j += ",";
			std::string strDesc = Fmt("Lv %d", vChars[i].TotalLevel(true));
			if (g_Config.ResetsEnabled) strDesc += Fmt(" | %d resets", vChars[i].Resets);
			j += "{\"label\":" + JsonQuote(vChars[i].Name) + ",\"value\":" + JsonQuote(vChars[i].Name) + ",\"description\":" + JsonQuote(strDesc) + "}";
		}
		j += "]}]}]";
		return j;
	}

	void CmdVincular(const Interaction& in)
	{
		if (!g_Config.AccountLink || !g_bLinkTables)
		{
			Reply(in, T("link_disabled"));
			return;
		}
		if (!EnsureDb())
		{
			Reply(in, T("db_error"));
			return;
		}

		LinkInfo li;
		bool bFound = false;
		g_Database.GetLink(in.UserId, li, bFound);

		if (bFound && !g_Config.AllowRelink)
		{
			Reply(in, T("link_noupdate"));
			return;
		}

		std::string strCode;
		bool bSaved = false;
		for (int i = 0; i < 5 && !bSaved; i++)
		{
			strCode = GenerateCode(g_Config.CodeLength);
			bSaved = g_Database.SaveCode(strCode, in.UserId, g_Config.CodeExpireMinutes);
		}

		if (!bSaved)
		{
			DbFailed("save code");
			Reply(in, T("db_error"));
			return;
		}

		std::string strText = T("link_code");
		strText = Format1(strText, "code", strCode);
		strText = Format1(strText, "command", g_Config.GameCommand);
		strText = Format1(strText, "minutes", Fmt("%d", g_Config.CodeExpireMinutes));

		if (bFound)
		{
			CharInfo ci;
			std::string strName = LinkCharacter(li, ci) ? ci.Name : std::string("?");
			strText += Format1(T("link_already"), "name", EscapeMarkdown(strName));
		}

		Log("[Link] code issued to Discord user %s (%s)", in.UserId.c_str(), in.UserName.c_str());
		Reply(in, strText);
	}

	void CmdMyAccount(const Interaction& in)
	{
		if (!g_Config.AccountLink || !g_bLinkTables) { Reply(in, T("link_disabled")); return; }
		if (!EnsureDb()) { Reply(in, T("db_error")); return; }

		LinkInfo li;
		bool bFound = false;
		if (!g_Database.GetLink(in.UserId, li, bFound)) { DbFailed("get link"); Reply(in, T("db_error")); return; }
		if (!bFound) { Reply(in, T("link_notlinked")); return; }

		CharInfo ci;
		std::vector<CharInfo> vAll;
		if (!LinkCharacter(li, ci, &vAll)) { Reply(in, T("link_nochars")); return; }

		std::string e = "{\"title\":" + JsonQuote(T("myaccount_title")) + ",\"color\":3447003,\"fields\":[";
		e += Field(T("char_title") == "{name}" ? "Personaje" : "Personaje", EscapeMarkdown(ci.Name), true);
		e += "," + Field(T("char_class"), ClassName(ci.Class), true);
		e += "," + Field(T("char_level"), Fmt("%d", ci.TotalLevel(true)), true);
		if (g_Config.ResetsEnabled)
		{
			e += "," + Field(T("char_resets"), Fmt("%d", ci.Resets), true);
		}
		e += "," + Field(T("char_guild"), ci.Guild.empty() ? T("char_noguild") : EscapeMarkdown(ci.Guild), true);
		e += "," + Field(T("char_state"), ci.Online ? T("char_online") : T("char_offline"), true);
		e += "]}";

		if (vAll.size() > 1)
		{
			std::string strList;
			for (size_t i = 0; i < vAll.size(); i++)
			{
				strList += (vAll[i].Name == ci.Name ? "**" : "") + EscapeMarkdown(vAll[i].Name) + (vAll[i].Name == ci.Name ? "**" : "") +
					Fmt(" (Lv %d", vAll[i].TotalLevel(true)) + (g_Config.ResetsEnabled ? Fmt(", %d resets", vAll[i].Resets) : "") + ")\n";
			}
			e = e.substr(0, e.size() - 2) + "," + Field("Personajes", strList, false) + "]}";
		}

		ReplyEmbed(in, e);
	}

	void CmdChooseMain(const Interaction& in)
	{
		if (!g_Config.AccountLink || !g_bLinkTables) { Reply(in, T("link_disabled")); return; }
		if (!EnsureDb()) { Reply(in, T("db_error")); return; }

		LinkInfo li;
		bool bFound = false;
		g_Database.GetLink(in.UserId, li, bFound);
		if (!bFound) { Reply(in, T("link_notlinked")); return; }

		CharInfo ci;
		std::vector<CharInfo> vAll;
		if (!LinkCharacter(li, ci, &vAll)) { Reply(in, T("link_nochars")); return; }

		std::string j = "{\"type\":4,\"data\":{\"content\":" + JsonQuote(T("link_choose")) + ",\"flags\":64,\"components\":" +
			SelectMenu("mainchar", vAll, "Personaje") + "," + NoMentions() + "}}";
		g_Rest.InteractionReply(in.Id, in.Token, j);
	}

	void OnSelectMain(const Interaction& in)
	{
		if (in.Values.empty() || !EnsureDb())
		{
			Reply(in, T("error"));
			return;
		}

		LinkInfo li;
		bool bFound = false;
		g_Database.GetLink(in.UserId, li, bFound);
		if (!bFound) { Reply(in, T("link_notlinked")); return; }

		std::vector<CharInfo> vAll;
		CharInfo ci;
		if (!LinkCharacter(li, ci, &vAll)) { Reply(in, T("link_nochars")); return; }

		bool bOwn = false;
		for (size_t i = 0; i < vAll.size(); i++)
		{
			if (vAll[i].Name == in.Values[0]) { bOwn = true; ci = vAll[i]; }
		}

		if (!bOwn)
		{
			Reply(in, T("char_badname"));
			return;
		}

		g_Database.SetMainCharacter(in.UserId, ci.Name);
		li.MainCharacter = ci.Name;
		ApplyDiscordProfile(li, ci, true);

		std::string strText = T("link_chosen");
		strText = Format1(strText, "name", EscapeMarkdown(ci.Name));
		strText = Format1(strText, "level", Fmt("%d", ci.TotalLevel(true)));
		strText = Format1(strText, "resets", ResetsSuffix(ci.Resets));
		Log("[Link] Discord user %s chose main character %s", in.UserId.c_str(), ci.Name.c_str());

		// update the message with the menu
		g_Rest.InteractionReply(in.Id, in.Token, "{\"type\":7,\"data\":{\"content\":" + JsonQuote(strText) + ",\"components\":[]," + NoMentions() + "}}");
	}

	void CmdUnlink(const Interaction& in)
	{
		if (!g_Config.AccountLink || !g_bLinkTables) { Reply(in, T("link_disabled")); return; }
		if (!EnsureDb()) { Reply(in, T("db_error")); return; }

		LinkInfo li;
		bool bFound = false;
		g_Database.GetLink(in.UserId, li, bFound);
		if (!bFound) { Reply(in, T("link_notlinked")); return; }

		g_Database.DeleteLink(in.UserId);
		Log("[Link] Discord user %s unlinked", in.UserId.c_str());
		std::string strNotify = T("link_notify_unlinked");
		strNotify = Format1(strNotify, "user", in.UserId);
		strNotify = Format1(strNotify, "name", EscapeMarkdown(li.MainCharacter));
		PostLinkNotification(strNotify);
		Reply(in, T("link_removed"));
	}

	// Sets a permanent panel channel (/estado, /top, /eventos) and publishes/updates the panel now.
	void CmdPanel(const Interaction& in, const std::string& strPanel)
	{
		std::string strTarget = TargetChannel(in);

		if (strTarget.empty())
		{
			Reply(in, T("panel_failed"));
			return;
		}

		bool bOk = false;
		std::string strLabel;

		if (strPanel == "status")
		{
			if (g_Config.StatusChannelId != strTarget)
			{
				StateSet("StatusMessageId", "");
			}
			g_Config.StatusEmbed = true;
			g_Config.StatusChannelId = strTarget;
			SavePanelSetting("StatusEmbed", true, "Status", strTarget);
			RefreshOnline();
			bOk = UpdateStatusEmbed();
			strLabel = T("panel_status");
		}
		else if (strPanel == "ranking")
		{
			if (g_Config.RankingChannelId != strTarget)
			{
				StateSet("RankingMessageId", "");
			}
			g_Config.RankingMessage = true;
			g_Config.RankingChannelId = strTarget;
			SavePanelSetting("RankingMessage", true, "Rankings", strTarget);
			bOk = UpdateRankingMessage();
			strLabel = T("panel_ranking");
		}
		else
		{
			if (g_Config.EventsPanelChannelId != strTarget)
			{
				StateSet("EventsPanelMessageId", "");
			}
			g_Config.EventsPanel = true;
			g_Config.EventsPanelChannelId = strTarget;
			SavePanelSetting("EventsPanel", true, "EventsPanel", strTarget);
			bOk = UpdateEventsPanel();
			strLabel = T("panel_events");
		}

		Log("[Panel] %s panel set to channel %s by %s (%s)%s", strPanel.c_str(), strTarget.c_str(), in.UserName.c_str(), in.UserId.c_str(),
			bOk ? "" : " - could not publish");

		std::string strText = bOk ? T("panel_set") : T("panel_failed");
		strText = Format1(strText, "panel", strLabel);
		strText = Format1(strText, "channel", strTarget);
		Reply(in, strText);
	}

	void CmdNotifyChannel(const Interaction& in)
	{
		std::string strType = in.Options.count("tipo") ? in.Options.find("tipo")->second : "";

		if (strType != "links" && strType != "events" && strType != "bosses" && strType != "announcements")
		{
			Reply(in, T("error"));
			return;
		}

		bool bActive = !(in.Options.count("activo") && in.Options.find("activo")->second == "false");
		std::string strTarget = TargetChannel(in);
		std::string strValue = bActive ? strTarget : (strTarget + "|0");

		SaveIniValue(IniPath(), "Notifications", strType.c_str(), strValue);

		NotifyChannel nc;
		nc.ChannelId = strTarget;
		nc.Enable = bActive && !strTarget.empty();
		g_Config.Notify[strType] = nc;

		if (strType == "links" && !g_Config.LogChannelId.empty())
		{
			// older versions posted link updates to [Channels] Logs; the links notification channel is used now
			Log("[Notify] [Channels] Logs is no longer used for link updates, the links notification channel is used instead");
		}

		Log("[Notify] %s -> channel %s (%s) by %s (%s)", strType.c_str(), strTarget.c_str(), bActive ? "enabled" : "disabled",
			in.UserName.c_str(), in.UserId.c_str());

		std::string strText = bActive ? T("notify_channel_set") : T("notify_channel_off");
		strText = Format1(strText, "type", strType);
		strText = Format1(strText, "channel", strTarget);
		Reply(in, strText);
	}

	void HandleInteraction(const std::string& strRaw)
	{
		Json msg;
		if (!Json::Parse(strRaw, msg))
		{
			return;
		}

		const Json& d = msg["d"];
		Interaction in;
		in.Id = d["id"].AsString();
		in.Token = d["token"].AsString();
		in.Type = (int)d["type"].AsInt64();

		const Json& user = d["member"]["user"].IsNull() ? d["user"] : d["member"]["user"];
		in.UserId = user["id"].AsString();
		in.UserName = user["username"].AsString();
		in.ChannelId = d["channel_id"].AsString();
		in.Permissions = _strtoui64(d["member"]["permissions"].AsString("0").c_str(), NULL, 10);

		if (in.Type == 1)	// ping
		{
			g_Rest.InteractionReply(in.Id, in.Token, "{\"type\":1}");
			return;
		}

		if (in.Type == 3)
		{
			in.Name = d["data"]["custom_id"].AsString();
			for (size_t i = 0; i < d["data"]["values"].Size(); i++)
			{
				in.Values.push_back(d["data"]["values"][i].AsString());
			}

			if (in.Name == "mainchar")
			{
				OnSelectMain(in);
			}
			return;
		}

		if (in.Type != 2)
		{
			return;
		}

		in.Name = d["data"]["name"].AsString();
		for (size_t i = 0; i < d["data"]["options"].Size(); i++)
		{
			in.Options[d["data"]["options"][i]["name"].AsString()] = d["data"]["options"][i]["value"].AsString();
		}

		if (g_Config.LogCommands)
		{
			LogC(LOG_BLUE, "[Command] /%s by %s (%s)", in.Name.c_str(), in.UserName.c_str(), in.UserId.c_str());
		}

		if (!g_Config.Commands)
		{
			Reply(in, T("cmd_disabled"));
			return;
		}

		bool bAdminCommand = in.Name == "online" || in.Name == "estado" || in.Name == "top" || in.Name == "eventos" || in.Name == "canal";

		if (bAdminCommand && !IsAdmin(in))
		{
			LogC(LOG_ORANGE, "[Command] /%s denied: %s (%s) is not an administrator", in.Name.c_str(), in.UserName.c_str(), in.UserId.c_str());
			Reply(in, T("cmd_admin_only"));
			return;
		}

		if (in.Name == "online")
		{
			if (!EnsureDb()) { Reply(in, T("db_error")); return; }
			int iCount = 0;
			if (!g_Database.OnlineCount(iCount)) { DbFailed("online"); Reply(in, T("db_error")); return; }
			std::string t = Format1(T("online"), "online", Fmt("%d", iCount));
			Reply(in, Format1(t, "server", Srv()));
		}
		else if (in.Name == "estado")
		{
			CmdPanel(in, "status");
		}
		else if (in.Name == "top")
		{
			CmdPanel(in, "ranking");
		}
		else if (in.Name == "personaje")
		{
			std::string strName = Trim(in.Options["nombre"]);
			if (!ValidCharName(strName)) { Reply(in, T("char_badname")); return; }
			if (!EnsureDb()) { Reply(in, T("db_error")); return; }
			CharInfo ci;
			bool bFound = false;
			if (!g_Database.Character(strName, ci, bFound)) { DbFailed("character"); Reply(in, T("db_error")); return; }
			if (!bFound) { Reply(in, Format1(T("char_notfound"), "name", EscapeMarkdown(strName)), false); return; }

			std::string e = "{\"title\":" + JsonQuote(ci.Name) + ",\"color\":10181046,\"fields\":[" +
				Field(T("char_class"), ClassName(ci.Class), true) + "," +
				Field(T("char_level"), Fmt("%d", ci.TotalLevel(true)), true);
			if (g_Config.ResetsEnabled)
			{
				e += "," + Field(T("char_resets"), Fmt("%d", ci.Resets), true);
				e += "," + Field(T("char_grandresets"), Fmt("%d", ci.GrandResets), true);
			}
			e += "," + Field(T("char_guild"), ci.Guild.empty() ? T("char_noguild") : EscapeMarkdown(ci.Guild), true);
			e += "," + Field(T("char_state"), ci.Online ? T("char_online") : T("char_offline"), true) + "]}";
			ReplyEmbed(in, e);
		}
		else if (in.Name == "eventos")
		{
			CmdPanel(in, "events");
		}
		else if (in.Name == "canal")
		{
			CmdNotifyChannel(in);
		}
		else if (in.Name == "vincular")
		{
			CmdVincular(in);
		}
		else if (in.Name == "micuenta")
		{
			CmdMyAccount(in);
		}
		else if (in.Name == "personaje-principal")
		{
			CmdChooseMain(in);
		}
		else if (in.Name == "desvincular")
		{
			CmdUnlink(in);
		}
		else
		{
			Reply(in, T("error"));
		}
	}

	// ------------------------------------------------------------------------------------------
	// notifications

	void CheckEventAnnouncements()
	{
		if (!g_Config.EventAnnouncements || !g_Gateway.IsReady())
		{
			g_tLastEventCheck = time(NULL);
			return;
		}

		time_t tNow = time(NULL);
		std::string strChannel = g_Config.NotifyChannelFor("events");

		if (strChannel.empty())
		{
			g_tLastEventCheck = tNow;
			return;
		}

		if (g_tLastEventCheck == 0)
		{
			g_tLastEventCheck = tNow;
		}

		// events whose start is within the next AnnounceMinutes: announce once
		std::vector<UpcomingEvent> vStarts;
		g_Events.StartsBetween(tNow - 1, tNow + (time_t)g_Config.AnnounceMinutesBefore * 60, vStarts);

		for (size_t i = 0; i < vStarts.size(); i++)
		{
			if (!vStarts[i].Announce)
			{
				continue;
			}

			std::string strKey = vStarts[i].Name + "|" + Fmt("%lld", (long long)vStarts[i].Start);
			if (g_Announced.count(strKey))
			{
				continue;
			}
			g_Announced[strKey] = "1";

			int iMin = MinutesUntil(vStarts[i].Start, tNow);
			if (iMin <= 0)
			{
				continue;
			}

			std::string strText = T("event_announce");
			strText = Format1(strText, "event", EscapeMarkdown(vStarts[i].Name));
			strText = Format1(strText, "minutes", Fmt("%d", iMin));
			strText = Format1(strText, "time", EventTimeText(vStarts[i].Start, tNow));
			g_Rest.CreateMessage(strChannel, JsonMessage(strText));
			Log("[Events] announced %s (%d min)", vStarts[i].Name.c_str(), iMin);
		}

		// forget old keys
		if (g_Announced.size() > 500)
		{
			g_Announced.clear();
		}

		g_tLastEventCheck = tNow;
	}

	void CheckLogNotifications()
	{
		if (!g_Config.LogNotifications)
		{
			return;
		}

		std::vector<LogMatch> vMatches;
		g_LogWatcher.Poll(vMatches);

		for (size_t i = 0; i < vMatches.size(); i++)
		{
			std::string strChannel = g_Config.NotifyChannelFor(vMatches[i].Type);
			Log("[Notify:%s] %s: %s", vMatches[i].Type.c_str(), vMatches[i].Server.c_str(), vMatches[i].Text.c_str());

			if (!strChannel.empty() && g_Gateway.IsReady())
			{
				g_Rest.CreateMessage(strChannel, JsonMessage(vMatches[i].Message));
			}
		}
	}

	void UpdateWindowStatus()
	{
		BotWindowSetStatus(Utf8ToAnsi(g_Gateway.StateText()), g_iOnline < 0 ? 0 : g_iOnline,
			g_Database.IsConnected() ? "Connected" : "Disconnected", g_iLinked, g_Gateway.IsReady());
	}
}

void Bot::Start()
{
	m_bStop = false;
	std::thread(&Bot::ThreadMain, this).detach();
}

void Bot::Stop()
{
	m_bStop = true;
	Sleep(300);
}

void Bot::RequestReload() { m_bReload = true; }
void Bot::RequestReconnect() { g_Gateway.RequestReconnect(); }

static void LoadAll(bool bFirst)
{
	bool bIni = LoadConfig(IniPath());
	LogInit(g_Config.LogToFile);

	if (!bIni && bFirst)
	{
		LogC(LOG_RED, "[Config] %s not found, using defaults", IniPath().c_str());
	}

	std::string strTexts = ResolvePath(g_Config.TextsFile);
	if (!LoadTexts(strTexts))
	{
		LogC(LOG_ORANGE, "[Config] texts file %s not found, using the built-in Spanish texts", strTexts.c_str());
	}

	if (!LoadNotifications(NotificationsPath()) && g_Config.LogNotifications)
	{
		LogC(LOG_ORANGE, "[Config] %s not found, log notifications are off", NotificationsPath().c_str());
	}

	Log("[Config] server '%s', guild %s, %d servers to check, %d event files, %d log folders, %d log rules",
		g_Config.ServerName.c_str(), g_Config.GuildId.empty() ? "(none)" : g_Config.GuildId.c_str(),
		(int)g_Config.Servers.size(), (int)g_Config.Events.size(), (int)g_Config.LogFolders.size(), (int)g_Config.LogRules.size());
	Log("[Config] token: %s, database: %s / %s", g_Config.Token.empty() ? "NOT SET" : "set (hidden)",
		g_Config.DbServer.c_str(), g_Config.DbDatabase.c_str());
}

void Bot::ThreadMain()
{
	g_ullStarted = GetTickCount64();

	WSADATA wsa;
	WSAStartup(MAKEWORD(2, 2), &wsa);

	LoadAll(true);

	if (g_Config.AccountLink)
	{
		if (g_LinkQueue.EnsureFolders())
		{
			Log("[Link] queue folder %s", g_Config.QueuePath.c_str());
		}
		else
		{
			LogC(LOG_RED, "[Link] cannot create the queue folder %s", g_Config.QueuePath.c_str());
		}
	}

	EnsureDb();
	g_LogWatcher.Start();

	if (g_Config.Token.empty())
	{
		LogC(LOG_RED, "[Discord] Token is empty in DiscordBot.ini. Put the bot token there and use Options -> Reload configuration.");
	}
	else
	{
		g_Gateway.Start(g_Config.Token);
		g_bGatewayStarted = true;
	}

	ULONGLONG ullPresence = 0, ullStatus = 0, ullRanking = 0, ullEventsPanel = 0, ullNick = 0, ullEvents = 0, ullLogs = 0, ullLinks = 0, ullDb = 0, ullWindow = 0, ullClean = 0;

	while (!m_bStop)
	{
		ULONGLONG ullNow = GetTickCount64();

		if (m_bReload)
		{
			m_bReload = false;
			LogC(LOG_ORANGE, "[Config] reloading configuration");
			std::string strOldToken = g_Config.Token;
			LoadAll(false);
			g_Database.Disconnect();
			g_bDbOk = false;
			g_bCommandsRegistered = false;
			g_LogWatcher.Start();

			if (!g_bGatewayStarted && !g_Config.Token.empty())
			{
				g_Gateway.Start(g_Config.Token);
				g_bGatewayStarted = true;
			}
			else if (g_bGatewayStarted && strOldToken != g_Config.Token)
			{
				LogC(LOG_ORANGE, "[Config] the token changed: restart the DiscordBot to use the new token");
			}
			ullStatus = ullPresence = ullNick = 0;
		}

		GatewayEvent ev;
		while (g_Gateway.Pop(ev))
		{
			switch (ev.Kind)
			{
				case GwReady:
				case GwResumed:
					LogC(LOG_GREEN, "[Discord] %s", ev.Info.c_str());
					RegisterCommands();
					ullPresence = ullStatus = ullNick = 0;
					break;
				case GwDisconnected:
					LogC(LOG_ORANGE, "[Discord] disconnected, %s", ev.Info.c_str());
					break;
				case GwFatal:
					LogC(LOG_RED, "[Discord] %s", ev.Info.c_str());
					break;
				case GwDispatch:
					if (ev.Name == "INTERACTION_CREATE")
					{
						HandleInteraction(ev.Data);
					}
					break;
			}
		}

		if (ullNow - ullDb >= 5000)
		{
			ullDb = ullNow;
			if (!g_Database.IsConnected())
			{
				EnsureDb();
			}
		}

		if (ullNow - ullPresence >= (ULONGLONG)g_Config.PresenceSeconds * 1000 || ullPresence == 0)
		{
			ullPresence = ullNow;
			RefreshOnline();
			UpdatePresence();
		}

		if (ullNow - ullStatus >= (ULONGLONG)g_Config.StatusSeconds * 1000 || ullStatus == 0)
		{
			ullStatus = ullNow;
			RefreshOnline();
			UpdateStatusEmbed();
		}

		if (ullNow - ullRanking >= (ULONGLONG)g_Config.RankingSeconds * 1000 || ullRanking == 0)
		{
			ullRanking = ullNow;
			UpdateRankingMessage();
		}

		if (ullNow - ullEventsPanel >= (ULONGLONG)g_Config.StatusSeconds * 1000 || ullEventsPanel == 0)
		{
			ullEventsPanel = ullNow;
			UpdateEventsPanel();
		}

		if (ullNow - ullNick >= (ULONGLONG)g_Config.NicknameSeconds * 1000 || ullNick == 0)
		{
			ullNick = ullNow;
			RefreshLinks();
		}

		if (ullNow - ullLinks >= (ULONGLONG)g_Config.LinkCheckSeconds * 1000)
		{
			ullLinks = ullNow;
			ProcessRedeems();
		}

		if (ullNow - ullEvents >= (ULONGLONG)g_Config.EventCheckSeconds * 1000)
		{
			ullEvents = ullNow;
			CheckEventAnnouncements();
		}

		if (ullNow - ullLogs >= (ULONGLONG)g_Config.LogCheckSeconds * 1000)
		{
			ullLogs = ullNow;
			CheckLogNotifications();
		}

		if (ullNow - ullClean >= 300000)
		{
			ullClean = ullNow;
			if (g_Config.AccountLink)
			{
				g_LinkQueue.CleanResults();
				if (g_bLinkTables && g_Database.IsConnected()) g_Database.DeleteExpiredCodes();
			}
		}

		if (ullNow - ullWindow >= 1000)
		{
			ullWindow = ullNow;
			if (g_bLinkTables && g_Database.IsConnected())
			{
				int n = 0;
				if (g_Database.LinkCount(n)) g_iLinked = n;
			}
			UpdateWindowStatus();
		}

		Sleep(100);
	}

	if (g_bGatewayStarted)
	{
		g_Gateway.Stop();
	}

	g_Database.Disconnect();
	Log("[DiscordBot] stopped");
}
