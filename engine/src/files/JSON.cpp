#include <wv/files/JSON.h>

#include <wv/Logger.h>
#include <stack>
#include <cctype>

namespace WillowVox
{
	enum JsonState
	{
		Begin,

		KeyBegin, // "
		KeyEnd,   // :

		ValueBegin,
		ValueEnd,
		Comma
	};

	static std::optional<std::string> ParseJsonString(const std::string& text, int& pos, bool& validJson)
	{
		std::string str = "";

		for (; pos < text.size(); pos++)
		{
			const char& c = text[pos];

			if (c == '"')
			{
				return str;
			}
			else
				str.push_back(c);
		}

		LOG_ERROR("Failed to parse JSON: Reached the end of text");
		validJson = false;
		return std::nullopt;
	}

	static std::optional<double> ParseJsonNumber(const std::string& text, int& pos, bool& validJson)
	{
		std::string str = "";

		bool decimalUsed = false;
		for (; pos < text.size(); pos++)
		{
			const char& c = text[pos];

			if (std::isdigit(static_cast<unsigned char>(c)))
				str.push_back(c);
			else if (c == '.' && !decimalUsed)
				str.push_back(c);
			else if (c == '-' && str.size() == 0)
				str.push_back(c);
			else if (c == ',' || c == ']' || c == '}' || std::isspace(static_cast<unsigned char>(c)))
			{
				pos--;
				return std::stod(str);
			}
			else
			{
				LOG_ERROR("Failed to parse JSON: Invalid character '%c'", c);
				validJson = false;
				return std::nullopt;
			}
		}

		LOG_ERROR("Failed to parse JSON: Reached the end of text");
		validJson = false;
		return std::nullopt;
	}

	static std::optional<JsonObject> ParseJsonObject(const std::string& text, int& pos, bool& validJson);

	static std::optional<JsonArray> ParseJsonArray(const std::string& text, int& pos, bool& validJson)
	{
		JsonArray arr;

		JsonState state = Begin;
		for (; pos < text.size(); pos++)
		{
			if (!validJson) return std::nullopt;

			const char& c = text[pos];
			if (std::isspace(static_cast<const unsigned char>(c)))
				continue;

			switch (c)
			{
			case ']':
				if (state == ValueEnd)
				{
					return std::move(arr);
				}
				else
				{
					LOG_ERROR("Failed to parse JSON: Illegal character ']'");
					validJson = false;
					return std::nullopt;
				}
				break;
			case '{':
				if (state == Begin || state == Comma)
				{
					pos++;
					auto valObj = ParseJsonObject(text, pos, validJson);
					if (!valObj.has_value()) return std::nullopt;
					arr.values.emplace_back(std::move(std::make_unique<JsonObject>(std::move(valObj.value()))));
					state = ValueEnd;
				}
				else
				{
					LOG_ERROR("Failed to parse JSON: Illegal character '{'");
					validJson = false;
					return std::nullopt;
				}
				break;
			case '"':
				if (state == Begin || state == Comma)
				{
					pos++;
					auto str = ParseJsonString(text, pos, validJson);
					if (!str.has_value()) return std::nullopt;
					arr.values.emplace_back(str.value());
					state = ValueEnd;
				}
				else
				{
					LOG_ERROR("Failed to parse JSON: Illegal character '\"'");
					validJson = false;
					return std::nullopt;
				}
				break;
			case ',':
				if (state == ValueEnd)
				{
					state = Comma;
				}
				else
				{
					LOG_ERROR("Failed to parse JSON: Illegal character ','");
					validJson = false;
					return std::nullopt;
				}
				break;
			case 't':
				if (pos + 4 >= text.size())
				{
					LOG_ERROR("Failed to parse JSON: Reached the end of text");
					validJson = false;
					return std::nullopt;
				}
				else if (text.substr(pos, 4) == "true")
				{
					arr.values.emplace_back(true);
					pos += 3;
					state = ValueEnd;
				}
				else
				{
					LOG_ERROR("Failed to parse JSON: Illegal character 't'");
					validJson = false;
					return std::nullopt;
				}
				break;
			case 'f':
				if (pos + 5 >= text.size())
				{
					LOG_ERROR("Failed to parse JSON: Reached the end of text");
					validJson = false;
					return std::nullopt;
				}
				else if (text.substr(pos, 5) == "false")
				{
					arr.values.emplace_back(false);
					pos += 4;
					state = ValueEnd;
				}
				else
				{
					LOG_ERROR("Failed to parse JSON: Illegal character 'n'");
					validJson = false;
					return std::nullopt;
				}
				break;
			case '0':
			case '1':
			case '2':
			case '3':
			case '4':
			case '5':
			case '6':
			case '7':
			case '8':
			case '9':
			case '-':
				if (state == Begin || state == Comma)
				{
					auto valDouble = ParseJsonNumber(text, pos, validJson);
					if (!valDouble.has_value()) return std::nullopt;
					arr.values.emplace_back(valDouble.value());
					state = ValueEnd;
				}
				else
				{
					LOG_ERROR("Failed to parse JSON: Illegal character '%c'", c);
					validJson = false;
					return std::nullopt;
				}
				break;
			case 'n':
				if (pos + 4 >= text.size())
				{
					LOG_ERROR("Failed to parse JSON: Reached the end of text");
					validJson = false;
					return std::nullopt;
				}
				else if (text.substr(pos, 4) == "null")
				{
					arr.values.emplace_back(std::monostate{});
					pos += 3;
					state = ValueEnd;
				}
				else
				{
					LOG_ERROR("Failed to parse JSON: Illegal character 'n'");
					validJson = false;
					return std::nullopt;
				}
				break;
			default:
				LOG_ERROR("Failed to parse JSON: Illegal character '%c'", c);
				validJson = false;
				return std::nullopt;
				break;
			}
		}

		LOG_ERROR("Failed to parse JSON: Reached the end of text");
		validJson = false;
		return std::nullopt;
	}

