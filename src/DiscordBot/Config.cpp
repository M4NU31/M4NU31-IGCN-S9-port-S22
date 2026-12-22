// Config.cpp: DiscordBot.ini, the texts file and DiscordBot_notifications.ini.
#include "Config.h"
#include "Log.h"
#include "Util.h"

#include <windows.h>

BotConfig g_Config;

static std::string ReadString(const char* szSection, const char* szKey, const std::string& strDefault, const std::string& strPath)
{
	char szValue[1024] = {};
	GetPrivateProfileStringA(szSection, szKey, strDefault.c_str(), szValue, sizeof(szValue), strPath.c_str());
	return Trim(ToUtf8(szValue));
}

static int ReadInt(const char* szSection, const char* szKey, int iDefault, const std::string& strPath)
{
	return (int)GetPrivateProfileIntA(szSection, szKey, iDefault, strPath.c_str());
}

static bool ReadBool(const char* szSection, const char* szKey, bool bDefault, const std::string& strPath)
{
	return GetPrivateProfileIntA(szSection, szKey, bDefault ? 1 : 0, strPath.c_str()) != 0;
}

static int Clamp(int iValue, int iMin, int iMax)
{
	return iValue < iMin ? iMin : (iValue > iMax ? iMax : iValue);
}

static std::string ReadId(const char* szSection, const char* szKey, const std::string& strPath)
{
	std::string strId = ReadString(szSection, szKey, "", strPath);

	if (!strId.empty() && !IsSnowflake(strId))
	{
		LogC(LOG_ORANGE, "[Config] [%s] %s = '%s' is not a Discord ID, ignored", szSection, szKey, strId.c_str());
		return std::string();
	}

	return strId;
}

// "Name=host:port"
static bool ParseServer(const std::string& strValue, ServerCheck& out)
{
	std::string strRest = strValue;
	size_t iEq = strValue.find('=');

	if (iEq != std::string::npos)
	{
		out.Name = Trim(strValue.substr(0, iEq));
		strRest = Trim(strValue.substr(iEq + 1));
	}

	size_t iColon = strRest.rfind(':');

	if (iColon == std::string::npos)
	{
		return false;
	}

	out.Host = Trim(strRest.substr(0, iColon));
	out.Port = atoi(strRest.substr(iColon + 1).c_str());

	if (out.Name.empty())
	{
		out.Name = out.Host;
	}

	return !out.Host.empty() && out.Port > 0 && out.Port < 65536;
}

std::string BotConfig::NotifyChannelFor(const std::string& strType) const
{
	std::map<std::string, NotifyChannel>::const_iterator it = Notify.find(ToLower(strType));

	if (it != Notify.end() && it->second.Enable && !it->second.ChannelId.empty())
	{
		return it->second.ChannelId;
	}

	return std::string();
}

