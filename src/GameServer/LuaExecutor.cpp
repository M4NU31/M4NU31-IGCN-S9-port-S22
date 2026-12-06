#include "stdafx.h"
#include "LuaExecutor.h"
#include "giocp.h"
#include "TLog.h"
#include <utility>

thread_local CLuaExecutor* CLuaExecutor::m_lpActive = NULL;
thread_local CLuaExecutor* CLuaExecutor::m_lpWorker = NULL;
thread_local std::vector<LUA_DEFERRED_PACKET> CLuaExecutor::m_Batch;

// Local lifecycle for the task/send queues of native LuaManager34F6E0.
CLuaExecutor::CLuaExecutor()
{
	#if(GAMESERVER_UPDATE>=2201)
	this->m_bRunning = false;
	this->m_bSending = false;
	#endif
}

// S22 IGC.GameServer_R_dump.exe sub_14034DAF0: stop before state teardown.
CLuaExecutor::~CLuaExecutor()
{
	#if(GAMESERVER_UPDATE>=2201)
	this->Stop();
	#endif
}

// Local thread construction for native sub_14034E5B0's async lifecycle.
// One consumer is sufficient for the SDK's sole mutex-protected plugin VM;
// calculation-script contexts remain owned by MULua and are not cloned here.
void CLuaExecutor::Start()
{
	#if(GAMESERVER_UPDATE>=2201)
	if (this->m_bRunning.exchange(true))
	{
		return;
	}

	this->m_bSending = true;
	this->m_Sender = std::thread(&CLuaExecutor::RunSender, this);
	this->m_Worker = std::thread(&CLuaExecutor::RunTasks, this);
	#endif
}

// S22 IGC.GameServer_R_dump.exe sub_14034ED30: stop accepting tasks,
// join active work, cancel the unstarted queue, then drain/join packet sending.
// No Lua-state or queue lock is held while joining either thread.
void CLuaExecutor::Stop()
{
	#if(GAMESERVER_UPDATE>=2201)
	{
		std::lock_guard<std::mutex> Lock(this->m_TaskLock);

		this->m_bRunning = false;
		this->m_Tasks.clear();
	}

	this->m_TaskReady.notify_all();

	if (this->m_Worker.joinable())
	{
		this->m_Worker.join();
	}

	{
		std::lock_guard<std::mutex> Lock(this->m_SendLock);

		this->m_bSending = false;
	}

	this->m_SendReady.notify_all();

	if (this->m_Sender.joinable())
	{
		this->m_Sender.join();
	}
	#endif
}

// S22 IGC.GameServer_R_dump.exe sub_14034F6E0: own the callback and its
// captures in FIFO storage, then wake the consumer; reject after shutdown.
bool CLuaExecutor::Submit(std::function<void()> Function)
{
	#if(GAMESERVER_UPDATE>=2201)
	{
		std::lock_guard<std::mutex> Lock(this->m_TaskLock);

		if (this->m_bRunning == false)
		{
			return false;
		}

		this->m_Tasks.push_back(std::move(Function));
	}

	this->m_TaskReady.notify_one();
	return true;
	#else
	return false;
	#endif
}

// S22 IGC.GameServer_R_dump.exe sub_1406242E0: nested calls reuse the
// active context/batch, rather than flushing while an outer Lua lock is held.
bool CLuaExecutor::BeginBatch()
{
	#if(GAMESERVER_UPDATE>=2201)
	if (CLuaExecutor::m_lpActive != NULL)
	{
		return false;
	}

	CLuaExecutor::m_Batch.clear();
	CLuaExecutor::m_lpActive = this;
	return true;
	#else
	return false;
	#endif
}

