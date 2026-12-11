#include <wv/physics/AABB.h>

namespace WillowVox
{
	bool IsOverlapping(const AABB& a, const AABB& b)
	{
		return a.min.x < b.max.x && a.max.x > b.min.x &&
			   a.min.y < b.max.y && a.max.y > b.min.y &&
			   a.min.z < b.max.z && a.max.z > b.min.z;
	}

	float ClipMovement(const AABB& source, const AABB& target, int axis, float movement)
	{
		constexpr float epsilon = 1e-5f;

		for (int i = 0; i < 3; i++)
		{
			if (i == axis) continue;
			if (source.max[i] - target.min[i] <= epsilon || target.max[i] - source.min[i] <= epsilon)
				return movement;
		}

		if (movement > 0)
		{
			float gap = target.min[axis] - source.max[axis];
			if (gap < -epsilon) return movement;
			return std::min(movement, gap);
		}
		else
		{
			float gap = target.max[axis] - source.min[axis];
			if (gap > epsilon) return movement;
			return std::max(movement, gap);
		}
	}
}