#pragma once


namespace core
{
	template <typename _Ty> requires(std::is_enum_v<_Ty>)
	std::string to_string(const _Ty& e)
	{
		return std::string(magic_enum::enum_name<_Ty>(e));
	}

	template <typename _Ret> requires(std::is_enum_v<_Ret>)
	_Ret to_enum(const std::string_view& s)
	{
		if (auto enum_value = magic_enum::enum_cast<_Ret>(s))
			return *enum_value;
		return {};
	}

	template <typename _Ret> requires(std::is_enum_v<_Ret>)
	constexpr auto EnumToInt(const _Ret& e) -> typename std::underlying_type_t<_Ret>
	{
		return static_cast<typename std::underlying_type_t<_Ret>>(e);
	}

	template <typename _Ret> requires(std::is_enum_v<_Ret>)
	_Ret to_combine(const _Ret& _1, const _Ret& _2)
	{
		using underlying = typename std::underlying_type_t<_Ret>;
		return static_cast<_Ret>(static_cast<underlying>(_1) + static_cast<underlying>(_2));
	}

	template <typename _Ty> requires(std::is_enum_v<_Ty>)
	auto enum_values()
	{
		return magic_enum::enum_values<_Ty>();
	}
	template <typename _Ty> requires(std::is_enum_v<_Ty>)
	auto enum_reverse_values()
	{
		auto	result = magic_enum::enum_values<_Ty>();
		std::reverse(result.begin(), result.end());
		return result;
	}




	using magic_enum::customize::enum_range;
};



