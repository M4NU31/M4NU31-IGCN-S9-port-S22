//////////////////////////////////////////////////////////////////////
// MuCrypto.h
// S22 decryption of the encrypted data files (.xdc, "IGC File Encrypt"), dump IGC.dll 22.1.1.0 T4: RTTI MuCrypto
// (vftable 10E8A0B4), AbstractMuModulusCipher (10E8A0A0) and the 8 ConcreteMuModulusCipher<T, 0x2000> (10E8A0BC..10E8A148).
//
// ReadEncryptedFile (10D6F090) reads the whole file and gives it to MuCrypto::ModulusDecrypt (10D70CB0). The reader tail,
// ModulusDecrypt, InitModulusCrypto (10D711B0) and BlockDecrypt (10D70470) are virtualized; what they do was
// recovered by emulation (_port\tools\emu\t_xdc.py, model t_mucrypto.py, t_xdc_20261027.txt): the model gives the same
// bytes as the VM on the client CustomMonster.xdc / CustomMap.xdc (= the CustomMonster.xml / CustomMap.xml of the suite) and
// on 46 random files over every size boundary and algorithm byte. The cipher classes are native Crypto++ (ECB).
//
// Native keyed overload10D70A00 takes a non-null key and unsigned byte count: zero rejects,
// positive counts are capped at32 and shorter keys are zero-padded. Data under34 rejects. Affects only the first
// cipher; the second key still comes from the original file header. Common10D70CB0 uses
// the fixed32-byte key. ReadEncryptedFile's optional key is an SDK handoff of exactly32 bytes.
//
// File: byte 0 algorithm B, byte 1 algorithm A (& 7: TEA, ThreeWay, CAST128, RC5, RC6, MARS, IDEA, GOST), bytes 2..33
// the key of B encrypted by A, then the data. A (fixed key) decrypts in place up to three windows of W bytes
// (W = 0x400 rounded down to the block size): the middle one when the data is longer than 4 W, then the last W bytes and
// the bytes 2.. when it is longer than W; B (key = bytes 2..33 after that) decrypts the data rounded down to its block
// size; the34 header bytes are removed. No signature check: short data stays unchanged (common=true, keyed=false).
//////////////////////////////////////////////////////////////////////

#ifndef MUCRYPTO_H
#define MUCRYPTO_H

#include <vector>

#define MUCRYPTO_HEADER_SIZE		34		// dump 10D70CB0: algorithm bytes 0 / 1 + 32 key bytes, erased after the decryption
#define MUCRYPTO_KEY_SIZE			32		// dump 10D70CB0: length given to SetKey (each cipher takes its DEFAULT_KEYLENGTH)
#define MUCRYPTO_WINDOW_SIZE		0x400	// dump 10D70CB0: window of the first cipher, rounded down to its block size
#define MUCRYPTO_REKEY_INTERVAL		0x2000	// RTTI ConcreteMuModulusCipher<T, 0x2000>, stored at +0x04 by SetKey (not read)

// dump RTTI AbstractMuModulusCipher (vftable 10E8A0A0: [0] dtor 10D70420, [1] SetKey, [2] Encrypt, [3] Decrypt)
class AbstractMuModulusCipher
{
public:
	AbstractMuModulusCipher() : m_iRekeyInterval(0), m_iBlockSize(0) {}
	virtual ~AbstractMuModulusCipher() {}

	virtual bool SetKey(const BYTE* lpKey, int iKeyLen) = 0;
	virtual int Encrypt(const BYTE* lpSource, int iSize, BYTE* lpDest) = 0;
	virtual int Decrypt(const BYTE* lpSource, int iSize, BYTE* lpDest) = 0;

	int GetBlockSize() { return this->m_iBlockSize; }

protected:
	int m_iRekeyInterval;	// +0x04 template value N
	int m_iBlockSize;		// +0x08 T::BLOCKSIZE
};

// dump RTTI MuCrypto (vftable 10E8A0B4, 0x20 bytes): cipher at +0x04, critical section at +0x08
class MuCrypto
{
public:
	MuCrypto();				// dump 10D6FFC0
	virtual ~MuCrypto();	// dump 10D70450 -> 10D6FFF0

	bool InitModulusCrypto(DWORD dwAlgorithm, const BYTE* lpKey, int iKeyLen);	// dump 10D711B0 (virtualized)
	int BlockDecrypt(const BYTE* lpSource, int iSize, BYTE* lpDest);			// dump 10D70470 (virtualized)
	int GetBlockSize();															// dump 10D709F0
	bool ModulusDecrypt(std::vector<BYTE>& vtData);	// Native10D70CB0, fixed first key.
	bool ModulusDecrypt(std::vector<BYTE>& vtData, const BYTE* lpFileKey, unsigned int uiKeyLen);	// Native10D70A00, byte count as above.

private:
	AbstractMuModulusCipher* m_lpCipher;	// +0x04
	CRITICAL_SECTION m_Lock;				// +0x08
};

bool ReadEncryptedFile(const std::string& strPath, std::vector<BYTE>& vtData, const BYTE* lpFileKey = NULL);	// dump 10D6F090 (tail virtualized)

#endif
