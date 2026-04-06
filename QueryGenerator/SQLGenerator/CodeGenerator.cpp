// CppGenerator.cpp : CCodeGenerator Class implementation
//

#include "StdAfx.h"
#include "SQLServer.h"
#include "CodeGenerator.h"
#include "SQLGeneratorDlg.h"
#include <locale.h>
#include <fstream>
#include <chrono>
#include <iomanip>

// Implementing constructors and destructors
CCodeGenerator::CCodeGenerator(CSQLDB& db, CString& databaseName, const CString& procedure_name,
    const std::vector<PARAM_INFO>& params, const std::vector<RESULT_INFO>& results, BOOL bReturn /*= TRUE*/)
    : m_DB(db)
    , m_DataBaseName(databaseName)
    , m_ProcedureName(::to_string(procedure_name))
    , m_ClassName(procedure_name)
    , m_bReturn(bReturn)
    , m_lstParams(params)
    , m_lstResults(results)
{
    ::setlocale(LC_ALL, "");
    m_ClassName.MakeUpper();
}

CCodeGenerator::~CCodeGenerator()
{
}

// 개선된 Generate 함수
HRESULT CCodeGenerator::Generate(bool bCodeAll /*= false*/)
{
    std::string oProjectFolder = ::to_string(g_OutPutFolder);
    if (oProjectFolder.empty())
    {
        oProjectFolder = ".";
    }

    // 폴더 생성 및 권한 확인
    auto oFolder = fmt::format("{}/{}", oProjectFolder, ::to_string(m_DataBaseName));

    if (!CreateDirectorySafe(oFolder))
    {
        LogError("Failed to create or access directory: " + oFolder);
        return E_FAIL;
    }

    CString strFileName = m_ClassName + _T("_generated.h");
    m_FileFullPath = fmt::format("{}\\{}", oFolder, ::to_string(strFileName));

    // 기존 파일이 있다면 백업 생성
    std::string backupPath;
    if (std::filesystem::exists(m_FileFullPath))
    {
        backupPath = m_FileFullPath + ".bak";
        try
        {
            std::filesystem::copy_file(m_FileFullPath, backupPath,
                std::filesystem::copy_options::overwrite_existing);
        }
        catch (const std::exception& e)
        {
            LogError("Failed to create backup: " + std::string(e.what()));
        }
    }

    // 파일 생성 시도 (재시도 로직 포함)
    bool generateSuccess = false;
    for (int retry = 0; retry < MAX_RETRY_COUNT; retry++)
    {
        try
        {
            // 모든 쓰기 작업을 순차적으로 수행하고 검증
            if (!WriteFileHeaderSafe(strFileName)) throw std::runtime_error("WriteFileHeader failed");
            if (!WriteClassHeaderSafe()) throw std::runtime_error("WriteClassHeader failed");
            if (!WriteInputParametersSafe()) throw std::runtime_error("WriteInputParameters failed");
            if (!WriteResultStructSetSafe()) throw std::runtime_error("WriteResultStructSet failed");
            if (!WriteResultRepoSafe()) throw std::runtime_error("WriteResultRepo failed");
            if (!WriteGetDatabaseSafe()) throw std::runtime_error("WriteGetDatabase failed");
            if (!WriteGetQueryStringSafe()) throw std::runtime_error("WriteGetQueryString failed");
            if (!WriteSetEmptySafe()) throw std::runtime_error("WriteSetEmpty failed");
            if (!WriteToJsonSafe()) throw std::runtime_error("WriteToJson failed");
            if (!WriteBindParametersSafe()) throw std::runtime_error("WriteBindParameters failed");
            if (!WriteFetchAllSafe()) throw std::runtime_error("WriteFetchAll failed");
            if (!WriteClassFooterSafe()) throw std::runtime_error("WriteClassFooter failed");

            // 파일 무결성 검증
            if (!ValidateGeneratedFile())
            {
                throw std::runtime_error("Generated file validation failed");
            }

            generateSuccess = true;
            break;
        }
        catch (const std::exception& e)
        {
            LogError("Generation attempt " + std::to_string(retry + 1) + " failed: " + e.what());

            // 생성 실패시 파일 삭제
            if (std::filesystem::exists(m_FileFullPath))
            {
                try { std::filesystem::remove(m_FileFullPath); }
                catch (...) {}
            }

            if (retry == MAX_RETRY_COUNT - 1)
            {
                LogError("File generation failed after " + std::to_string(MAX_RETRY_COUNT) + " retries");

                // 백업이 있다면 복원
                if (!backupPath.empty() && std::filesystem::exists(backupPath))
                {
                    try
                    {
                        std::filesystem::copy_file(backupPath, m_FileFullPath);
                        LogError("Restored from backup file");
                    }
                    catch (...)
                    {
                        LogError("Failed to restore from backup");
                    }
                }
                return E_FAIL;
            }

            Sleep(RETRY_DELAY_MS * (retry + 1)); // 점진적 지연
        }
    }

    // Include 파일 생성
    if (generateSuccess && !GenerateIncludeFileSafe(oProjectFolder))
    {
        LogError("Include file generation failed, but main file was created successfully");
    }

    // 백업 파일 정리
    if (!backupPath.empty() && std::filesystem::exists(backupPath))
    {
        try { std::filesystem::remove(backupPath); }
        catch (...) {}
    }

    return generateSuccess ? S_OK : E_FAIL;
}

