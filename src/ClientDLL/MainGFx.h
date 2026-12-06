#ifndef MAINGFX_H
#define MAINGFX_H

// Shared main GFx entry points. The main constructs and destroys its own
// values; no replacement SDK Value class or fabricated object layout is used.
#define MAIN_GFX_FRAMEWORK		0x02096090	// CGFxFramework of the main.
#define MAIN_GFX_VALUE_CTOR		0x007F484A	// thiscall(value).
#define MAIN_GFX_VALUE_DTOR		0x007F4878	// thiscall(value).
#define MAIN_GFX_GAME_INVOKE		0x0083AC4E	// thiscall(framework,name,result,args,count).

// Discriminants proved by IGC_dump.dll10D595A0 and10D607D0, with their
// conversion purpose. Only the tags used by the Lua bridge are declared.
enum eGFxLuaValueType
{
	GFX_VALUE_NULL = 1,
	GFX_VALUE_BOOLEAN = 2,
	GFX_VALUE_NUMBER = 3,
	GFX_VALUE_STRING = 4,
	GFX_VALUE_WSTRING = 5,
	GFX_VALUE_TYPE_MASK = 0x0F,
	GFX_VALUE_MANAGED = 0x40,
	MAX_GFX_LUA_ARGUMENTS = 8,
};

#endif
