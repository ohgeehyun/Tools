#include "Base.h"

namespace core
{
    XLValueType ValueType::type() const
    {
        static core::Switcher<std::string, XLValueType>	switcher_;

        if (type_string_.empty())
            return XLValueType::Empty;

        std::call_once(switcher_.onceflags_, []()
            {
                switcher_.
					Case("-",			[&]() { return XLValueType::Empty; }).
					Case("bool",		[&]() { return XLValueType::Boolean; }).
                    Case("[bool]",		[&]() { return XLValueType::Booleans; }).
                    Case("ushort",		[&]() { return XLValueType::UShort; }).
                    Case("[ushort]",    [&]() { return XLValueType::UShorts; }).
					Case("int",			[&]() { return XLValueType::Integer; }).
                    Case("[int]",       [&]() { return XLValueType::Integers; }).
					Case("float",		[&]() { return XLValueType::Float; }).
                    Case("[float]",		[&]() { return XLValueType::Floats; }).
					Case("double",		[&]() { return XLValueType::Double; }).
                    Case("[double]",	[&]() { return XLValueType::Doubles; }).
					Case("string",		[&]() { return XLValueType::String; }).
                    Case("contentid",	[&]() { return XLValueType::ContentID; }).
                    Case("[contentid]",	[&]() { return XLValueType::ContentIDs; }).
                    //
                    Case("time",	    [&]() { return XLValueType::Time; }).
					Case("datetime",	[&]() { return XLValueType::DateTime; }).
                    Case("objid64",	    [&]() { return XLValueType::ObjID64; }).
					Case("properties",	[&]() { return XLValueType::Properties; }).
					Case("minmax",	    [&]() { return XLValueType::MinMax; }).
					Case("position", [&]() { return XLValueType::Position; }).
					Case("[position]", [&]() { return XLValueType::Positions; }).
					Default(			[&]() { return XLValueType::CustomType; });
            });
        return switcher_.Execute(core::MakeLower(type_string_));
    }

    auto ValueType::target() const -> EnumExportTarget
    {
        static core::Switcher<std::string, EnumExportTarget>	switcher_;

        if (target_.empty())
            return EnumExportTarget::None;

        std::call_once(switcher_.onceflags_, []()
            {
                switcher_.
                    Case("all", []() { return EnumExportTarget::All; }).
                    Case("server", []() { return EnumExportTarget::Server; }).
                    Case("client", []() { return EnumExportTarget::Client; }).
                    Default([]() { return EnumExportTarget::None; });
            });

        return switcher_.Execute(core::MakeLower(target_));
    }

};
