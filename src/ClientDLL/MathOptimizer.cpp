#include "stdafx.h"
#include "Engine.h"
#include "MathOptimizer.h"
#include "Config.h"
#include "HookManager.h"
#include "LuaConsole.h"
#include "MainGame.h"

CMathOptimizer gMathOptimizer;

// Local ownership for S22 IGC_dump.dll tables10EDFCF8/10EDFE30, consumed by
// sub_10D87F80 and sub_10D88040. No new vector/matrix representation.
CMathOptimizer::CMathOptimizer() : m_bInitialized(false), m_Patches
{
	{0x00A69E66, reinterpret_cast<const BYTE*>("\x55\x8B\xEC\x51\x89\x4D\xFC\x8B\x45\x08\x8B\x4D\xFC\x8D\x04\x81\xC9\xC2\x04\x00"), 20, reinterpret_cast<const BYTE*>("\x8B\x44\x24\x04\x8D\x04\x81\xC2\x04\x00"), 10, false},
	{0x00A69E7A, reinterpret_cast<const BYTE*>("\x55\x8B\xEC\x51\x89\x4D\xFC\x8B\x45\x08\x8B\x4D\xFC\x8D\x04\x81\xC9\xC2\x04\x00"), 20, reinterpret_cast<const BYTE*>("\x8B\x44\x24\x04\x8D\x04\x81\xC2\x04\x00"), 10, false},
	{0x00A69E8E, reinterpret_cast<const BYTE*>("\x55\x8B\xEC\x51\x89\x4D\xFC\x8B\x45\xFC\xC9\xC3"), 12, reinterpret_cast<const BYTE*>("\x8B\xC1\xC3"), 3, false},
	{0x00A69E36, reinterpret_cast<const BYTE*>("\x55\x8B\xEC\x51\x89\x4D\xFC\x8B\x45\xFC\x8B\x4D\x08\x8B\x09\x89\x08\x8B\x45\xFC\x8B\x4D\x08\x8B\x49\x04\x89\x48\x04\x8B\x45\xFC\x8B\x4D\x08\x8B\x49\x08\x89\x48\x08\x8B\x45\xFC\xC9\xC2\x04\x00"), 48, reinterpret_cast<const BYTE*>("\x8B\x44\x24\x04\x8B\x10\x89\x11\x8B\x50\x04\x89\x51\x04\x8B\x50\x08\x89\x51\x08\x8B\xC1\xC2\x04\x00"), 25, false},
	{0x0073585E, reinterpret_cast<const BYTE*>("\x55\x8B\xEC\x51\x89\x4D\xFC\x8B\x45\xFC\x8B\x4D\x08\x8B\x09\x89\x08\x8B\x45\xFC\x8B\x4D\x08\x8B\x49\x04\x89\x48\x04\x8B\x45\xFC\x8B\x4D\x08\x8B\x49\x08\x89\x48\x08\x8B\x45\xFC\xC9\xC2\x04\x00"), 48, reinterpret_cast<const BYTE*>("\x8B\x44\x24\x04\x8B\x10\x89\x11\x8B\x50\x04\x89\x51\x04\x8B\x50\x08\x89\x51\x08\x8B\xC1\xC2\x04\x00"), 25, false},
	{0x0069B0F0, reinterpret_cast<const BYTE*>("\x55\x8B\xEC\x51\x89\x4D\xFC\x8B\x45\xFC\x0F\x57\xC0\xF3\x0F\x11\x00\x8B\x45\xFC\x0F\x57\xC0\xF3\x0F\x11\x40\x04\x8B\x45\xFC\x0F\x57\xC0\xF3\x0F\x11\x40\x08\x8B\x45\xFC\xC9\xC3"), 44, reinterpret_cast<const BYTE*>("\x33\xC0\x89\x01\x89\x41\x04\x89\x41\x08\x8B\xC1\xC3"), 13, false},
	{0x0069B40B, reinterpret_cast<const BYTE*>("\x55\x8B\xEC\x51\x89\x4D\xFC\xC9\xC3"), 9, reinterpret_cast<const BYTE*>("\xC3"), 1, false},
	{0x01466177, reinterpret_cast<const BYTE*>("\x55\x8B\xEC\x51\x89\x4D\xFC\x8B\x45\xFC\x8B\x00\xC9\xC3"), 14, reinterpret_cast<const BYTE*>("\x8B\x01\xC3"), 3, false},
	{0x0069B798, reinterpret_cast<const BYTE*>("\x55\x8B\xEC\x51\x89\x4D\xFC\x8B\x45\xFC\x8B\x00\xC9\xC3"), 14, reinterpret_cast<const BYTE*>("\x8B\x01\xC3"), 3, false},
	{0x0069C054, reinterpret_cast<const BYTE*>("\x55\x8B\xEC\x51\x89\x4D\xFC\x8B\x45\xFC\x0F\xB6\x00\xC9\xC3"), 15, reinterpret_cast<const BYTE*>("\x0F\xB6\x01\xC3"), 4, false},
	{0x00AC9B5A, reinterpret_cast<const BYTE*>("\x55\x8B\xEC\x51\x89\x4D\xFC\xC9\xC3"), 9, reinterpret_cast<const BYTE*>("\xC3"), 1, false},
	{0x0068A22D, reinterpret_cast<const BYTE*>("\x55\x8B\xEC\x51\x89\x4D\xFC\xC9\xC3"), 9, reinterpret_cast<const BYTE*>("\xC3"), 1, false},
	{0x0068A47F, reinterpret_cast<const BYTE*>("\x55\x8B\xEC\x51\x89\x4D\xFC\xC9\xC3"), 9, reinterpret_cast<const BYTE*>("\xC3"), 1, false},
}, m_Hooks
{
	{MAIN_VECTOR_ROTATE, reinterpret_cast<DWORD>(&CMathOptimizer::VectorRotate), {}},
	{MAIN_VECTOR_TRANSFORM, reinterpret_cast<DWORD>(&CMathOptimizer::VectorTransform), {}},
	{MAIN_CONCAT_TRANSFORMS, reinterpret_cast<DWORD>(&CMathOptimizer::R_ConcatTransforms), {}},
	{MAIN_ANGLE_MATRIX, reinterpret_cast<DWORD>(&CMathOptimizer::AngleMatrix), {}},
}
{
}

