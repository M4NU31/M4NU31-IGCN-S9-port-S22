#include "stdafx.h"
#include "Engine.h"
#include "ModelTransform.h"
#include "MathOptimizer.h"
#include "Config.h"
#include "HookManager.h"
#include "MainGame.h"

CModelTransform gModelTransform;

// Local ownership for S22 IGC_dump.dll sub_10D81F00 transform entry backup
// and sub_10D839B0 scratch. The main BMD/OBJECT/math representation is borrowed.
CModelTransform::CModelTransform()
{
	this->m_bInitialized = false;
	memset(this->m_OriginalEntry, 0, sizeof(this->m_OriginalEntry));
}

// S22 IGC_dump.dll sub_10D82430, transform entry backup before selection.
void CModelTransform::Initialize()
{
	if (this->m_bInitialized != false)
	{
		return;
	}

	memcpy(this->m_OriginalEntry, reinterpret_cast<void*>(MAIN_BMD_TRANSFORM), sizeof(this->m_OriginalEntry));
	this->m_bInitialized = true;

}

// S22 IGC_dump.dll sub_10D82300, cached Optimize/option/exclusion bit1.
void CModelTransform::Select()
{
	if (gEngine.IsOptimizeEnabled() != false && g_Config.GetEngineTransform() != false && gEngine.IsFeatureAllowed(ENGINE_FEATURE_TRANSFORM) != false)
	{
		SetOp(MAIN_BMD_TRANSFORM, ASM_JMP, reinterpret_cast<DWORD>(&CModelTransform::Transform));
	}
	else
	{
		SetMemory(MAIN_BMD_TRANSFORM, this->m_OriginalEntry, sizeof(this->m_OriginalEntry));
	}
}

// S22 IGC_dump.dll sub_10D839B0: snapshot/transposition of up to256 bones
// into its existing internal SSE scratch, preserving all three SDK rows.
void CModelTransform::PrepareBoneColumns(const float (*lpBoneMatrix)[3][4], int iNumBones)
{
	for (int i = 0; i < iNumBones; i++)
	{
		for (int j = 0; j < 4; j++)
		{
			this->m_BoneColumns[i][j] = _mm_set_ps(0.0f, lpBoneMatrix[i][2][j], lpBoneMatrix[i][1][j], lpBoneMatrix[i][0][j]);
		}
	}
}

#pragma float_control(precise, on, push)

