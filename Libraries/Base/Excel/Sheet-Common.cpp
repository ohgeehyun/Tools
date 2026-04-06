#include "Base.h"

namespace core
{

    SheetCommon::SheetCommon()
    {
        sheettype_ = EnumSheetType::Common;

        handlers_.push_back(std::bind(&SheetCommon::SetColumnName, this, std::placeholders::_1));
        handlers_.push_back(std::bind(&SheetCommon::SetExportTarget, this, std::placeholders::_1));
        handlers_.push_back(std::bind(&SheetCommon::SetDefinition, this, std::placeholders::_1));
        handlers_.push_back(std::bind(&SheetCommon::SetData, this, std::placeholders::_1));
    }



    SheetCommon::~SheetCommon()
    {
        decltype(handlers_)().swap(handlers_);
    }

    bool SheetCommon::Insert(const std::vector<std::string>& cells)
    {
        std::lock_guard<std::recursive_mutex>	lock(lock_);

        if (auto lpfnCallback = handlers_.front())
        {
            if (lpfnCallback(cells))
                handlers_.pop_front();
        }
        return true;
    }

    bool SheetCommon::SetOptions(const std::vector<std::string>& cells)
    {
        static core::Switcher<std::string, EnumStereoType>	switcher_;

        std::call_once(switcher_.onceflags_, []()
            {
                switcher_.
					Case("map",				[]() { return EnumStereoType::Map; }).
					Case("map_vector",		[]() { return EnumStereoType::Map_Vector; }).
					Case("multimap",		[]() { return EnumStereoType::Multimap; }).
					Case("vector",			[]() { return EnumStereoType::Vector; }).
					Default(				[]() { return EnumStereoType::None; });
            });

        if (!keys_.empty())
            return false;

        //  소문자로 들어온다고 가정
        auto    key_option_parse = [](const std::string& s) -> std::pair<core::KeyOption, bool>
            {
                std::regex  pattern(R"(([a-zA-Z_]+)(?:\(([^)]*)\))?)");
                std::smatch match;

                core::KeyOption result{};
                if (std::regex_match(s, match, pattern))
                {
                    std::string type_str = match[1].str();
                    std::string keys_str = match[2].matched ? match[2].str() : "";

                    // 1. 타입 매핑
                    result.type = switcher_.Execute(type_str);

                    if (result.type == EnumStereoType::None)
                        return { result, false };

                    // 2. 키가 있는 타입에만. 벡터는 키 필요 x
                    if (result.type != EnumStereoType::Vector)
                    {
						for (const auto& e : core::split(keys_str, ","))
						{
							if (!e.empty())
								result.keys.emplace_back(core::to_value<size_t>(e));
						}

						if (result.keys.empty())
							result.keys.emplace_back(0);
                    }

                    return { result, true };
                }
                else
                {
                    return { result, false };
                }
            };

        for (const auto& col : cells)
        {
            auto    [key_opt, bSuccess] = key_option_parse(core::MakeLower(col));
            if (bSuccess)
                keys_.emplace_back(key_opt);
        }

        if (keys_.empty())
        {
            keys_.emplace_back(core::KeyOption{ EnumStereoType::Map, {0} });
            return false;
        }

        return true;
    }

    bool SheetCommon::SetColumnName(const std::vector<std::string>& cells)
    {
        std::lock_guard<std::recursive_mutex>	lock(lock_);

        //	옵션처리: 헨들러 보존
        if (SetOptions(cells))
            return false;

        for (auto& e : cells)
        {
            fields_.emplace_back(core::ValueType(e));
        }
        return true;
    }


    bool SheetCommon::SetExportTarget(const std::vector<std::string>& cells)
    {
        std::lock_guard<std::recursive_mutex>	lock(lock_);

        size_t	MAX = std::min(fields_.size(), cells.size());

        for (size_t pos = 0; pos < MAX; ++pos)
        {
            auto& ref = fields_.at(pos);
            ref.target(cells.at(pos));
        }
        return true;
    }

    bool SheetCommon::SetDefinition(const std::vector<std::string>& cells)
    {
        std::lock_guard<std::recursive_mutex>	lock(lock_);

        size_t	MAX = std::min(fields_.size(), cells.size());

        for (size_t pos = 0; pos < MAX; ++pos)
        {
            auto& ref = fields_.at(pos);
            ref.type_string(cells.at(pos));
        }


        //  만약 Keys가 기본값인 0인데, 주석이라면 올바른 key로 보정한다.
        //  Keys를 명시적으로 다른 값으로 설정했다면, 잘 넣었을 것이라 가정한다.
        auto isValid = [](const auto& e)
            {
                return (e.type() != XLValueType::Empty) && (e.target() != EnumExportTarget::None);
            };

        if (fields_.empty() || isValid(fields_.front()))
            return true;

        auto iterS = std::find_if(fields_.begin(), fields_.end(), [&](const auto& e)
            {
                return isValid(e);
            });

        if (iterS == fields_.end())
            return true;

        auto offset = std::distance(fields_.begin(), iterS);

        for (auto& key_opt : keys_)
        {
            auto& lstKeys = key_opt.keys;
            if (lstKeys.empty())
                continue;

            if (lstKeys.front() == 0)
            {
                std::ranges::for_each(lstKeys, [offset](auto& x) { x += offset; });
            }
        }

        return true;
    }

    bool SheetCommon::SetData(const std::vector<std::string>& cells)
    {
        std::lock_guard<std::recursive_mutex>	lock(lock_);

        XLSXRow	row{};

        size_t	MAX = std::min(fields_.size(), cells.size());
        for (size_t pos = 0; pos < MAX; ++pos)
        {
            auto& ref = fields_.at(pos);

            if (ref.type() != XLValueType::Empty)
            {
                row.try_emplace(pos, cells.at(pos));
            }
        }

        repository_.emplace_back(row);
        return false;
    }

};
