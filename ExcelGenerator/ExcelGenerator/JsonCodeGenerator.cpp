#include "pch.h"
#include "JsonCodeGenerator.h"
#include "ExcelGeneratorDlg.h"
#include "JsonWriter.h"
#include "formatter.h"

static std::pair<bool, core::XLValueType> ConvertXLValueType(core::XLValueType value, std::string valueString)
{
	auto isArray = valueString.starts_with('[') && valueString.ends_with(']');

	switch (value)
	{
	case core::XLValueType::Booleans:	value = core::XLValueType::Boolean;		isArray = true; break;
	case core::XLValueType::UShorts:	value = core::XLValueType::UShort;		isArray = true; break;
	case core::XLValueType::Integers:	value = core::XLValueType::Integer;		isArray = true; break;
	case core::XLValueType::Floats:		value = core::XLValueType::Float;		isArray = true; break;
	case core::XLValueType::Doubles:	value = core::XLValueType::Double;		isArray = true; break;
	case core::XLValueType::ContentIDs:	value = core::XLValueType::ContentID;	isArray = true; break;
	case core::XLValueType::Positions:	value = core::XLValueType::Position;	isArray = true;	break;
	case core::XLValueType::Properties:	isArray = true;	break;
	}

	return { isArray, value };
}

JsonCodeGenerator::JsonCodeGenerator(CExcelGeneratorDlg* pDialog) : m_lpParent(pDialog)
{
}

void JsonCodeGenerator::GenerateJsonFile(const CString& ClassName, const EnumCollection& Enums, std::vector<std::string>& errorMessages)
{
	std::vector<std::pair<std::string, core::XLSXSheet::SharedPtr>> commonSheets;
	for (const auto& [SectionName, pSheet] : m_lpParent->GetReader())
	{
		if (pSheet->GetSheetType() == core::EnumSheetType::Common)
			commonSheets.emplace_back(SectionName, pSheet);
	}

	std::string	buffer{};
	JsonWriter writer(buffer);

	writer.Start();

	int sectionOffset{};
	for (auto& [SectionName, pSheet] : commonSheets)
	{


		const auto& fields = pSheet->GetFields();
		auto& rows = pSheet->GetRows();

		writer.BeginArray(SectionName);


		for (int rowOffset{}; auto& row : rows)
		{
			writer.BeginObject();
			std::vector<int> validFieldIndices;


			for (int offset = 0; auto& field : fields)
			{
				if (field.target() == core::EnumExportTarget::Client || field.target() == core::EnumExportTarget::All)
				{
					validFieldIndices.push_back(offset);
				}
				offset++;
			}

			for (auto i : validFieldIndices)
			{
				std::string key = fields[i].name();
				std::string valueString = row.Seek(i).value_or("");
				std::vector<std::string> values = core::split(valueString, ",;");

				for (auto& v : values)
					core::erasespace(v);

				auto typeString = fields[i].type_string();
				auto [isArray, fieldType] = ConvertXLValueType(fields[i].type(), typeString);
				core::trim(typeString, "[]");


				bool isNumber = false; // 숫자형식인지 여부. 출력에 사용

				switch (fieldType)
				{
				//  숫자형
				case core::XLValueType::Boolean:
					[[fallthrough]];
				case core::XLValueType::UShort:
					[[fallthrough]];
				case core::XLValueType::Integer:
					for (auto& v : values)
					{
						//  1.000 같은 형식 처리
						v = core::to_integer<std::string>(v);
					}
					isNumber = true;
					break;

				case core::XLValueType::Float:
				case core::XLValueType::Double:
					isNumber = true;
					break;

				case core::XLValueType::Empty:
				case core::XLValueType::DateTime:
				case core::XLValueType::CustomType:
				{
					//  enum이 아닌 경우 string 그대로 처리
					auto sectionIt = Enums.find(typeString);
					if (sectionIt == Enums.end())
						break;

					isNumber = true;
					//  enum 숫자로 변환 시도
					for (auto& v : values)
					{
						//  숫자인 경우 바로 변환
						if (core::is_arithmetic(v))
						{
							v = core::to_integer<std::string>(v);
							continue;
						}

						//  문자를 숫자로 매핑
						const auto& enumMap = sectionIt->second;
						if (auto valueIt = enumMap.find(v); valueIt != enumMap.end()) 
						{
							v = std::to_string(valueIt->second);
							continue;
						}

						//  매핑 실패

						errorMessages.push_back(
							fmt::format("Enum Type Mismatch: Section '{}', Row {}, Field '{}', Value '{}'", 
								SectionName, rowOffset + 2, key, v));
						isNumber = false; // 숫자형이 아님
					}

					// Enum 타입이 아니거나 매핑 실패시 원래 문자열 사용
				}

				case core::XLValueType::String:
					break;

				case core::XLValueType::ContentID:
				{
					for (auto& v : values)
					{
						core::trim(v, "()");
					}
					break;
				}
					break;
				case core::XLValueType::Time:
					isNumber = true;
					for (auto& v : values)
						v = std::to_string(base::asTime(v).value);

					break;
				case core::XLValueType::ObjID64:
					break;
				case core::XLValueType::Properties:
					break;
				case core::XLValueType::MinMax:
					break;

					// 임시로 문자열 형태로 생성. 배열도 일단 처리 안 함. 
				case core::XLValueType::Position:
				{
					isNumber = true;
					if (values.size() != 3)
					{
						errorMessages.push_back(fmt::format(
							"Section '{}', Row {}, Field '{}', Position 타입 값이 3개가 아니라{} 개",
							SectionName, rowOffset + 2, key, values.size()));
						return;
					}
					std::string	position = std::format("{{\"x\" : {}, \"y\" : {}, \"z\" : {}}}", values[0], values[1], values[2]);

					values.clear();
					values.push_back(std::move(position));
				}
					break;
				default:
					break;
				}

				//  빈값 또는 '-' 처리
				auto defaultValue = isNumber ? "0" : "";
				for (auto& v : values)
				{
					if (v.empty() || v == "-")
						v = defaultValue;
				}

				//  단일값인데 빈값인 경우 기본값 삽입
				if (!isArray && values.empty())
					values.push_back(defaultValue);

				//  단일값인데 배열로 입력된 경우 오류처리
				if (!isArray && values.size() > 1)
				{
					errorMessages.push_back(
						fmt::format("Syntax Error: Section '{}', Row {}, Field '{}', Expected single value but got array", 
							SectionName, rowOffset + 2, key));
				}

				if (isArray)
				{
					writer.BeginArray(key);
					for (auto& value : values)
						writer.WriteValue(value, isNumber);
					writer.EndArray();
				}
				else
				{
					writer.WriteKeyValue(key, values.at(0), isNumber);
				}
			}
			writer.EndObject();

			rowOffset++;
		}
		writer.EndArray();

		sectionOffset++;
	}

	writer.End();


	auto	pParent = m_lpParent;
	std::string	jsonOutputFolder = ::to_string(pParent->GetCSJsonOutputFolder());

	// CS Json 출력 폴더가 설정되지 않은 경우 기본 출력 폴더 사용
	if (jsonOutputFolder.empty())
		jsonOutputFolder = ::to_string(pParent->GetOutputFolder());

	std::string jsonPath = std::format("{}/{}.json", jsonOutputFolder, ::to_string(ClassName));
	core::FileSystem::to_file(jsonPath, buffer, std::ios::trunc);
}
