#include "stdafx.h"
#include "Engine.h"
#include "Config.h"
#include "ModelLookup.h"
#include "HookManager.h"
#include "LuaConsole.h"
#include "MainModel.h"

CModelLookup gModelLookup;

static DWORD g_dwModelTrampoline = 0;

// S22 IGC_dump.dll tables10E8C440/10E8C538/10E8C558, validated by8A100.
// Each address below includes its checked native offset.
const MODEL_LOOKUP_SIGNATURE CModelLookup::m_Signatures[MAX_MODEL_LOOKUP_SIGNATURES] =
{
	{0x009FFE1A, {0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x2C, 0x89, 0x4D}, 8},
	{0x009FFE46, {0x3B, 0x54, 0x01, 0x20}, 4},
	{0x009FFE5C, {0x3B, 0x54, 0x01, 0x24}, 4},
	{0x009FFE7E, {0x8B, 0x44, 0x01, 0x2C}, 4},
	{0x009FFEA1, {0x3B, 0x82, 0xA0, 0x00, 0x00, 0x00}, 6},
	{0x009FFEDF, {0x24, 0x77, 0x00, 0x00}, 4},
	{0x009FFEE8, {0x0C, 0x7B, 0x00, 0x00}, 4},
	{0x009FFEF9, {0x83, 0xC1, 0x08}, 3},
	{0x009FFF36, {0x8B, 0x80, 0x1E, 0x02, 0x00, 0x00}, 6},
	{0x009FFF57, {0x0D, 0x7B, 0x00, 0x00}, 4},
	{0x009FFF60, {0xF5, 0x7E, 0x00, 0x00}, 4},
	{0x009FFF71, {0x83, 0xC1, 0x10}, 3},
	{0x009FFFCF, {0xF6, 0x7E, 0x00, 0x00}, 4},
	{0x009FFFD8, {0x7D, 0x86, 0x00, 0x00}, 4},
	{0x009FFFE9, {0x83, 0xC1, 0x18}, 3},
	{0x00C2E987, {0x55, 0x8B, 0xEC, 0x6A, 0xFF}, 5},
	{0x00C2E9BA, {0x83, 0xC1, 0x04}, 3},
	{0x01057836, {0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x0C}, 6},
	{0x01057842, {0xFF, 0x70, 0x5C}, 3},
	{0x01057864, {0x83, 0x78, 0x2C, 0x00}, 4},
	{0x01057881, {0x0F, 0xBF, 0x40, 0x22}, 4},
	{0x0105788A, {0x69, 0x45, 0xFC, 0x8C, 0x00, 0x00, 0x00}, 7},
	{0x010578B6, {0x83, 0xB8, 0x18, 0x03, 0x00, 0x00, 0x00}, 7},
};

// Local ownership for S22 IGC_dump.dll globals10FE1BC4..1BDC, sub_10D8A330.
CModelLookup::CModelLookup() : m_bInitialized(false), m_bReady(false), m_Hooks
{
	{MAIN_GET_MODEL_DATA, reinterpret_cast<DWORD>(&CModelLookup::GetModelData), {}},
	{MAIN_GET_MODEL, reinterpret_cast<DWORD>(&CModelLookup::GetModelHook), {}},
	{MAIN_GET_BONE_MATRIX, reinterpret_cast<DWORD>(&CModelLookup::GetBoneMatrix), {}},
}
{
}

