#pragma once

// Class declaration
class CCodeGenerator
{
    std::string		m_FileFullPath{};

    // Constructor/Destructor
public:
    CCodeGenerator(
        CSQLDB& db,
        CString& databasename,
        const CString& procedure_name,
        const std::vector<PARAM_INFO>& params,
        const std::vector<RESULT_INFO>& results,
        BOOL bReturn = TRUE);
    ~CCodeGenerator();

    // Member functions
public:
    HRESULT	Generate(bool bCodeAll = false);

protected:
    // 기존 함수들
    void	WriteFileHeader(CString& strFile);
    void	WriteClassHeader();
    void	WriteClassFooter();

    void	WriteInputParameters();
    void	WriteResultStructSet();
    void	WriteResultRepo();

    void	WriteGetDatabase();
    void	WriteGetQueryString();
    void	WriteSetEmpty();
    void	WriteToJson();
    void	WriteBindParameters();
    void	WriteFetchAll();
    void	WriteBindColumn();

    // 새로 추가된 안전한 파일 쓰기 함수들
    bool	WriteFileHeaderSafe(CString& strFile);
    bool	WriteClassHeaderSafe();
    bool	WriteClassFooterSafe();
    bool	WriteInputParametersSafe();
    bool	WriteResultStructSetSafe();
    bool	WriteResultRepoSafe();
    bool	WriteGetDatabaseSafe();
    bool	WriteGetQueryStringSafe();
    bool	WriteSetEmptySafe();
    bool	WriteToJsonSafe();
    bool	WriteBindParametersSafe();
    bool	WriteFetchAllSafe();

    // 유틸리티 함수들
    bool	WriteToFileSafe(const std::string& buffer, std::ios::openmode mode);
    bool	ValidateGeneratedFile();
    bool	GenerateIncludeFileSafe(const std::string& oProjectFolder);
    bool	CreateDirectorySafe(const std::string& path);
    void	LogError(const std::string& message);

    std::string	MakeQuery();
    std::filesystem::path FindRoot(const std::string& targetFolder);

public:
    static	std::string		GetDataType(const EnumSqlType& type, Int32 length);
    static	std::string		GetCppDataType(const EnumSqlType& fieldType);
    static	bool			IsNumericType(const EnumSqlType& fieldType);
    static	std::string		GetCppDeclareVariable_s(const PARAM_INFO& params);

protected:
    CSQLDB& m_DB;
    CString		m_DataBaseName;
    std::string	m_ProcedureName;
    CString		m_ClassName;
    BOOL		m_bReturn;

    std::vector<PARAM_INFO>		m_lstParams;
    std::vector<RESULT_INFO>	m_lstResults;

    // 새로 추가된 멤버 변수들
    static const int MAX_RETRY_COUNT = 3;
    static const int RETRY_DELAY_MS = 500;
};