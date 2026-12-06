#ifndef LUAUIMANAGER_H
#define LUAUIMANAGER_H

#include "LuaUIWindow.h"
#include <map>

// Native userdata10D58D40 retain shared ownership. Local SDK handles, not
// protocol structs. GC resets the handle, preserving the prior double-GC fix.
struct LUA_UI_WINDOW_USERDATA
{
	std::shared_ptr<LuaUIWindow> Window;
};

struct LUA_UI_CONTROL_USERDATA
{
	std::shared_ptr<LuaUIControl> Control;
};

// Native LuaUIItem stores a main item pointer. SDK aliases share one lifetime,
// so retaining an alias cannot outlive a different alias's __gc. Reset clears
// the main pointer/owner before the VM and its userdata are destroyed.
struct LUA_UI_ITEM_DATA
{
	LUA_UI_ITEM_DATA();
	~LUA_UI_ITEM_DATA();
	BYTE* lpItem;
	CLuaUIManager* lpOwner;
};

struct LUA_UI_ITEM_USERDATA
{
	std::shared_ptr<LUA_UI_ITEM_DATA> Item;
};

// Native LuaUIGameWindow handle: main window pointer. SDK owner identifies
// the current callback for renderItem/setClip; neither owns the main window.
struct LUA_UI_GAME_WINDOW_USERDATA
{
	BYTE* lpWindow;
	CLuaUIManager* lpOwner;
};

// Native10D59830: rectangle in UI units, optional pixel UV, color and flags.
// bUV is selected by presence of the fourth UV argument, never by its value.
struct LUA_UI_IMAGE_ARGUMENTS
{
	float fX;
	float fY;
	float fWidth;
	float fHeight;
	float fU;
	float fV;
	float fUWidth;
	float fVHeight;
	bool bUV;
	DWORD dwColor;
	DWORD dwFlags;
};

// Native10D616E0/10D632B0/10D5FAF0: UTF-8 text, rectangle in UI units,
// alignment1/2/4, packedRGBA and optional absolute font size (zero=base font).
struct LUA_UI_TEXT_ARGUMENTS
{
	std::string strText;
	float fX;
	float fY;
	float fWidth;
	float fHeight;
	int iAlign;
	DWORD dwColor;
	float fFontSize;
};

// Local component of LuaManager for native window map10FA3278 and queues
//10FA3280/10FA328C. Owns windows by exact integer ID; all operations occur
// on the existing main UI thread. SDK windows/controls never overlay main.
class CLuaUIManager
{
public:
	CLuaUIManager();
	void Initialize(lua_State* lpLua);
	void Reset(bool bDetachFromInterface = true);
	std::shared_ptr<LuaUIWindow> Create(int iId, float fX, float fY, float fWidth, float fHeight);
	std::shared_ptr<LuaUIWindow> GetWindow(int iId) const;
	void DeleteWindow(int iId);
	void ProcessPending();
	void ApplyOpenResult(const PMSG_LUA_WINDOW_OPEN_RECV* lpMsg);
	bool IsKeyboardCaptured() const;
	void FocusInput(LuaUITextInput* lpInput);
	void ProcessGameWindowHooks();
	void RenderGameWindow(BYTE* lpWindow, bool bRendered);

private:
	friend struct LUA_UI_ITEM_DATA;

