#include "pch.h"

#include "CodeGenerator.h"
#define SERVER_DEFINED 1
#include "EnumCommon.cs"
#include "JsonWriter.h"
#include "formatter.h"

std::string ToServType(const core::ValueType& e)
{
	using core::XLValueType;

	switch (e.type())
	{
	case XLValueType::Boolean:		return std::string("bool");
	case XLValueType::Booleans:		return std::string("std::vector<bool>");
	case XLValueType::UShort:		return std::string("UInt16");
	case XLValueType::UShorts:		return std::string("std::vector<UInt16>");
	case XLValueType::Integer:		return std::string("Int64");
	case XLValueType::Integers:		return std::string("std::vector<Int64>");
	case XLValueType::Float:		return std::string("float");
	case XLValueType::Floats:		return std::string("std::vector<float>");
	case XLValueType::Double:		return std::string("double");
	case XLValueType::Doubles:		return std::string("std::vector<double>");
	case XLValueType::String:		return std::string("std::string");
	case XLValueType::ContentID:	return std::string("core::ContentID");
	case XLValueType::ContentIDs:	return std::string("std::vector<core::ContentID>");

	case XLValueType::Time:			return std::string("core::time");
	case XLValueType::DateTime:		return std::string("std::tm");
	case XLValueType::ObjID64:		return std::string("core::ObjID64");
	case XLValueType::Properties:	return std::string("core::Properties");
	case XLValueType::MinMax:		return std::string("core::MinMax");
	case XLValueType::Position:		return std::string("core::Position");
	case XLValueType::CustomType:
		if (std::string s = e.type_string(); !s.empty())
		{
			if (s.front() == '[' && s.back() == ']')
			{
				if (auto factor = s.substr(1, s.size() - 2); !factor.empty())
				{
					return fmt::format("std::vector<{}>", factor);
				}
				else
					return std::string("Undefined");
			}
			else
			{
				return e.type_string();
			}
		}
	}
	return std::string("Undefined");
}

__forceinline size_t GetMaxStringLength(const std::vector<core::ValueType>& repo)
{
	size_t	MAX = 0;
	for (const auto& e : repo)
	{
		if (size_t length = ToServType(e).length(); MAX < length)
			MAX = length;
	}
	return (MAX + 1);
}

__forceinline size_t GetMaxNameLength(const std::vector<core::ValueType>& repo)
{
	size_t	MAX = 0;
	for (const auto& e : repo)
	{
		if (size_t length = e.name().length(); MAX < length)
			MAX = length;
	}
	return (MAX + 1);
}


bool CCodeGenerator::GenerateCppCode()
{
	//core::CrashDumpHandler::Instance()->SetThreadExceptionHandlers();

	try
	{
		auto	pParent = GetParent();
		if (!pParent)
			return false;

		std::string iRootFolder = ::to_string(pParent->GetFilePath());
		std::string	oRootFolder = ::to_string(pParent->GetOutputFolder());

		auto [szDir, szFileName, szExt] = core::FileSystem::splitpath(iRootFolder);

		//	[주의사항]
		//	TReader 오픈시 파일오픈 파라미터 생성
		m_LoaderFilePath = std::format("{}\\{}{}", core::split(szDir, "\\").back(), szFileName, szExt);

		m_FileName = szFileName;
		m_FileExt = szExt;

		std::replace(szFileName.begin(), szFileName.end(), '.', '_');
		CString	_ClassName = ::to_string(szFileName);
		_ClassName.MakeUpper();

		core::FileSystem::mkdir(std::format("{}/Excel", oRootFolder));

		m_FileFullPath = std::format("{}/Excel/{}_generated.h", oRootFolder, ::to_string(_ClassName));

		///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

		CppWriteFileHeader(_ClassName);
		CppWriteClassHeader(_ClassName);
		CppWriteStruct();
		CppWriteRepository(_ClassName);
		//CppWriteSetData(_ClassName);

		CppWriteLoader(_ClassName);
		CppWriteClassFooter(_ClassName);

		CppWriteCommonEnum();
		CppWriteIncludeFile(oRootFolder);
	}
	catch (...)
	{
		//core::RaiseThreadException();
	}
	return true;
}

bool CCodeGenerator::GenerateJson()
{
	try
	{
		auto	pParent = GetParent();
		if (!pParent)
			return false;

		std::string iRootFolder = ::to_string(pParent->GetFilePath());

		auto [szDir, szFileName, szExt] = core::FileSystem::splitpath(iRootFolder);

		//	[주의사항]
		//	TReader 오픈시 파일오픈 파라미터 생성
		m_LoaderFilePath = std::format("{}\\{}{}", core::split(szDir, "\\").back(), szFileName, szExt);

		m_FileName = szFileName;
		m_FileExt = szExt;

		CString	_ClassName = ::to_string(szFileName);
		_ClassName.MakeUpper();


		/////////////////////////////////////////////////

		//	Enum 맨처음 수행
		auto enums = EnumHelper::GetEnumMaps(pParent);

		EnumHelper::LoadCommonEnums(pParent, m_CommonEnums, m_ErrorState.messages);
		
		//  cs enum 파일 생성
		m_CsGenerator.GenerateEnumCs(_ClassName, enums);
		
		//  cs const 파일 생성
		m_CsGenerator.GenerateConstCs(_ClassName);

		//  Enums에 common enum 추가
		EnumHelper::ConcatenateEnums(enums, m_CommonEnums, m_ErrorState.messages);
		
		//	json 파일 생성

		m_JsonGenerator.GenerateJsonFile(_ClassName, enums, m_ErrorState.messages);
	}
	catch (const std::exception& e)
	{
		auto msg = e.what();
		auto a = 10;
		//core::RaiseThreadException();
		return false;
	}

	if (!m_ErrorState.messages.empty())
	{
		return false;
	}

	return true;
}

