#pragma once

namespace core
{
	struct ObjID64 : public ContentID
	{
		Int32	operator_	= 0;
		std::variant<std::monostate, bool, Int64, double, std::vector<double>, std::vector<ContentID>>	vvalue;

	public:
		ObjID64() = default;
		ObjID64(const ObjID& o) : ContentID(o.GetContentID())
		{
			vvalue = static_cast<Int64>(o.GetDatabaseID());
		}
		auto	value_index() const { return vvalue.index(); }

		auto	GetOperator() const { return operator_; }
		template <typename _Ty> requires(std::is_enum_v<_Ty>)
		auto	GetOperator() const { return static_cast<_Ty>(operator_); }
		template <typename _Ty>
		auto	SetOperator(const _Ty& o) { return (operator_ = static_cast<decltype(operator_)>(o)); }

		template <typename _Ty>
		ObjID64& operator=(const _Ty& o)
		{
			SetValue<_Ty>(o);
			return *this;
		}

		template <typename _Ty = Int64> requires(std::is_arithmetic_v<_Ty> || std::is_enum_v<_Ty>)
		_Ty GetValue() const
		{
			switch (vvalue.index())
			{
			case 1: if (auto e = std::get_if<bool>(&vvalue))	return static_cast<_Ty>(*e);	break;
			case 2:	if (auto e = std::get_if<Int64>(&vvalue))	return static_cast<_Ty>(*e);	break;
			case 3:	if (auto e = std::get_if<double>(&vvalue))	return static_cast<_Ty>(*e);	break;
			}
			return static_cast<_Ty>(0);
		}

		template <typename _Ty = Int64> requires(std::is_arithmetic_v<_Ty>)
		auto SetValue(const _Ty& value)
		{
			if constexpr (std::is_same_v<_Ty, bool>)
				return (vvalue = value);
			else if constexpr (std::is_floating_point_v<_Ty>)
				return (vvalue = static_cast<double>(value));
			else
				return (vvalue = static_cast<Int64>(value));
		}
		template <typename _Ty> requires(std::is_same_v<_Ty, std::vector<double>> || std::is_same_v<_Ty, std::vector<core::ContentID>>)
		auto SetValue(const _Ty& value)
		{
			return (vvalue = value);
		}
		template <typename _Ty = Int64> requires(std::is_arithmetic_v<_Ty>)
		_Ty AddValue(const _Ty& value)
		{
			if (auto e = std::get_if<Int64>(&vvalue))
			{
				Int64	base = *e + static_cast<Int64>(value);
				vvalue = base;
				return static_cast<_Ty>(base);
			}
			if (auto e = std::get_if<double>(&vvalue))
			{
				double	base = *e + static_cast<double>(value);
				vvalue = base;
				return static_cast<_Ty>(base);
			}
			return static_cast<_Ty>(0);
		}

		template <typename _Ty>
		std::vector<_Ty> GetVector() const
		{
			if constexpr (std::is_floating_point_v<_Ty>)
			{
				if (auto e = std::get_if<std::vector<double>>(&vvalue))
					return *e;
			}
			else if constexpr (std::is_same_v<_Ty, core::ContentID>)
			{
				if (auto e = std::get_if<std::vector<core::ContentID>>(&vvalue))
					return *e;
			}
			return {};
		}
		static	ObjID64		npos;
	};

	struct Properties : public std::unordered_multimap<UInt64, core::ObjID64>
	{
	public:
		typedef std::shared_ptr<Properties>	SharedPtr;
		typedef std::weak_ptr<Properties>	WeakPtr;

		~Properties() { this->clear(); }

		template <typename _Ty> requires(std::is_enum_v<_Ty>)
		void Insert(const _Ty& effect) { this->emplace(core::ContentID(effect), core::ObjID64::npos); }
		void Insert(const core::ObjID64& e) { this->emplace(e.GetContentID(), e); }
		void Insert(const Properties& s) { for (auto& [first, second]: s) emplace(first, second); }

		core::ObjID64* Seek(const core::ContentID& effect)
		{
			if (auto iterS = this->find(effect); iterS != this->end())
				return &(*iterS).second;
			return nullptr;
		}
		auto CollectDerivedStats(const std::vector<core::ContentID>& effects)
		{
			core::Properties	result;
			for (const auto& e : effects)
			{
				for (const auto& [first, second] : core::for_range(*this, e))
					result.emplace(first, second);
			}
			return result;
		}

		Properties& operator=(const core::Properties& s);
		Properties& operator+=(const core::Properties& s);
		Properties& operator-=(const core::Properties& s);
		Properties& operator+=(const Int64& v);
		Properties& operator-=(const Int64& v);
		Properties& operator*=(const Int64& times);

		static Properties	npos;
	};
};

__declspec(selectany) core::ObjID64		core::ObjID64::npos;
__declspec(selectany) core::Properties	core::Properties::npos;