bool LoadConfig(const std::string& strIniPath)
{
	bool bExists = FileExists(strIniPath);
	BotConfig& c = g_Config;

	c.Token = ReadString("Discord", "Token", "", strIniPath);
	c.ApplicationId = ReadId("Discord", "ApplicationId", strIniPath);
	c.GuildId = ReadId("Discord", "GuildId", strIniPath);

	if (c.Token.find("YOUR_") != std::string::npos || c.Token.find("TOKEN_HERE") != std::string::npos)
	{
		c.Token.clear();
	}

	LogMaskSecret(c.Token);

	c.ServerName = ReadString("Server", "Name", "MU Online", strIniPath);
	c.IGCDataPath = ResolvePath(ReadString("Server", "IGCDataPath", "..\\IGCData", strIniPath));
	c.TextsFile = ReadString("Server", "TextsFile", "DiscordBot_texts_es.ini", strIniPath);

	c.DbDriver = ReadString("Database", "Driver", "ODBC Driver 17 for SQL Server", strIniPath);
	c.DbServer = ReadString("Database", "Server", "localhost", strIniPath);
	c.DbDatabase = ReadString("Database", "Database", "MuOnline", strIniPath);
	c.DbUser = ReadString("Database", "User", "", strIniPath);
	c.DbPassword = ReadString("Database", "Password", "", strIniPath);
	c.DbTrusted = ReadBool("Database", "TrustedConnection", c.DbUser.empty(), strIniPath);

	if (c.DbPassword.find("YOUR_") != std::string::npos)
	{
		c.DbPassword.clear();
	}

	LogMaskSecret(c.DbPassword);

	c.StatusChannelId = ReadId("Channels", "Status", strIniPath);
	c.RankingChannelId = ReadId("Channels", "Rankings", strIniPath);
	c.LogChannelId = ReadId("Channels", "Logs", strIniPath);
	c.EventsPanelChannelId = ReadId("Channels", "EventsPanel", strIniPath);
	c.StatusMessageId = ReadId("Panels", "StatusMessageId", strIniPath);
	c.StatusMessageChannelId = ReadId("Panels", "StatusMessageChannelId", strIniPath);
	c.RankingMessageId = ReadId("Panels", "RankingMessageId", strIniPath);
	c.RankingMessageChannelId = ReadId("Panels", "RankingMessageChannelId", strIniPath);
	c.EventsPanelMessageId = ReadId("Panels", "EventsPanelMessageId", strIniPath);
	c.EventsPanelMessageChannelId = ReadId("Panels", "EventsPanelMessageChannelId", strIniPath);

	c.Presence = ReadBool("Features", "Presence", true, strIniPath);
	c.StatusEmbed = ReadBool("Features", "StatusEmbed", true, strIniPath);
	c.Commands = ReadBool("Features", "Commands", true, strIniPath);
	c.EventAnnouncements = ReadBool("Features", "EventAnnouncements", true, strIniPath);
	c.RankingMessage = ReadBool("Features", "RankingMessage", false, strIniPath);
	c.LogNotifications = ReadBool("Features", "LogNotifications", true, strIniPath);
	c.AccountLink = ReadBool("Features", "AccountLink", true, strIniPath);
	c.NicknameSync = ReadBool("Features", "NicknameSync", true, strIniPath);
	c.LinkedRole = ReadBool("Features", "LinkedRole", false, strIniPath);
	c.ResetsEnabled = ReadBool("Features", "ResetsEnabled", true, strIniPath);
	c.EventsPanel = ReadBool("Features", "EventsPanel", false, strIniPath);

	c.PresenceSeconds = Clamp(ReadInt("Intervals", "PresenceSeconds", 60, strIniPath), 15, 3600);
	c.StatusSeconds = Clamp(ReadInt("Intervals", "StatusSeconds", 120, strIniPath), 30, 86400);
	c.RankingSeconds = Clamp(ReadInt("Intervals", "RankingSeconds", 600, strIniPath), 60, 86400);
	c.NicknameSeconds = Clamp(ReadInt("Intervals", "NicknameSeconds", 300, strIniPath), 60, 86400);
	c.EventCheckSeconds = Clamp(ReadInt("Intervals", "EventCheckSeconds", 30, strIniPath), 10, 600);
	c.LogCheckSeconds = Clamp(ReadInt("Intervals", "LogCheckSeconds", 5, strIniPath), 1, 600);
	c.LinkCheckSeconds = Clamp(ReadInt("Intervals", "LinkCheckSeconds", 5, strIniPath), 1, 600);
	c.ServerCheckTimeoutMs = Clamp(ReadInt("Intervals", "ServerCheckTimeoutMs", 1500, strIniPath), 200, 10000);
	c.ReconnectMinSeconds = Clamp(ReadInt("Intervals", "ReconnectMinSeconds", 5, strIniPath), 1, 600);
	c.ReconnectMaxSeconds = Clamp(ReadInt("Intervals", "ReconnectMaxSeconds", 300, strIniPath), c.ReconnectMinSeconds, 3600);

	c.PresenceType = Clamp(ReadInt("Presence", "Type", 3, strIniPath), 0, 5);
	c.PresenceText = ReadString("Presence", "Text", "", strIniPath);

	c.Servers.clear();
	for (int i = 1; i <= 32; i++)
	{
		std::string strValue = ReadString("Status", Fmt("Server%d", i).c_str(), "", strIniPath);

		if (strValue.empty())
		{
			continue;
		}

		ServerCheck sc;
		if (ParseServer(strValue, sc))
		{
			c.Servers.push_back(sc);
		}
		else
		{
			LogC(LOG_ORANGE, "[Config] [Status] Server%d = '%s' is not Name=host:port, ignored", i, strValue.c_str());
		}
	}

	c.TopCount = Clamp(ReadInt("Top", "Count", 10, strIniPath), 1, 25);
	c.TopSort = ToLower(ReadString("Top", "Sort", "level", strIniPath));
	c.TopAddMasterLevel = ReadBool("Top", "AddMasterLevel", true, strIniPath);

	c.AnnounceMinutesBefore = Clamp(ReadInt("Events", "AnnounceMinutesBefore", 10, strIniPath), 1, 1440);
	c.UpcomingCount = Clamp(ReadInt("Events", "UpcomingCount", 8, strIniPath), 1, 20);
	c.Events.clear();
	for (int i = 1; i <= 64; i++)
	{
		// EventN = Name|file|DayOfWeekBase|Announce(0/1)
		std::string strValue = ReadString("Events", Fmt("Event%d", i).c_str(), "", strIniPath);

		if (strValue.empty())
		{
			continue;
		}

		std::vector<std::string> vParts = Split(strValue, '|');
		EventSource es;
		es.Name = Trim(vParts[0]);
		es.File = vParts.size() > 1 ? Trim(vParts[1]) : std::string();
		es.DayOfWeekBase = vParts.size() > 2 ? atoi(Trim(vParts[2]).c_str()) : 1;
		es.Announce = vParts.size() > 3 ? atoi(Trim(vParts[3]).c_str()) != 0 : true;

		if (es.Name.empty() || es.File.empty())
		{
			LogC(LOG_ORANGE, "[Config] [Events] Event%d = '%s' is not Name|file, ignored", i, strValue.c_str());
			continue;
		}

		c.Events.push_back(es);
	}

	c.CodeLength = Clamp(ReadInt("Link", "CodeLength", 6, strIniPath), 4, 12);
	c.CodeExpireMinutes = Clamp(ReadInt("Link", "CodeExpireMinutes", 10, strIniPath), 1, 1440);
	c.GameCommand = ReadString("Link", "GameCommand", "/discord", strIniPath);
	c.QueuePath = ResolvePath(ReadString("Link", "QueuePath", "linkqueue", strIniPath));
	c.AllowRelink = ReadBool("Link", "AllowRelink", true, strIniPath);

	c.NicknameFormat = ReadString("Nickname", "Format", "", strIniPath);
	c.NicknameFormatNoResets = ReadString("Nickname", "FormatNoResets", "", strIniPath);
	c.LinkedRoleId = ReadId("Nickname", "LinkedRoleId", strIniPath);
	c.NicknameOnlyOnline = ReadBool("Nickname", "OnlyOnline", false, strIniPath);

	c.Notify.clear();
	{
		// all keys of [Notifications]: Type = channel id, or Type = channel id|0 to disable
		char szBuffer[8192] = {};
		GetPrivateProfileSectionA("Notifications", szBuffer, sizeof(szBuffer), strIniPath.c_str());

		for (const char* p = szBuffer; *p; p += strlen(p) + 1)
		{
			std::string strLine = ToUtf8(p);
			size_t iEq = strLine.find('=');

			if (iEq == std::string::npos || strLine[0] == ';')
			{
				continue;
			}

			std::string strType = ToLower(Trim(strLine.substr(0, iEq)));
			std::string strValue = Trim(strLine.substr(iEq + 1));
			NotifyChannel nc;
			nc.Enable = true;

			size_t iBar = strValue.find('|');
			if (iBar != std::string::npos)
			{
				nc.Enable = atoi(Trim(strValue.substr(iBar + 1)).c_str()) != 0;
				strValue = Trim(strValue.substr(0, iBar));
			}

			if (strValue.empty())
			{
				nc.Enable = false;
			}
			else if (!IsSnowflake(strValue))
			{
				LogC(LOG_ORANGE, "[Config] [Notifications] %s = '%s' is not a Discord channel ID, ignored", strType.c_str(), strValue.c_str());
				continue;
			}

			nc.ChannelId = strValue;
			c.Notify[strType] = nc;
		}
	}

	c.LogToFile = ReadBool("Log", "LogToFile", true, strIniPath);
	c.LogCommands = ReadBool("Log", "LogCommands", true, strIniPath);

	return bExists;
}

