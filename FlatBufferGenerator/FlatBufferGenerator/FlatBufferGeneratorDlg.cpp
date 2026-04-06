
// FlatBufferGeneratorDlg.cpp: 구현 파일
//

#include "pch.h"
#include "framework.h"
#include "FlatBufferGenerator.h"
#include "FlatBufferGeneratorDlg.h"
#include "afxdialogex.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

void CFlatBufferGeneratorDlg::WriteLog(const std::string& message)
{
    try {
        std::ofstream log("debug_log.txt", std::ios::app);
        if (log.is_open()) {
            // 타임스탬프 추가
            auto now = std::chrono::system_clock::now();
            auto time_t = std::chrono::system_clock::to_time_t(now);
            auto tm = *std::localtime(&time_t);

            log << std::put_time(&tm, "[%Y-%m-%d %H:%M:%S] ");
            log << message << std::endl;
            log.close();
        }
    }
    catch (...) {
        // 로깅 실패해도 프로그램은 계속 실행
        OutputDebugStringA("Failed to write log\n");
    }
}

void CFlatBufferGeneratorDlg::WriteLog(const std::string& tag, const std::string& value)
{
    WriteLog(tag + ": " + value);
}

std::string CFlatBufferGeneratorDlg::SafeToString(const CString& cstr)
{
    try {
        if (cstr.IsEmpty()) {
            return "[EMPTY]";
        }

        CT2CA converted(cstr);
        if (converted == nullptr) {
            return "[CONVERSION_FAILED]";
        }

        return std::string(converted);
    }
    catch (...) {
        return "[EXCEPTION_IN_CONVERSION]";
    }
}


void CFlatBufferGeneratorDlg::UpdateConfigFromSelection()
{
    LoadConfigFromJson();
}


void CFlatBufferGeneratorDlg::LoadConfigFromJson()
{
    auto [szDir, szFileName, szExt] = core::FileSystem::GetModuleFileName();
    szDir += '/';

    auto jsonFileName = fmt::format("{}{}.json", szDir, szFileName);

    try {
        auto root = Json::ReadFile(jsonFileName);

        // JSON 구조가 변경되었으므로 새로운 방식으로 로딩
        if (m_nServerClient == 0) {
            // Server (C++) 설정
            m_RootFolder = ::to_string(root.GetValue("Server.RootFolder"));
            m_OutputFolder = ::to_string(root.GetValue("Server.OutputFolder"));

            // 버전 업데이트 설정 로드 (기본값: false)
            auto versionUpdateStr = root.GetValue("Server.AutoVersionUpdate");
            m_bAutoVersionUpdate = versionUpdateStr.empty() ? FALSE :
                (versionUpdateStr == "true" || versionUpdateStr == "1");
        }
        else {
            // Client (C#) 설정
            m_RootFolder = ::to_string(root.GetValue("Client.RootFolder"));
            m_OutputFolder = ::to_string(root.GetValue("Client.OutputFolder"));
        }

        if (m_RootFolder.IsEmpty()) m_RootFolder = ::to_string(szDir);
        if (m_OutputFolder.IsEmpty()) m_OutputFolder = ::to_string(szDir);

        m_RootFolder.Replace(_T('/'), _T('\\'));
        m_OutputFolder.Replace(_T('/'), _T('\\'));

        WriteLog("Configuration loaded from JSON");
        WriteLog("Mode", m_nServerClient == 0 ? "Server" : "Client");
        WriteLog("RootFolder from config", SafeToString(m_RootFolder));
        WriteLog("OutputFolder from config", SafeToString(m_OutputFolder));

        // 설정 로드 후 폴더 유효성 검사
        if (!ValidateFolders()) {
            WriteLog("Folder validation failed after loading config");
            // 유효성 검사 실패 시에도 계속 진행 (사용자가 나중에 수정할 수 있도록)
        }

        WriteLog("Auto version update setting", m_bAutoVersionUpdate ? "ENABLED" : "DISABLED");
    }
    catch (const std::exception& ex) {
        WriteLog("Exception loading config: " + std::string(ex.what()));
        core::ErrorMessageBox("Failed to load configuration file:\n{}\n\nError: {}",
            jsonFileName, ex.what());
    }
}


std::string CFlatBufferGeneratorDlg::GetCurrentOptions()
{
    try {
        auto [szDir, szFileName, szExt] = core::FileSystem::GetModuleFileName();
        szDir += '/';
        auto jsonFileName = fmt::format("{}{}.json", szDir, szFileName);
        auto root = Json::ReadFile(jsonFileName);

        if (IsServerMode()) {
            // Server (C++) 옵션
            auto optionsStr = root.GetValue("Server.options");
            if (!optionsStr.empty()) {
                return optionsStr;
            }
            // 기본 C++ 옵션
            return "--cpp --no-includes --no-warnings --cpp-std c++17 --gen-mutable";
        }
        else {
            // Client (C#) 옵션
            auto optionsStr = root.GetValue("Client.options");
            if (!optionsStr.empty()) {
                return optionsStr;
            }
            // 기본 C# 옵션
            return "--csharp --gen-all";
        }
    }
    catch (...) {
        WriteLog("Exception in GetCurrentOptions");
        return IsServerMode() ?
            "--cpp --no-includes --no-warnings --cpp-std c++17" :
            "--csharp --gen-all";
    }
}


bool CFlatBufferGeneratorDlg::ValidateFolders()
{
    WriteLog("=== ValidateFolders START ===");

    std::string rootFolder = SafeToString(m_RootFolder);
    std::string outputFolder = SafeToString(m_OutputFolder);

    WriteLog("Validating RootFolder", rootFolder);
    WriteLog("Validating OutputFolder", outputFolder);

    bool isValid = true;

    // RootFolder 확인
    if (rootFolder.empty()) {
        core::ErrorMessageBox("Root folder path is empty!");
        WriteLog("ERROR: Root folder path is empty");
        isValid = false;
    }
    else if (!std::filesystem::exists(rootFolder)) {
        ShowFolderError("Root Folder", rootFolder);
        WriteLog("ERROR: Root folder does not exist: " + rootFolder);
        isValid = false;
    }
    else if (!std::filesystem::is_directory(rootFolder)) {
        core::ErrorMessageBox("Root folder path is not a directory: {}", rootFolder);
        WriteLog("ERROR: Root folder is not a directory: " + rootFolder);
        isValid = false;
    }

    // OutputFolder 확인 (없으면 생성 시도)
    if (outputFolder.empty()) {
        core::ErrorMessageBox("Output folder path is empty!");
        WriteLog("ERROR: Output folder path is empty");
        isValid = false;
    }
    else {
        if (!CheckAndCreateFolder(outputFolder, "Output Folder")) {
            isValid = false;
        }
    }

    WriteLog("Validation result", isValid ? "SUCCESS" : "FAILED");
    WriteLog("=== ValidateFolders END ===");

    return isValid;
}


bool CFlatBufferGeneratorDlg::CheckAndCreateFolder(const std::string& folderPath, const std::string& folderName)
{
    try {
        if (!std::filesystem::exists(folderPath)) {
            WriteLog("Folder does not exist, attempting to create: " + folderPath);

            // 사용자에게 폴더 생성 여부 묻기
            auto result = ::MessageBoxA(NULL,
                fmt::format("{} does not exist:\n{}\n\nWould you like to create it?",
                    folderName, folderPath).c_str(),
                "Folder Not Found",
                MB_YESNO | MB_ICONQUESTION);

            if (result == IDYES) {
                try {
                    std::filesystem::create_directories(folderPath);
                    WriteLog("Folder created successfully: " + folderPath);
                    core::InfoMessageBox(fmt::format("{} created successfully!", folderName));
                    return true;
                }
                catch (const std::exception& ex) {
                    WriteLog("Failed to create folder: " + std::string(ex.what()));
                    core::ErrorMessageBox("Failed to create {}:\n{}\n\nError: {}",
                        folderName, folderPath, ex.what());
                    return false;
                }
            }
            else {
                WriteLog("User declined to create folder");
                return false;
            }
        }
        else if (!std::filesystem::is_directory(folderPath)) {
            core::ErrorMessageBox("{} path exists but is not a directory:\n{}", folderName, folderPath);
            WriteLog("ERROR: Path exists but is not a directory: " + folderPath);
            return false;
        }
        else {
            WriteLog("Folder exists and is valid: " + folderPath);
            return true;
        }
    }
    catch (const std::exception& ex) {
        WriteLog("Exception in CheckAndCreateFolder: " + std::string(ex.what()));
        core::ErrorMessageBox("Error checking {}:\n{}\n\nError: {}",
            folderName, folderPath, ex.what());
        return false;
    }
}


void CFlatBufferGeneratorDlg::ShowFolderError(const std::string& folderName, const std::string& folderPath)
{
    core::ErrorMessageBox("{} does not exist:\n{}\n\nPlease check the path in the configuration file or select a valid folder.",
        folderName, folderPath);
}


