//////////////////////////////////////////////////////////////////////
// SessionCryptor.cpp
// S22 C3/C4 packet encryption - see SessionCryptor.h
#include "stdafx.h"
#include "SessionCryptor.h"

CSessionCryptor g_RecvSessionCryptor;
CSessionCryptor g_SendSessionCryptor;

// dump RTTI ConcreteCipher<T,N>: T = Crypto++ block cipher, N = re-key interval (packets).
// Key length = T::DEFAULT_KEYLENGTH, the same constant each dump SetKey passes to Crypto++ (TEA/CAST128/RC5/RC6/MARS/IDEA/
// Twofish/DES_EDE2/SAFER 16, ThreeWay 12, GOST 32, DES 8, DES_EDE3/DES_XEX3 24, SKIPJACK 10); bytes are read from the
// zero filled digest buffer, so a shorter digest is padded with zeros.
template <class T, int N>
class ConcreteCipher : public AbstractCipher
{
public:
	// dump e.g. GOST 14038A3D0, TEA 140389000, DES 14038A910
	bool SetKey(const BYTE * lpKey, int iKeyLen)
	{
		this->m_Enc.SetKey(lpKey, T::DEFAULT_KEYLENGTH);
		this->m_Dec.SetKey(lpKey, T::DEFAULT_KEYLENGTH);
		this->m_iRekeyInterval = N;
		return true;
	}

	// dump 140389060 (8 byte blocks), 140389C00 (16), 1403893F0 (ThreeWay, 12)
	int Encrypt(BYTE * lpDest, const BYTE * lpSource, int iSize)
	{
		int iRemainder = iSize % T::BLOCKSIZE;
		int iPadding = (iRemainder != 0) ? (T::BLOCKSIZE - iRemainder) : 0;
		int iTotal = iSize + iPadding;

		if (lpDest == NULL)
		{
			return iTotal + 1;
		}

		std::vector<BYTE> vtBuffer(iTotal, 0);

		memcpy(&vtBuffer[0], lpSource, iSize);

		for (int i = 0; i < iTotal; i += T::BLOCKSIZE)
		{
			this->m_Enc.ProcessBlock(&vtBuffer[i], &lpDest[i]);
		}

		lpDest[iTotal] = (BYTE)iPadding;
		return iTotal + 1;
	}

	// dump 14038A430 (GOST), 1403891C0 (TEA), 140389560 (ThreeWay)...
	int Decrypt(BYTE * lpDest, const BYTE * lpSource, int iSize)
	{
		if (iSize % T::BLOCKSIZE != 1)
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

// dump 140387E40
CCryptoModulus::CCryptoModulus()
{
	this->m_lpCipher = NULL;
	this->m_iAlgorithm = 0;
}

// dump 140387EA0
CCryptoModulus::~CCryptoModulus()
{
	if (this->m_lpCipher != NULL)
	{
		delete this->m_lpCipher;
		this->m_lpCipher = NULL;
	}
}

// dump 140387EE0: the key bytes choose a hash, one digest byte % 10 chooses the cipher, the digest is the cipher key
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

	// jump table 140388BB0, index (btSelect % 11) - 1; out of range (btSelect % 11 == 0) -> default MD5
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
		default:	// case 1 of the table is also the default label (140388A37)
			CryptoPP::Weak1::MD5().CalculateDigest(btDigest, lpKey, iKeyLen);
			iDigestLen = CryptoPP::Weak1::MD5::DIGESTSIZE;
			iSelectByte = 9;
			break;
	}

	this->m_iAlgorithm = btDigest[iSelectByte] % 10;

	return this->CreateCipher(this->m_iAlgorithm, btDigest, iDigestLen);
}

// dump 140388BE0: jump tables 140388E9C (algorithm % 10) and 140388EC4 (digest[0] & 7)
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
		default:	// 3, 8 and the default label (140388E5E): GOST
			this->m_lpCipher = new ConcreteCipher<CryptoPP::GOST, 0x800>;
			break;
	}

	return this->m_lpCipher->SetKey(lpDigest, iDigestLen);
}

// dump 140388EF0
int CCryptoModulus::Encrypt(BYTE * lpDest, const BYTE * lpSource, int iSize)
{
	if (this->m_lpCipher == NULL)
	{
		return -1;
	}

	return this->m_lpCipher->Encrypt(lpDest, lpSource, iSize);
}

// dump 140388F20
int CCryptoModulus::Decrypt(BYTE * lpDest, const BYTE * lpSource, int iSize)
{
	if (this->m_lpCipher == NULL)
	{
		return -1;
	}

	return this->m_lpCipher->Decrypt(lpDest, lpSource, iSize);
}

// dump 140388F50
int CCryptoModulus::GetRekeyInterval()
{
	return (this->m_lpCipher != NULL) ? this->m_lpCipher->GetRekeyInterval() : 0;
}

// dump 140635630
CSessionCryptor::CSessionCryptor()
{
	this->m_strKey.assign("eVOq2QRW5FS3tBU8fA24dHmTd3gqAXk9", 0x20);	// 140A69838
}

// dump 140635C60
CSessionCryptor::~CSessionCryptor()
{
	for (std::map<int, SESSION_CRYPTOR_DATA *>::iterator It = this->m_mapSession.begin(); It != this->m_mapSession.end(); ++It)
	{
		delete It->second;
	}

	this->m_mapSession.clear();
}

SESSION_CRYPTOR_DATA * CSessionCryptor::Find(int aIndex)
{
	std::map<int, SESSION_CRYPTOR_DATA *>::iterator It = this->m_mapSession.find(aIndex);

	return (It != this->m_mapSession.end()) ? It->second : NULL;
}

// dump 140635730: replaces any previous session of the index
bool CSessionCryptor::Open(int aIndex)
{
	this->Close(aIndex);

	SESSION_CRYPTOR_DATA * lpSession = new SESSION_CRYPTOR_DATA;

	lpSession->iSendCount = 1;
	lpSession->iRecvCount = 1;
	memset(lpSession->btKeyTable, 'c', sizeof(lpSession->btKeyTable));	// 140A755A0

	lpSession->Cipher.SetKey((const BYTE *)this->m_strKey.c_str(), (int)this->m_strKey.size());

	this->m_mapSession[aIndex] = lpSession;
	return true;
}

// dump 140635B20
void CSessionCryptor::Close(int aIndex)
{
	std::map<int, SESSION_CRYPTOR_DATA *>::iterator It = this->m_mapSession.find(aIndex);

	if (It == this->m_mapSession.end())
	{
		return;
	}

	delete It->second;
	this->m_mapSession.erase(It);
}

// dump 140635BC0: the plain text feeds the next key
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

// dump 140635C40
void CSessionCryptor::Rekey(SESSION_CRYPTOR_DATA * lpSession)
{
	lpSession->Cipher.SetKey(lpSession->btKeyTable, SESSION_CRYPTOR_KEY_TABLE_SIZE);
}

// dump 140635940
int CSessionCryptor::Encrypt(int aIndex, BYTE * lpDest, const BYTE * lpSource, int iSize)
{
	SESSION_CRYPTOR_DATA * lpSession = this->Find(aIndex);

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

// dump 140635A30
int CSessionCryptor::Decrypt(int aIndex, BYTE * lpDest, const BYTE * lpSource, int iSize)
{
	if (lpDest == NULL)
	{
		return -1;
	}

	SESSION_CRYPTOR_DATA * lpSession = this->Find(aIndex);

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
