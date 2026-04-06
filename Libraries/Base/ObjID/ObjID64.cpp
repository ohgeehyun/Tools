#include "Base.h"

core::Properties& core::Properties::operator=(const core::Properties& s)
{
	for (auto& iterS : s)
		this->emplace(iterS);
	return *this;
}

core::Properties& core::Properties::operator+=(const core::Properties& s)
{
	if (s.empty())
		return *this;

	for (const auto& [Key, second] : s)
	{
		if (auto iterS = this->find(Key); iterS != this->end())
		{
			auto& value = (*iterS).second;
			switch (value.value_index())
			{
			case 2:	value.AddValue<Int64>(second.GetValue<Int64>());	break;
			case 3:	value.AddValue<double>(second.GetValue<double>());	break;
			}
		}
		else
		{
			this->Insert(second);
		}
	}
	return *this;
}

core::Properties& core::Properties::operator-=(const core::Properties& s)
{
	if (s.empty())
		return *this;

	for (const auto& [Key, second] : s)
	{
		if (auto iterS = this->find(Key); iterS != this->end())
		{
			auto& value = (*iterS).second;
			switch (value.value_index())
			{
			case 2:	value.AddValue<Int64>(-second.GetValue<Int64>());	break;
			case 3:	value.AddValue<double>(-second.GetValue<double>());	break;
			}
		}
	}
	return *this;
}


core::Properties& core::Properties::operator+=(const Int64& v)
{
	if (v == 0)
		return *this;

	for (auto& [Key, value] : *this)
	{
		switch (value.value_index())
		{
		case 2:	value.AddValue<Int64>(static_cast<Int64>(v));	break;
		case 3:	value.AddValue<double>(static_cast<double>(v));	break;
		}
	}
	return *this;
}

core::Properties& core::Properties::operator-=(const Int64 & v)
{
	*this += (-v);
	return *this;
}

core::Properties& core::Properties::operator*=(const Int64& times)
{
	if (times == 0)
		return *this;

	for (auto& [Key, value] : *this)
	{
		switch (value.value_index())
		{
		case 2:	if (auto v = value.GetValue<Int64>())	value.SetValue<Int64>(v * times);	break;
		case 3:	if (auto v = value.GetValue<double>())	value.SetValue<double>(v * times);	break;
		}
	}
	return *this;
}
