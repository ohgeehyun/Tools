// ExcelGeneratorDlg.cpp: 구현 파일
//

#include "pch.h"
#include "afxdialogex.h"
#include "CodeGenerator.h"
#include "framework.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif


// CExcelGeneratorDlg 대화 상자

/*********************
* Lifecycle & Initialization
*********************/
// 생성자: 다이얼로그 초기화 및 아이콘 로드
CExcelGeneratorDlg::CExcelGeneratorDlg(CWnd* pParent /*=nullptr*/)
	: CDialogEx(IDD_EXCELGENERATOR_DIALOG, pParent)
{
	m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
}

// 소멸자: 리소스 정리
CExcelGeneratorDlg::~CExcelGeneratorDlg()
{
}

// DDX/DDV: 컨트롤과 멤버 변수 간의 데이터 교환 처리
void CExcelGeneratorDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialogEx::DoDataExchange(pDX);
	DDX_Text(pDX, IDC_FILE_NAME, m_FilePath);
	DDX_Text(pDX, IDC_OUTPUT_FOLDER, m_OutputFolder);
	DDX_Text(pDX, IDC_CS_ENUM_OUTPUT_FOLDER, m_CSEnumOutputFolder);
	DDX_Text(pDX, IDC_CS_JSON_OUTPUT_FOLDER, m_CSJsonOutputFolder);
	DDX_Text(pDX, IDC_COMMON_ENUM_FOLDER, m_CommonEnumFolder);

	DDX_Control(pDX, IDC_SECTION_LIST, m_lstSections);
	DDX_Control(pDX, IDC_SECTION_COLUMN_LIST, m_lstColumns);

}

BEGIN_MESSAGE_MAP(CExcelGeneratorDlg, CDialogEx)
	ON_WM_PAINT()
	ON_WM_QUERYDRAGICON()
	ON_BN_CLICKED(IDC_SELECT_FILE, &CExcelGeneratorDlg::OnBnClickedSelectFile)
	ON_BN_CLICKED(IDC_SELECT_COMMON_ENUM_FOLDER, &CExcelGeneratorDlg::OnBnClickedSelectCommonEnumFolder)
	ON_BN_CLICKED(IDC_SELECT_OUTPUT_FOLDER, &CExcelGeneratorDlg::OnBnClickedOutputSelectFolder)
	ON_BN_CLICKED(IDC_SELECT_CS_ENUM_FOLDER, &CExcelGeneratorDlg::OnBnClickedSelectCSEnumFolder)
	ON_BN_CLICKED(IDC_SELECT_CS_JSON_FOLDER, &CExcelGeneratorDlg::OnBnClickedSelectCSJsonFolder)
	ON_BN_CLICKED(IDC_CODEALL, &CExcelGeneratorDlg::OnBnClickedCodeall)


	ON_NOTIFY(LVN_ITEMCHANGED, IDC_SECTION_LIST, &CExcelGeneratorDlg::OnLvnItemchangedSectionList)
	
	ON_WM_DROPFILES()
	ON_BN_CLICKED(IDC_OPEN_OUTPUT_FOLDER, &CExcelGeneratorDlg::OnBnClickedOpenOutputFolder)
	ON_BN_CLICKED(IDC_JSONALL, &CExcelGeneratorDlg::OnBnClickedJsonAll)
END_MESSAGE_MAP()


// CExcelGeneratorDlg 메시지 처리기