// S22 IGC_dump.dll sub_10D8A330 and sub_10D8A100, preparation only.
// Selection is the separate820E0 step after Engine caches Optimize.
void CModelLookup::Initialize()
{
	if (this->m_bInitialized != false)
	{
		return;
	}

	this->m_bInitialized = true;

	for (int i = 0; i < MAX_MODEL_LOOKUP_SIGNATURES; i++)
	{
		const MODEL_LOOKUP_SIGNATURE* lpSignature = &this->m_Signatures[i];

		if (memcmp(reinterpret_cast<void*>(lpSignature->dwAddress), lpSignature->Expected, lpSignature->dwLength) != 0)
		{
			gLuaConsole.Add(LUA_CONSOLE_COLOR_ERROR, "[EngineLookup] lookups off: a routine is not the one they were written from");
			return;
		}
	}

	BYTE* lpTrampoline = reinterpret_cast<BYTE*>(VirtualAlloc(NULL, 10, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));

	if (lpTrampoline == NULL)
	{
		gLuaConsole.Add(LUA_CONSOLE_COLOR_ERROR, "[EngineLookup] lookups off: no memory for the model lookup's trampoline");
		return;
	}

	memcpy(lpTrampoline, reinterpret_cast<void*>(MAIN_GET_MODEL), 5);
	SetOp(reinterpret_cast<DWORD>(lpTrampoline + 5), ASM_JMP, MAIN_GET_MODEL + 5);
	DWORD dwOldProtect = 0;
	VirtualProtect(lpTrampoline, 10, PAGE_EXECUTE_READ, &dwOldProtect);
	FlushInstructionCache(GetCurrentProcess(), lpTrampoline, 10);
	g_dwModelTrampoline = reinterpret_cast<DWORD>(lpTrampoline);

	for (int i = 0; i < MAX_MODEL_LOOKUP_HOOKS; i++)
	{
		MODEL_LOOKUP_HOOK* lpHook = &this->m_Hooks[i];
		memcpy(lpHook->OriginalEntry, reinterpret_cast<void*>(lpHook->dwAddress), sizeof(lpHook->OriginalEntry));
	}

	this->m_bReady = true;
}

// S22 IGC_dump.dll sub_10D820E0: ready gate, cached Optimize, option
// and native82570 exclusion bit. Preparation alone does not select a path.
void CModelLookup::Select()
{
	if (this->m_bReady == false)
	{
		return;
	}

	this->Apply(gEngine.IsOptimizeEnabled() != false && g_Config.GetEngineLookup() != false && gEngine.IsFeatureAllowed(ENGINE_FEATURE_LOOKUP) != false);
}

