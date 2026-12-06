#include "stdafx.h"
#include "LuaGameScript.h"
#include "MainGame.h"
#include "UIRender.h"

// S22 IGC_dump.dll sub_10D4CF20: finish the previous batch, snapshot the
// existing main camera axes, bind the actual bitmap ID and begin GL_QUADS.
// Local correction: a negative ID used to open GL but keep the closed sentinel,
// so even error cleanup omitted glEnd. Reject it before touching GL.
int CLuaGameScript::MapBeginBillboards(lua_State* lpLua)
{
	CLuaGameScript* lpOwner = CLuaGameScript::GetOwner(lpLua);

	lpOwner->FinishBillboards();

	int iTexture = static_cast<int>(luaL_checkinteger(lpLua, 1));

	if (iTexture < 0)
	{
		return luaL_error(lpLua, "Map.BeginBillboards requires a nonnegative texture");
	}

	float* lpCamera = reinterpret_cast<float*>(MAIN_CAMERA_MATRIX);

	for (int i = 0; i < 3; i++)
	{
		for (int j = 0; j < 3; j++)
		{
			lpOwner->m_BillboardAxes[i][j] = lpCamera[i * 4 + j];
		}
	}

	((void(__cdecl*)())MAIN_ENABLE_ALPHA_BLEND)();
	((void(__cdecl*)(int))MAIN_BIND_TEXTURE)(iTexture);
	glBegin(GL_QUADS);
	lpOwner->m_iBillboardTexture = iTexture;
	return 0;
}

// S22 IGC_dump.dll sub_10D4D3E0: close the current batch if any.
int CLuaGameScript::MapEndBillboards(lua_State* lpLua)
{
	CLuaGameScript::GetOwner(lpLua)->FinishBillboards();
	return 0;
}

// S22 IGC_dump.dll sub_10D4CFF0: camera-facing quad within BeginBillboards.
// Arguments4/5 are half extents; argument9 offsets along the captured forward
// axis. No UI coordinate conversion, matrix replacement or retained main data.
int CLuaGameScript::MapBillboard(lua_State* lpLua)
{
	CLuaGameScript* lpOwner = CLuaGameScript::GetOwner(lpLua);

	if (lpOwner->m_iBillboardTexture < 0)
	{
		return luaL_error(lpLua, "Map.Billboard outside Map.BeginBillboards");
	}

	float fWidth = static_cast<float>(luaL_checknumber(lpLua, 4));
	float fHeight = static_cast<float>(luaL_checknumber(lpLua, 5));
	float fDepth = CLuaGameScript::OptionalNumber(lpLua, 9, 0.0f);
	float Position[3]{};
	float Right[3]{};
	float Up[3]{};

	for (int i = 0; i < 3; i++)
	{
		Position[i] = static_cast<float>(luaL_checknumber(lpLua, 1 + i)) + fDepth * lpOwner->m_BillboardAxes[2][i];
		Right[i] = fWidth * lpOwner->m_BillboardAxes[0][i];
		Up[i] = fHeight * lpOwner->m_BillboardAxes[1][i];
	}

	float fBlue = CLuaGameScript::OptionalNumber(lpLua, 8, 1.0f);
	float fGreen = CLuaGameScript::OptionalNumber(lpLua, 7, 1.0f);
	float fRed = CLuaGameScript::OptionalNumber(lpLua, 6, 1.0f);

	glColor3f(fRed, fGreen, fBlue);
	glTexCoord2f(0.0f, 1.0f);
	glVertex3f(Position[0] - Right[0] - Up[0], Position[1] - Right[1] - Up[1], Position[2] - Right[2] - Up[2]);
	glTexCoord2f(1.0f, 1.0f);
	glVertex3f(Position[0] + Right[0] - Up[0], Position[1] + Right[1] - Up[1], Position[2] + Right[2] - Up[2]);
	glTexCoord2f(1.0f, 0.0f);
	glVertex3f(Position[0] + Right[0] + Up[0], Position[1] + Right[1] + Up[1], Position[2] + Right[2] + Up[2]);
	glTexCoord2f(0.0f, 0.0f);
	glVertex3f(Position[0] - Right[0] + Up[0], Position[1] - Right[1] + Up[1], Position[2] - Right[2] + Up[2]);
	return 0;
}