// S22 IGC.GameServer_R_dump.exe sub_1406242E0 sync flush /14034EFE0
// worker flush. The caller has already released the Lua mutex on this path.
void CLuaExecutor::EndBatch(bool bOuter)
{
	#if(GAMESERVER_UPDATE>=2201)
	if (bOuter == false)
	{
		return;
	}

	CLuaExecutor::m_lpActive = NULL;
	std::vector<LUA_DEFERRED_PACKET> Packets;

	Packets.swap(CLuaExecutor::m_Batch);

	if (CLuaExecutor::m_lpWorker == this)
	{
		{
			std::lock_guard<std::mutex> Lock(this->m_SendLock);

			for (LUA_DEFERRED_PACKET& Packet : Packets)
			{
				this->m_Packets.push_back(std::move(Packet));
			}
		}

		this->m_SendReady.notify_one();
	}
	else
	{
		CLuaExecutor::SendPackets(Packets);
	}
	#endif
}

// S22 IGC.GameServer_R_dump.exe sub_1402E1870 -> sub_1402E0130:
// active Lua TLS captures a copy before IOCP's lock/encryption/connection path.
bool CLuaExecutor::CapturePacket(int iUserIndex, const BYTE* lpData, DWORD dwSize, bool bEncrypt)
{
	#if(GAMESERVER_UPDATE>=2201)
	if (CLuaExecutor::m_lpActive == NULL)
	{
		return false;
	}

	LUA_DEFERRED_PACKET Packet{};

	Packet.iUserIndex = iUserIndex;
	Packet.bEncrypt = bEncrypt;
	Packet.Data.assign(lpData, lpData + dwSize);
	CLuaExecutor::m_Batch.push_back(std::move(Packet));
	return true;
	#else
	return false;
	#endif
}

// S22 IGC.GameServer_R_dump.exe sub_14034F400: pop under the task
// mutex, execute outside it under the callback's Lua lock, keep draining on
// callback failure. Jobs own their input bytes before the receiver returns.
void CLuaExecutor::RunTasks()
{
	#if(GAMESERVER_UPDATE>=2201)
	CLuaExecutor::m_lpWorker = this;

	while (true)
	{
		std::function<void()> Function;

		{
			std::unique_lock<std::mutex> Lock(this->m_TaskLock);

			this->m_TaskReady.wait(Lock, [this]()
			{
				return this->m_bRunning == false || this->m_Tasks.empty() == false;
			});

			if (this->m_bRunning == false)
			{
				break;
			}

			Function = std::move(this->m_Tasks.front());
			this->m_Tasks.pop_front();
		}

		try
		{
			Function();
		}
		catch (const std::exception& Exception)
		{
			g_Log.AddC(TColor::Red, "[Lua] Async callback failed: %s", Exception.what());
		}
	}

	CLuaExecutor::m_lpWorker = NULL;
	#endif
}

// S22 IGC.GameServer_R_dump.exe sub_14034F200: take one owned packet
// outside the send lock and enter ordinary IOCP only after Lua has unlocked.
void CLuaExecutor::RunSender()
{
	#if(GAMESERVER_UPDATE>=2201)
	while (true)
	{
		LUA_DEFERRED_PACKET Packet{};

		{
			std::unique_lock<std::mutex> Lock(this->m_SendLock);

			this->m_SendReady.wait(Lock, [this]()
			{
				return this->m_bSending == false || this->m_Packets.empty() == false;
			});

			if (this->m_Packets.empty())
			{
				return;
			}

			Packet = std::move(this->m_Packets.front());
			this->m_Packets.pop_front();
		}

		IOCP.DataSend(Packet.iUserIndex, Packet.Data.data(), static_cast<DWORD>(Packet.Data.size()), Packet.bEncrypt);
	}
	#endif
}

// Local IOCP adapter for native sync-flush1406242E0 after its VM unlock.
void CLuaExecutor::SendPackets(std::vector<LUA_DEFERRED_PACKET>& Packets)
{
	#if(GAMESERVER_UPDATE>=2201)
	for (LUA_DEFERRED_PACKET& Packet : Packets)
	{
		IOCP.DataSend(Packet.iUserIndex, Packet.Data.data(), static_cast<DWORD>(Packet.Data.size()), Packet.bEncrypt);
	}
	#endif
}
