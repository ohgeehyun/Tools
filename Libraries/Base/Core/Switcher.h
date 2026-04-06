#pragma once

namespace core
{
	template <typename _Kty, typename _Ret = void>
	class Switcher
	{
		std::unordered_map<_Kty, std::function<_Ret()>>	repository_;
		std::function<_Ret()>	defaultCallback_{};
		_Kty	defaultKey_{};
		std::recursive_mutex	lock_;

	public:
		using Allocator = std::unordered_map<_Kty, std::function<_Ret()>>;
		using Callback = Allocator::mapped_type;
		std::once_flag	onceflags_;

		Switcher() = default;
		Switcher(const _Kty& Key) : defaultKey_(Key) {}
		~Switcher()
		{
			std::lock_guard<std::recursive_mutex>	lock(lock_);
			this->Execute(defaultKey_);

			decltype(repository_)().swap(repository_);
		}

		Switcher& Case(const _Kty& Key, Callback lpfnRemoteCallback)
		{
			std::lock_guard<std::recursive_mutex>	lock(lock_);

			repository_.try_emplace(Key, lpfnRemoteCallback);
			return *this;
		}
		Switcher& Default(Callback lpfnRemoteCallback)
		{
			std::lock_guard<std::recursive_mutex>	lock(lock_);
			defaultCallback_ = lpfnRemoteCallback;
			return *this;
		}

		_Ret Execute(const _Kty& Key)
		{
			std::lock_guard<std::recursive_mutex>	lock(lock_);

			if (auto iterS = repository_.find(Key); iterS != repository_.end())
				return static_cast<_Ret>((*iterS).second());

			if (defaultCallback_)
				return static_cast<_Ret>(defaultCallback_());

			return static_cast<_Ret>(0);
		}
	};
}
