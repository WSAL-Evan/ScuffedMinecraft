#pragma once

#include <wv/Logger.h>
#include <wv/pch.h>
#include <typeindex>
#include <typeinfo>

namespace WillowVox
{
	class Context
	{
	public:
		Context(Context* parent = nullptr)
			: _parent(parent) {}

		~Context()
		{
			for (int i = _orderAdded.size() - 1; i >= 0; i--)
			{
				auto id = _orderAdded[i];
				_destructors[id](_objects[id]);
			}
		}

		template <typename T>
		T& Add(T* obj)
		{
			if (_locked)
			{
				LOG_ERROR("Attempted to add to a locked context!");
				throw std::runtime_error("Attempted to add to a locked context!");
			}
			std::type_index id = typeid(T);
			assert(_objects.find(id) == _objects.end());
			_objects[id] = obj;
			_destructors[id] = [](void* obj) { delete static_cast<T*>(obj); };
			_orderAdded.push_back(id);
			return *obj;
		}

		template <typename T>
		T& Get()
		{
			auto it = _objects.find(typeid(T));
			if (it == _objects.end())
			{
				if (_parent == nullptr)
					throw std::runtime_error("Attempted to get object that doesn't exist in this context!");
				return _parent->Get<T>();
			}
			return *static_cast<T*>(it->second);
		}

		template <typename T>
		T* TryGet()
		{
			auto it = _objects.find(typeid(T));
			if (it == _objects.end())
			{
				if (_parent == nullptr)
					return nullptr;
				return _parent->TryGet<T>();
			}
			return static_cast<T*>(it->second);
		}

		void Lock()
		{
			_locked = true;
		}

	private:
		std::unordered_map<std::type_index, void*> _objects;
		std::unordered_map<std::type_index, std::function<void(void*)>> _destructors;
		std::vector<std::type_index> _orderAdded;
		Context* _parent;
		bool _locked = false;
	};
}