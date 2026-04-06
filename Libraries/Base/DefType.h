#pragma once

//=============================================================================
// TYPEDEFS
//=============================================================================
//typedef	double			double;
//typedef	float			float;

typedef	  unsigned __int64  UInt64;
typedef     signed __int64  Int64;
typedef		  unsigned int	UInt32;
typedef			signed int  Int32;
typedef unsigned short int  UInt16;
typedef   signed short int  Int16;
typedef       unsigned char UInt8;
typedef       unsigned char BYTE;

using namespace concurrency;

//	for template
namespace core
{
	template <typename _Ty>
	struct is_pointer_char
		: std::integral_constant<bool,
		std::is_same<char const*, typename std::decay<_Ty>::type>::value ||
		std::is_same<char*, typename std::decay<_Ty>::type>::value>
	{};

	template <typename _Ty>
	struct is_pointer_wchar
		: std::integral_constant<bool,
		std::is_same<wchar_t const*, typename std::decay<_Ty>::type>::value ||
		std::is_same<wchar_t*, typename std::decay<_Ty>::type>::value>
	{};

	//	std::string
	template <typename _Ty>
	struct is_string : std::integral_constant<bool, std::is_same_v<std::string, std::decay_t<_Ty>>> {};
	template <typename _Ty>	constexpr bool is_string_v = is_string<_Ty>::value;
	//	std::wstring
	template <typename _Ty>
	struct is_wstring : std::integral_constant<bool, std::is_same_v<std::wstring, std::decay_t<_Ty>>> {};
	template <typename _Ty> constexpr bool is_wstring_v = is_wstring<_Ty>::value;
	//	std::array
	template <class _Ty>
	struct is_std_carray : std::is_array<_Ty> {};

	template <size_t N>
	struct is_std_carray<std::array<char, N>> : std::true_type {};

	template <class _Ty>
	struct is_std_warray : std::is_array<_Ty> {};

	template <size_t N>
	struct is_std_warray<std::array<wchar_t, N>> : std::true_type {};

	//	std::vector
	template <typename _Ty> struct is_vector : std::false_type {};
	template <typename _Ty, typename _Alloc> struct is_vector<std::vector<_Ty, _Alloc>> : std::true_type {};
	template <typename _Ty> constexpr bool is_vector_v = is_vector<_Ty>::value;
	//	std::deque
	template <typename _Ty> struct is_deque : std::false_type {};
	template <typename _Ty, typename _Alloc> struct is_deque<std::deque<_Ty, _Alloc>> : std::true_type {};
	template <typename _Ty> constexpr bool is_deque_v = is_deque<_Ty>::value;
	//	std::unordered_map
	template <typename _Ty> struct is_unordered_map : std::false_type {};
	template <typename _Kty, typename _Ty> struct is_unordered_map<std::unordered_map<_Kty, _Ty>> : std::true_type {};
	template <typename _Ty> constexpr bool is_unordered_map_v = is_unordered_map<_Ty>::value;
	//	std::map
	template <typename _Ty> struct is_map : std::false_type {};
	template <typename _Kty, typename _Ty> struct is_map<std::map<_Kty, _Ty>> : std::true_type {};
	template <typename _Ty> constexpr bool is_map_v = is_map<_Ty>::value;
	//	std::unordered_multimap
	template <typename _Ty>	struct is_unordered_multimap : std::false_type {};
	template <class _Kty, class _Ty> struct is_unordered_multimap<std::unordered_multimap<_Kty, _Ty>> : std::true_type {};
	template <typename _Ty> constexpr bool is_unordered_multimap_v = is_unordered_multimap<_Ty>::value;
	//	std::unordered_set
	template <typename _Ty> struct is_unordered_set : std::false_type {};
	template <typename _Ty> struct is_unordered_set<std::unordered_set<_Ty>> : std::true_type {};
	template <typename _Ty> constexpr bool is_unordered_set_v = is_unordered_set<_Ty>::value;
	//	std::set
	template <typename _Ty> struct is_set : std::false_type {};
	template <typename _Ty> struct is_set<std::set<_Ty>> : std::true_type {};
	template <typename _Ty> constexpr bool is_set_v = is_set<_Ty>::value;
	//	std::shared_ptr
	template <typename _Ty> struct is_shared_ptr : std::false_type {};
	template <typename _Ty> struct is_shared_ptr<std::shared_ptr<_Ty>> : std::true_type {};
	template <typename _Ty> constexpr bool is_shared_ptr_v = is_shared_ptr<_Ty>::value;
	//
	// is_iterable_v
	template <typename _Ty, typename = void> constexpr bool is_iterable_v{};
	template <typename _Ty>
	constexpr bool is_iterable_v<_Ty, std::void_t<
		decltype(std::declval<_Ty>().begin()),
		decltype(std::declval<_Ty>().end())>> = true;

};

