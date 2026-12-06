//////////////////////////////////////////////////////////////////////
// CameraNew.h
// S22 3D camera and chat name plates, dump IGC.dll 22.1.1.0 T4: RTTI CCameraNew (vftable 10E83B60), object 10EEB438
// (0x188 bytes, constructor 10D17690 in the static init, destructor 10D17BC0). Unit 10D17040..10D1A760.
//
// Init (10D185D0, setup after FontWatch) and the C3 FA:AA Camera3D setter (10D19A20) are virtualized; both
// were run by emulation (_port\tools\emu\t_cam.py, t_cam_20261028.txt): Init sets the object (values below) and patches
// the main (ret at 0x6C9911, the chat plate hooks 0x9EA3D1 / 0x9EB6C3 / 0x9EA33F, the sprite position hooks 0x162B50B /
// 0x162B390 and the chat box hook 0x1488718); Camera3D with a byte other than 0 lets the DLL own the camera values of the
// main (0x162F991 = 0xFF, NOPs at 0xFBAEDF / 0x1633BF6 / 0x1633C3C) and, once, turns the camera on and starts the key
// thread (PageUp / PageDown, 10D19550). The F6 entries 10D184B0 / 10D19D20 are virtualized too and were run the same way.
// C3 FA:0A (10D18360) gives the 200 per map bytes (MapAttribute.xml Enable3D) that allow the free camera on a map.
//
// Keys (Controller::KeyboardProc 10D1D050): Insert keeps the camera position (10D19C10), F6 the free camera (10D19D20),
// F7 resets it (10D19460); the mouse (Controller::MouseProc 10D1D360 -> 10D18930): Shift + right drag turns it, Shift +
// wheel zooms it. The chat box of the main over the players (0x14871DA) is drawn by the DLL (10D18CA0: name, union and
// guild names and the two chat lines in boxes, scaled by the distance and faded by ChatBubbleRange of config.ini) and the
// Scaleform name plates are scaled by the distance (10D195E0, PlateMinScale / PlateHoverFullSize).
#ifndef CAMERANEW_H
#define CAMERANEW_H

#include <unordered_map>
#include <unordered_set>
#include <thread>

#define CAMERA_MAX_MAP				200			// dump 10D187C5: map index <= 0xC7 (C3 FA:0A: 200 bytes)
#define CAMERA_MAX_CHAT_LINE		5			// dump 10D18E0A: name plate lines (union, guild, name, two chat lines)
#define CAMERA_SET_MAX				0x400		// dump 10D198D4 / 10D1991B: the plate tables are cleared at 1024 entries
#define CAMERA_KEY_DELAY			12			// dump 10D19551: ms between the PageUp / PageDown checks (10DBA620)
#define CAMERA_FADE_TIME			300			// dump 10D17EE3: ms of the fade in of a chat box
#define CAMERA_FADE_KEEP			500			// dump 10D17ECA: ms without a frame before the fade in starts again
#define CAMERA_CHAT_SHORT_LIFE		10			// dump 10D19116: chat line with less life time gets the dim color