void CFlatBufferGeneratorDlg::CleanupCppFiles(const std::string& outputRootFolder)
{
    WriteLog("=== CleanupCppFiles START ===");

    try {
        // 1. 예상되는 파일 목록 생성
        auto expectedFiles = GetExpectedCppFiles(outputRootFolder);
        WriteLog("Expected C++ files count", std::to_string(expectedFiles.size()));

        // 2. 예상 파일 목록 로깅
        for (const auto& file : expectedFiles) {
            WriteLog("Expected file: " + file);
        }

        // 3. 불필요한 파일 제거
        RemoveOrphanedCppFiles(outputRootFolder, expectedFiles);

        WriteLog("=== CleanupCppFiles END ===");
    }
    catch (const std::exception& ex) {
        WriteLog("Exception in CleanupCppFiles: " + std::string(ex.what()));
        core::ErrorMessageBox("Error during C++ file cleanup: {}", ex.what());
    }
}


std::set<std::string> CFlatBufferGeneratorDlg::GetExpectedCppFiles(const std::string& outputRootFolder)
{
    std::set<std::string> expectedFiles;

    try {
        // 1. Include 파일은 항상 예상 파일에 포함
        std::string includeFile = fmt::format("{}\\flatbuffer_include_generated.h", outputRootFolder);
        std::replace(includeFile.begin(), includeFile.end(), '\\', '/');
        expectedFiles.insert(includeFile);
        WriteLog("Added include file to expected: " + includeFile);

        // 2. .fbs 파일들을 기반으로 예상되는 .h 파일들 생성
        for (const auto& fbsFile : m_lstFiles) {
            try {
                auto [szDir, szFileName, szExt] = core::FileSystem::splitpath(fbsFile);
                WriteLog("Processing fbs file: " + fbsFile);
                WriteLog("  szDir: " + szDir);
                WriteLog("  szFileName: " + szFileName);

                // 예상되는 .h 파일명 생성
                std::string expectedHeaderName = szFileName + "_generated.h";
                WriteLog("  Expected header name: " + expectedHeaderName);

                // 출력 폴더 결정 로직 (생성 로직과 동일)
                std::string baseRootPath = SafeToString(m_RootFolder);
                std::replace(baseRootPath.begin(), baseRootPath.end(), '\\', '/');
                std::replace(szDir.begin(), szDir.end(), '\\', '/');

                std::string expectedFilePath;

                if (baseRootPath == szDir) {
                    // 루트 폴더의 파일
                    expectedFilePath = fmt::format("{}/{}", outputRootFolder, expectedHeaderName);
                }
                else {
                    // 서브폴더의 파일
                    auto dirParts = core::split(szDir, "/");
                    if (!dirParts.empty()) {
                        std::string lastDir = dirParts.back();

                        if (lastDir == "FlatBuffers") {
                            // FlatBuffers 폴더는 루트로
                            expectedFilePath = fmt::format("{}/{}", outputRootFolder, expectedHeaderName);
                        }
                        else {
                            // 다른 폴더는 서브폴더로
                            expectedFilePath = fmt::format("{}/{}/{}", outputRootFolder, lastDir, expectedHeaderName);
                        }
                    }
                }

                if (!expectedFilePath.empty()) {
                    std::replace(expectedFilePath.begin(), expectedFilePath.end(), '\\', '/');
                    expectedFiles.insert(expectedFilePath);
                    WriteLog("  Added to expected files: " + expectedFilePath);
                }
            }
            catch (const std::exception& ex) {
                WriteLog("  Error processing fbs file: " + std::string(ex.what()));
            }
        }

        WriteLog("Total expected files", std::to_string(expectedFiles.size()));
    }
    catch (const std::exception& ex) {
        WriteLog("Exception in GetExpectedCppFiles: " + std::string(ex.what()));
    }

    return expectedFiles;
}


void CFlatBufferGeneratorDlg::RemoveOrphanedCppFiles(const std::string& outputRootFolder, const std::set<std::string>& expectedFiles)
{
    try {
        WriteLog("=== RemoveOrphanedCppFiles START ===");

        // 출력 폴더에서 모든 _generated.h 파일 찾기
        std::string normalizedOutputRoot = outputRootFolder;
        std::replace(normalizedOutputRoot.begin(), normalizedOutputRoot.end(), '\\', '/');

        auto existingFiles = core::FileSystem::recursive_directory(normalizedOutputRoot, ".h");
        WriteLog("Found existing .h files", std::to_string(existingFiles.size()));

        for (const auto& existingFile : existingFiles) {
            try {
                auto [szDir, szFileName, szExt] = core::FileSystem::splitpath(existingFile);
                std::string fullFileName = szFileName + szExt;

                WriteLog("Checking existing file: " + existingFile);
                WriteLog("  File name: " + fullFileName);

                // _generated.h로 끝나는 파일만 검사
                if (fullFileName.length() > 12 && fullFileName.substr(fullFileName.length() - 12) == "_generated.h") {
                    WriteLog("  This is a generated file, checking if expected...");

                    // 정규화된 경로로 비교
                    std::string normalizedExistingFile = existingFile;
                    std::replace(normalizedExistingFile.begin(), normalizedExistingFile.end(), '\\', '/');

                    if (expectedFiles.find(normalizedExistingFile) == expectedFiles.end()) {
                        // 예상 파일 목록에 없으면 삭제
                        WriteLog("  File not in expected list, removing: " + normalizedExistingFile);

                        try {
                            if (std::filesystem::remove(existingFile)) {
                                m_stats.removedFiles++;
                                m_stats.removedFilesList.push_back(fullFileName);
                                WriteLog("  Successfully removed: " + existingFile);
                            }
                            else {
                                WriteLog("  Failed to remove (file may not exist): " + existingFile);
                            }
                        }
                        catch (const std::exception& ex) {
                            WriteLog("  Exception removing file: " + std::string(ex.what()));
                        }
                    }
                    else {
                        WriteLog("  File is expected, keeping: " + normalizedExistingFile);
                    }
                }
                else {
                    WriteLog("  Not a generated file, skipping: " + fullFileName);
                }
            }
            catch (const std::exception& ex) {
                WriteLog("  Exception processing existing file: " + std::string(ex.what()));
            }
        }

        WriteLog("Removed orphaned files count", std::to_string(m_stats.removedFiles));
        WriteLog("=== RemoveOrphanedCppFiles END ===");
    }
    catch (const std::exception& ex) {
        WriteLog("Exception in RemoveOrphanedCppFiles: " + std::string(ex.what()));
    }
}

void CFlatBufferGeneratorDlg::UpdateFileStats(const std::string& filePath, bool wasCreated)
{
    try {
        auto [szDir, szFileName, szExt] = core::FileSystem::splitpath(filePath);
        std::string fileName = szFileName + szExt;

        if (wasCreated) {
            m_stats.createdFiles++;
            m_stats.createdFilesList.push_back(fileName);
            WriteLog("File created: " + fileName);
        }
        else {
            m_stats.modifiedFiles++;
            m_stats.modifiedFilesList.push_back(fileName);
            WriteLog("File modified: " + fileName);
        }
    }
    catch (const std::exception& ex) {
        WriteLog("Exception in UpdateFileStats: " + std::string(ex.what()));
    }
}

std::set<std::string> CFlatBufferGeneratorDlg::GetExistingCSharpFiles(const std::string& outputRootFolder)
{
    std::set<std::string> existingFiles;

    try {
        std::string normalizedOutputRoot = outputRootFolder;
        std::replace(normalizedOutputRoot.begin(), normalizedOutputRoot.end(), '\\', '/');

        auto csFiles = core::FileSystem::recursive_directory(normalizedOutputRoot, ".cs");

        for (const auto& file : csFiles) {
            std::string normalizedFile = file;
            std::replace(normalizedFile.begin(), normalizedFile.end(), '\\', '/');
            existingFiles.insert(normalizedFile);
        }

        WriteLog("Found existing C# files", std::to_string(existingFiles.size()));
    }
    catch (const std::exception& ex) {
        WriteLog("Exception in GetExistingCSharpFiles: " + std::string(ex.what()));
    }

    return existingFiles;
}

void CFlatBufferGeneratorDlg::StartFileSystemWatcher()
{
    WriteLog("Starting file system watcher...");

    m_stopWatcher = false;
    m_watcherThread = std::thread(&CFlatBufferGeneratorDlg::FileSystemWatcherThread, this);
}


void CFlatBufferGeneratorDlg::StopFileSystemWatcher()
{
    WriteLog("Stopping file system watcher...");

    m_stopWatcher = true;

    if (m_watcherThread.joinable()) {
        m_watcherThread.join();
    }
}


void CFlatBufferGeneratorDlg::FileSystemWatcherThread()
{
    WriteLog("File system watcher thread started");

    while (!m_stopWatcher) {
        try {
            CheckForFileChanges();

            // 2초마다 체크
            std::this_thread::sleep_for(std::chrono::seconds(2));
        }
        catch (const std::exception& ex) {
            WriteLog("Exception in watcher thread: " + std::string(ex.what()));
        }
    }

    WriteLog("File system watcher thread stopped");
}


