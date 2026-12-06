#include "stdafx.h"
#include "Engine.h"
#include "Config.h"
#include "ModelAnimation.h"
#include "MathOptimizer.h"
#include "HookManager.h"
#include "LuaConsole.h"
#include "MainGame.h"

CModelAnimation gModelAnimation;

// Local ownership of S22 IGC_dump.dll table10EDFE70 and ready10FE1BB8.
CModelAnimation::CModelAnimation() : m_bInitialized(false), m_bReady(false), m_Hooks
{
	{MAIN_BMD_ANIMATION, reinterpret_cast<DWORD>(&CModelAnimation::Animation), {}},
	{MAIN_MODEL_TRANSFORM_POSITION, reinterpret_cast<DWORD>(&CModelAnimation::TransformPosition), {}},
	{MAIN_MODEL_TRANSFORM_BY_OBJECT_BONE, reinterpret_cast<DWORD>(&CModelAnimation::TransformByObjectBone), {}},
}
{
}

// S22 IGC_dump.dll sub_10D88F70, preparation only.
// Selection is the separate81F30 step after Engine caches Optimize.
void CModelAnimation::Initialize()
{
	if (this->m_bInitialized != false)
	{
		return;
	}

	this->m_bInitialized = true;
	const BYTE Signature[3] = {0x55, 0x8B, 0xEC};

	for (int i = 0; i < MAX_MODEL_ANIMATION_HOOKS; i++)
	{
		MODEL_ANIMATION_HOOK* lpHook = &this->m_Hooks[i];

		if (memcmp(reinterpret_cast<void*>(lpHook->dwAddress), Signature, sizeof(Signature)) != 0)
		{
			gLuaConsole.Add(LUA_CONSOLE_COLOR_ERROR, "[EngineAnimation] bone routines off: 0x%08X does not start as the client's routine", lpHook->dwAddress);
			return;
		}
	}

	for (int i = 0; i < MAX_MODEL_ANIMATION_HOOKS; i++)
	{
		MODEL_ANIMATION_HOOK* lpHook = &this->m_Hooks[i];
		memcpy(lpHook->OriginalEntry, reinterpret_cast<void*>(lpHook->dwAddress), sizeof(lpHook->OriginalEntry));
	}

	this->m_bReady = true;
}

// S22 IGC_dump.dll sub_10D81F30: ready gate, cached Optimize, option
// and native82570 exclusion bit. Preparation alone does not select a path.
void CModelAnimation::Select()
{
	if (this->m_bReady == false)
	{
		return;
	}

	this->Apply(gEngine.IsOptimizeEnabled() != false && g_Config.GetEngineAnimation() != false && gEngine.IsFeatureAllowed(ENGINE_FEATURE_ANIMATION) != false);
}

