#pragma once

namespace core
{
	class SheetConst : public core::XLSXSheet
	{
	public:
		using SharedPtr = std::shared_ptr<SheetConst>;
		using WeakPtr = std::weak_ptr<SheetConst>;

		SheetConst();

		auto GetSharedPtr() { return std::dynamic_pointer_cast<SheetConst>(self()); }

		template <typename _Ty>
		bool GetConstant(const size_t& pos, OUT _Ty& retValue)
		{
			if (pos >= fields_.size())
				return false;

			retValue = core::to_value<_Ty>(fields_.at(pos).value());
			return true;
		}

		virtual	bool Insert(const std::vector<std::string>& cells) override final;
	};
};