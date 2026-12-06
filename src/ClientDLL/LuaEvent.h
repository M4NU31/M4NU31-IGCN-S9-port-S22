#ifndef LUAEVENT_H
#define LUAEVENT_H

#include "MuLua.h"
#include <map>

// Native Event.on/off (10D52000), registry collection10FA326C. This local
// component belongs to LuaManager and releases all references before its VM.
// Event names are exact strings; callbacks run in registration order.
class CLuaEvent
{
public:
	CLuaEvent();
	~CLuaEvent();
	void Initialize(lua_State* lpLua);
	void Reset();
	void Dispatch(const char* lpszName, int iArguments = 0);
	void DispatchScene(int iPrevious, int iCurrent);

private:
	CLuaEvent(const CLuaEvent&) = delete;
	CLuaEvent& operator=(const CLuaEvent&) = delete;
	static CLuaEvent* GetOwner(lua_State* lpLua);
	static int On(lua_State* lpLua);
	static int Off(lua_State* lpLua);
	void Remove(const char* lpszName);

	lua_State* m_lpLua;
	std::map<std::string, std::vector<int>> m_Handlers;
};

#endif
