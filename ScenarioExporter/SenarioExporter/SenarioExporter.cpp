#include "pch.h"
#include <iostream>
#include "flatbuffers/flatbuffers.h"
#include "000.INFO_TYPE_generated.h"
#include "INFO_SCENARIO_generated.h"
#include "EnumCategory.h"

using namespace FLATBUFFERS;

static ENUM_NODE_TYPE toNodeType(const std::string& t)
{
	if (t == "Unknown")          return ENUM_NODE_TYPE::Unknown;
	if (t == "Hub")              return ENUM_NODE_TYPE::Hub;
	if (t == "Jump")             return ENUM_NODE_TYPE::Jump;
	if (t == "Chapter")          return ENUM_NODE_TYPE::Chapter;
	if (t == "Quest")            return ENUM_NODE_TYPE::Quest;
	if (t == "Speech")           return ENUM_NODE_TYPE::Speech;
	return ENUM_NODE_TYPE::Unknown;
}

//static ENUM_QUEST_TYPE toQuestTypeFromJson(const Json::Value& v)
//{
//	if (v.isInt())
//	{
//		switch (v.asInt())
//		{
//		case 0: return ENUM_QUEST_TYPE::Unknown;
//		case 1: return ENUM_QUEST_TYPE::Epic;
//		case 2: return ENUM_QUEST_TYPE::Sub;
//		case 3: return ENUM_QUEST_TYPE::System;
//		case 4: return ENUM_QUEST_TYPE::Daily;
//		case 5: return ENUM_QUEST_TYPE::Unexpected;
//		case 6: return ENUM_QUEST_TYPE::Event;
//		case 7: return ENUM_QUEST_TYPE::Ending;
//		case 8: return ENUM_QUEST_TYPE::BadEnding;
//		}
//	}
//	return ENUM_QUEST_TYPE::Unknown;
//}

static std::vector<uint8_t> zlibCompress(const std::vector<uint8_t>& input, int level = Z_BEST_COMPRESSION)
{
	if (input.empty())
		return {};
	uLongf bound = compressBound(static_cast<uLong>(input.size()));
	std::vector<uint8_t> out(bound);
	uLongf outSize = bound;
	const int rc = compress2(out.data(), &outSize, input.data(), static_cast<uLong>(input.size()), level);
	if (rc != Z_OK)
		throw std::runtime_error("zlib compress2 failed: " + std::to_string(rc));
	out.resize(outSize);
	return out;
}

static void writeAll(std::ofstream& ofs, const void* buf, size_t n)
{
	ofs.write(reinterpret_cast<const char*>(buf), static_cast<std::streamsize>(n));
	if (!ofs)
		throw std::runtime_error("write failed");
}

core::ContentID asContentID(const std::string& s)
{
	core::ContentID result;

	auto	factors = core::split(s, "(._)");
	switch (factors.size())
	{
	case 1:
		result.SetCategory(core::to_value<EnumCategory>(factors.front()));
		break;

	case 2:
		result.SetCategory(core::to_value<EnumCategory>(factors.front()));
		if (auto& back = factors.back(); !back.empty())
		{
			if (core::is_integer(back))
				result.SetSerial(core::to_value<UInt32>(back));
			else
				result.SetKIND(core::to_enum<EnumCategory>(back));
		}
		break;

	case 3:
		result.SetCategory(core::to_value<EnumCategory>(factors[0]));
		result.SetKIND(core::to_enum<EnumCategory>(factors[1]));
		result.SetSerial(core::to_value<UInt32>(factors[2]));
		break;
	}
	return result;
}

