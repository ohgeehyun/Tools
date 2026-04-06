
// stdafx.h : include file for standard system include files,
// or project specific include files that are used frequently,
// but are changed infrequently

#pragma once

#ifndef VC_EXTRALEAN
#define VC_EXTRALEAN            // Exclude rarely-used stuff from Windows headers
#endif


#include "targetver.h"

#define _ATL_CSTRING_EXPLICIT_CONSTRUCTORS      // some CString constructors will be explicit

// turns off MFC's hiding of some common and often safely ignored warning messages
#define _AFX_ALL_WARNINGS

#include <afxwin.h>         // MFC core and standard components
#include <afxext.h>         // MFC extensions


#include <afxdisp.h>        // MFC Automation classes



#ifndef _AFX_NO_OLE_SUPPORT
#include <afxdtctl.h>           // MFC support for Internet Explorer 4 Common Controls
#endif
#ifndef _AFX_NO_AFXCMN_SUPPORT
#include <afxcmn.h>             // MFC support for Windows Common Controls
#endif // _AFX_NO_AFXCMN_SUPPORT

#include <afxcontrolbars.h>     // MFC support for ribbons and control bars








#ifdef _UNICODE
#if defined _M_IX86
#pragma comment(linker,"/manifestdependency:\"type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='x86' publicKeyToken='6595b64144ccf1df' language='*'\"")
#elif defined _M_X64
#pragma comment(linker,"/manifestdependency:\"type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='amd64' publicKeyToken='6595b64144ccf1df' language='*'\"")
#else
#pragma comment(linker,"/manifestdependency:\"type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")
#endif
#endif

// INCLDUES
//#include <set>
//#include <vector>
//#include <unordered_map>
//#include <algorithm>
//#include <utility>
//#include <string>

#undef min
#undef max

#include "Base.h"

#include <mariadb/mysql.h>
#include <qtl-master/qtl_mysql.hpp>

struct DATABASE_PROPERTY
{
public:
	using SharedPtr = std::shared_ptr<DATABASE_PROPERTY>;
	using WeakPtr = std::weak_ptr<DATABASE_PROPERTY>;
	//
	std::string		host;
	Int32			port;
	std::string		user;
	std::string		password;
	std::string		database;
	int				db;				//	for REDIS
};


// STRING
//typedef std::wstring	String;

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
	static CString	implString;
	implString = ::to_string(s);
	return implString.GetBuffer();
}

__forceinline void INDENT_TABS(std::string& s, int MAX)
{
	if (MAX > 0)
		s.append(MAX, '\t');
}


//typedef	  unsigned __int64  UInt64;
//typedef     signed __int64  Int64;
//typedef		  unsigned int	UInt32;
//typedef			signed int  Int32;
//typedef unsigned short int  UInt16;
//typedef   signed short int  Int16;
//typedef       unsigned char UInt8;
//typedef         signed char SByte;
//typedef       unsigned char BYTE;
//typedef		  std::wstring	String;

#include "SQLDB.h"
#include "SQLServer.h"
#include "SQLConnectDlg.h"
#include "CodeGenerator.h"

