#include "stdafx.h"
#include "LuaEvent.h"

// Local owner for the native10FA326C registry collection, not another global.
CLuaEvent::CLuaEvent()
{
	this->m_lpLua = NULL;
}

// Local lifetime integration of S22 IGC_dump.dll sub_10D519F0.
CLuaEvent::~CLuaEvent()
{
	this->Reset();
}

// S22 IGC_dump.dll sub_10D519F0: unref every callback, then empty the map.
// LuaManager invokes this while the old state is still alive.
void CLuaEvent::Reset()
{
	if (this->m_lpLua != NULL)
	{
		for (std::map<std::string, std::vector<int>>::iterator it = this->m_Handlers.begin(); it != this->m_Handlers.end(); it++)
		{
			for (size_t i = 0; i < it->second.size(); i++)
			{
				luaL_unref(this->m_lpLua, LUA_REGISTRYINDEX, it->second[i]);
			}
		}
	}

	this->m_Handlers.clear();
	this->m_lpLua = NULL;
}

// S22 IGC_dump.dll sub_10D52000: Event contains on and off only.
// Local closure ownership replaces access to the original global collection.
void CLuaEvent::Initialize(lua_State* lpLua)
{
	this->Reset();
	this->m_lpLua = lpLua;

	const luaL_Reg Methods[] =
	{
		{ "on", CLuaEvent::On },
		{ "off", CLuaEvent::Off },
		{ NULL, NULL },
	};

	lua_newtable(lpLua);
	lua_pushlightuserdata(lpLua, this);
	luaL_setfuncs(lpLua, Methods, 1);
	lua_setglobal(lpLua, "Event");
}

// Local owner accessor for native bindings10D51DD0/10D51CB0.
CLuaEvent* CLuaEvent::GetOwner(lua_State* lpLua)
{
	return static_cast<CLuaEvent*>(lua_touserdata(lpLua, lua_upvalueindex(1)));
}

// S22 IGC_dump.dll sub_10D51DD0: keep another function reference for the
// exact event name. Both duplicate registrations and insertion order matter.
int CLuaEvent::On(lua_State* lpLua)
{
	CLuaEvent* lpEvent = CLuaEvent::GetOwner(lpLua);

	if (lpEvent == NULL || lpEvent->m_lpLua == NULL)
	{
		return luaL_error(lpLua, "Event is not available in this state");
	}

	const char* lpszName = luaL_checkstring(lpLua, 1);

	if (lua_isfunction(lpLua, 2) == false)
	{
		return luaL_error(lpLua, "Event.on: second argument must be a function");
	}

	lua_pushvalue(lpLua, 2);

	int iRef = luaL_ref(lpLua, LUA_REGISTRYINDEX);

	lpEvent->m_Handlers[lpszName].push_back(iRef);
	return 0;
}

// S22 IGC_dump.dll sub_10D51CB0: off(name) removes ALL callbacks for it.
int CLuaEvent::Off(lua_State* lpLua)
{
	CLuaEvent* lpEvent = CLuaEvent::GetOwner(lpLua);

	if (lpEvent == NULL || lpEvent->m_lpLua == NULL)
	{
		return luaL_error(lpLua, "Event is not available in this state");
	}

	const char* lpszName = luaL_checkstring(lpLua, 1);

	lpEvent->Remove(lpszName);
	return 0;
}

// S22 IGC_dump.dll sub_10D51CB0, collection-removal portion.
void CLuaEvent::Remove(const char* lpszName)
{
	std::map<std::string, std::vector<int>>::iterator it = this->m_Handlers.find(lpszName);

	if (it == this->m_Handlers.end())
	{
		return;
	}

	for (size_t i = 0; i < it->second.size(); i++)
	{
		luaL_unref(this->m_lpLua, LUA_REGISTRYINDEX, it->second[i]);
	}

	this->m_Handlers.erase(it);
}

// S22 IGC_dump.dll sub_10D51A90: snapshot callbacks, call each with copies
// of the top iArguments values, ignore callback errors and consume arguments.
// Original defect correction: snapshot the functions, not only reusable ref
// numbers. Event.off/on during a callback cannot replace a pending listener.
void CLuaEvent::Dispatch(const char* lpszName, int iArguments)
{
	if (this->m_lpLua == NULL)
	{
		return;
	}

	int iTop = lua_gettop(this->m_lpLua);
	int iBase = iTop - iArguments;
	std::map<std::string, std::vector<int>>::iterator it = this->m_Handlers.find(lpszName);

	if (it == this->m_Handlers.end())
	{
		lua_settop(this->m_lpLua, iBase);
		return;
	}

	int iCount = static_cast<int>(it->second.size());

	lua_createtable(this->m_lpLua, iCount, 0);

	int iSnapshot = lua_gettop(this->m_lpLua);

	for (int i = 0; i < iCount; i++)
	{
		lua_rawgeti(this->m_lpLua, LUA_REGISTRYINDEX, it->second[i]);
		lua_rawseti(this->m_lpLua, iSnapshot, i + 1);
	}

	for (int i = 0; i < iCount; i++)
	{
		lua_rawgeti(this->m_lpLua, iSnapshot, i + 1);

		for (int n = 1; n <= iArguments; n++)
		{
			lua_pushvalue(this->m_lpLua, iBase + n);
		}

		if (lua_pcall(this->m_lpLua, iArguments, 0, 0) != 0)
		{
			lua_pop(this->m_lpLua, 1);
		}
	}

	lua_settop(this->m_lpLua, iBase);
}

// S22 IGC_dump.dll sub_10D51FD0: scene(previous,current), integer args.
void CLuaEvent::DispatchScene(int iPrevious, int iCurrent)
{
	if (this->m_lpLua == NULL)
	{
		return;
	}

	lua_pushinteger(this->m_lpLua, iPrevious);
	lua_pushinteger(this->m_lpLua, iCurrent);
	this->Dispatch("scene", 2);
}
