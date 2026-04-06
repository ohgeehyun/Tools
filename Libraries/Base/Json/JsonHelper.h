#pragma once

//	Jsoncpp
namespace Json
{
	//using	Value = ::Json::Value;
	//using	Reader = ::Json::Reader;
	//using	Writer = ::Json::FastWriter;

	Value	to_json(const char* buffer, size_t length) noexcept;
	Value	to_json(const std::string_view& buffer) noexcept;
	auto	to_string(const Value& root) -> std::string;

	Value	ReadFile(const std::string& _FilePath);
	bool	IsMember(Value& root, const std::string& Key);
	bool	IsStyledString(const std::string& s);
	bool	AppendStyledString(std::string&, const std::string&);
};

