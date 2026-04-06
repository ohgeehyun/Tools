#include "Base.h"

namespace core
{

	bool XLSXRow::try_emplace(const std::vector<std::string>& cells)
	{
		if (cells.empty())
			return false;

		size_t	offset{};
		for (const auto& e : cells)
			repository_.try_emplace(offset++, e);

		return true;
	}

	auto XLSXRow::Seek(const size_t& offset) -> std::optional<std::string>
	{
		if (repository_.empty())
			return std::nullopt;

		if (auto iterS = repository_.find(offset); iterS != repository_.end())
			return (*iterS).second;

		return std::nullopt;
	}



	XLSXReader::~XLSXReader()
	{
		this->Close();
	}

	auto XLSXReader::SeekSheetType(const std::string& s) -> EnumSheetType
	{
		if (s.empty())
			return EnumSheetType::None;

		//	Sheet 이름이 Enum + {이름} 의 형태도 가능
		auto	buffer = core::MakeLower(s);

		if (buffer[0] == '#')
			return EnumSheetType::None;

		else if (buffer.find("enum") != std::string::npos)
			return EnumSheetType::Enum;

		else if (buffer.find("const") != std::string::npos)
			return EnumSheetType::Const;

		return EnumSheetType::Common;
	}

	bool XLSXReader::Open(const std::string& filePath)
	{
		std::lock_guard<std::recursive_mutex>	lock(lock_);

		try
		{
			this->Close();
			document_ = std::make_unique<XLDocument>();
			document_->open(filePath);

			auto MAX = document_->workbook().sheetCount();
			for (uint16_t n = 0; n < MAX; ++n)
			{
				auto	sheet = document_->workbook().worksheet(n + 1);

				XLSXSheet::SharedPtr	newSheet{};
				switch (SeekSheetType(sheet.name()))
				{
				case EnumSheetType::Enum:	newSheet = std::make_shared<SheetEnum>();	break;
				case EnumSheetType::Const:	newSheet = std::make_shared<SheetConst>();	break;
				case EnumSheetType::Common: newSheet = std::make_shared<SheetCommon>();	break;
				}

				if (newSheet)
				{
					for (auto& row : sheet.rows())
					{
						auto	repo = std::move(std::vector<XLCellValue>(row.values()));
						if (repo.empty())
							continue;

						std::vector<std::string>	cells{};
						size_t	number_of_empty{};
						size_t	offset{};

						for (auto& e : repo)
						{
							std::string	value = std::move(e.getString());	//	VisitXLCellValueTypeToString
							core::trim(value);

							if (value.empty())
								++number_of_empty;

							//	comments
							if (offset == 0 && core::is_comments(value))
								break;
							
							cells.emplace_back(value);
							++offset;
						}

						//	all of empty
						if (number_of_empty == repo.size())
							continue;

						if (!cells.empty())
							newSheet->Insert(cells);
					}
					Parent::Insert(sheet.name(), newSheet);
				}
			}
		}
		catch (const std::exception& e)
		{
			//console::log("{}: Failed to open document : {}", __FUNCTION__, e.what());
			return false;
		}
		return true;
	}




	void XLSXReader::SetEmpty()
	{
		Parent::SetEmpty();
		XLSXReader::Close();
	}

	void XLSXReader::Close()
	{
		std::lock_guard<std::recursive_mutex>	lock(lock_);

		document_.reset();
	}



};