// S22 IGC_dump.dll sub_10D89360, callable once the original selector is
// recovered. Main keeps its entries until that separate integration is ready.
void CModelAnimation::Apply(bool bEnabled)
{
	if (this->m_bReady == false)
	{
		return;
	}

	for (int i = 0; i < MAX_MODEL_ANIMATION_HOOKS; i++)
	{
		MODEL_ANIMATION_HOOK* lpHook = &this->m_Hooks[i];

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

// S22 IGC_dump.dll sub_10D88FE0. S5 ZzzMathLib.cpp QuaternionSlerp;
// retain mutation of Q when the opposite orientation is the shorter arc.
void CModelAnimation::QuaternionSlerp(const float* lpP, float* lpQ, float fBlend, float* lpOutput)
{
	float fDifference = 0.0f;
	float fSum = 0.0f;

	for (int i = 0; i < 4; i++)
	{
		float fDelta = lpP[i] - lpQ[i];
		float fCombined = lpP[i] + lpQ[i];
		fDifference += fDelta * fDelta;
		fSum += fCombined * fCombined;
	}

	if (fDifference > fSum)
	{
		for (int i = 0; i < 4; i++)
		{
			lpQ[i] = -lpQ[i];
		}
	}

	float fCosine = ((lpP[1] * lpQ[1] + lpP[0] * lpQ[0]) + lpP[2] * lpQ[2]) + lpP[3] * lpQ[3];
	double dPriorBlend = 1.0 - static_cast<double>(fBlend);
	float fPriorScale;
	float fCurrentScale = fBlend;

	if (1.0 + static_cast<double>(fCosine) > 0.00000001)
	{
		if (1.0 - static_cast<double>(fCosine) > 0.00000001)
		{
			float fAngle = ((float(__cdecl*)(float))MAIN_ACOSF)(fCosine);
			float fSine = ((float(__cdecl*)(float))MAIN_SINF)(fAngle);
			fPriorScale = ((float(__cdecl*)(float))MAIN_SINF)(static_cast<float>(static_cast<double>(fAngle) * dPriorBlend)) / fSine;
			fCurrentScale = ((float(__cdecl*)(float))MAIN_SINF)(fAngle * fBlend) / fSine;
		}
		else
		{
			fPriorScale = static_cast<float>(dPriorBlend);
		}

		for (int i = 0; i < 4; i++)
		{
			lpOutput[i] = fPriorScale * lpP[i] + fCurrentScale * lpQ[i];
		}
	}
	else
	{
		lpOutput[0] = -lpP[1];
		lpOutput[1] = lpP[0];
		lpOutput[2] = -lpP[3];
		lpOutput[3] = lpP[2];
		fPriorScale = ((float(__cdecl*)(float))MAIN_SINF)(static_cast<float>((dPriorBlend * 0.5) * 3.1415927410125732));
		fCurrentScale = ((float(__cdecl*)(float))MAIN_SINF)(static_cast<float>((static_cast<double>(fBlend) * 0.5) * 3.1415927410125732));

		for (int i = 0; i < 3; i++)
		{
			lpOutput[i] = fPriorScale * lpP[i] + fCurrentScale * lpOutput[i];
		}
	}
}

// S22 IGC_dump.dll sub_10D880D0, quaternion-to-matrix block8849E..885F1.
// S5 QuaternionMatrix supplies identity; native arithmetic uses doubles here.
void CModelAnimation::QuaternionMatrix(const float* lpQuaternion, float Matrix[3][4])
{
	double dX = lpQuaternion[0];
	double dY = lpQuaternion[1];
	double dZ = lpQuaternion[2];
	double dW = lpQuaternion[3];
	double dXX = (dX + dX) * dX;
	double dYY = dY * (dY + dY);
	double dZZ = (dZ + dZ) * dZ;
	double dXY = (dX + dX) * dY;
	double dXZ = (dX + dX) * dZ;
	double dYZ = dZ * (dY + dY);
	double dXW = dX * (dW + dW);
	double dYW = dY * (dW + dW);
	double dZW = dZ * (dW + dW);
	Matrix[0][0] = static_cast<float>((1.0 - dYY) - dZZ);
	Matrix[1][0] = static_cast<float>(dXY + dZW);
	Matrix[2][0] = static_cast<float>(dXZ - dYW);
	Matrix[0][1] = static_cast<float>(dXY - dZW);
	Matrix[1][1] = static_cast<float>((1.0 - dXX) - dZZ);
	Matrix[2][1] = static_cast<float>(dYZ + dXW);
	Matrix[0][2] = static_cast<float>(dXZ + dYW);
	Matrix[1][2] = static_cast<float>(dYZ - dXW);
	Matrix[2][2] = static_cast<float>((1.0 - dXX) - dYY);
}

// S22 IGC_dump.dll sub_10D880D0 -> main_dump_SCY_Season22.exe.c sub_106E709.
// S5 BMD::Animation, retaining WORD actions and all eight stack arguments.
void __fastcall CModelAnimation::Animation(BYTE* lpModel, void* lpUnused, float (*lpBoneMatrix)[3][4], float fAnimationFrame, float fPriorFrame, WORD wPriorAction, const float* lpAngle, const float* lpHeadAngle, bool bParent, bool bTranslate)
{
	int iNumActions = *reinterpret_cast<short*>(lpModel + 0x26);

	if (iNumActions <= 0)
	{
		return;
	}

	wPriorAction = (wPriorAction >= iNumActions) ? 0 : wPriorAction;
	WORD* lpCurrentAction = reinterpret_cast<WORD*>(lpModel + 0xA8);

	if (*lpCurrentAction >= iNumActions)
	{
		*lpCurrentAction = 0;
	}

	memcpy(lpModel + 0x84, lpAngle, sizeof(float) * 3);
	*reinterpret_cast<float*>(lpModel + 0xAC) = fAnimationFrame;
	short iCurrentFrame = static_cast<short>(static_cast<int>(fAnimationFrame));
	float fCurrentBlend = fAnimationFrame - static_cast<float>(iCurrentFrame);
	float fPriorBlend = 1.0f - fCurrentBlend;
	iCurrentFrame = (iCurrentFrame < 0) ? 0 : iCurrentFrame;
	int iPriorFrame = static_cast<int>(fPriorFrame);
	iPriorFrame = (iPriorFrame < 0) ? 0 : iPriorFrame;
	BYTE* lpActions = *reinterpret_cast<BYTE**>(lpModel + 0x30);
	BYTE* lpPriorAction = lpActions + wPriorAction * 16;
	BYTE* lpAction = lpActions + *lpCurrentAction * 16;
	iPriorFrame = (iPriorFrame >= *reinterpret_cast<short*>(lpPriorAction + 8)) ? 0 : iPriorFrame;
	iCurrentFrame = (iCurrentFrame >= *reinterpret_cast<short*>(lpAction + 8)) ? 0 : iCurrentFrame;
	*reinterpret_cast<short*>(lpModel + 0xB4) = iCurrentFrame;
	bool bLockPositions = (*(lpPriorAction + 10) != 0 || *(lpAction + 10) != 0);
	int iNumBones = *reinterpret_cast<short*>(lpModel + 0x22);
	BYTE* lpBones = *reinterpret_cast<BYTE**>(lpModel + 0x2C);
	float (*lpQuaternions)[4] = reinterpret_cast<float(*)[4]>(MAIN_BONE_QUATERNION);
	float (*lpParentMatrix)[4] = reinterpret_cast<float(*)[4]>(MAIN_PARENT_MATRIX);

	for (int i = 0; i < iNumBones; i++)
	{
		BYTE* lpBone = lpBones + i * 140;

		if (*(lpBone + 34) != 0)
		{
			continue;
		}

		BYTE* lpBoneMatrixes = *reinterpret_cast<BYTE**>(lpBone + 36);
		BYTE* lpPriorKeys = lpBoneMatrixes + wPriorAction * 12;
		BYTE* lpKeys = lpBoneMatrixes + *lpCurrentAction * 12;
		float PriorQuaternion[4];
		float Quaternion[4];

		if (i == *reinterpret_cast<int*>(lpModel + 0x60))
		{
			float* lpPriorRotation = *reinterpret_cast<float**>(lpPriorKeys + 4) + iPriorFrame * 3;
			float* lpRotation = *reinterpret_cast<float**>(lpKeys + 4) + iCurrentFrame * 3;
			float PriorAngle[3] = {lpPriorRotation[0], lpPriorRotation[1], lpPriorRotation[2]};
			float Angle[3] = {lpRotation[0], lpRotation[1], lpRotation[2]};
			float fHeadX = lpHeadAngle[0] / 57.2957763671875f;
			float fHeadY = lpHeadAngle[1] / 57.2957763671875f;
			PriorAngle[0] -= fHeadX;
			Angle[0] -= fHeadX;
			PriorAngle[2] -= fHeadY;
			Angle[2] -= fHeadY;
			((void(__cdecl*)(float*, float*))MAIN_ANGLE_QUATERNION)(PriorAngle, PriorQuaternion);
			((void(__cdecl*)(float*, float*))MAIN_ANGLE_QUATERNION)(Angle, Quaternion);
		}
		else
		{
			memcpy(PriorQuaternion, *reinterpret_cast<float**>(lpPriorKeys + 8) + iPriorFrame * 4, sizeof(PriorQuaternion));
			memcpy(Quaternion, *reinterpret_cast<float**>(lpKeys + 8) + iCurrentFrame * 4, sizeof(Quaternion));
		}

		bool bEqual = true;

		for (int j = 0; j < 4; j++)
		{
			if (static_cast<double>(fabsf(PriorQuaternion[j] - Quaternion[j])) > 0.001)
			{
				bEqual = false;
				break;
			}
		}

		if (bEqual != false)
		{
			memcpy(lpQuaternions[i], PriorQuaternion, sizeof(PriorQuaternion));
		}
		else
		{
			CModelAnimation::QuaternionSlerp(PriorQuaternion, Quaternion, fCurrentBlend, lpQuaternions[i]);
		}

		float Matrix[3][4];
		CModelAnimation::QuaternionMatrix(lpQuaternions[i], Matrix);
		float* lpPriorPosition = *reinterpret_cast<float**>(lpPriorKeys) + iPriorFrame * 3;
		float* lpPosition = *reinterpret_cast<float**>(lpKeys) + iCurrentFrame * 3;

		if (i == 0 && bLockPositions != false)
		{
			float* lpFirstPosition = *reinterpret_cast<float**>(lpKeys);
			Matrix[0][3] = lpFirstPosition[0];
			Matrix[1][3] = lpFirstPosition[1];
			Matrix[2][3] = (fPriorBlend * lpPriorPosition[2] + fCurrentBlend * lpPosition[2]) + *reinterpret_cast<float*>(lpModel + 0x90);
		}
		else
		{
			for (int j = 0; j < 3; j++)
			{
				Matrix[j][3] = fPriorBlend * lpPriorPosition[j] + fCurrentBlend * lpPosition[j];
			}
		}

		int iParent = *reinterpret_cast<short*>(lpBone + 32);

		if (iParent == -1)
		{
			if (bParent == false)
			{
				CMathOptimizer::AngleMatrix(reinterpret_cast<float*>(lpModel + 0x84), lpParentMatrix);

				if (bTranslate != false)
				{
					float fBodyScale = *reinterpret_cast<float*>(lpModel + 0x74);

					for (int j = 0; j < 3; j++)
					{
						for (int k = 0; k < 3; k++)
						{
							lpParentMatrix[j][k] *= fBodyScale;
						}

						lpParentMatrix[j][3] = *reinterpret_cast<float*>(lpModel + 0x78 + j * 4);
					}
				}
			}

			CMathOptimizer::R_ConcatTransforms(lpParentMatrix, Matrix, lpBoneMatrix[i]);
		}
		else
		{
			CMathOptimizer::R_ConcatTransforms(lpBoneMatrix[iParent], Matrix, lpBoneMatrix[i]);
		}
	}
}

// S22 IGC_dump.dll sub_10D88CC0 -> main_dump_SCY_Season22.exe.c sub_10707DE.
// S5 BMD::TransformPosition; the untransformed branch retains sequential
// native writes, while translated output uses a snapshot of input XYZ.
void __fastcall CModelAnimation::TransformPosition(BYTE* lpModel, void* lpUnused, const float Matrix[3][4], const float* lpPosition, float* lpOutput, bool bTranslate)
{
	if (Matrix == NULL)
	{
		return;
	}

	if (bTranslate == false)
	{
		CMathOptimizer::VectorTransform(lpPosition, Matrix, lpOutput);
		return;
	}

	float Position[3];
	CMathOptimizer::VectorTransform(lpPosition, Matrix, Position);
	float fBodyScale = *reinterpret_cast<float*>(lpModel + 0x74);
	float* lpBodyOrigin = reinterpret_cast<float*>(lpModel + 0x78);

	for (int i = 0; i < 3; i++)
	{
		lpOutput[i] = Position[i] * fBodyScale + lpBodyOrigin[i];
	}
}

// S22 IGC_dump.dll sub_10D88E50 -> main_dump_SCY_Season22.exe.c sub_107000E.
// S5 BMD::TransformByObjectBone; the main owns both matrix sources.
void __fastcall CModelAnimation::TransformByObjectBone(BYTE* lpModel, void* lpUnused, float* lpOutput, BYTE* lpObject, int iBone, const float* lpRelative)
{
	if (iBone < 0 || iBone >= *reinterpret_cast<short*>(lpModel + 0x22) || lpObject == NULL)
	{
		return;
	}

	float (*lpMatrix)[4] = reinterpret_cast<float(*)[4]>(((float*(__thiscall*)(BYTE*, int))MAIN_OBJECT_BONE_MATRIX)(lpObject, iBone));

	if (lpMatrix == NULL)
	{
		lpMatrix = reinterpret_cast<float(*)[4]>(MAIN_BONE_TRANSFORMS + iBone * MAIN_BONE_MATRIX_BYTES);
	}

	float Position[3];

	if (lpRelative == NULL)
	{
		for (int i = 0; i < 3; i++)
		{
			Position[i] = lpMatrix[i][3];
		}
	}
	else
	{
		CMathOptimizer::VectorTransform(lpRelative, lpMatrix, Position);
	}

	float fBodyScale = *reinterpret_cast<float*>(lpModel + 0x74);
	float* lpObjectPosition = reinterpret_cast<float*>(lpObject + 0x158);

	for (int i = 0; i < 3; i++)
	{
		lpOutput[i] = Position[i] * fBodyScale + lpObjectPosition[i];
	}
}

#pragma float_control(pop)
