#include "stdafx.h"
#include "LuaGameScript.h"
#include "MainGame.h"
#include "MapEffects.h"
#include "MainModel.h"

// S22 IGC_dump.dll sub_10D4E350: explicit checked XYZ4..6, optional
// RGB7..9 and scale3 default1, subtype2 default0. Map particles have no Owner.
int CLuaGameScript::MapSpawnParticle(lua_State* lpLua)
{
	float Position[3]{};
	float Angle[3]{};
	float Light[3]{};

	for (int i = 0; i < 3; i++)
	{
		Position[i] = static_cast<float>(luaL_checknumber(lpLua, 4 + i));
		Light[i] = CLuaGameScript::OptionalNumber(lpLua, 7 + i, 1.0f);
	}

	float fScale = CLuaGameScript::OptionalNumber(lpLua, 3, 1.0f);
	int iSubType = CLuaGameScript::OptionalInteger(lpLua, 2, 0);
	int iType = static_cast<int>(luaL_checkinteger(lpLua, 1));

	((tMainCreateParticle)MAIN_CREATE_PARTICLE)(iType, Position, Angle, Light, iSubType, fScale, NULL, 0);
	return 0;
}

// S22 IGC_dump.dll sub_10D4E260: required type/subtype/scale, two checked
// world positions and zero angle. Preserve all14 original main arguments.
int CLuaGameScript::MapSpawnJoint(lua_State* lpLua)
{
	float Position[3]{};
	float TargetPosition[3]{};
	float Angle[3]{};

	for (int i = 0; i < 3; i++)
	{
		Position[i] = static_cast<float>(luaL_checknumber(lpLua, 4 + i));
	}

	for (int i = 0; i < 3; i++)
	{
		TargetPosition[i] = static_cast<float>(luaL_checknumber(lpLua, 7 + i));
	}

	float fScale = static_cast<float>(luaL_checknumber(lpLua, 3));
	int iSubType = static_cast<int>(luaL_checkinteger(lpLua, 2));
	int iType = static_cast<int>(luaL_checkinteger(lpLua, 1));

	((tMainCreateJoint)MAIN_CREATE_JOINT)(iType, Position, TargetPosition, Angle, iSubType, NULL, fScale, -1, 0, 0, -1, NULL, -1, 0);
	return 0;
}

// S22 IGC_dump.dll sub_10D4F360: unchanged main OBJECT position, no
// screen/tile conversion and no synthetic coordinates for a missing view.
int CLuaGameScript::ObjectGetPosition(lua_State* lpLua)
{
	BYTE* lpObject = CLuaGameScript::CheckObject(lpLua, 1);

	if (lpObject == NULL)
	{
		return 0;
	}

	lua_pushnumber(lpLua, *(float*)(lpObject + 0x158));
	lua_pushnumber(lpLua, *(float*)(lpObject + 0x15C));
	lua_pushnumber(lpLua, *(float*)(lpObject + 0x160));
	return 3;
}

// S22 IGC_dump.dll sub_10D4F3D0: route action changes through the actual
// main SetAction (including its normal sound/state hooks), not a field write.
int CLuaGameScript::ObjectSetAction(lua_State* lpLua)
{
	BYTE* lpObject = CLuaGameScript::CheckObject(lpLua, 1);

	if (lpObject != NULL)
	{
		int iAction = static_cast<int>(luaL_checkinteger(lpLua, 2));

		((void(__cdecl*)(BYTE*, int))MAIN_SET_ACTION)(lpObject, iAction);
	}

	return 0;
}

// S22 IGC_dump.dll sub_10D4F400: direct RGB floats, using Lua conversion
// without a new clamp, byte conversion or palette.
int CLuaGameScript::ObjectSetLight(lua_State* lpLua)
{
	BYTE* lpObject = CLuaGameScript::CheckObject(lpLua, 1);

	if (lpObject != NULL)
	{
		*(float*)(lpObject + 0xEC) = static_cast<float>(lua_tonumber(lpLua, 2));
		*(float*)(lpObject + 0xF0) = static_cast<float>(lua_tonumber(lpLua, 3));
		*(float*)(lpObject + 0xF4) = static_cast<float>(lua_tonumber(lpLua, 4));
	}

	return 0;
}

// S22 IGC_dump.dll sub_10D4F450: existing mesh UV scroll components.
int CLuaGameScript::ObjectSetTexCoord(lua_State* lpLua)
{
	BYTE* lpObject = CLuaGameScript::CheckObject(lpLua, 1);

	if (lpObject != NULL)
	{
		*(float*)(lpObject + 0xAC) = static_cast<float>(lua_tonumber(lpLua, 2));
		*(float*)(lpObject + 0xB0) = static_cast<float>(lua_tonumber(lpLua, 3));
	}

	return 0;
}