void CCodeGenerator::CppWriteFileHeader(const CString& ClassName)
{
	std::string	buffer{};

	buffer += std::format("// {}.h\n", core::to_string((LPCWSTR)ClassName));
	buffer += std::format("// automatically generated by the ExcelGenerator compiler, do not modify\n\n");
	buffer += std::format("#pragma once\n\n");

	core::FileSystem::to_file(m_FileFullPath, buffer, std::ios::trunc);
}

void CCodeGenerator::CppWriteClassHeader(const CString& ClassName)
{
	std::string		buffer{};

	buffer += std::format("/////////////////////////////////////////////////////////////////////////////\n");
	buffer += std::format("// class declaration\n");
	buffer += std::format("class {0} : public core::Singleton<{0}>\n", core::MakeUpper(core::to_string((LPCWSTR)ClassName)));
	buffer += std::format("{{\n");

	core::FileSystem::to_file(m_FileFullPath, buffer, std::ios::app);
}


void CCodeGenerator::CppWriteStruct()
{
	std::string		buffer{};

	buffer += std::format("public:\n");

	//	Enum 맨처음 수행
	for (auto& [SectionName, pSheet] : GetReader())
	{
		if (pSheet->GetSheetType() != core::EnumSheetType::Enum)
			continue;

		if (auto pEnumSheet = std::dynamic_pointer_cast<core::SheetEnum>(pSheet))
		{
			for (auto& datum : pEnumSheet->GetEnums())
			{
				INDENT_TABS(buffer, 1); buffer += std::format("/////////////////////////////////////////////////////////////////////////////////////////\n");
				INDENT_TABS(buffer, 1); buffer += std::format("//\tenum class {}\n", datum.GetName());
				INDENT_TABS(buffer, 1); buffer += std::format("/////////////////////////////////////////////////////////////////////////////////////////\n");
				INDENT_TABS(buffer, 1);	buffer += std::format("enum class {}\n", datum.GetName());
				INDENT_TABS(buffer, 1);	buffer += std::format("{{\n");

				auto	lstFields = datum.GetFields();
				auto	l_maxlength = GetMaxNameLength(lstFields);	//	가장긴 이름

				for (auto& e : lstFields)
				{
					auto	spaces = IDENT_SPACES(e.name(), l_maxlength);

					INDENT_TABS(buffer, 2); buffer += std::format("{}{}\t= {},\n", e.name(), spaces, e.value());
				}
				INDENT_TABS(buffer, 1);	buffer += std::format("}};\n\n");
			}
		}
	}

	for (auto& [SectionName, pSheet] : GetReader())
	{
		auto& lstFields = pSheet->GetFields();

		switch (pSheet->GetSheetType())
		{
		case core::EnumSheetType::Const:
		{
			INDENT_TABS(buffer, 1); buffer += std::format("/////////////////////////////////////////////////////////////////////////////////////////\n");
			INDENT_TABS(buffer, 1); buffer += std::format("//\tCONST\n");
			INDENT_TABS(buffer, 1); buffer += std::format("/////////////////////////////////////////////////////////////////////////////////////////\n");

			auto	l_maxlength = GetMaxStringLength(lstFields);	//	가장 긴 문자열

			for (const auto& e : lstFields)
			{
				auto	ServType = ToServType(e);
				auto	spaces = IDENT_SPACES(ServType, l_maxlength);

				INDENT_TABS(buffer, 1);	buffer += std::format("static {}{}\t{};\n", ServType, spaces, e.name());
			}
			INDENT_TABS(buffer, 1); buffer += std::format("/////////////////////////////////////////////////////////////////////////////////////////\n");
		}
		break;

		case core::EnumSheetType::Common:
		{
			INDENT_TABS(buffer, 1); buffer += std::format("/////////////////////////////////////////////////////////////////////////////////////////\n");
			INDENT_TABS(buffer, 1); buffer += std::format("//\tstruct {}\n", SectionName);
			INDENT_TABS(buffer, 1); buffer += std::format("/////////////////////////////////////////////////////////////////////////////////////////\n");
			INDENT_TABS(buffer, 1);	buffer += std::format("struct tag{0} : public std::enable_shared_from_this<tag{0}>\n", SectionName);
			INDENT_TABS(buffer, 1);	buffer += std::format("{{\n");

			auto	l_maxlength = GetMaxStringLength(lstFields);	//	가장 긴 문자열

			for (auto& e : lstFields)
			{
				auto	ServType = ToServType(e);
				auto	spaces = IDENT_SPACES(ServType, l_maxlength);

				//	주석문
				std::string	comments{};
				if (e.type() == core::XLValueType::Empty||
					e.target() == core::EnumExportTarget::Client || e.target() == core::EnumExportTarget::None)
					comments = "//";


				INDENT_TABS(buffer, 2); buffer += std::format("{}{}{}\t{}{{}};\n", comments, ServType, spaces, e.name());
			}
			INDENT_TABS(buffer, 2); buffer += std::format("//\n");
			INDENT_TABS(buffer, 2); buffer += std::format("using SharedPtr = std::shared_ptr<tag{}>;\n", SectionName);
			INDENT_TABS(buffer, 2); buffer += std::format("using WeakPtr = std::weak_ptr<tag{}>;\n", SectionName);
			INDENT_TABS(buffer, 1); buffer += std::format("}};\n\n");
		}
		break;
		}
	}
	core::FileSystem::to_file(m_FileFullPath, buffer, std::ios::app);
}

std::string GetIndexer(const std::vector<core::KeyOption>& keys, size_t offset)
{
	return (keys.size() > 1) ? fmt::format("_{}", offset) : "";
}

