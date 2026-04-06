#pragma once

#ifndef CORE_VALUETYPE_INCLUDED
#define CORE_VALUETYPE_INCLUDED

namespace core
{
	enum class XLValueType
	{
		Empty,
		Boolean,
		Booleans,
		UShort,
		UShorts,
		Integer,
		Integers,
		Float,
		Floats,
		Double,
		Doubles,
		String,
		ContentID,
		ContentIDs,
		//
		Time,
		DateTime,
		ObjID64,
		Properties,
		MinMax,
		Position,
		Positions,
		CustomType,
	};

	enum class EnumExportTarget
	{
		None,
		Server,
		Client,
		All
	};

	class ValueType
	{
		std::string	name_{};
		std::string type_string_{};
		std::string	value_{};
		std::string target_{};

	public:
		ValueType() = default;
		ValueType(const std::string& s) : name_(s) {};

		auto	name() const { return name_; }
		auto	name(const decltype(name_)& o) { name_ = o; }
		XLValueType	type() const;
		auto	type_string(const std::string& s) { type_string_ = s; }
		auto	type_string() const { return type_string_; }
		auto	type_string_view() const { return std::string_view(type_string_.data(), type_string_.length()); }
		auto	value() const { return value_; }
		auto	value(const decltype(value_)& o) { value_ = o; }
		auto	target() const -> EnumExportTarget;
		auto	target(const decltype(target_)& o) { target_ = o; }
	};

};

#endif
