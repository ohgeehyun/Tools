
// SQLGeneratorDlg.cpp : implementation file
//

#include "stdafx.h"
#include "SQLGenerator.h"
#include "SQLGeneratorDlg.h"
#include "SPGeneratorDlg.h"
#include "afxdialogex.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif


// CSQLGeneratorDlg dialog
CString g_OutPutFolder = 0;


CSQLGeneratorDlg::CSQLGeneratorDlg(CWnd* pParent /*=NULL*/)
	: CDialogEx(IDD_SQLGENERATOR_DIALOG, pParent)
{
	m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
}

void CSQLGeneratorDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialogEx::DoDataExchange(pDX);
	DDX_Control(pDX, IDC_SERVER_LIST,		m_ComboBoxServers);
	DDX_Control(pDX, IDC_DATABASE_LIST,		m_ListBoxDatabase);
	DDX_Control(pDX, IDC_PROCEDURE_LIST,	m_ListBoxProcedure);
	DDX_Control(pDX, ID_CODEALL,			m_CodeAll);
	DDX_Control(pDX, IDC_SELECT_TARGET,		m_Select);
	DDX_Control(pDX, IDC_CLEAR_LIST,		m_Clear);
	DDX_Control(pDX, IDC_EDIT_PROCEDURE_SEARCH, m_Search);
	
	DDX_Text(pDX, IDC_OUTPUT_PATH, g_OutPutFolder);
}

BEGIN_MESSAGE_MAP(CSQLGeneratorDlg, CDialogEx)
	ON_WM_PAINT()
	ON_WM_QUERYDRAGICON()

	ON_BN_CLICKED(IDC_CONNECT_SERVER,	&CSQLGeneratorDlg::OnBnClickedConnectServer)	
	ON_LBN_DBLCLK(IDC_DATABASE_LIST,	&CSQLGeneratorDlg::OnLbnDblclkDatabaseList)		
	ON_BN_CLICKED(IDC_SELECT_TARGET,	&CSQLGeneratorDlg::OnBnClickedSelectTarget)		
	ON_LBN_DBLCLK(IDC_PROCEDURE_LIST,	&CSQLGeneratorDlg::OnBnClickedSelectTarget)

	ON_BN_CLICKED(ID_CODEALL,			&CSQLGeneratorDlg::OnBnClickedCodeall)

	ON_BN_CLICKED(IDC_OPEN_OUTPUT_FOLDER, &CSQLGeneratorDlg::OnBnClickedOpenOutputFolder)
	ON_LBN_SELCHANGE(IDC_PROCEDURE_LIST, &CSQLGeneratorDlg::OnLbnSelchangeProcedureList)
	ON_BN_CLICKED(IDC_CLEAR_LIST,		&CSQLGeneratorDlg::OnBnClickedClearList)
	ON_EN_CHANGE(IDC_EDIT_PROCEDURE_SEARCH, &CSQLGeneratorDlg::OnEnChangeEditProcedureSearch)

	ON_BN_CLICKED(IDC_SELECT_OUTPUT_PATH, &CSQLGeneratorDlg::OnBnClickedOutputButton)
END_MESSAGE_MAP()


// CSQLGeneratorDlg message handlers

BOOL CSQLGeneratorDlg::OnInitDialog()
{
	CDialogEx::OnInitDialog();

	// Set the icon for this dialog.  The framework does this automatically
	//  when the application's main window is not a dialog
	SetIcon(m_hIcon, TRUE);			// Set big icon
	SetIcon(m_hIcon, FALSE);		// Set small icon

	// TODO: Add extra initialization here

	CSQLServerInfo::Instance()->LoadProfile();
	SetServerInfos();
	
	return TRUE;  // return TRUE  unless you set the focus to a control
}

void CSQLGeneratorDlg::OnCancel()
{
	CDialogEx::OnCancel();
}


// If you add a minimize button to your dialog, you will need the code below
//  to draw the icon.  For MFC applications using the document/view model,
//  this is automatically done for you by the framework.

void CSQLGeneratorDlg::OnPaint()
{
	if (IsIconic())
	{
		CPaintDC dc(this); // device context for painting

		SendMessage(WM_ICONERASEBKGND, reinterpret_cast<WPARAM>(dc.GetSafeHdc()), 0);

		// Center icon in client rectangle
		int cxIcon = GetSystemMetrics(SM_CXICON);
		int cyIcon = GetSystemMetrics(SM_CYICON);
		CRect rect;
		GetClientRect(&rect);
		int x = (rect.Width() - cxIcon + 1) / 2;
		int y = (rect.Height() - cyIcon + 1) / 2;

		// Draw the icon
		dc.DrawIcon(x, y, m_hIcon);
	}
	else
	{
		CDialogEx::OnPaint();
	}
}



