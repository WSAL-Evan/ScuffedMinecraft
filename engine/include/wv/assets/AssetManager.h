#pragma once

#include <wv/assets/AssetProvider.h>
#include <typeindex>
#include <typeinfo>
#include <wv/pch.h>

namespace WillowVox
{
	template <typename T>
	class AssetHandle
	{
	public:
		AssetHandle() = default;
		explicit AssetHandle(T* asset) : _asset(asset) {}

		T* Get() const { return _asset; }

		T* operator->() const noexcept { return _asset; }
		T& operator*() const noexcept { return *_asset; }
		explicit operator bool() const noexcept { return static_cast<bool>(_asset); }

	private:
		T* _asset = nullptr;
	};

	template <typename T>
	using CreateFunc = std::function<std::optional<T>(const std::string&)>;

	class AssetManager
	{
	public:
		template <typename T>
		AssetHandle<T> Add(const std::string& name, T asset)
		{
			return AssetHandle<T>(GetAssetProvider<T>().Add(name, std::move(asset)));
		}

		template <typename T>
		AssetHandle<T> ForceAdd(const std::string& name, T asset)
		{
			return AssetHandle<T>(GetAssetProvider<T>().ForceAdd(name, std::move(asset)));
		}

		template <typename T>
		AssetHandle<T> Get(const std::string& name)
		{
			return AssetHandle<T>(GetAssetProvider<T>().Get(name));
		}

		template <typename T>
		void AddLoader(CreateFunc<T> createFunction)
		{
			GetAssetProvider<T>().SetLoader(std::move(createFunction));
		}

	private:
		template <typename T>
		AssetProvider<T>& GetAssetProvider()
		{
			std::type_index t{ typeid(T) };
			auto it = _providers.find(t);
			if (it == _providers.end())
			{
				// Create new asset provider
				_providers[t] = std::make_unique<AssetProvider<T>>();
				return *static_cast<AssetProvider<T>*>(_providers[t].get());
			}

			return *static_cast<AssetProvider<T>*>(it->second.get());
		}

		std::unordered_map<std::type_index, std::unique_ptr<IAssetProvider>> _providers;
	};
}