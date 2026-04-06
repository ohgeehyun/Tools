#include "Base.h"

namespace core
{

	SheetConst::SheetConst()
	{
		sheettype_ = EnumSheetType::Const;
	}

	bool SheetConst::Insert(const std::vector<std::string>& cells)
	{
		std::lock_guard<std::recursive_mutex>	lock(lock_);

		//	¿À·ù:
		if (cells.size() >= 3)
		{
			core::ValueType	newValue;

			newValue.type_string(cells.at(0));		//	type
			newValue.name(cells.at(1));				//	name
			newValue.value(cells.at(2));			//	value

			fields_.emplace_back(newValue);
		}
		return false;
	}

};