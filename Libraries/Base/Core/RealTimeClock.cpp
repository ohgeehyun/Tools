#include "Base.h"

namespace core
{
	void RealTimeClock::OnClock()
	{
		auto MILLISECONDS = duration_cast<milliseconds>(default_clock::now().time_since_epoch()).count();

		////////////////////////////////////////////////////////////////////////////
		//	local time
		////////////////////////////////////////////////////////////////////////////
		lldiv_t	dv = std::lldiv(MILLISECONDS, MSEC_ONE_SECOND);

		// Only time change: memory_order_relaxed
		ASE_LOCAL_SEC.store(dv.quot, std::memory_order_relaxed);
		ASE_LOCAL_MSEC.store(MILLISECONDS, std::memory_order_relaxed);

		////////////////////////////////////////////////////////////////////////////
		//	utc time
		////////////////////////////////////////////////////////////////////////////
		//::gmtime_s(&ASE_UTC_TM, (time_t*)&dv.quot);

		//ASE_UTC_SEC = ::_mktime64((std::tm*)&ASE_UTC_TM);
		//ASE_UTC_MSEC = (ASE_UTC_SEC * MSEC_ONE_SECOND) + dv.rem;
	}

	std::tm localtime_s()
	{
		auto	NOWTIME = ASE_SERVER_SEC;
		std::tm	ts{};

		::localtime_s(&ts, &NOWTIME);
		return ts;
	}

	std::tm utctime_s()
	{
		auto	NOWTIME = ASE_SERVER_SEC;
		std::tm	ts{};

		::gmtime_s(&ts, &NOWTIME);
		return ts;
	}
	

	std::tm to_tm(const std::string& s)
	{
		const std::regex fullPattern("(\\d{4})-(\\d{2})-(\\d{2})\\s+(\\d{2}):(\\d{2})(?::(\\d{2}))?");
		const std::regex timeOnlyPattern("(\\d{2}):(\\d{2})(?::(\\d{2}))?");

		std::smatch matches{};
		std::tm	ts{};

		if (std::regex_match(s, matches, fullPattern)) {
			// When both date and time are available
			ts.tm_year = std::stoi(matches[1]) - 1900;
			ts.tm_mon = std::stoi(matches[2]) - 1;
			ts.tm_mday = std::stoi(matches[3]);
			ts.tm_hour = std::stoi(matches[4]);
			ts.tm_min = std::stoi(matches[5]);
			ts.tm_sec = matches[6].matched ? std::stoi(matches[6]) : 0;
		}

		else if (std::regex_match(s, matches, timeOnlyPattern))
		{
			//ts = core::localtime_s();
			ts.tm_hour = std::stoi(matches[1]);
			ts.tm_min = std::stoi(matches[2]);
			ts.tm_sec = matches[3].matched ? std::stoi(matches[3]) : 0;
		}
		return ts;
	}

	std::string to_string(const std::tm& tm)
	{
		return fmt::format("{}-{:02}-{:02} {:02d}:{:02}:{:02}", tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday, tm.tm_hour, tm.tm_min, tm.tm_sec);
	}

	std::string to_filename(const std::tm& tm)
	{
		return fmt::format("{}-{:02}-{:02} {:02d}h{:02}m{:02}s", tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday, tm.tm_hour, tm.tm_min, tm.tm_sec);
	}

	time_t to_time_t(int hour, int minute)
	{
		std::tm	ts = localtime_s();
		ts.tm_hour = hour;
		ts.tm_min = minute;
		ts.tm_sec = 0;

		return std::mktime(&ts);
	}

	auto AdjustHour(const std::tm& currentTime, int hour, int minute) -> std::pair<std::tm, time_t>
	{
		std::tm ts;
		std::memcpy(&ts, &currentTime, sizeof(std::tm));

		ts.tm_hour	= hour;
		ts.tm_min	= minute;
		ts.tm_sec	= 0;
		ts.tm_isdst = -1;		//    Automatic calculation of daylight saving time

		//	std::mktime Normalized
		time_t	normalized_timestamp = std::mktime(&ts);

		//    Reconvert to structure
		::localtime_s(&ts, &normalized_timestamp);

		return { ts, normalized_timestamp };
	}



	std::tm AdjustDayOfWeek(const std::tm& currentTime, const EnumDayOfWeek& eDayOfWeek)
	{
		//    Day information not required
		if (eDayOfWeek == EnumDayOfWeek::EveryDay)
			return currentTime;

		std::tm ts;
		std::memcpy(&ts, &currentTime, sizeof(std::tm));

		int	iDayOfWeek = core::EnumToInt(eDayOfWeek);

		//    Check current day of the week and target day of the week
		if (ts.tm_wday != iDayOfWeek)
		{
			ts.tm_mday += (iDayOfWeek - ts.tm_wday + 7) % 7;;
			ts.tm_isdst = -1;

			//	std::mktime Normalized
			time_t	normalized_timestamp = std::mktime(&ts);

			//    Reconvert to structure
			::localtime_s(&ts, &normalized_timestamp);
		}
		return ts;
	}

	EnumDayOfWeek GetDayOfWeek(const std::tm& currentTime)
	{
		return static_cast<EnumDayOfWeek>(currentTime.tm_wday);
	}

	EnumDateTime GetDateTime(const std::string& s)
	{
		static core::Switcher<std::string, EnumDateTime> theSwitcher;
		std::call_once(theSwitcher.onceflags_, []()
			{
				theSwitcher.
					Case("years", []() -> auto { return EnumDateTime::Year; }).
					Case("year", []() -> auto { return EnumDateTime::Year; }).
					Case("months", []() -> auto { return EnumDateTime::Month; }).
					Case("month", []() -> auto { return EnumDateTime::Month; }).
					Case("weeks", []() -> auto { return EnumDateTime::Week; }).
					Case("week", []() -> auto { return EnumDateTime::Week; }).
					Case("days", []() -> auto { return EnumDateTime::Day; }).
					Case("day", []() -> auto { return EnumDateTime::Day; }).
					Case("d", []() -> auto { return EnumDateTime::Day; }).
					Case("hours", []() -> auto { return EnumDateTime::Hour; }).
					Case("hour", []() -> auto { return EnumDateTime::Hour; }).
					Case("h", []() -> auto { return EnumDateTime::Hour; }).
					Case("minutes", []() -> auto { return EnumDateTime::Minute; }).
					Case("minute", []() -> auto { return EnumDateTime::Minute; }).
					Case("m", []() -> auto { return EnumDateTime::Minute; }).
					Case("seconds", []() -> auto { return EnumDateTime::Second; }).
					Case("second", []() -> auto { return EnumDateTime::Second; }).
					Case("s", []() -> auto { return EnumDateTime::Second; }).
					Default([]() -> auto { return EnumDateTime::Second; });
			});
		return theSwitcher.Execute(s);
	}
};

