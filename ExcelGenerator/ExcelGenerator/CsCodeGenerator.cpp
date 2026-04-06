#include "pch.h"
#include "CsCodeGenerator.h"
#include "ExcelGeneratorDlg.h"

CsCodeGenerator::CsCodeGenerator(CExcelGeneratorDlg* pDialog) : m_lpParent(pDialog)
{
}

void CsCodeGenerator::GenerateEnumCs(const CString& ClassName, const EnumCollection& Enums)
{
    if(Enums.empty())
        return;

    auto pParent = m_lpParent;

    std::string enumOutputFolder = ::to_string(pParent->GetCSEnumOutputFolder());
    
    // CS Enum 출력 폴더가 설정되지 않은 경우 기본 출력 폴더 사용
    if (enumOutputFolder.empty())
        enumOutputFolder = ::to_string(pParent->GetOutputFolder());

    std::string enumPath = std::format("{}/{}_enum.cs", enumOutputFolder, ::to_string(ClassName));
    std::string enumBuffer = "//  AUTO GENERATED FILE, DO NOT MODIFY\n\n";

    enumBuffer += std::format("namespace REIW\n {{\n");
    for (const auto& enumClass : Enums)
    {
        INDENT_TABS(enumBuffer, 1);
        enumBuffer += std::format("public enum {} : ushort\n", enumClass.first);
        INDENT_TABS(enumBuffer, 1); enumBuffer += "{\n";

        size_t l_maxlength = 0;
        for (const auto& [name, value] : enumClass.second) {
            l_maxlength = std::max(l_maxlength, name.size());
        }

        std::map<int, std::string> sorted;
        for (auto& [name, value] : enumClass.second)
            sorted.emplace(value, name);

        for (const auto& [value, name] : sorted)
        {
            auto spaces = IDENT_SPACES(name, l_maxlength);

            INDENT_TABS(enumBuffer, 2); enumBuffer += std::format("{}{}\t= {},\n", name, spaces, value);
        }

        INDENT_TABS(enumBuffer, 1); enumBuffer += "}\n\n";
    }
    enumBuffer += "}\n\n";

    core::FileSystem::to_file(enumPath, enumBuffer, std::ios::trunc);
}

void CsCodeGenerator::GenerateConstCs(const CString& ClassName)
{
    // Empty implementation as in original file
}
