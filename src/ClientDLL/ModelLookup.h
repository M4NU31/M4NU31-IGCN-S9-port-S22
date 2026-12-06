#ifndef MODELLOOKUP_H
#define MODELLOOKUP_H

#include <string>

#define MAX_MODEL_LOOKUP_SIGNATURES 23
#define MAX_MODEL_LOOKUP_HOOKS 3

// Original8A100/8A330 signature descriptors: offset, up to8 bytes and length.
// Each range belongs to one of three checked main functions. Native checks
// precede every detour; this is original behavior, not a new layout guard.
struct MODEL_LOOKUP_SIGNATURE
{
	DWORD dwAddress;
	BYTE Expected[8];
	DWORD dwLength;
};

// Three entry backups from10FE1BC4/1BCC/1BD4, restored by sub_10D8A470.
struct MODEL_LOOKUP_HOOK
{
	DWORD dwAddress;
	DWORD dwDestination;
	BYTE OriginalEntry[5];
};

// Local owner of S22 free8A0C0..8A4F6; no RTTI/S5 manager identity recovered.
// All models, maps, nodes and matrices remain main-owned. Borrowed map node:
// left/parent/right pointers0/4/8, nil BYTE13, key DWORD16, BMD*20 (decimal).
// Model manager has8 direct ranges at+20(hex), stride16, open bounds+0/+4,
// pointer table+12; placeholder BMD*+A0; maps+0/+8/+10/+18. Model-loader
// owner has its loaded map at+4. Bone names start at BMD.Bones+2C, stride8C;
// NumBones SHORT+22. OBJECT Type DWORD+5C and BoneTransform*+318 are borrowed.
class CModelLookup
{
public:
	CModelLookup();
	void Initialize();
	void Select();
	static bool __fastcall GetModelData(BYTE* lpManager, void* lpUnused, DWORD dwModel, BYTE** lpOutput);
	static void GetModelHook();
	static float* __fastcall GetBoneMatrix(BYTE* lpObject, void* lpUnused, const std::string& strName, bool bObjectMatrix);

private:
	static BYTE* FindEntry(BYTE* lpMap, DWORD dwKey, bool bUnsigned);
	static BYTE* __cdecl FindCachedModel(BYTE* lpManager, int iModel);
	void Apply(bool bEnabled);

	bool m_bInitialized;
	bool m_bReady;
	MODEL_LOOKUP_HOOK m_Hooks[MAX_MODEL_LOOKUP_HOOKS];
	static const MODEL_LOOKUP_SIGNATURE m_Signatures[MAX_MODEL_LOOKUP_SIGNATURES];
};

extern CModelLookup gModelLookup;

#endif
