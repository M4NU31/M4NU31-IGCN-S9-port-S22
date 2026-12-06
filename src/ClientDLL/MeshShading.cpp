#include "stdafx.h"
#include "MeshShading.h"
#include "MainGame.h"
#include "MainModel.h"

CMeshShading gMeshShading;

#pragma float_control(precise, on, push)

// S22 IGC_dump.dll sub_10D84B70 and builders84270(CHROME3),842F0(CHROME4),
//843A0(CHROME5),84450(CHROME6),844B0(CHROME7),84520(CHROME2/NORMAL_PROJECTED),
//845A0(OIL),84670(CHROME),846E0(default). S5 BMD::RenderMesh identities;
// periods4000/10000 and coefficients below are the actual S22 values.
void CMeshShading::BuildChrome(const BYTE* lpMesh, DWORD dwRenderFlags, const float (*lpNormals)[3])
{
	float fTime = *reinterpret_cast<float*>(MAIN_WORLD_TIME);
	int iTime = static_cast<int>(fTime);
	float fWave = static_cast<float>(iTime % 10000) * 0.0001f;
	float fWave2 = static_cast<float>(iTime % 4000) * 0.00025f - 0.4f;
	float Light[3];
	Light[0] = ((float(__cdecl*)(float))MAIN_COSF)(fTime * 0.001f);
	Light[1] = ((float(__cdecl*)(float))MAIN_SINF)(fTime * 0.002f);
	Light[2] = 1.0f;
	const float* lpLightVector = reinterpret_cast<const float*>(MAIN_LIGHT_VECTOR);
	float (*lpChrome)[2] = reinterpret_cast<float(*)[2]>(MAIN_CHROME);
	int iNormals = *reinterpret_cast<const short*>(lpMesh + 6);

	for (int i = 0; i < iNormals && i <= MAX_VERTICES; i++)
	{
		const float* lpNormal = lpNormals[i];
		float* lpUV = lpChrome[i];

		if ((dwRenderFlags & RENDER_CHROME2) != 0)
		{
			lpUV[0] = (lpNormal[0] + lpNormal[2]) * 0.8f + (fWave2 + fWave2);
			lpUV[1] = (lpNormal[1] + lpNormal[0]) + fWave2 * 3.0f;
		}
		else if ((dwRenderFlags & RENDER_CHROME3) != 0)
		{
			float fDot = (lpLightVector[1] * lpNormal[1] + lpLightVector[0] * lpNormal[0]) + lpLightVector[2] * lpNormal[2];
			lpUV[0] = fDot;
			lpUV[1] = 1.0f - fDot;
		}
		else if ((dwRenderFlags & RENDER_CHROME4) != 0)
		{
			float fDot = (Light[0] * lpNormal[0] + lpNormal[1] * Light[1]) + lpNormal[2] * Light[2];
			lpUV[0] = (lpNormal[1] * 0.5f + Light[1] * 3.0f) + fDot;
			lpUV[1] = (1.0f - fDot) - (lpNormal[2] * 0.5f + fWave * 3.0f);
		}
		else if ((dwRenderFlags & RENDER_CHROME5) != 0)
		{
			float fDot = (Light[0] * lpNormal[0] + lpNormal[1] * Light[1]) + lpNormal[2] * Light[2];
			lpUV[0] = (lpNormal[1] * 3.0f + Light[1] * 5.0f) + fDot;
			lpUV[1] = (1.0f - fDot) - (lpNormal[2] * 2.5f + fWave);
		}
		else if ((dwRenderFlags & RENDER_CHROME6) != 0)
		{
			float fValue = (lpNormal[2] + lpNormal[0]) * 0.8f + (fWave2 + fWave2);
			lpUV[0] = fValue;
			lpUV[1] = fValue;
		}
		else if ((dwRenderFlags & RENDER_CHROME7) != 0)
		{
			float fValue = (lpNormal[2] + lpNormal[0]) * 0.8f + fTime * 0.00006f;
			lpUV[0] = fValue;
			lpUV[1] = fValue;
		}
		else if ((dwRenderFlags & RENDER_NORMAL_PROJECTED) != 0)
		{
			lpUV[0] = (lpNormal[0] + lpNormal[2]) * 0.8f + (fWave2 + fWave2);
			lpUV[1] = (lpNormal[1] + lpNormal[0]) + fWave2 * 3.0f;
		}
		else if ((dwRenderFlags & RENDER_OIL) != 0)
		{
			lpUV[0] = lpNormal[0];
			lpUV[1] = lpNormal[1];
		}
		else if ((dwRenderFlags & RENDER_CHROME) != 0)
		{
			lpUV[0] = lpNormal[2] * 0.5f + fWave;
			lpUV[1] = (fWave + fWave) + lpNormal[1] * 0.5f;
		}
		else
		{
			lpUV[0] = lpNormal[2] * 0.5f + 0.2f;
			lpUV[1] = lpNormal[1] * 0.5f + 0.5f;
		}
	}
}

// S22 IGC_dump.dll sub_10D85430. Secondary-light modes1/4 add0.2 after
// BodyLight scaling; other modes use the caller's per-mesh intensity array.
void CMeshShading::UpdateLight(BYTE* lpModel, int iMesh, const float* lpIntensity)
{
	const BYTE* lpMeshes = *reinterpret_cast<BYTE**>(lpModel + 0x28);
	const BYTE* lpMesh = lpMeshes + iMesh * 32;
	int iNormals = *reinterpret_cast<const short*>(lpMesh + 6);
	const float* lpBodyLight = reinterpret_cast<float*>(lpModel + 0x54);
	float (*lpOutput)[3] = reinterpret_cast<float(*)[3]>(MAIN_LIGHT_TRANSFORM + iMesh * MAX_VERTICES * sizeof(float) * 3);
	BYTE byMode = *(lpModel + 0xCB);

	if (byMode == 1 || byMode == 4)
	{
		const float* lpSecondary = reinterpret_cast<float*>(MAIN_INTENSITY_TRANSFORM) + iMesh * MAX_VERTICES;

		for (int i = 0; i < iNormals; i++)
		{
			float fIntensity = lpSecondary[i];
			lpOutput[i][0] = fIntensity * lpBodyLight[0] + 0.2f;
			lpOutput[i][1] = fIntensity * lpBodyLight[1] + 0.2f;
			lpOutput[i][2] = fIntensity * lpBodyLight[2] + 0.2f;
		}
	}
	else
	{
		lpIntensity += iMesh * MAX_VERTICES;

		for (int i = 0; i < iNormals; i++)
		{
			float fIntensity = lpIntensity[i];
			lpOutput[i][0] = fIntensity * lpBodyLight[0];
			lpOutput[i][1] = fIntensity * lpBodyLight[1];
			lpOutput[i][2] = fIntensity * lpBodyLight[2];
		}
	}
}

#pragma float_control(pop)
