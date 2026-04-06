#pragma once
#include "ExcelTypes.h"

namespace base
{
    core::MinMax        asMinMax(const std::string& s);

    std::tm asDateTime(const std::string& s) noexcept;
    //  년 : year, years
    //  월 : month, months
    //  주 : week, weeks
    //  일 : day, days, d
    //  시 : hour, hours, h
    //  분 : minute, minute, m
    //  초 : second, seconds, s
    core::time asTime(const std::string& s) noexcept;
    core::TriggerSpec asTriggerSpec(const std::string& s) noexcept;

}



