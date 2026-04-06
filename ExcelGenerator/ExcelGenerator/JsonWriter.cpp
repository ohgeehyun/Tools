#include "pch.h"
#include "JsonWriter.h"

JsonWriter::JsonWriter(std::string& buffer)
	: m_Buffer(buffer)
{
}

 JsonWriter& JsonWriter::Start()
{
	BeginObject();
	return *this;
}

 void JsonWriter::End()
{
	while (!m_Stack.empty())
	{
		if (m_Stack.top().type == Array)
			EndArray();
		else
			EndObject();
	}
}

 JsonWriter& JsonWriter::BeginObject(const std::string& key)
{
	WriteSeparator();
	Indent();
	std::format_to(std::back_inserter(m_Buffer), "\"{}\":{{", key);
	m_Stack.push({ Object });
	return *this;
}

 JsonWriter& JsonWriter::BeginObject()
{
	WriteSeparator();
	Indent();
	m_Buffer += "{";
	m_Stack.push({ Object });
	return *this;
}

 JsonWriter& JsonWriter::EndObject()
{
	m_Stack.pop();
	m_Buffer += '\n';
	Indent();
	m_Buffer += '}';
	return *this;
}

 JsonWriter& JsonWriter::BeginArray(const std::string& key)
{
	WriteSeparator();
	Indent();

	std::format_to(std::back_inserter(m_Buffer), "\"{}\":[", key);
	m_Stack.push({ Array });
	return *this;
}

 JsonWriter& JsonWriter::EndArray()
{
	 m_Stack.pop();
	m_Buffer += '\n';
	Indent();

	m_Buffer += ']';
	return *this;
}

 JsonWriter& JsonWriter::WriteValue(const std::string& value, bool isArithmetic)
{
	if (m_Stack.empty())
		return *this;

	WriteSeparator();
	Indent();
	WriteScalar(value, isArithmetic);

	return *this;
}

 JsonWriter& JsonWriter::WriteKeyValue(const std::string& key, const std::string& value, bool isArithmetic)
{
	if (m_Stack.empty())
		return *this;

	WriteSeparator();
	Indent();

	std::format_to(std::back_inserter(m_Buffer), "\"{}\":", key);
	WriteScalar(value, isArithmetic);
	return *this;
}

 void JsonWriter::Indent() { INDENT_TABS(m_Buffer, m_Stack.size()); }

 void JsonWriter::WriteSeparator()
{
	if (m_Stack.empty())
		return;

	if (m_Stack.top().isFirst)
	{
		m_Buffer += '\n';
		m_Stack.top().isFirst = false;
	}

	else
		m_Buffer += ",\n";
}

 void JsonWriter::WriteScalar(const std::string& value, bool isArithmetic)
{
	if (isArithmetic)
	{
		std::format_to(std::back_inserter(m_Buffer), "{}", value);
	}
	else
	{
		std::format_to(std::back_inserter(m_Buffer), "\"{}\"", value);
	}
}
