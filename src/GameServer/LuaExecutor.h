#ifndef LUAEXECUTOR_H
#define LUAEXECUTOR_H

#include <atomic>
#include <condition_variable>
#include <deque>
#include <functional>
#include <mutex>
#include <thread>
#include <vector>

// Native LuaManager TLS150 packet entry: recipient plus owned wire bytes.
// SDK also preserves CIOCP's Encrypt argument, which belongs to this server.
struct LUA_DEFERRED_PACKET
{
	int iUserIndex;
	bool bEncrypt;
	std::vector<BYTE> Data;
};

// SDK component of CLuaPlugin, not a second Lua state/manager/global.
// Native14034F6E0/34F400 serialize async work on context0;34EFE0/34F200
// send its packets after unlocking. This single-state SDK uses one task
// consumer and one sender, preserving that serialization without copying
// the dump's C++ thread/future ABI or creating additional plugin globals.
class CLuaExecutor
{
public:
	CLuaExecutor();
	~CLuaExecutor();
	void Start();
	void Stop();
	bool Submit(std::function<void()> Function);
	bool BeginBatch();
	void EndBatch(bool bOuter);
	static bool CapturePacket(int iUserIndex, const BYTE* lpData, DWORD dwSize, bool bEncrypt);

private:
	void RunTasks();
	void RunSender();
	static void SendPackets(std::vector<LUA_DEFERRED_PACKET>& Packets);

	std::mutex m_TaskLock;
	std::condition_variable m_TaskReady;
	std::deque<std::function<void()>> m_Tasks;
	std::atomic<bool> m_bRunning;
	std::thread m_Worker;
	std::mutex m_SendLock;
	std::condition_variable m_SendReady;
	std::deque<LUA_DEFERRED_PACKET> m_Packets;
	bool m_bSending;
	std::thread m_Sender;

	static thread_local CLuaExecutor* m_lpActive;
	static thread_local CLuaExecutor* m_lpWorker;
	static thread_local std::vector<LUA_DEFERRED_PACKET> m_Batch;
};

#endif
