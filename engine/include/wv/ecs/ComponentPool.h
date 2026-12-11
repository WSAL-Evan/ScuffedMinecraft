#pragma once

#include <wv/ecs/ECSDefines.h>

namespace WillowVox
{
	template <typename T>
	void DestroyComponent(void* component)
	{
		static_cast<T*>(component)->~T();
	}

	struct ComponentPool
	{
		ComponentPool(size_t elementSize, void (*destroy)(void*))
		{
			_elementSize = elementSize;
			_destroy = destroy;
		}

		inline void* get(size_t index)
		{
			size_t page = index / COMPONENT_PAGE_SIZE;
			assert(page < _pages.size() && _pages[page] && "No page for this entity");
			return _pages[page].get() + (index % COMPONENT_PAGE_SIZE) * _elementSize;
		}

		inline void* allocateAt(size_t index)
		{
			size_t page = index / COMPONENT_PAGE_SIZE;
			if (page >= _pages.size())
				_pages.resize(page + 1);
			if (!_pages[page])
				_pages[page] = std::unique_ptr<char[]>(new char[COMPONENT_PAGE_SIZE * _elementSize]);
			return get(index);
		}

		inline void destroyAt(size_t index)
		{
			_destroy(get(index));
		}

		int GetPageCount() const
		{
			int pages = 0;
			for (int i = 0; i < _pages.size(); i++)
			{
				if (_pages[i]) pages++;
			}
			return pages;
		}

	private:
		std::vector<std::unique_ptr<char[]>> _pages;
		size_t _elementSize{ 0 };
		void (*_destroy)(void*) { nullptr };
	};
}