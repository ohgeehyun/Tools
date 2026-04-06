#include "StdAfx.h"

static inline bool IsZeroOrEmptyDate(const std::string& s) {
	if (s.empty()) return true;
	auto trim = [](const std::string& str) {
		size_t b = str.find_first_not_of(" \t\r\n");
		size_t e = str.find_last_not_of(" \t\r\n");
		if (b == std::string::npos) return std::string{};
		return str.substr(b, e - b + 1);
		};
	std::string t = trim(s);
	return (t == "0000-00-00" || t == "0000-00-00 00:00:00" || t == "0000-00-00T00:00:00");
}

static inline bool TryParseDateTime(const std::string& s, MYSQL_TIME& out) {
	// 허용 포맷: YYYY-MM-DD 또는 YYYY-MM-DD HH:MM:SS
	unsigned y = 0, m = 0, d = 0, hh = 0, mm = 0, ss = 0;
	int n = std::sscanf(s.c_str(), "%u-%u-%u %u:%u:%u", &y, &m, &d, &hh, &mm, &ss);
	if (n < 3) return false;           // 최소 YYYY-MM-DD 는 나와야 함
	if (n < 6) { hh = 0; mm = 0; ss = 0; }   // 시간 미지정은 00:00:00 으로
	if (y == 0 || m == 0 || d == 0) return false;

	std::memset(&out, 0, sizeof(out));
	out.year = static_cast<unsigned int>(y);
	out.month = static_cast<unsigned int>(m);
	out.day = static_cast<unsigned int>(d);
	out.hour = static_cast<unsigned int>(hh);
	out.minute = static_cast<unsigned int>(mm);
	out.second = static_cast<unsigned int>(ss);
	out.time_type = MYSQL_TIMESTAMP_DATETIME;
	return true;
}

CSQLDB::~CSQLDB()
{
	this->Close();
}

bool CSQLDB::Open(CString & strHost, CString& strUser, CString& strPWD, Int32 port)
{
	if (auto pProperty = ASE_THIS(DATABASE_PROPERTY))
	{
		pProperty->host = ::to_string(strHost);
		pProperty->user = ::to_string(strUser);
		pProperty->password = ::to_string(strPWD);
		pProperty->port = port;
	}
	return this->Open();
}

bool CSQLDB::Open()
{
	m_Connector.close();

	if (auto pProperty = ASE_POINTER(DATABASE_PROPERTY))
	{
		return m_Connector.open(pProperty->host.c_str(), pProperty->user.c_str(), pProperty->password.c_str(), pProperty->database.c_str(), 
			CLIENT_MULTI_RESULTS, pProperty->port);
	}
	return false;
}



void CSQLDB::Close()
{
	m_Connector.close();
}

std::vector<std::string> CSQLDB::LoadDatabaseNames()
{
	std::vector<std::string>	result;

	// GET DATABASE NAMES
	m_Connector.query("SELECT SCHEMA_NAME FROM information_schema.SCHEMATA",
		[&](const std::string& database_name)
		{
			if (database_name != "information_schema" && database_name != "mysql")
				result.emplace_back(database_name);
		});

	return result;
}

std::vector<std::string> CSQLDB::LoadProcedureNames(const std::string& rSelDatabase)
{
	std::vector<std::string>	result;

	if (auto pProperty = ASE_THIS(DATABASE_PROPERTY))
	{
		pProperty->database = rSelDatabase;

		this->Open();
		
		std::string		fmtQueryString = fmt::format("SELECT ROUTINE_NAME FROM information_schema.ROUTINES WHERE ROUTINE_TYPE = 'PROCEDURE' AND ROUTINE_SCHEMA = '{}'", pProperty->database);

		m_Connector.query(fmtQueryString,
			[&](const std::string& procedure_name)
			{
				result.emplace_back(procedure_name);
			});
	}

	return result;
}


