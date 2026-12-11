#pragma once

#include <world/WorldDefines.h>
#include <wv/scenes/Scene.h>
#include <wv/core.h>

namespace ScuffedMinecraft
{
	struct Player
	{
		bool movementDisabled = false;
		float mouseSensitivity = 0.3f;

		float sprintMultiplier = 0.3f;
		float sprintJumpKick = 4.0f;
		float flyingMultiplier = 1.0f;

		float flightVerticalSpeed = 4.0f;

		float yaw = 0.0f;
		float pitch = 0.0f;
		bool firstFrame = true;

		bool sprinting = false;
		bool prevSprinting = false;
		bool flying = false;
		bool prevFlying = false;

		bool fovSmoothing = false;
		float fovSmoothTime = 0.0f;
		float oldFov;
		float newFov;

		float wTimer = 0.0f;
		float spaceTimer = 0.0f;

		BlockId selectedBlock;
	};

	void PlayerInputSystem(WillowVox::SceneContext& ctx, float deltaTime);
	void PlayerSystem(WillowVox::SceneContext& ctx, float deltaTime);
}