// main.exe addresses (main_dump_SCY.exe 6AA8BAF3)
#define CAMERA_MAIN_ZOOM			0x0205E614	// float: field of view of the camera (+0x18)
#define CAMERA_MAIN_ANGLE_Z			0x0C138DFC	// float: rotation of the camera (+0x1C)
#define CAMERA_MAIN_ANGLE_X			0x01D6F0C0	// float: pitch of the camera (+0x20)
#define CAMERA_MAIN_HEIGHT			0x01D1E8E8	// float: changed with the pitch by PageUp / PageDown (+0x24)
#define CAMERA_MAIN_VIEW_DIR		0x0C138E1C	// float[2] read by 10D18390
#define CAMERA_MAIN_MAP				0x0205E5CC	// int: current map
#define CAMERA_MAIN_SCENE			0x020913A0	// int: scene (6 = game)
#define CAMERA_MAIN_HERO			0x0A710A54	// CHARACTER* of the hero
#define CAMERA_MAIN_SELECTED		0x0205E134	// int: character under the mouse (0..399)
#define CAMERA_MAIN_FONT_HEIGHT		0x0B7AB0F4	// int: font height of the main (> 0)
#define CAMERA_MAIN_FONT_RATE		0x07330204	// float: divisor of the font height (> 0)
#define CAMERA_MAIN_WINDOW_WIDTH	0x0205E604	// int
#define CAMERA_MAIN_PROJECTION		0x01627F59	// float* (float* position, float* x, float* y) (cdecl)
#define CAMERA_MAIN_CHARACTER_MANAGER 0x0069BD81	// CCharacterManager::GetSingleton()
#define CAMERA_MAIN_GET_CHARACTER	0x006DF2A0	// CHARACTER* CCharacterManager::GetCharacter(int) (thiscall)
#define CAMERA_MAIN_KEEP_POSITION	0x01605B37	// fstp [0x205E614] (6 bytes): NOPs while Insert keeps the position
#define CAMERA_MAIN_DISABLED_FUNC	0x006C9911	// entry of a function of the main: ret (Init)
#define CAMERA_MAIN_MAP6_CHECK		0x0162F991	// cmp [0x205E5CC], 6: immediate 6 -> 0xFF (Camera3D)
#define CAMERA_MAIN_ZOOM_CALL		0x00FBAEDF	// call 0x1636D33 (5 bytes): NOPs (Camera3D)
#define CAMERA_MAIN_ZOOM_STORE1		0x01633BF6	// fstp [0x205E614] (6 bytes): NOPs (Camera3D)
#define CAMERA_MAIN_ZOOM_STORE2		0x01633C3C	// movss [0x205E614], xmm0 (8 bytes): NOPs (Camera3D)
#define CAMERA_MAIN_PLATE_INFO_CALL	0x009EA3D1	// call 0x7F4A24 -> PlateInfoHook (10D18530)
#define CAMERA_MAIN_PLATE_MSG_CALL	0x009EB6C3	// call 0x9EF8E9 ("setMessage") -> PlateMessageHook (10D18560)
#define CAMERA_MAIN_PLATE_CHECK		0x009EA33F	// 11 bytes -> jmp PlateCheckHook (10D18590)
#define CAMERA_MAIN_SPRITE_CALL1	0x0162B50B	// call 0x162A71C -> SpriteHook (10D18510)
#define CAMERA_MAIN_SPRITE_CALL2	0x0162B390	// call 0x162A71C -> SpriteHook (10D18510)
#define CAMERA_MAIN_CHAT_CALL		0x01488718	// call 0x14871DA -> ChatHook (10D184F0)
#define CAMERA_MAIN_PLATE_INFO		0x007F4A24	// original of the plate info call (thiscall, 1 argument)
#define CAMERA_MAIN_PLATE_MSG		0x009EF8E9	// original of the setMessage call (thiscall, 4 arguments)
#define CAMERA_MAIN_PLATE_SAME		0x009EA34A	// dump 10EC6000: return of PlateCheckHook (value compared)
#define CAMERA_MAIN_PLATE_CHANGED	0x009EA36F	// dump 10EC6004: return of PlateCheckHook (value changed)
#define CAMERA_MAIN_SPRITE			0x0162A71C	// original sprite render (cdecl, 8 arguments)
#define CAMERA_MAIN_CHAT			0x014871DA	// original chat box render (cdecl, x, y, CHAT*)
// Scaleform helpers of the main used by 10D19970 (thiscall)
#define CAMERA_MAIN_GFX_VALUE_CTOR	0x007F484A	// value ctor
#define CAMERA_MAIN_GFX_VALUE_DTOR	0x007F4878	// value dtor
#define CAMERA_MAIN_GFX_GET_MEMBER	0x00833277	// bool (const char* name, value* out)
#define CAMERA_MAIN_GFX_IS_DISPLAY	0x007F4932	// bool ()
#define CAMERA_MAIN_GFX_INFO_CTOR	0x007F4819	// display info ctor
#define CAMERA_MAIN_GFX_SET_INFO	0x007F49CA	// (display info*)
#define CAMERA_GFX_CHAT_MEMBER		"_ChatMC"	// dump 10E83B3C
#define CAMERA_GFX_INFO_Y			0x08		// double of the display info (y)
#define CAMERA_GFX_INFO_SCALE		0x18		// double[2] of the display info (x / y scale, %)
#define CAMERA_GFX_INFO_FLAGS		0xE0		// WORD of the display info
#define CAMERA_GFX_FLAG_Y			0x02		// dump 10D197F0
#define CAMERA_GFX_FLAG_SCALE		0x18		// dump 10D1982C / 10D199E2

