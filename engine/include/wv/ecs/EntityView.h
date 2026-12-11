#pragma once

#include <wv/ecs/EntityManager.h>
#include <wv/pch.h>
#include <tuple>

namespace WillowVox
{
	template <typename... Ts>
	struct EntityView
	{
		EntityView(EntityManager* manager)
			: _manager(manager), _end(manager->_entities.size())
		{
			(_mask.set(GetId<Ts>()), ...);
		}

		bool Matches(size_t index) const
		{
			const EntityManager::EntityDesc& desc = _manager->_entities[index];
			return IsEntityValid(desc.id) && (desc.mask & _mask) == _mask;
		}

		void SeekNext(size_t& index) const
		{
			while (index < _end && !Matches(index))
				index++;
		}

		struct Iterator
		{
			std::tuple<EntityID, Ts&...> operator*() const
			{
				EntityManager& m = *_view->_manager;
				return std::tuple<EntityID, Ts&...>(
					m._entities[_index].id,
					*static_cast<Ts*>(m._componentPools[GetId<Ts>()]->get(_index))...);
			}

			bool operator!=(const Iterator& other) const
			{
				return _index != other._index;
			}

			Iterator& operator++()
			{
				_index++;
				_view->SeekNext(_index);
				return *this;
			}

			const EntityView* _view = nullptr;
			size_t _index = 0;
		};

		Iterator begin() const
		{
			size_t index = 0;
			SeekNext(index);
			return Iterator{ this, index };
		}

		Iterator end() const
		{
			return Iterator{ this, _end };
		}

		EntityManager* _manager = nullptr;
		ComponentMask _mask;
		size_t _end = 0;
	};
}