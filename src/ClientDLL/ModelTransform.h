#ifndef MODELTRANSFORM_H
#define MODELTRANSFORM_H

#include <xmmintrin.h>
#include "MainModel.h"

// Local owner for S22 free sub_10D83350/10D839B0 and native selector10D82300.
// S5 BMD::Transform supplies the method name; BMD and its arrays remain owned
// by main. SDK fields used: NumBones SHORT+22, NumMeshs SHORT+24, Meshs*+28,
// LightEnable BYTE+50, BodyScale float+74, BodyOrigin float3+78, ShadowAngle+98
// (hex offsets). Meshes stride32; vertices16, normals20, Node SHORT+0, XYZ+4.
// Output arrays have MAX_VERTICES slots per mesh. lpOBB is four float3 values:
// StartPos/XAxis/YAxis/ZAxis,48 bytes. The main ABI pops12 arguments/48 bytes.
class CModelTransform
{
public:
	CModelTransform();
	void Initialize();
	void Select();
	static void __fastcall Transform(BYTE* lpModel, void* lpUnused, const float (*lpBoneMatrix)[3][4], float* lpVertexTransform, float* lpNormalTransform, float* lpIntensityTransform, const float* lpBoundingMin, const float* lpBoundingMax, float* lpOBB, bool bTranslate, float fScale, float fLightBase, float fLightFactor, float fLightMinimum);

private:
	void PrepareBoneColumns(const float (*lpBoneMatrix)[3][4], int iNumBones);

	bool m_bInitialized;
	BYTE m_OriginalEntry[5];
	// Original scratch10FDCD50: four SSE columns/64 bytes per bone. This is
	// internal native scratch; the borrowed float[3][4] SDK does not change.
	__m128 m_BoneColumns[MAX_BONES][4];
};

extern CModelTransform gModelTransform;

#endif
