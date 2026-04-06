#include "Base.h"

namespace core
{
	enum : UInt64
	{
		DIGIT_HIGH	= 1'000'000'000'000'000LL,	//	15 digit (TIME + Serial)
		DIGIT_LOW	= 100'000LL,				//	 5 digit
	};

	UInt64	MakeDatabaseID(const UInt32& nServID)
	{
		static	std::pair<time_t, UInt32>	pairs_{};	//	{ NOWTIME, serial }

		if (auto NOWTIME = ASE_SERVER_SEC; NOWTIME != pairs_.first)
			pairs_ = { NOWTIME, 0 };

		//	UInt64 is a 20-digit number (only 19 digits are valid).
		//	ServerID :  4 digit
		//	ServerSec : 10 digit
		//	Serial :  5 digit

		return static_cast<UInt64>((nServID % 10'000) * DIGIT_HIGH) + ((pairs_.first % 10'000'000'000) * DIGIT_LOW) + (pairs_.second++ % 100'000);
	}

	UInt32 GetServerID(const UInt64& uDatabaseID)
	{
		return static_cast<UInt32>(uDatabaseID / DIGIT_HIGH);
	}

	time_t GetServerTime(const UInt64& uDatabaseID)
	{
		return static_cast<time_t>((uDatabaseID % DIGIT_HIGH) / DIGIT_LOW);
	}

}

