#include "Base.h"

#define MS_VC_EXCEPTION 0x406D1388
#pragma pack(push,8)
struct THREADNAME_INFO
{
	DWORD	dwType;		// Must be 0x1000.
	LPCSTR	szName;		// Pointer to name (in user addr space).
	DWORD	dwThreadID; // NThread ID (-1=caller thread).
	DWORD	dwFlags;	// Reserved for future use, must be zero.
};
#pragma pack(pop)

static __forceinline void RaiseExceptionThreadName(DWORD dwThreadId, const char* threadName)
{
	THREADNAME_INFO info;
	info.dwType = 0x1000;
	info.szName = threadName;
	info.dwThreadID = dwThreadId;
	info.dwFlags = 0;
#pragma warning(push)
#pragma warning(disable: 6320 6322)
	__try
	{
		RaiseException(MS_VC_EXCEPTION, 0, sizeof(info) / sizeof(ULONG_PTR), (ULONG_PTR*)&info);
	}
	__except (EXCEPTION_EXECUTE_HANDLER)
	{
	}
#pragma warning(pop)
}



namespace core
{

	void SetThreadName(std::thread::id threadID, const std::string& threadname)
	{
		// convert HEX string to uint32_t
		uint32_t dwThreadID;
		std::stringstream ss;

		ss << std::hex << threadID;
		ss >> dwThreadID;

		// set thread name
		RaiseExceptionThreadName((DWORD)dwThreadID, threadname.c_str());
	}
};