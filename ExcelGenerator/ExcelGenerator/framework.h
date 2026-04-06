#pragma once

#ifndef VC_EXTRALEAN
#define VC_EXTRALEAN            // 거의 사용되지 않는 내용은 Windows 헤더에서 제외합니다.
#endif

#include "targetver.h"

#define _ATL_CSTRING_EXPLICIT_CONSTRUCTORS      // 일부 CString 생성자는 명시적으로 선언됩니다.

// MFC의 공통 부분과 무시 가능한 경고 메시지에 대한 숨기기를 해제합니다.
#define _AFX_ALL_WARNINGS

#include <afxwin.h>         // MFC 핵심 및 표준 구성 요소입니다.
#include <afxext.h>         // MFC 확장입니다.


#include <afxdisp.h>        // MFC 자동화 클래스입니다.



#ifndef _AFX_NO_OLE_SUPPORT
#include <afxdtctl.h>           // Internet Explorer 4 공용 컨트롤에 대한 MFC 지원입니다.
#endif
#ifndef _AFX_NO_AFXCMN_SUPPORT
#include <afxcmn.h>             // Windows 공용 컨트롤에 대한 MFC 지원입니다.
#endif // _AFX_NO_AFXCMN_SUPPORT

#include <afxcontrolbars.h>     // MFC의 리본 및 컨트롤 막대 지원









#ifdef _UNICODE
#if defined _M_IX86
#pragma comment(linker,"/manifestdependency:\"type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='x86' publicKeyToken='6595b64144ccf1df' language='*'\"")
#elif defined _M_X64
#pragma comment(linker,"/manifestdependency:\"type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='amd64' publicKeyToken='6595b64144ccf1df' language='*'\"")
#else
#pragma comment(linker,"/manifestdependency:\"type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")
#endif
#endif

#undef min
#undef max

#define _EXCEL_GENERATER_H
#include "Base.h"


__forceinline std::string to_string(const CString& s)
{
	CT2CA convertedString(s);
	return std::string(convertedString);
}

__forceinline CString to_string(const std::string& s)
{
	return CString(s.c_str());
}

__forceinline wchar_t* StringGetBuffer(const std::string& s)
{
	//CString	implString(s.c_str());

	//auto	textBuffer = std::make_unique<TCHAR[]>(implString.GetLength() + 1);
	//_tcscpy_s(textBuffer.get(), implString.GetLength() + 1, implString);

	//return textBuffer.get();

	static CString	implString{};
	implString = ::to_string(s);
	return implString.GetBuffer();
}


__forceinline void INDENT_TABS(std::string& s, int MAX)
{
	if (MAX > 0)
		s.append(MAX, '\t');
}

__forceinline std::string IDENT_SPACES(const std::string_view& s, int MAX)
{
	std::string	result{};

	result.append(MAX - s.length(), ' ');
	return result;
}