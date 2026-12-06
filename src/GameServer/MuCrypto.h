//////////////////////////////////////////////////////////////////////
// MuCrypto.h
// S22 decryption of the IGC File Encrypt files (.lsc scripts of LoadEncryptedScript). The GS dump has the class of the client
// IGC.dll: RTTI MuCrypto / AbstractMuModulusCipher / ConcreteMuModulusCipher<T, 0x2000>, ctor 140272710 (vftable, the critical
// section at +0x10, the cipher at +0x08 cleared) and ModulusDecrypt 140272C50 (EnterCriticalSection, then virtualized at
// 140272C8A; the emulation stops in its VM, scratchpad emu/t_lsc.py). The scheme is the one recovered from the client DLL
// (zSources/ClientDLL/MuCrypto.cpp, 10D70CB0) and checked on the suite Client Patch Data\Custom\Scripts\ExpToolTip.lsc, which
// decrypts to its ExpToolTip.lua byte for byte.
//
// File: byte 0 algorithm B, byte 1 algorithm A (& 7: TEA, ThreeWay, CAST128, RC5, RC6, MARS, IDEA, GOST), bytes 2..33 the key of
// B encrypted by A, then the data. A (fixed key) decrypts in place up to three windows of W bytes (W = 0x400 rounded down to the
// block size): the middle one when the data is longer than 4 W, then the last W bytes and the bytes 2.. when it is longer than
// W; B (key = bytes 2..33 after that) decrypts the data rounded down to its block size; the 34 header bytes are removed.
//////////////////////////////////////////////////////////////////////

#ifndef MUCRYPTO_H
#define MUCRYPTO_H

#include <vector>

#define MUCRYPTO_HEADER_SIZE		34		// algorithm bytes 0 / 1 + 32 key bytes, erased after the decryption
#define MUCRYPTO_KEY_SIZE			32		// length given to SetKey (each cipher takes its DEFAULT_KEYLENGTH)
#define MUCRYPTO_WINDOW_SIZE		0x400	// window of the first cipher, rounded down to its block size
#define MUCRYPTO_REKEY_INTERVAL		0x2000	// RTTI ConcreteMuModulusCipher<T, 0x2000> (not read)

class AbstractMuModulusCipher
{
public:
	AbstractMuModulusCipher() : m_iRekeyInterval(0), m_iBlockSize(0) {}
	virtual ~AbstractMuModulusCipher() {}

	virtual bool SetKey(const BYTE* lpKey, int iKeyLen) = 0;
	virtual int Decrypt(const BYTE* lpSource, int iSize, BYTE* lpDest) = 0;

	int GetBlockSize() { return this->m_iBlockSize; }

protected:
	int m_iRekeyInterval;
	int m_iBlockSize;
};

class MuCrypto
{
public:
	MuCrypto();				// dump 140272710
	virtual ~MuCrypto();

	bool ModulusDecrypt(std::vector<BYTE>& vtData);	// dump 140272C50 (virtualized)

private:
	bool InitModulusCrypto(DWORD dwAlgorithm, const BYTE* lpKey, int iKeyLen);
	int BlockDecrypt(const BYTE* lpSource, int iSize, BYTE* lpDest);
	int GetBlockSize();

	AbstractMuModulusCipher* m_lpCipher;	// +0x08
	CRITICAL_SECTION m_Lock;				// +0x10
};

#endif
