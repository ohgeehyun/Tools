
// SQLGeneratorDlg.h : header file
//

#pragma once
#include "afxwin.h"


// CSQLGeneratorDlg dialog
class CSQLGeneratorDlg : public CDialogEx
{
// Construction
public:
	CSQLGeneratorDlg(CWnd* pParent = NULL);	// standard constructor

// Dialog Data
#ifdef AFX_DESIGN_TIME
	enum { IDD = IDD_SQLGENERATOR_DIALOG };
#endif

	protected:
	virtual void DoDataExchange(CDataExchange* pDX);	// DDX/DDV support


// Implementation
protected:
	HICON m_hIcon;
	// Generated message map functions
	virtual BOOL OnInitDialog();
	virtual void OnCancel();
	afx_msg void OnPaint();
	afx_msg HCURSOR OnQueryDragIcon();
	DECLARE_MESSAGE_MAP()

	//ASE_DECLARE_INSTANCE(CSQLServerInfo);
	ASE_DECLARE_INSTANCE(CSQLDB);

	void SetServerInfos();

public:
	afx_msg void OnBnClickedConnectServer();	// Request connection to SQL Server
	afx_msg void OnLbnDblclkDatabaseList();		// Selecting DATABASE updates the PROCEDURE list.
	afx_msg void OnBnClickedSelectTarget();		// Select PROCEDURE to open the Code Generator window.
	afx_msg void OnBnClickedCodeall();			// Print all code
	afx_msg void OnBnClickedOutputButton();			// Print all code

	CComboBox	m_ComboBoxServers;				// SQL Server Select
	CListBox	m_ListBoxDatabase;				// Database
	CListBox	m_ListBoxProcedure;				
	CButton		m_CodeAll;						// Output selected procedure code
	CButton		m_Select;						// Procedure selection button
	CButton		m_Clear;						// Cancel procedure selection list
	CEdit		m_Search;						// Procedure Search

	afx_msg void OnBnClickedOpenOutputFolder();
	afx_msg void OnLbnSelchangeProcedureList();
	afx_msg void OnBnClickedClearList();
	afx_msg void OnEnChangeEditProcedureSearch();
	virtual BOOL PreTranslateMessage(MSG* pMsg);
};

extern CString g_OutPutFolder;