void CFlatBufferGeneratorDlg::CheckForFileChanges()
{
    std::string rootFolder = SafeToString(m_RootFolder);
    if (rootFolder.empty() || !std::filesystem::exists(rootFolder)) {
        return;
    }

    try {
        // 현재 .fbs 파일 목록 가져오기
        auto currentFiles = core::FileSystem::recursive_directory(rootFolder, ".fbs");

        std::lock_guard<std::mutex> lock(m_fileMapMutex);
        std::set<std::string> foundFiles;

        // 현재 파일들 검사
        for (const auto& filePath : currentFiles) {
            foundFiles.insert(filePath);

            auto it = m_fileInfoMap.find(filePath);
            if (it == m_fileInfoMap.end()) {
                // 새로 추가된 파일
                FileInfo info(filePath);
                info.SetStatus(FileStatus::ADDED);
                m_fileInfoMap[filePath] = info;

                WriteLog("New file detected: " + filePath);
                PostMessage(WM_USER + 100, 0, 0);
            }
            else {
                // 기존 파일 처리
                if (it->second.isDeleted) {
                    // 삭제된 파일이 다시 생성됨
                    it->second.isDeleted = false;
                    it->second.SetStatus(FileStatus::ADDED);
                    if (std::filesystem::exists(filePath)) {
                        it->second.lastWriteTime = std::filesystem::last_write_time(filePath);
                    }
                    WriteLog("File restored: " + filePath);
                    PostMessage(WM_USER + 100, 0, 0);
                }
                else if (std::filesystem::exists(filePath)) {
                    // 수정 시간 검사
                    auto currentTime = std::filesystem::last_write_time(filePath);
                    if (currentTime > it->second.lastWriteTime) {
                        it->second.lastWriteTime = currentTime;
                        it->second.SetStatus(FileStatus::MODIFIED);
                        WriteLog("File modified: " + filePath);
                        PostMessage(WM_USER + 100, 0, 0);
                    }
                }
            }
        }

        // 삭제된 파일들 찾기 (맵에서 제거하지 않고 삭제 표시만)
        for (auto& [filePath, fileInfo] : m_fileInfoMap) {
            if (foundFiles.find(filePath) == foundFiles.end() && !fileInfo.isDeleted) {
                fileInfo.isDeleted = true;
                fileInfo.SetStatus(FileStatus::DELETED);
                WriteLog("File deleted: " + filePath);
                PostMessage(WM_USER + 100, 0, 0);
            }
        }

    }
    catch (const std::exception& ex) {
        WriteLog("Exception in CheckForFileChanges: " + std::string(ex.what()));
    }
}

void CFlatBufferGeneratorDlg::RefreshFileList()
{
    WriteLog("Refreshing file list with status colors...");

    try {
        std::string rootFolder = SafeToString(m_RootFolder);
        if (rootFolder.empty()) return;

        // 현재 존재하는 파일들 가져오기
        std::vector<std::string> currentFiles;
        try {
            currentFiles = core::FileSystem::recursive_directory(rootFolder, ".fbs");
        }
        catch (const std::exception& ex) {
            WriteLog("Error getting current files: " + std::string(ex.what()));
            return;
        }

        // 전체 표시할 파일 목록 구성 (현재 파일 + 삭제된 파일)
        std::vector<std::string> allFiles = currentFiles;

        // 삭제된 파일들도 추가 (상태 표시를 위해)
        {
            std::lock_guard<std::mutex> lock(m_fileMapMutex);
            for (const auto& [filePath, fileInfo] : m_fileInfoMap) {
                if (fileInfo.isDeleted) {
                    // 중복 방지를 위해 현재 파일 목록에 없는 것만 추가
                    if (std::find(currentFiles.begin(), currentFiles.end(), filePath) == currentFiles.end()) {
                        allFiles.push_back(filePath);
                    }
                }
            }
        }

        // 파일 목록이 변경된 경우에만 리스트 업데이트
        if (allFiles != m_lstFiles) {
            m_lstFiles = allFiles;

            // 리스트 컨트롤 갱신
            m_ListCtrl.DeleteAllItems();

            LVITEM _item = { LVIF_TEXT, };
            int offset = 0;

            for (const auto& filePath : m_lstFiles) {
                try {
                    auto [szDir, szFileName, szExt] = core::FileSystem::splitpath(filePath);

                    auto FileName = szFileName + szExt;
                    auto dirParts = core::split(szDir, "\\");
                    if (dirParts.empty()) continue;

                    auto DirName = dirParts.back();

                    _item.iItem = offset;
                    _item.iSubItem = 0;
                    _item.pszText = (LPWSTR)::StringGetBuffer(DirName);
                    m_ListCtrl.InsertItem(&_item);

                    _item.iSubItem = 1;
                    _item.pszText = (LPWSTR)::StringGetBuffer(FileName);
                    m_ListCtrl.SetItem(&_item);

                    ++offset;
                }
                catch (const std::exception& ex) {
                    WriteLog("Error processing file for list: " + std::string(ex.what()));
                }
            }
        }

        // 색상 업데이트를 위한 리스트 다시 그리기
        m_ListCtrl.Invalidate();

    }
    catch (const std::exception& ex) {
        WriteLog("Exception in RefreshFileList: " + std::string(ex.what()));
    }
}


void CFlatBufferGeneratorDlg::ResetAllFileStatuses()
{
    WriteLog("=== ResetAllFileStatuses START ===");

    try {
        std::lock_guard<std::mutex> lock(m_fileMapMutex);

        // 삭제된 파일들을 맵에서 완전히 제거
        auto it = m_fileInfoMap.begin();
        while (it != m_fileInfoMap.end()) {
            if (it->second.isDeleted) {
                WriteLog("Removing deleted file from map: " + it->first);
                it = m_fileInfoMap.erase(it);
            }
            else {
                // 존재하는 파일들은 모두 NORMAL 상태로 초기화
                it->second.SetStatus(FileStatus::NORMAL);
                it->second.isDeleted = false;
                ++it;
            }
        }

        // 현재 실제 존재하는 파일들로 m_lstFiles 재구성
        std::string rootFolder = SafeToString(m_RootFolder);
        if (!rootFolder.empty() && std::filesystem::exists(rootFolder)) {
            m_lstFiles = core::FileSystem::recursive_directory(rootFolder, ".fbs");

            // 새로 발견된 파일들을 맵에 추가
            for (const auto& filePath : m_lstFiles) {
                if (m_fileInfoMap.find(filePath) == m_fileInfoMap.end()) {
                    m_fileInfoMap[filePath] = FileInfo(filePath);
                }
            }
        }

        WriteLog("File statuses reset. Active files: " + std::to_string(m_fileInfoMap.size()));

        // UI 업데이트
        PostMessage(WM_USER + 100, 0, 0);

    }
    catch (const std::exception& ex) {
        WriteLog("Exception in ResetAllFileStatuses: " + std::string(ex.what()));
    }

    WriteLog("=== ResetAllFileStatuses END ===");
}



void CFlatBufferGeneratorDlg::OnCustomDrawList(NMHDR* pNMHDR, LRESULT* pResult)
{
    NMLVCUSTOMDRAW* pLVCD = reinterpret_cast<NMLVCUSTOMDRAW*>(pNMHDR);

    *pResult = CDRF_DODEFAULT;

    if (pLVCD->nmcd.dwDrawStage == CDDS_PREPAINT) {
        *pResult = CDRF_NOTIFYITEMDRAW;
    }
    else if (pLVCD->nmcd.dwDrawStage == CDDS_ITEMPREPAINT) {
        // 아이템별 색상 설정
        int itemIndex = static_cast<int>(pLVCD->nmcd.dwItemSpec);

        if (itemIndex >= 0 && itemIndex < m_lstFiles.size()) {
            const std::string& filePath = m_lstFiles[itemIndex];

            std::lock_guard<std::mutex> lock(m_fileMapMutex);
            auto it = m_fileInfoMap.find(filePath);

            FileStatus status = FileStatus::NORMAL;
            if (it != m_fileInfoMap.end()) {
                status = it->second.status;
            }

            // 상태에 따른 배경색 설정
            pLVCD->clrTextBk = GetStatusColor(status);
            pLVCD->clrText = RGB(0, 0, 0);  // 검은색 텍스트
        }

        *pResult = CDRF_DODEFAULT;
    }
}


COLORREF CFlatBufferGeneratorDlg::GetStatusColor(FileStatus status)
{
    switch (status) {
    case FileStatus::ADDED:
        return RGB(200, 255, 200);    // 연한 초록색
    case FileStatus::MODIFIED:
        return RGB(255, 220, 150);    // 연한 주황색
    case FileStatus::DELETED:
        return RGB(255, 200, 200);    // 연한 빨간색
    case FileStatus::NORMAL:
    default:
        return RGB(255, 255, 255);    // 흰색 (기본)
    }
}


void CFlatBufferGeneratorDlg::UpdateVersionCheckboxVisibility()
{
    // Server 모드일 때만 체크박스 표시
    BOOL bShowVersionCheckbox = (m_nServerClient == 0);
    m_VersionCheckBox.ShowWindow(bShowVersionCheckbox ? SW_SHOW : SW_HIDE);
    m_VersionCheckBox.EnableWindow(bShowVersionCheckbox);
}


void CFlatBufferGeneratorDlg::OnVersionCheckbox()
{
    UpdateData(TRUE);
    WriteLog("Version auto-update checkbox changed", m_bAutoVersionUpdate ? "ON" : "OFF");
}

// CFlatBufferGeneratorDlg 대화 상자



