#pragma once

namespace core
{
    class SheetCommon : public core::XLSXSheet
    {
        std::deque<std::function<bool(const std::vector<std::string>&)>>	handlers_{};

    public:
        using SharedPtr = std::shared_ptr<SheetCommon>;
        using WeakPtr = std::weak_ptr<SheetCommon>;

        SheetCommon();
        ~SheetCommon();

        auto	GetSharedPtr() { return std::dynamic_pointer_cast<SheetCommon>(self()); }

        virtual	bool Insert(const std::vector<std::string>& cells) override final;

    private:
        bool	SetOptions(const std::vector<std::string>& cells);
        bool	SetColumnName(const std::vector<std::string>& cells);
        bool    SetExportTarget(const std::vector<std::string>& cells);
        bool	SetDefinition(const std::vector<std::string>& cells);
        bool	SetData(const std::vector<std::string>& cells);
    };
};
