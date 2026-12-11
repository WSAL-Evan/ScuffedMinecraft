#pragma once

#include <wv/scenes/scene.h>
#include <wv/core.h>

namespace ScuffedMinecraft
{
	struct Movement
	{
		enum MoveType
		{
			Walk,
			Fly
		};

		MoveType moveType;

		float movementSpeed = 1.96f;
		float movementSpeedMultiplier = 1.0f;
		float jumpStrength = 8.4f;
		float jumpKick = 0.0f;
		int jumpDelay = 9;

		glm::vec2 moveInput = glm::vec3(0); // x = side, y = front
		bool jumpInput = false;
		bool descendInput = false;

		int jumpDelayRemaining = 0;
		bool tickIsGrounded = false;
		glm::vec3 tickDirection = glm::vec3(0);
	};

	constexpr float GRAVITY = 1.6f;
	constexpr float VERTICAL_DRAG = 0.98f;
	constexpr float HORIZONTAL_AIR_FRICTION = 0.91f;
	constexpr float HORIZONTAL_GROUND_FRICTION = 0.6f;

	void MovementSystem(WillowVox::SceneContext& ctx, float deltaTime);
	void MovementPhysicsSystem(WillowVox::SceneContext& ctx, float deltaTime);
}