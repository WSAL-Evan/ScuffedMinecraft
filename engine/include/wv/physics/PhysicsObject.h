#pragma once

namespace WillowVox
{
	struct PhysicsObject
	{
		glm::vec3 velocity = glm::vec3(0.0f);

		glm::vec3 lastMovement = glm::vec3(0.0f);
		bool isOnGround = false;
		bool horizontalCollision = false;
		bool enabled = true;
	};
}