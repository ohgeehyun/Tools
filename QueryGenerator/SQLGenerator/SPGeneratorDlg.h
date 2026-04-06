#pragma once


// CStoredProcGeneratorDlg dialog

class CSPGeneratorDlg : public CDialogEx
{
	DECLARE_DYNAMIC(CSPGeneratorDlg)

public:
	CSPGeneratorDlg(CWnd* pParent, CSQLDB& database, CString& strDatabaseName, CString & strProcName);   // standard constructor
	virtual ~CSPGeneratorDlg();

// Dialog Data
#ifdef AFX_DESIGN_TIME
	enum { IDD = IDD_PROC_GENERATOR_DIALOG };
#endif

protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support

	DECLARE_MESSAGE_MAP()
public:
	virtual BOOL OnInitDialog();

	afx_msg void OnBnClickedSelectFile();
	afx_msg void OnBnClickedGenerateCode();
	afx_msg void OnBnClickedQueryResultSetColumn();
	afx_msg void OnNMClickResultSetList(NMHDR *pNMHDR, LRESULT *pResult);
	afx_msg void OnBnClickedOpenOutputFolder();

protected:
	void	ShowColumnList(const std::vector<PARAM_INFO>& lstColumns);
	

protected:
	static int CALLBACK BrowseCallbackProc(HWND hWnd, UINT uMsg, LPARAM lParam, LPARAM lpData);
	
public:
	CSQLDB&		m_DB;					// DB Class

	CString		m_strDatabaseName;		// Database name
	CString		m_strProcName;			// Procedure name
	CString		m_strPath;				// path

	CListCtrl	m_ListCtrlParams;
	CListCtrl	m_ListCtrlResults;
	CListCtrl	m_ListCtrlColumns;
	BOOL		m_bReturn;
};
