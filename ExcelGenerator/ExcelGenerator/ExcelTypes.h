#pragma once

namespace core
{
	//  기획데이터 로딩용
	struct time
	{
		time_t  value{};
		explicit operator time_t() const { return value; }
	};

	struct TriggerSpec
	{
		bool    instance{};
		float   magnitude{};

		bool has_value() const noexcept { return magnitude != 0; }
		bool is_instance() const noexcept { return instance; }
		explicit operator float() const { return magnitude; }
	};

	struct MinMax
	{
		int   min{};
		int   max{};
	};

}
