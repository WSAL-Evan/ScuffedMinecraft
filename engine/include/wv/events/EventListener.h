#pragma once

#include <wv/pch.h>
#include <typeindex>

namespace WillowVox
{
	class GlobalEvents;

	class EventListener
	{
	public:
		EventListener(const EventListener&) = delete;
		EventListener& operator=(const EventListener&) = delete;
		~EventListener();

	private:
		EventListener(std::type_index eventType, std::function<void(void*)> func);

		void PushEvent(void* event);
		void MarkUnsubscribed();

		std::type_index _eventType;
		std::function<void(void*)> _func;
		bool _subscribed;

		friend class GlobalEvents;
	};
}