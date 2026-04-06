#pragma once
#include <string>
#include <unordered_map>
#include <vector>
#include <atlstr.h>

class CExcelGeneratorDlg;

class CsCodeGenerator
{
public:
    using EnumValueMap = std::unordered_map<std::string, int>;
    using EnumCollection = std::unordered_map<std::string, EnumValueMap>;

    CsCodeGenerator(CExcelGeneratorDlg* pDialog);

    void GenerateEnumCs(const CString& ClassName, const EnumCollection& Enums);
    void GenerateConstCs(const CString& ClassName);

private:
    CExcelGeneratorDlg* m_lpParent = nullptr;
};