// 안전한 디렉토리 생성 함수
bool CCodeGenerator::CreateDirectorySafe(const std::string& path)
{
    for (int retry = 0; retry < MAX_RETRY_COUNT; retry++)
    {
        try
        {
            // 폴더 생성
            if (!std::filesystem::exists(path))
            {
                if (!std::filesystem::create_directories(path))
                {
                    throw std::runtime_error("Failed to create directory: " + path);
                }
            }

            // 폴더 쓰기 권한 확인
            auto testFile = fmt::format("{}/test_write_permission.tmp", path);
            {
                std::ofstream test(testFile);
                if (!test.is_open())
                {
                    throw std::runtime_error("No write permission for directory: " + path);
                }
                test << "test";
            }
            try { std::filesystem::remove(testFile); }
            catch (...) {}

            return true; // 성공
        }
        catch (const std::exception& e)
        {
            if (retry == MAX_RETRY_COUNT - 1)
            {
                LogError("Directory creation failed after retries: " + std::string(e.what()));
                return false;
            }
            Sleep(RETRY_DELAY_MS);
        }
    }
    return false;
}

// 안전한 파일 쓰기 함수
bool CCodeGenerator::WriteToFileSafe(const std::string& buffer, std::ios::openmode mode)
{
    for (int retry = 0; retry < MAX_RETRY_COUNT; retry++)
    {
        try
        {
            std::ofstream file(m_FileFullPath, mode);
            if (!file.is_open())
            {
                throw std::runtime_error("Failed to open file: " + m_FileFullPath);
            }

            file << buffer;
            file.flush();

            if (file.fail())
            {
                throw std::runtime_error("Failed to write to file: " + m_FileFullPath);
            }

            file.close();
            return true;
        }
        catch (const std::exception& e)
        {
            if (retry == MAX_RETRY_COUNT - 1)
            {
                LogError("File write failed after retries: " + std::string(e.what()));
                return false;
            }
            Sleep(RETRY_DELAY_MS);
        }
    }
    return false;
}

// 안전한 파일 쓰기 함수들
bool CCodeGenerator::WriteFileHeaderSafe(CString& strFile)
{
    std::string buffer{};
    buffer += std::format("/////////////////////////////////////////////////////////////////////////////\n");
    buffer += std::format("// {}\n", core::to_string((LPCWSTR)strFile));
    buffer += std::format("// automatically generated by the QueryGenerator compiler, do not modify\n");
    buffer += std::format("\n");
    buffer += std::format("#pragma once\n\n");
    return WriteToFileSafe(buffer, std::ios::trunc);
}

bool CCodeGenerator::WriteClassHeaderSafe()
{
    std::string buffer{};
    INDENT_TABS(buffer, 0); buffer += std::format("// class declaration\n");
    INDENT_TABS(buffer, 0); buffer += std::format("class {} : public ASE::Query\n", core::to_string((LPCWSTR)m_ClassName));
    INDENT_TABS(buffer, 0); buffer += std::format("{{\n");
    return WriteToFileSafe(buffer, std::ios::app);
}

