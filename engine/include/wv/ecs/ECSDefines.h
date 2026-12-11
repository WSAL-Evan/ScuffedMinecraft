#pragma once

#include <bitset>

namespace WillowVox
{
	typedef uint32_t EntityIndex;
	typedef uint32_t EntityVersion;

	struct EntityID
	{
		EntityIndex index;
		EntityVersion version;

		bool operator==(const EntityID&) const = default;
	};

	constexpr EntityID INVALID_ENTITY{ .index = EntityIndex(-1), .version = 0 };

	inline bool IsEntityValid(EntityID id)
	{
		return id.index != EntityIndex(-1);
	}

	constexpr int MAX_COMPONENTS = 128;
	typedef std::bitset<MAX_COMPONENTS> ComponentMask;

	constexpr size_t COMPONENT_PAGE_SIZE = 1024;
	static_assert((COMPONENT_PAGE_SIZE & (COMPONENT_PAGE_SIZE - 1)) == 0,
		"Page size must be a power of two");

	inline int NextComponentId()
	{
		static int s_counter = 0;
		return s_counter++;
	}

	template <class T>
	int GetId()
	{
		static const int s_componentId = NextComponentId();
		assert(s_componentId < MAX_COMPONENTS && "Too many component types registered!");
		return s_componentId;
	}
}