std::string GetRepoType(const std::string& SectionName, const core::KeyOption& keyOption, const std::vector<core::ValueType>& lstFields)
{
	std::string formatter;
	const auto& keys = keyOption.keys;

	switch (keys.size())
	{
	case 1:formatter = std::format("{}", ToServType(lstFields[keys[0]]));	break;
	case 2:formatter = std::format("std::pair<{},{}>", ToServType(lstFields[keys[0]]), ToServType(lstFields[keys[1]]));	break;
	case 3:formatter = std::format("std::tuple<{},{},{}>", ToServType(lstFields[keys[0]]), ToServType(lstFields[keys[1]]), ToServType(lstFields[keys[2]]));	break;
	}

	switch (keyOption.type)
	{
	case core::EnumStereoType::Map:			return std::format("std::unordered_map<{0}, tag{1}::SharedPtr>", formatter, SectionName);				break;
	case core::EnumStereoType::Map_Vector:	return std::format("std::unordered_map<{0}, std::vector<tag{1}::SharedPtr>>", formatter, SectionName);	break;
	case core::EnumStereoType::Multimap:	return std::format("std::unordered_multimap<{0}, tag{1}::SharedPtr>", formatter, SectionName);			break;
	case core::EnumStereoType::Vector:		return std::format("std::vector<tag{0}::SharedPtr>", SectionName);	break;
	}

	return{};
}

void CCodeGenerator::CppWriteRepository(const CString& ClassName)
{
	std::string	buffer{};

	buffer += std::format("\n");
	for (auto [SectionName, pSheet] : GetReader())
	{
		if (pSheet->GetSheetType() != core::EnumSheetType::Common)
			continue;

		auto	lstFields = pSheet->GetFields();
		std::string	formatter{};
		size_t		offset{};

		for (const auto& keyOptions : pSheet->Keys())
		{
			const auto& keys = keyOptions.keys;


			switch (keys.size())
			{
			case 1:formatter = std::format("{}", ToServType(lstFields[keys[0]]));	break;
			case 2:formatter = std::format("std::pair<{},{}>", ToServType(lstFields[keys[0]]), ToServType(lstFields[keys[1]]));	break;
			case 3:formatter = std::format("std::tuple<{},{},{}>", ToServType(lstFields[keys[0]]), ToServType(lstFields[keys[1]]), ToServType(lstFields[keys[2]]));	break;
			}

			std::string strIndexer = GetIndexer(pSheet->Keys(), offset);

			auto repoType = GetRepoType(SectionName, keyOptions, lstFields);
			auto repoAlias = std::format("repo{0}{1}_t", SectionName, strIndexer);
			
			INDENT_TABS(buffer, 1); buffer += std::format("using {0} = {1};\n", repoAlias, repoType);

			//  TODO: INDENT_TABS(buffer, 1); buffer += std::format("{0} repo{1}{2}{{}};\n", repoAlias, SectionName, strIndexer);				한 줄로 수정. 
			INDENT_TABS(buffer, 1); buffer += std::format("{0} repo{1}{2}{{}};\n", repoAlias, SectionName, strIndexer);
			//switch (keyOptions.type)
			//{
			//case core::EnumStereoType::Map:			INDENT_TABS(buffer, 1); buffer += std::format("std::unordered_map<{0}, tag{1}::SharedPtr> repo{1}{2}{{}};\n", formatter, SectionName, strIndexer);				break;
			//case core::EnumStereoType::Map_Vector:	INDENT_TABS(buffer, 1); buffer += std::format("std::unordered_map<{0}, std::vector<tag{1}::SharedPtr>> repo{1}{2}{{}};\n", formatter, SectionName, strIndexer);	break;
			//case core::EnumStereoType::Multimap:	INDENT_TABS(buffer, 1); buffer += std::format("std::unordered_multimap<{0}, tag{1}::SharedPtr> repo{1}{2}{{}};\n", formatter, SectionName, strIndexer);			break;
			//case core::EnumStereoType::Vector:		INDENT_TABS(buffer, 1); buffer += std::format("std::vector<tag{0}::SharedPtr> repo{0}{1}{{}};\n", SectionName, strIndexer);	break;
			//}
			// 아래는 구버전
			//switch (keyOptions.type)
			//{
			//case core::EnumStereoType::Map:			INDENT_TABS(buffer, 1); buffer += std::format("std::unordered_map<{0}, tag{1}::SharedPtr> repo{1}_{2}{{}};\n", formatter, SectionName, offset);				break;
			//case core::EnumStereoType::Map_Vector:	INDENT_TABS(buffer, 1); buffer += std::format("std::unordered_map<{0}, std::vector<tag{1}::SharedPtr>> repo{1}_{2}{{}};\n", formatter, SectionName, offset);	break;
			//case core::EnumStereoType::Multimap:	INDENT_TABS(buffer, 1); buffer += std::format("std::unordered_multimap<{0}, tag{1}::SharedPtr> repo{1}_{2}{{}};\n", formatter, SectionName, offset);			break;
			//case core::EnumStereoType::Vector:		INDENT_TABS(buffer, 1); buffer += std::format("std::vector<tag{0}::SharedPtr> repo{0}_{1}{{}};\n", SectionName, offset);	break;
			//}

			////////////////////////////////////////////////////////////////
			//	콜백함수 추가 (OnAfter{}
			////////////////////////////////////////////////////////////////

			INDENT_TABS(buffer, 1); buffer += std::format("static std::function<void({0}&)> OnAfter{1}{2};\n\n", 
				repoAlias, SectionName, strIndexer);

			++offset;
		}

		////////////////////////////////////////////////////////////////
		//	콜백함수 추가 (OnBefore{}
		////////////////////////////////////////////////////////////////
		INDENT_TABS(buffer, 1); buffer += std::format("static std::function<void({0}::tag{1}::SharedPtr)> OnBefore{1};\n", 
			core::MakeUpper(core::to_string((LPCWSTR)ClassName)), SectionName);
	}

	buffer += fmt::format("\n");

	//	메서드
	for (auto [SectionName, pSheet] : this->GetReader())
	{
		if (pSheet->GetSheetType() != core::EnumSheetType::Common)
			continue;

		auto lstFields = pSheet->GetFields();

		std::string	formatter{};
		size_t		offset{};

		for (const auto& keyOptions : pSheet->Keys())
		{
			///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
			//	일반타입
			///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

			std::string strIndexer = GetIndexer(pSheet->Keys(), offset);
			if (keyOptions.type != core::EnumStereoType::Vector)
			{
				INDENT_TABS(buffer, 1); buffer += std::format("auto Get{0}{1}() -> decltype(repo{0}{1})& {{ return repo{0}{1}; }}\n", SectionName, strIndexer);
			}
			else
			{
				INDENT_TABS(buffer, 1); buffer += std::format("auto Get{0}{1}() -> decltype(repo{0}{1})& {{ return repo{0}{1}; }}\n", SectionName, strIndexer);
			}

			///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
			//	파라미터 타입
			///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

			const auto& keys = keyOptions.keys;
			switch (keys.size())
			{
			case 1:formatter = std::format("{}", ToServType(lstFields[keys[0]]));	break;
			case 2:formatter = std::format("std::pair<{},{}>", ToServType(lstFields[keys[0]]), ToServType(lstFields[keys[1]]));	break;
			case 3:formatter = std::format("std::tuple<{},{},{}>", ToServType(lstFields[keys[0]]), ToServType(lstFields[keys[1]]), ToServType(lstFields[keys[2]]));	break;
			}

			switch (keyOptions.type)
			{
			case core::EnumStereoType::Map:
				INDENT_TABS(buffer, 1);	buffer += std::format("auto Get{0}{1}(const {2}& key) -> tag{0}::SharedPtr\n", SectionName, strIndexer, formatter);
				INDENT_TABS(buffer, 1); buffer += std::format("{{\n");
				INDENT_TABS(buffer, 2); buffer += std::format("if (auto iterS = repo{0}{1}.find(key); iterS != repo{0}{1}.end())\n", SectionName, strIndexer);
				INDENT_TABS(buffer, 3); buffer += std::format("return (*iterS).second;\n");

				INDENT_TABS(buffer, 2); buffer += std::format("return {{}};\n");
				INDENT_TABS(buffer, 1); buffer += std::format("}}\n\n");
				break;

			case core::EnumStereoType::Map_Vector:
				INDENT_TABS(buffer, 1);	buffer += std::format("auto Get{0}{1}(const {2}& key) -> std::optional<std::vector<tag{0}::SharedPtr>>\n", SectionName, strIndexer, formatter);
				INDENT_TABS(buffer, 1); buffer += std::format("{{\n");
				INDENT_TABS(buffer, 2); buffer += std::format("if (auto iterS = repo{0}{1}.find(key); iterS != repo{0}{1}.end())\n", SectionName, strIndexer);
				INDENT_TABS(buffer, 3); buffer += std::format("return (*iterS).second;\n");

				INDENT_TABS(buffer, 2); buffer += std::format("return {{}};\n");
				INDENT_TABS(buffer, 1); buffer += std::format("}}\n\n");
				break;

			case core::EnumStereoType::Multimap:
				INDENT_TABS(buffer, 1);	buffer += std::format("auto Get{0}{1}(const {2}& key)\n", SectionName, strIndexer, formatter);
				INDENT_TABS(buffer, 1); buffer += std::format("{{\n");
				INDENT_TABS(buffer, 2); buffer += std::format("return core::for_range(repo{0}{1}.equal_range(key));\n", SectionName, strIndexer);
				INDENT_TABS(buffer, 1); buffer += std::format("}}\n\n");
				break;

			case core::EnumStereoType::Vector:
				INDENT_TABS(buffer, 1);	buffer += std::format("auto Get{0}{1}(const size_t& offset) -> tag{0}::SharedPtr\n", SectionName, strIndexer);
				INDENT_TABS(buffer, 1); buffer += std::format("{{\n");
				INDENT_TABS(buffer, 2); buffer += std::format("if (offset < repo{0}{1}.size())\n", SectionName, strIndexer);
				INDENT_TABS(buffer, 3); buffer += std::format("return repo{0}{1}.at(offset);\n", SectionName, strIndexer);

				INDENT_TABS(buffer, 2); buffer += std::format("return {{}};\n");
				INDENT_TABS(buffer, 1); buffer += std::format("}}\n\n");
				break;
			}
			++offset;
		}
	}
	core::FileSystem::to_file(m_FileFullPath, buffer, std::ios::app);
}


