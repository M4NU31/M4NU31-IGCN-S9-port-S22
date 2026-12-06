#include "stdafx.h"
#include "ClientModelRegistry.h"
#include "HookManager.h"
#include "MainModel.h"
#include <cctype>

CClientModelRegistry gClientModelRegistry;

static DWORD g_dwOpenModelNameNext = 0x0106CADB;

// Local C++ bridge for native sub_10D2D7E0; the naked hook preserves all
// registers and the original main call's arguments/return address.
static void __cdecl RecordModelName(int iModel, const char* lpszPath, const char* lpszFile)
{
	gClientModelRegistry.Record(iModel, lpszPath, lpszFile);
}

// S22 IGC_dump.dll sub_10D2D7A0: parent model at EBP+8, path/file are
// the first two stack arguments to the existing BMD.Open call106CADB.
static void __declspec(naked) OpenModelNameHook()
{
	__asm
	{
		PUSHAD;
		PUSH DWORD PTR SS:[ESP + 0x28];
		PUSH DWORD PTR SS:[ESP + 0x28];
		PUSH DWORD PTR SS:[EBP + 8];
		CALL RecordModelName;
		ADD ESP, 0xC;
		POPAD;
		JMP DWORD PTR DS:[g_dwOpenModelNameNext];
	}
}

// S22 IGC_dump.dll sub_10D2D7C0: install before main models load.
void CClientModelRegistry::Init()
{
	SetOp(0x015FD408, ASM_CALL, reinterpret_cast<DWORD>(&OpenModelNameHook));
}

// S22 IGC_dump.dll sub_10D2D610: native CRT lowercase and slash conversion.
std::string CClientModelRegistry::Normalize(std::string Name)
{
	for (size_t i = 0; i < Name.size(); i++)
	{
		unsigned char btCharacter = static_cast<unsigned char>(Name[i]);

		Name[i] = (btCharacter == '/') ? '\\' : static_cast<char>(tolower(btCharacter));
	}

	return Name;
}

// S22 IGC_dump.dll sub_10D2D7E0: erase the old reverse binding only when
// it still belongs to this ID, then replace both maps with the new name.
void CClientModelRegistry::Record(int iModel, const char* lpszPath, const char* lpszFile)
{
	if (iModel >= MODEL_LUA_FIRST || lpszPath == NULL || lpszFile == NULL)
	{
		return;
	}

	std::string Name = CClientModelRegistry::Normalize(std::string(lpszPath) + lpszFile);
	std::unordered_map<int, std::string>::iterator Old = this->m_ModelToName.find(iModel);

	if (Old != this->m_ModelToName.end())
	{
		std::unordered_map<std::string, int>::iterator Reverse = this->m_NameToModel.find(Old->second);

		if (Reverse != this->m_NameToModel.end() && Reverse->second == iModel)
		{
			this->m_NameToModel.erase(Reverse);
		}
	}

	this->m_ModelToName[iModel] = Name;
	this->m_NameToModel[Name] = iModel;
}

// S22 IGC_dump.dll sub_10D2D690: name lookup only; absent returns-1.
int CClientModelRegistry::Find(const char* lpszName)
{
	std::string Name = CClientModelRegistry::Normalize(lpszName);
	std::unordered_map<std::string, int>::iterator Found = this->m_NameToModel.find(Name);

	return (Found == this->m_NameToModel.end()) ? -1 : Found->second;
}
