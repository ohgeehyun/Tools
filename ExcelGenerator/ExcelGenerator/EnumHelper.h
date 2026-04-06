#pragma once
#include "framework.h"
#include <string>
#include <unordered_map>
#include <vector>

class CExcelGeneratorDlg;

namespace EnumHelper
{
    using EnumValueMap = std::unordered_map<std::string, int>;
    using EnumCollection = std::unordered_map<std::string, EnumValueMap>;

    EnumCollection GetEnumMaps(CExcelGeneratorDlg* pParent);
    void LoadCommonEnums(CExcelGeneratorDlg* pParent, EnumCollection& commonEnums, std::vector<std::string>& errorMessages);
    void ConcatenateEnums(EnumCollection& target, const EnumCollection& source, std::vector<std::string>& errorMessages);
    bool AppendEnum(EnumCollection& enums, core::SheetEnum::Datum& datum);
};