bool CCodeGenerator::WriteInputParametersSafe()
{
    std::string buffer{};
    INDENT_TABS(buffer, 0); buffer += std::format("public:\n");
    INDENT_TABS(buffer, 1); buffer += std::format("/////////////////////////////////////////////////////////////////////////////\n");
    INDENT_TABS(buffer, 1); buffer += std::format("// @IN/OUT parameters\n");

    for (auto& e : m_lstParams)
    {
        std::string sComment = std::format("// [{},Param{:02d}] @{} {}\n", e.m_Mode, e.m_Pos, e.m_Name, e.m_Type);
        INDENT_TABS(buffer, 1); buffer += std::format("{}{}", GetCppDeclareVariable_s(e), sComment);
    }

    buffer += std::format("\n");
    return WriteToFileSafe(buffer, std::ios::app);
}

bool CCodeGenerator::WriteResultStructSetSafe()
{
    std::string buffer{};

    if (!m_lstResults.empty())
    {
        auto WriteResultStructColumns = [&](const RESULT_INFO& result)
            {
                for (auto& row : result.m_Columns)
                {
                    std::string sComment = std::format("// [Col{:02d}] {} {}\n", row.m_Pos, row.m_Name, row.m_Type);
                    INDENT_TABS(buffer, 2); buffer += std::format("{}{}", GetCppDeclareVariable_s(row), sComment);
                }
            };

        for (const auto& e : m_lstResults)
        {
            INDENT_TABS(buffer, 1); buffer += std::format("/////////////////////////////////////////////////////////////////////////////\n");
            INDENT_TABS(buffer, 1); buffer += std::format("// @OUT tagSET_{} struct\n", e.m_Number);
            INDENT_TABS(buffer, 1); buffer += std::format("struct tagSET_{}\n", e.m_Number);
            INDENT_TABS(buffer, 1); buffer += std::format("{{\n");
            WriteResultStructColumns(e);
            INDENT_TABS(buffer, 1); buffer += std::format("}} SET_{};\n\n", e.m_Number);
        }
    }

    INDENT_TABS(buffer, 1); buffer += std::format("using SharedPtr = std::shared_ptr<{}>;\n", core::to_string((LPCWSTR)m_ClassName));
    INDENT_TABS(buffer, 1); buffer += std::format("using WeakPtr = std::weak_ptr<{}>;\n\n", core::to_string((LPCWSTR)m_ClassName));
    return WriteToFileSafe(buffer, std::ios::app);
}

bool CCodeGenerator::WriteResultRepoSafe()
{
    std::string buffer{};

    if (!m_lstResults.empty())
    {
        for (const auto& e : m_lstResults)
        {
            INDENT_TABS(buffer, 1); buffer += std::format("std::vector<tagSET_{0}>\trepo_{0}{{}};\n", e.m_Number);
        }
        buffer += std::format("\n");
    }

    INDENT_TABS(buffer, 1); buffer += std::format("~{}()\n", core::to_string((LPCWSTR)m_ClassName));
    INDENT_TABS(buffer, 1); buffer += std::format("{{\n");
    if (!m_lstResults.empty())
    {
        for (const auto& e : m_lstResults)
        {
            INDENT_TABS(buffer, 2); buffer += std::format("decltype(repo_{0})().swap(repo_{0});\n", e.m_Number);
        }
    }
    INDENT_TABS(buffer, 1); buffer += std::format("}}\n");

    INDENT_TABS(buffer, 1); buffer += std::format("bool empty()\n");
    INDENT_TABS(buffer, 1); buffer += std::format("{{\n");
    if (!m_lstResults.empty())
    {
        for (const auto& e : m_lstResults)
        {
            INDENT_TABS(buffer, 2); buffer += std::format("if (!repo_{0}.empty()) return false;\n", e.m_Number);
        }
    }
    INDENT_TABS(buffer, 2); buffer += std::format("return true;\n");
    INDENT_TABS(buffer, 1); buffer += std::format("}}\n");

    if (!m_lstResults.empty())
    {
        for (const auto& e : m_lstResults)
        {
            INDENT_TABS(buffer, 1); buffer += std::format("auto\tGetSET_{0}() -> decltype(repo_{0})& {{ return repo_{0}; }}\n", e.m_Number);
        }
    }

    buffer += std::format("\n");
    return WriteToFileSafe(buffer, std::ios::app);
}

