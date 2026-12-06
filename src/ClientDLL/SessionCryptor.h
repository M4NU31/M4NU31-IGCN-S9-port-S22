//////////////////////////////////////////////////////////////////////
// SessionCryptor.h
// S22 C3/C4 packet encryption of the client (replaces the 9.5 fixed-key Rijndael CPacketEncrypt).
//
// dump IGC.dll 22.1.1.0 T4, RTTI names: CSessionCryptor (vftable 10E8BCD0), CCryptoModulus, AbstractCipher,
// ConcreteCipher<T,N>. Same algorithm as the GS port (GameServer\SessionCryptor.cpp, dump IGC.GameServer_R 140635630):
// - Two sessions per socket: the send manager (10FDB4B0) and the receive manager (10FDB48C). Both start from the fixed
//   key "eVOq2QRW5FS3tBU8fA24dHmTd3gqAXk9" (10E8BCA8).
// - The key is hashed (hash chosen from the key bytes) and the digest selects one of 16 Crypto++ block ciphers
//   (ECB, zero padding + one trailing byte with the padding size).
// - Each processed plain text feeds a 128 byte table (first byte always, bytes 1..7 when longer than 8);
//   every N packets (N = rekey interval of the cipher) the session is re-keyed with that table.
// - The client keys the sessions by SOCKET ([0x205DFE8] + 0x0C of the main), the GS by object index.
//////////////////////////////////////////////////////////////////////

#ifndef SESSIONCRYPTOR_H
#define SESSIONCRYPTOR_H

#include <map>

#define SESSION_CRYPTOR_KEY_TABLE_SIZE		0x80	// dump 10D813A0: re-key length
#define SESSION_CRYPTOR_MAX_WIRE_SIZE		0x1000	// Native Encrypt/Decrypt wire cap, including the padding-count byte.
#define SESSION_CRYPTOR_MAX_PLAIN_SIZE		0x1000	// decrypted size accepted 1..0x1000 (same check as the GS)

// dump RTTI AbstractCipher (vftable: [0] dtor, [1] SetKey, [2] Encrypt, [3] Decrypt; interval at +4)
class AbstractCipher
{
public:
	AbstractCipher() : m_iRekeyInterval(0) {}
	virtual ~AbstractCipher() {}

	virtual bool SetKey(const BYTE * lpKey, int iKeyLen) = 0;
	virtual int Encrypt(BYTE * lpDest, const BYTE * lpSource, int iSize) = 0;
	virtual int Decrypt(BYTE * lpDest, const BYTE * lpSource, int iSize) = 0;

	int GetRekeyInterval() { return this->m_iRekeyInterval; }	// dump 10D23290

protected:
	int m_iRekeyInterval;	// template value N of ConcreteCipher<T,N>, set by SetKey
};

// dump RTTI CCryptoModulus: cipher at +4, algorithm index at +8
class CCryptoModulus
{
public:
	CCryptoModulus();
	virtual ~CCryptoModulus();

	bool SetKey(const BYTE * lpKey, int iKeyLen);						// dump 10D23C90
	int Encrypt(BYTE * lpDest, const BYTE * lpSource, int iSize);		// dump 10D23210
	int Decrypt(BYTE * lpDest, const BYTE * lpSource, int iSize);		// dump 10D22DE0
	int GetRekeyInterval();												// dump 10D232A0

private:
	bool CreateCipher(int iAlgorithm, const BYTE * lpDigest, int iDigestLen);	// dump 10D238E0

	AbstractCipher * m_lpCipher;	// +0x04
	int m_iAlgorithm;				// +0x08 digest byte % 10
};

// dump 10D811F0: per socket session, 0x9C bytes
struct SESSION_CRYPTOR_DATA
{
	int iSendCount;		// +0x04 packets encrypted since the last re-key (starts at 1)
	int iRecvCount;		// +0x08 packets decrypted since the last re-key (starts at 1)
	BYTE btKeyTable[SESSION_CRYPTOR_KEY_TABLE_SIZE];	// +0x0C starts filled with 'c'
	CCryptoModulus Cipher;	// +0x90
};

// dump RTTI CSessionCryptor (vftable 10E8BCD0): std::map<int, session *> at +4, key std::string at +0x0C
class CSessionCryptor
{
public:
	CSessionCryptor();			// dump 10D80EA0
	virtual ~CSessionCryptor();	// dump 10D80F80

	bool Open(int iSocket);		// dump 10D811F0
	void Close(int iSocket);	// dump 10D81000

	int Encrypt(int iSocket, BYTE * lpDest, const BYTE * lpSource, int iSize);	// dump 10D81130
	int Decrypt(int iSocket, BYTE * lpDest, const BYTE * lpSource, int iSize);	// dump 10D81070

private:
	SESSION_CRYPTOR_DATA * Find(int iSocket);
	static void UpdateKeyTable(SESSION_CRYPTOR_DATA * lpSession, const BYTE * lpData, int iSize);	// dump 10D81450
	static void Rekey(SESSION_CRYPTOR_DATA * lpSession);	// dump 10D813A0

	std::map<int, SESSION_CRYPTOR_DATA *> m_mapSession;	// +0x04
	std::string m_strKey;								// +0x0C
};

extern CSessionCryptor g_SendSessionCryptor;	// dump 10FDB4B0, used by CProtocolParse::DataSend (C3/C4 encrypt)
extern CSessionCryptor g_RecvSessionCryptor;	// dump 10FDB48C, used by CProtocolParse::RecvParse (C3/C4 decrypt)

#endif