HRESULT CSQLDB::LoadProcParams(const CString& strProc)
{
	if (auto pProperty = ASE_THIS(DATABASE_PROPERTY))
	{
		std::string		procedure_name = ::to_string(strProc);

		std::string		fmtQueryString = fmt::format("SELECT ORDINAL_POSITION, PARAMETER_NAME, DATA_TYPE, CHARACTER_MAXIMUM_LENGTH, PARAMETER_MODE, SPECIFIC_NAME \
FROM information_schema.PARAMETERS WHERE SPECIFIC_NAME = '{}' AND SPECIFIC_SCHEMA = '{}' ORDER BY ORDINAL_POSITION", procedure_name, pProperty->database);

		//    1. Reconnect to the database
		this->Open();
		//    2. Initialize parameter list
		m_lstParams.clear();
		
		//    3. Query
		core::RealTimeClock::OnClock();

		for (auto& row : m_Connector.result<PARAM_INFO>(fmtQueryString))
		{
			auto	database_type = row.m_Type;
			row.m_eSqlType = this->GetSqlType(row.m_Type);		//    Convert to EnumSqlType

			//	Part that determines the size of the value according to the type
			//	Since this is only used in the tool, I kept it simple and only adjusted the size of std::string.    .
			switch (row.m_eSqlType)
			{
			case MYSQL_TYPE_TINY:		row.m_Value.resize(sizeof(int8_t), 0);		break;
			case MYSQL_TYPE_SHORT:		row.m_Value.resize(sizeof(int16_t), 0);		break;
			case MYSQL_TYPE_LONG:		row.m_Value.resize(sizeof(int32_t), 0);		break;
			case MYSQL_TYPE_LONGLONG:	row.m_Value.resize(sizeof(int64_t), 0);		break;
			case MYSQL_TYPE_FLOAT:		row.m_Value.resize(sizeof(float), 0);		break;

			case MYSQL_TYPE_DECIMAL:	[[fallthrough]];
			case MYSQL_TYPE_NEWDECIMAL: [[fallthrough]];
			case MYSQL_TYPE_DOUBLE:		row.m_Value.resize(sizeof(double), 0);		break;
			case MYSQL_TYPE_VARCHAR:	row.m_Value.resize(row.m_Length, 0);		break;
			case MYSQL_TYPE_STRING:		row.m_Value.resize(row.m_Length, 0);		break;
			case MYSQL_TYPE_JSON:		row.m_Value = "{}";		break;
			case MYSQL_TYPE_TIMESTAMP:
				//	SHOW VARIABLES LIKE 'sql_mode';
				//  NO_ZERO_DATE or STRICT_TRANS_TABLES is set, so you need to enter a value.
				{
					auto	ts = core::localtime_s();
					row.m_Value = core::to_string(ts);
				}
				break;
			case MYSQL_TYPE_DATETIME:	row.m_Value.resize(sizeof(MYSQL_TIME), 0);	break;
			}
			m_lstParams.emplace_back(row);
		}
	}
	return S_OK;
}

using qtl::mysql::binder;
class QueryBinder
{
	std::vector<binder>	m_lstParameters{};
	std::vector<binder>	m_lstBinders{};
public:
	auto	GetParameters() -> decltype(m_lstParameters)& { return m_lstParameters; }
	auto	GetBinders() -> decltype(m_lstBinders)& { return m_lstBinders; }

	template <typename _Ty>
	void BindParameter(_Ty& _Val)
	{
		m_lstParameters.emplace_back();

		auto& ref = m_lstParameters.back();
		if constexpr (core::is_string_v<_Ty>)
			ref.bind(_Val.data(), _Val.length(), MYSQL_TYPE_VAR_STRING);
		else
			ref.bind(_Val);
	}
	void BindParameter(VOID* _Val, size_t length, enum_field_types type)
	{
		m_lstParameters.emplace_back();

		auto& ref = m_lstParameters.back();
		ref.bind(_Val, length, type);
	}
};

