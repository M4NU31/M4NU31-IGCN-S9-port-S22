//////////////////////////////////////////////////////////////////////
// PacketObfuscation.cpp
// S22 masking of the item data and of the join result - see PacketObfuscation.h
#include "stdafx.h"
#include "PacketObfuscation.h"
#include "user.h"
#include "TLog.h"

// local integration of 140353490 / 140353590 / 1403536F0 / 140353860 / 1403539D0 / 140353B40 (same code, unrolled in the
// dump with its own start and count): masks iCount bytes from iStart and writes the salt after them. Local guard: the
// dump writes without checking the size; a packet of the port shorter than the salt end is logged and left as it is
static void PacketObfuscationMask(int aIndex, BYTE * lpMsg, int iSize, int iStart, int iCount, bool bJoinKey)
{
	if (iStart + iCount + (int)sizeof(DWORD) > iSize)
	{
		g_Log.AddC(TColor::Red, "[PacketObfuscation] packet %02X:%02X of %d bytes is shorter than its salt end %d (%d)", lpMsg[2], lpMsg[3],
			iSize, iStart + iCount + (int)sizeof(DWORD), aIndex);
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	int iSalt = rand() % PACKET_OBFUSCATION_SALT_MOD;

	BYTE btInput[sizeof(int) + PACKET_OBFUSCATION_KEY_BYTES];
	memcpy(&btInput[0], &iSalt, sizeof(int));
	memcpy(&btInput[sizeof(int)], &lpObj->m_dwJoinKey, PACKET_OBFUSCATION_KEY_BYTES);

	BYTE btDigest[CryptoPP::Weak1::MD5::DIGESTSIZE];
	CryptoPP::Weak1::MD5().CalculateDigest(btDigest, btInput, (bJoinKey == true) ? sizeof(btInput) : sizeof(int));

	for (int i = 0; i < iCount; i++)
	{
		lpMsg[iStart + i] ^= btDigest[i % CryptoPP::Weak1::MD5::DIGESTSIZE];
	}

	memcpy(&lpMsg[iStart + iCount], &iSalt, sizeof(int));
}

// dump 140353CB0 (F6:70 / F6:71 MuQuest lists): the size is byte 1 of the packet; the bytes 4..size-1 are masked and then
// the salt replaces the last 4 of them. Local guard: a size below 4 or over the sent size is logged and left as it is
static void PacketObfuscationMaskTail(int aIndex, BYTE * lpMsg, int iSize)
{
	int iPacketSize = lpMsg[1];

	if (iPacketSize < (int)sizeof(DWORD) || iPacketSize > iSize)
	{
		g_Log.AddC(TColor::Red, "[PacketObfuscation] packet %02X:%02X has a size of %d bytes (sent %d) (%d)", lpMsg[2], lpMsg[3], iPacketSize, iSize, aIndex);
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	int iSalt = rand() % PACKET_OBFUSCATION_SALT_MOD;

	BYTE btInput[sizeof(int) + PACKET_OBFUSCATION_KEY_BYTES];
	memcpy(&btInput[0], &iSalt, sizeof(int));
	memcpy(&btInput[sizeof(int)], &lpObj->m_dwJoinKey, PACKET_OBFUSCATION_KEY_BYTES);

	BYTE btDigest[CryptoPP::Weak1::MD5::DIGESTSIZE];
	CryptoPP::Weak1::MD5().CalculateDigest(btDigest, btInput, sizeof(btInput));

	for (int i = 0; i < iPacketSize - 4; i++)
	{
		lpMsg[4 + i] ^= btDigest[i % CryptoPP::Weak1::MD5::DIGESTSIZE];
	}

	memcpy(&lpMsg[iPacketSize - 4], &iSalt, sizeof(int));
}

// dump 140353260: head / sub of the packets that are masked (the sub is byte 3 of a C1 / C3, byte 4 of a C2 / C4)
bool PacketObfuscationCheck(BYTE btHead, BYTE btSub)
{
	switch (btHead)
	{
		case 0x90:
			return btSub == 0x02;

		case 0x41:
			return btSub == 0x00;

		case 0xF6:
			return btSub == 0x70 || btSub == 0x71;

		case 0xC3:
			return btSub == 0x01 || btSub == 0x44 || btSub == 0x47;

		case 0x71:
			return btSub == 0x11 || btSub == 0x18;

		case 0x4E:
			return btSub == 0x00 || btSub == 0x05;

		case 0xB7:
			return true;
	}

	return btHead == 0xD3;
}

// dump 1403532D0: as the dump the sub is always read at byte 3 and the offsets are those of a C1 packet. iSize = size sent
// (local guards of the masks)
void PacketObfuscationApply(int aIndex, BYTE btHead, BYTE * lpMsg, int iSize)
{
	switch (btHead)
	{
		case 0x90:	// dump 140353301
			if (lpMsg[3] == 0x02)
			{
				PacketObfuscationMask(aIndex, lpMsg, iSize, 4, 13, false);	// dump 140353490
			}
			break;

		case 0x41:	// dump 140353314
			if (lpMsg[3] == 0x00)
			{
				PacketObfuscationMask(aIndex, lpMsg, iSize, 4, 18, true);	// dump 140353590
			}
			break;

		case 0xB7:	// dump 140353327
			PacketObfuscationMask(aIndex, lpMsg, iSize, 3, 19, true);	// dump 1403536F0
			break;

		case 0xD3:	// dump 14035332F
			PacketObfuscationMask(aIndex, lpMsg, iSize, 3, 21, true);	// dump 140353860
			break;

		case 0xC3:	// dump 140353337
			if (lpMsg[3] == 0x01)
			{
				PacketObfuscationMask(aIndex, lpMsg, iSize, 4, 20, true);	// dump 1403539D0
			}

			else if (lpMsg[3] == 0x44 || lpMsg[3] == 0x47)
			{
				PacketObfuscationMask(aIndex, lpMsg, iSize, 4, 18, true);	// dump 140353590
			}
			break;

		case 0x4E:	// dump 140353358
			if (lpMsg[3] == 0x00)
			{
				PacketObfuscationMask(aIndex, lpMsg, iSize, 4, 18, true);	// dump 140353590
			}

			else if (lpMsg[3] == 0x05)
			{
				PacketObfuscationMask(aIndex, lpMsg, iSize, 4, 19, true);	// dump 140353B40
			}
			break;

		case 0x71:	// dump 140353375
			if (lpMsg[3] == 0x11)
			{
				PacketObfuscationMask(aIndex, lpMsg, iSize, 4, 18, true);	// dump 140353590
			}

			else if (lpMsg[3] == 0x18)
			{
				PacketObfuscationMask(aIndex, lpMsg, iSize, 4, 20, true);	// dump 1403539D0
			}
			break;

		case 0xF6:	// dump 140353392
			if (lpMsg[3] == 0x70 || lpMsg[3] == 0x71)
			{
				PacketObfuscationMaskTail(aIndex, lpMsg, iSize);	// dump 140353CB0
			}
			break;
	}
}
