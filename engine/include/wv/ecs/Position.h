#pragma once

#include <wv/ecs/EntityManager.h>
#include <wv/pch.h>

namespace WillowVox
{
	struct Position
	{
		Position() = default;
		Position(const glm::vec3& pos);

		glm::vec3 position = glm::vec3(0.0f);
		glm::vec3 previousPosition = glm::vec3(0.0f);

		void SnapTo(const glm::vec3& pos);

		glm::vec3 GetPos(float tickPercent) const;
	};

	void PositionSystem(EntityManager& entities);
}