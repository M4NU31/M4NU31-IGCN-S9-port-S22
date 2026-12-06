//////////////////////////////////////////////////////////////////////
// LuaCompat54.h: keep the Lua 5.2 integer semantics the GameServer code was written for, on top of Lua 5.4.8.
// Lua 5.3+ returns 0 from lua_tointeger and raises "number has no integer representation" from
// luaL_checkinteger / luaL_optinteger when the value is a float with a fractional part; Lua 5.2 truncated it.
// The scripts return floats from formulas (exp, damage, rates), so the C side truncates like before.
#ifndef LUACOMPAT54_H
#define LUACOMPAT54_H

#if LUA_VERSION_NUM >= 503

static inline lua_Integer MuLua_ToInteger(lua_State * L, int idx)
{
	int isnum = 0;
	lua_Integer v = lua_tointegerx(L, idx, &isnum);
	if (isnum) return v;
	return (lua_Integer)lua_tonumber(L, idx);
}

static inline lua_Integer MuLua_CheckInteger(lua_State * L, int arg)
{
	if (lua_isinteger(L, arg)) return lua_tointeger(L, arg);
	return (lua_Integer)luaL_checknumber(L, arg);
}

static inline lua_Integer MuLua_OptInteger(lua_State * L, int arg, lua_Integer def)
{
	return lua_isnoneornil(L, arg) ? def : MuLua_CheckInteger(L, arg);
}

#undef lua_tointeger
#define lua_tointeger(L, i)			MuLua_ToInteger(L, (i))
#define luaL_checkinteger(L, a)		MuLua_CheckInteger(L, (a))
#define luaL_optinteger(L, a, d)	MuLua_OptInteger(L, (a), (d))

#endif

#endif