// The system calls this function to obtain the cursor to display while the user drags
//  the minimized window.
HCURSOR CSQLGeneratorDlg::OnQueryDragIcon()
{
	return static_cast<HCURSOR>(m_hIcon);
}

void CSQLGeneratorDlg::SetServerInfos()
{
	for (auto e : CSQLServerInfo::Instance()->m_lstServers)
	{
		if (!e.host.empty())
			m_ComboBoxServers.AddString(::to_string(e.host));
	}
}


//--------------------------------------------------------------------

//--------------------------------------------------------------------
void CSQLGeneratorDlg::OnBnClickedConnectServer()
{
	CString strHost;
	m_ComboBoxServers.GetWindowText(strHost);
	if (strHost.GetLength()  <= 0)
	{
		MessageBox(_T("Select or enter the server address."), _T("Notification"), MB_ICONWARNING);
		return;
	}

	DATABASE_PROPERTY	ServINFO;
	CSQLServerInfo::Instance()->GetServerInfo(ServINFO, strHost, m_ComboBoxServers.GetCurSel());

	CString	szUser = ::to_string(ServINFO.user);
	CString szPassword = ::to_string(ServINFO.password);

	CSQLConnectDlg dlg(NULL, szUser, szPassword);

	if (IDOK == dlg.DoModal())
	{
		ServINFO.user = ::to_string(dlg.m_strUser);

		// Open the database.
		if (!ASE_THIS(CSQLDB)->Open(strHost, dlg.m_strUser, dlg.m_strPWD, ServINFO.port))
		{
			CString strMesg;
			//strMesg.Format(_T("Unable to connect to the database server.\n(Address: %s, Login: %s)"), strHost, dlg.m_strUser);
			core::ErrorMessageBox("Unable to connect to the database server.\n(Address: {}, Login : {})", ::to_string(strHost), ::to_string(dlg.m_strUser));
			//MessageBox(strMesg, _T("Server connection error"), MB_ICONERROR);
			ASE_THIS(CSQLDB)->Close();
			ServINFO.password.clear();
		}
		else
		{
			m_ListBoxDatabase.ResetContent();
			m_ListBoxProcedure.ResetContent();

			for (const auto& database_name : ASE_THIS(CSQLDB)->LoadDatabaseNames())
			{
				m_ListBoxDatabase.AddString(::to_string(database_name));
			}

			int nIndex = m_ComboBoxServers.FindString(-1, strHost);
			if (CB_ERR != nIndex)
			{
				m_ComboBoxServers.DeleteString(nIndex);
			}
			m_ComboBoxServers.InsertString(0, strHost);
			m_ComboBoxServers.SetCurSel(0);
			m_ComboBoxServers.EnableWindow(FALSE);

			GetDlgItem(IDC_CONNECT_SERVER)->EnableWindow(FALSE);
			//----------------------------------------------------------------------

			ServINFO.password = ::to_string(dlg.m_strPWD);
		}

		//    [Precautions]
		//    Move focus to the Database list box.
		if (m_ListBoxDatabase.GetCount() > 0)
		{
			m_ListBoxDatabase.SetCurSel(0);
			GetDlgItem(IDC_DATABASE_LIST)->SetFocus();
		}

	}
}

void CSQLGeneratorDlg::OnLbnDblclkDatabaseList()
{
	if (int offset = m_ListBoxDatabase.GetCurSel(); offset >= 0)
	{
		CString		rSelDatabase;
		m_ListBoxDatabase.GetText(offset, rSelDatabase);

		//    2. ListBox Procedure Information Update
		m_ListBoxProcedure.ResetContent();
		for (const auto& procedure_name : ASE_THIS(CSQLDB)->LoadProcedureNames(::to_string(rSelDatabase)))
		{
			m_ListBoxProcedure.AddString(to_string(procedure_name));
		}

		//    [Precautions]
		if (m_ListBoxProcedure.GetCount() > 0)
			GetDlgItem(IDC_PROCEDURE_LIST)->SetFocus();
	}
}