CFlatBufferGeneratorDlg::CFlatBufferGeneratorDlg(CWnd* pParent /*=nullptr*/)
	: CDialogEx(IDD_FLATBUFFERGENERATOR_DIALOG, pParent)
    , m_nServerClient(0)  // 기본값: Server
    , m_bAutoVersionUpdate(FALSE)  // 기본값
{
	m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
}


CFlatBufferGeneratorDlg::~CFlatBufferGeneratorDlg()
{
    StopFileSystemWatcher();
}

void CFlatBufferGeneratorDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialogEx::DoDataExchange(pDX);

	DDX_Text(pDX, IDC_INPUT_EDIT, m_RootFolder);
	DDX_Text(pDX, IDC_OUTPUT_EDIT, m_OutputFolder);
	DDX_Control(pDX, IDC_SECTION_LIST, m_ListCtrl);
    DDX_Control(pDX, IDC_GENERATE, m_GenerateButton);
    DDX_Radio(pDX, IDC_SERVER_RADIO, m_nServerClient);
    DDX_Check(pDX, IDC_VERSION_CHECKBOX, m_bAutoVersionUpdate);
    DDX_Control(pDX, IDC_VERSION_CHECKBOX, m_VersionCheckBox);
}

BEGIN_MESSAGE_MAP(CFlatBufferGeneratorDlg, CDialogEx)
	ON_WM_PAINT()
	ON_WM_QUERYDRAGICON()
	ON_BN_CLICKED(IDC_INPUT_BUTTON, &CFlatBufferGeneratorDlg::OnBnClickedInputButton)
	ON_BN_CLICKED(IDC_OUTPUT_BUTTON, &CFlatBufferGeneratorDlg::OnBnClickedOutputButton)
	ON_BN_CLICKED(IDC_GENERATE, &CFlatBufferGeneratorDlg::OnBnClickedGenerate)

    ON_BN_CLICKED(IDC_SERVER_RADIO, &CFlatBufferGeneratorDlg::OnServerRadio)
    ON_BN_CLICKED(IDC_CLIENT_RADIO, &CFlatBufferGeneratorDlg::OnClientRadio)
    ON_NOTIFY(NM_CUSTOMDRAW, IDC_SECTION_LIST, &CFlatBufferGeneratorDlg::OnCustomDrawList)
    ON_MESSAGE(WM_USER + 100, &CFlatBufferGeneratorDlg::OnUpdateUI)
    ON_BN_CLICKED(IDC_VERSION_CHECKBOX, &CFlatBufferGeneratorDlg::OnVersionCheckbox)
END_MESSAGE_MAP()


// CFlatBufferGeneratorDlg 메시지 처리기

BOOL CFlatBufferGeneratorDlg::OnInitDialog()
{
	CDialogEx::OnInitDialog();

	// 이 대화 상자의 아이콘을 설정합니다.  응용 프로그램의 주 창이 대화 상자가 아닐 경우에는
	//  프레임워크가 이 작업을 자동으로 수행합니다.
	SetIcon(m_hIcon, TRUE);			// 큰 아이콘을 설정합니다.
	SetIcon(m_hIcon, FALSE);		// 작은 아이콘을 설정합니다.

	// TODO: 여기에 추가 초기화 작업을 추가합니다.
	//	설정파일 추가하고
	m_ListCtrl.InsertColumn(0, _T("Folder Name"), LVCFMT_LEFT, 450);
	m_ListCtrl.InsertColumn(1, _T("File Name"), LVCFMT_LEFT, 450);
	m_ListCtrl.SetExtendedStyle(m_ListCtrl.GetExtendedStyle() | LVS_EX_FULLROWSELECT);

	auto [szDir, szFileName, szExt] = core::FileSystem::GetModuleFileName();

	szDir += '/';
	m_ExecFolder = ::to_string(szDir);

    m_nServerClient = 0;  // 기본: Server
    
    m_bAutoVersionUpdate = FALSE;  // 기본: 체크됨
    UpdateVersionCheckboxVisibility();  // 체크박스 가시성 업데이트

    UpdateConfigFromSelection();
	OpenInputFolder();

    StartFileSystemWatcher();

	UpdateData(FALSE);
	return TRUE;  // 포커스를 컨트롤에 설정하지 않으면 TRUE를 반환합니다.
}

// 대화 상자에 최소화 단추를 추가할 경우 아이콘을 그리려면
//  아래 코드가 필요합니다.  문서/뷰 모델을 사용하는 MFC 애플리케이션의 경우에는
//  프레임워크에서 이 작업을 자동으로 수행합니다.

void CFlatBufferGeneratorDlg::OnPaint()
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
HCURSOR CFlatBufferGeneratorDlg::OnQueryDragIcon()
{
	return static_cast<HCURSOR>(m_hIcon);
}

bool CFlatBufferGeneratorDlg::OpenInputFolder()
{
    WriteLog("=== OpenInputFolder START ===");
    WriteLog("m_RootFolder", SafeToString(m_RootFolder));

    m_ListCtrl.DeleteAllItems();
    m_lstFiles.clear();

    {
        std::lock_guard<std::mutex> lock(m_fileMapMutex);
        m_fileInfoMap.clear();
    }

    // 폴더 존재 여부 확인
    std::string rootFolder = SafeToString(m_RootFolder);
    if (rootFolder.empty()) {
        WriteLog("Root folder is empty");
        return false;
    }

    if (!std::filesystem::exists(rootFolder)) {
        WriteLog("Root folder does not exist: " + rootFolder);
        ShowFolderError("Root Folder", rootFolder);
        return false;
    }

    if (!std::filesystem::is_directory(rootFolder)) {
        WriteLog("Root folder is not a directory: " + rootFolder);
        core::ErrorMessageBox("Root folder path is not a directory: {}", rootFolder);
        return false;
    }

    try {
        m_lstFiles = core::FileSystem::recursive_directory(rootFolder, ".fbs");
        WriteLog("Found .fbs files", std::to_string(m_lstFiles.size()));

        if (m_lstFiles.empty()) {
            core::InfoMessageBox("No .fbs files found in the selected folder.\n\nPlease make sure the folder contains FlatBuffer schema files.");
        }

        {
            std::lock_guard<std::mutex> lock(m_fileMapMutex);
            for (const auto& filePath : m_lstFiles) {
                m_fileInfoMap[filePath] = FileInfo(filePath);
            }
        }
    }
    catch (const std::exception& ex) {
        WriteLog("ERROR in recursive_directory: " + std::string(ex.what()));
        core::ErrorMessageBox("Error searching for .fbs files:\n{}", ex.what());
        return false;
    }

    LVITEM _item = { LVIF_TEXT, };
    int offset = 0;

    for (const auto& e : m_lstFiles)
    {
        WriteLog("Processing file for list: " + e);

        try {
            auto [szDir, szFileName, szExt] = core::FileSystem::splitpath(e);

            if (!std::filesystem::is_regular_file(e) ||
                !std::filesystem::is_directory(szDir)) {
                WriteLog("  Skipping: not a regular file or directory doesn't exist");
                continue;
            }

            auto FileName = szFileName + szExt;
            auto dirParts = core::split(szDir, "\\");
            if (dirParts.empty()) {
                WriteLog("  Skipping: dirParts is empty");
                continue;
            }

            auto DirName = dirParts.back();

            _item.iItem = offset;
            _item.iSubItem = 0;
            _item.pszText = (LPWSTR)::StringGetBuffer(DirName);
            m_ListCtrl.InsertItem(&_item);

            _item.iSubItem = 1;
            _item.pszText = (LPWSTR)::StringGetBuffer(FileName);
            m_ListCtrl.SetItem(&_item);

            ++offset;
            WriteLog("  Added to list: " + DirName + " / " + FileName);
        }
        catch (const std::exception& ex) {
            WriteLog("  ERROR processing file: " + std::string(ex.what()));
        }
    }

    WriteLog("=== OpenInputFolder END ===");
    return true;
}

void CFlatBufferGeneratorDlg::OnServerRadio()
{
    UpdateData(TRUE);
    UpdateVersionCheckboxVisibility();
    UpdateConfigFromSelection();
    OpenInputFolder();
    UpdateData(FALSE);
}

void CFlatBufferGeneratorDlg::OnClientRadio()
{
    UpdateData(TRUE);
    UpdateVersionCheckboxVisibility();
    UpdateConfigFromSelection();
    OpenInputFolder();
    UpdateData(FALSE);
}

void CFlatBufferGeneratorDlg::OnBnClickedInputButton()
{
	//CFolderPickerDialog		PickerDialog((LPCTSTR)m_RootFolder, OFN_FILEMUSTEXIST, NULL, 0);
	CFolderPickerDialog		PickerDialog(m_RootFolder, OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST, NULL, 0);
	if (PickerDialog.DoModal() == IDOK)
	{
		m_RootFolder = PickerDialog.GetPathName();

		OpenInputFolder();
		UpdateData(FALSE);
	}
}


void CFlatBufferGeneratorDlg::OnBnClickedOutputButton()
{
	CFolderPickerDialog		PickerDialog(m_OutputFolder, OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST, NULL, 0);

	if (PickerDialog.DoModal() == IDOK)
	{
		m_OutputFolder = PickerDialog.GetPathName();
		UpdateData(FALSE);
	}
}

