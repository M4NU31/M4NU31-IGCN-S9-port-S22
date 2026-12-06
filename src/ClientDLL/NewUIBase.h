//////////////////////////////////////////////////////////////////////
// NewUIBase.h
// S22 base of the DLL UI windows, dump IGC.dll 22.1.1.0 T4: RTTI INewUIBase -> CNewUIObj, the windows (UICommandWindow,
// UIRankingPanelV2, UIAddStats, UIItemBank, UIDailyReward, LuaUIWindow) derive from CNewUIObj and enable_shared_from_this
// (+0x54). The names of INewUIBase come from the S5 class of the same RTTI name; the DLL base is its own (12 virtuals).
//
// The CNewUIObj fields are initialized inline by each window constructor (10D8FB00 ...): visible / enabled 1, layer 1,
// the rest 0. Coordinates in the 640 x 480 space of the main, the size unscaled (m_fScale).
#ifndef NEWUIBASE_H
#define NEWUIBASE_H

#include <memory>

#define NEWUI_KEY_EVENT_ORDER		3.0f	// dump 10D544E0 / 10E85C4C

class INewUIBase
{
public:
	virtual ~INewUIBase() {}												// vtable +0x00

	virtual bool Render() = 0;												// vtable +0x04
	virtual bool Update() = 0;												// vtable +0x08
	virtual bool UpdateMouseEvent(UINT uMsg, WPARAM wParam, LPARAM lParam) = 0;	// vtable +0x0C
	virtual bool UpdateKeyEvent(UINT uMsg, WPARAM wParam, LPARAM lParam) = 0;	// vtable +0x10
	virtual float GetLayerDepth() = 0;										// vtable +0x14
	virtual float GetKeyEventOrder() = 0;									// vtable +0x18
	virtual bool IsVisible() = 0;											// vtable +0x1C
	virtual bool IsEnabled() = 0;											// vtable +0x20
};

class CNewUIObj : public INewUIBase, public std::enable_shared_from_this<CNewUIObj>
{
public:
	CNewUIObj();

	float GetKeyEventOrder();				// dump 10D544E0
	bool IsVisible();						// dump 10D549F0
	bool IsEnabled();						// dump 10D54950

	virtual bool UpdatePosition() = 0;		// vtable +0x24: after a move / show / hide (UICommandWindow 10D91280)
	virtual bool IsDragging();				// vtable +0x28 dump 10D54940
	virtual bool IsInputActive() = 0;		// vtable +0x2C: a field of the window takes the keyboard (UICommandWindow 10D91160)

	void Close();							// dump 10D8EB40 (close buttons)
	bool IsMouseInTitle();					// dump 10D8F250: title bar (m_fTitleHeight) under the mouse

	// +0x04: zeroed by the constructors, no other access found
	bool m_bVisible;			// +0x08
	bool m_bEnabled;			// +0x09
	bool m_bDragging;			// +0x0A moved with the mouse (title bar), cleared when hidden
	float m_fDragX;				// +0x0C mouse - window when the drag starts
	float m_fDragY;				// +0x10
	float m_fTitleHeight;		// +0x14 height of the title bar (unscaled)
	float m_fX;					// +0x18
	float m_fY;					// +0x1C
	float m_fWidth;				// +0x20
	float m_fHeight;			// +0x24
	float m_fScale;				// +0x28
	int m_iZOrder;				// +0x2C CNewUIManager z order (the windows are sorted by it)
	bool m_bFront;				// +0x30 set when brought to the front, no reader found
	int m_iLayer;				// +0x34 render layer (CNewUIManager::Render), 0 = never brought to the front
	bool m_bTopMost;			// +0x38 drawn by RenderTopMost and first in the mouse events
	bool m_bNoMouse;			// +0x39 ignored by the mouse tests
	std::string m_strName;		// +0x3C
};

#endif
