#pragma once

struct UInt128
{
	UInt64	first, second;

	////////////////////////////////////////////////////////////////////////
	//	Constructors
	////////////////////////////////////////////////////////////////////////
	UInt128() : first(0), second(0) {}
	UInt128(const UInt128& s) : first(s.first), second(s.second) {}

	template <typename _Ty> requires(std::is_integral_v<_Ty>)
	UInt128(const _Ty& s)
		: first(s), second(0)
	{
		static_assert(std::is_integral_v<_Ty>, "Input argument type must be an integer.");
	}

	template <typename _Ty> requires(std::is_integral_v<_Ty>)
	UInt128(const _Ty& _1, const _Ty& _2)
		: first(_1), second(_2)
	{
		static_assert(std::is_integral_v<_Ty>, "Input argument type must be an integer.");
	}

	////////////////////////////////////////////////////////////////////////
	//	assignment operator
	////////////////////////////////////////////////////////////////////////
	UInt128& operator=(const UInt128& s)
	{
		first = s.first;
		second = s.second;
		return *this;
	}

	template <typename _Ty> requires(std::is_integral_v<_Ty>)
	UInt128 operator=(const _Ty& s)
	{
		first = s;
		second = 0;
		return *this;
	}

	////////////////////////////////////////////////////////////////////////
	//	typecast operator
	////////////////////////////////////////////////////////////////////////
	operator UInt64() const
	{
		return (UInt64)first;
	}

	operator UInt128() const
	{
		return *this;
	}

	////////////////////////////////////////////////////////////////////////
	//	comparison operator
	////////////////////////////////////////////////////////////////////////
	bool operator==(const UInt128& s) const
	{
		return (first == s.first && second == s.second);
	}

	template <typename _Ty> requires(std::is_integral_v<_Ty>)
	bool operator==(const _Ty& s) const
	{
		return ((first == static_cast<UInt64>(s)) && !second);
	}

	bool operator!=(const UInt128& s) const
	{
		return (first != s.first || second != s.second);
	}

	template <typename _Ty> requires(std::is_integral_v<_Ty>)
	bool operator!=(const _Ty& s) const
	{
		return ((first != static_cast<UInt64>(s)) || !second);
	}

	bool operator>(const UInt128& s) const
	{
		return (first == s.first) ? second > s.second : first > s.first;
	}

	bool operator>=(const UInt128& s) const
	{
		return (first == s.first) ? (second >= s.second) : (first >= s.first);
		//return ((*this > s) | (*this == s));
	}

	bool operator<(const UInt128& s) const
	{
		return (first == s.first) ? second < s.second : first < s.first;
	}

	bool operator<=(const UInt128& s) const
	{
		return (first == s.first) ? (second <= s.second) : (first <= s.first);
		//return ((*this < s) | (*this == s));
	}

	std::string to_string()
	{
		return std::to_string(first) + std::to_string(second);
	}
};