// fields of the CHARACTER / OBJECT of the main read here
#define CAMERA_CHARACTER_PK			0x0021		// BYTE: color index of the chat box (1 for the party of the hero)
#define CAMERA_CHARACTER_PARTY		0x0044		// WORD: compared with the hero
#define CAMERA_CHARACTER_KIND		0x3297		// BYTE: 1 player (plates), 4 (chat boxes)
#define CAMERA_CHARACTER_POSITION	0x33B4		// float[3]

// CHAT of the main (argument of 0x14871DA), the fields read by 10D18CA0
#define CAMERA_CHAT_ID				0x0000		// char[32] name
#define CAMERA_CHAT_UNION			0x0020		// char[30] union name
#define CAMERA_CHAT_GUILD			0x003E		// char[] guild name
#define CAMERA_CHAT_GUILD_COLOR		0x006C		// BYTE: color of the name line (10D18140)
#define CAMERA_CHAT_COLOR			0x006D		// BYTE: color of the chat boxes (10D18120)
#define CAMERA_CHAT_TEXT1			0x0074		// char[256]
#define CAMERA_CHAT_TEXT2			0x0174		// char[256]
#define CAMERA_CHAT_LIFE1			0x0274		// int
#define CAMERA_CHAT_LIFE2			0x0278		// int
#define CAMERA_CHAT_OWNER			0x027C		// OBJECT*
#define CAMERA_CHAT_WIDTH			0x0288		// int

typedef void (__cdecl* tCameraMainChat)(int iX, int iY, BYTE* lpChat);
typedef float* (__cdecl* tCameraMainProjection)(float* lpPosition, float* lpX, float* lpY);

struct CAMERA_CHAT_LINE		// dump 10D17DA0: 0x20 bytes, 5 in 10D18CA0
{
	std::string Text;		// +0x00 UTF-8 (10D76B30)
	DWORD dwBoxColor;		// +0x18 RRGGBBAA of the box
	DWORD dwTextColor;		// +0x1C RRGGBBAA of the text
};

struct CAMERA_CHAT_FADE		// dump 10D17E90: value of the map +0x160 (node +0x0C)
{
	int iOwner;				// +0x0C owner of the chat box when the fade started
	DWORD dwStart;			// +0x10 GetTickCount of the start
	DWORD dwLast;			// +0x14 GetTickCount of the last frame
};

class CCameraNew
{
public:
	CCameraNew();			// dump 10D17690
	virtual ~CCameraNew();	// dump 10D17BC0 (scalar deleting 10D17D70)

	void Init();										// dump 10D185D0 (virtualized, by emulation)
	void SetCamera3D(BYTE btValue);						// dump 10D19A20 (virtualized, by emulation; C3 FA:AA)
	void SetMapList(BYTE* lpMsg);						// dump 10D18360 (C3 FA:0A)
	bool IsFreeCamera();								// dump 10D184B0 (virtualized, by emulation)
	void SetFreeCamera(BYTE btValue);					// dump 10D19D20 (virtualized, by emulation; F6)
	bool IsKeepPosition();								// dump 10D18490
	void SetKeepPosition(bool bKeep);					// dump 10D19C10 (Insert)
	void ResetView();									// dump 10D19460 (F7)
	void FrameTick();									// dump 10D194D0 (frame of CWindowProc)
	bool MouseProc(POINT* lpPoint, WPARAM wParam);		// dump 10D18930

private:
	bool IsActive();									// dump 10D18910
	bool IsMapEnabled();								// dump 10D187C0
	bool IsDefaultView();								// dump 10D187E0
	void MouseMove(POINT* lpPoint);						// dump 10D189F0
	void SetMouseX(int iX);								// dump 10D19B50
	void MouseWheel(MOUSEHOOKSTRUCTEX* lpInfo);			// dump 10D19EB0
	void TiltView(int iDirection);						// dump 10D19B70
	void KeyThread();									// dump 10D19550
	bool IsHoverPlate(BYTE* lpCharacter);				// dump 10D188B0
	bool IsPlateChanged(BYTE* lpCharacter, int iKey);	// dump 10D18840
	void ScalePlate(BYTE* lpInfo, BYTE* lpCharacter, int iKey);	// dump 10D195E0
	void ApplyPlateScale(int iKey);						// dump 10D18AA0
	bool RenderChat(int iX, int iY, BYTE* lpChat);		// dump 10D18CA0
	float GetRangeAlpha(float* lpPosition);				// dump 10D17FC0
	float GetFadeIn(BYTE* lpChat);						// dump 10D17E90
	float GetDistanceScale(float* lpPosition);			// dump 10D181D0

