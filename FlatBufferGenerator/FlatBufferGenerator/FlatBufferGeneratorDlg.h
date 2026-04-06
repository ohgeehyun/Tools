
// FlatBufferGeneratorDlg.h: 헤더 파일
//

#pragma once

// 파일 상태 열거형
enum class FileStatus {
    NORMAL = 0,     // 기본 (흰색)
    ADDED = 1,      // 추가됨 (초록색)
    MODIFIED = 2,   // 변경됨 (주황색) 
    DELETED = 3     // 삭제됨 (빨간색)
};

struct FileInfo {
    std::string filePath;
    std::filesystem::file_time_type lastWriteTime;
    FileStatus status = FileStatus::NORMAL;
    std::chrono::system_clock::time_point statusChangeTime;
    bool isDeleted = false;  // 실제로 삭제된 파일인지 표시

    FileInfo() = default;
    FileInfo(const std::string& path) : filePath(path) {
        if (std::filesystem::exists(path)) {
            lastWriteTime = std::filesystem::last_write_time(path);
        }
        statusChangeTime = std::chrono::system_clock::now();
    }

    void SetStatus(FileStatus newStatus) {
        if (status != newStatus) {
            status = newStatus;
            statusChangeTime = std::chrono::system_clock::now();
        }
    }
};

struct GenerationStats {
    int createdFiles = 0;
    int modifiedFiles = 0;
    int removedFiles = 0;
    std::vector<std::string> createdFilesList;
    std::vector<std::string> modifiedFilesList;
    std::vector<std::string> removedFilesList;

    void Reset() {
        createdFiles = modifiedFiles = removedFiles = 0;
        createdFilesList.clear();
        modifiedFilesList.clear();
        removedFilesList.clear();
    }

    std::string GetSummary() const {
        return fmt::format("Created: {}, Modified: {}, Removed: {}",
            createdFiles, modifiedFiles, removedFiles);
    }
};

// CFlatBufferGeneratorDlg 대화 상자
class CFlatBufferGeneratorDlg : public CDialogEx
{
    int m_nServerClient;  // 0: Server(C++), 1: Client(C#)
    GenerationStats m_stats;

    std::set<std::string> m_generatedFilesThisSession;
    std::chrono::system_clock::time_point m_generationStartTime;
    std::string m_lastFailedFile;  // 마지막으로 실패한 파일명 추가


    CString		m_ExecFolder{};
    CString		m_RootFolder{};
    CString		m_OutputFolder{};

    CListCtrl	m_ListCtrl;

    CButton     m_GenerateButton;

    std::vector<std::string>	m_lstFiles;

    // 파일 시스템 감시 관련 멤버
    std::map<std::string, FileInfo> m_fileInfoMap;  // 파일 정보 맵
    std::thread m_watcherThread;                    // 감시 스레드
    std::atomic<bool> m_stopWatcher{ false };       // 감시 중지 플래그
    std::mutex m_fileMapMutex;                      // 파일 맵 보호용 뮤텍스

    BOOL m_bAutoVersionUpdate;  // 버전 자동 업데이트 체크박스 상태
    CButton m_VersionCheckBox;  // 버전 체크박스 컨트롤

    // 로깅 및 유틸리티
    void WriteLog(const std::string& message);
    void WriteLog(const std::string& tag, const std::string& value);
    std::string SafeToString(const CString& cstr);

    // 설정 관리
    void UpdateConfigFromSelection();
    void LoadConfigFromJson();
    std::string GetCurrentOptions();
    bool IsServerMode() const { return m_nServerClient == 0; }
    bool IsClientMode() const { return m_nServerClient == 1; }

    // 폴더 검증
    bool ValidateFolders();
    bool CheckAndCreateFolder(const std::string& folderPath, const std::string& folderName);
    void ShowFolderError(const std::string& folderName, const std::string& folderPath);

    // C++ 파일 관리
    void CleanupCppFiles(const std::string& outputRootFolder);
    std::set<std::string> GetExpectedCppFiles(const std::string& outputRootFolder);
    void RemoveOrphanedCppFiles(const std::string& outputRootFolder, const std::set<std::string>& expectedFiles);
    void CreateIncludeFile(const std::string& outputRootFolder);

    // C# 파일 관리
    std::set<std::string> GetExistingCSharpFiles(const std::string& outputRootFolder);
    void CleanupOrphanedCSharpFilesImproved(const std::string& outputRootFolder, const std::set<std::string>& filesBeforeGeneration);
    bool ShowOrphanedFilesDialog(const std::vector<std::string>& orphanedFiles);
    void RemoveOrphanedFiles(const std::vector<std::string>& filesToRemove);

    // 파일 처리 및 통계
    void UpdateFileStats(const std::string& filePath, bool wasCreated);
    bool IsFileModifiedAfterTime(const std::string& filePath, const std::chrono::system_clock::time_point& compareTime);

    // 파일 시스템 감시
    void StartFileSystemWatcher();
    void StopFileSystemWatcher();
    void FileSystemWatcherThread();
    void CheckForFileChanges();
    void RefreshFileList();
    void ResetAllFileStatuses();

    // 리스트 컨트롤 색상 처리
    afx_msg void OnCustomDrawList(NMHDR* pNMHDR, LRESULT* pResult);
    COLORREF GetStatusColor(FileStatus status);

    // 버전 체크박스 관련 함수들
    void UpdateVersionCheckboxVisibility();
    afx_msg void OnVersionCheckbox();

    // 생성
public:
    CFlatBufferGeneratorDlg(CWnd* pParent = nullptr);
    ~CFlatBufferGeneratorDlg();

    // 대화 상자 데이터
#ifdef AFX_DESIGN_TIME
    enum { IDD = IDD_FLATBUFFERGENERATOR_DIALOG };
#endif

protected:
    virtual void DoDataExchange(CDataExchange* pDX);

    // 구현
protected:
    HICON m_hIcon;

    // 생성된 메시지 맵 함수
    virtual BOOL OnInitDialog();
    afx_msg void OnPaint();
    afx_msg HCURSOR OnQueryDragIcon();
    DECLARE_MESSAGE_MAP()

protected:
    bool OpenInputFolder();

    afx_msg void OnServerRadio();
    afx_msg void OnClientRadio();

public:
    afx_msg void OnBnClickedInputButton();
    afx_msg void OnBnClickedOutputButton();
    afx_msg void OnBnClickedGenerate();
    afx_msg LRESULT OnUpdateUI(WPARAM wParam, LPARAM lParam);

    // 파일 생성 및 정리 로직
    void    ProcessClientModeCleanup(const std::set<std::string>& filesBeforeGeneration);
    void    ProcessServerModeCleanup();
    auto    FindInfoTypeFbs() -> std::pair<std::string, bool>;
    void    ProcessVersionProcess();
    int     ProcessAllFiles();
    bool    ProcessSingleFile(const std::string& fbsFile, const std::string& baseRootPath,
        const std::string& outputRootFolder, const std::string& flatc,
        const std::string& base_options);
    void    TrackExpectedOutputFile(const std::string& fbsFile, const std::string& baseRootPath, const std::string& outputRootFolder);
    void    ShowGenerationResult(int totalSuccessfulFiles);
    void    RollbackGeneratedFiles(const std::set<std::string>& existingFilesBeforeGeneration, const std::string& outputFolder);
};