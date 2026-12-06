// TServerInfoDisplayer.cpp: implementation of the TServerInfoDisplayer class.
// S22: state band of the main window (see TServerInfoDisplayer.h)
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "TServerInfoDisplayer.h"

TServerInfoDisplayer g_ServerInfoDisplayer;

static char * ServerTypeText[] =	// 140091360
{
	"[-  Standby  -]",
	"[-  Active  -]"
};

static char * ErrorMessge[] =		// 140091370
{
	" ERROR: SQLSTATE error detected. Review logs and fix the issue (use Options -> Error Status reset to clear it after)"
};

TServerInfoDisplayer::TServerInfoDisplayer()
{
	this->m_dwCheckTime = 0;
	this->m_bServerState = SERVER_STANDBY;
	this->m_bSQLError = FALSE;
	this->InitGDIObject();
}

TServerInfoDisplayer::~TServerInfoDisplayer()
{
	this->DelGDIObject();
}

void TServerInfoDisplayer::InitGDIObject()
{
	this->m_hFont = CreateFont(80, 0, 0, 0, FW_THIN, FALSE, FALSE, FALSE, ANSI_CHARSET, OUT_DEFAULT_PRECIS,
		CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, DEFAULT_PITCH | FF_DONTCARE, "Calibri");
	this->m_hActiveBrush = CreateSolidBrush(RGB(0x7E, 0x9E, 0x64));
	this->m_hStandbyBrush = CreateSolidBrush(RGB(0x69, 0x69, 0x69));
}

void TServerInfoDisplayer::DelGDIObject()
{
	DeleteObject(this->m_hFont);
	DeleteObject(this->m_hActiveBrush);
	DeleteObject(this->m_hStandbyBrush);
}

// standby after 60 s without packets
void TServerInfoDisplayer::Run(HWND hWnd)
{
	if ( GetTickCount64() - this->m_dwCheckTime > 60000 )
	{
		this->m_bServerState = SERVER_STANDBY;
		this->m_dwCheckTime = GetTickCount64();
	}

	this->PaintAllInfo(hWnd);
}

void TServerInfoDisplayer::PaintAllInfo(HWND hWnd)
{
	HDC hDC = GetDC(hWnd);
	RECT rect;
	int iIndex = 1;

	GetClientRect(hWnd, &rect);
	rect.top = 20;
	rect.bottom = 100;

	int iOldBkMode = SetBkMode(hDC, TRANSPARENT);

	if ( this->m_bServerState == SERVER_ACTIVE )
	{
		FillRect(hDC, &rect, this->m_hActiveBrush);
	}
	else if ( this->m_bServerState == SERVER_STANDBY )
	{
		iIndex = 0;
		FillRect(hDC, &rect, this->m_hStandbyBrush);
	}

	if ( this->m_bSQLError == TRUE )
	{
		SetTextColor(hDC, RGB(0x8B, 0x00, 0x00));
		TextOut(hDC, 0, 20, ErrorMessge[0], (int)strlen(ErrorMessge[0]));
	}

	HFONT pOldFont = (HFONT)SelectObject(hDC, this->m_hFont);
	SetTextColor(hDC, RGB(0xFA, 0xFA, 0xFA));
	TextOut(hDC, 250, 20, ServerTypeText[iIndex], (int)strlen(ServerTypeText[iIndex]));
	SelectObject(hDC, pOldFont);
	SetBkMode(hDC, iOldBkMode);
	ReleaseDC(hWnd, hDC);
}
