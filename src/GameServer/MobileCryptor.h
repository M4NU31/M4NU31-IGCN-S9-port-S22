//////////////////////////////////////////////////////////////////////
// MobileCryptor.h
// S22 mobile client packet encryption (C6 frames).
//
// dump IGC.GameServer_R (22.1.1.0 T4), log tag "[MobileCrypto]", no RTTI: two global std::map<int, session *>, receive
// 1410AE660 and send 1410AE670 (constructed by 14007B5B0 / 14007B5D0).
// - A client verified as MOBILE by the 0xFB handshake drops its C3/C4 sessions and gets one session per direction
//   (GameProtocol::CGPlatformHandshake 14027FE28): random AES-256 key and IV, sent to it in the 99 byte 0xFB packet
//   (GameProtocol::GCSendMobileCryptoKey 14027FF10).
// - Every packet between the GS and that client travels as C6 [size H][size L][cipher text]; the plain text is
//   [C1 | C2][serial][head][body] with the mobile head / sub codes (ProtocolTranslate.h).
// - AES-256-CBC (the dump uses CryptoAPI, PROV_RSA_AES / CALG_AES_256 / CRYPT_MODE_CBC, without its padding), PKCS7
//   padding done by hand; the IV of the next packet is the last cipher block of the previous one.
//////////////////////////////////////////////////////////////////////

#ifndef MOBILECRYPTOR_H
#define MOBILECRYPTOR_H

#define MOBILE_CRYPTOR_KEY_SIZE		32	// dump 1400BF3CE: AES-256 key
#define MOBILE_CRYPTOR_IV_SIZE		16	// dump 1400BF415
#define MOBILE_CRYPTOR_BLOCK_SIZE	16	// dump 1400BF67C / 1400BF811: input of Decrypt aligned, padding 1..16

// dump 1400BF3AC: per index session, 0x40 bytes
struct MOBILE_CRYPTOR_DATA
{
	BYTE btKey[MOBILE_CRYPTOR_KEY_SIZE];	// +0x00 AES-256 key
	BYTE btIV[MOBILE_CRYPTOR_IV_SIZE];		// +0x20 IV of the next packet (CBC chained across packets)
	BYTE btFirstIV[MOBILE_CRYPTOR_IV_SIZE];	// +0x30 copy of the IV made by Open (no reader found in the dump)
};

class CMobileCryptor
{
public:
	CMobileCryptor();
	~CMobileCryptor();	// dump 1400BF230 (atexit 1408F8820 / 1408F8830)

	bool Open(int aIndex);	// dump 1400BF390
	void Close(int aIndex);	// dump 1400BF510

	bool GetKey(int aIndex, BYTE * lpKey, BYTE * lpIV);	// dump 1400BF5B0

	int Encrypt(int aIndex, BYTE * lpDest, const BYTE * lpSource, int iSize);	// dump 1400BF5F0 + 1400BF6D0 (send object)
	int Decrypt(int aIndex, BYTE * lpDest, const BYTE * lpSource, int iSize);	// dump 1400BF650 + 1400BF940 (receive object)

private:
	MOBILE_CRYPTOR_DATA * Find(int aIndex);	// dump 1400BF350

	std::map<int, MOBILE_CRYPTOR_DATA *> m_mapSession;
};

extern CMobileCryptor g_MobileRecvCryptor;	// dump 1410AE660, used by RecvDataParse (C6 decrypt)
extern CMobileCryptor g_MobileSendCryptor;	// dump 1410AE670, used by DataSend (C6 encrypt)

#endif
