//////////////////////////////////////////////////////////////////////
// Base.h
// S22: "base" library of the IGC suite (same code as in the ConnectServer S22). In the DataServer dump:
// RTTI .?AV...@base@@, code 140001B20..140004800 (Mutex 140001BF0, LogFile 140002040, CLogView 140003680, Logger 140003140).
// Addresses in the comments below are those of the ConnectServer S22 dump (same code).
// Classes and hierarchy as the RTTI of the dump:
//   Noncopyable, Lockable, Mutex : Lockable, PanicError, ScopedLock : Noncopyable, Atomic<long>,
//   Thread : Noncopyable, Queue<T, Mutex> : Noncopyable, LogFile, Logger : Thread, CLogView.
#ifndef BASE_H
#define BASE_H

#pragma once

#include <string>
#include <deque>
#include <list>
#include <map>

namespace base
{
	// vtable 140306B08
	class Noncopyable
	{
	public:
		Noncopyable();
		virtual ~Noncopyable();

	private:
		Noncopyable(const Noncopyable &);
		Noncopyable & operator=(const Noncopyable &);
	};

	// vtable 140306AB8 (0x28 bytes: vtable + std::string)
	class PanicError
	{
	public:
		PanicError(const std::string & strMessage) : m_strMessage(strMessage) {}
		virtual ~PanicError() {}

		const char * What() const { return this->m_strMessage.c_str(); }

	private:
		std::string m_strMessage;
	};

	// vtable 140306A98: destructor + 2 pure virtuals
	class Lockable
	{
	public:
		virtual ~Lockable();
		virtual void Lock() = 0;
		virtual void Unlock() = 0;
	};

	// vtable 140306A78 (0x30 bytes), 14007B190: InitializeCriticalSectionAndSpinCount(4000)
	class Mutex : public Lockable
	{
	public:
		Mutex();
		virtual ~Mutex();
		virtual void Lock();	// 14007B2D0
		virtual void Unlock();	// 14007B2E0

	private:
		CRITICAL_SECTION m_cs;
	};

	// vtable 140306AE8
	class ScopedLock : public Noncopyable
	{
	public:
		ScopedLock(Lockable & lock);
		virtual ~ScopedLock();

	private:
		Lockable & m_lock;
	};

	// vtable 140306BB0 (Atomic<long>)
	template <class T> class Atomic
	{
	public:
		Atomic() : m_value(0) {}
		virtual ~Atomic() {}

		T Get() const { return this->m_value; }
		T Exchange(T value) { return InterlockedExchange(&this->m_value, value); }

	private:
		volatile T m_value;
	};

	// vtable 140306B90: destructor, Run (14007DB20, returns 0), OnStop (14007DB90, empty)
	class Thread : public Noncopyable
	{
	public:
		Thread();
		virtual ~Thread();

		virtual DWORD Run();
		virtual void OnStop();

		bool Start();	// 14007DAA0
		void Stop();	// 14007DB30
		bool IsRunning() const { return this->m_running.Get() == 1; }

	protected:
		HANDLE m_hThread;			// +0x08
		DWORD m_dwThreadId;			// +0x10
		Atomic<long> m_running;		// +0x18
		Atomic<long> m_stopped;		// +0x28

	private:
		static DWORD WINAPI ThreadProc(LPVOID lpParam);	// 14007DBA0
	};

	// vtable 140306AF8 (Queue<std::string, Mutex>) / 140306B50 (Queue<tag_LOG_LINE_INFO_, Mutex>)
	template <class T, class M> class Queue : public Noncopyable
	{
	public:
		Queue() {}
		virtual ~Queue() {}

		void Push(const T & item)
		{
			ScopedLock lock(this->m_mutex);
			this->m_queue.push_back(item);
		}

		bool Pop(T & item)
		{
			ScopedLock lock(this->m_mutex);

			if ( this->m_queue.empty() )
			{
				return false;
			}

			item = this->m_queue.front();
			this->m_queue.pop_front();
			return true;
		}

		size_t Size()
		{
			ScopedLock lock(this->m_mutex);
			return this->m_queue.size();
		}

	private:
		std::deque<T> m_queue;
		M m_mutex;
	};

	// vtable 140306B18 (0xE0 bytes): one log file, written by the Logger thread
	class LogFile
	{
	public:
		LogFile();				// 14007B630
		virtual ~LogFile();		// 14007B730

		bool Open(const std::string & strDirectory, const std::string & strFileName);	// 14007B7A0
		bool Switch(const std::string & strFileName);	// 14007B970
		void Write(const std::string & strText);		// 14007BD30
		int Flush();			// 14007BA30
		void Close();			// 14007BC50

	private:
		std::string m_strDirectory;				// +0x08
		std::string m_strFileName;				// +0x28
		HANDLE m_hFile;							// +0x48
		Mutex m_FileMutex;						// +0x50
		Queue<std::string, Mutex> m_Queue;		// +0x80
	};

	// vtable 140306B70: Logger : Thread, singleton (1404E5B50)
	class Logger : public Thread
	{
	public:
		static Logger & Instance();		// 14007C4E0

		Logger();
		virtual ~Logger();				// 14007C620
		virtual DWORD Run();			// 14007C900

		bool Open(int iIndex, const std::string & strDirectory, const std::string & strFileName);	// 14007C6E0
		bool Switch(int iIndex, const std::string & strFileName);	// 14007C850
		void Write(int iIndex, const std::string & strText);		// 14007C8B0

	private:
		std::map<int, LogFile *> m_Files;	// +0x38
		Mutex m_FilesMutex;
	};

	struct tag_LOG_LINE_INFO_
	{
		COLORREF Color;
		std::string Text;
	};

	// vtable 140306B60: log view of the main window, singleton (1404E5BA0)
	class CLogView
	{
	public:
		static CLogView & Instance();	// 14007CAF0

		CLogView();						// 14007CB50
		virtual ~CLogView();

		void Add(COLORREF Color, const std::string & strText);	// 14007CCE0
		void Paint(HWND hWnd);			// 14007CE40

	private:
		enum { MAX_LINES = 90, LINE_HEIGHT = 15 };

		int m_iPending;									// +0x08
		Mutex m_Mutex;									// +0x10
		Queue<tag_LOG_LINE_INFO_, Mutex> m_Pending;		// +0x40
		std::list<tag_LOG_LINE_INFO_> m_Lines;			// +0xA0
		HBRUSH m_hBackground;							// +0xB0
	};
}

#endif
