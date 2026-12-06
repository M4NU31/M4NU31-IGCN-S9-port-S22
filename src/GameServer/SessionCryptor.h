//////////////////////////////////////////////////////////////////////
// SessionCryptor.h
// S22 C3/C4 packet encryption (replaces the 9.5 fixed-key Rijndael CPacketEncrypt).
//
// dump IGC.GameServer_R (22.1.1.0 T4), RTTI names: CSessionCryptor, CCryptoModulus, AbstractCipher,
// ConcreteCipher<T,N>, NSerialCheck.
//
// - Every connection owns two sessions: one in the receive manager (dump object 141F0B5D8) and one in the
//   send manager (141F0B610). Both start from the fixed key "eVOq2QRW5FS3tBU8fA24dHmTd3gqAXk9".
// - The key is hashed (hash chosen from the key bytes) and the digest selects one of 16 Crypto++ block ciphers
//   (ECB, zero padding + one trailing byte with the padding size).
// - Each processed plain text feeds a 128 byte table (first byte always, bytes 1..7 when longer than 8);
//   every N packets (N = rekey interval of the cipher) the session is re-keyed with that table.
//////////////////////////////////////////////////////////////////////

#ifndef SESSIONCRYPTOR_H
#define SESSIONCRYPTOR_H

#define SESSION_CRYPTOR_KEY_TABLE_SIZE		0x80	// dump 140635C40: re-key length
#define SESSION_CRYPTOR_MAX_PLAIN_SIZE		0x1000	// dump 14038A489: decrypted size accepted 1..0x1000

// dump RTTI AbstractCipher (vftable: [0] dtor, [1] SetKey, [2] Encrypt, [3] Decrypt; interval at +8)
class AbstractCipher
{
public:
	AbstractCipher() : m_iRekeyInterval(0) {}
	virtual ~AbstractCipher() {}

	virtual bool SetKey(const BYTE * lpKey, int iKeyLen) = 0;
	virtual int Encrypt(BYTE * lpDest, const BYTE * lpSource, int iSize) = 0;
	virtual int Decrypt(BYTE * lpDest, const BYTE * lpSource, int iSize) = 0;

	int GetRekeyInterval() { return this->m_iRekeyInterval; }	// dump 140388F50 -> +8

protected:
	int m_iRekeyInterval;	// +0x08 template value N of ConcreteCipher<T,N>, set by SetKey
};

// dump RTTI CCryptoModulus (vftable 140A12D88, 0x18 bytes: cipher at +8, algorithm index at +0x10)
class CCryptoModulus
{
public:
	CCryptoModulus();			// dump 140387E40
	virtual ~CCryptoModulus();	// dump 140387EA0

	bool SetKey(const BYTE * lpKey, int iKeyLen);						// dump 140387EE0
	int Encrypt(BYTE * lpDest, const BYTE * lpSource, int iSize);		// dump 140388EF0
	int Decrypt(BYTE * lpDest, const BYTE * lpSource, int iSize);		// dump 140388F20
	int GetRekeyInterval();												// dump 140388F50

private:
	bool CreateCipher(int iAlgorithm, const BYTE * lpDigest, int iDigestLen);	// dump 140388BE0

	AbstractCipher * m_lpCipher;	// +0x08
	int m_iAlgorithm;				// +0x10 digest byte % 10
};

// dump 140635730: per index session, 0xA8 bytes
struct SESSION_CRYPTOR_DATA
{
	int iSendCount;		// +0x04 packets encrypted since the last re-key (starts at 1)
	int iRecvCount;		// +0x08 packets decrypted since the last re-key (starts at 1)
	BYTE btKeyTable[SESSION_CRYPTOR_KEY_TABLE_SIZE];	// +0x0C starts filled with 'c'
	CCryptoModulus Cipher;	// +0x90
};

// dump RTTI CSessionCryptor (vftable 140A69868): std::map<int, session *> at +8, key std::string at +0x18
class CSessionCryptor
{
public:
	CSessionCryptor();			// dump 140635630
	virtual ~CSessionCryptor();	// dump 140635C60

	bool Open(int aIndex);	// dump 140635730
	void Close(int aIndex);	// dump 140635B20

	int Encrypt(int aIndex, BYTE * lpDest, const BYTE * lpSource, int iSize);	// dump 140635940
	int Decrypt(int aIndex, BYTE * lpDest, const BYTE * lpSource, int iSize);	// dump 140635A30

private:
	SESSION_CRYPTOR_DATA * Find(int aIndex);
	static void UpdateKeyTable(SESSION_CRYPTOR_DATA * lpSession, const BYTE * lpData, int iSize);	// dump 140635BC0
	static void Rekey(SESSION_CRYPTOR_DATA * lpSession);	// dump 140635C40

	std::map<int, SESSION_CRYPTOR_DATA *> m_mapSession;	// +0x08
	std::string m_strKey;								// +0x18
};

extern CSessionCryptor g_RecvSessionCryptor;	// dump 141F0B5D8, used by RecvDataParse (C3/C4 decrypt)
extern CSessionCryptor g_SendSessionCryptor;	// dump 141F0B610, used by DataSend (C3/C4 encrypt)

// dump RTTI NSerialCheck (vftable 140A4FA68), USER_DATA +0x11D68 (obj+0xE18 = m_PlayerData).
// C3/C4 packets carry one serial byte in front of the head code (inside the encrypted text):
// client -> GS must increase by one (first one 0), GS -> client is a counter starting at 0.
class NSerialCheck
{
public:
	NSerialCheck() { this->Reset(); }	// dump 140539FC0
	~NSerialCheck() {}					// dump 14053A020 (the dump class has a vftable; the port keeps it plain data)

	void Reset() { this->m_btRecvSerial = 0xFF; this->m_btSendSerial = 0x00; }	// dump 14053A030: word +8 = 0x00FF

	// dump 14053A040
	bool CheckRecvSerial(BYTE btSerial)
	{
		if ((BYTE)(this->m_btRecvSerial + 1) != btSerial)
		{
			return false;
		}

		this->m_btRecvSerial = btSerial;
		return true;
	}

	BYTE GetRecvSerial() { return this->m_btRecvSerial; }	// dump 1400AC870
	BYTE GetSendSerial() { return this->m_btSendSerial++; }	// dump 14053A060

private:
	BYTE m_btRecvSerial;	// +0x08
	BYTE m_btSendSerial;	// +0x09
};

#endif
