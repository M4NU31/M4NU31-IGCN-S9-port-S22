//////////////////////////////////////////////////////////////////////
// Base.cpp
// S22: "base" library of the dump (see Base.h)
#include "stdafx.h"
#include "Base.h"

namespace base
{
	//////////////////////////////////////////////////////////////////
	// Noncopyable / Lockable / ScopedLock

	Noncopyable::Noncopyable()
	{
	}

	Noncopyable::~Noncopyable()
	{
	}

	Lockable::~Lockable()
	{
	}

	ScopedLock::ScopedLock(Lockable & lock) : m_lock(lock)
	{
		this->m_lock.Lock();
	}

	ScopedLock::~ScopedLock()
	{
		this->m_lock.Unlock();
	}

	//////////////////////////////////////////////////////////////////
	// Mutex

	Mutex::Mutex()
	{
		if ( InitializeCriticalSectionAndSpinCount(&this->m_cs, 4000) == FALSE )
		{
			throw PanicError("Mutex::Mutex() - Cannot initialize critical section");
		}
	}

	Mutex::~Mutex()
	{
		DeleteCriticalSection(&this->m_cs);
	}

	void Mutex::Lock()
	{
		EnterCriticalSection(&this->m_cs);
	}

	void Mutex::Unlock()
	{
		LeaveCriticalSection(&this->m_cs);
	}

	//////////////////////////////////////////////////////////////////
	// Thread

	Thread::Thread() : m_hThread(NULL), m_dwThreadId(0)
	{
	}

	Thread::~Thread()
	{
	}

	DWORD Thread::Run()
	{
		return 0;
	}

	void Thread::OnStop()
	{
	}

	DWORD WINAPI Thread::ThreadProc(LPVOID lpParam)
	{
		if ( lpParam == NULL )
		{
			return (DWORD)-1;
		}

		return ((Thread *)lpParam)->Run();
	}

	bool Thread::Start()
	{
		DWORD dwThreadId = 0;

		this->m_running.Exchange(1);
		this->m_hThread = CreateThread(NULL, 0, &Thread::ThreadProc, this, 0, &dwThreadId);

		if ( this->m_hThread == NULL )
		{
			this->m_running.Exchange(0);
			return false;
		}

		this->m_dwThreadId = dwThreadId;
		Sleep(100);
		return true;
	}

	void Thread::Stop()
	{
		if ( this->m_running.Get() == 0 || this->m_hThread == NULL )
		{
			return;
		}

		this->m_running.Exchange(0);
		this->OnStop();
		WaitForSingleObject(this->m_hThread, INFINITE);
		CloseHandle(this->m_hThread);
		this->m_hThread = NULL;
		this->m_stopped.Exchange(0);
	}

	//////////////////////////////////////////////////////////////////
	// LogFile

	LogFile::LogFile() : m_hFile(NULL)
	{
	}

	LogFile::~LogFile()
	{
		this->Close();
	}

	bool LogFile::Open(const std::string & strDirectory, const std::string & strFileName)
	{
		this->Close();

		this->m_strDirectory = strDirectory;
		this->m_strFileName = strFileName;

		CreateDirectory(this->m_strDirectory.c_str(), NULL);

		std::string strPath = strDirectory;
		strPath += "\\";
		strPath += strFileName;

		this->m_hFile = CreateFile(strPath.c_str(), GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);

		if ( this->m_hFile == INVALID_HANDLE_VALUE )
		{
			return false;
		}

		if ( SetFilePointer(this->m_hFile, 0, NULL, FILE_END) == INVALID_SET_FILE_POINTER )
		{
			return false;
		}

		return true;
	}

	bool LogFile::Switch(const std::string & strFileName)
	{
		if ( this->m_strFileName == strFileName )
		{
			return true;
		}

		ScopedLock lock(this->m_FileMutex);
		return this->Open(this->m_strDirectory, strFileName);
	}

	void LogFile::Write(const std::string & strText)
	{
		this->m_Queue.Push(strText);
	}

	int LogFile::Flush()
	{
		int iCount = 0;

		if ( this->m_hFile == NULL || this->m_hFile == INVALID_HANDLE_VALUE )
		{
			return 0;
		}

		std::string strText;

		while ( this->m_Queue.Pop(strText) == true )
		{
			strText.append("\r\n", 2);

			DWORD dwWritten = 0;
			ScopedLock lock(this->m_FileMutex);
			WriteFile(this->m_hFile, strText.c_str(), (DWORD)strText.size(), &dwWritten, NULL);
			iCount++;
		}

		return iCount;
	}

	void LogFile::Close()
	{
		if ( this->m_hFile == NULL || this->m_hFile == INVALID_HANDLE_VALUE )
		{
			this->m_hFile = NULL;
			return;
		}

		while ( this->m_Queue.Size() != 0 )
		{
			this->Flush();
		}

		CloseHandle(this->m_hFile);
		this->m_hFile = NULL;
	}

