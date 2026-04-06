#include "Base.h"

namespace core
{
	auto split_lines(const std::string& s) -> std::vector<std::string>
	{
		//	Windows (CR LF) UTF-8
		static constexpr std::string_view	delimiter = "\r\n";

		if (s.empty())
			return {};

		std::vector<std::string>	results;

		size_t	_Offset = 0;
		while (_Offset < s.size())
		{
			if (auto pos = s.find_first_of(delimiter, _Offset); pos != std::string::npos)
			{
				results.emplace_back(s.substr(_Offset, pos - _Offset));
				_Offset = pos + 2;
			}
			else
			{
				results.emplace_back(s.substr(_Offset));
				break;
			}
		}
		return results;
	}

	auto split(const std::string& s, const std::string& delimiters) -> std::vector<std::string>
	{
		if (s.empty() || delimiters.empty())
			return {};

		std::vector<std::string>	result;

		auto	buffer(s);
		size_t	pos = 0;

		while ((pos = buffer.find_first_of(delimiters)) != std::string::npos)
		{
			auto	subString = buffer.substr(0, pos);
			core::trim(subString);

			if (!subString.empty())
				result.emplace_back(subString);
			buffer.erase(0, pos + 1);
		}

		core::trim(buffer);
		if (!buffer.empty())
			result.emplace_back(buffer);

		return result;
	}


    auto split(std::string_view str, std::string_view delims) -> std::vector<std::string_view>
    {
        std::vector<std::string_view> result;

        while (!str.empty())
        {
            auto pos = str.find_first_of(delims);
            auto token = str.substr(0, pos);

            // trim leading
            auto start = token.find_first_not_of(" \t\r\n");
            if (start != std::string_view::npos)
                token.remove_prefix(start);

            // trim trailing
            auto end = token.find_last_not_of(" \t\r\n");
            if (end != std::string_view::npos)
                token.remove_suffix(token.size() - end - 1);

            if (!token.empty())
                result.emplace_back(token);

            if (pos == std::string_view::npos)
                break;

            str.remove_prefix(pos + 1);
        }

        return result;
    }

    auto get_token(const std::string& s) -> std::queue<std::string>
	{
		static constexpr std::string_view delimiters = "()";			//	delimiters
		static constexpr std::string_view arithmetic = "+-*/";			//	arithmetic

		if (s.empty())
			return {};

		std::queue<std::string>	result{};
		std::string	factor{};

		auto	factor_emplace = [&]()
		{
			if (!factor.empty())
			{
				result.emplace(factor);
				factor.clear();
			}
		};

		for (char* pSeg = (char*)s.c_str(); *pSeg; ++pSeg)
		{
			if (std::isspace(*pSeg) || std::iscntrl(*pSeg))
				continue;

			if (delimiters.find(*pSeg) != std::string::npos)
			{
				factor_emplace();
				result.emplace(std::string(1, *pSeg));
			}
			else if (arithmetic.find(*pSeg) != std::string::npos)
			{
				factor_emplace();
				//	기호중복
				if (!result.empty() && arithmetic.find(result.back()) != std::string::npos)
					factor.append(pSeg, 1);
				else
					result.emplace(std::string(1, *pSeg));
			}
			else if (std::isalnum(*pSeg) || *pSeg == '.') //	알파벳 + 숫자 + 소숫점
			{
				factor.append(pSeg, 1);
			}
		}

		factor_emplace();
		return result;
	}

	bool contains_special_characters(const std::string& s)
	{
		const std::string delimiters = "!@#$%^&*()_+-=[]{}|;:,.<>? \t\n\r\f\v";
		return s.find_first_of(delimiters) != std::string::npos;
	}

	void erasespace(std::string& s)
	{
		if (!s.empty())
			s.erase(remove_if(s.begin(), s.end(), [](char c) { return isspace(c); }), s.end());
	}

	void erasecntrl(std::string& s)
	{
		if (!s.empty())
			s.erase(remove_if(s.begin(), s.end(), [](char c) { return iscntrl(c); }), s.end());
	}

    auto erasedecimal(const std::string& s) -> std::string
    {
        if (size_t pos = s.find_first_of("."); pos != std::string::npos)
            return s.substr(0, pos);
        return s;
    }

