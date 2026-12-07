// ChatWindow.h: main window of the ChatServer. Same layout as the DataServer window: title with the ports,
// menu, state band, colored log view and status bar. The log and status functions can be called from any thread.
#pragma once

#include <windows.h>

#include <string>

#define CHATSERVER_VERSION "1.0.0 T2"

// Creates and shows the window. Returns false when it cannot be created.
bool ChatWindowCreate(HINSTANCE hInstance, const std::string& strTitle);

// Message loop of the window. Returns when the window is closed.
int ChatWindowRun();

// One line for the log view (the newest 90 lines are kept).
void ChatWindowAddLine(COLORREF Color, const std::string& strText);

// Values of the status bar and the state band.
void ChatWindowSetStatus(int iUsers, int iRooms, int iMembers, const std::string& strExDB, bool bActive);