void CFlatBufferGeneratorDlg::OnBnClickedGenerate()
{
    WriteLog("=== OnBnClickedGenerate START ===");

    // 버튼 비활성화 및 텍스트 변경
    m_GenerateButton.EnableWindow(FALSE);
    m_GenerateButton.SetWindowText(_T("생성 중..."));

    // UI 업데이트 강제 실행
    UpdateWindow();

    // 생성 시작 시간 기록
    m_generationStartTime = std::chrono::system_clock::now();
    m_generatedFilesThisSession.clear();

    // 통계 초기화
    m_stats.Reset();

    // 백업용 - 기존 생성된 파일들 기록 (롤백용)
    std::set<std::string> existingFilesBeforeGeneration;
    std::string outputFolder = SafeToString(m_OutputFolder);

    try {
        // 폴더 유효성 검사
        if (!ValidateFolders()) {
            WriteLog("Folder validation failed before generation");
            core::ErrorMessageBox("Cannot proceed with generation due to invalid folder paths.");
            goto cleanup;
        }

        // 백업: 기존 파일 목록 저장 (Server/Client 모드별)
        if (IsServerMode()) {
            auto existingCppFiles = core::FileSystem::recursive_directory(outputFolder, ".h");
            for (const auto& file : existingCppFiles) {
                existingFilesBeforeGeneration.insert(file);
            }
        }
        else {
            existingFilesBeforeGeneration = GetExistingCSharpFiles(outputFolder);
        }
        WriteLog("Backed up existing files count", std::to_string(existingFilesBeforeGeneration.size()));

        // C# 모드에서 기존 파일 목록을 정확히 기록
        std::set<std::string> filesBeforeGeneration;
        if (IsClientMode()) {
            try {
                filesBeforeGeneration = GetExistingCSharpFiles(outputFolder);
                WriteLog("Files before C# generation", std::to_string(filesBeforeGeneration.size()));
            }
            catch (const std::exception& ex) {
                WriteLog("Error getting existing C# files: " + std::string(ex.what()));
            }
        }

        // 버전 처리 - 체크박스가 체크된 경우에만 실행
        if (IsServerMode() && m_bAutoVersionUpdate) {
            WriteLog("Auto version update enabled - processing version");
            ProcessVersionProcess();
        }
        else if (IsServerMode()) {
            WriteLog("Auto version update disabled - skipping version processing");
        }

        // 파일 생성 로직
        int totalSuccessfulFiles = ProcessAllFiles();
        int totalFiles = m_lstFiles.size();

        WriteLog("Generation completed", fmt::format("Success: {}/{}", totalSuccessfulFiles, totalFiles));

        // *** 중요: 실패한 파일이 하나라도 있으면 롤백 ***
        if (totalSuccessfulFiles < totalFiles) {
            int failedFiles = totalFiles - totalSuccessfulFiles;
            WriteLog("Generation FAILED", fmt::format("Failed files: {}", failedFiles));

            // 통합된 오류 메시지 표시 (실패한 파일명 포함)
            std::string errorMsg;
            if (!m_lastFailedFile.empty()) {
                errorMsg = fmt::format(
                    "FlatBuffer compilation failed!\n\n"
                    "Failed file: {}\n"
                    "Processed: {} out of {} files\n\n"
                    "Please check the syntax errors in the .fbs file.\n"
                    "Check the debug_log.txt file for detailed error information.\n\n"
                    "The generation process has been cancelled and changes have been rolled back.",
                    m_lastFailedFile, totalSuccessfulFiles, totalFiles);
            }
            else {
                errorMsg = fmt::format(
                    "Code generation failed!\n\n"
                    "Failed: {} file(s) out of {} total files\n\n"
                    "Please fix the errors in the .fbs files and try again.\n"
                    "Check the debug_log.txt file for detailed error information.\n\n"
                    "The generation process has been cancelled and changes have been rolled back.",
                    failedFiles, totalFiles);
            }

            core::ErrorMessageBox("{}", errorMsg);

            // 이번 세션에서 생성된 파일들 삭제 (롤백)
            RollbackGeneratedFiles(existingFilesBeforeGeneration, outputFolder);

            goto cleanup;  // Success 메시지 없이 종료
        }

        // 모든 파일이 성공했을 때만 후처리 진행
        WriteLog("All files processed successfully, proceeding with cleanup...");

        // 파일 시스템 동기화 대기
        WriteLog("Waiting for file system sync...");
        //std::this_thread::sleep_for(std::chrono::milliseconds(1));

        // Server/Client 모드별 후처리
        if (IsServerMode()) {
            ProcessServerModeCleanup();
        }
        else {
            ProcessClientModeCleanup(filesBeforeGeneration);
        }

        // 생성 완료 후 모든 파일 상태 초기화
        ResetAllFileStatuses();

        // 성공 메시지 표시 (모든 파일이 성공했을 때만)
        ShowGenerationResult(totalSuccessfulFiles);

    }
    catch (const std::exception& ex) {
        WriteLog("MAIN EXCEPTION: " + std::string(ex.what()));
        core::ErrorMessageBox("Generation failed with exception:\n\n{}", ex.what());

        // 예외 발생 시에도 롤백
        try {
            RollbackGeneratedFiles(existingFilesBeforeGeneration, outputFolder);
            ResetAllFileStatuses();
        }
        catch (...) {
            WriteLog("Failed to rollback after exception");
        }
    }

cleanup:
    // 버튼 활성화 및 텍스트 복원
    m_GenerateButton.EnableWindow(TRUE);
    m_GenerateButton.SetWindowText(_T("전체 코드 생성"));

    WriteLog("=== OnBnClickedGenerate END ===");

	auto duration = std::chrono::system_clock::now() - m_generationStartTime;
	WriteLog("Total generation time (ms)", std::to_string(std::chrono::duration_cast<std::chrono::milliseconds>(duration).count()));
}

// 3. 개선된 클라이언트 모드 정리
void CFlatBufferGeneratorDlg::ProcessClientModeCleanup(const std::set<std::string>& filesBeforeGeneration)
{
    WriteLog("Client mode: Processing C# files...");

    std::string outputFolder = SafeToString(m_OutputFolder);
    auto filesAfterGeneration = GetExistingCSharpFiles(outputFolder);

    WriteLog("Files after C# generation", std::to_string(filesAfterGeneration.size()));

    // 새로 생성된 파일들과 수정된 파일들 정확히 추적
    for (const auto& currentFile : filesAfterGeneration) {
        if (filesBeforeGeneration.find(currentFile) == filesBeforeGeneration.end()) {
            // 새로 생성된 파일
            m_generatedFilesThisSession.insert(currentFile);
            UpdateFileStats(currentFile, true);
            WriteLog("Newly created file tracked: " + currentFile);
        }
        else {
            // 기존 파일 - 수정 시간이 생성 시작 시간 이후인지 확인
            if (IsFileModifiedAfterTime(currentFile, m_generationStartTime)) {
                m_generatedFilesThisSession.insert(currentFile);
                UpdateFileStats(currentFile, false);
                WriteLog("Modified file tracked: " + currentFile);
            }
        }
    }

    // 개선된 고아 파일 정리
    CleanupOrphanedCSharpFilesImproved(outputFolder, filesBeforeGeneration);
}

// 4. 정확한 파일 수정 시간 확인
bool CFlatBufferGeneratorDlg::IsFileModifiedAfterTime(const std::string& filePath,
    const std::chrono::system_clock::time_point& compareTime)
{
    try {
        if (!std::filesystem::exists(filePath)) {
            return false;
        }

        auto fileTime = std::filesystem::last_write_time(filePath);

        // filesystem::file_time_type을 system_clock::time_point로 변환
        auto sctp = std::chrono::time_point_cast<std::chrono::system_clock::duration>(
            fileTime - std::filesystem::file_time_type::clock::now() + std::chrono::system_clock::now()
        );

        bool isModified = sctp > compareTime;

        WriteLog(fmt::format("File {} modification check: {}", filePath, isModified ? "MODIFIED" : "NOT_MODIFIED"));

        return isModified;

    }
    catch (const std::exception& ex) {
        WriteLog("Exception checking file modification time: " + std::string(ex.what()));
        return false;
    }
}

// 5. 개선된 고아 파일 정리 - 추적 기반
void CFlatBufferGeneratorDlg::CleanupOrphanedCSharpFilesImproved(const std::string& outputRootFolder,
    const std::set<std::string>& filesBeforeGeneration)
{
    WriteLog("=== CleanupOrphanedCSharpFilesImproved START ===");

    try {
        std::vector<std::string> potentialOrphanedFiles;

        // 이전에 존재했지만 이번 생성에서 업데이트되지 않은 파일들 찾기
        for (const auto& oldFile : filesBeforeGeneration) {
            if (m_generatedFilesThisSession.find(oldFile) == m_generatedFilesThisSession.end()) {
                // 이번 세션에서 생성/수정되지 않은 파일
                if (std::filesystem::exists(oldFile)) {
                    potentialOrphanedFiles.push_back(oldFile);
                    WriteLog("Potential orphaned file found: " + oldFile);
                }
            }
        }

        if (potentialOrphanedFiles.empty()) {
            WriteLog("No orphaned C# files found");
            return;
        }

        WriteLog("Found potentially orphaned C# files", std::to_string(potentialOrphanedFiles.size()));

        // 사용자에게 확인 받기 (기존과 동일)
        if (ShowOrphanedFilesDialog(potentialOrphanedFiles)) {
            RemoveOrphanedFiles(potentialOrphanedFiles);
        }

    }
    catch (const std::exception& ex) {
        WriteLog("Exception in CleanupOrphanedCSharpFilesImproved: " + std::string(ex.what()));
    }

    WriteLog("=== CleanupOrphanedCSharpFilesImproved END ===");
}

