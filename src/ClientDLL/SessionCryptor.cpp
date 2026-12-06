//////////////////////////////////////////////////////////////////////
// SessionCryptor.cpp
// S22 C3/C4 packet encryption of the client - see SessionCryptor.h
#include "stdafx.h"
#define CRYPTOPP_ENABLE_NAMESPACE_WEAK 1
#include "..\Library\Cryptopp\sha.h"
#include "..\Library\Cryptopp\md4.h"
#include "..\Library\Cryptopp\md5.h"
#include "..\Library\Cryptopp\ripemd.h"
#include "..\Library\Cryptopp\3way.h"
#include "..\Library\Cryptopp\cast.h"
#include "..\Library\Cryptopp\rc5.h"
#include "..\Library\Cryptopp\rc6.h"
#include "..\Library\Cryptopp\mars.h"
#include "..\Library\Cryptopp\idea.h"
#include "..\Library\Cryptopp\gost.h"
#include "..\Library\Cryptopp\tea.h"
#include "..\Library\Cryptopp\twofish.h"
#include "..\Library\Cryptopp\des.h"
#include "..\Library\Cryptopp\skipjack.h"
#include "..\Library\Cryptopp\safer.h"
#include "SessionCryptor.h"

CSessionCryptor g_SendSessionCryptor;
CSessionCryptor g_RecvSessionCryptor;

// dump RTTI ConcreteCipher<T,N>: T = Crypto++ block cipher, N = re-key interval (packets).
// The 16 instantiations and their N are the same in the client and in the GS (RTTI ConcreteCipher@V<T>@CryptoPP@@$<N>).
// Key length = T::DEFAULT_KEYLENGTH, read from the zero filled digest buffer.
template <class T, int N>
class ConcreteCipher : public AbstractCipher
{
public:
	bool SetKey(const BYTE * lpKey, int iKeyLen)
	{
		this->m_Enc.SetKey(lpKey, T::DEFAULT_KEYLENGTH);
		this->m_Dec.SetKey(lpKey, T::DEFAULT_KEYLENGTH);
		this->m_iRekeyInterval = N;
		return true;
	}

	int Encrypt(BYTE * lpDest, const BYTE * lpSource, int iSize)
	{
		// All three native block-size variants cap the complete wire result at 0x1000.
		if (iSize >= SESSION_CRYPTOR_MAX_WIRE_SIZE)
		{
			return -1;
		}

		int iRemainder = iSize % T::BLOCKSIZE;
		int iPadding = (iRemainder != 0) ? (T::BLOCKSIZE - iRemainder) : 0;
		int iTotal = iSize + iPadding;

		if (iTotal >= SESSION_CRYPTOR_MAX_WIRE_SIZE)
		{
			return -1;
		}

		if (lpDest == NULL)
		{
			return iTotal + 1;
		}

		std::vector<BYTE> vtBuffer(iTotal, 0);

		// Empty plaintext emits only the zero padding-count byte; form no empty-vector reference.
		if (iSize != 0)
		{
			memcpy(&vtBuffer[0], lpSource, iSize);
		}

		for (int i = 0; i < iTotal; i += T::BLOCKSIZE)
		{
			this->m_Enc.ProcessBlock(&vtBuffer[i], &lpDest[i]);
		}

		lpDest[iTotal] = (BYTE)iPadding;
		return iTotal + 1;
	}

	int Decrypt(BYTE * lpDest, const BYTE * lpSource, int iSize)
	{
		if (iSize > SESSION_CRYPTOR_MAX_WIRE_SIZE || iSize % T::BLOCKSIZE != 1)
		{
			return -1;
		}

		if (lpSource[iSize - 1] >= T::BLOCKSIZE)
		{
			return -1;
		}

		int iPlain = iSize - lpSource[iSize - 1] - 1;

		if (lpDest == NULL)
		{
			return iPlain;
		}

		if ((unsigned int)(iPlain - 1) > (SESSION_CRYPTOR_MAX_PLAIN_SIZE - 1))
		{
			return -1;
		}

		BYTE btBuffer[SESSION_CRYPTOR_MAX_PLAIN_SIZE + T::BLOCKSIZE];

		for (int i = 0; i < iPlain; i += T::BLOCKSIZE)
		{
			this->m_Dec.ProcessBlock(&lpSource[i], &btBuffer[i]);
		}

		memcpy(lpDest, btBuffer, iPlain);
		return iPlain;
	}

private:
	typename T::Encryption m_Enc;
	typename T::Decryption m_Dec;
};