// S22 IGC_dump.dll sub_10D4F7E0: optional scale defaults to Object.Scale;
// XYZ override only the source position. Main owns particle creation/lifetime
// and receives the original object as Owner, with attachment-position index0.
int CLuaGameScript::ObjectSpawnParticle(lua_State* lpLua)
{
	BYTE* lpObject = CLuaGameScript::CheckObject(lpLua, 1);

	if (lpObject == NULL)
	{
		return 0;
	}

	float Position[3]{};

	CLuaGameScript::ReadObjectPosition(lpLua, lpObject, 5, Position);

	float fScale = CLuaGameScript::OptionalNumber(lpLua, 4, *(float*)(lpObject + 0xA0));
	int iSubType = CLuaGameScript::OptionalInteger(lpLua, 3, 0);
	int iType = static_cast<int>(lua_tointeger(lpLua, 2));
	float* lpAngle = reinterpret_cast<float*>(lpObject + 0x164);
	float* lpLight = reinterpret_cast<float*>(lpObject + 0xEC);

	((tMainCreateParticle)MAIN_CREATE_PARTICLE)(iType, Position, lpAngle, lpLight, iSubType, fScale, lpObject, 0);
	return 0;
}

// S22 IGC_dump.dll sub_10D4F6F0: from Object.Position to optional XYZ,
// original angle/Owner, scale10 by default and no invented skill/target data.
int CLuaGameScript::ObjectSpawnJoint(lua_State* lpLua)
{
	BYTE* lpObject = CLuaGameScript::CheckObject(lpLua, 1);

	if (lpObject == NULL)
	{
		return 0;
	}

	float TargetPosition[3]{};

	CLuaGameScript::ReadObjectPosition(lpLua, lpObject, 5, TargetPosition);

	float fScale = CLuaGameScript::OptionalNumber(lpLua, 4, 10.0f);
	int iSubType = CLuaGameScript::OptionalInteger(lpLua, 3, 0);
	int iType = static_cast<int>(lua_tointeger(lpLua, 2));
	float* lpPosition = reinterpret_cast<float*>(lpObject + 0x158);
	float* lpAngle = reinterpret_cast<float*>(lpObject + 0x164);

	((tMainCreateJoint)MAIN_CREATE_JOINT)(iType, lpPosition, TargetPosition, lpAngle, iSubType, lpObject, fScale, -1, 0, 0, -1, NULL, -1, 0);
	return 0;
}

// S22 IGC_dump.dll sub_10D4F490: optional XYZ5..7/RGB8..10/angles11..13
// default to the existing object components. Original CreateEffect explicitly
// receives OwnerNULL and scale0 unless supplied; returned main object is not
// exposed or adopted by Lua. This uses the main14-argument ABI, not the owned
// FPS source's extra local arguments for captured target lists.
int CLuaGameScript::ObjectSpawnEffect(lua_State* lpLua)
{
	BYTE* lpObject = CLuaGameScript::CheckObject(lpLua, 1);

	if (lpObject == NULL)
	{
		return 0;
	}

	float Position[3]{};
	float Light[3]{};
	float Angle[3]{};

	CLuaGameScript::ReadObjectPosition(lpLua, lpObject, 5, Position);

	for (int i = 0; i < 3; i++)
	{
		Light[i] = CLuaGameScript::OptionalNumber(lpLua, 8 + i, *(float*)(lpObject + 0xEC + i * sizeof(float)));
		Angle[i] = CLuaGameScript::OptionalNumber(lpLua, 11 + i, *(float*)(lpObject + 0x164 + i * sizeof(float)));
	}

	float fScale = CLuaGameScript::OptionalNumber(lpLua, 4, 0.0f);
	int iSubType = CLuaGameScript::OptionalInteger(lpLua, 3, 0);
	int iType = static_cast<int>(lua_tointeger(lpLua, 2));

	((tMainCreateEffect)MAIN_CREATE_EFFECT)(iType, Position, Angle, Light, iSubType, NULL, -1, 0, 0, 0, fScale, -1, NULL, 0);
	return 0;
}

