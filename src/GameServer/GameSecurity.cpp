//////////////////////////////////////////////////////////////////////
// GameSecurity.cpp
#include "stdafx.h"
#include "GameSecurity.h"
#include "TLog.h"
#include "user.h"
CGameSecurity gGameSecurity;

CGameSecurity::CGameSecurity()
{
	this->m_ASData.clear();
	InitializeCriticalSection(&lpCritiASData);
}

CGameSecurity::~CGameSecurity()
{

}



//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

