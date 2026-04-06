
// SQLGenerator.h : main header file for the PROJECT_NAME application
//

#pragma once

#ifndef __AFXWIN_H__
	#error "include 'stdafx.h' before including this file for PCH"
#endif

#include "resource.h"		// main symbols


// CSQLGeneratorApp:
// See SQLGenerator.cpp for the implementation of this class
//

class CSQLGeneratorApp : public CWinApp
{
public:
	CSQLGeneratorApp();

// Overrides
public:
	virtual BOOL InitInstance();

// Implementation

	DECLARE_MESSAGE_MAP()
};

extern CSQLGeneratorApp theApp;