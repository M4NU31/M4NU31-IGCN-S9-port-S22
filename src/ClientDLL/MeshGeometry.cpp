#include "stdafx.h"
#include "MeshGeometry.h"
#include "MainModel.h"

CMeshGeometry gMeshGeometry;

#pragma float_control(precise, on, push)

// S22 IGC_dump.dll sub_10D849C0: dispatch to83A40(full) or83B70(compact).
// S5 BMD::RenderMesh supplies g_chrome and Triangle_t::NormalIndex identity.
int CMeshGeometry::BuildChrome(const BYTE* lpMesh, const float (*lpPositions)[3], bool bUVOffset, float fU, float fV, void* lpOutput, bool bCompact, MESH_DRAW_CURRENT* lpCurrent)
{
	const float (*lpChrome)[2] = reinterpret_cast<const float(*)[2]>(MAIN_CHROME);
	return CMeshGeometry::BuildVertices(lpMesh, lpPositions, NULL, lpChrome, true, false, bUVOffset, fU, fV, 0.0f, lpOutput, bCompact, lpCurrent);
}

// S22 IGC_dump.dll sub_10D84A10: color+offset83C80,color83DC0,
// full+offset83EF0,compact+offset83FF0,full840D0,compact841B0.
int CMeshGeometry::BuildTextured(const BYTE* lpMesh, const float (*lpPositions)[3], const float (*lpColors)[3], const MESH_DRAW_SETTINGS* lpSettings, void* lpOutput, bool bCompact, MESH_DRAW_CURRENT* lpCurrent)
{
	const float (*lpUV)[2] = *reinterpret_cast<const float(*const*)[2]>(lpMesh + 0x14);
	bool bPerVertexColor = lpSettings->bPerVertexColor != 0;
	bool bOffset = lpSettings->bUVOffset != 0;
	float fU = bOffset ? lpSettings->fU : 0.0f;
	float fV = bOffset ? lpSettings->fV : 0.0f;
	bool bUseCompact = bPerVertexColor ? false : bCompact;
	return CMeshGeometry::BuildVertices(lpMesh, lpPositions, lpColors, lpUV, false, bPerVertexColor, bOffset, fU, fV, lpSettings->fAlpha, lpOutput, bUseCompact, lpCurrent);
}

// Integration of S22 IGC_dump.dll83A40/83B70/83C80/83DC0/83EF0/83FF0/
//840D0/841B0: their shared polygon traversal and sequential output writes.
// The two dispatchers above retain source/stride/color/offset selection.
int CMeshGeometry::BuildVertices(const BYTE* lpMesh, const float (*lpPositions)[3], const float (*lpColors)[3], const float (*lpUV)[2], bool bChrome, bool bPerVertexColor, bool bUVOffset, float fU, float fV, float fAlpha, void* lpOutput, bool bCompact, MESH_DRAW_CURRENT* lpCurrent)
{
	int iTriangles = *reinterpret_cast<const short*>(lpMesh + 0xA);
	const BYTE* lpTriangle = *reinterpret_cast<BYTE* const*>(lpMesh + 0x18);
	float* lpVertex = static_cast<float*>(lpOutput);
	const float* lpLastUV = NULL;
	const float* lpLastColor = NULL;
	int iVertices = 0;
	int iStride = bCompact ? 5 : 9;
	int iPosition = bCompact ? 2 : 6;

	for (int i = 0; i < iTriangles; i++, lpTriangle += 36)
	{
		int iPolygon = *reinterpret_cast<const signed char*>(lpTriangle);

		if (iPolygon <= 0)
		{
			continue;
		}

		iVertices += iPolygon;

		for (int j = 0; j < iPolygon; j++)
		{
			int iVertex = *reinterpret_cast<const short*>(lpTriangle + 2 + j * sizeof(short));
			int iUV = *reinterpret_cast<const short*>(lpTriangle + (bChrome ? 0xA : 0x12) + j * sizeof(short));
			lpLastUV = lpUV[iUV];

			if (bUVOffset != false)
			{
				lpVertex[0] = lpLastUV[0] + fU;
				lpVertex[1] = lpLastUV[1] + fV;
			}
			else
			{
				lpVertex[0] = lpLastUV[0];
				lpVertex[1] = lpLastUV[1];
			}

			if (bPerVertexColor != false)
			{
				int iNormal = *reinterpret_cast<const short*>(lpTriangle + 0xA + j * sizeof(short));
				lpLastColor = lpColors[iNormal];
				lpVertex[2] = lpLastColor[0];
				lpVertex[3] = lpLastColor[1];
				lpVertex[4] = lpLastColor[2];
				lpVertex[5] = fAlpha;
			}
			else if (bCompact == false)
			{
				lpVertex[2] = 0.0f;
				lpVertex[3] = 0.0f;
				lpVertex[4] = 0.0f;
				lpVertex[5] = 0.0f;
			}

			lpVertex[iPosition] = lpPositions[iVertex][0];
			lpVertex[iPosition + 1] = lpPositions[iVertex][1];
			lpVertex[iPosition + 2] = lpPositions[iVertex][2];
			lpVertex += iStride;
		}
	}

	if (lpLastUV != NULL)
	{
		lpCurrent->UV[0] = bUVOffset ? lpLastUV[0] + fU : lpLastUV[0];
		lpCurrent->UV[1] = bUVOffset ? lpLastUV[1] + fV : lpLastUV[1];
	}

	if (lpLastColor != NULL)
	{
		lpCurrent->Color[0] = lpLastColor[0];
		lpCurrent->Color[1] = lpLastColor[1];
		lpCurrent->Color[2] = lpLastColor[2];
	}

	return iVertices;
}

#pragma float_control(pop)
