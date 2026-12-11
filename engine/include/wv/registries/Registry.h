#pragma once

#include <wv/pch.h>

namespace WillowVox
{
	template <typename T, typename IdType = uint32_t>
	class Registry
	{
	public:
		~Registry()
		{
			LOG_INFO("Destroyed registry");
		}

		IdType Add(const std::string& name, T&& obj)
		{
			if (_locked)
			{
				LOG_ERROR("Attempted to add to a locked registry!");
				throw std::runtime_error("Attempted to add to a locked registry!");
			}
			IdType id = _data.size();
			_data.push_back(std::move(obj));
			_nameToId[name] = id;
			return id;
		}

		T& Get(const std::string& name)
		{
			assert(_locked);
			return _data[_nameToId[name]];
		}

		T* TryGet(const std::string& name)
		{
			assert(_locked);
			auto it = _nameToId.find(name);
			if (it == _nameToId.end()) return nullptr;

			&_data[it->second];
		}

		T& Get(IdType id)
		{
			assert(_locked);
			return _data[id];
		}

		T* TryGet(IdType id)
		{
			assert(_locked);
			if (id >= _data.size()) return nullptr;
			&_data[id];
		}

		IdType GetId(const std::string& name)
		{
			assert(_locked);
			return _nameToId[name];
		}

		void Lock()
		{
			_locked = true;
		}

	private:
		std::unordered_map<std::string, IdType> _nameToId;
		std::vector<T> _data;
		bool _locked = false;
	};
}