// 6. 고아 파일 다이얼로그 표시
bool CFlatBufferGeneratorDlg::ShowOrphanedFilesDialog(const std::vector<std::string>& orphanedFiles)
{
    if (orphanedFiles.empty()) return false;

    std::string fileList;
    for (size_t i = 0; i < std::min((size_t)10, orphanedFiles.size()); ++i) {
        auto [szDir, szFileName, szExt] = core::FileSystem::splitpath(orphanedFiles[i]);
        fileList += "\n• " + szFileName + szExt;
    }
    if (orphanedFiles.size() > 10) {
        fileList += fmt::format("\n... and {} more files", orphanedFiles.size() - 10);
    }

    std::string message = fmt::format(
        "Found {} files that exist from previous generations but were not updated in this session:{}\n\n"
        "These files might be from renamed or deleted .fbs files.\n"
        "Would you like to remove them?",
        orphanedFiles.size(), fileList);

    auto result = ::MessageBoxA(NULL, message.c_str(), "Orphaned Files Found",
        MB_YESNO | MB_ICONQUESTION);

    return result == IDYES;
}

// 7. 고아 파일 제거
void CFlatBufferGeneratorDlg::RemoveOrphanedFiles(const std::vector<std::string>& filesToRemove)
{
    for (const auto& filePath : filesToRemove) {
        try {
            if (std::filesystem::remove(filePath)) {
                auto [szDir, szFileName, szExt] = core::FileSystem::splitpath(filePath);
                m_stats.removedFiles++;
                m_stats.removedFilesList.push_back(szFileName + szExt);
                WriteLog("Successfully removed orphaned file: " + filePath);
            }
            else {
                WriteLog("Failed to remove file (may not exist): " + filePath);
            }
        }
        catch (const std::exception& ex) {
            WriteLog("Exception removing file: " + filePath + ", Error: " + ex.what());
        }
    }
}

auto CFlatBufferGeneratorDlg::FindInfoTypeFbs() -> std::pair<std::string, bool>
{
    std::string rootFolder = SafeToString(m_RootFolder);

    auto fbsFiles = core::FileSystem::recursive_directory(rootFolder, ".fbs");
    for (const auto& file : fbsFiles) {
        auto [szDir, szFileName, szExt] = core::FileSystem::splitpath(file);
        if (szFileName == "000.INFO_TYPE") {
            return { file, true };
        }
    }
    return {};
}


auto GetReIW_VERSION(const std::string& buffer, const std::string& Version) -> std::pair<size_t, std::string>
{
	static constexpr std::string_view	delimiter = "\r\n";

    std::string result{};

	size_t _Offset = buffer.find(Version);
	if (_Offset != std::string::npos)
	{
		if (auto pos = buffer.find_first_of(delimiter, _Offset); pos != std::string::npos)
			result = buffer.substr(_Offset, pos - _Offset);
	}

    if (!result.empty())
        return { _Offset, result };

    return {};
}


void CFlatBufferGeneratorDlg::ProcessVersionProcess()
{
    auto [_FilePath, bSuccess] = FindInfoTypeFbs();
    if (!bSuccess)
    {
        WriteLog("000.INFO_TYPE.fbs not found");
        return;
    }
    auto    buffer = core::FileSystem::to_string(_FilePath);

    int     ReIW_MAJOR_VERSION{};
    int     ReIW_MINOR_VERSION{};
    int     ReIW_PATCH_VERSION{};

    //  메이저 버전
    auto [majorOffset, majorString] = GetReIW_VERSION(buffer, "ReIW_MAJOR_VERSION");
    if (majorOffset != std::string::npos)
    {
        auto    factors = core::split(majorString, "=,");
        if (factors.size() == 2 && core::is_integer(factors.back()))
            ReIW_MAJOR_VERSION = core::to_value<int>(factors.back());
    }

    //  마이너 버전
	auto [minorOffset, minorString] = GetReIW_VERSION(buffer, "ReIW_MINOR_VERSION");
	if (minorOffset != std::string::npos)
	{
		auto    factors = core::split(minorString, "=,");
		if (factors.size() == 2 && core::is_integer(factors.back()))
            ReIW_MINOR_VERSION = core::to_value<int>(factors.back());
	}

    ++ReIW_MINOR_VERSION;
    if (ReIW_MINOR_VERSION >= 100)
    {
        ++ReIW_MAJOR_VERSION;
        ReIW_MINOR_VERSION = 0;
    }

    buffer.replace(minorOffset, minorString.length(), fmt::format("ReIW_MINOR_VERSION = {},", ReIW_MINOR_VERSION));
    buffer.replace(majorOffset, majorString.length(), fmt::format("ReIW_MAJOR_VERSION = {},", ReIW_MAJOR_VERSION));
    

    core::FileSystem::to_file(_FilePath, buffer);
}

// 8. 파일 처리 로직 분리
int CFlatBufferGeneratorDlg::ProcessAllFiles()
{
    std::string outputRootFolder = SafeToString(m_OutputFolder);
    std::string flatc = fmt::format("{}/{}", SafeToString(m_ExecFolder), "flatc.exe");
    std::string base_options = GetCurrentOptions();

    auto [baseRootPath, _1, _2] = core::FileSystem::splitpath(SafeToString(m_RootFolder));
    baseRootPath = fmt::format("{}\\{}", baseRootPath, _1);
    std::replace(baseRootPath.begin(), baseRootPath.end(), '\\', '/');

    int totalSuccessfulFiles = 0;
    int fileIndex = 0;

    for (const auto& fbsFile : m_lstFiles) {
        WriteLog("Processing file #" + std::to_string(++fileIndex), fbsFile);
        
        try {
			auto begin = std::chrono::system_clock::now();

            if (ProcessSingleFile(fbsFile, baseRootPath, outputRootFolder, flatc, base_options)) {
                totalSuccessfulFiles++;

                // 성공한 파일의 예상 출력 파일을 추적에 추가
                TrackExpectedOutputFile(fbsFile, baseRootPath, outputRootFolder);
            }
            else {
                // 실패한 파일이 발생하면 즉시 중단
                WriteLog("FILE PROCESSING FAILED, stopping generation: " + fbsFile);

                // 실패한 파일 정보를 멤버 변수에 저장 (나중에 오류 메시지에서 사용)
                auto [szDir, szFileName, szExt] = core::FileSystem::splitpath(fbsFile);
                m_lastFailedFile = szFileName + szExt;

                return totalSuccessfulFiles; // 즉시 반환
            }

            // 파일 간 안전한 간격
			//if (fileIndex < m_lstFiles.size()) {
			//	std::this_thread::sleep_for(std::chrono::milliseconds(1));
			//}

			auto duration = std::chrono::system_clock::now() - begin;
			WriteLog(fbsFile + " generation time (ms) ", std::to_string(std::chrono::duration_cast<std::chrono::milliseconds>(duration).count()));

        }
        catch (const std::exception& ex) {
            WriteLog("Exception processing file: " + fbsFile + ", Error: " + ex.what());

            // 예외가 발생해도 즉시 중단
            auto [szDir, szFileName, szExt] = core::FileSystem::splitpath(fbsFile);
            m_lastFailedFile = szFileName + szExt;
            return totalSuccessfulFiles;
        }
    }

    return totalSuccessfulFiles;
}