// S22 IGC_dump.dll sub_10D83350 -> main_dump_SCY_Season22.exe.c sub_106F31E.
// S5 BMD::Transform identity, S22 twelve stack arguments; native helper
// sub_10DBA800 is VectorIRotate for the two fixed lighting directions.
void __fastcall CModelTransform::Transform(BYTE* lpModel, void* lpUnused, const float (*lpBoneMatrix)[3][4], float* lpVertexTransform, float* lpNormalTransform, float* lpIntensityTransform, const float* lpBoundingMin, const float* lpBoundingMax, float* lpOBB, bool bTranslate, float fScale, float fLightBase, float fLightFactor, float fLightMinimum)
{
	if (lpBoneMatrix == NULL)
	{
		return;
	}

	bool bLightEnable = *reinterpret_cast<BYTE*>(lpModel + 0x50) != 0;
	float LightPosition[2][3];

	if (bLightEnable != false)
	{
		float Matrix[3][4];
		((void(__cdecl*)(float*, float*))MAIN_ANGLE_MATRIX)(reinterpret_cast<float*>(lpModel + 0x98), &Matrix[0][0]);
		const float Position[2][3] = {{1.3f, 0.0f, 2.0f}, {1.3f, -0.5f, 1.8f}};

		for (int i = 0; i < 2; i++)
		{
			for (int j = 0; j < 3; j++)
			{
				LightPosition[i][j] = (Matrix[1][j] * Position[i][1] + Matrix[0][j] * Position[i][0]) + Matrix[2][j] * Position[i][2];
			}
		}
	}

	float fBoneScale = *reinterpret_cast<float*>(MAIN_BONE_SCALE);
	bool bUnitBoneScale = fBoneScale == 1.0f;
	bool bScale = fScale != 0.0f;
	float fBodyScale = *reinterpret_cast<float*>(lpModel + 0x74);
	float* lpBodyOrigin = reinterpret_cast<float*>(lpModel + 0x78);
	__m128 BodyScale = _mm_set1_ps(fBodyScale);
	float fBodyOriginX = lpBodyOrigin[0];
	float fBodyOriginY = lpBodyOrigin[1];
	float fBodyOriginZ = lpBodyOrigin[2];
	__m128 BodyOrigin = _mm_set_ps(0.0f, fBodyOriginZ, fBodyOriginY, fBodyOriginX);
	int iNumBones = *reinterpret_cast<short*>(lpModel + 0x22);
	iNumBones = (iNumBones > MAX_BONES) ? 0 : iNumBones;
	gModelTransform.PrepareBoneColumns(lpBoneMatrix, iNumBones);

	int iNumMeshs = *reinterpret_cast<short*>(lpModel + 0x24);
	BYTE* lpMeshs = *reinterpret_cast<BYTE**>(lpModel + 0x28);

	for (int iMesh = 0; iMesh < iNumMeshs; iMesh++)
	{
		BYTE* lpMesh = lpMeshs + iMesh * 32;
		int iNumVertices = *reinterpret_cast<short*>(lpMesh + 0x04);
		BYTE* lpVertices = *reinterpret_cast<BYTE**>(lpMesh + 0x0C);
		float* lpTransformedVertex = lpVertexTransform + iMesh * MAX_VERTICES * 3;

		for (int i = 0; i < iNumVertices; i++)
		{
			BYTE* lpVertex = lpVertices + i * 16;
			int iNode = *reinterpret_cast<short*>(lpVertex);
			float* lpPosition = reinterpret_cast<float*>(lpVertex + 4);
			float* lpOutput = lpTransformedVertex + i * 3;

			if (iNode >= 0 && iNode < iNumBones)
			{
				__m128 X = _mm_set1_ps(lpPosition[0]);
				__m128 Y = _mm_set1_ps(lpPosition[1]);
				__m128 Z = _mm_set1_ps(lpPosition[2]);

				if (bUnitBoneScale != false && bScale != false)
				{
					__m128 Scale = _mm_set1_ps(fScale);
					X = _mm_mul_ps(X, Scale);
					Y = _mm_mul_ps(Y, Scale);
					Z = _mm_mul_ps(Z, Scale);
				}

				__m128* lpColumns = gModelTransform.m_BoneColumns[iNode];
				__m128 Value = _mm_add_ps(_mm_add_ps(_mm_mul_ps(Y, lpColumns[1]), _mm_mul_ps(X, lpColumns[0])), _mm_mul_ps(Z, lpColumns[2]));

				if (bUnitBoneScale == false)
				{
					Value = _mm_mul_ps(Value, _mm_set1_ps(fBoneScale));
				}

				Value = _mm_add_ps(Value, lpColumns[3]);

				if (bTranslate != false)
				{
					Value = _mm_add_ps(_mm_mul_ps(Value, BodyScale), BodyOrigin);
				}

				_mm_storel_pi(reinterpret_cast<__m64*>(lpOutput), Value);
				_mm_store_ss(lpOutput + 2, _mm_movehl_ps(Value, Value));
			}
			else
			{
				float Position[3] = {lpPosition[0], lpPosition[1], lpPosition[2]};
				float Output[3];

				if (bUnitBoneScale != false && bScale != false)
				{
					for (int j = 0; j < 3; j++)
					{
						Position[j] *= fScale;
					}
				}

				CMathOptimizer::VectorRotate(Position, lpBoneMatrix[iNode], Output);

				for (int j = 0; j < 3; j++)
				{
					if (bUnitBoneScale == false)
					{
						Output[j] *= fBoneScale;
					}

					Output[j] += lpBoneMatrix[iNode][j][3];

					if (bTranslate != false)
					{
						Output[j] = Output[j] * fBodyScale + lpBodyOrigin[j];
					}

					lpOutput[j] = Output[j];
				}
			}
		}

		int iNumNormals = *reinterpret_cast<short*>(lpMesh + 0x06);
		BYTE* lpNormals = *reinterpret_cast<BYTE**>(lpMesh + 0x10);
		float* lpTransformedNormal = lpNormalTransform + iMesh * MAX_VERTICES * 3;
		float* lpIntensity = lpIntensityTransform + iMesh * MAX_VERTICES;
		float* lpSecondaryIntensity = reinterpret_cast<float*>(MAIN_INTENSITY_TRANSFORM) + iMesh * MAX_VERTICES;

		for (int i = 0; i < iNumNormals; i++)
		{
			BYTE* lpNormal = lpNormals + i * 20;
			int iNode = *reinterpret_cast<short*>(lpNormal);
			float* lpDirection = reinterpret_cast<float*>(lpNormal + 4);
			float* lpOutput = lpTransformedNormal + i * 3;

			if (iNode >= 0 && iNode < iNumBones)
			{
				__m128* lpColumns = gModelTransform.m_BoneColumns[iNode];
				__m128 Value = _mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(lpDirection[1]), lpColumns[1]), _mm_mul_ps(_mm_set1_ps(lpDirection[0]), lpColumns[0])), _mm_mul_ps(_mm_set1_ps(lpDirection[2]), lpColumns[2]));
				_mm_storel_pi(reinterpret_cast<__m64*>(lpOutput), Value);
				_mm_store_ss(lpOutput + 2, _mm_movehl_ps(Value, Value));
			}
			else
			{
				float Output[3];
				CMathOptimizer::VectorRotate(lpDirection, lpBoneMatrix[iNode], Output);
				memcpy(lpOutput, Output, sizeof(Output));
			}

			if (bLightEnable != false)
			{
				float fLight = (LightPosition[0][1] * lpOutput[1] + LightPosition[0][0] * lpOutput[0]) + LightPosition[0][2] * lpOutput[2];
				fLight = fLight * fLightFactor + fLightBase;
				lpIntensity[i] = (fLight < fLightMinimum) ? fLightMinimum : fLight;
				fLight = (LightPosition[1][1] * lpOutput[1] + LightPosition[1][0] * lpOutput[0]) + LightPosition[1][2] * lpOutput[2];
				fLight = fLight * 0.8f + fLightBase;
				lpSecondaryIntensity[i] = (fLight < 0.2f) ? 0.2f : fLight;
			}
		}
	}

	float fMinX = lpBoundingMin[0];
	lpOBB[0] = fMinX;
	float fMinY = lpBoundingMin[1];
	lpOBB[1] = fMinY;
	float fMinZ = lpBoundingMin[2];
	fMinX += fBodyOriginX;
	fMinY += fBodyOriginY;
	lpOBB[2] = fMinZ;
	float fDimensionX = lpBoundingMax[0];
	fDimensionX -= lpBoundingMin[0];
	fMinZ += fBodyOriginZ;
	lpOBB[3] = fDimensionX;
	float fDimensionY = lpBoundingMax[1];
	fDimensionY -= lpBoundingMin[1];
	lpOBB[7] = fDimensionY;
	float fDimensionZ = lpBoundingMax[2];
	fDimensionZ -= lpBoundingMin[2];
	lpOBB[0] = fMinX;
	lpOBB[1] = fMinY;
	lpOBB[2] = fMinZ;
	lpOBB[4] = 0.0f;
	lpOBB[11] = fDimensionZ;
	lpOBB[5] = 0.0f;
	lpOBB[6] = 0.0f;
	lpOBB[8] = 0.0f;
	lpOBB[9] = 0.0f;
	lpOBB[10] = 0.0f;
}

#pragma float_control(pop)
