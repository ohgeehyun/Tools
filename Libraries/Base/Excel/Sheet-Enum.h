#pragma once

namespace core
{
	class SheetEnum : public core::XLSXSheet
	{
	public:
		struct Datum
		{
			std::string				name{};
			std::vector<ValueType>	values{};

			auto	GetName() { return name; }
			auto	GetFields() const { return values; }
		};

		std::vector<Datum>	enums_{};

	public:
		using SharedPtr = std::shared_ptr<SheetEnum>;
		using WeakPtr = std::weak_ptr<SheetEnum>;

		SheetEnum();

		auto	GetSharedPtr() { return std::dynamic_pointer_cast<SheetEnum>(self()); }
		auto	GetEnums() -> decltype(enums_)& { return enums_; }
		virtual	bool Insert(const std::vector<std::string>& cells) override final;
	};
};