#pragma once

#include <wv/ecs/Position.h>
#include <wv/physics/Collider.h>

namespace WillowVox
{
	struct AABB
	{
		AABB(const glm::vec3& min, const glm::vec3& max)
			: min(min), max(max) {}
		AABB(const Position& pos, const Collider& collider)
		{
			glm::vec3 half = collider.size * 0.5f;
			min = pos.position - half + collider.offset;
			max = pos.position + half + collider.offset;
		}

		void Expand(const glm::vec3& amount)
		{
			if (amount.x > 0)
				max.x += amount.x;
			else
				min.x += amount.x;
			if (amount.y > 0)
				max.y += amount.y;
			else
				min.y += amount.y;
			if (amount.z > 0)
				max.z += amount.z;
			else
				min.z += amount.z;
		}

		glm::vec3 min;
		glm::vec3 max;
	};

	bool IsOverlapping(const AABB& a, const AABB& b);

	float ClipMovement(const AABB& source, const AABB& target, int axis, float movement);
}