#pragma once

#include <world/Block.h>
#include <world/BlockDisplay.h>
#include <WorldScene.h>
#include <CreateCubeMesh.h>
#include <world/ChunkVertex.h>
#include <SMCDefines.h>
#include <wv/assets/AssetManager.h>
#include <wv/registries/Registry.h>
#include <wv/rendering/Renderer.h>
#include <wv/files/Files.h>
#include <wv/files/JSON.h>
#include <wv/core.h>

using namespace WillowVox;

namespace ScuffedMinecraft
{
	class ScuffedMinecraftSetup : public IAppSetup
	{
	public:
		AppConfig UseConfig() override
		{
			return AppConfig{
				.name = "Scuffed Minecraft",
				.width = 1920,
				.height = 1080,
				.ticksPerSecond = TPS
			};
		}

		void RegisterBlock(Registry<Block, BlockId>& blockRegistry, Registry<BlockDisplay, BlockId>& blockDisplayRegistry,
			const std::string& name, Block&& block, BlockDisplay&& display)
		{
			blockRegistry.Add(name, std::move(block));
			blockDisplayRegistry.Add(name, std::move(display));
		}

		void Setup(App& app) override
		{
			auto& renderer = app.Get<Renderer>();
			renderer.SetClearColor({ 0.4f, 0.6f, 0.9f, 1.0f });

			// Create assets
			auto& assets = app.Get<AssetManager>();

			// Register blocks
			auto& blockRegistry = app.Add<Registry<Block, BlockId>>(new Registry<Block, BlockId>());
			auto& blockDisplayRegistry = app.Add<Registry<BlockDisplay, BlockId>>(new Registry<BlockDisplay, BlockId>());

			RegisterBlock(blockRegistry, blockDisplayRegistry, "invalid", { .name = "INVALID", .solid = false }, { 0.0f, 0.0f, 0.0f, 0.0f });
			RegisterBlock(blockRegistry, blockDisplayRegistry, "air", { .name = "Air", .solid = false }, { 0.0f, 0.0f, 0.0f, 0.0f });
			RegisterBlock(blockRegistry, blockDisplayRegistry, "dirt_block", { .name = "Dirt Block" }, { 0.0f, 0.25f, 0.0f, 0.25f });
			RegisterBlock(blockRegistry, blockDisplayRegistry, "grass_block", { .name = "Grass Block" },
				{ 0.25f, 0.5f, 0.0f, 0.25f,  0.0f, 0.25f, 0.0f, 0.25f,  0.0f, 0.25f, 0.25f, 0.5f });
			RegisterBlock(blockRegistry, blockDisplayRegistry, "stone_block", { .name = "Stone Block" }, { 0.25f, 0.5f, 0.25f, 0.5f });
			RegisterBlock(blockRegistry, blockDisplayRegistry, "glowstone", { .name = "Glowstone", .emitsLight = true, .lightLevel = 15 }, { 0.5f, 0.75f, 0.0f, 0.25f });
			RegisterBlock(blockRegistry, blockDisplayRegistry, "log", { .name = "Log" },
				{ 0.75f, 1.0f, 0.25f, 0.5f, 0.75f, 1.0f, 0.25f, 0.5f, 0.75f, 1.0f, 0.0f, 0.25f });
			RegisterBlock(blockRegistry, blockDisplayRegistry, "leaves", { .name = "Leaves", .transparent = true, .lightBlocked = 4 }, { 0.5f, 0.75f, 0.25f, 0.5f });
			RegisterBlock(blockRegistry, blockDisplayRegistry, "grass", { .name = "Grass", .solid = false, .transparent = true }, { 0.0f, 0.25f, 0.5f, 0.75f, true });
			RegisterBlock(blockRegistry, blockDisplayRegistry, "dandelion", { .name = "Dandelion", .solid = false, .transparent = true }, { 0.25f, 0.5f, 0.5f, 0.75f, true });
			RegisterBlock(blockRegistry, blockDisplayRegistry, "rose", { .name = "Rose", .solid = false, .transparent = true }, { 0.5f, 0.75f, 0.5f, 0.75f, true });
			RegisterBlock(blockRegistry, blockDisplayRegistry, "blue_orchid", { .name = "Blue Orchid", .solid = false, .transparent = true }, { 0.75f, 1.0f, 0.5f, 0.75f, true });
			RegisterBlock(blockRegistry, blockDisplayRegistry, "tall_grass_bottom", { .name = "Tall Grass Bottom", .solid = false, .transparent = true }, { 0.0f, 0.25f, 0.75f, 1.0f, true });
			RegisterBlock(blockRegistry, blockDisplayRegistry, "tall_grass_top", { .name = "Tall Grass Top", .solid = false, .transparent = true }, { 0.25f, 0.5f, 0.75f, 1.0f, true });

			blockRegistry.Lock();
			blockDisplayRegistry.Lock();

			Input::SetMouseMode(MouseMode::DISABLED);

			// Register scene
			app.AddScene<WorldSceneSetup>("world");
			app.SetDefaultScene("world");
		}
	};
}