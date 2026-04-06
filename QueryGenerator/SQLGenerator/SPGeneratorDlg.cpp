// StoredProcGeneratorDlg.cpp : implementation file
//

#include "stdafx.h"
#include "SQLGenerator.h"
#include "SPGeneratorDlg.h"
#include "afxdialogex.h"


// Constant definitions
#define	RESOURCE_TABLE_PREFIX					_T("RSPR_")



// CSPGeneratorDlg dialog

IMPLEMENT_DYNAMIC(CSPGeneratorDlg, CDialogEx)

CSPGeneratorDlg::CSPGeneratorDlg(CWnd* pParent, CSQLDB& database, CString& strDatabaseName, CString & strProcName)
	: CDialogEx(IDD_PROC_GENERATOR_DIALOG, pParent)
	, m_strDatabaseName(strDatabaseName)
	, m_strProcName(strProcName)
	, m_strPath(_T(""))
	, m_bReturn(FALSE)
	, m_DB(database)
{

}

CSPGeneratorDlg::~CSPGeneratorDlg()
{
}

void CSPGeneratorDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialogEx::DoDataExchange(pDX);
	DDX_Text(pDX,	IDC_PROCEDURE_NAME,			m_strProcName);
	DDX_Text(pDX,	IDC_FILE_NAME,				m_strPath);
	DDX_Control(pDX,IDC_PROC_PARAM_LIST,		m_ListCtrlParams);
	DDX_Control(pDX,IDC_RESULT_SET_COLUMN_LIST, m_ListCtrlColumns);
	DDX_Check(pDX,	IDC_CHECK_RETURN,			m_bReturn);
	DDX_Control(pDX,IDC_RESULT_SET_LIST,		m_ListCtrlResults);
}


BEGIN_MESSAGE_MAP(CSPGeneratorDlg, CDialogEx)
	ON_BN_CLICKED(IDC_SELECT_FILE,				&CSPGeneratorDlg::OnBnClickedSelectFile)
	ON_BN_CLICKED(IDC_GENERATE_CODE,			&CSPGeneratorDlg::OnBnClickedGenerateCode)
	ON_BN_CLICKED(IDC_QUERY_RESULT_SET_COLUMN,	&CSPGeneratorDlg::OnBnClickedQueryResultSetColumn)
	ON_NOTIFY(NM_CLICK, IDC_RESULT_SET_LIST,	&CSPGeneratorDlg::OnNMClickResultSetList)
	ON_BN_CLICKED(IDC_OPEN_OUTPUT_FOLDER,		&CSPGeneratorDlg::OnBnClickedOpenOutputFolder)
END_MESSAGE_MAP()


// CSPGeneratorDlg message handlers

BOOL CSPGeneratorDlg::OnInitDialog()
{
	CDialog::OnInitDialog();

	// PARAM INPUT Data COLUMN settings
	//--------------------------------------------------------------------------
	m_ListCtrlParams.SetExtendedStyle(LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);
	m_ListCtrlParams.InsertColumn(0, _T(" "), LVCFMT_LEFT, 120);
	m_ListCtrlParams.InsertColumn(1, _T(" "), LVCFMT_LEFT, 60);
	m_ListCtrlParams.InsertColumn(2, _T("DB  "), LVCFMT_LEFT, 100);
	m_ListCtrlParams.InsertColumn(3, _T("C++  "), LVCFMT_LEFT, 100);
	//m_ParamList.InsertColumn(4, _T(¡°Sample Data¡±), LVCFMT_LEFT, 90);
	//--------------------------------------------------------------------------
	// PARAM INPUT Add data
	LVITEM _item = { LVIF_TEXT, };

	auto&	lstParams = m_DB.m_lstParams;
	int		offset = 0;
	CString	tmpString;

	for (auto& e : lstParams)
	{
		_item.iItem = offset++;

		// Name (SubItem 0)
		_item.iSubItem = 0;
		_item.pszText = ::StringGetBuffer(e.m_Name);
		m_ListCtrlParams.InsertItem(&_item);

		// Type    (SubItem 1)
		_item.iSubItem = 1;
		_item.pszText = ::StringGetBuffer(e.m_Mode);
		m_ListCtrlParams.SetItem(&_item);

		// DB data type    (SubItem 2)
		_item.iSubItem = 2;
		_item.pszText = ::StringGetBuffer(CCodeGenerator::GetDataType(e.m_eSqlType, e.m_Length));
		m_ListCtrlParams.SetItem(&_item);

		// C++ data types    (SubItem 3)
		_item.iSubItem = 3;
		_item.pszText = ::StringGetBuffer(CCodeGenerator::GetCppDataType(e.m_eSqlType));
		m_ListCtrlParams.SetItem(&_item);
	}

	//--------------------------------------------------------------------------
	m_ListCtrlResults.SetExtendedStyle(LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);

	m_ListCtrlResults.InsertColumn(0, _T("   "), LVCFMT_LEFT, 148);

	//--------------------------------------------------------------------------

	m_ListCtrlColumns.SetExtendedStyle(LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);

	m_ListCtrlColumns.InsertColumn(0, _T(" "), LVCFMT_LEFT, 120);
	m_ListCtrlColumns.InsertColumn(1, _T("DB  "), LVCFMT_LEFT, 100);
	m_ListCtrlColumns.InsertColumn(2, _T("C++  "), LVCFMT_LEFT, 100);

	//--------------------------------------------------------------------------

	if (0 == m_strPath.GetLength())
	{
		TCHAR szPath[MAX_PATH + 1] = { 0, };

		::GetCurrentDirectory(MAX_PATH, szPath);

		m_strPath = szPath;
	}

	UpdateData(FALSE);

	return TRUE;
}


