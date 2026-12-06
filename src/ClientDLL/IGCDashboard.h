#ifndef IGCDASHBOARD_H
#define IGCDASHBOARD_H

#include <atomic>
#include <thread>

#define DASHBOARD_VALUE_COUNT 8
#define DASHBOARD_VALUE_LENGTH 50
#define DASHBOARD_UPDATE_INTERVAL 650

#pragma pack(push, 8)
// DLL -> native Dashboard through a named, page-file-backed mapping. Original
// sub_10D366D0 allocates 920 bytes; sub_10D36A40 publishes every 650 ms.
// DWORD coordinates are map tiles, resource/level values are copied verbatim,
// and experience is UINT64. The main scene is published even outside the game;
// other values then keep their previous contents, as in the original.
struct IGC_DASHBOARD_DATA
{
	DWORD dwProcessId;
	int iScene;
	int iClass;
	int iMap;
	DWORD dwX;
	DWORD dwY;
	int iLevel;
	DWORD dwMaxLevel;
	int iMasterLevel;
	DWORD dwMaxMasterLevel;
	int iServerCode;
	char szName[11];
	int iLife;
	int iMaxLife;
	int iShield;
	int iMaxShield;
	int iMana;
	int iMaxMana;
	int iBP;
	int iMaxBP;
	UINT64 ui64Exp;
	UINT64 ui64NextExp;
	int iResets;
	BYTE btResetData[8];	// Original clears these eight bytes; downstream interpretation is not recovered.
	WCHAR szValue[DASHBOARD_VALUE_COUNT][DASHBOARD_VALUE_LENGTH];	// Original writes only the first WCHAR of each buffer to L'0'.
};
#pragma pack(pop)

// Original RTTI CIGCDashboard, vtable 10E86698, instance 10F98E74.
// ServerInfo Dashboard@IsNative owns this channel independently of Dashboard@Run,
// which belongs to the existing launcher. The zero-license path of sub_10D36940
// remains protected/unresolved; GameProtocol retains its previous omission there.
class CIGCDashboard
{
public:
	CIGCDashboard();
	virtual ~CIGCDashboard();

	void Init();
	void Start();	// Recovered nonzero-license branch of sub_10D36940 only.

private:
	void Cleanup();
	void Worker();
	void Publish();

	bool m_bInitialized;	// Mapping handle and view were both acquired.
	bool m_bStarted;		// Worker start is published before thread creation.
	HANDLE m_hMapping;		// Owned mapping handle, closed after joining the worker.
	IGC_DASHBOARD_DATA* m_lpData;	// Owned mapped view, never a copied main object.
	DWORD m_dwDataSize;		// Shared-memory bytes, 920 in the matching T4 contract.
	DWORD m_dwProcessId;		// Win32 process ID used in both the name and payload.
	std::thread* m_lpThread;	// Owned, joined and deleted by Cleanup.
	std::atomic<bool> m_bStop;	// Destructor requests stop; polling checks it each iteration.
};

extern CIGCDashboard gIGCDashboard;

#endif
