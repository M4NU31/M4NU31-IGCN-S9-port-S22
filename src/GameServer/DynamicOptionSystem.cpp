#include "stdafx.h"
#include "DynamicOptionSystem.h"
#include "user.h"
#include "giocp.h"
#include "TLog.h"
#include "pugixml.hpp"
#include <sstream>

CDynamicOptionSystem g_DynamicOptionSystem;

// S22 IGC.GameServer_R_dump.exe sub_1402D84F0; Clear sub_1402D85C0 supplies deterministic defaults.
CDynamicOptionSystem::CDynamicOptionSystem()
{
	#if(GAMESERVER_UPDATE>=2201)
	this->Clear();
	#endif
}

// S22 IGC.GameServer_R_dump.exe sub_1402D8580; owned STL records release their storage.
CDynamicOptionSystem::~CDynamicOptionSystem()
{
}

// S22 IGC.GameServer_R_dump.exe sub_1402D85C0.
void CDynamicOptionSystem::Clear()
{
	#if(GAMESERVER_UPDATE>=2201)
	this->m_bEnabled = false;
	this->m_bItemsEnabled = false;
	this->m_iGetDisplay = 0;
	this->m_Item.clear();
	this->m_Jewel.clear();
	this->m_Pentagram.clear();
	this->m_Option.clear();
	#endif
}

// S22 IGC.GameServer_R_dump.exe sub_1402D8690: all four XML sections.
// No original XML was supplied. Missing/disabled files leave the optional system disabled.
void CDynamicOptionSystem::LoadFile(const char* lpszFile)
{
	#if(GAMESERVER_UPDATE>=2201)
	this->Clear();

	pugi::xml_document document;

	if (document.load_file(lpszFile).status != pugi::status_ok)
	{
		return;
	}

	pugi::xml_node root = document.child("DynamicOptionSystem");
	this->m_bEnabled = root.attribute("Enabled").as_bool();

	if (this->m_bEnabled == false)
	{
		return;
	}

	for (pugi::xml_node node = root.child("JewelAttributes").child("Jewel"); node; node = node.next_sibling())
	{
		DYNAMIC_OPTION_JEWEL info{};
		info.wItemType = (WORD)(node.attribute("Cat").as_int() * 512 + node.attribute("Index").as_int());
		info.btOptionIndex = (BYTE)node.attribute("OptionIndex").as_int();
		info.btMaxOptionLevel = (BYTE)node.attribute("MaxOptionLevel").as_int();
		info.iRate = node.attribute("Rate").as_int();
		info.iGetDisplay = node.attribute("Getdisplay").as_int();
		this->m_Jewel.push_back(info);
	}

	pugi::xml_node items = root.child("Items");
	this->m_bItemsEnabled = items.attribute("Enabled").as_bool();
	this->m_iGetDisplay = items.attribute("GetDisplay").as_int();
	int iRow = 0;

	for (pugi::xml_node node = items.child("Item"); node; node = node.next_sibling())
	{
		DYNAMIC_OPTION_ITEM info{};
		info.iCategory = node.attribute("Cat").as_int();
		info.iIndex = node.attribute("Index").as_int();
		info.btMinLevel = (BYTE)node.attribute("MinLevel").as_int();
		info.btExcellent = (BYTE)node.attribute("Excellent").as_int();
		info.btMaxArticle = (BYTE)node.attribute("MaxArticle").as_int();

		std::istringstream input(node.attribute("ID").as_string());
		std::string token;
		int iSlot = 0;

		try
		{
			while (iSlot < MAX_DYNAMIC_OPTION_SLOT && std::getline(input, token, ';'))
			{
				if (token.empty())
				{
					continue;
				}

				info.btOptionId[iSlot] = (BYTE)std::stoi(token);
				iSlot++;
			}
		}
		catch (const std::exception&)
		{
			// Local correction: malformed IDs must not leave an enabled, partially loaded configuration.
			g_Log.Add("[DynamicOptionSystem] Invalid ID list in Item row %d: %s", iRow, lpszFile);
			this->Clear();
			return;
		}

		// The original leaves omitted ID bytes indeterminate. Aggregate initialization makes them deterministic.
		this->m_Item.insert(std::make_pair(iRow, info));
		iRow++;
	}

	for (pugi::xml_node node = root.child("Pentagram").child("Item"); node; node = node.next_sibling())
	{
		DYNAMIC_OPTION_PENTAGRAM info{};
		info.wItemType = (WORD)(node.attribute("Cat").as_int() * 512 + node.attribute("Index").as_int());
		info.btMinLevel = (BYTE)node.attribute("MinLevel").as_int();
		info.btMaxLevel = (BYTE)node.attribute("MaxLevel").as_int();
		info.btErrtel = (BYTE)node.attribute("Errtel").as_int();

		for (int i = 0; i < MAX_DYNAMIC_OPTION_SLOT; i++)
		{
			char szAttribute[32];
			sprintf_s(szAttribute, "Cat%d", i + 1);
			int iCategory = node.attribute(szAttribute).as_int();
			sprintf_s(szAttribute, "Index%d", i + 1);
			info.Errtel[i].wItemType = (WORD)(iCategory * 512 + node.attribute(szAttribute).as_int());
			sprintf_s(szAttribute, "Rank%d", i + 1);
			info.Errtel[i].btRank = (BYTE)node.attribute(szAttribute).as_int();
			sprintf_s(szAttribute, "OptionNum%d", i + 1);
			info.Errtel[i].btOptionNum = (BYTE)node.attribute(szAttribute).as_int();
			sprintf_s(szAttribute, "Level%d", i + 1);
			info.Errtel[i].btLevel = (BYTE)node.attribute(szAttribute).as_int();
		}

		this->m_Pentagram.push_back(info);
	}

	for (pugi::xml_node node = root.child("OptionData").child("Option"); node; node = node.next_sibling())
	{
		DYNAMIC_OPTION_INFO info{};
		info.btId = (BYTE)node.attribute("Id").as_int();
		info.strName = node.attribute("Name").as_string();

		for (int i = 0; i < MAX_DYNAMIC_OPTION_LEVEL; i++)
		{
			char szAttribute[32];
			sprintf_s(szAttribute, "Level%dProbability", i + 1);
			info.iProbability[i] = node.attribute(szAttribute).as_int();
			sprintf_s(szAttribute, "Level%dValue", i + 1);
			info.iValue[i] = node.attribute(szAttribute).as_int();
		}

		this->m_Option.push_back(info);
	}

	g_Log.Add("[DynamicOptionSystem] File loaded");
	#endif
}

