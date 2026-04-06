#include "Base.h"

namespace Json
{
	Value to_json(const char* buffer, size_t length) noexcept
	{
		if (!buffer || length <= 0)
			return {};

		Json::CharReaderBuilder	builder;
		const std::unique_ptr<Json::CharReader>	reader(builder.newCharReader());

		Json::Value		root;
		JSONCPP_STRING	errors;

		bool bSuccess = reader->parse(buffer, buffer + length, &root, &errors);

		if (!bSuccess || root.isNull() || !root.isObject())
			return {};
		return root;

		//Json::Value	root{};
		//Json::Reader	jReader;

		//auto errCode = jReader.parse(buffer, buffer + length, root, false);
		//return root;
	}

	Value to_json(const std::string_view& s) noexcept
	{
		return Json::to_json(s.data(), s.length());
	}


	auto to_string(const Value& root) -> std::string
	{
		Json::FastWriter	jWriter;
		jWriter.omitEndingLineFeed();

		return jWriter.write(root);
	}

	Value ReadFile(const std::string& _FilePath)
	{
		return Json::to_json(core::FileSystem::to_string(_FilePath));
	}



	bool IsMember(Value& root, const std::string& Key)
	{
		if (auto pSeek = root.find(Key.data(), Key.data() + Key.length()))
			return true;
		return false;
	}

	bool IsStyledString(const std::string& s)
	{
		if (s.empty())
			return true;
		return (s.front() == '{' && s.back() == '}');
	}

	bool AppendStyledString(std::string& s1, const std::string& s2)
	{
		if (!IsStyledString(s1) || !IsStyledString(s2))
			return false;

		s1.pop_back();
		s1.push_back(',');
		s1.append(s2.begin() + 1, s2.end());
		return true;
	}

};


//	JSON Library Direct Extension (value.h)
//		- Expand under the function
//		  Value const* find(char const* begin, char const* end) const; 

/*
* 

	Value const* Seek(const std::string& _Key) const
	{
		std::vector<std::string> keys;
		std::istringstream iss(_Key);
		std::string token;

		while (std::getline(iss, token, '.'))
		{
			keys.push_back(token);
		}

		auto* current = this;
		for (const auto& key : keys)
		{
			if (auto pSeek = current->find(key.data(), key.data() + key.length()))
				current = const_cast<Value*>(pSeek);
			else
				return {};
		}
		return current;
		//if (auto pSeek = this->find(_Key.data(), _Key.data() + _Key.length()))
		//{
		//    return const_cast<Value*>(pSeek);
		//}
		//return {};
	}

  std::string GetValue(const std::string Key)
  {
	  if (auto pSeek = this->Seek(Key))
		  return (*pSeek).asString();
	  return {};
  }
   template <typename _Ret> requires(std::is_arithmetic_v<_Ret> || std::is_enum_v<_Ret> || std::is_same_v<_Ret, Json::Value>)
  _Ret GetValue(const std::string& key)
  {
	  if (auto pSeek = Seek(key))
	  {
		  if (pSeek->isNull())
			  return {};

		  //  if Json::Value 
		  if constexpr (std::is_same_v<_Ret, Json::Value>)
		  {
			  //  array/object
			  if (pSeek->isArray() || pSeek->isObject())
				return *pSeek;
			  return {};
		  }
		  else
		  {
			  //   Value: Array/object error
			  if (pSeek->isArray() || pSeek->isObject())
				  return {};

			  auto& e = *pSeek;
			  if constexpr (std::is_floating_point_v<_Ret>)
			  {
				  if (e.isString())
					  return static_cast<_Ret>(std::stold(e.asString()));
				  else
					  return static_cast<_Ret>(e.asDouble());
			  }
			  else if constexpr (std::is_enum_v<_Ret> || std::is_integral_v<_Ret>)
			  {
				  if (e.isBool())
					  return static_cast<_Ret>(e.asBool());

				  else if (e.isString())
					  return static_cast<_Ret>(std::stoll(e.asString()));

				  return static_cast<_Ret>(e.asInt64());
			  }
		  }
	  }
	  return {};
  }

  template <typename _Ty> requires(std::is_arithmetic_v<_Ty> || std::is_same_v<_Ty, Json::Value>)
  void SetValue(const std::string& key, const _Ty& s)
  {
	  (*this)[key] = s;
  }
  template <typename _Ty> requires(std::is_enum_v<_Ty>)
	  void SetValue(const std::string& key, const _Ty& s)
  {
	  SetValue(key, static_cast<Int64>(s));
  }
  void SetValue(const std::string& key, const std::string& value)
  {
	  (*this)[key] = value;
  }

*/