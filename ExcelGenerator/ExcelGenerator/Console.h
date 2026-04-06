#pragma once
#include <format>
#include <iostream>
#include <utility>  // for std::forward

namespace console
{
	template <typename... _Valty>
	void log(std::format_string<_Valty...> fmt, _Valty&&... args)
	{
		std::cout << std::format(fmt, std::forward<_Valty>(args)...) << '\n';
	}
}