	//////////////////////////////////////////////////////////////////
	// Logger

	Logger & Logger::Instance()
	{
		static Logger s_Logger;
		return s_Logger;
	}

	Logger::Logger()
	{
	}

	Logger::~Logger()
	{
		this->Stop();

		for ( std::map<int, LogFile *>::iterator it = this->m_Files.begin(); it != this->m_Files.end(); ++it )
		{
			it->second->Close();
			delete it->second;
		}

		this->m_Files.clear();
	}

	DWORD Logger::Run()
	{
		while ( this->IsRunning() == true )
		{
			int iCount = 0;

			{
				ScopedLock lock(this->m_FilesMutex);

				for ( std::map<int, LogFile *>::iterator it = this->m_Files.begin(); it != this->m_Files.end(); ++it )
				{
					iCount += it->second->Flush();
				}
			}

			if ( iCount == 0 )
			{
				Sleep(1);
			}
		}

		return 0;
	}

	bool Logger::Open(int iIndex, const std::string & strDirectory, const std::string & strFileName)
	{
		ScopedLock lock(this->m_FilesMutex);

		if ( this->m_Files.find(iIndex) != this->m_Files.end() )
		{
			return false;
		}

		LogFile * lpFile = new LogFile;

		if ( lpFile->Open(strDirectory, strFileName) == false )
		{
			delete lpFile;
			return false;
		}

		this->m_Files[iIndex] = lpFile;
		return true;
	}

	bool Logger::Switch(int iIndex, const std::string & strFileName)
	{
		ScopedLock lock(this->m_FilesMutex);

		std::map<int, LogFile *>::iterator it = this->m_Files.find(iIndex);

		if ( it == this->m_Files.end() )
		{
			return false;
		}

		it->second->Switch(strFileName);
		return true;
	}

	void Logger::Write(int iIndex, const std::string & strText)
	{
		ScopedLock lock(this->m_FilesMutex);

		std::map<int, LogFile *>::iterator it = this->m_Files.find(iIndex);

		if ( it != this->m_Files.end() )
		{
			it->second->Write(strText);
		}
	}

	//////////////////////////////////////////////////////////////////
	// CLogView

	CLogView & CLogView::Instance()
	{
		static CLogView s_LogView;
		return s_LogView;
	}

	CLogView::CLogView() : m_iPending(0)
	{
		this->m_hBackground = CreateSolidBrush(RGB(0x2C, 0x2F, 0x38));
	}

	CLogView::~CLogView()
	{
	}

	// 14007CCE0: at most MAX_LINES lines wait for the next paint, the oldest one is dropped
	void CLogView::Add(COLORREF Color, const std::string & strText)
	{
		tag_LOG_LINE_INFO_ Line;
		Line.Color = Color;
		Line.Text = strText;

		ScopedLock lock(this->m_Mutex);

		if ( this->m_iPending < MAX_LINES )
		{
			this->m_iPending++;
		}
		else
		{
			tag_LOG_LINE_INFO_ Old;
			this->m_Pending.Pop(Old);
		}

		this->m_Pending.Push(Line);
	}

	// 14007CE40: background from y 15, last MAX_LINES lines from the bottom (20 px for the status bar), 15 px per line at x 5
	void CLogView::Paint(HWND hWnd)
	{
		HDC hDC = GetDC(hWnd);
		RECT rect;

		GetClientRect(hWnd, &rect);
		rect.top = LINE_HEIGHT;
		FillRect(hDC, &rect, this->m_hBackground);

		int iTop = rect.top + LINE_HEIGHT;
		int iLines = (rect.bottom - iTop - 20) / LINE_HEIGHT;
		int iY = iLines * LINE_HEIGHT + iTop;

		tag_LOG_LINE_INFO_ Line;

		while ( this->m_Pending.Pop(Line) == true )
		{
			if ( this->m_Lines.size() >= MAX_LINES )
			{
				this->m_Lines.pop_front();
			}

			this->m_Lines.push_back(Line);

			ScopedLock lock(this->m_Mutex);
			this->m_iPending--;
		}

		std::list<tag_LOG_LINE_INFO_>::reverse_iterator it = this->m_Lines.rbegin();

		while ( iLines > 0 && it != this->m_Lines.rend() )
		{
			iLines--;

			SetBkMode(hDC, TRANSPARENT);
			SetTextColor(hDC, it->Color);
			iY -= LINE_HEIGHT;
			TextOut(hDC, 5, iY, it->Text.c_str(), (int)it->Text.size());

			++it;
		}

		ReleaseDC(hWnd, hDC);
	}
}
