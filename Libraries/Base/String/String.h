#pragma once

namespace core
{
	auto split_lines(const std::string& s) -> std::vector<std::string>;
	auto split(const std::string& s, const std::string& delimiters) -> std::vector<std::string>;
	auto split(std::string_view str, std::string_view delims) -> std::vector<std::string_view>;
	auto get_token(const std::string& s) -> std::queue<std::string>;

	bool contains_special_characters(const std::string& s);
	void erasespace(std::string& s);
	void erasecntrl(std::string& s);
	auto erasedecimal(const std::string& s) -> std::string;
	void shrink_to_fit(std::string& s);

	auto ltrim(std::string& s, const std::string& delimiters = " \t\n\r\f\v") -> std::string&;
	auto rtrim(std::string& s, const std::string& delimiters = " \t\n\r\f\v") -> std::string&;
	auto trim (std::string& s, const std::string& delimiters = " \t\n\r\f\v") -> std::string&;
	auto replace(std::string s, const std::unordered_map<std::string, std::string>& vars) -> std::string;



	std::string MakeUpper(const std::string& s);
	std::string MakeUpper(const std::string_view& s);
	std::string MakeLower(const std::string& s);
	std::string MakeCapitalize(const std::string& s);

	bool is_integer(const std::string& s) noexcept;
	bool is_floating_point(const std::string& s) noexcept;
	bool is_boolean(const std::string& s) noexcept;
	bool is_arithmetic(const std::string& s) noexcept;
	bool is_percentage(const std::string& s) noexcept;
	bool is_textual(const char* rdbuf, size_t size);
	bool is_binary(const char* rdbuf, size_t size);
	bool is_alphanumeric(const std::string& s);
	bool is_comments(const std::string& s);

	std::string	 to_string(const std::wstring& str);
	std::string	 utf8_to_ansi(const std::string& utf8_str);
	std::wstring to_wstring(const char* rdbuf, size_t length);
	std::wstring to_wstring(const std::string& s);
	UInt64		 to_hash(const std::string& s);

	template <typename _Ret>
	_Ret to_value(const std::string& s) noexcept
	{
		if (s.empty())
			return {};

		if constexpr (std::is_enum_v<_Ret>)
		{
            if (core::is_integer(s))
                return static_cast<_Ret>(std::stoi(s));

			_Ret	MASK{};
			for (const auto& e : core::split(s, "|"))
				MASK = core::to_combine<_Ret>(MASK, core::to_enum<_Ret>(e));
			return MASK;
		}
		else if constexpr (std::is_same_v<_Ret, std::tm>)
		{
			return core::to_tm(s);
		}
		else if constexpr (core::is_string_v<_Ret>)
		{
			return s;
			//return core::utf8_to_ansi(s);
			//return (IsDebuggerPresent()) ? core::utf8_to_ansi(s) : s;
		}
		else if constexpr (std::is_same_v<_Ret, bool>)
		{
            if (core::is_integer(s))
                return !(std::stoi(s) == 0);

			return (core::MakeLower(s) == "true");
		}
		else if constexpr (std::is_arithmetic_v<_Ret>)
		{
			try
			{
				if constexpr (std::is_floating_point_v<_Ret>)
				{
					//	'%' case
					if (auto pos = s.find('%'); pos != std::string::npos)
					{
						switch (sizeof(_Ret))
						{
						case 4:	return static_cast<_Ret>(std::stof(s.substr(0, pos)) / 100.f);
						case 8: return static_cast<_Ret>(std::stod(s.substr(0, pos)) / 100.f);
						}
					}
					else
					{
						switch (sizeof(_Ret))
						{
						case 4:	return static_cast<_Ret>(std::stof(s));
						case 8: return static_cast<_Ret>(std::stod(s));
						}
					}
				}
				//	std::is_integral_v<_Ret>
				else
				{
					switch (sizeof(_Ret))
					{
					case 1: [[fallthrough]];
					case 2: [[fallthrough]];
					case 4:	return static_cast<_Ret>(std::stoi(s));
					case 8: return static_cast<_Ret>(std::stoll(s));
					}
				}
			}
			catch (const std::invalid_argument& e)	{} //{ console::log("{}(): '{}' {}", __FUNCTION__, s, e.what()); }
			catch (const std::out_of_range& e)		{} //{ console::log("{}(): '{}' {}", __FUNCTION__, s, e.what());	}
			catch (...)								{} //{ console::log("{}(): '{}' undefined exceptions", __FUNCTION__, s); }
		}
		return {};
	}

    template <typename _Ret>
    _Ret to_integer(const std::string& s)
    {
        if (is_floating_point(s))
        {
            if constexpr (std::is_floating_point_v<_Ret>)
                return core::to_value<_Ret>(s);
            else
                return core::to_value<_Ret>(core::erasedecimal(s));
        }
        return core::to_value<_Ret>(s);
    }
};