// 초기화: 다이얼로그 초기화, 설정 파일 로드 및 UI 설정
BOOL CExcelGeneratorDlg::OnInitDialog()
{
	CDialogEx::OnInitDialog();

	// 이 대화 상자의 아이콘을 설정합니다.  응용 프로그램의 주 창이 대화 상자가 아닐 경우에는
	//  프레임워크가 이 작업을 자동으로 수행합니다.
	SetIcon(m_hIcon, TRUE);			// 큰 아이콘을 설정합니다.
	SetIcon(m_hIcon, FALSE);		// 작은 아이콘을 설정합니다.

	// TODO: 여기에 추가 초기화 작업을 추가합니다.
	CDialog::DragAcceptFiles();
	EnableDynamicLayout(TRUE);
	//	설정파일 추가하고
	m_lstSections.InsertColumn(0, _T("섹션"), LVCFMT_LEFT, 160);
	m_lstSections.SetExtendedStyle(m_lstSections.GetExtendedStyle() | LVS_EX_FULLROWSELECT);

	m_lstColumns.InsertColumn(0, _T("변수명"), LVCFMT_LEFT, 170);
	m_lstColumns.InsertColumn(1, _T("타입"), LVCFMT_LEFT, 170);
	m_lstColumns.InsertColumn(2, _T("타겟"), LVCFMT_LEFT, 50);
	m_lstColumns.SetExtendedStyle(m_lstColumns.GetExtendedStyle() | LVS_EX_FULLROWSELECT);

	auto [_Dir, _FileName, _2] = core::FileSystem::GetModuleFileName();

	//	1. JSON 설정파일 로딩
	auto	root = Json::ReadFile(_FileName + ".json");

	m_InputFolder = ::to_string(root.GetValue("InputFolder"));
	m_OutputFolder = ::to_string(root.GetValue("OutputFolder"));
	m_CSEnumOutputFolder = ::to_string(root.GetValue("CSEnumOutputFolder"));
	m_CSJsonOutputFolder = ::to_string(root.GetValue("CSJsonOutputFolder"));
	m_CommonEnumFolder = ::to_string(root.GetValue("CommonEnumFolder"));

	if (m_InputFolder.IsEmpty())	m_InputFolder = ::to_string(_Dir);
	if (m_OutputFolder.IsEmpty())	m_OutputFolder = m_InputFolder;
	if (m_CSEnumOutputFolder.IsEmpty()) m_CSEnumOutputFolder = m_OutputFolder;
	if (m_CSJsonOutputFolder.IsEmpty()) m_CSJsonOutputFolder = m_OutputFolder;
	if (m_CommonEnumFolder.IsEmpty()) m_CommonEnumFolder = m_OutputFolder;

	m_FilePath = m_InputFolder;		//	로딩파일 정보에 InputFolder 정보를 할당 (default)


	// (리스트 컬럼 생성 코드 이후)
	AdjustColumns();

	// Dynamic Layout Setup
	auto pManager = GetDynamicLayout();
	if (pManager != nullptr)
	{
		pManager->Create(this);

		auto MakeMove = [](int x, int y) {
			CMFCDynamicLayout::MoveSettings s;
			s.m_nXRatio = x; s.m_nYRatio = y;
			return s;
		};
		auto MakeSize = [](int x, int y) {
			CMFCDynamicLayout::SizeSettings s;
			s.m_nXRatio = x; s.m_nYRatio = y;
			return s;
		};

		// 1. Top Inputs (File, CommonEnum, Output, CSEnum, CSJson)
		// Edits: Resize X 100%
		pManager->AddItem(IDC_FILE_NAME, MakeMove(0, 0), MakeSize(100, 0));
		pManager->AddItem(IDC_COMMON_ENUM_FOLDER, MakeMove(0, 0), MakeSize(100, 0));
		pManager->AddItem(IDC_OUTPUT_FOLDER, MakeMove(0, 0), MakeSize(100, 0));
		pManager->AddItem(IDC_CS_ENUM_OUTPUT_FOLDER, MakeMove(0, 0), MakeSize(100, 0));
		pManager->AddItem(IDC_CS_JSON_OUTPUT_FOLDER, MakeMove(0, 0), MakeSize(100, 0));

		// Browse Buttons: Move X 100%
		pManager->AddItem(IDC_SELECT_FILE, MakeMove(100, 0), MakeSize(0, 0));
		pManager->AddItem(IDC_SELECT_COMMON_ENUM_FOLDER, MakeMove(100, 0), MakeSize(0, 0));
		pManager->AddItem(IDC_SELECT_OUTPUT_FOLDER, MakeMove(100, 0), MakeSize(0, 0));
		pManager->AddItem(IDC_SELECT_CS_ENUM_FOLDER, MakeMove(100, 0), MakeSize(0, 0));
		pManager->AddItem(IDC_SELECT_CS_JSON_FOLDER, MakeMove(100, 0), MakeSize(0, 0));

		// 2. Lists
		// Section List (Left): Resize Y 100%, Fixed Width
		pManager->AddItem(IDC_SECTION_LIST, MakeMove(0, 0), MakeSize(0, 100));

		// Section Column List (Right): Resize Y 100%, Resize X 100%
		pManager->AddItem(IDC_SECTION_COLUMN_LIST, MakeMove(0, 0), MakeSize(100, 100));

		// 3. Bottom Buttons
		// Open Output Folder (Left): Move Y 100%
		pManager->AddItem(IDC_OPEN_OUTPUT_FOLDER, MakeMove(0, 100), MakeSize(0, 0));

		// Json All (Right): Move Y 100%, Move X 100%
		pManager->AddItem(IDC_JSONALL, MakeMove(100, 100), MakeSize(0, 0));

		// Code All (Right): Move Y 100%, Move X 100%
		pManager->AddItem(IDC_CODEALL, MakeMove(100, 100), MakeSize(0, 0));
	}

	UpdateData(FALSE);
	return TRUE;  // 포커스를 컨트롤에 설정하지 않으면 TRUE를 반환합니다.
}

