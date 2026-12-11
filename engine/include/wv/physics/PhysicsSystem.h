#pragma once

#include <wv/ecs/EntityManager.h>
#include <wv/physics/AABB.h>
#include <wv/pch.h>

namespace WillowVox
{
	class PhysicsSystem
	{
	public:
		void AddColliderSourceHook(std::function<void(const AABB& region, std::vector<AABB>& colliders)> hook)
		{
			_colliderSourceHooks.push_back(hook);
		}

		void RunPhysics(EntityManager& entities, float deltaTime);

	private:
		std::vector<std::function<void(const AABB& region, std::vector<AABB>& colliders)>> _colliderSourceHooks;
		std::vector<AABB> _boxesColliding;
	};
}