// S22 IGC.GameServer_R_dump.exe sub_1402DA130.
bool CDynamicOptionSystem::IsEnabled() const
{
	#if(GAMESERVER_UPDATE>=2201)
	return this->m_bEnabled;
	#else
	return false;
	#endif
}

// S22 IGC.GameServer_R_dump.exe sub_1402D9AE0, called from sub_1403B4B98 at 1403B4F47.
void CDynamicOptionSystem::GCSendOptions(int aIndex)
{
	#if(GAMESERVER_UPDATE>=2201)
	if (this->m_bEnabled == false || ObjectMaxRange(aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	BYTE buffer[sizeof(PMSG_DYNAMIC_OPTION_LIST_SEND) + INVENTORY_SIZE * sizeof(PMSG_DYNAMIC_OPTION_ITEM_SEND)]{};
	PMSG_DYNAMIC_OPTION_LIST_SEND pMsg{};
	int iSize = sizeof(pMsg);

	for (int i = 0; i < INVENTORY_SIZE; i++)
	{
		CItem* lpItem = &lpObj->pInventory[i];

		if (lpItem->IsItem() == FALSE || lpItem->m_bItemExist == false || lpItem->HasCustomOptions() == false)
		{
			continue;
		}

		PMSG_DYNAMIC_OPTION_ITEM_SEND entry{};
		entry.btPosition = (BYTE)i;
		memcpy(entry.btOptionData, lpItem->m_CustomOptionData, sizeof(entry.btOptionData));
		entry.wItemType = (WORD)lpItem->m_Type;
		memcpy(buffer + iSize, &entry, sizeof(entry));
		iSize += sizeof(entry);
		pMsg.btCount++;
	}

	pMsg.header.set((LPBYTE)&pMsg, 0xFA, 0xC0, iSize);
	pMsg.header.c = 0xC4;
	memcpy(buffer, &pMsg, sizeof(pMsg));
	IOCP.DataSend(aIndex, buffer, iSize);
	#endif
}

// S22 IGC.GameServer_R_dump.exe sub_1402D9C20; caller sub_1405D7090 at 1405D9161.
void CDynamicOptionSystem::GCSendItemMove(int aIndex, BYTE btSourcePosition, BYTE btTargetPosition, BYTE btSourceWindow, BYTE btTargetWindow)
{
	#if(GAMESERVER_UPDATE>=2201)
	PMSG_DYNAMIC_OPTION_MOVE_SEND pMsg{};
	pMsg.header.set((LPBYTE)&pMsg, 0xFA, 0xC1, sizeof(pMsg));
	pMsg.btSourcePosition = btSourcePosition;
	pMsg.btTargetPosition = btTargetPosition;
	pMsg.btSourceWindow = btSourceWindow;
	pMsg.btTargetWindow = btTargetWindow;
	IOCP.DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
	#endif
}
