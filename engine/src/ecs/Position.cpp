#include <wv/ecs/Position.h>

#include <wv/ecs/EntityView.h>

namespace WillowVox
{
	Position::Position(const glm::vec3& pos)
		: position(pos), previousPosition(pos) {}

	void Position::SnapTo(const glm::vec3& pos)
	{
		position = pos;
		previousPosition = pos;
	}

	glm::vec3 Position::GetPos(float tickPercent) const
	{
		return glm::mix(previousPosition, position, tickPercent);
	}

	void PositionSystem(EntityManager& entities)
	{
		for (auto [e, pos] : entities.View<Position>())
		{
			pos.previousPosition = pos.position;
		}
	}
}