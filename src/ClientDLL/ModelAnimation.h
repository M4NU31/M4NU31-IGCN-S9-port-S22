#ifndef MODELANIMATION_H
#define MODELANIMATION_H

#include "MainModel.h"

#define MAX_MODEL_ANIMATION_HOOKS 3

// Original table10EDFE70: three main entry addresses, replacements and five
// saved bytes. Native88F70 validates the first3 bytes before preparing them.
struct MODEL_ANIMATION_HOOK
{
	DWORD dwAddress;
	DWORD dwDestination;
	BYTE OriginalEntry[5];
};

// Local owner of S22 free880D0..893B1; S5 BMD supplies method identities.
// BMD/main arrays remain borrowed. Hex offsets: NumBones SHORT22,
// NumActions SHORT26, Bones*2C, Actions*30, BoneHead int60, BodyScale float74,
// BodyOrigin float3 at78, BodyAngle84, BodyHeight90, CurrentAction WORD A8,
// CurrentAnimation float AC, CurrentAnimationFrame SHORT B4.
// Bone stride140 bytes: Parent SHORT32, Dummy BYTE34, BoneMatrixes*36
// (decimal). BoneMatrix_t stride12 holds Position*, Rotation*, Quaternion*;
// action stride16: NumAnimationKeys SHORT8, LockPositions BYTE10.
// Float3/float4/3x4 matrices retain the existing SDK contract. Angles for
// Animation/HeadAngle are degrees; stored per-key Rotation is radians.
class CModelAnimation
{
public:
	CModelAnimation();
	void Initialize();
	void Select();
	static void __fastcall Animation(BYTE* lpModel, void* lpUnused, float (*lpBoneMatrix)[3][4], float fAnimationFrame, float fPriorFrame, WORD wPriorAction, const float* lpAngle, const float* lpHeadAngle, bool bParent, bool bTranslate);
	static void __fastcall TransformPosition(BYTE* lpModel, void* lpUnused, const float Matrix[3][4], const float* lpPosition, float* lpOutput, bool bTranslate);
	static void __fastcall TransformByObjectBone(BYTE* lpModel, void* lpUnused, float* lpOutput, BYTE* lpObject, int iBone, const float* lpRelative);

private:
	void Apply(bool bEnabled);
	static void QuaternionSlerp(const float* lpP, float* lpQ, float fBlend, float* lpOutput);
	static void QuaternionMatrix(const float* lpQuaternion, float Matrix[3][4]);

	bool m_bInitialized;
	bool m_bReady;
	MODEL_ANIMATION_HOOK m_Hooks[MAX_MODEL_ANIMATION_HOOKS];
};

extern CModelAnimation gModelAnimation;

#endif
