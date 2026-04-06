#pragma once


// CSQLConnectDlg dialog

class CSQLConnectDlg : public CDialogEx
{
	DECLARE_DYNAMIC(CSQLConnectDlg)

public:
	CSQLConnectDlg(CWnd* pParent, CString& strUser, CString& strPWD);   // standard constructor
	virtual ~CSQLConnectDlg();

// Dialog Data
#ifdef AFX_DESIGN_TIME
	enum { IDD = IDD_SQL_CONNECT_DIALOG };
#endif

protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support

	DECLARE_MESSAGE_MAP()
public:
	CString m_strUser;
	CString m_strPWD;
};
