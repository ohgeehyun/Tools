#pragma once
//	Adaptive Server Engine

//	UTC: (Coordinated Universal Time)
//	1970.01.01 00:00:00 -- start
//	2038.01.19 03:14:08 -- expire
//	==========================
//	seconds : 1
//	minutes : 60
//	hours   : 3,600
//	day     : 86,400
//	week    : 604,800
//	year    : 31,536,000
//	30 years: 946,080,000
//	38 years: 1,198,368,000
//	40 years: 1,261,440,000

enum : time_t
{
	SEC_ONE_SECOND		= 1,
	SEC_ONE_MINUTES		= (SEC_ONE_SECOND * 60),
	SEC_ONE_HOUR		= (SEC_ONE_SECOND * 3'600),
	SEC_ONE_DAY			= (SEC_ONE_SECOND * 86'400),
	SEC_ONE_WEEK		= (SEC_ONE_SECOND * 604'800),
    SEC_ONE_MONTH       = (SEC_ONE_SECOND * 2'592'000),         // 30 * 24 * 3600
	SEC_ONE_YEAR		= (SEC_ONE_SECOND * 31'536'000),

	MSEC_ONE_SECOND		= 1'000LL,
	MSEC_ONE_MINUTES	= (MSEC_ONE_SECOND * 60),
	MSEC_ONE_10MINUTES	= (MSEC_ONE_MINUTES * 10),
	MSEC_ONE_HOURS		= (MSEC_ONE_SECOND * 3'600),
	MSEC_ONE_DAY		= (MSEC_ONE_SECOND * 86'400),
	MSEC_ONE_WEEK		= (MSEC_ONE_SECOND * 604'800),
	MSEC_ONE_YEAR		= (MSEC_ONE_SECOND * 31'536'000),
};
//	miliseconds:	1/1'000			(3)
//	microseconds:	1/1'000'000		(6)
//	nanoseconds:	1/1'000'000'000	(9)

enum class EnumDayOfWeek
{
	Sunday		= 0,		//	tm_wday와 일치
	Monday		= 1,
	Tuesday		= 2,
	Wednesday	= 3,
	Thursday	= 4,
	Friday		= 5,
	Saturday	= 6,

	EveryDay	= 10,
};

enum class EnumDateTime
{
	Year,
	Month,
	Week,
	Day,
	Hour,
	Minute,
	Second,
};
namespace core
{
	using default_clock = std::chrono::system_clock;

	using std::chrono::duration_cast;
	using std::chrono::milliseconds;
	using std::chrono::microseconds;
	using std::chrono::seconds;
	using std::chrono::minutes;
	using time_point = default_clock::time_point;

	class RealTimeClock sealed
	{
		RealTimeClock() = delete;
		RealTimeClock(const RealTimeClock&) = delete;					//    Copy constructor
		RealTimeClock& operator=(const RealTimeClock&) = delete;		//    Copy assignment operator

	public:
		static void	OnClock();

		static	std::atomic<time_t>		ASE_LOCAL_SEC;		//	Local_Sec
		static	std::atomic<time_t>		ASE_LOCAL_MSEC;
	};

	std::tm			localtime_s();
	std::tm			utctime_s();
	std::tm			to_tm(const std::string& s);
	std::string		to_string(const std::tm& tm);
	std::string		to_filename(const std::tm& tm);
	time_t			to_time_t(int hour, int minute);

	auto			AdjustHour(const std::tm& currentTime, int hour, int minute) -> std::pair<std::tm, time_t>;
	std::tm			AdjustDayOfWeek(const std::tm& currentTime, const EnumDayOfWeek& eDayOfWeek);
	EnumDayOfWeek	GetDayOfWeek(const std::tm& currentTime);
	EnumDateTime    GetDateTime(const std::string& s);
};

__declspec(selectany) std::atomic<time_t>	core::RealTimeClock::ASE_LOCAL_SEC;
__declspec(selectany) std::atomic<time_t>	core::RealTimeClock::ASE_LOCAL_MSEC;

#define	ASE_SERVER_SEC		core::RealTimeClock::ASE_LOCAL_SEC.load(std::memory_order_relaxed)
#define ASE_SERVER_MSEC		core::RealTimeClock::ASE_LOCAL_MSEC.load(std::memory_order_relaxed)