CCryptoModulus::CCryptoModulus()
{
	this->m_lpCipher = NULL;
	this->m_iAlgorithm = 0;
}

CCryptoModulus::~CCryptoModulus()
{
	if (this->m_lpCipher != NULL)
	{
		delete this->m_lpCipher;
		this->m_lpCipher = NULL;
	}
}

// dump 10D23C90: the key bytes choose a hash, one digest byte % 10 chooses the cipher, the digest is the cipher key
bool CCryptoModulus::SetKey(const BYTE * lpKey, int iKeyLen)
{
	BYTE btDigest[0x800];
	BYTE btSelect = lpKey[0];

	memset(btDigest, 0, sizeof(btDigest));

	if (iKeyLen >= 10)
	{
		btSelect = (BYTE)((((lpKey[0] ^ lpKey[1]) < (lpKey[2] % 3)) ? 1 : 0) | lpKey[3]);
		btSelect ^= lpKey[4];
	}

	int iDigestLen = 0;
	int iSelectByte = 0;

	// jump table 10D24744, index (btSelect % 11) - 1; out of range (btSelect % 11 == 0) -> default MD5 (10D2465F)
	switch ((btSelect % 11) - 1)
	{
		case 0:
			CryptoPP::SHA256().CalculateDigest(btDigest, lpKey, iKeyLen);
			iDigestLen = CryptoPP::SHA256::DIGESTSIZE;
			iSelectByte = 0;
			break;
		case 2:
			CryptoPP::SHA512().CalculateDigest(btDigest, lpKey, iKeyLen);
			iDigestLen = CryptoPP::SHA512::DIGESTSIZE;
			iSelectByte = 1;
			break;
		case 3:
			CryptoPP::SHA384().CalculateDigest(btDigest, lpKey, iKeyLen);
			iDigestLen = CryptoPP::SHA384::DIGESTSIZE;
			iSelectByte = 2;
			break;
		case 4:
			CryptoPP::Weak1::MD4().CalculateDigest(btDigest, lpKey, iKeyLen);
			iDigestLen = CryptoPP::Weak1::MD4::DIGESTSIZE;
			iSelectByte = 3;
			break;
		case 5:
			CryptoPP::Weak1::MD5().CalculateDigest(btDigest, lpKey, iKeyLen);
			iDigestLen = CryptoPP::Weak1::MD5::DIGESTSIZE;
			iSelectByte = 4;
			break;
		case 6:
			CryptoPP::RIPEMD160().CalculateDigest(btDigest, lpKey, iKeyLen);
			iDigestLen = CryptoPP::RIPEMD160::DIGESTSIZE;
			iSelectByte = 5;
			break;
		case 7:
			CryptoPP::RIPEMD320().CalculateDigest(btDigest, lpKey, iKeyLen);
			iDigestLen = CryptoPP::RIPEMD320::DIGESTSIZE;
			iSelectByte = 6;
			break;
		case 8:
			CryptoPP::RIPEMD128().CalculateDigest(btDigest, lpKey, iKeyLen);
			iDigestLen = CryptoPP::RIPEMD128::DIGESTSIZE;
			iSelectByte = 7;
			break;
		case 9:
			CryptoPP::RIPEMD256().CalculateDigest(btDigest, lpKey, iKeyLen);
			iDigestLen = CryptoPP::RIPEMD256::DIGESTSIZE;
			iSelectByte = 8;
			break;
		default:	// case 1 of the table is also the default label
			CryptoPP::Weak1::MD5().CalculateDigest(btDigest, lpKey, iKeyLen);
			iDigestLen = CryptoPP::Weak1::MD5::DIGESTSIZE;
			iSelectByte = 9;
			break;
	}

	this->m_iAlgorithm = btDigest[iSelectByte] % 10;

	return this->CreateCipher(this->m_iAlgorithm, btDigest, iDigestLen);
}

