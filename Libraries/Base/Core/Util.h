#pragma once

namespace core
{
	template <typename _Ty>	concept is_associative_container = requires
	{ 
		typename _Ty::key_type;
		typename _Ty::mapped_type;
		requires std::same_as<typename _Ty::iterator, decltype(std::declval<_Ty>().begin())>;
		requires std::same_as<typename _Ty::iterator, decltype(std::declval<_Ty>().end())>;
		{ std::declval<_Ty>().insert(typename _Ty::value_type{}) } -> std::same_as<std::pair<typename _Ty::iterator, bool>>;
	};
	template <typename _Ty> concept is_sequence_container = !is_associative_container<_Ty>;

	template <is_associative_container T, is_associative_container U>
	void append(T& dst, const U& src)
	{
		dst.insert(src.begin(), src.end());
	}

	template <is_sequence_container T, is_sequence_container U>
	void append(T& dst, const U& src)
	{
		dst.insert(dst.end(), src.begin(), src.end());
	}

	template <is_sequence_container _Ty>
	void rotate(_Ty& repo, size_t offset)
	{
		if (repo.empty())
			return;

		offset %= repo.size();
		std::rotate(repo.begin(), repo.begin() + offset, repo.end());
	}

	template <typename _Ret, typename ..._Valty>
	_Ret concat(const _Ret& base, const _Valty... _Val)
	{
		_Ret result = std::move(base);
		(result.insert(result.end(), _Val.begin(), _Val.end()), ...);
		return result;
	}

	template <typename _Ty> requires(std::is_arithmetic_v<_Ty>)
	_Ty clamp(const _Ty& val, const _Ty& min, const _Ty& max)
	{
		return std::max(min, std::min(max, val));
	}

	template <typename _Kty, typename _Ty>
	std::vector<_Kty> to_vector_keys(const std::unordered_map<_Kty, _Ty>& repo)
	{
		if (repo.empty())
			return {};

		std::vector<_Kty>	result;
		result.reserve(repo.size());

		std::transform(repo.begin(), repo.end(), std::back_inserter(result),
			[](const auto& pair) { return pair.first; });
		return result;
	}

	template <typename _Kty, typename _Ty>
	std::vector<_Ty> to_vector_values(const std::unordered_map<_Kty, _Ty>& repo)
	{
		if (repo.empty())
			return {};

		std::vector<_Ty>	result;
		result.reserve(repo.size());

		std::transform(repo.begin(), repo.end(), std::back_inserter(result),
			[](const auto& pair) { return pair.second; });
		return result;
	}

	template <typename... _Ty>
	void ErrorMessageBox(fmt::format_string<_Ty...> fmt, _Ty&&... args)
	{
		auto	buffer = vformat(fmt, fmt::make_format_args(args...));
		::MessageBoxA(NULL, buffer.c_str(), "ERROR", MB_OK);
	}

    inline void SuccessMessageBox(const std::string& message)
    {
        ::MessageBoxA(NULL, message.c_str(), "Success", MB_OK | MB_ICONINFORMATION);
    }

    inline void InfoMessageBox(const std::string& message)
    {
        ::MessageBoxA(NULL, message.c_str(), "Information", MB_OK | MB_ICONINFORMATION);
    }

	void	SetThreadName(std::thread::id threadID, const std::string& threadName);
};