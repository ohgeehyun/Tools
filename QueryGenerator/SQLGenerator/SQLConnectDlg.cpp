// SQLConnectDlg.cpp : implementation file
//

#include "stdafx.h"
#include "SQLGenerator.h"
#include "SQLConnectDlg.h"
#include "afxdialogex.h"


// CSQLConnectDlg dialog

IMPLEMENT_DYNAMIC(CSQLConnectDlg, CDialogEx)

CSQLConnectDlg::CSQLConnectDlg(CWnd* pParent, CString& strUser, CString& strPWD)
	: CDialogEx(IDD_SQL_CONNECT_DIALOG, pParent)
	, m_strUser(strUser)
	, m_strPWD(strPWD)
{

}

CSQLConnectDlg::~CSQLConnectDlg()
{
}

void CSQLConnectDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialogEx::DoDataExchange(pDX);
	DDX_Text(pDX, IDC_LOGIN_ID, m_strUser);
	DDX_Text(pDX, IDC_LOGIN_PWD, m_strPWD);
}


BEGIN_MESSAGE_MAP(CSQLConnectDlg, CDialogEx)
END_MESSAGE_MAP()


// CSQLConnectDlg message handlers
