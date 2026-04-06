#pragma once

#ifndef CORE_XLSXREADER_INCLUDED
#define CORE_XLSXREADER_INCLUDED

namespace core
{
    using namespace OpenXLSX;

    enum class EnumSheetType
    {
		None	= 0,
        Common,				//	시트: 일반
        Enum,				//	시트: Enum 정의
        Const,				//	시트: 상수 정의
    };

    class XLSXRow
    {
    protected:
        std::unordered_map<size_t, std::string>		repository_{};				//	{ 컬럼, 값 }

    public:
        ~XLSXRow() { decltype(repository_)().swap(repository_); }

        bool try_emplace(const size_t& pos, const std::string& v) { return repository_.try_emplace(pos, v).second; }
        bool try_emplace(const std::vector<std::string>& cells);
        auto Seek(const size_t& offset) -> std::optional<std::string>;

        template <typename _Ty>
        void GetColumn(const size_t& offset, OUT std::vector<_Ty>& retValue)
        {
            if (auto optval = Seek(offset); optval.has_value())
            {
                for (const auto& factor : core::split(*optval, ","))
                {
                    if constexpr (std::is_integral_v<_Ty>)
                        retValue.emplace_back(core::to_integer<_Ty>(factor));
                    else
                        retValue.emplace_back(core::to_value<_Ty>(factor));
                }
            }
        }

        //	default
        template <typename _Ty>
        void GetColumn(const size_t& offset, OUT _Ty& retValue)
        {
            if (auto optval = Seek(offset); optval.has_value())
            {
                if constexpr (std::is_integral_v<_Ty>)
                    retValue = core::to_integer<_Ty>(*optval);
                else
                    retValue = core::to_value<_Ty>(*optval);
            }
        }

        /*
            [주의사항]
            컨텐츠에서 정의된 타입을 GetColumn으로 읽어올 때는 to_value 특수화가 필요하다.

            namespace core
            {
                template <> 
                inline core::ContentID to_value<core::ContentID>(const std::string& s) noexcept
                {
                    return base::asContentID(s);
                }
            }
        */

    };

    enum class EnumStereoType
    {
        None,
		Map,
        Map_Vector,				//	std::unordered_map { Key, std::vector<_Ty> }
        Multimap,
        Vector,
    };

    struct KeyOption
    {
        EnumStereoType      type{};
        std::vector<size_t> keys{};
    };

    class XLSXSheet : public std::enable_shared_from_this<XLSXSheet>
    {
    protected:
        std::vector<XLSXRow>	            repository_{};
        std::vector<ValueType>	            fields_{};
        std::recursive_mutex	            lock_;

        EnumSheetType	            sheettype_{};

        EnumStereoType	            stereotype_{};      //  없애야 되
        std::vector<KeyOption>      keys_;
        //std::vector<std::vector<size_t>>	keys_{};

    public:
        using SharedPtr = std::shared_ptr<XLSXSheet>;
        using WeakPtr = std::weak_ptr<XLSXSheet>;

        XLSXSheet::SharedPtr self() { return shared_from_this(); }

        virtual ~XLSXSheet()
        {
            std::lock_guard<std::recursive_mutex>	lock(lock_);
            decltype(repository_)().swap(repository_);
            decltype(fields_)().swap(fields_);
        }

        auto	GetSheetType() const { return sheettype_; }
        auto	GetStereoType() const { return stereotype_; }

        auto	GetRows() -> decltype(repository_)& { return repository_; }
        auto	GetFields() -> decltype(fields_)& { return fields_; }
        auto	Keys() -> decltype(keys_)& { return keys_; }

        virtual	bool	Insert(const std::vector<std::string>& cells) { return true; }
    };



    class XLSXReader : public core::Container<std::string, XLSXSheet::SharedPtr>
    {
        std::shared_ptr<OpenXLSX::XLDocument>	document_{};
        std::recursive_mutex	lock_;

    public:
        virtual ~XLSXReader();

        auto	SeekSheetType(const std::string& s) -> EnumSheetType;
        bool	Open(const std::string& filePath);
        void	SetEmpty();
        void	Close();

        template <typename _Ty = XLSXSheet> requires(std::is_base_of_v<XLSXSheet, _Ty>)
            std::shared_ptr<_Ty> Seek(const std::string& s)
        {
            return std::dynamic_pointer_cast<_Ty>(Parent::Seek(s));
        }
    };
};

#endif