bool CCodeGenerator::WriteGetDatabaseSafe()
{
    std::string buffer{};
    INDENT_TABS(buffer, 0); buffer += std::format("public:\n");
    INDENT_TABS(buffer, 1); buffer += std::format("virtual std::string GetDatabase() override\n");
    INDENT_TABS(buffer, 1); buffer += std::format("{{\n");
    INDENT_TABS(buffer, 2); buffer += std::format("return std::string(\"{}\");\n", core::to_string((LPCWSTR)m_DataBaseName));
    INDENT_TABS(buffer, 1); buffer += std::format("}}\n");
    return WriteToFileSafe(buffer, std::ios::app);
}

bool CCodeGenerator::WriteGetQueryStringSafe()
{
    std::string buffer{};
    INDENT_TABS(buffer, 1); buffer += std::format("virtual std::string GetQueryString() override\n");
    INDENT_TABS(buffer, 1); buffer += std::format("{{\n");
    INDENT_TABS(buffer, 2); buffer += std::format("return std::string(\"{}\");\n", MakeQuery());
    INDENT_TABS(buffer, 1); buffer += std::format("}}\n");
    return WriteToFileSafe(buffer, std::ios::app);
}

bool CCodeGenerator::WriteSetEmptySafe()
{
    std::string buffer{};
    INDENT_TABS(buffer, 1); buffer += std::format("void SetEmpty() override\n");
    INDENT_TABS(buffer, 1); buffer += std::format("{{\n");
    if (!m_lstResults.empty())
    {
        INDENT_TABS(buffer, 2); buffer += std::format("Query::SetEmpty();\n");
        for (const auto& e : m_lstResults)
        {
            INDENT_TABS(buffer, 2); buffer += std::format("repo_{}.clear();\n", e.m_Number);
        }
    }
    INDENT_TABS(buffer, 1); buffer += std::format("}}\n\n");
    return WriteToFileSafe(buffer, std::ios::app);
}

bool CCodeGenerator::WriteToJsonSafe()
{
	std::string buffer{};

    auto    RemovePrefix = [](const std::string & Key) -> std::string
    {
		if (Key.size() > 3 && Key.compare(0, 3, "in_") == 0)
			return Key.substr(3);
        return Key;
    };

	INDENT_TABS(buffer, 1); buffer += std::format("Json::Value ToJson() override\n");
	INDENT_TABS(buffer, 1); buffer += std::format("{{\n");
    INDENT_TABS(buffer, 2); buffer += std::format("Json::Value root;\n");
	for (auto& e : m_lstParams)
	{
        auto Key = RemovePrefix(e.m_Name);
        auto Value = e.m_Name;

        std::string SingleLineComment{};
        switch (e.m_eSqlType)
        {
        case MYSQL_TYPE_BLOB:
        case MYSQL_TYPE_JSON:
        case MYSQL_TYPE_TIMESTAMP:
        case MYSQL_TYPE_DATETIME:
            SingleLineComment = "//";
            break;
        }
		INDENT_TABS(buffer, 2); buffer += std::format("{}root.SetValue(\"{}\", {});\n", SingleLineComment, Key, Value);
	}

    INDENT_TABS(buffer, 2); buffer += std::format("return root;\n");
	INDENT_TABS(buffer, 1); buffer += std::format("}}\n\n");
	return WriteToFileSafe(buffer, std::ios::app);
}