//void CCodeGenerator::CppWriteSetData(const CString& ClassName)
//{
//	std::string		buffer{};
//
//	for (auto [SectionName, pSheet] : GetReader())
//	{
//		if (pSheet->GetSheetType() != core::EnumSheetType::Common)
//			continue;
//
//		INDENT_TABS(buffer, 1);	buffer += std::format("bool Set{0}(const std::vector<std::string>& cells)\n", SectionName);
//		INDENT_TABS(buffer, 1); buffer += std::format("{{\n");
//		INDENT_TABS(buffer, 2); buffer += std::format("auto  newENTRY = std::make_shared<tag{}>();\n", SectionName);
//		INDENT_TABS(buffer, 2); buffer += std::format("if (!newENTRY)\n");
//		INDENT_TABS(buffer, 3); buffer += std::format("throw std::bad_alloc();\n\n");
//
//		INDENT_TABS(buffer, 2); buffer += std::format("core::XLSXRow row{{}};\n");
//		INDENT_TABS(buffer, 2); buffer += std::format("row.try_emplace(cells);\n\n");
//
//		auto lstFields = pSheet->GetFields();
//		int offset = 0;
//		for (const auto& e : lstFields)
//		{
//			INDENT_TABS(buffer, 2);
//
//			if (e.type() == core::XLValueType::Empty ||
//				e.target() == core::EnumExportTarget::Client || e.target() == core::EnumExportTarget::None)
//				buffer += std::format("//row.GetColumn({}, newENTRY->{});\n", offset, e.name());
//			else
//				buffer += std::format("row.GetColumn({}, newENTRY->{});\n", offset, e.name());
//			++offset;
//		}
//
//		std::string formatter{};
//		offset = 0;
//
//		for (const auto& keyOptions : pSheet->Keys())
//		{
//			const auto& keys = keyOptions.keys;
//			switch (keys.size())
//			{
//			case 1: formatter = std::format("newENTRY->{}", lstFields[keys[0]].name());	break;
//			case 2: formatter = std::format("std::make_pair(newENTRY->{}, newENTRY->{})", lstFields[keys[0]].name(), lstFields[keys[1]].name());	break;
//			case 3: formatter = std::format("std::make_tuple(newENTRY->{}, newENTRY->{}, newENTRY->{})", lstFields[keys[0]].name(), lstFields[keys[1]].name(), lstFields[keys[2]].name()); break;
//			}
//
//			INDENT_TABS(buffer, 3); buffer += std::format("\n");
//
//			switch (keyOptions)
//			{
//			case core::EnumStereoType::Map:
//				INDENT_TABS(buffer, 2); buffer += std::format("if (!repo{0}_{1}.try_emplace({2}, newENTRY).second)\n", SectionName, offset, formatter);
//				INDENT_TABS(buffer, 2); buffer += std::format("{{\n");
//				INDENT_TABS(buffer, 3); buffer += std::format("console::log(\"`{0}` key duplicated '{1}' !!!!\");\n", formatter, SectionName);
//				INDENT_TABS(buffer, 3); buffer += std::format("return false;\n");
//				INDENT_TABS(buffer, 2); buffer += std::format("}}\n");
//				break;
//
//			case core::EnumStereoType::Map_Vector:
//				INDENT_TABS(buffer, 2); buffer += std::format("if (auto iterS = repo{0}_{1}.find({2}); iterS != repo{0}_{1}.end())\n", SectionName, offset, formatter);
//				INDENT_TABS(buffer, 3); buffer += std::format("(*iterS).second.emplace_back(newENTRY);\n", formatter, SectionName);
//				INDENT_TABS(buffer, 2); buffer += std::format("else\n");
//				INDENT_TABS(buffer, 3); buffer += std::format("repo{0}_{1}.emplace({2}, std::vector{{ newENTRY }});\n", SectionName, offset, formatter);
//				break;
//
//
//			case core::EnumStereoType::Multimap:
//				INDENT_TABS(buffer, 2); buffer += std::format("if (auto iterS = repo{0}_{1}.emplace({2}, newENTRY); iterS == repo{0}_{1}.end())\n", SectionName, offset, formatter);
//				INDENT_TABS(buffer, 2); buffer += std::format("{{\n");
//				INDENT_TABS(buffer, 3); buffer += std::format("console::log(\"`{}` Failed to add element '{}' !!!!\");\n", formatter, SectionName);
//				INDENT_TABS(buffer, 3); buffer += std::format("return false;\n");
//				INDENT_TABS(buffer, 2); buffer += std::format("}}\n");
//				break;
//
//			case core::EnumStereoType::Vector:
//				INDENT_TABS(buffer, 2); buffer += std::format("try\n", SectionName);
//				INDENT_TABS(buffer, 2); buffer += std::format("{{\n");
//				INDENT_TABS(buffer, 3); buffer += std::format("repo{}.emplace_back(newENTRY);\n", SectionName);
//				INDENT_TABS(buffer, 2); buffer += std::format("}}\n");
//				INDENT_TABS(buffer, 2); buffer += std::format("catch (...)\n", SectionName);
//				INDENT_TABS(buffer, 2); buffer += std::format("{{\n");
//				INDENT_TABS(buffer, 3); buffer += std::format("throw std::bad_alloc();\n");
//				INDENT_TABS(buffer, 2); buffer += std::format("}}\n");
//				break;
//			}
//
//			++offset;
//		}
//
//		INDENT_TABS(buffer, 2); buffer += std::format("return true;\n");
//		INDENT_TABS(buffer, 1); buffer += std::format("}}\n\n");
//	}
//	core::FileSystem::to_file(m_FileFullPath, buffer, std::ios::app);
//}