int main()
{
	const std::string inPath = "C:\\Repository\\reiw-tools\\ScenarioExporter\\SenarioExporter\\QuestSample.json";
	const std::string outPath = "C:\\Repository\\reiw-tools\\ScenarioExporter\\SenarioExporter\\Bin\\Scenario_0001.bin";

	std::ifstream ifs(inPath);

	Json::CharReaderBuilder rb; rb["collectComments"] = false;
	Json::Value root; std::string errs;

	if (!parseFromStream(rb, ifs, &root, &errs))
		throw std::runtime_error("json parse error: " + errs);

	const Json::Value& packages = root["Packages"];
	if (!packages.isArray())
		throw std::runtime_error("root.Packages is not an array");

	::flatbuffers::FlatBufferBuilder builder(4096);
	std::vector<::flatbuffers::Offset<INFO_NODE>> nodes;

	const Json::Value& models = packages[0]["Models"];			// Node정보
	const Json::Value& hierarchy = packages[0]["Hierarchy"];	// 계층정보

	for (const auto& model : models)
	{
		const std::string	type = model["Type"].asString();
		const Json::Value& properties = model["Properties"];

		uint64_t id = std::stoull(properties["Id"].asString(), nullptr, 16);			//NodeID
		uint64_t parentId{};
		if (type != "Chapter")
			parentId = std::stoull(properties["Parent"].asString(), nullptr, 16);		//ParentNodeID	
		else
			parentId = 0;

		ENUM_NODE_TYPE nodeType = toNodeType(type);

		std::vector<::flatbuffers::Offset<INFO_INPUTPIN>> inputPinOffsets;
		for (const auto& inputpin : properties["InputPins"])
		{
			std::string		triggerId = inputpin["Text"].asString();
			core::ContentID cTriggerId{};
			if (!triggerId.empty())
			{
				cTriggerId = asContentID(triggerId);								// 조건텍스트
			}
			auto fbTriggerID = CreateINFO_CONTENTID(builder, static_cast<uint16_t>(cTriggerId.GetCategory()), static_cast<uint16_t>(cTriggerId.GetKIND()), static_cast<uint32_t>(cTriggerId.GetSerial()));

			uint64_t		inputId = std::stoull(inputpin["Id"].asString(), nullptr, 16);			//InputPinID
			uint64_t		inputOwner = std::stoull(inputpin["Owner"].asString(), nullptr, 16);	//InputPinOwnerID

			std::vector<::flatbuffers::Offset<INFO_EDGE>> edgeOffsets;
			for (const auto& connection : inputpin["Connections"])
			{
				uint64_t targetNodeId = std::stoull(connection["Target"].asString(), nullptr, 16);		//TargetNodeID
				uint64_t targetPinId = std::stoull(connection["TargetPin"].asString(), nullptr, 16);	//TargetPinID
				edgeOffsets.push_back(CreateINFO_EDGE(builder, targetNodeId, targetPinId));
			}
			auto inEdgesVec = edgeOffsets.empty() ? 0 : builder.CreateVector(edgeOffsets);
			inputPinOffsets.push_back(CreateINFO_INPUTPIN(builder, fbTriggerID, inputId, inputOwner, inEdgesVec));
		}

		std::vector<::flatbuffers::Offset<INFO_OUTPUTPIN>> outputPinOffsets;
		for (const auto& outputpin : properties["OutputPins"])
		{
			std::string		rewardId = outputpin["Text"].asString();
			core::ContentID cRewardId{};
			if (!rewardId.empty())
			{
				cRewardId = asContentID(rewardId);									// 보상텍스트
			}
			auto fbRewardID = CreateINFO_CONTENTID(builder, static_cast<uint16_t>(cRewardId.GetCategory()), static_cast<uint16_t>(cRewardId.GetKIND()), static_cast<uint32_t>(cRewardId.GetSerial()));
			uint64_t outputId = std::stoull(outputpin["Id"].asString(), nullptr, 16);			//OutputPinID
			uint64_t outputOwner = std::stoull(outputpin["Owner"].asString(), nullptr, 16);		//OutputPinOwnerID
			std::vector<::flatbuffers::Offset<INFO_EDGE>> edgeOffsets;
			for (const auto& connection : outputpin["Connections"])
			{
				uint64_t targetNodeId = std::stoull(connection["Target"].asString(), nullptr, 16);		//TargetNodeID
				uint64_t targetPinId = std::stoull(connection["TargetPin"].asString(), nullptr, 16);	//TargetPinID
				edgeOffsets.push_back(CreateINFO_EDGE(builder, targetNodeId, targetPinId));
			}
			auto outEdgesVec = edgeOffsets.empty() ? 0 : builder.CreateVector(edgeOffsets);
			outputPinOffsets.push_back(CreateINFO_OUTPUTPIN(builder, fbRewardID, outputId, outputOwner, outEdgesVec));
		}

		auto inputPinsVec = inputPinOffsets.empty() ? 0 : builder.CreateVector(inputPinOffsets);
		auto outputPinsVec = outputPinOffsets.empty() ? 0 : builder.CreateVector(outputPinOffsets);

		::flatbuffers::Offset<INFO_CONTENTID> fbConditionID{};
		::flatbuffers::Offset<INFO_CONTENTID> fbSpeechID{};
		if (model.isMember("Template"))
		{
			const auto& condition = model["Template"]["ConditionID"];

			std::string conditionStr = condition["ConditionID"].asString();
			core::ContentID condCid{};
			if (!conditionStr.empty())
			{
				condCid = asContentID(conditionStr);
			}
			fbConditionID = CreateINFO_CONTENTID(builder, static_cast<uint16_t>(condCid.GetCategory()), static_cast<uint16_t>(condCid.GetKIND()), static_cast<uint32_t>(condCid.GetSerial()));

			std::string speechStr = properties["SpeechID"].asString();
			core::ContentID speechCid{};
			if (!speechStr.empty())
			{
				speechCid = asContentID(speechStr);
			}
			fbSpeechID = CreateINFO_CONTENTID(builder, static_cast<uint16_t>(speechCid.GetCategory()), static_cast<uint16_t>(speechCid.GetKIND()), static_cast<uint32_t>(speechCid.GetSerial()));
		}
		auto node = CreateINFO_NODE(builder, id, nodeType, parentId, fbConditionID, fbSpeechID, inputPinsVec, outputPinsVec);
		nodes.push_back(node);
	}

	std::cout << "[INFO] Total nodes processed: " << nodes.size() << "\n";

	auto nodesVec = builder.CreateVector(nodes);
	auto scenario = CreateINFO_NODES(builder, nodesVec);
	FinishINFO_NODESBuffer(builder, scenario);

	uint8_t* rawBuf = builder.GetBufferPointer();
	size_t rawSize = builder.GetSize();

	std::cout << "[INFO] FlatBuffer built. Raw size: " << rawSize << " bytes\n";

	auto compressed = zlibCompress({ rawBuf, rawBuf + rawSize });

	float ratio = 100.0f * (1.0f - (float)compressed.size() / (float)compressed.size());
	std::cout << "[INFO] Compressed size: " << compressed.size()
		<< " bytes (" << ratio << "% reduction)\n";

	FLATBUFFERS::INFO_SCENARIO_HEADER header(
		1,                            // version
		static_cast<uint32_t>(rawSize),
		static_cast<uint32_t>(compressed.size())
	);

	std::ofstream ofs(outPath, std::ios::binary);
	writeAll(ofs, &header, sizeof(header));
	writeAll(ofs, compressed.data(), compressed.size());
	ofs.close();

	std::cout << "[INFO] Binary file saved: " << outPath << "\n";
	std::cout << "[SUCCESS] Scenario export completed successfully.\n";
}