bool SaveIniValue(const std::string& strIniPath, const char* szSection, const char* szKey, const std::string& strValue)
{
	return WritePrivateProfileStringA(szSection, szKey, strValue.c_str(), strIniPath.c_str()) != FALSE;
}

bool LoadNotifications(const std::string& strPath)
{
	BotConfig& c = g_Config;
	c.LogFolders.clear();
	c.LogRules.clear();

	if (!FileExists(strPath))
	{
		return false;
	}

	for (int i = 1; i <= 32; i++)
	{
		// FolderN = Label|path
		std::string strValue = ReadString("LogFolders", Fmt("Folder%d", i).c_str(), "", strPath);

		if (strValue.empty())
		{
			continue;
		}

		std::vector<std::string> vParts = Split(strValue, '|');
		LogFolder lf;
		lf.Label = Trim(vParts[0]);
		lf.Path = ResolvePath(vParts.size() > 1 ? Trim(vParts[1]) : lf.Label);
		c.LogFolders.push_back(lf);
	}

	for (int i = 1; i <= 128; i++)
	{
		// RuleN = Type|pattern|message|cooldown seconds|server label
		std::string strValue = ReadString("Rules", Fmt("Rule%d", i).c_str(), "", strPath);

		if (strValue.empty() || strValue == "0")
		{
			continue;
		}

		std::vector<std::string> vParts = Split(strValue, '|');

		if (vParts.size() < 2)
		{
			LogC(LOG_ORANGE, "[Config] [Rules] Rule%d = '%s' is not Type|pattern, ignored", i, strValue.c_str());
			continue;
		}

		LogRule r;
		r.Type = ToLower(Trim(vParts[0]));
		r.Pattern = Trim(vParts[1]);
		r.Message = vParts.size() > 2 ? Trim(vParts[2]) : std::string();
		r.CooldownSeconds = vParts.size() > 3 ? atoi(Trim(vParts[3]).c_str()) : 0;
		r.Server = vParts.size() > 4 ? Trim(vParts[4]) : std::string();

		if (r.Pattern.empty())
		{
			continue;
		}

		c.LogRules.push_back(r);
	}

	return true;
}

