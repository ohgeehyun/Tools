#pragma once

namespace core
{
	template <typename Iterator>
	struct range_adapter
	{
		std::pair<Iterator, Iterator>	repository_;
		range_adapter(const std::pair<Iterator, Iterator>& p) : repository_(p) {}

		Iterator	begin() const { return repository_.first; }
		Iterator	end() const { return repository_.second; }
		bool		empty() const { return repository_.first == repository_.second; }
	};

	template <typename Iterator>
	range_adapter<Iterator> for_range(const std::pair<Iterator, Iterator>& p)
	{
		return range_adapter<Iterator>(p);
	}

	template <typename _Container, typename _Key>
	auto for_range(_Container& repo, const _Key& Key)
	{
		return core::for_range(repo.equal_range(Key));
	}
};
