// Events.h: upcoming events from the schedule of the IGCN event files (IGCData\Events\...).
#pragma once

#include <ctime>
#include <string>
#include <vector>

struct UpcomingEvent
{
	std::string Name;
	time_t Start = 0;
	bool Announce = true;
};

class Events
{
public:
	// Reloads the configured files and computes the next start of every event after tNow, sorted by time.
	void Upcoming(time_t tNow, std::vector<UpcomingEvent>& out);
	// Every start between tFrom (exclusive) and tTo (inclusive), sorted.
	void StartsBetween(time_t tFrom, time_t tTo, std::vector<UpcomingEvent>& out);
};

extern Events g_Events;

// "hoy 22:00", "manana 20:10", "jue 23:00"
std::string EventTimeText(time_t tStart, time_t tNow);
int MinutesUntil(time_t tStart, time_t tNow);
