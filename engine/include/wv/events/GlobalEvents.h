#pragma once

#include <wv/events/EventListener.h>
#include <wv/pch.h>
#include <typeindex>
#include <typeinfo>

namespace WillowVox
{
	class GlobalEvents
	{
	public:
		template <typename T>
		[[nodiscard]] static std::unique_ptr<EventListener> AddListener(std::function<void(T&)> func)
		{
			std::type_index t = typeid(T);
			EventListener* l = new EventListener(t, [func](void* event) {
				func(*static_cast<T*>(event));
				});
			_listeners[t].push_back(l);
			return std::unique_ptr<EventListener>(l);
		}

		template <typename T>
		static void Push(T& event)
		{
			std::type_index t = typeid(T);
			for (auto& listener : _listeners[t])
				listener->PushEvent(&event);
		}

	private:
		static void RemoveListener(std::type_index eventType, EventListener* listener)
		{
			std::erase(_listeners[eventType], listener);
		}

		static std::unordered_map<std::type_index, std::vector<EventListener*>> _listeners;

		friend class EventListener;
	};
}