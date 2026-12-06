#ifndef MATHOPTIMIZER_H
#define MATHOPTIMIZER_H

#define MAX_ENGINE_MATH_PATCHES 13
#define MAX_ENGINE_MATH_HOOKS 4

// Local description of native table10EDFCF8:13 entries of24 bytes.
// Validate the full original body (9..48 bytes); replace/restore only the
// optimized length (1..25 bytes). These are code descriptors, not math types.
struct ENGINE_MATH_PATCH
{
	DWORD dwAddress;
	const BYTE* lpOriginalCode;
	DWORD dwOriginalLength;
	const BYTE* lpOptimizedCode;
	DWORD dwOptimizedLength;
	bool bValid;
};

// Native table10EDFE30: four function detours with five saved entry bytes.
struct ENGINE_MATH_HOOK
{
	DWORD dwAddress;
	DWORD dwDestination;
	BYTE OriginalEntry[5];
};

// Local owner of S22 free functions87F80/88040/87A80..87F7A; no RTTI/S5
// manager name was recovered. The four method names come from S5 ZzzMathLib.
// All inputs/outputs borrow the existing float[3] and float[3][4] contract;
// rotations are degrees, translation is in world units. Vector/matrix input
// and output remain sequential, as in the native routines (no alias buffer).
class CMathOptimizer
{
public:
	CMathOptimizer();
	void Initialize();
	void Select();
	static void __cdecl VectorRotate(const float* lpInput, const float Matrix[3][4], float* lpOutput);
	static void __cdecl VectorTransform(const float* lpInput, const float Matrix[3][4], float* lpOutput);
	static void __cdecl R_ConcatTransforms(const float Left[3][4], const float Right[3][4], float Output[3][4]);
	static void __cdecl AngleMatrix(const float* lpAngles, float Matrix[3][4]);

private:
	void Apply(bool bEnabled);

	bool m_bInitialized;
	ENGINE_MATH_PATCH m_Patches[MAX_ENGINE_MATH_PATCHES];
	ENGINE_MATH_HOOK m_Hooks[MAX_ENGINE_MATH_HOOKS];
};

extern CMathOptimizer gMathOptimizer;

#endif