// S22 IGC_dump.dll sub_10D87F80, validation/backups for the math consumer.
void CMathOptimizer::Initialize()
{
	if (this->m_bInitialized != false)
	{
		return;
	}

	for (int i = 0; i < MAX_ENGINE_MATH_PATCHES; i++)
	{
		ENGINE_MATH_PATCH* lpPatch = &this->m_Patches[i];
		lpPatch->bValid = memcmp(reinterpret_cast<void*>(lpPatch->dwAddress), lpPatch->lpOriginalCode, lpPatch->dwOriginalLength) == 0;

		if (lpPatch->bValid == false)
		{
			gLuaConsole.Add(LUA_CONSOLE_COLOR_ERROR, "[EngineMath] accessor 0x%08X keeps its own body: its bytes are not the expected ones", lpPatch->dwAddress);
		}
	}

	for (int i = 0; i < MAX_ENGINE_MATH_HOOKS; i++)
	{
		ENGINE_MATH_HOOK* lpHook = &this->m_Hooks[i];
		memcpy(lpHook->OriginalEntry, reinterpret_cast<void*>(lpHook->dwAddress), sizeof(lpHook->OriginalEntry));
	}

	this->m_bInitialized = true;
}

// S22 IGC_dump.dll sub_10D82150 ->88040, using the table prepared by87F80.
void CMathOptimizer::Select()
{
	bool bEnabled = gEngine.IsOptimizeEnabled() != false && g_Config.GetEngineMath() != false && gEngine.IsFeatureAllowed(ENGINE_FEATURE_MATH) != false;
	this->Apply(bEnabled);
}

// S22 IGC_dump.dll sub_10D88040. Restore only the bytes replaced by each
// valid accessor; the four function entries restore their own saved bytes.
void CMathOptimizer::Apply(bool bEnabled)
{
	for (int i = 0; i < MAX_ENGINE_MATH_PATCHES; i++)
	{
		ENGINE_MATH_PATCH* lpPatch = &this->m_Patches[i];

		if (lpPatch->bValid != false)
		{
			const BYTE* lpCode = (bEnabled != false) ? lpPatch->lpOptimizedCode : lpPatch->lpOriginalCode;
			SetMemory(lpPatch->dwAddress, const_cast<BYTE*>(lpCode), lpPatch->dwOptimizedLength);
		}
	}

	for (int i = 0; i < MAX_ENGINE_MATH_HOOKS; i++)
	{
		ENGINE_MATH_HOOK* lpHook = &this->m_Hooks[i];

		if (bEnabled != false)
		{
			SetOp(lpHook->dwAddress, ASM_JMP, lpHook->dwDestination);
		}
		else
		{
			SetMemory(lpHook->dwAddress, lpHook->OriginalEntry, sizeof(lpHook->OriginalEntry));
		}
	}
}