void CCodeGenerator::CppWriteLoader(const CString& ClassName)
{
	std::string		buffer{};

	auto& theReader = this->GetReader();

	INDENT_TABS(buffer, 1); buffer += std::format("bool Loader(const std::string& excelPath)\n");
	INDENT_TABS(buffer, 1); buffer += std::format("{{\n");

	if (theReader.size() <= 0)
	{
		INDENT_TABS(buffer, 2); buffer += std::format("return false;\n");
		INDENT_TABS(buffer, 1); buffer += std::format("}}\n");
		return;
	}

	INDENT_TABS(buffer, 2); buffer += std::format("core::XLSXReader reader;\n\n");

	std::string	FileName = m_FileName + m_FileExt;
	INDENT_TABS(buffer, 2); buffer += std::format("if (!reader.Open(excelPath + \"{}\"))\n", FileName);
	INDENT_TABS(buffer, 2); buffer += std::format("{{\n");

	INDENT_TABS(buffer, 3); buffer += std::format("console::log(\"Warning!!Check '{}' Access Authority!!!!\");\n", FileName);
	INDENT_TABS(buffer, 3); buffer += std::format("return false;\n");
	INDENT_TABS(buffer, 2); buffer += std::format("}}\n\n");

	///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	//	CONST 우선순위로 작업진행
	///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	for (const auto& [SectionName, pSheet] : theReader)
	{
		if (pSheet->GetSheetType() == core::EnumSheetType::Const)
		{
			INDENT_TABS(buffer, 2); buffer += std::format("/////////////////////////////////////////////////////////////////////////////////////////\n");
			INDENT_TABS(buffer, 2); buffer += std::format("if (auto pSheet = reader.Seek<core::SheetConst>(\"{}\"))\n", SectionName);
			INDENT_TABS(buffer, 2); buffer += std::format("{{\n");

			auto lstFields = pSheet->GetFields();
			size_t offset = 0;
			for (const auto& e : lstFields)
			{
				INDENT_TABS(buffer, 3); buffer += std::format("pSheet->GetConstant({}, {}::{});\n", offset, core::MakeUpper(core::to_string((LPCWSTR)ClassName)), e.name());
				++offset;
			}
			INDENT_TABS(buffer, 2);  buffer += std::format("}}\n");
		}
	}

	///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	//	테이블 작업진행
	///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	for (const auto& [SectionName, pSheet] : theReader)
	{
		if (pSheet->GetSheetType() != core::EnumSheetType::Common)
			continue;

		INDENT_TABS(buffer, 2); buffer += std::format("/////////////////////////////////////////////////////////////////////////////////////////\n");

		INDENT_TABS(buffer, 2); buffer += std::format("if (auto pSheet = reader.Seek<core::SheetCommon>(\"{}\"))\n", SectionName);
		INDENT_TABS(buffer, 2); buffer += std::format("{{\n");

		INDENT_TABS(buffer, 3); buffer += std::format("for (auto& row : pSheet->GetRows())\n");
		INDENT_TABS(buffer, 3); buffer += std::format("{{\n");
		INDENT_TABS(buffer, 4); buffer += std::format("auto  newENTRY = std::make_shared<tag{}>();\n", SectionName);
		INDENT_TABS(buffer, 4); buffer += std::format("if (!newENTRY)\n");
		INDENT_TABS(buffer, 5); buffer += std::format("throw std::bad_alloc();\n\n");

		auto lstFields = pSheet->GetFields();

		int offset = 0;
		for (const auto& e : lstFields)
		{
			INDENT_TABS(buffer, 4);

			if (e.type() == core::XLValueType::Empty ||
				e.target() == core::EnumExportTarget::Client || e.target() == core::EnumExportTarget::None)
				buffer += std::format("//row.GetColumn({}, newENTRY->{});\n", offset, e.name());
			else
				buffer += std::format("row.GetColumn({}, newENTRY->{});\n", offset, e.name());
			++offset;
		}

		////////////////////////////////////////////////////////////////
		//	콜백함수 호출 (OnBefore{}
		////////////////////////////////////////////////////////////////
		buffer += std::format("\n");
		INDENT_TABS(buffer, 4);	buffer += std::format("if (OnBefore{})\n", SectionName);
		INDENT_TABS(buffer, 5);	buffer += std::format("OnBefore{}(newENTRY);\n\n", SectionName);
 
		std::string formatter{};
		std::string keyLogFormatter{};
		std::string valueAccessFormatter{};
		offset = 0;

		for (const auto& keyOptions : pSheet->Keys())
		{

			const auto& keys = keyOptions.keys;
			switch (keys.size())
			{
			case 1: 
				formatter = std::format("newENTRY->{}", lstFields[keys[0]].name());
				keyLogFormatter = "({})";
				valueAccessFormatter = std::format("row.Seek({}).value_or(\"null_value\")",keys[0]);
				break;
			case 2: formatter = std::format("std::make_pair(newENTRY->{}, newENTRY->{})", lstFields[keys[0]].name(), lstFields[keys[1]].name());
				keyLogFormatter = "({},{})";
				valueAccessFormatter = std::format("row.Seek({}).value_or(\"null_value\"), row.Seek({}).value_or(\"null_value\")", keys[0],keys[1]);
				break;
			case 3: formatter = std::format("std::make_tuple(newENTRY->{}, newENTRY->{}, newENTRY->{})", lstFields[keys[0]].name(), lstFields[keys[1]].name(), lstFields[keys[2]].name());
				keyLogFormatter = "({},{},{})";
				valueAccessFormatter = std::format("row.Seek({}).value_or(\"null_value\"), row.Seek({}).value_or(\"null_value\"), row.Seek({}).value_or(\"null_value\")", keys[0], keys[1],keys[2]);
				break;
			}

			INDENT_TABS(buffer, 3); buffer += std::format("\n");


			std::string strIndexer = GetIndexer(pSheet->Keys(), offset);
			switch (keyOptions.type)
			{
			case core::EnumStereoType::Map:
				INDENT_TABS(buffer, 4); buffer += std::format("if (!repo{0}{1}.try_emplace({2}, newENTRY).second)\n", SectionName, strIndexer, formatter);
				INDENT_TABS(buffer, 4); buffer += std::format("{{\n");
				INDENT_TABS(buffer, 5); buffer += std::format("console::log(\"`{0}` key duplicated '{1}' !!!! {2}\", {3});\n", formatter, SectionName, keyLogFormatter, valueAccessFormatter);
				INDENT_TABS(buffer, 5); buffer += std::format("return false;\n");
				INDENT_TABS(buffer, 4); buffer += std::format("}}\n");
				break;

			case core::EnumStereoType::Map_Vector:
				INDENT_TABS(buffer, 4); buffer += std::format("if (auto iterS = repo{0}{1}.find({2}); iterS != repo{0}{1}.end())\n", SectionName, strIndexer, formatter);
				INDENT_TABS(buffer, 5); buffer += std::format("(*iterS).second.emplace_back(newENTRY);\n", formatter, SectionName);
				INDENT_TABS(buffer, 4); buffer += std::format("else\n");
				INDENT_TABS(buffer, 5); buffer += std::format("repo{0}{1}.emplace({2}, std::vector{{ newENTRY }});\n", SectionName, strIndexer, formatter);
				break;


			case core::EnumStereoType::Multimap:
				INDENT_TABS(buffer, 4); buffer += std::format("if (auto iterS = repo{0}{1}.emplace({2}, newENTRY); iterS == repo{0}{1}.end())\n", SectionName, strIndexer, formatter);
				INDENT_TABS(buffer, 4); buffer += std::format("{{\n");
				INDENT_TABS(buffer, 5); buffer += std::format("console::log(\"`{}` Failed to add element '{}' !!!!\");\n", formatter, SectionName);
				INDENT_TABS(buffer, 5); buffer += std::format("return false;\n");
				INDENT_TABS(buffer, 4); buffer += std::format("}}\n");
				break;

			case core::EnumStereoType::Vector:
				INDENT_TABS(buffer, 4); buffer += std::format("try\n", SectionName);
				INDENT_TABS(buffer, 4); buffer += std::format("{{\n");
				INDENT_TABS(buffer, 5); buffer += std::format("repo{}.emplace_back(newENTRY);\n", SectionName);
				INDENT_TABS(buffer, 4); buffer += std::format("}}\n");
				INDENT_TABS(buffer, 4); buffer += std::format("catch (...)\n", SectionName);
				INDENT_TABS(buffer, 4); buffer += std::format("{{\n");
				INDENT_TABS(buffer, 5); buffer += std::format("throw std::bad_alloc();\n");
				INDENT_TABS(buffer, 4); buffer += std::format("}}\n");
				break;
			}
			++offset;
		}

		INDENT_TABS(buffer, 3); buffer += std::format("}}\n\n");

		offset = 0;
		for (const auto& keyOptions : pSheet->Keys())
		{
			std::string strIndexer = GetIndexer(pSheet->Keys(), offset);
			INDENT_TABS(buffer, 3); buffer += std::format("if (OnAfter{0}{1})\n", SectionName, strIndexer);
			INDENT_TABS(buffer, 4); buffer += std::format("OnAfter{0}{1}(repo{0}{1});\n", SectionName, strIndexer);
			++offset;
		}
		INDENT_TABS(buffer, 2); buffer += std::format("}}\n");
	}

	INDENT_TABS(buffer, 1); buffer += std::format("\n");
	INDENT_TABS(buffer, 2); buffer += std::format("reader.Close();\n");
	INDENT_TABS(buffer, 2); buffer += std::format("return true;\n");
	INDENT_TABS(buffer, 1); buffer += std::format("}}\n");

	core::FileSystem::to_file(m_FileFullPath, buffer, std::ios::app);
}



