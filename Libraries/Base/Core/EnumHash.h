#pragma once

namespace core
{
	template <typename _Ty> requires(std::is_enum_v<_Ty>)
	struct EnumHasher
	{
		size_t operator()(const _Ty& value) const noexcept
		{
			return static_cast<std::size_t>(value);
		}
	};

	//	»ç¿ë¿¹
	//	std::unordered_map<EnumType, Value, core::EnumHasher<EnumType>>	repository_;

	template <typename _Ty>
	void hash_combine(size_t& seed, const _Ty& v)
	{
		std::hash<_Ty> hasher;
		seed ^= hasher(v) + 0x9e3779b9 + (seed << 6) + (seed >> 2);
	}
};

namespace std
{
	//	std::pair
	template<typename T1, typename T2>
	struct hash<std::pair<T1, T2>>
	{
		std::size_t operator()(const std::pair<T1, T2>& v) const noexcept
		{
			std::size_t seed = 0;
			if constexpr (std::is_enum_v<T1>)
				core::hash_combine(seed, static_cast<int>(v.first));
			else
				core::hash_combine(seed, v.first);

			if constexpr (std::is_enum_v<T2>)
				core::hash_combine(seed, static_cast<int>(v.second));
			else
				core::hash_combine(seed, v.second);

			return seed;
		}
	};

	//	UInt128
	template <>
	struct hash<UInt128>
	{
		size_t operator()(const UInt128& s) const noexcept
		{
			size_t	res = 17;
			res = (res * 31) + hash<UInt64>()(s.first);
			res = (res * 31) + hash<UInt64>()(s.second);
			return res;
		}
	};
}

/*
namespace std
{
	template <>
	struct hash<core::ObjID>
	{
		size_t operator()(const core::ObjID& value) const
		{
			size_t	res = 17;

			res = (res * 31) + hash<UInt64>()(value.m_ContentID);
			res = (res * 31) + hash<UInt64>()(value.m_DatabaseID);
			return res;
		}
	};

	namespace
	{
		// Code from boost
		// Reciprocal of the golden ratio helps spread entropy
		//     and handles duplicates.
		// See Mike Seymour in magic-numbers-in-boosthash-combine:
		//     http://stackoverflow.com/questions/4948780

		template <class T>
		inline void hash_combine(std::size_t& seed, T const& v)
		{
			seed ^= std::hash<T>()(v) + 0x9e3779b9 + (seed << 6) + (seed >> 2);
		}

		// Recursive template code derived from Matthieu M.
		template <class Tuple, size_t Index = std::tuple_size<Tuple>::value - 1>
		struct HashValueImpl
		{
			static void apply(size_t& seed, Tuple const& tuple)
			{
				HashValueImpl<Tuple, Index - 1>::apply(seed, tuple);
				hash_combine(seed, std::get<Index>(tuple));
			}
		};

		template <class Tuple>
		struct HashValueImpl<Tuple, 0>
		{
			static void apply(size_t& seed, Tuple const& tuple)
			{
				hash_combine(seed, std::get<0>(tuple));
			}
		};
	}

	template <typename ... TT>
	struct hash<std::tuple<TT...>>
	{
		size_t
			operator()(std::tuple<TT...> const& tt) const
		{
			size_t seed = 0;
			HashValueImpl<std::tuple<TT...> >::apply(seed, tt);
			return seed;
		}
	};
}
*/