// dump 10D238E0 (same tables as the GS 140388BE0: algorithm % 10, then digest[0] & 7 for algorithm 9)
bool CCryptoModulus::CreateCipher(int iAlgorithm, const BYTE * lpDigest, int iDigestLen)
{
	if (this->m_lpCipher != NULL)
	{
		delete this->m_lpCipher;
		this->m_lpCipher = NULL;
	}

	switch (iAlgorithm % 10)
	{
		case 0:
			this->m_lpCipher = new ConcreteCipher<CryptoPP::TEA, 0x800>;
			break;
		case 1:
			this->m_lpCipher = new ConcreteCipher<CryptoPP::ThreeWay, 0x800>;
			break;
		case 2:
			this->m_lpCipher = new ConcreteCipher<CryptoPP::CAST128, 0x800>;
			break;
		case 4:
			this->m_lpCipher = new ConcreteCipher<CryptoPP::RC5, 0x800>;
			break;
		case 5:
			this->m_lpCipher = new ConcreteCipher<CryptoPP::RC6, 0x800>;
			break;
		case 6:
			this->m_lpCipher = new ConcreteCipher<CryptoPP::MARS, 0x800>;
			break;
		case 7:
			this->m_lpCipher = new ConcreteCipher<CryptoPP::IDEA, 0x800>;
			break;
		case 9:
			switch (lpDigest[0] & 7)
			{
				case 0:
					this->m_lpCipher = new ConcreteCipher<CryptoPP::Twofish, 8>;
					break;
				case 1:
					this->m_lpCipher = new ConcreteCipher<CryptoPP::DES, 8>;
					break;
				case 2:
					this->m_lpCipher = new ConcreteCipher<CryptoPP::DES_EDE2, 8>;
					break;
				case 3:
					this->m_lpCipher = new ConcreteCipher<CryptoPP::DES_EDE3, 0x20>;
					break;
				case 4:
					this->m_lpCipher = new ConcreteCipher<CryptoPP::DES_XEX3, 8>;
					break;
				case 5:
					this->m_lpCipher = new ConcreteCipher<CryptoPP::SKIPJACK, 0x20>;
					break;
				case 6:
					this->m_lpCipher = new ConcreteCipher<CryptoPP::SAFER_K, 8>;
					break;
				default:
					this->m_lpCipher = new ConcreteCipher<CryptoPP::SAFER_SK, 0x20>;
					break;
			}
			break;
		default:	// 3, 8 and the default label: GOST
			this->m_lpCipher = new ConcreteCipher<CryptoPP::GOST, 0x800>;
			break;
	}

	return this->m_lpCipher->SetKey(lpDigest, iDigestLen);
}

// dump 10D23210
int CCryptoModulus::Encrypt(BYTE * lpDest, const BYTE * lpSource, int iSize)
{
	if (this->m_lpCipher == NULL)
	{
		return -1;
	}

	return this->m_lpCipher->Encrypt(lpDest, lpSource, iSize);
}

// dump 10D22DE0
int CCryptoModulus::Decrypt(BYTE * lpDest, const BYTE * lpSource, int iSize)
{
	if (this->m_lpCipher == NULL)
	{
		return -1;
	}

	return this->m_lpCipher->Decrypt(lpDest, lpSource, iSize);
}

// dump 10D232A0
int CCryptoModulus::GetRekeyInterval()
{
	return (this->m_lpCipher != NULL) ? this->m_lpCipher->GetRekeyInterval() : 0;
}

// dump 10D80EA0
CSessionCryptor::CSessionCryptor()
{
	this->m_strKey.assign("eVOq2QRW5FS3tBU8fA24dHmTd3gqAXk9", 0x20);	// 10E8BCA8
}

// dump 10D80F80
CSessionCryptor::~CSessionCryptor()
{
	for (std::map<int, SESSION_CRYPTOR_DATA *>::iterator It = this->m_mapSession.begin(); It != this->m_mapSession.end(); ++It)
	{
		delete It->second;
	}

	this->m_mapSession.clear();
}

