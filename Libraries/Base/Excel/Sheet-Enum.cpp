#include "Base.h"

namespace core
{

	SheetEnum::SheetEnum()
	{
		sheettype_ = EnumSheetType::Enum;
	}

	bool SheetEnum::Insert(const std::vector<std::string>& cells)
	{
		std::lock_guard<std::recursive_mutex>	lock(lock_);

		std::string	key{};
		std::string	value{};

		if (cells.size() >= 1)	key = cells.at(0);
		if (cells.size() >= 2)	value = cells.at(1);

		if (key.empty())
			return false;

		//	NewEnum
		if (value.empty())
		{
			Datum	newDatum;
			newDatum.name = key;
			enums_.emplace_back(newDatum);
			return true;
		}
		else if (!enums_.empty())
		{
			auto& datum = enums_.back();

			ValueType	newValue;
			newValue.name(key);
			newValue.type_string("int");
            newValue.value(core::erasedecimal(value));

			datum.values.emplace_back(newValue);
		}
		return true;
	}

};