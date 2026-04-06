#include "Base.h"

namespace core
{
#if 0
	JsonWrapper::JsonWrapper(const value_t& type /*= value_t::object*/)
	{
		if (type == value_t::array)
			nlohmann::json::array().swap(repository_);
	}

	JsonWrapper JsonWrapper::to_json(const std::string& s)
	{
		try
		{
			auto	root = nlohmann::json::parse(s, nullptr, true, true);
			return JsonWrapper(root);
		}
		catch (const nlohmann::json::parse_error& e)
		{
			console::log("{}: {}", __FUNCTION__, e.what());
		}
		return {};
	}

	JsonWrapper JsonWrapper::ReadFile(const std::string& _FilePath)
	{
		std::string	buffer = std::move(core::FileSystem::to_string(_FilePath));

		// Remove single line comments (//)
		buffer = std::regex_replace(buffer, std::regex("//[^\n]*"), "");
		// Remove multiple line comments (/* */)
		buffer = std::regex_replace(buffer, std::regex("/\\*[\\s\\S]*?\\*/"), "");
		// Remove comments (//) attached to values (in this case, remove them considering spaces)
		buffer = std::regex_replace(buffer, std::regex("\\s*//[^\n]*"), "");

		if (buffer.empty())
			return {};

		return JsonWrapper::to_json(buffer);
	}
#endif


};