	void ResetItems(bool bReleaseMain);
	void ReleaseItem(LUA_UI_ITEM_DATA* lpItem);
	void PushItem(lua_State* lpLua, BYTE* lpItem);
	static BYTE* CheckItem(lua_State* lpLua, int iIndex);
	static LUA_UI_IMAGE_ARGUMENTS ReadImage(lua_State* lpLua, int iFirst);
	static LUA_UI_TEXT_ARGUMENTS ReadText(lua_State* lpLua, int iFirst);
	static void DrawText(const LUA_UI_TEXT_ARGUMENTS* lpArgs, float fX, float fY, float fScale);
	static bool CompleteImage(int iSlot, LUA_UI_IMAGE_ARGUMENTS* lpArgs);
	static float ReadItemScale(lua_State* lpLua, int iIndex);
	static const char* CheckOption(lua_State* lpLua);
	static int ItemCreate(lua_State* lpLua);
	static int ItemIndex(lua_State* lpLua);
	static int ItemCollect(lua_State* lpLua);
	static int RenderText(lua_State* lpLua);
	static int RenderImage(lua_State* lpLua);
	static int RenderItem(lua_State* lpLua);
	static int WindowRenderText(lua_State* lpLua);
	static int WindowRenderImage(lua_State* lpLua);
	static int WindowRenderItem(lua_State* lpLua);
	static int PanelRenderColor(lua_State* lpLua);
	static int PanelRenderText(lua_State* lpLua);
	static int PanelRenderImage(lua_State* lpLua);
	static int PanelRenderItem(lua_State* lpLua);
	static int PanelCheckHover(lua_State* lpLua);
	static int GetTextWidth(lua_State* lpLua);
	static int ShowPanel(lua_State* lpLua);
	static int TogglePanel(lua_State* lpLua);
	static int ToCodePage(lua_State* lpLua);
	static int FromCodePage(lua_State* lpLua);
	static int CodePage(lua_State* lpLua);
	static int GetOption(lua_State* lpLua);
	static int SetOption(lua_State* lpLua);
	static int OpenUrl(lua_State* lpLua);
	static int GameToCanvas(lua_State* lpLua);
	static int GameInvoke(lua_State* lpLua);
	static void PushGameValue(lua_State* lpLua, const BYTE* lpValue);
	void ResetGameWindows();
	static void __cdecl MainWindowRender(BYTE* lpWindow, bool bRendered);
	static int OnGameWindowRender(lua_State* lpLua);
	static int GameWindowNames(lua_State* lpLua);
	static int GameWindowIndex(lua_State* lpLua);
	static int GameWindowCollect(lua_State* lpLua);
	static int GameWindowRenderItem(lua_State* lpLua);
	static int GameWindowSetClip(lua_State* lpLua);
	void RegisterBindings();
	static void RegisterType(lua_State* lpLua, const char* lpszType, lua_CFunction lpIndex, lua_CFunction lpNewIndex, lua_CFunction lpCollect, lua_CFunction lpIndexHelper = NULL);
	static CLuaUIManager* GetOwner(lua_State* lpLua);
	static LuaUIWindow* CheckWindow(lua_State* lpLua);
	static LuaUIControl* CheckControl(lua_State* lpLua, const char* lpszType);
	static void PushWindow(lua_State* lpLua, const std::shared_ptr<LuaUIWindow>& Window);
	static int PushControl(lua_State* lpLua, std::shared_ptr<LuaUIControl> Control, const char* lpszType,
		std::vector<std::shared_ptr<LuaUIControl>>& Controls);
	static int PublishControlValue(lua_State* lpLua);
	static void PushReference(lua_State* lpLua, int iRef);
	static int NewReference(lua_State* lpLua, int iIndex);
	static DWORD ReadColor(lua_State* lpLua, int iIndex);
	static bool PushControlProperty(lua_State* lpLua, LuaUIControl* lpControl, const char* lpszName);
	static bool SetControlProperty(lua_State* lpLua, LuaUIControl* lpControl, const char* lpszName);
	static int CollectWindow(lua_State* lpLua);
	static int CollectControl(lua_State* lpLua);
	static int NewWindow(lua_State* lpLua);
	static int FindWindow(lua_State* lpLua);
	static int WindowIds(lua_State* lpLua);
	static int PushWindowIdsTable(lua_State* lpLua);
	static int PushWindowValue(lua_State* lpLua);
	static int DelWindow(lua_State* lpLua);
	static int LoadImage(lua_State* lpLua);
	static int Scale(lua_State* lpLua);
	static int ScreenWidth(lua_State* lpLua);
	static int ScreenHeight(lua_State* lpLua);
	static int ScreenPixels(lua_State* lpLua);
	static int Center(lua_State* lpLua);
	static int TickCount(lua_State* lpLua);
	static int RenderColor(lua_State* lpLua);
	static int WindowIndex(lua_State* lpLua);
	static int WindowNewIndex(lua_State* lpLua);
	static int WindowAddButton(lua_State* lpLua);
	static int WindowAddImage(lua_State* lpLua);
	static int WindowAddTextInput(lua_State* lpLua);
	static int WindowGetTextInput(lua_State* lpLua);
	static int WindowAddLabel(lua_State* lpLua);
	static int WindowGetButton(lua_State* lpLua);
	static int WindowGetLabel(lua_State* lpLua);
	static int WindowDelControl(lua_State* lpLua);
	static int WindowDragArea(lua_State* lpLua);
	static int WindowBringToFront(lua_State* lpLua);
	static int WindowSetModal(lua_State* lpLua);
	static int WindowCheckHover(lua_State* lpLua);
	static int WindowSetScroll(lua_State* lpLua);
	static int WindowSetContentHeight(lua_State* lpLua);
	static int WindowSetScrollbar(lua_State* lpLua);
	static int WindowSetScrollbarMargin(lua_State* lpLua);
	static int WindowSetScrollbarAutoHide(lua_State* lpLua);
	static int WindowSetScrollbarAlwaysVisible(lua_State* lpLua);
	static int WindowSetContentClipRight(lua_State* lpLua);
	static int WindowSetAttach(lua_State* lpLua);
	static int WindowGetAttach(lua_State* lpLua);
	static int WindowRenderColor(lua_State* lpLua);
	static int ButtonIndex(lua_State* lpLua);
	static int ButtonNewIndex(lua_State* lpLua);
	static int ButtonSetImage(lua_State* lpLua);
	static int ButtonSetText(lua_State* lpLua);
	static int ApplyButtonText(lua_State* lpLua);
	static int ImageIndex(lua_State* lpLua);
	static int ImageNewIndex(lua_State* lpLua);
	static int ImageSetImage(lua_State* lpLua);
	static int LabelIndex(lua_State* lpLua);
	static int LabelNewIndex(lua_State* lpLua);
	static int LabelSetColor(lua_State* lpLua);
	static int LabelSetAlign(lua_State* lpLua);
	static int LabelSetFontSize(lua_State* lpLua);
	static int LabelSetSlide(lua_State* lpLua);
	static int TextInputIndex(lua_State* lpLua);
	static int TextInputNewIndex(lua_State* lpLua);
	static int TextInputSetColor(lua_State* lpLua);
	static int TextInputSetBackColor(lua_State* lpLua);
	static int TextInputSetAlign(lua_State* lpLua);