void CCodeGenerator::CppWriteClassFooter(const CString& ClassName)
{
	std::string		buffer{};

	INDENT_TABS(buffer, 0); buffer += std::format("}}; // class \n\n", ::to_string((LPCWSTR)ClassName));
	buffer += std::format("\n");


	//  TODO: 전체 cpp generation 코드 정리.
	//	콜백선언
	for (auto [SectionName, pSheet] : GetReader())
	{
		if (pSheet->GetSheetType() != core::EnumSheetType::Common)
			continue;

		auto	lstFields = pSheet->GetFields();

		size_t offset{};
		for (const auto& keyOptions : pSheet->Keys())
		{
			std::string	formatter{};
			std::string repoType{};
			const auto& keys = keyOptions.keys;

			std::string strIndexer = GetIndexer(pSheet->Keys(), offset);
			auto repoAlias = std::format("repo{0}{1}_t", SectionName, strIndexer);

			switch (keys.size())
			{
			case 1:formatter = std::format("{}", ToServType(lstFields[keys[0]]));	break;
			case 2:formatter = std::format("std::pair<{},{}>", ToServType(lstFields[keys[0]]), ToServType(lstFields[keys[1]]));	break;
			case 3:formatter = std::format("std::tuple<{},{},{}>", ToServType(lstFields[keys[0]]), ToServType(lstFields[keys[1]]), ToServType(lstFields[keys[2]]));	break;
			}

			switch (keyOptions.type)
			{
			case core::EnumStereoType::Map:			repoType = std::format("std::unordered_map<{1}, {0}::tag{2}::SharedPtr>", core::MakeUpper(core::to_string((LPCWSTR)ClassName)), formatter, SectionName);				break;
			case core::EnumStereoType::Map_Vector:	repoType = std::format("std::unordered_map<{1}, std::vector<{0}::tag{2}::SharedPtr>>", core::MakeUpper(core::to_string((LPCWSTR)ClassName)), formatter, SectionName);	break;
			case core::EnumStereoType::Multimap:	repoType = std::format("std::unordered_multimap<{1}, {0}::tag{2}::SharedPtr>", core::MakeUpper(core::to_string((LPCWSTR)ClassName)), formatter, SectionName);			break;
			case core::EnumStereoType::Vector:		repoType = std::format("std::vector<{0}::tag{1}::SharedPtr>", core::MakeUpper(core::to_string((LPCWSTR)ClassName)), SectionName);	break;
			}

			buffer += std::format("__attribute__((weak)) std::function<void({0}::{1}&)>\t {0}::OnAfter{2}{3};\n", 
				core::MakeUpper(core::to_string((LPCWSTR)ClassName)), repoAlias, SectionName, strIndexer);
			++offset;
		}
		buffer += std::format("__attribute__((weak)) std::function<void({0}::tag{1}::SharedPtr)>\t{0}::OnBefore{1};\n", 
			core::MakeUpper(core::to_string((LPCWSTR)ClassName)), SectionName);
	}
	buffer += fmt::format("\n");


	for (auto [SectionName, pSheet] : GetReader())
	{
		if (pSheet->GetSheetType() != core::EnumSheetType::Const)
			continue;

		auto	lstFields = pSheet->GetFields();
		auto	l_maxlength = GetMaxStringLength(lstFields);	//	가장 긴 문자열

		for (auto& e : lstFields)
		{
			auto	ServType = ToServType(e);
			size_t	length = l_maxlength - ServType.length();

			std::string	tabs;
			tabs.resize(length, ' ');

			buffer += std::format("__attribute__((weak)) {}{}\t\t{}::{};\n", ServType, tabs, core::MakeUpper(core::to_string((LPCWSTR)ClassName)), e.name());
		}
		buffer += std::format("\n");
	}

	core::FileSystem::to_file(m_FileFullPath, buffer, std::ios::app);
}