	void shrink_to_fit(std::string& s)
	{
		//	for Database std::string
		if (!s.empty())
		{
			auto	length = ::strlen(s.c_str());
			s.resize(length);
		}
	}

	auto replace(std::string s, const std::unordered_map<std::string, std::string>& vars) -> std::string
	{
        for (const auto& [token, value] : vars) 
        {
            size_t pos = 0;
            while ((pos = s.find(token, pos)) != std::string::npos) 
            {
                s.replace(pos, token.size(), value); 
                pos += value.size();
            }
        }
        return s;
	}

	auto ltrim(std::string& s, const std::string& delimiters /*= " \t\n\r\f\v"*/) -> std::string&
	{
		s.erase(0, s.find_first_not_of(delimiters));
		return s;
	}

	auto rtrim(std::string& s, const std::string& delimiters /*= " \t\n\r\f\v"*/) -> std::string&
	{
		s.erase(s.find_last_not_of(delimiters) + 1);
		return s;
	}

	auto trim(std::string& s, const std::string& delimiters /*= " \t\n\r\f\v"*/) -> std::string&
	{
		return core::ltrim(core::rtrim(s, delimiters), delimiters);
	}


	std::string MakeUpper(const std::string& s)
	{
		std::string result(s);
		std::transform(result.begin(), result.end(), result.begin(), [](unsigned char c)
			{
				return std::toupper(c);
			});
		return result;
	}

	std::string MakeUpper(const std::string_view& s)
	{
		std::string result{};
		result.reserve(s.size());

		std::transform(s.begin(), s.end(), result.begin(), 
			[](unsigned char c)
			{
				return std::toupper(c);
			});
		return result;
	}

	std::string MakeLower(const std::string& s)
	{
		std::string result(s);
		std::transform(result.begin(), result.end(), result.begin(), [](unsigned char c)
			{
				return std::tolower(c);
			});
		return result;
	}

	std::string MakeCapitalize(const std::string& s)
	{
		if (s.empty())
			return {};

		std::string	result = core::MakeLower(s);
		result[0] = std::toupper(result[0]);
		return result;
	}



	bool is_integer(const std::string& s) noexcept
	{
		if (s.empty())
			return false;
		return std::regex_match(s, std::regex("^[-+]?\\d+$"));
	}

	bool is_floating_point(const std::string& s) noexcept
	{
		if (s.empty())
			return false;

		// 부동소수점 패턴들:
        // 1. 정수.소수 형태: 123.456, -123.456, +123.456
        // 2. .소수 형태: .456, -.456, +.456  
        // 3. 정수. 형태: 123., -123., +123.
        // 4. 과학적 표기법: 1.23e10, 1.23E-5, 123e5
        // 5. f 접미사: 123.456f, 123f
        return std::regex_match(s, std::regex(
            "^[-+]?"                       // 선택적 부호
            "("
            "\\d+\\.\\d*"                  // 정수.소수 (123.456, 123.)
            "|\\d*\\.\\d+"                 // .소수 (.456, 0.456)
            "|\\d+"                        // 정수만 (과학적 표기법용)
            ")"
            "([eE][-+]?\\d+)?"             // 선택적 지수 (e10, E-5)
            "f?$"                          // 선택적 f 접미사
        ));
	}


	bool is_boolean(const std::string& s) noexcept
	{
		if (s.empty())
			return false;

		std::string lower_s = s;
		std::transform(lower_s.begin(), lower_s.end(), lower_s.begin(), ::tolower);

		return lower_s == "true" || lower_s == "false" || lower_s == "1" || lower_s == "0";
	}

	bool is_arithmetic(const std::string& s) noexcept
	{
		return core::is_integer(s) || core::is_floating_point(s) || is_boolean(s);
	}

	bool is_percentage(const std::string& s) noexcept
	{
		if (s.empty() || s.back() != '%')
			return false;

		std::string number_part = s.substr(0, s.length() - 1);
		return is_arithmetic(number_part);
	}
	bool is_textual(const char* rdbuf, size_t size)
	{
		if (!rdbuf || size <= 0)
			return false;

		char* pSeg = (char*)rdbuf;
		for (size_t n = 0; n < size; ++n, ++pSeg)
		{
			if (!std::isprint(*pSeg) && !std::isspace(*pSeg))
				return false;
		}
		return true;
	}