	static int PanelAddButton(lua_State* lpLua);
	static int PanelAddImage(lua_State* lpLua);
	static int PanelAddLabel(lua_State* lpLua);
	static int PanelAddTextInput(lua_State* lpLua);
	static int PanelGetButton(lua_State* lpLua);
	static int PanelGetLabel(lua_State* lpLua);
	static int PanelGetTextInput(lua_State* lpLua);
	static int WindowAddScrollPanel(lua_State* lpLua);
	static int WindowGetScrollPanel(lua_State* lpLua);
	static int PanelAddScrollPanel(lua_State* lpLua);
	static int PanelGetScrollPanel(lua_State* lpLua);
	static int PanelDelControl(lua_State* lpLua);
	static int PanelSetContentHeight(lua_State* lpLua);
	static int PanelSetScrollStep(lua_State* lpLua);
	static int PanelSetBackColor(lua_State* lpLua);
	static int PanelSetScrollbar(lua_State* lpLua);
	static int PanelSetScrollbarMargin(lua_State* lpLua);
	static int PanelSetScrollbarAutoHide(lua_State* lpLua);
	static int PanelSetScrollbarAlwaysVisible(lua_State* lpLua);
	static int PanelSetContentClipRight(lua_State* lpLua);
	static int PanelSetAttach(lua_State* lpLua);
	static int PanelIndex(lua_State* lpLua);
	static int PanelNewIndex(lua_State* lpLua);
	static int PanelGetAttach(lua_State* lpLua);
	static int PanelSetScrollbarColors(lua_State* lpLua);
	static int PanelSetScrollbarSkin(lua_State* lpLua);

	static int WindowAddModelView(lua_State* lpLua);
	static int ModelViewIndex(lua_State* lpLua);
	static int ModelViewNewIndex(lua_State* lpLua);

	lua_State* m_lpLua;
	std::map<BYTE*, std::weak_ptr<LUA_UI_ITEM_DATA>> m_Items;
	std::map<std::string, int> m_GameWindowRenderRefs;
	std::vector<std::string> m_PendingGameWindows;
	BYTE* m_lpGameWindow;	// Native10FA32AC: only non-NULL during its Lua callback.
	std::map<int, std::shared_ptr<LuaUIWindow>> m_Windows;
	std::vector<std::shared_ptr<LuaUIWindow>> m_PendingAdd;
	std::vector<std::shared_ptr<LuaUIWindow>> m_PendingRemove;
};

#endif
