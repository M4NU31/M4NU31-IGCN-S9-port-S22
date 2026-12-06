//////////////////////////////////////////////////////////////////////
// PacketObfuscation.h
// S22 masking of the item data and of the join result sent to the client.
//
// dump IGC.GameServer_R (22.1.1.0 T4), no RTTI nor log tag: CIOCP::DataSend asks 140353260 for the head / sub of every
// packet (any client, before the C3/C4 or C6 encryption) and 1403532D0 masks the packet in place:
// - salt = rand() % 1000000 (ucrtbase rand, IAT 1408FF230);
// - digest = MD5 (WZMD5 140353DE0..140353FF0, the standard MD5) of the salt (4 bytes, 90:02) or of the salt + the first
//   3 bytes of the join key obj+0x1124 (m_dwJoinKey, the value the 90:02 sends);
// - packet[start + i] ^= digest[i % 16] for the masked bytes, then the salt (DWORD) goes right after them.
//
//	head:sub		masked		salt	dump
//	90:02			4..0x10		0x11	140353490 (digest of the salt alone)
//	41:00			4..0x15		0x16	140353590 (also C3:44 / C3:47, 4E:00, 71:11)
//	B7:any			3..0x15		0x16	1403536F0
//	D3:any			3..0x17		0x18	140353860
//	C3:01			4..0x17		0x18	1403539D0 (also 71:18)
//	4E:05			4..0x16		0x17	140353B40
//	F6:70 / F6:71	4..size-5	size-4	140353CB0 (size = byte 1 of the packet)
//
// The packets of the port keep the dump layouts, with the salt bytes reserved at their end (41:00 26 bytes, 4E:05 27,
// C3:44 / 47 26, 71:18 28, 90:02 21, F6:70 / 71 lists ending with 4 bytes).
//////////////////////////////////////////////////////////////////////

#ifndef PACKETOBFUSCATION_H
#define PACKETOBFUSCATION_H

#define PACKET_OBFUSCATION_SALT_MOD		1000000	// dump 1403534B7: rand() % 1000000
#define PACKET_OBFUSCATION_KEY_BYTES	3		// dump 1403535F5 / 140353604: bytes of the join key in the digest

bool PacketObfuscationCheck(BYTE btHead, BYTE btSub);							// dump 140353260
void PacketObfuscationApply(int aIndex, BYTE btHead, BYTE * lpMsg, int iSize);	// dump 1403532D0

#endif