// S22 IGC_dump.dll sub_10D8A470: install or restore all three entry points.
void CModelLookup::Apply(bool bEnabled)
{
	if (this->m_bReady == false)
	{
		return;
	}

	for (int i = 0; i < MAX_MODEL_LOOKUP_HOOKS; i++)
	{
		MODEL_LOOKUP_HOOK* lpHook = &this->m_Hooks[i];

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

// S22 IGC_dump.dll sub_10D8A0C0 (signed loader map) and the inline unsigned
// lower-bound traversal in sub_10D8A270. This helper borrows native nodes.
BYTE* CModelLookup::FindEntry(BYTE* lpMap, DWORD dwKey, bool bUnsigned)
{
	BYTE* lpHead = *reinterpret_cast<BYTE**>(lpMap);
	BYTE* lpEntry = lpHead;
	BYTE* lpNode = *reinterpret_cast<BYTE**>(lpHead + 4);

	while (*(lpNode + 13) == 0)
	{
		DWORD dwNodeKey = *reinterpret_cast<DWORD*>(lpNode + 16);
		bool bLess = (bUnsigned != false) ? dwNodeKey < dwKey : static_cast<int>(dwNodeKey) < static_cast<int>(dwKey);

		if (bLess != false)
		{
			lpNode = *reinterpret_cast<BYTE**>(lpNode + 8);
		}
		else
		{
			lpEntry = lpNode;
			lpNode = *reinterpret_cast<BYTE**>(lpNode);
		}
	}

	if (*(lpEntry + 13) != 0 || lpEntry == lpHead || *reinterpret_cast<DWORD*>(lpEntry + 16) != dwKey)
	{
		return NULL;
	}

	return lpEntry;
}

// S22 IGC_dump.dll sub_10D8A270 -> main_dump_SCY_Season22.exe.c sub_9FFE1A.
bool __fastcall CModelLookup::GetModelData(BYTE* lpManager, void* lpUnused, DWORD dwModel, BYTE** lpOutput)
{
	for (int i = 0; i < 8; i++)
	{
		BYTE* lpRange = lpManager + 0x20 + i * 16;
		DWORD dwFirst = *reinterpret_cast<DWORD*>(lpRange);
		DWORD dwLast = *reinterpret_cast<DWORD*>(lpRange + 4);

		if (dwModel > dwFirst && dwModel < dwLast)
		{
			BYTE** lpModels = *reinterpret_cast<BYTE***>(lpRange + 12);
			BYTE* lpModel = lpModels[dwModel - dwFirst];

			if (lpModel == NULL)
			{
				return false;
			}

			*lpOutput = (lpModel == *reinterpret_cast<BYTE**>(lpManager + 0xA0)) ? NULL : lpModel;
			return true;
		}
	}

	BYTE* lpMap = lpManager;
	const DWORD RangeFirst[3] = {30500, 31501, 32502};
	const DWORD RangeLast[3] = {31500, 32501, 34429};

	for (int i = 0; i < 3; i++)
	{
		if (dwModel >= RangeFirst[i] && dwModel <= RangeLast[i])
		{
			lpMap = lpManager + 8 + i * 8;
			break;
		}
	}

	BYTE* lpEntry = CModelLookup::FindEntry(lpMap, dwModel, true);

	if (lpEntry == NULL)
	{
		return false;
	}

	BYTE* lpModel = *reinterpret_cast<BYTE**>(lpEntry + 20);
	*lpOutput = lpModel;
	(*reinterpret_cast<DWORD*>(lpModel + 0x21E))++;
	return true;
}

// Local bridge helper for S22 IGC_dump.dll sub_10D8A250 -> sub_10D8A0C0.
BYTE* __cdecl CModelLookup::FindCachedModel(BYTE* lpManager, int iModel)
{
	return CModelLookup::FindEntry(lpManager + 4, static_cast<DWORD>(iModel), false);
}

// S22 IGC_dump.dll sub_10D8A250. Preserve caller registers on a cache miss
// and tail-jump through the original five-byte prologue trampoline; main's
// lazy loader keeps its implicit EBX/ESI/EDI inputs and original stack.
void __declspec(naked) CModelLookup::GetModelHook()
{
	__asm
	{
		MOV EDX,DWORD PTR SS:[ESP+4];
		PUSHFD;
		PUSHAD;
		MOV EAX,DWORD PTR SS:[ESP+12];
		PUSH DWORD PTR DS:[EAX+8];
		PUSH DWORD PTR SS:[ESP+28];
		CALL FindCachedModel;
		ADD ESP,8;
		MOV DWORD PTR SS:[ESP+28],EAX;
		POPAD;
		POPFD;
		TEST EAX,EAX;
		JZ LoadModel;
		MOV EAX,DWORD PTR DS:[EAX+20];
		RET 4;
LoadModel:
		JMP DWORD PTR DS:[g_dwModelTrampoline];
	}
}

// S22 IGC_dump.dll sub_10D8A180 -> main_dump_SCY_Season22.exe.c sub_1057836.
// The std::string uses the release main ABI; no alternate string layout.
float* __fastcall CModelLookup::GetBoneMatrix(BYTE* lpObject, void* lpUnused, const std::string& strName, bool bObjectMatrix)
{
	int iModel = *reinterpret_cast<int*>(lpObject + 0x5C);
	void* lpModels = ((void*(__cdecl*)())MAIN_GET_MODELS)();
	BYTE* lpModel = ((BYTE*(__thiscall*)(void*, int))MAIN_GET_MODEL)(lpModels, iModel);

	if (lpModel == NULL)
	{
		return NULL;
	}

	BYTE* lpBones = *reinterpret_cast<BYTE**>(lpModel + 0x2C);

	if (lpBones == NULL)
	{
		return NULL;
	}

	int iNumBones = *reinterpret_cast<short*>(lpModel + 0x22);
	const char* lpszName = strName.c_str();

	for (int i = 0; i < iNumBones; i++)
	{
		char* lpszBone = reinterpret_cast<char*>(lpBones + i * 0x8C);
		size_t iLength = 0;

		while (iLength < strName.size() && lpszBone[iLength] != 0 && lpszBone[iLength] == lpszName[iLength])
		{
			iLength++;
		}

		if (iLength != strName.size() || lpszBone[iLength] != 0)
		{
			continue;
		}

		BYTE* lpMatrices = (bObjectMatrix != false) ? *reinterpret_cast<BYTE**>(lpObject + 0x318) : NULL;
		lpMatrices = (lpMatrices != NULL) ? lpMatrices : reinterpret_cast<BYTE*>(MAIN_BONE_TRANSFORMS);
		return reinterpret_cast<float*>(lpMatrices + i * MAIN_BONE_MATRIX_BYTES);
	}

	return NULL;
}