// ---------------------------------------------------------------------------------------------------
// texts

static std::map<std::string, std::string> g_Texts;

static void DefaultTexts()
{
	g_Texts.clear();
	g_Texts["presence"] = "{online} jugadores online";
	g_Texts["presence_offline"] = "Servidor fuera de linea";

	g_Texts["status_title"] = "Estado de {server}";
	g_Texts["status_online"] = "Jugadores online";
	g_Texts["status_servers"] = "Servidores";
	g_Texts["status_uptime"] = "Bot activo desde hace";
	g_Texts["status_updated"] = "Actualizado";
	g_Texts["status_up"] = "En linea";
	g_Texts["status_down"] = "Fuera de linea";
	g_Texts["status_db_down"] = "Base de datos no disponible";

	g_Texts["online"] = "**{online}** jugadores conectados en {server}.";
	g_Texts["db_error"] = "No se pudo consultar la base de datos. Intentalo de nuevo en unos minutos.";

	g_Texts["top_title"] = "Top {count} de {server}";
	g_Texts["top_by_level"] = "por nivel";
	g_Texts["top_by_resets"] = "por resets";
	g_Texts["top_by_grandresets"] = "por grand resets";
	g_Texts["top_line"] = "**{pos}.** {name} - {class} - Lv {level}";
	g_Texts["top_line_resets"] = " - {resets} resets";
	g_Texts["top_empty"] = "Todavia no hay personajes.";

	g_Texts["char_title"] = "{name}";
	g_Texts["char_class"] = "Clase";
	g_Texts["char_level"] = "Nivel";
	g_Texts["char_resets"] = "Resets";
	g_Texts["char_grandresets"] = "Grand resets";
	g_Texts["char_guild"] = "Clan";
	g_Texts["char_noguild"] = "Sin clan";
	g_Texts["char_state"] = "Estado";
	g_Texts["char_online"] = "Online";
	g_Texts["char_offline"] = "Offline";
	g_Texts["char_notfound"] = "No existe el personaje **{name}**.";
	g_Texts["char_badname"] = "Nombre de personaje no valido.";

	g_Texts["events_title"] = "Proximos eventos de {server}";
	g_Texts["events_line"] = "**{event}** - {time} (en {minutes} min)";
	g_Texts["events_none"] = "No hay eventos programados.";
	g_Texts["event_announce"] = "**{event}** empieza en {minutes} minutos ({time}).";
	g_Texts["today"] = "hoy";
	g_Texts["tomorrow"] = "manana";

	g_Texts["link_disabled"] = "La vinculacion de cuentas esta desactivada.";
	g_Texts["link_code"] = "Tu codigo de vinculacion es **{code}**. Escribelo en el juego con tu personaje: `{command} {code}`.\nEl codigo vence en {minutes} minutos y solo sirve una vez. Nunca compartas tu contrasena.";
	g_Texts["link_already"] = "\n\nYa tienes una cuenta vinculada ({name}). Si usas este codigo, la vinculacion pasara a la cuenta que escriba el comando en el juego.";
	g_Texts["link_noupdate"] = "Ya tienes una cuenta vinculada. Para cambiarla pide a un administrador que la desvincule.";
	g_Texts["link_done"] = "Cuenta vinculada: **{name}** (Lv {level}{resets}).";
	g_Texts["link_done_resets"] = ", {resets} resets";
	g_Texts["link_notlinked"] = "No tienes ninguna cuenta vinculada. Usa /vincular.";
	g_Texts["link_removed"] = "Tu cuenta fue desvinculada.";
	g_Texts["link_dm_expired"] = "El codigo de vinculacion vencio o ya fue usado. Pide otro con /vincular.";
	g_Texts["link_dm_invalid"] = "El codigo de vinculacion no es valido. Pide otro con /vincular.";
	g_Texts["link_account_taken"] = "Esa cuenta del juego ya esta vinculada a otro usuario de Discord.";
	g_Texts["link_choose"] = "Elige el personaje principal que se mostrara en tu apodo:";
	g_Texts["link_chosen"] = "Personaje principal: **{name}** (Lv {level}{resets}).";
	g_Texts["link_nochars"] = "La cuenta vinculada no tiene personajes.";
	g_Texts["myaccount_title"] = "Tu cuenta vinculada";

	g_Texts["nick_format"] = "{name} | Lv {level} | R {resets}";
	g_Texts["nick_format_noresets"] = "{name} | Lv {level}";

	g_Texts["notify_log"] = "{server}: {text}";

	g_Texts["cmd_disabled"] = "Este comando esta desactivado.";
	g_Texts["cmd_admin_only"] = "Este comando es solo para administradores.";
	g_Texts["panel_status"] = "estado";
	g_Texts["panel_ranking"] = "ranking";
	g_Texts["panel_events"] = "proximos eventos";
	g_Texts["panel_set"] = "Listo: el panel de {panel} queda publicado en <#{channel}> y se actualiza solo. El canal quedo guardado en DiscordBot.ini.";
	g_Texts["panel_failed"] = "No se pudo publicar el panel de {panel} en <#{channel}>. Revisa que el bot pueda ver el canal y enviar mensajes y embeds.";
	g_Texts["notify_channel_set"] = "Listo: las notificaciones de tipo {type} se publicaran en <#{channel}>. Quedo guardado en DiscordBot.ini.";
	g_Texts["notify_channel_off"] = "Las notificaciones de tipo {type} quedaron desactivadas.";
	g_Texts["link_notify_linked"] = "Cuenta vinculada: <@{user}> -> {name}";
	g_Texts["link_notify_unlinked"] = "Cuenta desvinculada: <@{user}> ({name})";
	g_Texts["error"] = "Ocurrio un error. Intentalo de nuevo.";

	g_Texts["class_0"] = "Dark Wizard";
	g_Texts["class_1"] = "Dark Knight";
	g_Texts["class_2"] = "Fairy Elf";
	g_Texts["class_3"] = "Magic Gladiator";
	g_Texts["class_4"] = "Dark Lord";
	g_Texts["class_5"] = "Summoner";
	g_Texts["class_6"] = "Rage Fighter";
	g_Texts["class_7"] = "Grow Lancer";
	g_Texts["class_8"] = "Rune Wizard";
	g_Texts["class_9"] = "Slayer";
	g_Texts["class_10"] = "Gun Crusher";
	g_Texts["class_11"] = "Light Wizard";
	g_Texts["class_12"] = "Lemuria Mage";
	g_Texts["class_13"] = "Illusion Knight";
	g_Texts["class_14"] = "Alchemist";
	g_Texts["class_15"] = "Crusader";
}

bool LoadTexts(const std::string& strPath)
{
	DefaultTexts();

	std::string strData;
	if (!ReadWholeFile(strPath, strData))
	{
		return false;
	}

	strData = ToUtf8(strData);
	std::vector<std::string> vLines = Split(ReplaceAll(strData, "\r\n", "\n"), '\n');

	for (size_t i = 0; i < vLines.size(); i++)
	{
		std::string strLine = Trim(vLines[i]);

		if (strLine.empty() || strLine[0] == ';' || strLine[0] == '#' || strLine[0] == '[')
		{
			continue;
		}

		size_t iEq = strLine.find('=');
		if (iEq == std::string::npos)
		{
			continue;
		}

		std::string strValue = Trim(strLine.substr(iEq + 1));

		// \n in the file = line break
		strValue = ReplaceAll(strValue, "\\n", "\n");
		g_Texts[Trim(strLine.substr(0, iEq))] = strValue;
	}

	return true;
}

std::string T(const char* szKey)
{
	std::map<std::string, std::string>::const_iterator it = g_Texts.find(szKey);
	return it != g_Texts.end() ? it->second : std::string(szKey);
}
