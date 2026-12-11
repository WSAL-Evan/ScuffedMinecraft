#include <wv/events/EventListener.h>

#include <wv/events/GlobalEvents.h>

namespace WillowVox
{
	std::unordered_map<std::type_index, std::vector<EventListener*>> WillowVox::GlobalEvents::_listeners;

	EventListener::EventListener(std::type_index eventType, std::function<void(void*)> func)
		: _eventType(eventType), _func(func), _subscribed(true)
	{

	}

	EventListener::~EventListener()
	{
		if (_subscribed)
			GlobalEvents::RemoveListener(_eventType, this);
	}

	void EventListener::PushEvent(void* event)
	{
		_func(event);
	}

	void EventListener::MarkUnsubscribed()
	{
		_subscribed = false;
	}
}