// S22 IGC_dump.dll sub_10D4CB60: beam strip perpendicular to the captured
// forward axis and source-to-target direction. The original0.0001 cutoff is
// applied before reading width/color; calculations keep native float storage.
int CLuaGameScript::MapBeam(lua_State* lpLua)
{
	CLuaGameScript* lpOwner = CLuaGameScript::GetOwner(lpLua);

	if (lpOwner->m_iBillboardTexture < 0)
	{
		return luaL_error(lpLua, "Map.Beam outside Map.BeginBillboards");
	}

	float Position[3]{};
	float Target[3]{};
	float Direction[3]{};

	for (int i = 0; i < 3; i++)
	{
		Position[i] = static_cast<float>(luaL_checknumber(lpLua, 1 + i));
		Target[i] = static_cast<float>(luaL_checknumber(lpLua, 4 + i));
		Direction[i] = Target[i] - Position[i];
	}

	float* lpForward = lpOwner->m_BillboardAxes[2];
	float Side[3]{};

	Side[0] = lpForward[2] * Direction[1] - lpForward[1] * Direction[2];
	Side[1] = lpForward[0] * Direction[2] - lpForward[2] * Direction[0];
	Side[2] = lpForward[1] * Direction[0] - lpForward[0] * Direction[1];

	float fLength = static_cast<float>(sqrt(static_cast<double>((Side[1] * Side[1] + Side[0] * Side[0]) + Side[2] * Side[2])));

	if (fLength < 0.0001f)
	{
		return 0;
	}

	float fWidth = static_cast<float>(luaL_checknumber(lpLua, 7));
	float fFactor = static_cast<float>(static_cast<double>(fWidth) * 0.5 / fLength);

	for (int i = 0; i < 3; i++)
	{
		Side[i] *= fFactor;
	}

	float fBlue = CLuaGameScript::OptionalNumber(lpLua, 10, 1.0f);
	float fGreen = CLuaGameScript::OptionalNumber(lpLua, 9, 1.0f);
	float fRed = CLuaGameScript::OptionalNumber(lpLua, 8, 1.0f);

	glColor3f(fRed, fGreen, fBlue);
	glTexCoord2f(0.0f, 0.0f);
	glVertex3f(Position[0] - Side[0], Position[1] - Side[1], Position[2] - Side[2]);
	glTexCoord2f(1.0f, 0.0f);
	glVertex3f(Target[0] - Side[0], Target[1] - Side[1], Target[2] - Side[2]);
	glTexCoord2f(1.0f, 1.0f);
	glVertex3f(Target[0] + Side[0], Target[1] + Side[1], Target[2] + Side[2]);
	glTexCoord2f(0.0f, 1.0f);
	glVertex3f(Position[0] + Side[0], Position[1] + Side[1], Position[2] + Side[2]);
	return 0;
}

// S22 IGC_dump.dll sub_10D4E1B0: world-script overlay using the same RGBA
// color quad helper as UI, always with scale1 and no UI-context prerequisite.
int CLuaGameScript::MapRenderRect(lua_State* lpLua)
{
	CLuaGameScript::GetOwner(lpLua)->FinishBillboards();

	DWORD dwColor = static_cast<DWORD>(luaL_checknumber(lpLua, 5));
	float fHeight = static_cast<float>(luaL_checknumber(lpLua, 4));
	float fWidth = static_cast<float>(luaL_checknumber(lpLua, 3));
	float fY = static_cast<float>(luaL_checknumber(lpLua, 2));
	float fX = static_cast<float>(luaL_checknumber(lpLua, 1));

	CUIRender::RenderColorQuad(fX, fY, fWidth, fHeight, dwColor, 1.0f);
	return 0;
}

// S22 IGC_dump.dll sub_10D4DD30: native RenderBitmapUV across the screen.
// Arguments2..5 are UV origin/extents;10/11 are geometry defaults640/435.
// Preserve both original color calls and their order, including alpha.
// Local error fix: validate required UV values before changing GL state.
int CLuaGameScript::MapRenderOverlay(lua_State* lpLua)
{
	CLuaGameScript::GetOwner(lpLua)->FinishBillboards();

	int iTexture = static_cast<int>(luaL_checkinteger(lpLua, 1));

	float fVHeight = static_cast<float>(luaL_checknumber(lpLua, 5));
	float fUWidth = static_cast<float>(luaL_checknumber(lpLua, 4));
	float fV = static_cast<float>(luaL_checknumber(lpLua, 3));
	float fU = static_cast<float>(luaL_checknumber(lpLua, 2));

	((void(__cdecl*)(bool))MAIN_ENABLE_ALPHA_TEST)(true);
	glColor4f(1.0f, 1.0f, 1.0f, CLuaGameScript::OptionalNumber(lpLua, 9, 1.0f));
	((void(__cdecl*)())MAIN_ENABLE_ALPHA_BLEND)();

	float fBlue = CLuaGameScript::OptionalNumber(lpLua, 8, 1.0f);
	float fGreen = CLuaGameScript::OptionalNumber(lpLua, 7, 1.0f);
	float fRed = CLuaGameScript::OptionalNumber(lpLua, 6, 1.0f);

	glColor3f(fRed, fGreen, fBlue);

	float fHeight = CLuaGameScript::OptionalNumber(lpLua, 11, 435.0f);
	float fWidth = CLuaGameScript::OptionalNumber(lpLua, 10, 640.0f);

	((void(__cdecl*)(int, float, float, float, float, float, float, float, float))MAIN_RENDER_BITMAP_UV)(iTexture, 0.0f, 0.0f, fWidth, fHeight, fU, fV, fUWidth, fVHeight);
	glColor3f(1.0f, 1.0f, 1.0f);
	return 0;
}

