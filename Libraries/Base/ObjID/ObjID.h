#pragma once

namespace core
{
	struct ObjID : public core::ContentID
	{
		UInt64	m_DatabaseID{};

	public:
		ObjID() = default;
		ObjID(const decltype(m_ContentID)& initContentID, const decltype(m_DatabaseID)& initDatabaseID) : core::ContentID(initContentID), m_DatabaseID(initDatabaseID) {}
		template <typename _Ty> requires(std::is_enum_v<_Ty>)
		ObjID(const _Ty& initCategory, const decltype(m_DatabaseID)& initDatabaseID)
		{
			SetCategory<_Ty>(initCategory);
			SetDatabaseID(initDatabaseID);
		}
		ObjID(const core::ObjID& initObjID) : core::ContentID(initObjID.m_ContentID), m_DatabaseID(initObjID.m_DatabaseID) {}

		//
		auto	GetDatabaseID() const { return m_DatabaseID; }
		auto	SetDatabaseID(const decltype(m_DatabaseID)& o) { m_DatabaseID = o; }

		auto&	GetObjID() { return *this; }
		template <typename _Ty> requires(std::is_enum_v<_Ty>)
		auto	SetObjID(const _Ty& initCategory, const UInt32& KIND = 0, const UInt64& uDatabaseID = 0)
		{
			SetContentID<_Ty>(initCategory, KIND);
			SetDatabaseID(uDatabaseID);
		}
		auto SetObjID(const ContentID& clsContentID, const UInt64& uDatabaseID)
		{
			SetContentID(clsContentID.GetContentID());
			SetDatabaseID(uDatabaseID);
		}
		auto SetObjID(const core::ObjID& o)
		{
			SetContentID(o.GetContentID());
			SetDatabaseID(o.GetDatabaseID());
		}

		ObjID& operator=(const core::ObjID& o)
		{
			SetObjID(o);
			return *this;
		}
		operator bool()
		{
			return !(*this == core::ObjID::npos);
			//return (m_ContentID != 0);
		}
		bool operator !() const
		{
			return (*this == core::ObjID::npos);
			//return (m_ContentID == 0);
		}
		bool operator==(const core::ObjID& o) const
		{
			return (m_ContentID == o.m_ContentID) && (m_DatabaseID == o.m_DatabaseID);
		}
		bool operator!=(const core::ObjID& o) const
		{
			return !(*this == o);
			//return (m_ContentID != o.m_ContentID) || (m_DatabaseID != o.m_DatabaseID);
		}
		//
		static	core::ObjID	npos;	//	default (0,0)
	};
};
__declspec(selectany) core::ObjID	core::ObjID::npos;

namespace std
{
	template <>
	struct hash<core::ObjID>
	{
		size_t operator()(const core::ObjID& v) const
		{
			size_t	seed = 0;
			core::hash_combine(seed, v.GetContentID());
			core::hash_combine(seed, v.GetDatabaseID());
			return seed;
		}
	};
};
