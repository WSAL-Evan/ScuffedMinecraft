#include <wv/physics/PhysicsSystem.h>

#include <wv/ecs/Position.h>
#include <wv/ecs/EntityView.h>
#include <wv/physics/PhysicsObject.h>
#include <wv/physics/Collider.h>

namespace WillowVox
{
	void PhysicsSystem::RunPhysics(EntityManager& entities, float deltaTime)
	{
		for (auto [ent, physics, pos] : entities.View<PhysicsObject, Position>())
		{
			if (!physics.enabled) continue;

			glm::vec3 movement = physics.velocity * deltaTime;

			if (auto* collider = entities.TryGetComponent<Collider>(ent))
			{
				AABB region = AABB(pos, *collider);
				region.Expand(movement);

				// Get colliders
				_boxesColliding.clear();
				for (auto [e, p, c] : entities.View<Position, Collider>())
				{
					if (ent == e || c.trigger) continue;
					AABB b = AABB(p, c);
					if (IsOverlapping(region, b))
						_boxesColliding.push_back(b);
				}

				for (auto& hook : _colliderSourceHooks)
					hook(region, _boxesColliding);

				// Resolve collisions and move
				AABB box = AABB(pos, *collider);

				// Y comes first, followed by the bigger of the two other axes
				int axes[3];
				axes[0] = 1;
				axes[1] = std::abs(movement.x) < std::abs(movement.z) ? 2 : 0;
				axes[2] = axes[1] == 0 ? 2 : 0;
				bool verticalCollision = false;
				physics.horizontalCollision = false;

				for (int i = 0; i < 3; i++)
				{
					int axis = axes[i];
					if (movement[axis] == 0.0f)
					{
						physics.lastMovement[axis] = 0;
						continue;
					}

					float dist = movement[axis];
					for (auto& b : _boxesColliding)
						dist = ClipMovement(box, b, axis, dist);
					box.min[axis] += dist;
					box.max[axis] += dist;
					pos.position[axis] += dist;
					physics.lastMovement[axis] = dist;

					if (dist != movement[axis])
					{
						if (axis == 1) verticalCollision = true;
						else
							physics.horizontalCollision = true;
						physics.velocity[axis] = 0.0f;
					}
				}

				if (verticalCollision && movement.y < 0.0f)
					physics.isOnGround = true;
				else
					physics.isOnGround = false;
			}
			else
			{
				pos.position += movement;
				physics.isOnGround = false;
				physics.horizontalCollision = false;
				physics.lastMovement = movement;
			}
		}
	}
}