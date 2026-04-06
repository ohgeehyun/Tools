#pragma once

/*
namespace core
{
	class JsonWrapper
	{
		nlohmann::json	repository_{};

	public:
		using value_t	= nlohmann::detail::value_t;
		using json		= nlohmann::json;
		using iterator	= nlohmann::json::iterator;

		JsonWrapper(const value_t& type = value_t::object);
		JsonWrapper(const json& initJson) : repository_(initJson) {};

		//	for vectors
		class ArrayIterator
		{
			iterator	iter_;
		public:
			ArrayIterator(iterator iter) : iter_(iter) {}
			JsonWrapper operator*() const { return JsonWrapper(*iter_); }
			ArrayIterator& operator++() { ++iter_; return *this; }
			bool operator!=(const ArrayIterator& other) const { return iter_ != other.iter_; }
		};

		//	for objects
		class ObjectIterator
		{
			iterator	iter_;
		public:
			ObjectIterator(iterator iter) : iter_(iter) {}
			std::pair<const std::string&, JsonWrapper> operator*() const { return { iter_.key(), JsonWrapper(*iter_) }; }
			ObjectIterator& operator++() { ++iter_; return *this; }
			bool operator!=(const ObjectIterator& other) const { return iter_ != other.iter_; }
		};

		auto asArray() { return core::range_adapter(std::pair{ ArrayIterator(repository_.begin()), ArrayIterator(repository_.end()) });	}
		auto asObject() { return core::range_adapter(std::pair{ ObjectIterator(repository_.begin()), ObjectIterator(repository_.end()) }); }

		auto	GetRepository() -> decltype(repository_)& { return repository_; }
		auto	contains(const std::string& Key) { return repository_.contains(Key); }
		auto	empty() { return repository_.empty(); }
		auto	is_object() { return repository_.is_object(); }
		auto	is_array() { return repository_.is_array(); }
		auto	is_primitive() { return repository_.is_primitive(); }
		auto	is_string() { return repository_.is_string(); }
		auto	to_string() { return repository_.dump(); }

		//	NLOHMANN_DEFINE_TYPE_INTRUSIVE
		template <typename _Ty>	JsonWrapper& operator= (const _Ty& object)	{ repository_ = object; return *this; }
		template <typename _Ty>	JsonWrapper& operator<<(const _Ty& object)	{ repository_ = object; return *this; }
		template <typename _Ty>	JsonWrapper& operator>>(const _Ty& object)	{ object = repository_.get<_Ty>(); return *this; }

		std::optional<JsonWrapper> Seek(const std::string& _Key)
		{
			auto	factors = std::move(core::split(_Key, "."));
			auto*	current = &repository_;

			for (const auto& e : factors)
			{
				if (auto iterS = current->find(e); iterS != current->end())
					current = &(*iterS);
				else
					return std::nullopt;
			}
			return JsonWrapper(*current);
		}

		template <typename _Ret>
		_Ret GetValue()
		{
			if (!repository_.is_primitive())
				return {};

			if (repository_.is_string())
				return core::to_value<_Ret>(repository_.get<std::string>());

			return repository_.get<_Ret>();
		}

		template <typename _Ret>
		_Ret GetValue(const std::string& _Key)
		{
			if (auto optvalue = Seek(_Key))
			{
				auto& e = (*optvalue);
				if constexpr (std::is_same_v<_Ret, JsonWrapper>)
					return e;
				else
					return e.GetValue<_Ret>();
			}
			return {};
		}

		std::string GetValue(const std::string& _Key)
		{
			return this->GetValue<std::string>(_Key);
		}

		template <typename _Ty>
		void SetValue(const std::string& _Key, const _Ty& _Val)
		{
			if constexpr (std::is_same_v<_Ty, JsonWrapper>)
				repository_[_Key] = _Val.repository_;
			else if constexpr (std::is_enum_v<_Ty>)
				repository_[_Key] = core::to_string<_Ty>(_Val);
			else
				repository_[_Key] = _Val;
		}

		//	for value_t::array
		template <typename _Ty>
		void emplace_back(const _Ty& _Val)
		{
			if constexpr (std::is_same_v<_Ty, JsonWrapper>)
				repository_.push_back(_Val.repository_);
			else if constexpr (std::is_enum_v<_Ty>)
				repository_.push_back(core::to_string<_Ty>(_Val));
			else
				repository_.push_back(_Val);
		}


		static JsonWrapper	to_json(const std::string& s);
		static JsonWrapper	ReadFile(const std::string& _FilePath);
		
	};
};
*/