void CSQLGeneratorDlg::OnBnClickedSelectTarget()
{
	int nSelectedDB		= m_ListBoxDatabase.GetCurSel();
	int nSelectedProc	= m_ListBoxProcedure.GetCurSel();

	if ((0 <= nSelectedDB) && (0 <= nSelectedProc))
	{
		m_ListBoxProcedure.SelItemRange(false, 0, m_ListBoxProcedure.GetCount());
		m_ListBoxProcedure.SetSel(nSelectedProc);
		OnLbnSelchangeProcedureList();
		
		CString strDatabase;
		CString strProc;

		m_ListBoxDatabase.GetText(nSelectedDB, strDatabase);
		m_ListBoxProcedure.GetText(nSelectedProc, strProc);

		ASE_THIS(CSQLDB)->LoadProcParams(strProc);
		//m_DB.LoadUDTTypes();
		//----------------------------------------------------------------------
		// Open the Source Code Generation Dialog
		CSPGeneratorDlg dlg(NULL, *ASE_THIS(CSQLDB), strDatabase, strProc);
		dlg.m_strPath = CSQLServerInfo::Instance()->m_OutputFolder;
		dlg.DoModal();
		CSQLServerInfo::Instance()->m_OutputFolder = dlg.m_strPath;
	}
}

void CSQLGeneratorDlg::OnBnClickedCodeall()
{
    int nSelectedDB = m_ListBoxDatabase.GetCurSel();
    if (nSelectedDB < 0) return; // If no DB is selected, return.

    CString strDatabase, strFileName = _T("GenerateFailedList.txt");
    m_ListBoxDatabase.GetText(nSelectedDB, strDatabase);

    // 시작 시간 기록
    auto startTime = std::chrono::steady_clock::now();

    //--------------------------------------------------------------------
    // Generate LOG file
    //--------------------------------------------------------------------
    CStdioFile file;
    // [If unable to create, create file]
    if (!file.Open(strFileName, CFile::modeNoTruncate | CFile::modeReadWrite))
    {
        file.Open(strFileName, CFile::modeCreate | CFile::modeReadWrite);
    }
    file.SeekToEnd();

    // 세션 시작 로그
    CTime currentTime = CTime::GetCurrentTime();
    CString timeStr = currentTime.Format(_T("%Y-%m-%d %H:%M:%S"));
    file.WriteString(_T("========================================================\n"));
    file.WriteString(_T("CodeGenerate All Start - ") + timeStr + _T("\n"));
    file.WriteString(_T("Database: ") + strDatabase + _T("\n"));
    file.WriteString(_T("========================================================\n"));

    CString strProc;
    CArray<CString> selectedProcedures;

    int nCount = m_ListBoxProcedure.GetSelCount();
    if (nCount > 0)
    {
        CArray<int, int> aryListBoxSel;
        aryListBoxSel.SetSize(nCount);
        m_ListBoxProcedure.GetSelItems(1024, aryListBoxSel.GetData());

        for (int i = 0; i < aryListBoxSel.GetCount(); ++i)
        {
            m_ListBoxProcedure.GetText(aryListBoxSel[i], strProc);
            selectedProcedures.Add(strProc);
        }
    }
    else if (nCount == 0)
    {
        MessageBox(_T("Select at least one procedure."), _T("Error"), MB_ICONERROR);
        return;
    }
    else
    {
        m_CodeAll.SetWindowText(_T("Generate entire code"));

        for (int i = 0; i < m_ListBoxProcedure.GetCount(); ++i)
        {
            m_ListBoxProcedure.GetText(i, strProc);
            selectedProcedures.Add(strProc);
        }
    }

    int nFailedCount = 0;
    int nSuccessCount = 0;
    int nSkippedCount = 0;

    // 진행률 표시를 위한 변수
    int totalProcedures = selectedProcedures.GetCount();
    CString originalTitle;
    GetWindowText(originalTitle);

    // [List of all procedures in the selected DB]
    for (int i = 0; i < selectedProcedures.GetCount(); ++i)
    {
        strProc = selectedProcedures[i];

        // 진행률 표시 업데이트
        CString progressMsg;
        progressMsg.Format(_T("%s - Processing %d/%d: %s"),
            (LPCTSTR)originalTitle, i + 1, totalProcedures, (LPCTSTR)strProc);
        SetWindowText(progressMsg);

        // UI 업데이트 허용 (사용자가 취소할 수 있도록)
        MSG msg;
        while (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE))
        {
            if (msg.message == WM_KEYDOWN && msg.wParam == VK_ESCAPE)
            {
                if (MessageBox(_T("Do you want to cancel code generation?"),
                    _T("Confirm"), MB_YESNO | MB_ICONQUESTION) == IDYES)
                {
                    file.WriteString(_T("Code generation cancelled by user.\n"));
                    goto cleanup;
                }
            }
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }

        // 프로시저 파라미터 로드 시도
        HRESULT paramResult = ASE_THIS(CSQLDB)->LoadProcParams(strProc);
        if (FAILED(paramResult))
        {
            file.WriteString(strProc + _T(" : Failed to load procedure parameters.\n"));
            ++nFailedCount;
            continue;
        }

        // 결과 컬럼 정보 로드 시도
        HRESULT columnResult = ASE_THIS(CSQLDB)->LoadProcColumns(strProc);
        if (FAILED(columnResult))
        {
            file.WriteString(strProc + _T(" : Request for result column information - Failed!\n"));
            ++nFailedCount;
            continue;
        }

        // 결과 컬럼이 없는 경우에도 코드 생성 진행
        //if (ASE_THIS(CSQLDB)->m_lstResults.empty())
        //{
        //    file.WriteString(strProc + _T(" : No result column information.\n"));
        //    ++nSkippedCount;
        //    continue;
        //}

        // 코드 생성 시도 (재시도 로직 포함)
        CCodeGenerator generator(*ASE_THIS(CSQLDB), strDatabase, strProc,
            ASE_THIS(CSQLDB)->m_lstParams,
            ASE_THIS(CSQLDB)->m_lstResults, FALSE);

        HRESULT generateResult = generator.Generate(true);

        if (generateResult == S_OK)
        {
            ++nSuccessCount;
            // 성공 로그는 상세 모드에서만 기록
            // file.WriteString(strProc + _T(" : Generated successfully.\n"));
        }
        else
        {
            ++nFailedCount;
            file.WriteString(strProc + _T(" : C++ code generation failed! Check file permissions and disk space.\n"));
        }

        // 메모리 정리 (선택적)
        if (i % 50 == 0) // 50개마다 한 번씩
        {
            ASE_THIS(CSQLDB)->m_lstParams.clear();
            ASE_THIS(CSQLDB)->m_lstResults.clear();
        }
    }

