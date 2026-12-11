#pragma once

#include <wv/Logger.h>
#include <wv/pch.h>

namespace WillowVox
{
	class AssetManager;

	struct IAssetProvider
	{
		virtual ~IAssetProvider() = default;
	};

	template <typename T>
	struct AssetProvider : public IAssetProvider
	{
	public:
		~AssetProvider() override = default;

		inline T* Add(const std::string& name, T&& asset)
		{
			auto [it, inserted] = _assets.try_emplace(name, std::move(asset));
			if (!inserted)
				LOG_WARN("Attempted to add '%s' which already exists!", name.c_str());
			return &it->second;
		}

		inline T* ForceAdd(const std::string& name, T&& asset)
		{
			auto [it, inserted] = _assets.insert_or_assign(name, std::move(asset));
			return &it->second;
		}

		inline T* Get(const std::string& name)
		{
			auto it = _assets.find(name);
			if (it != _assets.end()) return &it->second;

			if (!_createFunction) return nullptr;
			auto asset = _createFunction(name);
			if (!asset.has_value()) return nullptr;
			return Add(name, std::move(asset.value()));
		}

		void SetLoader(std::function<std::optional<T>(const std::string&)>&& func)
		{
			_createFunction = std::move(func);
		}

	private:
		std::unordered_map<std::string, T> _assets;
		std::function<std::optional<T>(const std::string&)> _createFunction = nullptr;
	};
}