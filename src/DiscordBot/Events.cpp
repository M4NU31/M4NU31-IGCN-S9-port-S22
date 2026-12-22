// Events.cpp: upcoming events from the schedule of the IGCN event files.
// Most event files use <Schedule><Start Year Month Day DayOfWeek Hour Minute Second/></Schedule> with -1 = any,
// DayOfWeek 1 = Sunday .. 7 = Saturday. InvasionManager.xml lists <Invasion Name><Start DayOfWeek Hour Minute/></Invasion>
// with DayOfWeek 0 = Sunday .. 6 = Saturday. The root element Enable="0" disables the event.
#include "Events.h"
#include "Config.h"
#include "Log.h"
#include "Util.h"

#include "pugixml.hpp"

#include <algorithm>

Events g_Events;

struct ScheduleEntry
{
	int Year, Month, Day, DayOfWeek, Hour, Minute, Second;
};

struct LoadedEvent
{
	std::string Name;
	bool Announce;
	std::vector<ScheduleEntry> Entries;
};

static std::string EventPath(const std::string& strFile)
{
	bool bAbsolute = (strFile.size() > 1 && strFile[1] == ':') || strFile[0] == '\\';
	return bAbsolute ? strFile : g_Config.IGCDataPath + "\\" + strFile;
}

static void LoadFile(const EventSource& src, std::vector<LoadedEvent>& out)
{
	std::string strPath = EventPath(src.File);
	pugi::xml_document doc;
	pugi::xml_parse_result res = doc.load_file(strPath.c_str());

	if (!res)
	{
		static std::vector<std::string> vWarned;
		if (std::find(vWarned.begin(), vWarned.end(), strPath) == vWarned.end())
		{
			vWarned.push_back(strPath);
			LogC(LOG_ORANGE, "[Events] %s: %s", strPath.c_str(), res.description());
		}
		return;
	}

	pugi::xml_node root = doc.first_child();
	while (root && root.type() != pugi::node_element)
	{
		root = root.next_sibling();
	}

	if (!root)
	{
		return;
	}

	if (root.attribute("Enable") && root.attribute("Enable").as_int(1) == 0)
	{
		return;
	}

	// InvasionManager: one event per <Invasion>
	bool bInvasion = false;
	for (pugi::xml_node inv = root.child("Invasion"); inv; inv = inv.next_sibling("Invasion"))
	{
		bInvasion = true;
		LoadedEvent ev;
		ev.Name = inv.attribute("Name") ? inv.attribute("Name").as_string() : src.Name.c_str();
		ev.Announce = src.Announce;

		for (pugi::xml_node st = inv.child("Start"); st; st = st.next_sibling("Start"))
		{
			ScheduleEntry e = { -1, -1, -1, -1, st.attribute("Hour").as_int(-1), st.attribute("Minute").as_int(-1), 0 };
			int iDow = st.attribute("DayOfWeek").as_int(-1);
			e.DayOfWeek = iDow;	// already 0 = Sunday
			ev.Entries.push_back(e);
		}

		out.push_back(ev);
	}

	if (bInvasion)
	{
		return;
	}

	LoadedEvent ev;
	ev.Name = src.Name;
	ev.Announce = src.Announce;

	pugi::xml_node sched = root.child("Schedule");
	for (pugi::xml_node st = sched.child("Start"); st; st = st.next_sibling("Start"))
	{
		ScheduleEntry e;
		e.Year = st.attribute("Year").as_int(-1);
		e.Month = st.attribute("Month").as_int(-1);
		e.Day = st.attribute("Day").as_int(-1);
		e.DayOfWeek = st.attribute("DayOfWeek").as_int(-1);
		e.Hour = st.attribute("Hour").as_int(-1);
		e.Minute = st.attribute("Minute").as_int(-1);
		e.Second = st.attribute("Second").as_int(-1);

		if (e.DayOfWeek > 0)
		{
			e.DayOfWeek = (e.DayOfWeek - src.DayOfWeekBase + 7) % 7;	// -> 0 = Sunday
		}

		if (e.Hour < 0 || e.Minute < 0)
		{
			continue;
		}

		if (e.Second < 0)
		{
			e.Second = 0;
		}

		ev.Entries.push_back(e);
	}

	// Tormented Square: <EventSchedule><Start Hour Minute StageType/></EventSchedule>. Times have no day;
	// each StageType runs on the days of the month listed in <TournamentCycleDay> (1 = eliminations, 2 = semi-finals, 3 = final).
	pugi::xml_node evSched = root.child("EventSchedule");
	if (ev.Entries.empty() && evSched)
	{
		pugi::xml_node cycle = root.child("TournamentCycleDay");
		const char* szStage[4][4] = {
			{ 0, 0, 0, 0 },
			{ "EliminationOne", "EliminationTwo", "EliminationThree", "EliminationFour" },
			{ "SemiFinalOne", "SemiFinalTwo", 0, 0 },
			{ "Final", 0, 0, 0 }
		};

		for (pugi::xml_node st = evSched.child("Start"); st; st = st.next_sibling("Start"))
		{
			int iStage = st.attribute("StageType").as_int(0);
			ScheduleEntry e = { -1, -1, -1, -1, st.attribute("Hour").as_int(-1), st.attribute("Minute").as_int(-1), 0 };

			if (e.Hour < 0 || e.Minute < 0)
			{
				continue;
			}

			if (cycle && iStage >= 1 && iStage <= 3)
			{
				for (int k = 0; k < 4; k++)
				{
					if (szStage[iStage][k] == 0 || !cycle.attribute(szStage[iStage][k]))
					{
						continue;
					}

					int iDay = cycle.attribute(szStage[iStage][k]).as_int(-1);
					if (iDay >= 1 && iDay <= 31)
					{
						e.Day = iDay;
						ev.Entries.push_back(e);
					}
				}
			}
			else
			{
				ev.Entries.push_back(e);
			}
		}
	}

	if (!ev.Entries.empty())
	{
		out.push_back(ev);
	}
}

