#pragma once

namespace core
{
	template <typename _Kty, typename ..._Valty> requires(std::is_enum_v<_Kty> || core::is_string_v<_Kty>)
	class CmdTarget
	{
	public:
		using Callback = std::function<void(_Valty...)>;
		using Allocator = std::unordered_map<_Kty, Callback>;

		Callback Seek(const _Kty& Key)
		{
			if (auto iterS = repository_.find(Key); iterS != repository_.end())
				return (*iterS).second;
			return {};
		}
		template <typename _Ty> requires(std::is_integral_v<_Ty> || core::is_string_v<_Ty>)
		Callback Seek(const _Ty& Key)
		{
			if constexpr (std::is_integral_v<_Ty>)
				return this->Seek(static_cast<_Kty>(Key));
			else if constexpr (core::is_string_v<_Ty>)
				return this->Seek(core::to_enum<_Kty>(Key));

			return {};
		}

		bool Insert(const _Kty& Key, Callback lpfnRemoteCallback)
		{
			return repository_.try_emplace(Key, lpfnRemoteCallback).second;
		}

	private:
		Allocator	repository_;
	};
};