	bool is_binary(const char* rdbuf, size_t size)
	{
		return !is_textual(rdbuf, size);
	}

	bool is_alphanumeric(const std::string& s)
	{
		for (const auto& c : s)
		{
			if (!isascii(c) || !std::isalnum(c))
				return false;
		}
		return true;
	}

	bool is_comments(const std::string& s)
	{
		static const std::unordered_set<char>	delimiters = { '*', '/', '#', ';' };
		return !s.empty() && delimiters.count(s[0]) > 0;
	}




	std::string to_string(const std::wstring& str)
	{
		if (str.empty())
			return {};

		int	sz = (int)str.length();
		int nd = WideCharToMultiByte(CP_UTF8, 0, &str[0], sz, NULL, 0, NULL, NULL);

		std::string ret(nd, 0);
		int w = WideCharToMultiByte(CP_UTF8, 0, &str[0], sz, &ret[0], nd, NULL, NULL);
		return ret;
	}

	
	std::string utf8_to_ansi(const std::string& utf8_str)
	{
		std::string result;
		std::wstring utf16_str;

		// UTF-8 to UTF-16
		int utf16_len = MultiByteToWideChar(CP_UTF8, 0, utf8_str.c_str(), -1, nullptr, 0);
		if (utf16_len > 0)
		{
			utf16_str.resize(utf16_len);
			MultiByteToWideChar(CP_UTF8, 0, utf8_str.c_str(), -1, &utf16_str[0], utf16_len);

			// UTF-16 to ANSI with special handling
			for (wchar_t wc : utf16_str)
			{
				char mb[8] = { 0 };
				if (WideCharToMultiByte(CP_ACP, 0, &wc, 1, mb, sizeof(mb), nullptr, nullptr) > 0)
				{
					result += mb;
				}
				else
				{
				
					char hex[16];
					sprintf_s(hex, "<U+%04X>", (unsigned int)wc);
					result += hex;
				}
			}
		}
		return result;
	}


	std::wstring to_wstring(const char* rdbuf, size_t length)
	{
		if (length == 0)
			return {};

		int sz = (int)length;
		int nd = MultiByteToWideChar(CP_UTF8, 0, &rdbuf[0], sz, NULL, 0);
		std::wstring ret(nd, 0);
		int w = MultiByteToWideChar(CP_UTF8, 0, &rdbuf[0], sz, &ret[0], nd);
		return ret;
	}

	std::wstring to_wstring(const std::string& s)
	{
		return to_wstring(s.c_str(), s.length());
	}

	// MurmurHash3 implementation
	UInt64 to_hash(const std::string& s)
	{
		const uint64_t m = 0xc6a4a7935bd1e995;
		const int r = 47;
		uint64_t h = 0x8445d61a4e774912 ^ (s.length() * m);

		const uint64_t* data = reinterpret_cast<const uint64_t*>(s.data());
		const uint64_t* end = data + (s.length() / 8);

		while (data != end) {
			uint64_t k = *data++;
			k *= m;
			k ^= k >> r;
			k *= m;

			h ^= k;
			h *= m;
		}

		const unsigned char* remainder = reinterpret_cast<const unsigned char*>(end);
		switch (s.length() & 7) {
		case 7: h ^= static_cast<uint64_t>(remainder[6]) << 48;
		case 6: h ^= static_cast<uint64_t>(remainder[5]) << 40;
		case 5: h ^= static_cast<uint64_t>(remainder[4]) << 32;
		case 4: h ^= static_cast<uint64_t>(remainder[3]) << 24;
		case 3: h ^= static_cast<uint64_t>(remainder[2]) << 16;
		case 2: h ^= static_cast<uint64_t>(remainder[1]) << 8;
		case 1: h ^= static_cast<uint64_t>(remainder[0]);
			h *= m;
		}

		h ^= h >> r;
		h *= m;
		h ^= h >> r;

		return h;
	}

};