/*********************
* System & UI Event Handlers
*********************/
// 컬럼 조정: 리스트 컨트롤의 컬럼 너비를 창 크기에 맞춰 조정
void CExcelGeneratorDlg::AdjustColumns()
{
	CListCtrl& list = m_lstColumns; // IDC_SECTION_COLUMN_LIST
	if (!::IsWindow(list.GetSafeHwnd())) return;

	CRect rc; list.GetClientRect(&rc);
	// 예: [변수명][타입]은 고정/최소폭, "타겟"은 나머지 전부
	int wName = 120;
	int wType = 100;
	int wTarget = std::max(80, rc.Width() - (wName + wType) - 4); // 여유 여백

	list.SetColumnWidth(0, wName);   // "변수명"
	list.SetColumnWidth(1, wType);   // "타입"
	list.SetColumnWidth(2, wTarget); // "타겟"
}

// 리사이즈: 창 크기 변경 시 호출되어 레이아웃 조정
void CExcelGeneratorDlg::OnSize(UINT nType, int cx, int cy)
{
	CDialogEx::OnSize(nType, cx, cy);
	AdjustColumns();
}

// 대화 상자에 최소화 단추를 추가할 경우 아이콘을 그리려면
//  아래 코드가 필요합니다.  문서/뷰 모델을 사용하는 MFC 애플리케이션의 경우에는
//  프레임워크에서 이 작업을 자동으로 수행합니다.

// 그리기: 아이콘 그리기 및 화면 갱신 처리
void CExcelGeneratorDlg::OnPaint()
{
	if (IsIconic())
	{
		CPaintDC dc(this); // 그리기를 위한 디바이스 컨텍스트입니다.

		SendMessage(WM_ICONERASEBKGND, reinterpret_cast<WPARAM>(dc.GetSafeHdc()), 0);

		// 클라이언트 사각형에서 아이콘을 가운데에 맞춥니다.
		int cxIcon = GetSystemMetrics(SM_CXICON);
		int cyIcon = GetSystemMetrics(SM_CYICON);
		CRect rect;
		GetClientRect(&rect);
		int x = (rect.Width() - cxIcon + 1) / 2;
		int y = (rect.Height() - cyIcon + 1) / 2;

		// 아이콘을 그립니다.
		dc.DrawIcon(x, y, m_hIcon);
	}
	else
	{
		CDialogEx::OnPaint();
	}
}

// 사용자가 최소화된 창을 끄는 동안에 커서가 표시되도록 시스템에서
//  이 함수를 호출합니다.
// 드래그 아이콘: 드래그 중 표시할 커서 반환
HCURSOR CExcelGeneratorDlg::OnQueryDragIcon()
{
	return static_cast<HCURSOR>(m_hIcon);
}


