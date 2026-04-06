#pragma once


using EnumSqlType = enum_field_types;

struct PARAM_INFO
{
	Int32			m_Pos;			//    Parameter: Location	
	std::string		m_Name;			//    Parameter: Name	
	std::string		m_Type;			//    Parameter: type (database type)	
	Int32			m_Length;		//    Parameter: Length	
	std::string		m_Mode;			//    Parameters: IN / OUT	
	EnumSqlType		m_eSqlType;
	std::string		m_Value{};		//    Parameters: Memory for binding (size stored by type)	
	//char			m_Value[36];	//    Parameter: Default memory size for binding MYSQL_TIME (used only in tools)	
};

namespace qtl
{
	template<>
	inline void bind_record<qtl::mysql::statement, PARAM_INFO>(qtl::mysql::statement& command, PARAM_INFO&& e)
	{
		qtl::bind_fields(command, e.m_Pos, e.m_Name, e.m_Type, e.m_Length, e.m_Mode);
	}
};

struct RESULT_INFO
{
	Int32	m_Number;
	std::vector<PARAM_INFO>	m_Columns;
};

class CSQLDB sealed : public std::enable_shared_from_this<CSQLDB>
{
protected:
	ASE_DECLARE_INSTANCE(DATABASE_PROPERTY);

	qtl::mysql::database		m_Connector;

public:
	typedef std::shared_ptr<CSQLDB>	SharedPtr;
	typedef std::weak_ptr<CSQLDB>	WeakPtr;
	//
	std::vector<PARAM_INFO>		m_lstParams;	//	파라미터 정보들	
	std::vector<RESULT_INFO>	m_lstResults;	//    Result information	

public:
	CSQLDB() = default;
	~CSQLDB();

	bool		Open(CString& strHost, CString& strUser, CString& strPWD, Int32 port);
	bool		Open();
	void		Close();

	auto		LoadDatabaseNames()->std::vector<std::string>;
	auto		LoadProcedureNames(const std::string& rSelDatabase)->std::vector<std::string>;
	HRESULT		LoadProcParams(const CString& strProc);		//    Procedure IN Information	
	HRESULT		LoadProcColumns(const CString& strProc);	//    Procedure RESULT information

public:
	static  std::string mysql_fetch_name(char* s);
	static	EnumSqlType	GetSqlType(const std::string& s);
	static	std::string	asString(EnumSqlType e);
	std::string			MakeProcedureQuery(const std::string& s);
};