#pragma float_control(precise, on, push)

// S22 IGC_dump.dll sub_10D87A80 -> main_dump_SCY_Season22.exe.c sub_A6D735.
// S5 ZzzMathLib.cpp VectorRotate; callers discard the inferred EAX residue.
void __cdecl CMathOptimizer::VectorRotate(const float* lpInput, const float Matrix[3][4], float* lpOutput)
{
	lpOutput[0] = (Matrix[0][1] * lpInput[1] + lpInput[0] * Matrix[0][0]) + Matrix[0][2] * lpInput[2];
	lpOutput[1] = (Matrix[1][0] * lpInput[0] + Matrix[1][1] * lpInput[1]) + Matrix[1][2] * lpInput[2];
	lpOutput[2] = (Matrix[2][0] * lpInput[0] + Matrix[2][1] * lpInput[1]) + Matrix[2][2] * lpInput[2];
}

// S22 IGC_dump.dll sub_10D87B10 -> main_dump_SCY_Season22.exe.c sub_A6D93A.
// S5 VectorTransform, including the fourth matrix column translation.
void __cdecl CMathOptimizer::VectorTransform(const float* lpInput, const float Matrix[3][4], float* lpOutput)
{
	lpOutput[0] = ((Matrix[0][1] * lpInput[1] + lpInput[0] * Matrix[0][0]) + Matrix[0][2] * lpInput[2]) + Matrix[0][3];
	lpOutput[1] = ((Matrix[1][0] * lpInput[0] + Matrix[1][1] * lpInput[1]) + Matrix[1][2] * lpInput[2]) + Matrix[1][3];
	lpOutput[2] = ((Matrix[2][0] * lpInput[0] + Matrix[2][1] * lpInput[1]) + Matrix[2][2] * lpInput[2]) + Matrix[2][3];
}

// S22 IGC_dump.dll sub_10D87BB0 -> main_dump_SCY_Season22.exe.c sub_A6CEC6.
// S5 R_ConcatTransforms; each row writes columns0..3 before the next row.
void __cdecl CMathOptimizer::R_ConcatTransforms(const float Left[3][4], const float Right[3][4], float Output[3][4])
{
	for (int i = 0; i < 3; i++)
	{
		for (int j = 0; j < 3; j++)
		{
			Output[i][j] = (Left[i][1] * Right[1][j] + Left[i][0] * Right[0][j]) + Left[i][2] * Right[2][j];
		}

		Output[i][3] = ((Left[i][1] * Right[1][3] + Left[i][0] * Right[0][3]) + Left[i][2] * Right[2][3]) + Left[i][3];
	}
}

// S22 IGC_dump.dll sub_10D87DD0 -> sub_10D87DE0, main sub_A6C9B2.
// S5 AngleMatrix; main6A4C46/73BE18 are the original float sin/cos entries.
// The sole inferred result assignment is overwritten by its following loop.
void __cdecl CMathOptimizer::AngleMatrix(const float* lpAngles, float Matrix[3][4])
{
	float fAngle = lpAngles[2] * 0.01745329238474369f;
	float fSY = ((float(__cdecl*)(float))MAIN_SINF)(fAngle);
	float fCY = ((float(__cdecl*)(float))MAIN_COSF)(fAngle);
	fAngle = lpAngles[1] * 0.01745329238474369f;
	float fSP = ((float(__cdecl*)(float))MAIN_SINF)(fAngle);
	float fCP = ((float(__cdecl*)(float))MAIN_COSF)(fAngle);
	fAngle = lpAngles[0] * 0.01745329238474369f;
	float fSR = ((float(__cdecl*)(float))MAIN_SINF)(fAngle);
	float fCR = ((float(__cdecl*)(float))MAIN_COSF)(fAngle);

	Matrix[0][0] = fCP * fCY;
	Matrix[1][0] = fCP * fSY;
	Matrix[2][0] = -fSP;
	float fSRSP = fSR * fSP;
	Matrix[0][1] = fSRSP * fCY - fCR * fSY;
	Matrix[1][1] = fSRSP * fSY + fCR * fCY;
	Matrix[2][1] = fSR * fCP;
	float fCRSP = fCR * fSP;
	Matrix[0][2] = fCRSP * fCY - (-fSY) * fSR;
	Matrix[1][2] = fCRSP * fSY - fSR * fCY;
	Matrix[2][2] = fCR * fCP;
	Matrix[0][3] = 0.0f;
	Matrix[1][3] = 0.0f;
	Matrix[2][3] = 0.0f;
}

#pragma float_control(pop)