void CCodeGenerator::CppWriteIncludeFile(const std::string& outputRootFolder)
{
	const std::string include_filename = "Excel_include_generated.h";

	std::string buffer{};
	buffer += std::format("/////////////////////////////////////////////////////////////////////////////\n");
	buffer += std::format("// {}\n", include_filename);
	buffer += std::format("// automatically generated by the ExcelGenerator, do not modify\n");
	buffer += std::format("#pragma once\n\n");

	auto IncludeFullPath = std::format("{}\\{}", outputRootFolder, include_filename);
	core::FileSystem::to_file(IncludeFullPath, buffer, std::ios::trunc);

	// 경로 정규화 유틸
	auto normalize_dir = [](std::string s) {
		std::replace(s.begin(), s.end(), '\\', '/');
		if (s.length() >= 2 && s[1] == ':') {
			s = s.substr(2);
		}
		if (!s.empty() && s.back() != '/') s.push_back('/');
		return s;
		};
	auto trim_slashes = [](std::string s) {
		if (!s.empty() && s.front() == '/') s.erase(s.begin());
		if (!s.empty() && s.back() == '/') s.pop_back();
		return s;
		};

	// 검색 루트 정규화
	std::string normalizedOutputRoot = outputRootFolder;
	std::replace(normalizedOutputRoot.begin(), normalizedOutputRoot.end(), '\\', '/');

	const auto filelist = core::FileSystem::recursive_directory(normalizedOutputRoot, ".h");

	// Excel 트리만 포함
	struct ExcelEntry {
		std::string relDir;   // "Excel", "Excel/Sub", ...
		std::string fileName; // 확장자 없는 파일명
	};
	std::vector<ExcelEntry> excelFiles;

	const auto normRootForCompare = normalize_dir(normalizedOutputRoot);

	for (const auto& e : filelist)
	{
		try {
			auto [szDir, szFileName, szExt] = core::FileSystem::splitpath(e);

			// include 파일 자체는 건너뛰기
			const auto includeBase = include_filename.substr(0, include_filename.find('.'));
			if (szFileName == includeBase) {
				continue;
			}
			// common enum 파일은 건너뛰기
			if (szFileName == COMMON_ENUM_FILENAME) 
			{
				continue;
			}


			std::string normDir = normalize_dir(szDir);

			if (normDir.size() > normRootForCompare.size() &&
				normDir.compare(0, normRootForCompare.size(), normRootForCompare) == 0) {

				std::string relativePath = normDir.substr(normRootForCompare.size());
				relativePath = trim_slashes(relativePath);

				// ✅ Excel 트리만 포함
				if (relativePath == "Excel" ||
					(relativePath.size() > 6 && relativePath.rfind("Excel/", 0) == 0)) {
					excelFiles.push_back(ExcelEntry{ relativePath, szFileName });
				}
			}
		}
		catch (const std::exception&) {
			// swallow
		}
	}

	// Excel 트리 include (폴더/파일명 사전순 정렬)
	std::sort(excelFiles.begin(), excelFiles.end(),
		[](const ExcelEntry& x, const ExcelEntry& y) {
			if (x.relDir == y.relDir) return x.fileName < y.fileName;
			return x.relDir < y.relDir;
		}
	);

	buffer += std::format("#include \"./Excel/{}.h\"\n",  COMMON_ENUM_FILENAME);

	for (const auto& it : excelFiles)
		buffer += std::format("#include \"./{}/{}.h\"\n", it.relDir, it.fileName);

	try 
	{
		core::FileSystem::to_file(IncludeFullPath, buffer, std::ios::trunc);
	}
	catch (const std::exception&) {
		// swallow
	}
}

