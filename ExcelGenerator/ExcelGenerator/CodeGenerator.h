#pragma once

#include "CsCodeGenerator.h"
#include "JsonCodeGenerator.h"
#include "EnumHelper.h"

class JsonWriter;

class CCodeGenerator
{
	CExcelGeneratorDlg* m_lpParent = nullptr;
	std::string			m_LoaderFilePath;
	std::string			m_FileFullPath{};
	std::string			m_FileName;
	std::string			m_FileExt;
	EnumHelper::EnumCollection		m_CommonEnums;
	CsCodeGenerator		m_CsGenerator;
	JsonCodeGenerator	m_JsonGenerator;

	struct ErrorState
	{
		std::vector<std::string> messages;
	} m_ErrorState;

	static constexpr auto COMMON_ENUM_FILENAME = "CommonEnums";

public:
	CCodeGenerator(CExcelGeneratorDlg* pDialog) : m_lpParent(pDialog), m_CsGenerator(pDialog), m_JsonGenerator(pDialog) {}
	//
	auto	GetParent() { return m_lpParent; }
	auto	GetReader() -> decltype(m_lpParent->GetReader()) { return m_lpParent->GetReader(); }

	bool	GenerateCppCode();
	//
	bool	GenerateJson();
	auto    GetJsonErrors() -> const ErrorState& { return m_ErrorState; };
protected:
	void	CppWriteFileHeader(const CString& ClassName);
	void	CppWriteClassHeader(const CString& ClassName);
	void	CppWriteStruct();
	void	CppWriteRepository(const CString& ClassName);
	//void	CppWriteSetData(const CString& ClassName);
	void	CppWriteLoader(const CString& ClassName);
	void	CppWriteClassFooter(const CString& ClassName);
	void	CppWriteIncludeFile(const std::string& outputRootFolder);
	void    CppWriteCommonEnum();
	//
};