SESSION_CRYPTOR_DATA * CSessionCryptor::Find(int iSocket)
{
	std::map<int, SESSION_CRYPTOR_DATA *>::iterator It = this->m_mapSession.find(iSocket);

	return (It != this->m_mapSession.end()) ? It->second : NULL;
}

// dump 10D811F0: replaces any previous session of the socket
bool CSessionCryptor::Open(int iSocket)
{
	this->Close(iSocket);

	SESSION_CRYPTOR_DATA * lpSession = new SESSION_CRYPTOR_DATA;

	lpSession->iSendCount = 1;
	lpSession->iRecvCount = 1;
	memset(lpSession->btKeyTable, 'c', sizeof(lpSession->btKeyTable));

	lpSession->Cipher.SetKey((const BYTE *)this->m_strKey.c_str(), (int)this->m_strKey.size());

	this->m_mapSession[iSocket] = lpSession;
	return true;
}

// dump 10D81000
void CSessionCryptor::Close(int iSocket)
{
	std::map<int, SESSION_CRYPTOR_DATA *>::iterator It = this->m_mapSession.find(iSocket);

	if (It == this->m_mapSession.end())
	{
		return;
	}

	delete It->second;
	this->m_mapSession.erase(It);
}

// dump 10D81450: the plain text feeds the next key
void CSessionCryptor::UpdateKeyTable(SESSION_CRYPTOR_DATA * lpSession, const BYTE * lpData, int iSize)
{
	if (iSize == 0)
	{
		return;
	}

	lpSession->btKeyTable[lpData[0] & 0x7F] = lpData[0];

	if (iSize > 8)
	{
		for (int i = 1; i < 8; i++)
		{
			lpSession->btKeyTable[lpData[i] & 0x7F] = lpData[i];
		}
	}
}

// dump 10D813A0
void CSessionCryptor::Rekey(SESSION_CRYPTOR_DATA * lpSession)
{
	lpSession->Cipher.SetKey(lpSession->btKeyTable, SESSION_CRYPTOR_KEY_TABLE_SIZE);
}

// Native 10D81130 leaves queries unchanged, but actual calls advance/rekey
// even when the cipher returns failure. Retain that state contract.
int CSessionCryptor::Encrypt(int iSocket, BYTE * lpDest, const BYTE * lpSource, int iSize)
{
	SESSION_CRYPTOR_DATA * lpSession = this->Find(iSocket);

	if (lpSession == NULL)
	{
		return -1;
	}

	int iResult = lpSession->Cipher.Encrypt(lpDest, lpSource, iSize);

	if (lpDest == NULL)
	{
		return iResult;
	}

	if (lpSession->iSendCount == lpSession->Cipher.GetRekeyInterval())
	{
		UpdateKeyTable(lpSession, lpSource, iSize);
		Rekey(lpSession);
		lpSession->iSendCount = 1;
	}

	else
	{
		UpdateKeyTable(lpSession, lpSource, iSize);
		lpSession->iSendCount++;
	}

	return iResult;
}

// dump 10D81070
int CSessionCryptor::Decrypt(int iSocket, BYTE * lpDest, const BYTE * lpSource, int iSize)
{
	if (lpDest == NULL)
	{
		return -1;
	}

	SESSION_CRYPTOR_DATA * lpSession = this->Find(iSocket);

	if (lpSession == NULL)
	{
		return -1;
	}

	int iResult = lpSession->Cipher.Decrypt(lpDest, lpSource, iSize);

	if (iResult <= 0)
	{
		return iResult;
	}

	if (lpSession->iRecvCount == lpSession->Cipher.GetRekeyInterval())
	{
		UpdateKeyTable(lpSession, lpDest, iResult);
		Rekey(lpSession);
		lpSession->iRecvCount = 1;
	}

	else
	{
		UpdateKeyTable(lpSession, lpDest, iResult);
		lpSession->iRecvCount++;
	}

	return iResult;
}
