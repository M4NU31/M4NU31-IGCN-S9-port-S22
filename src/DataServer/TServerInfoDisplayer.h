// TServerInfoDisplayer.h: interface for the TServerInfoDisplayer class.
// S22: object g_ServerInfoDisplayer 140CC2D50 (RTTI .?AVTServerInfoDisplayer@@, 0x30 bytes, 14006FAB0..14006FDAC).
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_TSERVERINFODISPLAYER_H__DE0B5062_F5FC_4F24_8EF8_67E2D276CF7D__INCLUDED_)
#define AFX_TSERVERINFODISPLAYER_H__DE0B5062_F5FC_4F24_8EF8_67E2D276CF7D__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

enum SERVER_STATE
{
	SERVER_STANDBY = 0,
	SERVER_ACTIVE = 1
};

class TServerInfoDisplayer
{
public:
	TServerInfoDisplayer();				// 14006FAB0
	virtual ~TServerInfoDisplayer();	// 14006FB20

	void Run(HWND hWnd);				// 14006FBE0 (timer 0x101)
	void SetState(BOOL bActive) { this->m_bServerState = bActive; this->m_dwCheckTime = GetTickCount64(); }
	void SetSQLError() { this->m_bSQLError = TRUE; }
	void ResetSQLError() { this->m_bSQLError = FALSE; }
	void InitGDIObject();				// 14006FB30
	void DelGDIObject();				// 14006FBB0
	void PaintAllInfo(HWND hWnd);		// 14006FC30

private:
	ULONGLONG m_dwCheckTime;	// +0x08
	BOOL m_bServerState;		// +0x10
	BOOL m_bSQLError;			// +0x14 (set by CQuery on SQL errors, cleared by "SQLState Error Status Reset")
	HFONT m_hFont;				// +0x18
	HBRUSH m_hActiveBrush;		// +0x20
	HBRUSH m_hStandbyBrush;		// +0x28
};

extern TServerInfoDisplayer g_ServerInfoDisplayer;

#endif // !defined(AFX_TSERVERINFODISPLAYER_H__DE0B5062_F5FC_4F24_8EF8_67E2D276CF7D__INCLUDED_)
