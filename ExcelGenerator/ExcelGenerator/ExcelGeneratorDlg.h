// ExcelGeneratorDlg.h: 헤더 파일
//

#pragma once

class CGlobalReader :
	public core::XLSXReader,
	public core::Singleton<CGlobalReader>
{
};


// CExcelGeneratorDlg 대화 상자
class CExcelGeneratorDlg : public CDialogEx
{
	core::XLSXReader	m_Reader;
	CString				m_FilePath;

	CString			m_InputFolder;
	CString			m_OutputFolder;

	CString			m_CommonEnumFolder;
	CString			m_CSEnumOutputFolder;
	CString			m_CSJsonOutputFolder;

	CListCtrl	m_lstSections;
	CListCtrl	m_lstColumns;

// 생성입니다.
public:
	CExcelGeneratorDlg(CWnd* pParent = nullptr);	// 표준 생성자입니다.
	~CExcelGeneratorDlg();
	//
	auto	GetReader() ->decltype(m_Reader)& { return m_Reader; }
	auto	GetFilePath() { return m_FilePath; }
	auto	GetInputFolder() { return m_InputFolder; }
	auto	GetOutputFolder() { return m_OutputFolder; }
	//
	auto	GetCSEnumOutputFolder() { return m_CSEnumOutputFolder; }
	auto	GetCSJsonOutputFolder() { return m_CSJsonOutputFolder; }
	auto	GetCommonEnumPath() { return m_CommonEnumFolder; }
	

// 대화 상자 데이터입니다.
#ifdef AFX_DESIGN_TIME
	enum { IDD = IDD_EXCELGENERATOR_DIALOG };
#endif

protected:
	virtual void DoDataExchange(CDataExchange* pDX);	// DDX/DDV 지원입니다.


// 구현입니다.
protected:
	HICON m_hIcon;

	// 생성된 메시지 맵 함수
	virtual BOOL OnInitDialog();

	afx_msg void OnPaint();
	afx_msg HCURSOR OnQueryDragIcon();
	DECLARE_MESSAGE_MAP()

protected:
	bool OpenSelectFile(const CString& _FileName);
	void AdjustColumns();
	void OnSize(UINT nType, int cx, int cy);
public:
	afx_msg void OnBnClickedSelectFile();
	afx_msg void OnBnClickedSelectCommonEnumFolder();
	afx_msg void OnBnClickedOutputSelectFolder();
	afx_msg void OnBnClickedSelectCSEnumFolder();
	afx_msg void OnBnClickedSelectCSJsonFolder();


	afx_msg void OnLvnItemchangedSectionList(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnDropFiles(HDROP hDropInfo);

	

	afx_msg void OnBnClickedCodeall();
	afx_msg void OnBnClickedOpenOutputFolder();
	afx_msg void OnBnClickedJsonAll();
};

