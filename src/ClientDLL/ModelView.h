//////////////////////////////////////////////////////////////////////
// ModelView.h
// S22 character preview of the Lua UI control "modelview.render", dump IGC.dll 22.1.1.0 T4: object 10FA34C0 (no RTTI;
// named after the control). Four slots of 0x3690 bytes (a CHARACTER of the main each).
//
// Init (10D68A40): jmp at the entry of the character creation of the main (0x113A256) -> 10D68A20: while a slot is being
// created (10FB0F00 set by 10D680F0) the main creation (0x1138435) uses that slot (CreateCharacter 10D68230), else the
// main code goes on with its replaced prologue.
//
// The existing main CHARACTER constructor owns its opaque storage. This DLL
// does not reconstruct another OBJECT/BMD/math type or overlay a Lua control.
#ifndef MODELVIEW_H
#define MODELVIEW_H

#include "MainModel.h"

#define MAIN_CREATE_CHARACTER_NEXT		0x0113A25C	// dump 10EDFA24
#define MAIN_CREATE_CHARACTER_DATA		0x01138435	// cdecl (character, a2, a3, a4, float a5)
#define MAIN_CHARACTER_INIT_OBJECT		0x0104E091	// thiscall (character + 0x35B4)

enum eModelPreviewLimit
{
	MAX_MODEL_PREVIEWS = 4,
	MODEL_PREVIEW_CHARACTER_BYTES = 0x3678,
	MODEL_PREVIEW_INDEX_BASE = 0x7FF0,
};

// Original slot10FA34C0, stride0x3690. Character is storage constructed and
// cleaned by main10558B0/11371A5, never copied as a fabricated CHARACTER type.
// Remaining fields are proved by10D680A0/10D680F0/10D684D0/10D68DD0.
struct MODEL_PREVIEW_SLOT
{
	BYTE Character[MODEL_PREVIEW_CHARACTER_BYTES];
	bool bAllocated;
	bool bInitialized;
	int iMonster;
	bool bFit;
	float fFieldOfView;	// Degrees, calculated by depth-buffer framing.
	float fCenterHeight;	// Main object Z units.
};

// GL depth-buffer bounds, pixel indices from top left. The original drops
// total/200 occupied pixels at each edge before choosing bounds.
struct MODEL_PREVIEW_BOUNDS
{
	int iTop;
	int iBottom;
	int iLeft;
	int iRight;
};

class CModelView
{
public:
	CModelView();
	void Init();				// dump 10D68A40
	int Acquire();			// dump10D680A0, -1 when four slots are in use.
	bool SetMonster(int iSlot, int iMonster);	// dump10D680F0
	void ClearCharacter(int iSlot);	// dump10D681F0
	void Release(int iSlot);		// dump10D68DA0
	void Reset(bool bReleaseCharacters);	// Local VM lifecycle integration.
	bool IsReady(int iSlot) const;	// dump10D68A60
	void Render(int iSlot, float fX, float fY, float fWidth, float fHeight, float fAngle, float fZoom);	// dump10D68DD0

	static BYTE* __cdecl CreateCharacter(int iIndex, int iValue2, int iValue3, int iValue4, float fValue5);	// dump 10D68230

private:
	static bool IsMonsterType(int iMonster);
	static float FieldOfView(float fSize);
	static bool ReadBounds(int iX, int iY, int iWidth, int iHeight, MODEL_PREVIEW_BOUNDS* lpBounds);
	static void FitBounds(BYTE* lpObject, float fAspect, float* lpFieldOfView, float* lpCenterHeight);
	void FitModel(MODEL_PREVIEW_SLOT* lpSlot, int iX, int iY, int iWidth, int iHeight, float fAngle);
	void RenderModel(BYTE* lpCharacter, float fAngle, float fFrameAngle, float fAspect, float fFieldOfView, float fCenterHeight, bool bColor);
	MODEL_PREVIEW_SLOT m_Slots[MAX_MODEL_PREVIEWS];
};

extern CModelView gModelView;			// dump 10FA34C0
extern BYTE* g_lpModelViewCharacter;	// dump10FB0F00, consumed once by main creation hook.
#endif
