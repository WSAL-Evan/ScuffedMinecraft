#pragma once

#include <wv/scenes/Scene.h>
#include <wv/core.h>

namespace ScuffedMinecraft
{
	struct PassiveMob
	{
		enum AIPhase
		{
			Idle,
			Walking
		};

		AIPhase phase = Idle;
		float phaseTimeRemaining = 0.0f;
	};

	void PassiveMobAISystem(WillowVox::SceneContext& context, float deltaTime);
}