bool CCodeGenerator::WriteBindParametersSafe()
{
    std::string buffer{};
    INDENT_TABS(buffer, 0); buffer += std::format("protected:\n");
    INDENT_TABS(buffer, 1); buffer += std::format("void BindParameters() override\n");
    INDENT_TABS(buffer, 1); buffer += std::format("{{\n");
    for (const auto& e : m_lstParams)
    {
        INDENT_TABS(buffer, 2); buffer += std::format("BindParameter({});\n", e.m_Name);
    }
    INDENT_TABS(buffer, 1); buffer += std::format("}}\n");
    return WriteToFileSafe(buffer, std::ios::app);
}
bool CCodeGenerator::WriteFetchAllSafe()
{
    std::string buffer{};
    INDENT_TABS(buffer, 1); buffer += std::format("bool FetchAll() override\n");
    INDENT_TABS(buffer, 1); buffer += std::format("{{\n");

    if (!m_lstResults.empty())
    {
        size_t pos = 0;
        for (const auto& e : m_lstResults)
        {
            INDENT_TABS(buffer, 2); buffer += std::format("for (const auto& row : GetRows({}))\n", pos);
            INDENT_TABS(buffer, 2); buffer += std::format("{{\n");

            size_t offset = 0;
            for (const auto& col : e.m_Columns)
            {
                INDENT_TABS(buffer, 3); buffer += std::format("BindCol(row[{:2d}], SET_{}.{});\n", offset++, e.m_Number, col.m_Name);
            }
            INDENT_TABS(buffer, 3); buffer += std::format("repo_{0}.emplace_back(SET_{0});\n", e.m_Number);
            INDENT_TABS(buffer, 2); buffer += std::format("}}\n");
            ++pos;
        }
        buffer += std::format("\n");
    }

    INDENT_TABS(buffer, 2); buffer += std::format("return true;\n");
    INDENT_TABS(buffer, 1); buffer += std::format("}}\n");
    return WriteToFileSafe(buffer, std::ios::app);
}

bool CCodeGenerator::WriteClassFooterSafe()
{
    std::string buffer{};
    INDENT_TABS(buffer, 0); buffer += std::format("}}; // class {}\n", core::to_string((LPCWSTR)m_ClassName));
    return WriteToFileSafe(buffer, std::ios::app);
}


// 파일 무결성 검증 함수
bool CCodeGenerator::ValidateGeneratedFile()
{
    try
    {
        if (!std::filesystem::exists(m_FileFullPath))
        {
            return false;
        }

        auto fileSize = std::filesystem::file_size(m_FileFullPath);
        if (fileSize < 100) // 최소 크기 체크
        {
            return false;
        }

        std::ifstream file(m_FileFullPath);
        if (!file.is_open())
        {
            return false;
        }

        std::string content((std::istreambuf_iterator<char>(file)),
            std::istreambuf_iterator<char>());

        // 기본적인 구조 확인
        bool hasClassDecl = content.find("class " + core::to_string((LPCWSTR)m_ClassName)) != std::string::npos;
        bool hasClassEnd = content.find("}; // class " + core::to_string((LPCWSTR)m_ClassName)) != std::string::npos;
        bool hasPragmaOnce = content.find("#pragma once") != std::string::npos;

        return hasClassDecl && hasClassEnd && hasPragmaOnce;
    }
    catch (...)
    {
        return false;
    }
}

