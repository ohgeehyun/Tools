#pragma once

#ifndef CORE_CONTENTID_INCLUDED
#define CORE_CONTENTID_INCLUDED

//	ContentID Digit Definition
//	UInt64 : 18'446'744'073'709'551'615 (20 digit)
//	사용: 19자리까지 사용가능
//
//	UInt32 : 4'294'967'295 (10 digit)
//	사용: 9자리까지 사용가능

namespace core
{
	struct ContentID
	{
	protected:
		union
		{
			struct
			{
				UInt16  m_Category;
				UInt16	m_KIND;
				UInt32  m_Serial;
			};
			UInt64	m_ContentID{};
		};

	public:
		ContentID() = default;
		ContentID(const decltype(m_ContentID)& initContentID) : m_ContentID(initContentID) {}
		template <typename T, typename U>
		ContentID(const T& initCategory, const U& initKind, const decltype(m_Serial)& initSerial)
		{
			SetCategory(initCategory);
			SetKIND(initKind);
			SetSerial(initSerial);
		}
		template <typename _Ty> requires(std::is_enum_v<_Ty>)
			ContentID(const _Ty& initCategory, const decltype(m_Serial)& initSerial)
		{
			SetCategory(initCategory);
			SetSerial(initSerial);
		}
		template <typename _Ty> requires std::is_enum_v<_Ty>
		ContentID(const _Ty& initCategory)
		{
			SetCategory(initCategory);
		}

		auto	GetCategory() const { return m_Category; }
		template <typename _Ty> requires(std::is_enum_v<_Ty>)
			auto	GetCategory() const { return static_cast<_Ty>(m_Category); }

		template <typename _Ty> requires(std::is_enum_v<_Ty> || std::is_arithmetic_v<_Ty>)
			auto	SetCategory(const _Ty& initCategory)
		{
			if constexpr (std::is_enum_v<_Ty>)
				m_Category = core::EnumToInt(initCategory);
			else if constexpr (std::is_arithmetic_v<_Ty>)
				m_Category = static_cast<_Ty>(initCategory);
		}

		auto	GetKIND() const { return m_KIND; }
		template <typename _Ty> requires(std::is_enum_v<_Ty>)
			auto	GetKIND() const { return static_cast<_Ty>(m_KIND); }
		template <typename _Ty> requires(std::is_enum_v<_Ty> || std::is_arithmetic_v<_Ty>)
			auto	SetKIND(const _Ty& initKIND)
		{
			if constexpr (std::is_enum_v<_Ty>)
				m_KIND = core::EnumToInt(initKIND);
			else if constexpr (std::is_arithmetic_v<_Ty>)
				m_KIND = static_cast<_Ty>(initKIND);
		}
		auto	GetSerial() const { return m_Serial; }
		void    SetSerial(const decltype(m_Serial)& o) { m_Serial = o; }

		auto	GetContentID() const { return m_ContentID; }
		void	SetContentID(const decltype(m_ContentID)& initContentID) { m_ContentID = initContentID; }

		template <typename T, typename U>
		auto	SetContentID(const T& initCategory, const U& initKind, const decltype(m_Serial)& initSerial)
		{
			SetCategory(initCategory);
			SetKIND(initKind);
			SetSerial(initSerial);
		}

		//
		operator UInt64() const { return m_ContentID; }
		bool operator==(const core::ContentID& o) const { return (m_ContentID == o.m_ContentID); }
		bool operator!=(const core::ContentID& o) const { return !(*this == o); }
		bool operator <(const core::ContentID& o) const { return (m_ContentID < o.m_ContentID); }   //  for sort
		//
		static	core::ContentID	npos;
	};


	template <typename _Ty>
	UInt64 MakeUInt64(const _Ty& s1, const _Ty& s2)
	{
		return ((UInt64)(s1) << 32) + (UInt64)s2;
	}

	UInt64	MakeDatabaseID(const UInt32& nServID);
	UInt32	GetServerID(const UInt64& uDatabaseID);
	time_t	GetServerTime(const UInt64& uDatabaseID);
}

namespace std
{
	template <>
	struct hash<core::ContentID>
	{
		size_t operator()(const core::ContentID& v) const
		{
			size_t	seed = 0;
			core::hash_combine(seed, v.GetContentID());
			return seed;
		}
	};
};

#endif