static bool Matches(const ScheduleEntry& e, const tm& t)
{
	if (e.Year > 0 && e.Year != t.tm_year + 1900) return false;
	if (e.Month > 0 && e.Month != t.tm_mon + 1) return false;
	if (e.Day > 0 && e.Day != t.tm_mday) return false;
	if (e.DayOfWeek >= 0 && e.DayOfWeek != t.tm_wday) return false;
	return e.Hour == t.tm_hour && e.Minute == t.tm_min;
}

static bool ByTime(const UpcomingEvent& a, const UpcomingEvent& b)
{
	return a.Start < b.Start;
}

// scans minute by minute, up to 8 days
static void Scan(time_t tFrom, time_t tTo, bool bFirstOnly, std::vector<UpcomingEvent>& out)
{
	std::vector<LoadedEvent> vEvents;

	for (size_t i = 0; i < g_Config.Events.size(); i++)
	{
		LoadFile(g_Config.Events[i], vEvents);
	}

	out.clear();
	time_t tStart = (tFrom / 60) * 60 + 60;	// next whole minute

	for (size_t i = 0; i < vEvents.size(); i++)
	{
		for (time_t t = tStart; t <= tTo; t += 60)
		{
			tm lt = {};
			localtime_s(&lt, &t);
			bool bMatch = false;

			for (size_t k = 0; k < vEvents[i].Entries.size() && !bMatch; k++)
			{
				bMatch = Matches(vEvents[i].Entries[k], lt);
			}

			if (bMatch)
			{
				UpcomingEvent u;
				u.Name = vEvents[i].Name;
				u.Start = t;
				u.Announce = vEvents[i].Announce;
				out.push_back(u);

				if (bFirstOnly)
				{
					break;
				}
			}
		}
	}

	std::sort(out.begin(), out.end(), ByTime);
}

void Events::Upcoming(time_t tNow, std::vector<UpcomingEvent>& out)
{
	Scan(tNow, tNow + 8 * 86400, true, out);
}

void Events::StartsBetween(time_t tFrom, time_t tTo, std::vector<UpcomingEvent>& out)
{
	if (tTo < tFrom)
	{
		out.clear();
		return;
	}

	Scan(tFrom - 1, tTo, false, out);

	// Scan starts at the next whole minute after tFrom - 1, i.e. tFrom rounded down + 60... keep only > tFrom
	std::vector<UpcomingEvent> vKeep;
	for (size_t i = 0; i < out.size(); i++)
	{
		if (out[i].Start > tFrom && out[i].Start <= tTo)
		{
			vKeep.push_back(out[i]);
		}
	}
	out.swap(vKeep);
}

int MinutesUntil(time_t tStart, time_t tNow)
{
	long long iSec = (long long)tStart - (long long)tNow;
	return (int)((iSec + 59) / 60);
}

std::string EventTimeText(time_t tStart, time_t tNow)
{
	tm a = {}, b = {};
	localtime_s(&a, &tStart);
	localtime_s(&b, &tNow);

	std::string strDay;
	if (a.tm_year == b.tm_year && a.tm_yday == b.tm_yday)
	{
		strDay = T("today");
	}
	else
	{
		time_t tTomorrow = tNow + 86400;
		tm c = {};
		localtime_s(&c, &tTomorrow);

		if (a.tm_year == c.tm_year && a.tm_yday == c.tm_yday)
		{
			strDay = T("tomorrow");
		}
		else
		{
			strDay = Fmt("%02d/%02d", a.tm_mday, a.tm_mon + 1);
		}
	}

	return strDay + Fmt(" %02d:%02d", a.tm_hour, a.tm_min);
}