	static std::optional<JsonObject> ParseJsonObject(const std::string& text, int& pos, bool& validJson)
	{
		JsonObject obj;

		JsonState state = Begin;
		std::string currentKey = "";
		for (; pos < text.size(); pos++)
		{
			if (!validJson) return std::nullopt;

			const char& c = text[pos];
			if (std::isspace(static_cast<const unsigned char>(c)))
				continue;

			switch (c)
			{
			case '{':
				if (state == KeyEnd)
				{
					pos++;
					auto valObj = ParseJsonObject(text, pos, validJson);
					if (!valObj.has_value()) return std::nullopt;
					obj.values.emplace(currentKey, std::move(std::make_unique<JsonObject>(std::move(valObj.value()))));
					state = ValueEnd;
				}
				else
				{
					LOG_ERROR("Failed to parse JSON: Illegal character '{'");
					validJson = false;
					return std::nullopt;
				}
				break;
			case '}':
				if (state == ValueEnd)
				{
					return std::move(obj);
				}
				else
				{
					LOG_ERROR("Failed to parse JSON: Illegal character '}'");
					validJson = false;
					return std::nullopt;
				}
				break;
			case '[':
				if (state == KeyEnd)
				{
					pos++;
					auto valArr = ParseJsonArray(text, pos, validJson);
					if (!valArr.has_value()) return std::nullopt;
					obj.values.emplace(currentKey, std::move(std::make_unique<JsonArray>(std::move(valArr.value()))));
					state = ValueEnd;
				}
				else
				{
					LOG_ERROR("Failed to parse JSON: Illegal character '{'");
					validJson = false;
					return std::nullopt;
				}
				break;
			case '"':
				if (state == Begin ||state == Comma)
				{
					state = KeyBegin;
					pos++;
					auto str = ParseJsonString(text, pos, validJson);
					if (!str.has_value()) return std::nullopt;
					currentKey = str.value();
				}
				else if (state == KeyEnd)
				{
					pos++;
					auto str = ParseJsonString(text, pos, validJson);
					if (!str.has_value()) return std::nullopt;
					obj.values.emplace(currentKey, str.value());
					state = ValueEnd;
				}
				else
				{
					LOG_ERROR("Failed to parse JSON: Illegal character '\"'");
					validJson = false;
					return std::nullopt;
				}
				break;
			case ':':
				if (state == KeyBegin)
				{
					state = KeyEnd;
				}
				else
				{
					LOG_ERROR("Failed to parse JSON: Illegal character ':'");
					validJson = false;
					return std::nullopt;
				}
				break;
			case ',':
				if (state == ValueEnd)
				{
					state = Comma;
				}
				else
				{
					LOG_ERROR("Failed to parse JSON: Illegal character ','");
					validJson = false;
					return std::nullopt;
				}
				break;
			case 't':
				if (pos + 4 >= text.size())
				{
					LOG_ERROR("Failed to parse JSON: Reached the end of text");
					validJson = false;
					return std::nullopt;
				}
				else if (text.substr(pos, 4) == "true")
				{
					obj.values.emplace(currentKey, true);
					pos += 3;
					state = ValueEnd;
				}
				else
				{
					LOG_ERROR("Failed to parse JSON: Illegal character 't'");
					validJson = false;
					return std::nullopt;
				}
				break;
			case 'f':
				if (pos + 5 >= text.size())
				{
					LOG_ERROR("Failed to parse JSON: Reached the end of text");
					validJson = false;
					return std::nullopt;
				}
				else if (text.substr(pos, 5) == "false")
				{
					obj.values.emplace(currentKey, false);
					pos += 4;
					state = ValueEnd;
				}
				else
				{
					LOG_ERROR("Failed to parse JSON: Illegal character 'n'");
					validJson = false;
					return std::nullopt;
				}
				break;
			case '0':
			case '1':
			case '2':
			case '3':
			case '4':
			case '5':
			case '6':
			case '7':
			case '8':
			case '9':
			case '-':
				if (state == KeyEnd)
				{
					auto valDouble = ParseJsonNumber(text, pos, validJson);
					if (!valDouble.has_value()) return std::nullopt;
					obj.values.emplace(currentKey, valDouble.value());
					state = ValueEnd;
				}
				else
				{
					LOG_ERROR("Failed to parse JSON: Illegal character '%c'", c);
					validJson = false;
					return std::nullopt;
				}
				break;
			case 'n':
				if (pos + 4 >= text.size())
				{
					LOG_ERROR("Failed to parse JSON: Reached the end of text");
					validJson = false;
					return std::nullopt;
				}
				else if (text.substr(pos, 4) == "null")
				{
					obj.values.emplace(currentKey, std::monostate{});
					pos += 3;
					state = ValueEnd;
				}
				else
				{
					LOG_ERROR("Failed to parse JSON: Illegal character 'n'");
					validJson = false;
					return std::nullopt;
				}
				break;
			default:
				LOG_ERROR("Failed to parse JSON: Illegal character '%c'", c);
				validJson = false;
				return std::nullopt;
				break;
			}
		}

		LOG_ERROR("Failed to parse JSON: Reached the end of text");
		validJson = false;
		return std::nullopt;
	}

	std::optional<JsonObject> ParseJson(const std::string& text)
	{
		int pos = 0;
		if (text.size() < 2)
		{
			LOG_ERROR("Failed to parse JSON: Not valid JSON!");
			return std::nullopt;
		}
		if (text[0] != '{')
		{
			LOG_ERROR("Failed to parse JSON: Illegal character '%c'", text[0]);
			return std::nullopt;
		}
		pos++;
		bool validJson = true;
		return ParseJsonObject(text, pos, validJson);
	}

	std::optional<JsonObject> ParseJson(const std::vector<char>& text)
	{
		return ParseJson(std::string(text.data(), text.size()));
	}
}