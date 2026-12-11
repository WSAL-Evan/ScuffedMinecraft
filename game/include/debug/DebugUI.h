#pragma once

#include <wv/rendering/RenderingHooks.h>
#include <wv/ecs/EntityManager.h>
#include <wv/scenes/Scene.h>

namespace ScuffedMinecraft
{
	struct DebugUI
	{
		DebugUI() = default;
		DebugUI(WillowVox::EntityID playerEntity, WillowVox::Scene& scene);

		WillowVox::EntityID playerEntity;
		WillowVox::DebugUIHook hook;
	};
}