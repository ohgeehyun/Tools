#include "pch.h"
#include "EnumHelper.h"
#include "ExcelGeneratorDlg.h"

#define SERVER_DEFINED 1
#include "EnumCommon.cs"

namespace EnumHelper
{
    namespace
    {
        template<typename Ty_> requires std::is_enum_v<Ty_>
        void addEnum(EnumCollection& enums)
        {
            EnumValueMap values;

            for (auto e : magic_enum::enum_values<Ty_>())
            {
                values.emplace(std::string(magic_enum::enum_name(e)), static_cast<int>(e));
            }

            enums.emplace(std::string(magic_enum::enum_type_name<Ty_>()), std::move(values));
        }
    }

    bool AppendEnum(EnumCollection& enums, core::SheetEnum::Datum& datum)
    {
        auto enumName = datum.GetName();

        if (enums.contains(enumName))
        {
            return false;
        }

        for (auto& e : datum.GetFields())
        {
            enums[enumName].emplace(e.name(), std::stoi(e.value()));
        }

        return true;
    }

    EnumCollection GetEnumMaps(CExcelGeneratorDlg* pParent)
    {
        EnumCollection enums;

        for (auto& [SectionName, pSheet] : pParent->GetReader())
        {
            if (pSheet->GetSheetType() != core::EnumSheetType::Enum)
                continue;

            if (auto pEnumSheet = std::dynamic_pointer_cast<core::SheetEnum>(pSheet))
            {
                for (auto& datum : pEnumSheet->GetEnums())
                {
                    auto lstFields = datum.GetFields();

                    for (auto& e : lstFields)
                    {
                        enums[datum.GetName()].emplace(e.name(), std::stoi(e.value()));
                    }
                }
            }
        }
        return enums;
    }

    void LoadCommonEnums(CExcelGeneratorDlg* pParent, EnumCollection& commonEnums, std::vector<std::string>& errorMessages)
    {
        if (!pParent)
            return;

        auto CommonEnumPath = ::to_string(pParent->GetCommonEnumPath());
        if (CommonEnumPath.empty())
            return;

        if (!core::FileSystem::is_directory(CommonEnumPath))
            return;

        for (const auto& path : core::FileSystem::recursive_directory(CommonEnumPath, ".xlsx"))
        {
            // 엑셀 로드
            core::XLSXReader reader{};
            
            if (!reader.Open(path))
                continue;

            for (const auto& [SectionName, pSheet] : reader)
            {
                if (pSheet->GetSheetType() != core::EnumSheetType::Enum)
                    continue;

                auto pEnumSheet = std::dynamic_pointer_cast<core::SheetEnum>(pSheet);
                if (!pEnumSheet)
                    continue;

                for (auto& datum : pEnumSheet->GetEnums())
                {
                    if (!AppendEnum(commonEnums, datum))
                    {
                        errorMessages.push_back(
                            fmt::format("Common Enum Duplicate: File '{}', EnumName '{}'", path, datum.GetName()));
                    }
                }
            }
        }
    }

    void ConcatenateEnums(EnumCollection& target, const EnumCollection& source, std::vector<std::string>& errorMessages)
    {
        // 순회하면서
        for (const auto& [enumName, enumMap] : source)
        {
            auto& targetMap = target[enumName];
            for (const auto& [name, value] : enumMap)
            {
                // 중복된 이름이 있는 경우 오류 처리
                if (targetMap.contains(name))
                {
                    errorMessages.push_back(
                        fmt::format("Enum Duplicate during Concatenate: EnumName '{}', ValueName '{}'", enumName, name));
                }
                targetMap.emplace(name, value);
            }
        }
    }
}