bool CFlatBufferGeneratorDlg::ProcessSingleFile(const std::string& fbsFile, const std::string& baseRootPath, const std::string& outputRootFolder, const std::string& flatc, const std::string& base_options)
{
    try {
        auto [szDir, szFileName, szExt] = core::FileSystem::splitpath(fbsFile);
        WriteLog("  Processing: " + szFileName + szExt);

        std::string oFolder;

        // Server/Client 모드에 따른 출력 폴더 결정
        if (IsClientMode()) {
            oFolder = outputRootFolder;
        }
        else {
            // Server 모드 기존 로직
            if (baseRootPath == szDir) {
                oFolder = outputRootFolder;
            }
            else {
                auto dirParts = core::split(szDir, "/");
                if (!dirParts.empty()) {
                    std::string lastDir = dirParts.back();
                    if (lastDir == "FlatBuffers") {
                        oFolder = outputRootFolder;
                    }
                    else {
                        oFolder = fmt::format("{}\\{}", outputRootFolder, lastDir);
                    }
                }
            }
        }

        if (!std::filesystem::exists(oFolder)) {
            std::filesystem::create_directories(oFolder);
        }

        std::replace(oFolder.begin(), oFolder.end(), '\\', '/');

        // flatc 실행 (stderr도 캡처)
        try {
            auto CommandLine = fmt::format("{} {} -o {} {}", flatc, base_options, oFolder, fbsFile);
            WriteLog("  CommandLine: " + CommandLine);

            // subprocess::Popen을 사용하여 stdout과 stderr 모두 캡처
            subprocess::Popen proc(CommandLine,
                subprocess::output{ subprocess::PIPE },
                subprocess::error{ subprocess::PIPE });

            auto result = proc.communicate();
            int retcode = proc.retcode();

            // stdout과 stderr 모두 확인
            std::string stdoutMsg;
            std::string stderrMsg;

            if (result.first.length > 0) {
                stdoutMsg = std::string(result.first.buf.data(), result.first.length);
                WriteLog("  stdout: " + stdoutMsg);
            }

            if (result.second.length > 0) {
                stderrMsg = std::string(result.second.buf.data(), result.second.length);
                WriteLog("  stderr: " + stderrMsg);
            }

            // return code가 0이 아니면 실패
            if (retcode != 0) {
                WriteLog("  COMPILATION FAILED - return code: " + std::to_string(retcode));

                std::string errorMsg = stderrMsg.empty() ? stdoutMsg : stderrMsg;
                if (errorMsg.empty()) {
                    errorMsg = "Unknown compilation error (return code: " + std::to_string(retcode) + ")";
                }

                // 오류 정보를 로그에만 기록, 메시지박스는 표시하지 않음
                WriteLog("  ERROR DETAILS: " + errorMsg);
                return false;
            }

            // return code가 0이어도 stderr에 오류 메시지가 있는지 확인
            if (!stderrMsg.empty()) {
                std::string lowerErrorMsg = stderrMsg;
                std::transform(lowerErrorMsg.begin(), lowerErrorMsg.end(), lowerErrorMsg.begin(), ::tolower);

                if (lowerErrorMsg.find("error:") != std::string::npos ||
                    lowerErrorMsg.find("syntax error") != std::string::npos ||
                    lowerErrorMsg.find("parse error") != std::string::npos ||
                    lowerErrorMsg.find("failed") != std::string::npos ||
                    lowerErrorMsg.find("invalid") != std::string::npos ||
                    lowerErrorMsg.find("undefined") != std::string::npos ||
                    lowerErrorMsg.find("missing") != std::string::npos ||
                    lowerErrorMsg.find("expected") != std::string::npos) {

                    WriteLog("  COMPILATION ERROR detected in stderr: " + stderrMsg);
                    // 오류 정보를 로그에만 기록, 메시지박스는 표시하지 않음
                    return false;
                }
                else {
                    // 경고나 정보성 메시지인 경우
                    WriteLog("  Command completed with stderr output (warning): " + stderrMsg);
                }
            }

            WriteLog("  File processed successfully");
            return true;

        }
        catch (const std::exception& ex) {
            WriteLog("  Exception during flatc execution: " + std::string(ex.what()));
            // 예외 정보를 로그에만 기록, 메시지박스는 표시하지 않음
            return false;
        }

    }
    catch (const std::exception& ex) {
        WriteLog("Exception in ProcessSingleFile: " + std::string(ex.what()));
        // 예외 정보를 로그에만 기록, 메시지박스는 표시하지 않음
        return false;
    }
}

// 9. 예상 출력 파일 추적
void CFlatBufferGeneratorDlg::TrackExpectedOutputFile(const std::string& fbsFile,
    const std::string& baseRootPath,
    const std::string& outputRootFolder)
{
    try {
        auto [szDir, szFileName, szExt] = core::FileSystem::splitpath(fbsFile);

        std::string expectedOutputFile;

        if (IsClientMode()) {
            // C# 모드: 모든 파일이 루트에 생성
            expectedOutputFile = fmt::format("{}/{}.cs", outputRootFolder, szFileName);
        }
        else {
            // C++ 모드: 기존 로직 유지
            expectedOutputFile = fmt::format("{}/{}_generated.h", outputRootFolder, szFileName);
        }

        std::replace(expectedOutputFile.begin(), expectedOutputFile.end(), '\\', '/');

        m_generatedFilesThisSession.insert(expectedOutputFile);
        WriteLog("Expected output file tracked: " + expectedOutputFile);

    }
    catch (const std::exception& ex) {
        WriteLog("Exception tracking expected output file: " + std::string(ex.what()));
    }
}


void CFlatBufferGeneratorDlg::ProcessServerModeCleanup()
{
    WriteLog("Server mode: Creating include file and cleaning up...");

    std::string outputRootFolder = SafeToString(m_OutputFolder);

    // Include 파일 생성
    std::string includeFullPath = fmt::format("{}\\flatbuffer_include_generated.h", outputRootFolder);
    std::replace(includeFullPath.begin(), includeFullPath.end(), '\\', '/');
    bool includeExistedBefore = std::filesystem::exists(includeFullPath);

    CreateIncludeFile(outputRootFolder);

    // Include 파일 통계 업데이트
    if (std::filesystem::exists(includeFullPath)) {
        UpdateFileStats(includeFullPath, !includeExistedBefore);
        m_generatedFilesThisSession.insert(includeFullPath);
    }

    // C++ 파일 정리
    CleanupCppFiles(outputRootFolder);
}



void CFlatBufferGeneratorDlg::ShowGenerationResult(int totalSuccessfulFiles)
{
    std::string successMsg;
    if (IsServerMode()) {
        successMsg = fmt::format("C++ files generated successfully!\n\nProcessed: {}/{} files\n{}",
            totalSuccessfulFiles, m_lstFiles.size(), m_stats.GetSummary());
    }
    else {
        successMsg = fmt::format("C# files generated successfully!\n\nProcessed: {}/{} files\n{}",
            totalSuccessfulFiles, m_lstFiles.size(), m_stats.GetSummary());
    }

    // 실패한 파일이 있으면 경고 표시
    if (totalSuccessfulFiles < m_lstFiles.size()) {
        int failedFiles = m_lstFiles.size() - totalSuccessfulFiles;
        successMsg += fmt::format("\n\nWarning: {} file(s) failed to process", failedFiles);
    }

    // 상세 정보 추가
    if (!m_stats.createdFilesList.empty() || !m_stats.modifiedFilesList.empty() || !m_stats.removedFilesList.empty()) {
        successMsg += "\n\nDetails:";

        if (!m_stats.createdFilesList.empty()) {
            successMsg += fmt::format("\n• Created ({}):", m_stats.createdFiles);
            for (size_t i = 0; i < std::min((size_t)5, m_stats.createdFilesList.size()); ++i) {
                successMsg += "\n  - " + m_stats.createdFilesList[i];
            }
            if (m_stats.createdFilesList.size() > 5) {
                successMsg += fmt::format("\n  ... and {} more", m_stats.createdFilesList.size() - 5);
            }
        }

        if (!m_stats.modifiedFilesList.empty()) {
            successMsg += fmt::format("\n• Modified ({}):", m_stats.modifiedFiles);
            for (size_t i = 0; i < std::min((size_t)5, m_stats.modifiedFilesList.size()); ++i) {
                successMsg += "\n  - " + m_stats.modifiedFilesList[i];
            }
            if (m_stats.modifiedFilesList.size() > 5) {
                successMsg += fmt::format("\n  ... and {} more", m_stats.modifiedFilesList.size() - 5);
            }
        }

        if (!m_stats.removedFilesList.empty()) {
            successMsg += fmt::format("\n• Removed ({}):", m_stats.removedFiles);
            for (size_t i = 0; i < std::min((size_t)5, m_stats.removedFilesList.size()); ++i) {
                successMsg += "\n  - " + m_stats.removedFilesList[i];
            }
            if (m_stats.removedFilesList.size() > 5) {
                successMsg += fmt::format("\n  ... and {} more", m_stats.removedFilesList.size() - 5);
            }
        }
    }

    core::SuccessMessageBox(successMsg);
}