/*********************
* File & Logic Operations
*********************/
// 파일 열기: 선택된 엑셀 파일을 열고 내용을 파싱하여 리스트에 표시
bool CExcelGeneratorDlg::OpenSelectFile(const CString& _FileName)
{
	if (_FileName.IsEmpty())
		return false;

	std::string	_FileFullPath = ::to_string(_FileName);
	std::replace(_FileFullPath.begin(), _FileFullPath.end(), '\\', '/');

	this->m_FilePath = ::to_string(_FileFullPath);
	UpdateData(FALSE);

	m_Reader.SetEmpty();
	if (!m_Reader.Open(_FileFullPath))
	{
		core::ErrorMessageBox("Warning!! Check file Access Authority!!!!");
		return false;
	}

	m_lstSections.DeleteAllItems();
	m_lstColumns.DeleteAllItems();

	LVITEM	_item = { LVIF_TEXT, };

	int offset{};
	for (auto [SectionName, pSheet] : m_Reader)
	{
		switch (pSheet->GetSheetType())
		{
		case core::EnumSheetType::Const:
		case core::EnumSheetType::Enum:
		case core::EnumSheetType::Common:
			_item.iItem = offset++;
			_item.iSubItem = 0;
			_item.pszText = ::StringGetBuffer(SectionName);
			m_lstSections.InsertItem(&_item);
			break;

		}
	}

	if (m_lstSections.GetItemCount() > 0)
	{
		m_lstSections.SetItemState(0, LVIS_SELECTED | LVIS_FOCUSED, 0xFF);
	}
	return true;
}






/*********************
* File & Folder Selection
*********************/
// 파일 선택: 파일 열기 대화상자를 통해 엑셀 파일 선택
void CExcelGeneratorDlg::OnBnClickedSelectFile()
{
	// TODO: 여기에 컨트롤 알림 처리기 코드를 추가합니다.
	TCHAR szFileter[] = _T("Excel Files (*.xlsx)|*.xlsx||");
	CFileDialog FileDialog(TRUE, _T("확장자"), NULL, OFN_EXPLORER | OFN_FILEMUSTEXIST , szFileter);

	FileDialog.m_ofn.lpstrInitialDir = (LPCWSTR)m_InputFolder;

	if (FileDialog.DoModal() == IDOK)
	{
		CString selectedFilePath = FileDialog.GetPathName();
		this->OpenSelectFile(selectedFilePath);

		TCHAR folderPath[MAX_PATH];
		_tcscpy_s(folderPath, selectedFilePath);
		PathRemoveFileSpec(folderPath);

		m_InputFolder = folderPath;

		// JSON 설정 파일 업데이트
		auto [_Dir, _FileName, _2] = core::FileSystem::GetModuleFileName();
		auto root = Json::ReadFile(_FileName + ".json");
		root.SetValue("InputFolder", ::to_string(m_InputFolder));

		// JSON 파일로 저장
		std::string jsonContent = Json::to_string(root);
		core::FileSystem::to_file(_FileName + ".json", jsonContent);
	}
}

// 공통 Enum 폴더 선택: 공통 Enum 파일이 위치한 폴더 선택
void CExcelGeneratorDlg::OnBnClickedSelectCommonEnumFolder()
{
	if (!m_CommonEnumFolder.IsEmpty())
	{
		int nResult = MessageBox(_T("이미 설정된 경로가 있습니다.\n경로를 지우시겠습니까?\n(예: 지우기, 아니오: 경로 변경, 취소: 취소)"), _T("경로 설정"), MB_YESNOCANCEL | MB_ICONQUESTION);

		if (nResult == IDYES)
		{
			m_CommonEnumFolder.Empty();
			UpdateData(FALSE);

			// JSON 설정 파일 업데이트
			auto [_Dir, _FileName, _2] = core::FileSystem::GetModuleFileName();
			auto root = Json::ReadFile(_FileName + ".json");
			root.SetValue("CommonEnumFolder", ::to_string(m_CommonEnumFolder));

			// JSON 파일로 저장
			std::string jsonContent = Json::to_string(root);
			core::FileSystem::to_file(_FileName + ".json", jsonContent);
			return;
		}
		else if (nResult == IDCANCEL)
		{
			return;
		}
	}

	CFolderPickerDialog		PickerDialog(m_CommonEnumFolder, OFN_FILEMUSTEXIST, NULL, 0);
	if (PickerDialog.DoModal() == IDOK)
	{
		m_CommonEnumFolder = PickerDialog.GetPathName();
		UpdateData(FALSE);

		// JSON 설정 파일 업데이트
		auto [_Dir, _FileName, _2] = core::FileSystem::GetModuleFileName();
		auto root = Json::ReadFile(_FileName + ".json");
		root.SetValue("CommonEnumFolder", ::to_string(m_CommonEnumFolder));

		// JSON 파일로 저장
		std::string jsonContent = Json::to_string(root);
		core::FileSystem::to_file(_FileName + ".json", jsonContent);
	}
}

