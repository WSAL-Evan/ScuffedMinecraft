#pragma once

#include <wv/pch.h>
#include <variant>
#include <wv/Logger.h>

namespace WillowVox
{
	struct JsonObject;
	struct JsonArray;

	using JsonValue = std::variant<std::monostate, std::string, double, bool, std::unique_ptr<JsonObject>, std::unique_ptr<JsonArray>>;

	struct JsonArray
	{
		template <typename T>
		const T& Get(size_t index) const
		{
			if (index > values.size() - 1)
			{
				LOG_ERROR("Index '%d' out of range!", index);
				throw std::runtime_error("Index out of range!");
			}
			if (std::holds_alternative<T>(values[index]))
				return std::get<T>(values[index]);

			LOG_ERROR("Index '%d' is the wrong type!", index);
			throw std::runtime_error("Index is the wrong type!");
		}

		template <typename T>
		const T* TryGet(size_t index) const
		{
			if (index > values.size() - 1)
				return nullptr;

			if (std::holds_alternative<T>(values[index]))
				return &std::get<T>(values[index]);
			else return nullptr;
		}

		std::vector<JsonValue> values;
	};

	struct JsonObject
	{
		template <typename T>
		const T& Get(const std::string& name) const
		{
			auto it = values.find(name);
			if (it == values.end())
			{
				LOG_ERROR("Value '%s' doesn't exist!", name.c_str());
				throw std::runtime_error("Value doesn't exist!");
			}
			if (std::holds_alternative<T>(it->second))
			{
				return std::get<T>(it->second);
			}

			LOG_ERROR("Value '%s' is the wrong type!", name.c_str());
			throw std::runtime_error("Value is the wrong type!");
		}

		template <typename T>
		const T* TryGet(const std::string& name) const
		{
			auto it = values.find(name);
			if (it == values.end()) return nullptr;
			if (std::holds_alternative<T>(it->second))
			{
				return &std::get<T>(it->second);
			}
			else return nullptr;
		}

		bool Has(const std::string& name) const
		{
			auto it = values.find(name);
			return (it != values.end());
		}

		std::unordered_map<std::string, JsonValue> values;
	};

	std::optional<JsonObject> ParseJson(const std::string& text);
	std::optional<JsonObject> ParseJson(const std::vector<char>& text);
}