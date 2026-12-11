#pragma once

#include <world/WorldGen.h>
#include <world/Block.h>
#include <world/BlockDisplay.h>
#include <world/ChunkManager.h>
#include <entities/Movement.h>
#include <entities/PassiveMob.h>
#include <entities/EntitySpawning.h>
#include <debug/DebugUI.h>
#include <Player.h>
#include <wv/ecs/Position.h>
#include <wv/ecs/Rotation.h>
#include <wv/physics/PhysicsObject.h>
#include <wv/scenes/Scene.h>
#include <wv/registries/Registry.h>
#include <wv/rendering/Shader.h>
#include <wv/assets/AssetManager.h>
#include <cpu_count.h>

using namespace WillowVox;

namespace ScuffedMinecraft
{
	class WorldSceneSetup : public ISceneSetup
	{
    public:
		void Setup(Scene& scene) override
		{
            auto& blockRegistry = scene.Get<Registry<Block, BlockId>>();
            auto& blockDisplayRegistry = scene.Get<Registry<BlockDisplay, BlockId>>();
            auto& renderer = scene.Get<Renderer>();
            auto& assets = scene.Get<AssetManager>();
            auto& entities = scene.Entities();

            // Create player
            EntityID playerEnt = entities.CreateEntity();
            auto& player = entities.AddComponent<Player>(playerEnt);
            auto& playerPos = entities.AddComponent<Position>(playerEnt, glm::vec3{ 0.0f, 25.0f, 0.0f });
            entities.AddComponent<Rotation>(playerEnt);
            entities.AddComponent<PhysicsObject>(playerEnt);
            entities.AddComponent<Collider>(playerEnt, glm::vec3(0.6f, 1.8f, 0.6f), glm::vec3(0, -0.72f, 0));
            entities.AddComponent<Camera>(playerEnt);
            entities.AddComponent<Movement>(playerEnt);

            BlockId glowstoneId = blockRegistry.GetId("glowstone");
            player.selectedBlock = glowstoneId;

            // Create world gen
            BlockId grassBlockId = blockRegistry.GetId("grass_block");
            BlockId dirtBlockId = blockRegistry.GetId("dirt_block");
            BlockId stoneBlockId = blockRegistry.GetId("stone_block");
            BlockId logId = blockRegistry.GetId("log");
            BlockId leavesId = blockRegistry.GetId("leaves");
            BlockId grassId = blockRegistry.GetId("grass");
            BlockId dandelionId = blockRegistry.GetId("dandelion");
            BlockId roseId = blockRegistry.GetId("rose");
            BlockId blueOrchidId = blockRegistry.GetId("blue_orchid");
            BlockId tallGrassBottomId = blockRegistry.GetId("tall_grass_bottom");
            BlockId tallGrassTopId = blockRegistry.GetId("tall_grass_top");
            auto worldGen = std::make_shared<WorldGen>(
                0.0f, 10.0f, 100.0f, 2, 0.3f, 4.0f,
                30.0f, 2, 0.25f, 3.0f, 0.8f,
                grassBlockId, dirtBlockId, stoneBlockId,
                std::vector<WorldFeature>{
                WorldFeature{
                    .layers = {
                        {
                            { AIR, AIR, AIR, AIR, AIR },
                            { AIR, AIR, AIR, AIR, AIR },
                            { AIR, AIR, dirtBlockId, AIR, AIR },
                            { AIR, AIR, AIR, AIR, AIR },
                            { AIR, AIR, AIR, AIR, AIR },
                        },
                        {
                            { AIR, AIR, AIR, AIR, AIR },
                            { AIR, AIR, AIR, AIR, AIR },
                            { AIR, AIR, logId, AIR, AIR },
                            { AIR, AIR, AIR, AIR, AIR },
                            { AIR, AIR, AIR, AIR, AIR },
                        },
                        {
                            { AIR, AIR, AIR, AIR, AIR },
                            { AIR, AIR, AIR, AIR, AIR },
                            { AIR, AIR, logId, AIR, AIR },
                            { AIR, AIR, AIR, AIR, AIR },
                            { AIR, AIR, AIR, AIR, AIR },
                        },
                        {
                            { AIR, leavesId, leavesId, leavesId, AIR },
                            { leavesId, leavesId, leavesId, leavesId, leavesId },
                            { leavesId, leavesId, logId, leavesId, leavesId },
                            { leavesId, leavesId, leavesId, leavesId, leavesId },
                            { AIR, leavesId, leavesId, leavesId, AIR },
                        },
                        {
                            { AIR, leavesId, leavesId, leavesId, AIR },
                            { leavesId, leavesId, leavesId, leavesId, leavesId },
                            { leavesId, leavesId, logId, leavesId, leavesId },
                            { leavesId, leavesId, leavesId, leavesId, leavesId },
                            { AIR, leavesId, leavesId, leavesId, AIR },
                        },
                        {
                            { AIR, AIR, AIR, AIR, AIR },
                            { AIR, leavesId, leavesId, leavesId, AIR },
                            { AIR, leavesId, logId, leavesId, AIR },
                            { AIR, leavesId, leavesId, leavesId, AIR },
                            { AIR, AIR, AIR, AIR, AIR },
                        },
                        {
                            { AIR, AIR,      AIR,      AIR,      AIR },
                            { AIR, AIR,      leavesId, AIR,      AIR },
                            { AIR, leavesId, leavesId, leavesId, AIR },
                            { AIR, AIR,      leavesId, AIR,      AIR },
                            { AIR, AIR,      AIR,      AIR,      AIR },
                        }
                    },
                    .replace = {
                        {
                            { false, false, false, false, false },
                            { false, false, false, false, false },
                            { false, false, true, false, false },
                            { false, false, false, false, false },
                            { false, false, false, false, false },
                        },
                        {
                            { false, false, false, false, false },
                            { false, false, false, false, false },
                            { false, false, true, false, false },
                            { false, false, false, false, false },
                            { false, false, false, false, false },
                        },
                        {
                            { false, false, false, false, false },
                            { false, false, false, false, false },
                            { false, false, true, false, false },
                            { false, false, false, false, false },
                            { false, false, false, false, false },
                        },
                        {
                            { false, false, false, false, false },
                            { false, false, false, false, false },
                            { false, false, true, false, false },
                            { false, false, false, false, false },
                            { false, false, false, false, false },
                        },
                        {
                            { false, false, false, false, false },
                            { false, false, false, false, false },
                            { false, false, true, false, false },
                            { false, false, false, false, false },
                            { false, false, false, false, false },
                        },
                        {
                            { false, false, false, false, false },
                            { false, false, false, false, false },
                            { false, false, true, false, false },
                            { false, false, false, false, false },
                            { false, false, false, false, false },
                        },
                        {
                            { false, false, false, false, false },
                            { false, false, false, false, false },
                            { false, false, false, false, false },
                            { false, false, false, false, false },
                            { false, false, false, false, false },
                        }
                    },
                    .center = { -2, 0, -2 },
                    .placementChance = 0.01f },

                    WorldFeature{
                        .layers = { { { grassId } } },
                        .replace = { { { false } } },
                        .center = { 0, 1, 0 },
                        .placementChance = 0.1f
                    },
                    WorldFeature{
                       .layers = { { { dandelionId } } },
                       .replace = { { { false } } },
                       .center = { 0, 1, 0 },
                       .placementChance = 0.01f
                    },
                    WorldFeature{
                       .layers = { { { roseId } } },
                       .replace = { { { false } } },
                       .center = { 0, 1, 0 },
                       .placementChance = 0.01f
                    },
                    WorldFeature{
                       .layers = { { { blueOrchidId } } },
                       .replace = { { { false } } },
                       .center = { 0, 1, 0 },
                       .placementChance = 0.01f
                    },
                    WorldFeature{
                       .layers = { { { tallGrassBottomId } },
                                    { { tallGrassTopId } } },
                       .replace = { { { false } },
                                    { { false } } },
                       .center = { 0, 1, 0 },
                       .placementChance = 0.01f
                }
            });

            // Create chunk manager
            LOG_INFO("Physical CPU Cores: %d", cpu_count());
            auto material = assets.Get<WillowVox::Material>("chunk_material");
            auto& chunkManager = scene.Add<ChunkManager>(new ChunkManager(renderer, *material.Get(), &playerPos, blockRegistry, blockDisplayRegistry, std::max(1, (int)cpu_count() - 2), worldGen));
            chunkManager.SetRenderDistance(10, 2);

            // Register systems
            scene.AddSystem(&PlayerInputSystem, Scene::Phase::Input);

            scene.AddSystem(&PassiveMobAISystem, Scene::Phase::Update);
            scene.AddSystem(&EntitySpawningSystem, Scene::Phase::Update);

            scene.AddSystem(&MovementPhysicsSystem, Scene::Phase::Physics);
            scene.AddSystem(&PlayerSystem, Scene::Phase::Physics);
            scene.AddSystem(&MovementSystem, Scene::Phase::Physics);

            scene.Physics().AddColliderSourceHook([chunkManager = &chunkManager](const AABB& region, std::vector<AABB>& colliders) {
                chunkManager->GetColliders(region, colliders);
            });

            // Debug UI
            entities.AddComponent<DebugUI>(playerEnt, playerEnt, scene);
		}
	};
}