// 출력 폴더 선택: 결과물이 저장될 기본 폴더 선택
void CExcelGeneratorDlg::OnBnClickedOutputSelectFolder()
{
	CFolderPickerDialog		PickerDialog(m_OutputFolder, OFN_FILEMUSTEXIST, NULL, 0);
	if (PickerDialog.DoModal() == IDOK)
	{
		m_OutputFolder = PickerDialog.GetPathName();
		UpdateData(FALSE);
		
		// JSON 설정 파일 업데이트
		auto [_Dir, _FileName, _2] = core::FileSystem::GetModuleFileName();
		auto root = Json::ReadFile(_FileName + ".json");
		root.SetValue("OutputFolder", ::to_string(m_OutputFolder));
		
		// JSON 파일로 저장
		std::string jsonContent = Json::to_string(root);
		core::FileSystem::to_file(_FileName + ".json", jsonContent);
	}
}

// C# Enum 출력 폴더 선택: C# Enum 파일이 저장될 폴더 선택
void CExcelGeneratorDlg::OnBnClickedSelectCSEnumFolder()
{
	CFolderPickerDialog		PickerDialog(m_CSEnumOutputFolder, OFN_FILEMUSTEXIST, NULL, 0);
	if (PickerDialog.DoModal() == IDOK)
	{
		m_CSEnumOutputFolder = PickerDialog.GetPathName();
		UpdateData(FALSE);
		
		// JSON 설정 파일 업데이트
		auto [_Dir, _FileName, _2] = core::FileSystem::GetModuleFileName();
		auto root = Json::ReadFile(_FileName + ".json");
		root.SetValue("CSEnumOutputFolder", ::to_string(m_CSEnumOutputFolder));
		
		// JSON 파일로 저장
		std::string jsonContent = Json::to_string(root);
		core::FileSystem::to_file(_FileName + ".json", jsonContent);
	}
}

// C# Json 출력 폴더 선택: C# Json 파일이 저장될 폴더 선택
void CExcelGeneratorDlg::OnBnClickedSelectCSJsonFolder()
{
	CFolderPickerDialog		PickerDialog(m_CSJsonOutputFolder, OFN_FILEMUSTEXIST, NULL, 0);
	if (PickerDialog.DoModal() == IDOK)
	{
		m_CSJsonOutputFolder = PickerDialog.GetPathName();
		UpdateData(FALSE);
		
		// JSON 설정 파일 업데이트
		auto [_Dir, _FileName, _2] = core::FileSystem::GetModuleFileName();
		auto root = Json::ReadFile(_FileName + ".json");
		root.SetValue("CSJsonOutputFolder", ::to_string(m_CSJsonOutputFolder));
		
		// JSON 파일로 저장
		std::string jsonContent = Json::to_string(root);
		core::FileSystem::to_file(_FileName + ".json", jsonContent);
	}
}


// 폴더 열기: 출력 폴더를 탐색기로 열기
void CExcelGeneratorDlg::OnBnClickedOpenOutputFolder()
{
	ShellExecute(NULL, _T("open"), m_OutputFolder, NULL, NULL, SW_SHOWNORMAL);
}