cleanup:
    // 종료 시간 및 통계 로그
    auto endTime = std::chrono::steady_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::seconds>(endTime - startTime);

    // CString 연산 수정 - 임시 CString 객체 사용 방지
    CString summaryLog;
    summaryLog = _T("========================================================\n");

    CString endTimeStr = CTime::GetCurrentTime().Format(_T("CodeGenerate All End - %Y-%m-%d %H:%M:%S\n"));
    summaryLog += endTimeStr;

    CString statsStr;
    statsStr.Format(_T("Total: %d, Success: %d, Failed: %d, Skipped: %d\n"),
        totalProcedures, nSuccessCount, nFailedCount, nSkippedCount);
    summaryLog += statsStr;

    CString durationStr;
    durationStr.Format(_T("Duration: %lld seconds\n"), (long long)duration.count());
    summaryLog += durationStr;

    summaryLog += _T("========================================================\n\n");

    file.WriteString(summaryLog);
    file.Close();

    // 윈도우 제목 복원
    SetWindowText(originalTitle);

    // 결과에 따른 처리
    if (nFailedCount == 0 && nSkippedCount == 0)
    {
        // 모든 코드 생성 성공
        if (CSQLServerInfo::Instance()->GenerateHeaderFile())
        {
            CString successMsg;
            successMsg.Format(_T("All code generation completed successfully!\nGenerated: %d procedures\nTime: %lld seconds"),
                nSuccessCount, (long long)duration.count());
            MessageBox(successMsg, _T("Success"), MB_ICONINFORMATION);
        }
        else
        {
            MessageBox(_T("Code generation completed, but header file generation failed."),
                _T("Partial Success"), MB_ICONWARNING);
        }
    }
    else
    {
        // 일부 실패 또는 건너뛴 항목 있음
        CString resultMsg;
        resultMsg.Format(_T("Code generation completed with issues:\n\nSuccess: %d\nFailed: %d\nSkipped: %d\nTime: %lld seconds\n\nCheck the log file for details."),
            nSuccessCount, nFailedCount, nSkippedCount, (long long)duration.count());

        MessageBox(resultMsg, _T("Completed with Issues"), MB_ICONWARNING);

        // 로그 파일 자동 열기
        if (nFailedCount > 0)
        {
            ShellExecute(nullptr, _T("open"), _T("notepad"), strFileName, nullptr, SW_SHOW);
        }
    }

    // 헤더 파일 생성 (성공한 것이 있는 경우)
    if (nSuccessCount > 0)
    {
        CSQLServerInfo::Instance()->GenerateHeaderFile();
    }
}