void CCodeGenerator::CppWriteCommonEnum()
{
	std::string buffer{};

	buffer += std::format("// {}.h\n", COMMON_ENUM_FILENAME);
	buffer += std::format("// automatically generated by the ExcelGenerator compiler, do not modify\n\n");
	buffer += std::format("#pragma once\n\n");

	auto pParent = GetParent();
	auto commonEnumPath = ::to_string(pParent->GetCommonEnumPath());

	if (commonEnumPath.empty())
		return;
	if (!core::FileSystem::is_directory(commonEnumPath))
		return;

	

	for (auto path : core::FileSystem::recursive_directory(commonEnumPath, ".xlsx"))
	{
		// 엑셀 로드
		core::XLSXReader reader{};
		if (!reader.Open(path))
			continue;
		for (auto& [SectionName, pSheet] : reader)
		{
			if (pSheet->GetSheetType() != core::EnumSheetType::Enum)
				continue;

			if (auto pEnumSheet = std::dynamic_pointer_cast<core::SheetEnum>(pSheet))
			{
				for (auto& datum : pEnumSheet->GetEnums())
				{
					INDENT_TABS(buffer, 1); buffer += std::format("/////////////////////////////////////////////////////////////////////////////////////////\n");
					INDENT_TABS(buffer, 1); buffer += std::format("//\tenum class {}\n", datum.GetName());
					INDENT_TABS(buffer, 1); buffer += std::format("/////////////////////////////////////////////////////////////////////////////////////////\n");
					INDENT_TABS(buffer, 1);	buffer += std::format("enum class {}\n", datum.GetName());
					INDENT_TABS(buffer, 1);	buffer += std::format("{{\n");

					auto	lstFields = datum.GetFields();
					auto	l_maxlength = GetMaxNameLength(lstFields);	//	가장긴 이름

					for (auto& e : lstFields)
					{
						auto	spaces = IDENT_SPACES(e.name(), l_maxlength);

						INDENT_TABS(buffer, 2); buffer += std::format("{}{}\t= {},\n", e.name(), spaces, e.value());
					}

					{
						auto	spaces = IDENT_SPACES("MAXIMUM", l_maxlength);
						INDENT_TABS(buffer, 2); buffer += std::format("{}{}\t,\n", "MAXIMUM", spaces);
					}

					INDENT_TABS(buffer, 1);	buffer += std::format("}};\n\n");
				}
			}
		}
	}
	std::string	oRootFolder = ::to_string(pParent->GetOutputFolder());
	core::FileSystem::to_file(oRootFolder + std::format("/Excel/{}.h", COMMON_ENUM_FILENAME), buffer, std::ios::trunc);
}
