#pragma once

#include <wv/ecs/ComponentPool.h>
#include <wv/pch.h>
#include <utility>
#include <type_traits>

namespace WillowVox
{
	template <typename... Ts>
	struct EntityView;

	class EntityManager
	{
	private:
		// All of our info about each entity
		struct EntityDesc
		{
			EntityID id;
			ComponentMask mask;
			ComponentMask pending;
		};

		struct PendingRemove
		{
			EntityID entity;
			int componentId;
		};

	public:
		inline bool IsAlive(EntityID id)
		{
			if (id.index >= _entities.size()) return false;
			return _entities[id.index].id == id;
		}

		~EntityManager()
		{
			assert(!_deferring);

			for (auto& e : _entities)
			{
				if (!IsEntityValid(e.id)) continue;

				for (int i = 0; i < e.mask.size(); i++)
				{
					if (e.mask.test(i))
						_componentPools[i]->destroyAt(e.id.index);
				}
			}
		}

		EntityID CreateEntity()
		{
			if (!_freeEntities.empty())
			{
				EntityIndex newIndex = _freeEntities.back();
				_freeEntities.pop_back();
				EntityID newID = EntityID{ .index = newIndex, .version = _entities[newIndex].id.version };
				_entities[newIndex].id = newID;
				return _entities[newIndex].id;
			}
			_entities.push_back({ EntityID{.index = EntityIndex(_entities.size()), .version = 0 }, ComponentMask() });
			return _entities.back().id;
		}

		void DestroyEntity(EntityID id)
		{
			EntityDesc& e = GetDesc(id);
			if (_deferring)
			{
				_pendingDestroys.push_back(id);
				return;
			}

			// Destroy components
			for (int i = 0; i < e.mask.size(); i++)
			{
				if (e.mask.test(i))
					_componentPools[i]->destroyAt(e.id.index);
			}

			// Increment version and free entity
			EntityID newID = EntityID{ .index = EntityIndex(-1), .version = id.version + 1 };
			e.id = newID;

			e.mask.reset();
			_freeEntities.push_back(id.index);
		}

		template <typename T, typename... Args>
		T& AddComponent(EntityID id, Args&&... args)
		{
			static_assert(std::is_destructible_v<T> && std::is_move_constructible_v<T>,
				"Components must be destructible and movable");

			static_assert(alignof(T) <= __STDCPP_DEFAULT_NEW_ALIGNMENT__,
				"Over-aligned components are not supported!");

			EntityDesc& e = GetDesc(id);

			int componentId = GetId<T>();
			assert(!e.mask.test(componentId) && "Entity already has this component!");

			if (_componentPools.size() <= componentId) // Not enough space for component pool
			{
				while (_componentPools.size() <= componentId)
					_componentPools.push_back(nullptr);
			}
			if (_componentPools[componentId] == nullptr) // New component type, make a new pool
			{
				_componentPools[componentId] = std::make_unique<ComponentPool>(sizeof(T), &DestroyComponent<T>);
			}

			// Looks up the component in the pool, and initializes it with placement new
			T* pComponent = new (_componentPools[componentId]->allocateAt(id.index)) T(std::forward<Args>(args)...);

			// Set the bit for this component and return created component
			if (_deferring)
			{
				if (e.pending.none())
					_pendingAdds.push_back(id);
				e.pending.set(componentId);
			}
			else
				e.mask.set(componentId);
			return *pComponent;
		}

		template <typename T>
		bool HasComponent(EntityID id)
		{
			EntityDesc& e = GetDesc(id);

			int componentId = GetId<T>();
			return e.mask.test(componentId);
		}

		template <typename T>
		T* TryGetComponent(EntityID id)
		{
			EntityDesc& e = GetDesc(id);

			int componentId = GetId<T>();
			if (!e.mask.test(componentId))
				return nullptr;

			T* pComponent = static_cast<T*>(_componentPools[componentId]->get(id.index));
			return pComponent;
		}

		template <typename T>
		T& GetComponent(EntityID id)
		{
			EntityDesc& e = GetDesc(id);

			int componentId = GetId<T>();
			assert(e.mask.test(componentId));

			T* pComponent = static_cast<T*>(_componentPools[componentId]->get(id.index));
			return *pComponent;
		}

		template <typename T>
		void RemoveComponent(EntityID id)
		{
			EntityDesc& e = GetDesc(id);

			int componentId = GetId<T>();
			assert(e.mask.test(componentId) && "Entity doesn't have this component!");

			if (_deferring)
			{
				_pendingRemoves.push_back({ e.id, componentId });
				return;
			}

			static_cast<T*>(_componentPools[componentId]->get(id.index))->~T();
			e.mask.reset(componentId);
		}

		template <typename T>
		int GetComponentPoolPages() const
		{
			int componentId = GetId<T>();
			if (_componentPools.size() <= componentId || !_componentPools[componentId]) return 0;

			return _componentPools[componentId]->GetPageCount();
		}

		template <typename... Ts>
		EntityView<Ts...> View()
		{
			return EntityView<Ts...>(this);
		}

		void DeferBegin()
		{
			assert(!_deferring && "Already deferring");
			_deferring = true;
		}

		void DeferEnd()
		{
			assert(_deferring && "Deferring never started");
			_deferring = false;

			for (EntityID id : _pendingAdds)
			{
				EntityDesc& e = GetDesc(id);
				e.mask |= e.pending;
				e.pending.reset();
			}
			_pendingAdds.clear();

			for (PendingRemove& r : _pendingRemoves)
				RemoveComponentById(r.entity, r.componentId);
			_pendingRemoves.clear();

			for (EntityID id : _pendingDestroys)
			{
				if (IsAlive(id))
					DestroyEntity(id);
			}
			_pendingDestroys.clear();
		}

	private:
		inline EntityDesc& GetDesc(EntityID id)
		{
			assert(IsAlive(id));
			return _entities[id.index];
		}

		void RemoveComponentById(EntityID id, int componentId)
		{
			EntityDesc& e = GetDesc(id);

			assert(e.mask.test(componentId) && "Entity doesn't have this component!");

			if (_deferring)
			{
				_pendingRemoves.push_back({ e.id, componentId });
				return;
			}

			_componentPools[componentId]->destroyAt(e.id.index);
			e.mask.reset(componentId);
		}

		std::vector<EntityDesc> _entities;
		std::vector<EntityIndex> _freeEntities;
		std::vector<std::unique_ptr<ComponentPool>> _componentPools;

		bool _deferring = false;
		std::vector<EntityID> _pendingAdds;
		std::vector<PendingRemove> _pendingRemoves;
		std::vector<EntityID> _pendingDestroys;

		template <typename... Ts>
		friend class EntityView;
	};
}