void CFlatBufferGeneratorDlg::CreateIncludeFile(const std::string& outputRootFolder)
{
    const std::string include_filename = "flatbuffer_include_generated.h";
    WriteLog("include_filename", include_filename);

    std::string buffer{};
    buffer += std::format("/////////////////////////////////////////////////////////////////////////////\n");
    buffer += std::format("// {}\n", include_filename);
    buffer += std::format("// automatically generated by the FlatBufferGenerator, do not modify\n");
    buffer += std::format("#pragma once\n\n");

    auto IncludeFullPath = std::format("{}\\{}", outputRootFolder, include_filename);
    WriteLog("IncludeFullPath", IncludeFullPath);

    core::FileSystem::to_file(IncludeFullPath, buffer, std::ios::trunc);
    WriteLog("Header written to file");

    // const 매개변수를 복사본으로 만들어서 수정
    std::string normalizedOutputRoot = outputRootFolder;
    std::replace(normalizedOutputRoot.begin(), normalizedOutputRoot.end(), '\\', '/');
    WriteLog("outputRootFolder after final replace", normalizedOutputRoot);

    auto filelist = core::FileSystem::recursive_directory(normalizedOutputRoot, ".h");
    WriteLog("Found header files count", std::to_string(filelist.size()));

    // 파일들을 루트 파일과 서브폴더 파일로 분류
    std::vector<std::string> rootFiles;
    std::vector<std::string> subFolderFiles;

    for (const auto& e : filelist)
    {
        try {
            auto [szDir, szFileName, szExt] = core::FileSystem::splitpath(e);

            // include 파일 자체는 건너뛰기
            if (szFileName == include_filename.substr(0, include_filename.find('.'))) {
                WriteLog("Skipping include file itself: " + szFileName);
                continue;
            }

            // 두 경로를 정규화해서 비교
            std::string normalizedSzDir = szDir;
            std::string workingOutputRoot = normalizedOutputRoot;

            // 1. 백슬래시를 슬래시로 통일
            std::replace(normalizedSzDir.begin(), normalizedSzDir.end(), '\\', '/');

            // 2. 드라이브 문자 제거 (D:, C: 등)
            if (normalizedSzDir.length() >= 3 && normalizedSzDir[1] == ':') {
                normalizedSzDir = normalizedSzDir.substr(2);
            }
            if (workingOutputRoot.length() >= 3 && workingOutputRoot[1] == ':') {
                workingOutputRoot = workingOutputRoot.substr(2);
            }

            // 3. 끝에 슬래시 확인
            if (!workingOutputRoot.empty() && workingOutputRoot.back() != '/') {
                workingOutputRoot += '/';
            }
            if (!normalizedSzDir.empty() && normalizedSzDir.back() != '/') {
                normalizedSzDir += '/';
            }

            if (workingOutputRoot == normalizedSzDir) {
                // 루트 폴더 파일
                rootFiles.push_back(e);
                WriteLog("Added to root files: " + szFileName);
            }
            else {
                // 서브폴더 파일
                subFolderFiles.push_back(e);
                WriteLog("Added to subfolder files: " + szFileName);
            }
        }
        catch (const std::exception& ex) {
            WriteLog("EXCEPTION in file classification: " + std::string(ex.what()));
        }
    }

    // 루트 파일들을 정렬 (숫자로 시작하는 파일은 내림차순, 그 외는 알파벳 순) -> 오름차순으로 변경
    std::sort(rootFiles.begin(), rootFiles.end(), [](const std::string& a, const std::string& b) {
        auto [szDirA, szFileNameA, szExtA] = core::FileSystem::splitpath(a);
        auto [szDirB, szFileNameB, szExtB] = core::FileSystem::splitpath(b);

        // 두 파일 모두 숫자로 시작하는지 확인
        bool aStartsWithDigit = !szFileNameA.empty() && std::isdigit(szFileNameA[0]);
        bool bStartsWithDigit = !szFileNameB.empty() && std::isdigit(szFileNameB[0]);

        if (aStartsWithDigit && bStartsWithDigit) {
            // 둘 다 숫자로 시작하면 내림차순 정렬 (큰 번호부터) -> 오름차순으로 변경..
            return szFileNameA < szFileNameB;
        }
        else if (aStartsWithDigit && !bStartsWithDigit) {
            // a만 숫자로 시작하면 a가 먼저
            return true;
        }
        else if (!aStartsWithDigit && bStartsWithDigit) {
            // b만 숫자로 시작하면 b가 먼저
            return false;
        }
        else {
            // 둘 다 숫자로 시작하지 않으면 알파벳 순
            return szFileNameA < szFileNameB;
        }
        });

    WriteLog("Root files after sorting:", "");
    for (const auto& file : rootFiles) {
        auto [szDir, szFileName, szExt] = core::FileSystem::splitpath(file);
        WriteLog("  " + szFileName);
    }

    // 1. 먼저 루트 폴더 파일들을 include (정렬된 순서대로)
    for (const auto& e : rootFiles) {
        try {
            auto [szDir, szFileName, szExt] = core::FileSystem::splitpath(e);
            buffer = std::format("#include \"./{}.h\"\n", szFileName);
            WriteLog("Root include line: " + buffer);
            core::FileSystem::to_file(IncludeFullPath, buffer, std::ios::app);
        }
        catch (const std::exception& ex) {
            WriteLog("EXCEPTION in root file processing: " + std::string(ex.what()));
        }
    }

    // 2. 그 다음 서브폴더 파일들을 include
    for (const auto& e : subFolderFiles) {
        try {
            auto [szDir, szFileName, szExt] = core::FileSystem::splitpath(e);

            std::string normalizedSzDir = szDir;
            std::string workingOutputRoot = normalizedOutputRoot;

            // 정규화 과정 (위와 동일)
            std::replace(normalizedSzDir.begin(), normalizedSzDir.end(), '\\', '/');

            if (normalizedSzDir.length() >= 3 && normalizedSzDir[1] == ':') {
                normalizedSzDir = normalizedSzDir.substr(2);
            }
            if (workingOutputRoot.length() >= 3 && workingOutputRoot[1] == ':') {
                workingOutputRoot = workingOutputRoot.substr(2);
            }

            if (!workingOutputRoot.empty() && workingOutputRoot.back() != '/') {
                workingOutputRoot += '/';
            }
            if (!normalizedSzDir.empty() && normalizedSzDir.back() != '/') {
                normalizedSzDir += '/';
            }

            if (normalizedSzDir.length() > workingOutputRoot.length() &&
                normalizedSzDir.substr(0, workingOutputRoot.length()) == workingOutputRoot) {

                std::string relativePath = normalizedSzDir.substr(workingOutputRoot.length());

                // 앞의 슬래시 제거 (있다면)
                if (!relativePath.empty() && relativePath[0] == '/') {
                    relativePath = relativePath.substr(1);
                }
                // 뒤의 슬래시 제거 (있다면)
                if (!relativePath.empty() && relativePath.back() == '/') {
                    relativePath.pop_back();
                }

                // FlatBuffers 폴더는 루트 레벨로 처리
                if (relativePath == "FlatBuffers") {
                    buffer = std::format("#include \"./{}.h\"\n", szFileName);
                    WriteLog("FlatBuffers folder as root include: " + buffer);
                }
                else {
                    // 다른 서브폴더 파일 - ./폴더명/파일명.h 형식
                    buffer = std::format("#include \"./{}/{}.h\"\n", relativePath, szFileName);
                    WriteLog("Subfolder include: " + buffer);
                }

                core::FileSystem::to_file(IncludeFullPath, buffer, std::ios::app);
            }
        }
        catch (const std::exception& ex) {
            WriteLog("EXCEPTION in subfolder file processing: " + std::string(ex.what()));
        }
    }
}

LRESULT CFlatBufferGeneratorDlg::OnUpdateUI(WPARAM wParam, LPARAM lParam)
{
    RefreshFileList();
    return 0;
}

void CFlatBufferGeneratorDlg::RollbackGeneratedFiles(const std::set<std::string>& existingFilesBeforeGeneration, const std::string& outputFolder)
{
    WriteLog("=== RollbackGeneratedFiles START ===");

    int rolledBackFiles = 0;

    try {
        // 현재 출력 폴더의 모든 파일 확인
        std::vector<std::string> currentFiles;

        if (IsServerMode()) {
            // C++ 모드: .h 파일들 확인
            currentFiles = core::FileSystem::recursive_directory(outputFolder, ".h");
        }
        else {
            // C# 모드: .cs 파일들 확인
            currentFiles = core::FileSystem::recursive_directory(outputFolder, ".cs");
        }

        WriteLog("Current files in output folder", std::to_string(currentFiles.size()));
        WriteLog("Files that existed before generation", std::to_string(existingFilesBeforeGeneration.size()));

        // 이번 세션에서 새로 생성된 파일들을 찾아서 삭제
        for (const auto& currentFile : currentFiles) {
            std::string normalizedCurrentFile = currentFile;
            std::replace(normalizedCurrentFile.begin(), normalizedCurrentFile.end(), '\\', '/');

            // 기존에 없던 파일이면 삭제
            if (existingFilesBeforeGeneration.find(normalizedCurrentFile) == existingFilesBeforeGeneration.end()) {
                try {
                    if (std::filesystem::remove(currentFile)) {
                        rolledBackFiles++;
                        WriteLog("Rolled back (removed) file: " + currentFile);

                        auto [szDir, szFileName, szExt] = core::FileSystem::splitpath(currentFile);
                        WriteLog("  Removed: " + szFileName + szExt);
                    }
                }
                catch (const std::exception& ex) {
                    WriteLog("Failed to remove file during rollback: " + currentFile + ", Error: " + ex.what());
                }
            }
        }

        // include 파일도 삭제 (Server 모드에서)
        if (IsServerMode()) {
            std::string includeFile = fmt::format("{}/flatbuffer_include_generated.h", outputFolder);
            std::replace(includeFile.begin(), includeFile.end(), '\\', '/');

            if (std::filesystem::exists(includeFile) &&
                existingFilesBeforeGeneration.find(includeFile) == existingFilesBeforeGeneration.end()) {
                try {
                    if (std::filesystem::remove(includeFile)) {
                        rolledBackFiles++;
                        WriteLog("Rolled back include file: " + includeFile);
                    }
                }
                catch (const std::exception& ex) {
                    WriteLog("Failed to remove include file during rollback: " + std::string(ex.what()));
                }
            }
        }

        WriteLog("Rollback completed", fmt::format("Removed {} files", rolledBackFiles));

        if (rolledBackFiles > 0) {
            WriteLog("Rollback summary: Removed " + std::to_string(rolledBackFiles) + " files that were generated in this failed session");
        }
        else {
            WriteLog("Rollback summary: No files needed to be removed");
        }

    }
    catch (const std::exception& ex) {
        WriteLog("Exception during rollback: " + std::string(ex.what()));
    }

    WriteLog("=== RollbackGeneratedFiles END ===");
}