void CSPGeneratorDlg::OnBnClickedSelectFile()
{
	BROWSEINFO bi;
	::ZeroMemory(&bi, sizeof(BROWSEINFO));
	UpdateData();

	bi.hwndOwner= m_hWnd;
	bi.lpszTitle = _T("Please select the folder where the file will be saved.");
	bi.ulFlags	= BIF_NEWDIALOGSTYLE | BIF_EDITBOX | BIF_RETURNONLYFSDIRS | BIF_STATUSTEXT | BIF_VALIDATE;
	bi.lpfn		= BrowseCallbackProc;
	bi.lParam	= reinterpret_cast<LPARAM>(m_strPath.GetBuffer());

	TCHAR szTemp[MAX_PATH] = { 0, };
	LPITEMIDLIST pItemIdList = ::SHBrowseForFolder(&bi);
	if (::SHGetPathFromIDList(pItemIdList, szTemp))
	{
		m_strPath = szTemp;
		UpdateData(FALSE);
	}
}

void CSPGeneratorDlg::OnBnClickedGenerateCode()
{
	UpdateData();

	//--------------------------------------------------------------------------
	CCodeGenerator generator(m_DB, m_strDatabaseName, m_strProcName, m_DB.m_lstParams, m_DB.m_lstResults, m_bReturn);
	if (generator.Generate(false) != E_FAIL)
	{
		CSQLServerInfo::Instance()->GenerateHeaderFile();

		MessageBox(_T("C++ code generation complete."), _T("Processing result"), MB_ICONINFORMATION);
		EndDialog(IDOK);
	}
	else
	{
		MessageBox(_T("Request for result column information - Failed!"), _T("DB error"), MB_ICONERROR);

		EndDialog(IDOK);
	}
}

void CSPGeneratorDlg::OnBnClickedQueryResultSetColumn()
{
	if (FAILED(m_DB.LoadProcColumns(m_strProcName)))
	{
		MessageBox(_T("        -  !"), _T("DB  "), MB_ICONERROR);
		return;
	}

	GetDlgItem(IDC_GENERATE_CODE)->EnableWindow();

	LVITEM _item = { LVIF_TEXT, };

	m_ListCtrlResults.DeleteAllItems();

	int	offset = 0;
	for (const auto& e : m_DB.m_lstResults)
	{
		_item.iItem = offset++;

		_item.iSubItem = 0;
		CString	szSetName;		szSetName.Format(_T("tagSET_%d"), e.m_Number);
		_item.pszText = szSetName.GetBuffer();
		m_ListCtrlResults.InsertItem(&_item);
	}

	if (!m_DB.m_lstResults.empty())
		ShowColumnList(m_DB.m_lstResults[0].m_Columns);
}

void CSPGeneratorDlg::OnNMClickResultSetList(NMHDR *pNMHDR, LRESULT *pResult)
{
	LPNMITEMACTIVATE pNMItemActivate = reinterpret_cast<LPNMITEMACTIVATE>(pNMHDR);

	if (0 <= pNMItemActivate->iItem)
	{
		ShowColumnList(m_DB.m_lstResults[pNMItemActivate->iItem].m_Columns);
	}

	*pResult = 0;
}

void CSPGeneratorDlg::ShowColumnList(const std::vector<PARAM_INFO>& lstColumns)
{
	LVITEM	_item = { LVIF_TEXT, };
	int		nNonameCnt = 1;

	m_ListCtrlColumns.DeleteAllItems();

	int	offset = 0;
	for (const auto& e : lstColumns)
	{
		_item.iItem = offset++;

		// name
		_item.iSubItem = 0;
		_item.pszText = ::StringGetBuffer(e.m_Name);
		m_ListCtrlColumns.InsertItem(&_item);

		// DB data type
		_item.iSubItem = 1;
		_item.pszText = ::StringGetBuffer(CCodeGenerator::GetDataType(e.m_eSqlType, e.m_Length));
		m_ListCtrlColumns.SetItem(&_item);

		// C++ data types
		_item.iSubItem = 2;
		_item.pszText = ::StringGetBuffer(CCodeGenerator::GetCppDataType(e.m_eSqlType));
		m_ListCtrlColumns.SetItem(&_item);
	}
}



int CALLBACK CSPGeneratorDlg::BrowseCallbackProc(HWND hWnd, UINT uMsg, LPARAM lParam, LPARAM lpData)
{
	switch (uMsg)
	{
	case BFFM_INITIALIZED:	// When initializing the folder selection dialog box, set the initial path.
		{
			::SendMessage(hWnd, BFFM_SETSELECTION, TRUE, (LPARAM)lpData);
		}
		break;

	case BFFM_SELCHANGED:	// Display the selected path in the dialog box when the user selects a folder.
		{
			TCHAR szPath[MAX_PATH] = { 0, };

			::SHGetPathFromIDList((LPCITEMIDLIST)lParam, szPath);
			::SendMessage(hWnd, BFFM_SETSTATUSTEXT, 0, (LPARAM)szPath);
		}
		break;

	case BFFM_VALIDATEFAILED:
		{
		::MessageBox(hWnd, _T("The folder cannot be found."), _T("Error"), MB_ICONERROR | MB_OK);
		}
		break;
	}

	return 0;
}


void CSPGeneratorDlg::OnBnClickedOpenOutputFolder()
{
	// TODO: Add your control notification handler code here
	ShellExecute(NULL, _T("open"), m_strPath, NULL, NULL, SW_SHOWNORMAL);
}

