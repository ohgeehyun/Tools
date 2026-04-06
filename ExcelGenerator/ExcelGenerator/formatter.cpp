#include "pch.h"
#include "formatter.h"

#include <regex>
#include <string.h>

#include "Console.h"
namespace base
{
	std::tm asDateTime(const std::string& s) noexcept
	{
		try
		{
			if (s.empty())
				return {};

			std::regex  pattern(R"(^(\d{4})-(\d{1,2})-(\d{1,2})(?:\s+(\d{1,2})(?::(\d{1,2})(?::(\d{1,2}))?)?)?$)");
			std::smatch match;

			if (std::regex_match(s, match, pattern))
			{
				std::tm delta{};
				if (match[1].matched) { delta.tm_year = core::to_value<Int32>(match[1].str()) - 1900; }
				if (match[2].matched) { delta.tm_mon = core::to_value<Int32>(match[2].str()) - 1; }
				if (match[3].matched) { delta.tm_mday = core::to_value<Int32>(match[3].str()); }
				if (match[4].matched) { delta.tm_hour = core::to_value<Int32>(match[4].str()); }
				if (match[5].matched) { delta.tm_min = core::to_value<Int32>(match[5].str()); }
				if (match[6].matched) { delta.tm_sec = core::to_value<Int32>(match[6].str()); }

				return delta;
			}
		}
		catch (std::exception& e)
		{
			console::log("{} : {}", __FUNCTION__, e.what());
		}
		catch (...)
		{
			console::log("{} : unknown error", __FUNCTION__);
		}
		return {};
	}


	core::time asTime(const std::string& s) noexcept
	{
		try
		{
			if (s.empty())
				return {};

			std::regex  pattern(R"((\d+)\s*(years?|months?|weeks?|days?|d|hours?|h|minutes?|m|seconds?|s))", std::regex::icase);

			//  소문자 변환
			auto    buffer = s;
			core::MakeLower(buffer);

			std::tm delta{};
			for (std::sregex_iterator iterS(buffer.begin(), buffer.end(), pattern), iterE; iterS != iterE; ++iterS)
			{
				auto    value = core::to_value<Int32>((*iterS)[1].str());

				switch (core::GetDateTime((*iterS)[2].str()))
				{
				case EnumDateTime::Year:    delta.tm_year += value;         break;
				case EnumDateTime::Month:   delta.tm_mon += value;         break;
				case EnumDateTime::Week:    delta.tm_mday += (value * 7);   break;
				case EnumDateTime::Day:     delta.tm_mday += value;         break;
				case EnumDateTime::Hour:    delta.tm_hour += value;         break;
				case EnumDateTime::Minute:  delta.tm_min += value;         break;
				case EnumDateTime::Second:  delta.tm_sec += value;         break;
				}
			}

			core::time  seconds{};
			seconds.value += (delta.tm_sec * SEC_ONE_SECOND);
			seconds.value += (delta.tm_min * SEC_ONE_MINUTES);
			seconds.value += (delta.tm_hour * SEC_ONE_HOUR);
			seconds.value += (delta.tm_mday * SEC_ONE_DAY);
			seconds.value += (delta.tm_mon * SEC_ONE_MONTH);
			seconds.value += (delta.tm_year * SEC_ONE_YEAR);

			return seconds;
		}
		catch (std::exception& e)
		{
			console::log("{} : {}", __FUNCTION__, e.what());
		}
		catch (...)
		{
			console::log("{} : unknown error", __FUNCTION__);
		}
		return {};
	}


	core::TriggerSpec asTriggerSpec(const std::string& s) noexcept
	{
		try
		{
			if (s.empty())
				return {};

			std::regex  pattern(R"(^\s*([0-9]+(?:\.[0-9]+)?f?)\s*(?:(/s))?\s*$)");
			std::smatch match;

			core::TriggerSpec   spec{};
			if (std::regex_match(s, match, pattern))
			{
				spec.magnitude = core::to_value<float>(match[1].str());

				if (match[2].matched)
					spec.instance = false;      //  /s 있음
				else
					spec.instance = true;
				return spec;
			}
		}
		catch (std::exception& e)
		{
			console::log("{} : {}", __FUNCTION__, e.what());
		}
		catch (...)
		{
			console::log("{} : unknown error", __FUNCTION__);
		}
		return {};
	}

	core::MinMax asMinMax(const std::string& s)
	{
		auto toks = core::split(s, "~");

		if (toks.size() > 2)
			return {};

		core::MinMax   result{};
		result.min = core::to_value<float>(toks[0]);

		if (toks.size() == 2)
			result.max = core::to_value<float>(toks[1]);
		else
			result.max = result.min;

		return result;
	}

};

