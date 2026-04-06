#pragma once
#include <string>
#include <vector>
#include <unordered_map>
#include <atlstr.h>

class CExcelGeneratorDlg;

class JsonCodeGenerator
{
public:
    using EnumValueMap = std::unordered_map<std::string, int>;
    using EnumCollection = std::unordered_map<std::string, EnumValueMap>;

    JsonCodeGenerator(CExcelGeneratorDlg* pDialog);

    void GenerateJsonFile(const CString& ClassName, const EnumCollection& Enums, std::vector<std::string>& errorMessages);

private:
    CExcelGeneratorDlg* m_lpParent = nullptr;
};