void CSQLGeneratorDlg::OnBnClickedOutputButton()
{
	CFolderPickerDialog		PickerDialog(g_OutPutFolder, OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST, NULL, 0);

	if (PickerDialog.DoModal() == IDOK)
	{
		g_OutPutFolder = PickerDialog.GetPathName();
		UpdateData(FALSE);
	}
}

void CSQLGeneratorDlg::OnBnClickedOpenOutputFolder()
{
	// TODO: Add your control notification handler code here
	ShellExecute(NULL, _T("open"), CSQLServerInfo::Instance()->m_OutputFolder, NULL, NULL, SW_SHOWNORMAL);
}

void CSQLGeneratorDlg::OnLbnSelchangeProcedureList()
{
	// TODO: Add your control notification handler code here
	int count = m_ListBoxProcedure.GetSelCount();
	if (count > 0)
	{
		CString text; text.Format(_T("Generate %d selection codes"), count);
		m_CodeAll.SetWindowText(text);
	}
	else
	{
		m_CodeAll.SetWindowText(_T("Generate entire code"));
	}

	if (count > 1)
	{
		m_Select.EnableWindow(false);
		m_Clear.EnableWindow(true);
	}
	else if (count == 1)
	{
		m_Select.EnableWindow(true);
		m_Clear.EnableWindow(true);
	}
	else 
	{
		m_Select.EnableWindow(false);
		m_Clear.EnableWindow(false);
	}
}

void CSQLGeneratorDlg::OnBnClickedClearList()
{
	// TODO: Add your control notification handler code here
	m_ListBoxProcedure.SelItemRange(false, 0, m_ListBoxProcedure.GetCount());

	m_CodeAll.SetWindowText(_T("Generate entire code"));

	m_Select.EnableWindow(false);
	m_Clear.EnableWindow(false);
}


void CSQLGeneratorDlg::OnEnChangeEditProcedureSearch()
{
	// TODO:  If this is a RICHEDIT control, the control will not
	// send this notification unless you override the CDialogEx::OnInitDialog()
	// function and call CRichEditCtrl().SetEventMask()
	// with the ENM_CHANGE flag ORed into the mask.

	// TODO:  Add your control notification handler code here

	CString search;
	m_Search.GetWindowTextW(search);

	int nSelectedProc = m_ListBoxProcedure.GetCurSel();
	int nSearchIndex = LB_ERR;

	// true: Should we search for strings that contain this?
	// false: Should we look for something that starts with a string?
	bool ContainString = true;
	if (ContainString)
	{
		CString text;
		for (int i = 0; i < m_ListBoxProcedure.GetCount(); ++i)
		{
			m_ListBoxProcedure.GetText(i, text);
			if (text.Find(search) != -1)
			{
				nSearchIndex = i;
				break;
			}
		}
	}
	else
	{
		nSearchIndex = m_ListBoxProcedure.FindString(-1, search);
	}


	// SELECTION SWITCH
	if (nSearchIndex != LB_ERR)
	{
		m_ListBoxProcedure.SetSel(nSelectedProc, FALSE);
		m_ListBoxProcedure.SetSel(nSearchIndex, TRUE);
		m_ListBoxProcedure.SetTopIndex(nSearchIndex);
	}

}


BOOL CSQLGeneratorDlg::PreTranslateMessage(MSG* pMsg)
{
	// TODO: Add specialized code and/or call the base class here.
	if (pMsg->message == WM_KEYDOWN)
	{
		switch (pMsg->wParam)
		{
		case VK_ESCAPE:
			return true;

		//case VK_TAB:
		//	switch (GetFocus()->GetDlgCtrlID())
		//	{
		//	case IDC_DATABASE_LIST:
		//		if (m_ListBoxProcedure.GetCount() > 0)
		//		{
		//			GetDlgItem(IDC_PROCEDURE_LIST)->SetFocus();
		//			m_ListBoxProcedure.SetCurSel(0);
		//		}

		//		return true;

		//	case IDC_PROCEDURE_LIST:
		//		GetDlgItem(IDC_DATABASE_LIST)->SetFocus();
		//		return true;
		//	}
		//	break;


		case VK_RETURN:
			switch (GetFocus()->GetDlgCtrlID())
			{
			case IDC_DATABASE_LIST:
				this->OnLbnDblclkDatabaseList();
				return true;

			case IDC_PROCEDURE_LIST:
				this->OnBnClickedSelectTarget();
				return true;
			}
			break;
		}
	}

	return CDialogEx::PreTranslateMessage(pMsg);
}
