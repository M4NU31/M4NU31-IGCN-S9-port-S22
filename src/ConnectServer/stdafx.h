// stdafx.h : include file for standard system include files,
// or project specific include files that are used frequently, but
// are changed infrequently
//

#pragma once

#include "targetver.h"

#define WIN32_LEAN_AND_MEAN             // Exclude rarely-used stuff from Windows headers
// Windows Header Files:
#include <windows.h>
#include <WinSock2.h>

// C RunTime Header Files
#include <stdlib.h>
#include <cstdio>
#include <malloc.h>
#include <memory.h>
#include <tchar.h>
#include <cstring>
#include <time.h>

//#define AWHOST

// WARNING - UNCOMMENT THIS LINE IF YOU ARE PREPARING A VERSION FOR PUBLIC
// S22: version string of the dump (14008D1F1: "%s %s" of "21.2.3.4" and "S")
#define CONNECTSERVER_VERSION "21.2.3.4 S"

#include "..\Library\Pugixml\src\pugixml.hpp"

#pragma comment(lib, "ws2_32.lib")

// TODO: reference additional headers your program requires here


//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