// Include 파일 안전 생성 함수
bool CCodeGenerator::GenerateIncludeFileSafe(const std::string& oProjectFolder)
{
    try
    {
        const std::string include_filename = ::to_string(m_DataBaseName) + "_include_generated.h";
        auto IncludeFullPath = std::format("{}/{}", oProjectFolder, include_filename);

        std::string buffer;
        buffer += std::format("/////////////////////////////////////////////////////////////////////////////\n");
        buffer += std::format("// {}\n", include_filename);
        buffer += std::format("// automatically generated by the QueryGenerator, do not modify\n");
        buffer += std::format("#pragma once\n\n");

        // Include 파일 생성
        for (int retry = 0; retry < MAX_RETRY_COUNT; retry++)
        {
            try
            {
                std::ofstream includeFile(IncludeFullPath, std::ios::trunc);
                if (!includeFile.is_open())
                {
                    throw std::runtime_error("Cannot open include file");
                }

                includeFile << buffer;
                includeFile.flush();

                if (includeFile.fail())
                {
                    throw std::runtime_error("Failed to write include file header");
                }

                // 헤더 파일 목록 수집 및 추가
                std::string searchPath = oProjectFolder;
                std::replace(searchPath.begin(), searchPath.end(), '\\', '/');

                auto filelist = core::FileSystem::recursive_directory(
                    searchPath + "/" + ::to_string(m_DataBaseName), ".h");

                for (const auto& e : filelist)
                {
                    // 방법 1: splitpath 결과를 직접 확인하고 수정
                    auto [szDir, szFileName, szExt] = core::FileSystem::splitpath(e);

                    // include_filename과 같은 파일은 제외
                    std::string fullFileName = szFileName;
                    if (!szExt.empty() && szExt != ".h")
                    {
                        fullFileName += szExt;
                    }
                    else if (szExt.empty())
                    {
                        // 확장자가 분리되지 않은 경우, 전체 파일명에서 확장자 확인
                        size_t dotPos = szFileName.find_last_of('.');
                        if (dotPos != std::string::npos)
                        {
                            fullFileName = szFileName; // 이미 확장자 포함됨
                        }
                        else
                        {
                            fullFileName = szFileName + ".h"; // 확장자 추가
                        }
                    }
                    else
                    {
                        fullFileName = szFileName + szExt; // 확장자 결합
                    }

                    if (fullFileName == include_filename)
                        continue;

                    std::string includeLine;
                    if (searchPath == szDir)
                    {
                        includeLine = std::format("#include \"./{}\"\n", fullFileName);
                    }
                    else
                    {
                        std::string relativeDir = szDir;
						if (relativeDir.size() > searchPath.size())
						{
							relativeDir.erase(relativeDir.begin(), relativeDir.begin() + searchPath.size()-1);
						}
                        //경로 지정해주지 않으면 generated.h 파일이 정상적으로 생기지 않기에 추가함
                        if(relativeDir[0] == '.')
                            includeLine = std::format("#include \"{}{}\"\n", relativeDir, fullFileName);
                        else
                            includeLine = std::format("#include \"./{}{}\"\n", relativeDir, fullFileName);
                    }

                    includeFile << includeLine;
                }

                includeFile.close();
                return true;
            }
            catch (const std::exception& e)
            {
                if (retry == MAX_RETRY_COUNT - 1)
                {
                    LogError("Include file generation failed: " + std::string(e.what()));
                    return false;
                }
                Sleep(RETRY_DELAY_MS);
            }
        }
    }
    catch (...)
    {
        return false;
    }
    return false;
}

// 로그 함수
void CCodeGenerator::LogError(const std::string& message)
{
    try
    {
        std::ofstream log("CodeGenerator_Error.log", std::ios::app);
        if (log.is_open())
        {
            auto now = std::chrono::system_clock::now();
            auto time_t = std::chrono::system_clock::to_time_t(now);
            log << std::put_time(std::localtime(&time_t), "%Y-%m-%d %H:%M:%S")
                << " - " << message << std::endl;
        }
    }
    catch (...)
    {
        // 로그 실패는 무시
    }
}

// 기존 함수들 (호환성을 위해 유지)
void CCodeGenerator::WriteFileHeader(CString& strFile)
{
    WriteFileHeaderSafe(strFile);
}

void CCodeGenerator::WriteClassHeader()
{
    WriteClassHeaderSafe();
}

void CCodeGenerator::WriteInputParameters()
{
    WriteInputParametersSafe();
}

void CCodeGenerator::WriteResultStructSet()
{
    WriteResultStructSetSafe();
}

void CCodeGenerator::WriteResultRepo()
{
    WriteResultRepoSafe();
}

void CCodeGenerator::WriteGetDatabase()
{
    WriteGetDatabaseSafe();
}

void CCodeGenerator::WriteGetQueryString()
{
    WriteGetQueryStringSafe();
}

void CCodeGenerator::WriteSetEmpty()
{
    WriteSetEmptySafe();
}

void CCodeGenerator::WriteToJson()
{
    WriteToJsonSafe();
}

void CCodeGenerator::WriteBindParameters()
{
    WriteBindParametersSafe();
}

void CCodeGenerator::WriteFetchAll()
{
    WriteFetchAllSafe();
}

void CCodeGenerator::WriteClassFooter()
{
    WriteClassFooterSafe();
}

