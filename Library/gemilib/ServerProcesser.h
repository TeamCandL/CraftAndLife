#pragma once

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>

#include <filesystem>
#include <string>

namespace gemilib
{
class ServerProcesser
{
  public:
	explicit ServerProcesser(
	    const std::filesystem::path& _exePath) :
	    m_exePath(_exePath)
	{
		StartIfExists();
	}

	~ServerProcesser()
	{
		Stop();
	}

	ServerProcesser(const ServerProcesser&)            = delete;
	ServerProcesser& operator=(const ServerProcesser&) = delete;

	ServerProcesser(
	    ServerProcesser&& _other) noexcept :
	    m_exePath(std::move(_other.m_exePath)),
	    m_processHandle(_other.m_processHandle),
	    m_threadHandle(_other.m_threadHandle)
	{
		_other.m_processHandle = nullptr;
		_other.m_threadHandle  = nullptr;
	}

	ServerProcesser& operator=(
	    ServerProcesser&& _other) noexcept
	{
		if (this != &_other)
		{
			Stop();
			m_exePath              = std::move(_other.m_exePath);
			m_processHandle        = _other.m_processHandle;
			m_threadHandle         = _other.m_threadHandle;
			_other.m_processHandle = nullptr;
			_other.m_threadHandle  = nullptr;
		}
		return *this;
	}

	bool IsRunning() const noexcept
	{
		if (!m_processHandle)
		{
			return false;
		}
		const DWORD waitResult = ::WaitForSingleObject(m_processHandle, 0);
		return waitResult == WAIT_TIMEOUT;
	}

	void Stop(
	    UINT _exitCode = 0) noexcept
	{
		if (m_processHandle)
		{
			if (IsRunning())
			{
				::TerminateProcess(m_processHandle, _exitCode);
				::WaitForSingleObject(m_processHandle, 3000);
			}
			::CloseHandle(m_processHandle);
			m_processHandle = nullptr;
		}

		if (m_threadHandle)
		{
			::CloseHandle(m_threadHandle);
			m_threadHandle = nullptr;
		}
	}

  private:
	void StartIfExists()
	{
		std::error_code ec;
		if (!std::filesystem::exists(m_exePath, ec) || !std::filesystem::is_regular_file(m_exePath, ec))
		{
			return;
		}

		const std::filesystem::path absExePath = std::filesystem::weakly_canonical(m_exePath, ec);
		const std::wstring commandLine         = L"\"" + (ec ? m_exePath.wstring() : absExePath.wstring()) + L"\"";
		const std::wstring workingDir          = (ec ? m_exePath : absExePath).parent_path().wstring();

		// CreateProcessW の lpCommandLine は書き込み可能なバッファを渡す必要がある
		std::wstring mutableCmd = commandLine;

		STARTUPINFOW si{};
		si.cb = sizeof(si);

		PROCESS_INFORMATION pi{};
		const BOOL created = ::CreateProcessW(
		    nullptr,
		    mutableCmd.data(),
		    nullptr,
		    nullptr,
		    FALSE,
		    CREATE_NEW_PROCESS_GROUP,
		    nullptr,
		    workingDir.empty() ? nullptr : workingDir.c_str(),
		    &si,
		    &pi);

		if (created)
		{
			m_processHandle = pi.hProcess;
			m_threadHandle  = pi.hThread;
		}
	}

  private:
	std::filesystem::path m_exePath;
	HANDLE m_processHandle{ nullptr };
	HANDLE m_threadHandle{ nullptr };
};
}  // namespace gemilib