HRESULT	CSQLDB::LoadProcColumns(const CString& strProc)
{
	auto	fmtQueryString = this->MakeProcedureQuery(::to_string(strProc));

	QueryBinder	newBinder;
	if (auto mysql = m_Connector.handle())
	{
		m_lstResults.clear();

		m_Connector.begin_transaction();

		size_t offset = 0;
		for (auto& e : m_lstParams)
		{
			switch (e.m_eSqlType)
			{
			case MYSQL_TYPE_TINY:		newBinder.BindParameter(e.m_Value.data(), sizeof(int8_t),	e.m_eSqlType);	break;
			case MYSQL_TYPE_SHORT:		newBinder.BindParameter(e.m_Value.data(), sizeof(int16_t),	e.m_eSqlType);	break;
			case MYSQL_TYPE_LONG:		newBinder.BindParameter(e.m_Value.data(), sizeof(int32_t),	e.m_eSqlType);	break;
			case MYSQL_TYPE_LONGLONG:	newBinder.BindParameter(e.m_Value.data(), sizeof(int64_t),	e.m_eSqlType);	break;
			case MYSQL_TYPE_FLOAT:		newBinder.BindParameter(e.m_Value.data(), sizeof(float),	e.m_eSqlType);	break;

			case MYSQL_TYPE_DECIMAL:	[[fallthrough]];
			case MYSQL_TYPE_NEWDECIMAL:	[[fallthrough]];
			case MYSQL_TYPE_DOUBLE:		newBinder.BindParameter(e.m_Value.data(), sizeof(double),	e.m_eSqlType);	break;
			case MYSQL_TYPE_VARCHAR:	newBinder.BindParameter(e.m_Value);	break;
			case MYSQL_TYPE_STRING: {  newBinder.BindParameter(e.m_Value); }	break;
			case MYSQL_TYPE_JSON:	{ newBinder.BindParameter(e.m_Value); } break;
			case MYSQL_TYPE_TIMESTAMP:	newBinder.BindParameter(e.m_Value);	break;
			//case MYSQL_TYPE_DATETIME:	newBinder.BindParameter(e.m_Value.data(), sizeof(MYSQL_TIME), e.m_eSqlType); break;	// 기존버전
			case MYSQL_TYPE_DATETIME:
			{
				if (IsZeroOrEmptyDate(e.m_Value)) {
					newBinder.BindParameter(nullptr, 0, MYSQL_TYPE_NULL);
					break;
				}

				MYSQL_TIME mt{};
				if (TryParseDateTime(e.m_Value, mt)) {
					newBinder.BindParameter(&mt, sizeof(MYSQL_TIME), MYSQL_TYPE_DATETIME);
				}
				else {
					newBinder.BindParameter(nullptr, 0, MYSQL_TYPE_NULL);
				}
				break;
			}
			case MYSQL_TYPE_BLOB:		newBinder.BindParameter(e.m_Value.data(), e.m_Value.size(), e.m_eSqlType); break;
			}
		}

		auto	stmt = ::mysql_stmt_init(mysql);
		if (!stmt)
		{
			std::string	buffer = ::mysql_error(mysql);
			return S_FALSE;
		}

		if (::mysql_stmt_prepare(stmt, fmtQueryString.c_str(), fmtQueryString.length()))
		{
			std::string	buffer = ::mysql_stmt_error(stmt);
			return S_FALSE;
		}

		if (::mysql_stmt_bind_param(stmt, newBinder.GetParameters().data()))
		{
			std::string	buffer = ::mysql_stmt_error(stmt);
			return S_FALSE;
		}

		if (::mysql_stmt_execute(stmt) != 0)
		{
			std::string	buffer = ::mysql_stmt_error(stmt);
			return S_FALSE;
		}
		
		int rc{};
		for (;;)
		{
			/*이부분을 추가하여 아웃파라미터는 결과집합에 포함되지 않도록 수정함.*/
			if(mysql->server_status & SERVER_PS_OUT_PARAMS) continue;

			MYSQL_RES* meta = ::mysql_stmt_result_metadata(stmt);
			if (!meta)
				break;

			RESULT_INFO	result{};
			result.m_Number = m_lstResults.size() + 1;

			unsigned int field_count = ::mysql_num_fields(meta);
			MYSQL_FIELD* fields = ::mysql_fetch_fields(meta);
			
			for (UInt32 n = 0; n < field_count; ++n)
			{
				PARAM_INFO param{};

				param.m_Pos = (n + 1);
				param.m_Name = this->mysql_fetch_name(fields[n].name);
				param.m_Type = asString(fields[n].type);
				param.m_Length = fields[n].length;
				param.m_eSqlType = fields[n].type;

				// TEXT/LONGTEXT/JSON이 BLOB 계열로 내려오는 케이스 보정
				if (param.m_eSqlType == MYSQL_TYPE_BLOB || param.m_eSqlType == MYSQL_TYPE_LONG_BLOB || param.m_eSqlType == MYSQL_TYPE_MEDIUM_BLOB || param.m_eSqlType == MYSQL_TYPE_TINY_BLOB)
				{
					// charsetnr == 63 은 binary로 간주됨. binary가 아니면 JSON(=문자열)로 취급
					if (fields[n].charsetnr != 63)
						param.m_eSqlType = MYSQL_TYPE_JSON;
				}

				result.m_Columns.emplace_back(param);
			}
			m_lstResults.emplace_back(result);

			// 데이터를 실제로 fetch할 생각이 없다면, store_result 후 free_result로 소비 끝
			::mysql_stmt_free_result(stmt);
			// 메타 해제
			::mysql_free_result(meta);

			rc = ::mysql_stmt_next_result(stmt);
			if (rc == 0)
				continue;

			//	정상종료
			if (rc == -1)
				break;

			//	기타는 에러상황
			std::string	buffer = fmt::format("next {}: {}", mysql_stmt_errno(stmt), ::mysql_stmt_error(stmt));
			m_Connector.rollback();
			return S_FALSE;
		}

		::mysql_stmt_free_result(stmt);
		::mysql_stmt_close(stmt);

		m_Connector.rollback();
	}
	return S_OK;
}