// S22 IGC_dump.dll sub_10D4F8C0: atlas columns/rows and integer duration
// each have minimum1. XYZ9..11/RGB12..14 default to Object, with its scale,
// optional rotation/subtype and the existing main Z-rotation mask.
int CLuaGameScript::ObjectSpawnSprite(lua_State* lpLua)
{
	BYTE* lpObject = CLuaGameScript::CheckObject(lpLua, 1);

	if (lpObject == NULL)
	{
		return 0;
	}

	SPRITE_TEXTURE_ATLAS Atlas;

	Atlas.Columns = CLuaGameScript::OptionalInteger(lpLua, 6, 1);
	Atlas.Rows = CLuaGameScript::OptionalInteger(lpLua, 7, 1);
	Atlas.Columns = (Atlas.Columns < 1) ? 1 : Atlas.Columns;
	Atlas.Rows = (Atlas.Rows < 1) ? 1 : Atlas.Rows;

	int iDuration = CLuaGameScript::OptionalInteger(lpLua, 8, 1);

	Atlas.FrameDuration = static_cast<float>((iDuration < 1) ? 1 : iDuration);

	float Position[3]{};
	float Light[3]{};

	CLuaGameScript::ReadObjectPosition(lpLua, lpObject, 9, Position);

	for (int i = 0; i < 3; i++)
	{
		Light[i] = CLuaGameScript::OptionalNumber(lpLua, 12 + i, *(float*)(lpObject + 0xEC + i * sizeof(float)));
	}

	int iSubType = CLuaGameScript::OptionalInteger(lpLua, 5, 0);
	float fRotation = CLuaGameScript::OptionalNumber(lpLua, 4, 0.0f);
	float fScale = CLuaGameScript::OptionalNumber(lpLua, 3, *(float*)(lpObject + 0xA0));
	int iType = static_cast<int>(lua_tointeger(lpLua, 2));

	((tMainCreateSprite)MAIN_CREATE_SPRITE)(iType, Position, fScale, Light, lpObject, fRotation, iSubType, SPRITE_ROTATE_Z, Atlas);
	return 0;
}

// S22 IGC_dump.dll sub_10D4FB30: validate BMD/bone, borrow that Object's
// pose or the existing main shared pose, and call BMD.TransformPosition.
// No matrix/vector representation or transform implementation is replaced.
int CLuaGameScript::ObjectTransformPosition(lua_State* lpLua)
{
	BYTE* lpObject = CLuaGameScript::CheckObject(lpLua, 1);

	if (lpObject == NULL)
	{
		return 0;
	}

	void* lpModels = ((void*(__cdecl*)())MAIN_GET_MODELS)();
	BYTE* lpModel = ((BYTE*(__thiscall*)(void*, int))MAIN_GET_MODEL)(lpModels, *(int*)(lpObject + 0x5C));

	if (lpModel == NULL)
	{
		return 0;
	}

	int iBone = static_cast<int>(luaL_checkinteger(lpLua, 2));

	if (iBone < 0 || iBone >= *(short*)(lpModel + 0x22))
	{
		return 0;
	}

	BYTE* lpTransforms = *(BYTE**)(lpObject + 0x318);

	if (lpTransforms == NULL)
	{
		lpTransforms = reinterpret_cast<BYTE*>(MAIN_BONE_TRANSFORMS);
	}

	float LocalPosition[3]{};
	float Position[3]{};

	for (int i = 0; i < 3; i++)
	{
		LocalPosition[i] = CLuaGameScript::OptionalNumber(lpLua, 3 + i, 0.0f);
	}

	((void(__thiscall*)(BYTE*, BYTE*, float*, float*, bool))MAIN_MODEL_TRANSFORM_POSITION)(lpModel, lpTransforms + iBone * MAIN_BONE_MATRIX_BYTES, LocalPosition, Position, true);
	lua_pushnumber(lpLua, Position[0]);
	lua_pushnumber(lpLua, Position[1]);
	lua_pushnumber(lpLua, Position[2]);
	return 3;
}

// S22 IGC_dump.dll sub_10D4F2B0: use this Object's world XY and checked
// RGB2..4, with strict optional radius5 default3, through the same map buffer.
int CLuaGameScript::ObjectAddTerrainLight(lua_State* lpLua)
{
	BYTE* lpObject = CLuaGameScript::CheckObject(lpLua, 1);

	if (lpObject != NULL)
	{
		int iRadius = static_cast<int>(luaL_optinteger(lpLua, 5, 3));
		float fBlue = static_cast<float>(luaL_checknumber(lpLua, 4));
		float fGreen = static_cast<float>(luaL_checknumber(lpLua, 3));
		float fRed = static_cast<float>(luaL_checknumber(lpLua, 2));

		gMapEffects.AddTerrainLight(*(float*)(lpObject + 0x158), *(float*)(lpObject + 0x15C), fRed, fGreen, fBlue, iRadius);
	}

	return 0;
}