/*********************
* Control Event Handlers (Actions)
*********************/
// 섹션 선택 변경: 리스트에서 섹션 선택 시 해당 섹션의 상세 내용을 컬럼 리스트에 표시
void CExcelGeneratorDlg::OnLvnItemchangedSectionList(NMHDR* pNMHDR, LRESULT* pResult)
{
	LPNMLISTVIEW pNMLV = reinterpret_cast<LPNMLISTVIEW>(pNMHDR);
	// TODO: Add your control notification handler code here
	*pResult = 0;

	if ((pNMLV->uChanged & LVIF_STATE) && (pNMLV->uNewState & LVIS_SELECTED))
	{
		// do stuff...
		CString SectionName = m_lstSections.GetItemText(pNMLV->iItem, 0);

		if (auto pSheet = m_Reader.Seek(::to_string(SectionName)))
		{
			m_lstColumns.DeleteAllItems();

			LVITEM	_item = { LVIF_TEXT, };
			int offset{};
			if (pSheet->GetSheetType() == core::EnumSheetType::Enum)
			{
				if (auto pEnumSheet = std::dynamic_pointer_cast<core::SheetEnum>(pSheet))
				{
					for (auto& datum : pEnumSheet->GetEnums())
					{
						_item.iItem = offset++;
						_item.iSubItem = 0;
						_item.pszText = ::StringGetBuffer(datum.GetName());
						m_lstColumns.InsertItem(&_item);

						_item.iSubItem = 1;
						_item.pszText = ::StringGetBuffer("Enumeration");
						m_lstColumns.SetItem(&_item);
					}
				}
			}
			else
			{
				for (const auto& e : pSheet->GetFields())
				{
					_item.iItem = offset++;
					_item.iSubItem = 0;
					_item.pszText = ::StringGetBuffer(e.name());
					m_lstColumns.InsertItem(&_item);

					_item.iSubItem = 1;

					switch (auto type = e.type())
					{
					case core::XLValueType::CustomType:
						_item.pszText = ::StringGetBuffer(e.type_string());
						break;

					default:
						_item.pszText = ::StringGetBuffer(core::to_string<core::XLValueType>(type));
						break;
					}
					m_lstColumns.SetItem(&_item);

					_item.iSubItem = 2;
					_item.pszText = ::StringGetBuffer(core::to_string(e.target()));
					m_lstColumns.SetItem(&_item);
				}

			}
		}
	}
}




/*********************
* Drag & Drop
*********************/
// 파일 드롭: 탐색기에서 파일을 드래그하여 놓았을 때 처리
void CExcelGeneratorDlg::OnDropFiles(HDROP hDropInfo)
{
	std::vector<CString>	lstFileNames;			//	엑셀파일 이름들
	CString					sFile;
	DWORD					nBuffer = 0;

	// Get the number of files dropped 
	int nFilesDropped = DragQueryFile(hDropInfo, 0xFFFFFFFF, NULL, 0);

	for (int i = 0; i < nFilesDropped; i++)
	{
		// Get the buffer size of the file. 
		nBuffer = DragQueryFile(hDropInfo, i, NULL, 0);

		// Get path and name of the file 
		DragQueryFile(hDropInfo, i, sFile.GetBuffer(nBuffer + 1), nBuffer + 1);
		sFile.ReleaseBuffer();


		CString fileExt = PathFindExtension(sFile);
		if (fileExt.MakeUpper() == _T(".XLSX"))
		{
			lstFileNames.push_back(sFile);
		}
	}
	// Free the memory block containing the dropped-file information 
	DragFinish(hDropInfo);

	for (auto& FileName : lstFileNames)
	{
		UpdateData(FALSE);

		if (this->OpenSelectFile(FileName))
		{
			this->OnBnClickedCodeall();
		}
	}

	//CDialogEx::OnDropFiles(hDropInfo);
}



/*********************
* Action Buttons
*********************/
// 코드 생성: C++ 코드 생성 버튼 클릭 핸들러
void CExcelGeneratorDlg::OnBnClickedCodeall()
{
	if (m_Reader.size() == 0)
		return;

	CCodeGenerator	theGenerator(this);
	//if (!theGenerator.GenerateCppCode() || !theGenerator.GenerateCSV())
	if (!theGenerator.GenerateCppCode())
	{
		core::ErrorMessageBox("C++ 코드 생성 실패!!!!!");
	}
	else
	{
		core::ErrorMessageBox("C++ 코드 생성 성공!");
	}
}

// JSON 생성: JSON 데이터 생성 버튼 클릭 핸들러
void CExcelGeneratorDlg::OnBnClickedJsonAll()
{
	if (m_Reader.size() == 0)
		return;
	CCodeGenerator	theGenerator(this);
	if (!theGenerator.GenerateJson())
	{

		core::ErrorMessageBox("Json 생성 실패!!!!!\n{}",fmt::join(theGenerator.GetJsonErrors().messages, "\n"));
	}
	else
	{
		core::ErrorMessageBox("Json 생성 성공!");
	}
}
