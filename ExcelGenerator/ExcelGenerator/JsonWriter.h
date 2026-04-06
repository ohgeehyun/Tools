#pragma once

//Json 라이브러리는 unordred_map 써서 순서대로 안 나옴. 
class JsonWriter
{
public:
	JsonWriter(std::string& buffer);

	JsonWriter& Start();
	void End();
	//
	JsonWriter& BeginObject(const std::string& key);
	JsonWriter& BeginObject();
	JsonWriter& EndObject();
	//
	JsonWriter& BeginArray(const std::string& key);
	JsonWriter& EndArray();
	//
	JsonWriter& WriteValue(const std::string& value, bool isArithmetic);
	JsonWriter& WriteKeyValue(const std::string& key, const std::string& value, bool isArithmetic);

private:
	enum Type {Array, Object};
	struct Frame { Type type; bool isFirst = true; };

	std::string& m_Buffer;
	std::stack<Frame> m_Stack;

	void Indent();
	void WriteSeparator();
	void WriteScalar(const std::string& value, bool isArithmetic);
};