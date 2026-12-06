//////////////////////////////////////////////////////////////////////
// ProtocolTranslate.h
// S22 mobile client head / sub codes. The mobile client uses its own codes: the GS translates them to the PC codes when it
// receives a C6 frame (Recv) and back to the mobile codes when it sends to a mobile client (Send).
//
// dump IGC.GameServer_R (22.1.1.0 T4), log tag "[ProtocolTranslate]", no RTTI:
// - Recv 140280E80: rows 1409BDAC0 (224), lookup 142B4E570, called by CIOCP::RecvDataParse (C6) after the decryption.
// - Send 140280C50: rows 1409BEFC0 (285), lookup 142B2DB60, called by CIOCP::DataSend (mobile client) before the encryption.
// Each lookup is a function static built on the first call; a code without row is left as it is.
//////////////////////////////////////////////////////////////////////

#ifndef PROTOCOLTRANSLATE_H
#define PROTOCOLTRANSLATE_H

#define PROTOCOL_TRANSLATE_NONE		0xFFFF	// lookup value of a code without row (the dump fills the tables with 0xFF)

// dump 1409BDAC0 / 1409BEFC0: one row, 0x18 bytes
struct PROTOCOL_TRANSLATE_INFO
{
	int iHead;				// +0x00 code as it comes (Recv: mobile, Send: PC), rows out of 0..255 are skipped
	int iSub;				// +0x04 sub code, -1 = row of the head alone
	int iToHead;			// +0x08 translated head
	int iToSub;				// +0x0C translated sub (-1 in the rows of the head alone)
	const char * szName;	// +0x10 name of the row, only used by the conflict logs
};

// dump 142B4E570 / 142B2DB60 (0x20A00 bytes)
class CProtocolTranslate
{
public:
	CProtocolTranslate(const char * szDirection, const PROTOCOL_TRANSLATE_INFO * lpInfo, int iCount);	// dump 140280EDE..14028104A (Recv) / 140280CAE..140280E1A (Send)

	bool Translate(BYTE * lpHead, BYTE * lpSub);	// dump 14028104F (Recv) / 140280E1F (Send): true when a code changed

private:
	WORD m_wHead[256];					// +0x00000 translated head by head
	WORD m_wSub[256][256];				// +0x00200 translated sub by [head][sub] (head before the translation)
	const char * m_szHeadName[256];		// +0x20200 name of the row that set m_wHead
};

bool ProtocolTranslateRecv(BYTE * lpHead, BYTE * lpSub);	// dump 140280E80
bool ProtocolTranslateSend(BYTE * lpHead, BYTE * lpSub);	// dump 140280C50

#endif
