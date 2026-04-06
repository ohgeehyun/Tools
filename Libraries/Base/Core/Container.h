#pragma once

namespace core
{
	template <typename _Kty, typename _Ty, typename _Hasher = std::hash<_Kty>>
	class Container
	{
	protected:
		std::unordered_map<_Kty, _Ty, _Hasher>	repository_{};
		std::recursive_mutex	lock_;

	public:
		using Allocator = std::unordered_map<_Kty, _Ty, _Hasher>;
		using Parent = Container<_Kty, _Ty, _Hasher>;
		using value_type = Allocator::value_type;
		//
		virtual ~Container()
		{
			SetEmpty();
		}
		auto	GetRepository() -> decltype(repository_)& { return repository_; }
		auto	GetRepository() const -> decltype(repository_)& { return repository_; }
		
		virtual bool Insert(const _Kty& key, _Ty value)
		{
			std::lock_guard<std::recursive_mutex>	lock(lock_);

			if (!value || repository_.contains(key))
				return false;

			return repository_.try_emplace(key, value).second;
		}

		virtual void Delete(const _Kty& key)
		{
			std::lock_guard<std::recursive_mutex>	lock(lock_);

			if (auto iterS = repository_.find(key); iterS != repository_.end())
				repository_.erase(iterS);
		}

		_Ty Seek(const _Kty& key)
		{
			std::lock_guard<std::recursive_mutex>	lock(lock_);

			if (auto iterS = repository_.find(key); iterS != repository_.end())
				return (*iterS).second;
			return {};
		}

		auto size()  { std::lock_guard<std::recursive_mutex> lock(lock_); return repository_.size(); }
		auto empty() { std::lock_guard<std::recursive_mutex> lock(lock_); return repository_.empty(); }
		auto begin() { return repository_.begin(); }
		auto end() { return repository_.end(); }
		auto contains(const _Kty& key) { std::lock_guard<std::recursive_mutex> lock(lock_); return repository_.contains(key); }

		void SetEmpty()
		{
			std::lock_guard<std::recursive_mutex>	lock(lock_);
			decltype(repository_)().swap(repository_);
		}

		std::vector<_Ty> CollectGameObjects()
		{
			std::lock_guard<std::recursive_mutex> lock(lock_);

			if (repository_.empty())
				return {};

			std::vector<_Ty>	result;
			result.reserve(repository_.size());

			std::transform(repository_.begin(), repository_.end(), std::back_inserter(result),
				[](const auto& pair) { return pair.second; });
			return result;
		}
	};
};