std::string CSQLDB::mysql_fetch_name(char* s)
{
	static	std::string	delimiter = "ifnull";

	std::string		result_name(s);
	if (auto pos = result_name.find(delimiter); pos != std::string::npos)
	{
		//	delemeter    
		auto subString = result_name.substr(delimiter.size(), result_name.size());

		if (auto factor = core::split(subString, "(,)"); !factor.empty())
		{
			auto e = core::split(factor.front(), ".");
			result_name = e.back();
		}
	}
	return result_name;
}

EnumSqlType CSQLDB::GetSqlType(const std::string& s)
{
	std::string	Key = s;
	std::transform(Key.begin(), Key.end(), Key.begin(), ::towupper);

	static core::Switcher<std::string, EnumSqlType> s_Switcher;
	std::call_once(s_Switcher.onceflags_, []()
		{
			s_Switcher.
				Case("TINYINT",		[]() -> auto { return MYSQL_TYPE_TINY; }).
				Case("SMALLINT",	[]() -> auto { return MYSQL_TYPE_SHORT; }).
				Case("INT",			[]() -> auto { return MYSQL_TYPE_LONG; }).
				Case("BIGINT",		[]() -> auto { 	return MYSQL_TYPE_LONGLONG;	}).

				Case("FLOAT",		[]() -> auto { return MYSQL_TYPE_FLOAT; }).
				Case("DOUBLE",		[]() -> auto { return MYSQL_TYPE_DOUBLE; }).

				Case("VARCHAR",		[]() -> auto { return MYSQL_TYPE_VARCHAR; }).
				Case("TEXT",		[]() -> auto { return MYSQL_TYPE_STRING; }).
				Case("TIMESTAMP",	[]() -> auto { return MYSQL_TYPE_TIMESTAMP; }).

				Case("DATETIME",	[]() -> auto {	return MYSQL_TYPE_DATETIME;	}).
			
				Case("BLOB",		[]() -> auto {	return MYSQL_TYPE_BLOB;	}).

				Case("LONGTEXT",	[]() -> auto {	return MYSQL_TYPE_JSON; }).

				Default([]() -> auto { return MYSQL_TYPE_DECIMAL; });
		});


	return s_Switcher.Execute(Key);
}

std::string CSQLDB::asString(EnumSqlType e)
{
	switch (e)
	{
	case MYSQL_TYPE_TINY:		return "tinyint";
	case MYSQL_TYPE_SHORT:		return "smallint";
	case MYSQL_TYPE_LONG:		return "int";
	case MYSQL_TYPE_LONGLONG:	return "bigint";
	case MYSQL_TYPE_FLOAT:		return "float";
	case MYSQL_TYPE_DOUBLE:		return "double";
	case MYSQL_TYPE_VARCHAR:	return "varchar";
	case MYSQL_TYPE_VAR_STRING:	return "varchar";
	case MYSQL_TYPE_STRING:		return "text";
	case MYSQL_TYPE_TIMESTAMP:	return "timestamp";
	case MYSQL_TYPE_DATETIME:	return "datetime";
	case MYSQL_TYPE_BLOB:		return "blob";
	case MYSQL_TYPE_JSON:		return "json";

	case MYSQL_TYPE_DECIMAL: [[fallthrough]];
	case MYSQL_TYPE_NEWDECIMAL:	return "double";
	}

	return {};
}

std::string CSQLDB::MakeProcedureQuery(const std::string& s)
{
	std::string	szQueryString = fmt::format("CALL {}", s);

	szQueryString += "(";

	for (auto& e : m_lstParams)
	{
		if (e.m_Pos > 1)
			szQueryString += ",";

		szQueryString += "?";
	}
	szQueryString += ")";
	return szQueryString;
}