	static float GetScreenSize(float* lpPosition, float* lpHeight);	// dump 10D18B20
	static float* GetSpritePosition(float* lpPosition, float* lpCenter);	// dump 10D18390
	static void SetChatScale(int iValue, float fScale);	// dump 10D19970
	static void AddChatLine(CAMERA_CHAT_LINE* lpLine, int* lpCount, const char* lpszText, DWORD dwBoxColor, DWORD dwTextColor);	// dump 10D17DA0
	static int FindMiddleSpace(const std::string& strText);	// dump 10D17F40
	static DWORD GetNameBoxColor(BYTE btType);			// dump 10D180C0
	static DWORD GetNameTextColor(BYTE btType);			// dump 10D180F0
	static DWORD GetChatBoxColor(BYTE btType);			// dump 10D18120
	static DWORD GetGuildTextColor(BYTE btType);		// dump 10D18140
	static DWORD SetAlpha(DWORD dwColor, float fAlpha);	// dump 10D17E50
	static void RenderChatText(const std::string& strText, float fX, float fY, float fWidth, float fHeight, float fScale, DWORD dwColor);	// dump 10D18290

	static void __cdecl PlateInfoCall(BYTE* lpInfo, BYTE* lpCharacter, int iKey);	// dump 10D18C80
	static bool __cdecl PlateCheckCall(BYTE* lpCharacter, int iKey);				// dump 10D18B00
	static void __cdecl PlateMessageCall(int iKey);								// 10D18AA0 from 10D18560
	static void __cdecl ChatHook(int iX, int iY, BYTE* lpChat);					// dump 10D184F0 / 10D181A0
	static void PlateInfoHook();						// dump 10D18530
	static void PlateMessageHook();						// dump 10D18560
	static void PlateCheckHook();						// dump 10D18590
	static void SpriteHook();							// dump 10D18510

public:
	bool m_bEnable;										// +0x04 Camera3D of the server (10D19A20)
	BYTE m_btFreeCamera;								// +0x05 F6 (10D19D20 stores its byte)
	bool m_bKeepPosition;								// +0x06 Insert
	BYTE m_btKeepCode[6];								// +0x07 bytes of CAMERA_MAIN_KEEP_POSITION
	bool m_bKeepCodeSaved;								// +0x0D
	bool m_bRotate;										// +0x0E Shift + right button held
	int m_iMouseX;										// +0x10
	int m_iMouseY;										// +0x14
	float* m_lpZoom;									// +0x18 CAMERA_MAIN_ZOOM
	float* m_lpAngleZ;									// +0x1C CAMERA_MAIN_ANGLE_Z
	float* m_lpAngleX;									// +0x20 CAMERA_MAIN_ANGLE_X
	float* m_lpHeight;									// +0x24 CAMERA_MAIN_HEIGHT
	float m_fZoomMin;									// +0x28 21.2
	float m_fZoomMax;									// +0x2C 70.65
	float m_fZoom;										// +0x30 39
	float m_fZoomStep;									// +0x34 1.15
	float m_fDefaultZoom;								// +0x3C 39
	float m_fDefaultAngleZ;								// +0x40 -45
	float m_fDefaultWheelZoom;							// +0x44 39 (m_fZoom after F7)
	float m_fDefaultAngleX;								// +0x48 -48.5
	float m_fDefaultHeight;								// +0x4C 150
	BYTE m_btMapEnable[CAMERA_MAX_MAP];					// +0x50 C3 FA:0A
	float m_fHeroSize;									// +0x118 77.7 (screen size of the hero in the default view)
	float m_fHeroHeightRate;							// +0x11C 0.8
	std::unordered_map<int, float> m_PlateScale;		// +0x120 scale of each plate (re-applied after setMessage)
	std::unordered_set<int> m_HoverPlate;				// +0x140 plates shown at full size by the hover
	std::unordered_map<BYTE*, CAMERA_CHAT_FADE> m_ChatFade;	// +0x160 fade in of each chat box
	std::thread* m_lpThread;							// +0x180 KeyThread
	volatile LONG m_lStop;								// +0x184 std::atomic<bool> stop of KeyThread
};

extern CCameraNew gCameraNew;	// dump 10EEB438
#endif