void CCodeGenerator::WriteBindColumn()
{
    std::string buffer{};

    for (const auto& e : m_lstResults)
    {
        INDENT_TABS(buffer, 1); buffer += std::format("bool BindColumn_SET_{}()\n", e.m_Number);
        INDENT_TABS(buffer, 1); buffer += std::format("{{\n");

        INDENT_TABS(buffer, 2); buffer += std::format("SQL_BIND_BEGIN({});\n", e.m_Number);

        size_t offset = 0;
        for (const auto& col : e.m_Columns)
        {
            switch (col.m_eSqlType)
            {
            case MYSQL_TYPE_VARCHAR: [[fallthrough]];
            case MYSQL_TYPE_VAR_STRING:
                INDENT_TABS(buffer, 3); buffer += std::format("BindCol({:2d}, SET_{}.{}, {});\n", offset, e.m_Number, col.m_Name, col.m_Length);
                break;
            default:
                INDENT_TABS(buffer, 3); buffer += std::format("BindCol({:2d}, SET_{}.{});\n", offset, e.m_Number, col.m_Name);
                break;
            }
            ++offset;
        }
        INDENT_TABS(buffer, 2); buffer += std::format("return SQL_BIND_END();\n");
        INDENT_TABS(buffer, 1); buffer += std::format("}}\n");
    }
    WriteToFileSafe(buffer, std::ios::app);
}

// 기존 유틸리티 함수들
std::string CCodeGenerator::MakeQuery()
{
    std::string szQueryString = fmt::format("CALL {}", m_ProcedureName);

    szQueryString += "(";
    size_t offset = 0;
    for (const auto& e : m_lstParams)
    {
        szQueryString += (offset == 0) ? "?" : ",?";
        ++offset;
    }

    szQueryString += ")";
    return szQueryString;
}

std::string CCodeGenerator::GetDataType(const EnumSqlType& type, Int32 length)
{
    std::string fmt = CSQLDB::asString(type);

    switch (type)
    {
    case MYSQL_TYPE_VARCHAR: [[fallthrough]];
    case MYSQL_TYPE_VAR_STRING:
        fmt += fmt::format("[{}]", length);
        break;
    }

    return fmt;
}

std::string CCodeGenerator::GetCppDataType(const EnumSqlType& fieldType)
{
    switch (fieldType)
    {
    case MYSQL_TYPE_TINY:		return std::string("BYTE");
    case MYSQL_TYPE_SHORT:		return std::string("Int16");
    case MYSQL_TYPE_LONG:		return std::string("Int32");
    case MYSQL_TYPE_LONGLONG:	return std::string("Int64");
    case MYSQL_TYPE_FLOAT:		return std::string("float");

    case MYSQL_TYPE_DECIMAL: [[fallthrough]];
    case MYSQL_TYPE_NEWDECIMAL: [[fallthrough]];
    case MYSQL_TYPE_DOUBLE:		return std::string("double");

    case MYSQL_TYPE_VARCHAR: [[fallthrough]];
    case MYSQL_TYPE_VAR_STRING: [[fallthrough]];
    case MYSQL_TYPE_STRING:		return std::string("std::string");

    case MYSQL_TYPE_BLOB:		return std::string("std::vector<UInt8>");
    case MYSQL_TYPE_JSON:		return std::string("std::string");
    case MYSQL_TYPE_TIMESTAMP:	return std::string("std::string");
    case MYSQL_TYPE_DATETIME:	return std::string("std::tm");
    }
    return {};
}

bool CCodeGenerator::IsNumericType(const EnumSqlType& fieldType)
{
    switch (fieldType)
    {
    case MYSQL_TYPE_TINY: [[fallthrough]];
    case MYSQL_TYPE_SHORT: [[fallthrough]];
    case MYSQL_TYPE_LONG: [[fallthrough]];
    case MYSQL_TYPE_LONGLONG: [[fallthrough]];
    case MYSQL_TYPE_FLOAT: [[fallthrough]];

    case MYSQL_TYPE_DECIMAL: [[fallthrough]];
    case MYSQL_TYPE_NEWDECIMAL: [[fallthrough]];
    case MYSQL_TYPE_DOUBLE:		return true;

    default:					return false;
    }
}

std::string CCodeGenerator::GetCppDeclareVariable_s(const PARAM_INFO& params)
{
    auto VarType = GetCppDataType(params.m_eSqlType);

    // Variable type extension
    if (VarType.size() < 20)
        VarType.resize(20, ' ');

    auto fmt = std::format("{}\t\t{}{{}};", VarType, params.m_Name);

    // Expand space before comment
    if (fmt.size() < 50)
        fmt.resize(50, ' ');

    return fmt;
}