// S22 IGC_dump.dll sub_10D4DF90: angle matrix and plane rendering stay in
// the main's math/render owners. Only the original12-float scratch argument
// and XYZ/angles are passed; no alternative matrix type or math is introduced.
// Local error fix: validate scalar arguments before glPushMatrix; native Lua
// conversion errors after the push used to omit glPopMatrix.
int CLuaGameScript::MapRenderPlane(lua_State* lpLua)
{
	CLuaGameScript::GetOwner(lpLua)->FinishBillboards();

	float Angle[3]{};

	for (int i = 0; i < 3; i++)
	{
		Angle[i] = static_cast<float>(luaL_checknumber(lpLua, 7 + i));
	}

	int iTexture = static_cast<int>(luaL_checkinteger(lpLua, 1));

	float fBlue = CLuaGameScript::OptionalNumber(lpLua, 12, 1.0f);
	float fGreen = CLuaGameScript::OptionalNumber(lpLua, 11, 1.0f);
	float fRed = CLuaGameScript::OptionalNumber(lpLua, 10, 1.0f);

	float fZ = static_cast<float>(luaL_checknumber(lpLua, 4));
	float fY = static_cast<float>(luaL_checknumber(lpLua, 3));
	float fX = static_cast<float>(luaL_checknumber(lpLua, 2));

	float fHeight = static_cast<float>(luaL_checknumber(lpLua, 6));
	float fWidth = static_cast<float>(luaL_checknumber(lpLua, 5));

	if (lua_toboolean(lpLua, 13) != 0)
	{
		((void(__cdecl*)())MAIN_ENABLE_ALPHA_BLEND)();
	}
	else
	{
		((void(__cdecl*)(bool))MAIN_ENABLE_ALPHA_TEST)(true);
	}

	((void(__cdecl*)(int))MAIN_BIND_TEXTURE)(iTexture);

	glColor3f(fRed, fGreen, fBlue);
	glPushMatrix();

	glTranslatef(fX, fY, fZ);

	float Matrix[12]{};

	((void(__cdecl*)(float*, float*))MAIN_ANGLE_MATRIX)(Angle, Matrix);

	((void(__cdecl*)(float, float, float*, int))MAIN_RENDER_PLANE_3D)(fWidth, fHeight, Matrix, 1);
	glPopMatrix();
	glColor3f(1.0f, 1.0f, 1.0f);
	return 0;
}

// S22 IGC_dump.dll sub_10D4DA60: retain the original camera-facing3x4
// scratch matrix, main plane renderer and forward-axis depth offset10.
// Local error fix: check geometry before touching GL, keeping matrix balance
// even when Lua rejects a required coordinate or extent.
int CLuaGameScript::MapRenderBillboard(lua_State* lpLua)
{
	CLuaGameScript::GetOwner(lpLua)->FinishBillboards();

	float* lpCamera = reinterpret_cast<float*>(MAIN_CAMERA_MATRIX);
	float Matrix[12]{};

	for (int i = 0; i < 3; i++)
	{
		Matrix[i * 4] = lpCamera[i] * -0.5f;
		Matrix[i * 4 + 1] = lpCamera[i] * -0.5f;
		Matrix[i * 4 + 2] = lpCamera[4 + i];
	}

	float fDepth = CLuaGameScript::OptionalNumber(lpLua, 10, 0.0f);

	int iTexture = static_cast<int>(luaL_checkinteger(lpLua, 1));

	float fBlue = CLuaGameScript::OptionalNumber(lpLua, 9, 1.0f);
	float fGreen = CLuaGameScript::OptionalNumber(lpLua, 8, 1.0f);
	float fRed = CLuaGameScript::OptionalNumber(lpLua, 7, 1.0f);

	float fZ = static_cast<float>(luaL_checknumber(lpLua, 4)) + fDepth * lpCamera[10];
	float fY = static_cast<float>(luaL_checknumber(lpLua, 3)) + fDepth * lpCamera[9];
	float fX = static_cast<float>(luaL_checknumber(lpLua, 2)) + fDepth * lpCamera[8];

	float fHeight = static_cast<float>(luaL_checknumber(lpLua, 6));
	float fWidth = static_cast<float>(luaL_checknumber(lpLua, 5));

	((void(__cdecl*)())MAIN_ENABLE_ALPHA_BLEND)();

	((void(__cdecl*)(int))MAIN_BIND_TEXTURE)(iTexture);

	glColor3f(fRed, fGreen, fBlue);
	glPushMatrix();

	glTranslatef(fX, fY, fZ);

	((void(__cdecl*)(float, float, float*, int))MAIN_RENDER_PLANE_3D)(fWidth, fHeight, Matrix, 1);
	glPopMatrix();
	glColor3f(1.0f, 1.0f, 1.0f);
	return 0;
}
