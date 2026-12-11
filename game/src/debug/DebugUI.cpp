#include <debug/DebugUI.h>

#include <Player.h>
#include <world/ChunkManager.h>
#include <world/Block.h>
#include <world/WorldCoords.h>
#include <wv/rendering/Renderer.h>
#include <wv/ecs/Position.h>
#include <wv/ecs/Rotation.h>
#include <wv/physics/PhysicsObject.h>
#include <wv/registries/Registry.h>
#include <imgui.h>

using namespace WillowVox;

namespace ScuffedMinecraft
{
	DebugUI::DebugUI(EntityID playerEntity, Scene& scene)
		: playerEntity(playerEntity)
	{
		auto& renderer = scene.Get<Renderer>();
		auto& chunkManager = scene.Get<ChunkManager>();
		auto& blockRegistry = scene.Get<Registry<Block, BlockId>>();
		auto& entities = scene.Entities();

		hook = renderer.AddDebugUIHook([playerEntity, chunkManager = &chunkManager, entities = &entities, blockRegistry = &blockRegistry](float tickPercent) {
			ImGui::Begin("Scuffed Minecraft");

			auto& player = entities->GetComponent<Player>(playerEntity);
			auto& playerPos = entities->GetComponent<Position>(playerEntity);
			auto& playerRot = entities->GetComponent<Rotation>(playerEntity);
			auto& playerPhysics = entities->GetComponent<PhysicsObject>(playerEntity);

			ImGui::Text("Pos: %f %f %f", playerPos.position.x, playerPos.position.y, playerPos.position.z);
			auto eulerRot = glm::degrees(playerRot.Euler());
			ImGui::Text("Rot: %f %f %f", eulerRot.x, eulerRot.y, eulerRot.z);
			ImGui::Text("Velocity: %f %f %f (%f)", playerPhysics.velocity.x, playerPhysics.velocity.y, playerPhysics.velocity.z, glm::length(playerPhysics.velocity));

			auto blockPos = WorldToBlock(playerPos.position);
			auto chunkPos = BlockToChunkId(blockPos);
			auto localChunkPos = BlockToLocal(blockPos);
			ImGui::Text("Block Pos: %d %d %d", blockPos.x, blockPos.y, blockPos.z);
			ImGui::Text("Chunk: %d %d %d (%d %d %d)", chunkPos.x, chunkPos.y, chunkPos.z, localChunkPos.x, localChunkPos.y, localChunkPos.z);
			ImGui::Text("Light: (Block: %d, Sky: %d)", chunkManager->GetLightLevel(blockPos), chunkManager->GetSkyLightLevel(blockPos));

			ImGui::Text("Chunk Holders: %d (Data: %d, Renderers: %d)", chunkManager->GetChunkHolderCount(), chunkManager->GetChunkDataCount(), chunkManager->GetChunkMeshCount());

			ImGui::Text("Selected Block: %d (%s)", player.selectedBlock, blockRegistry->Get(player.selectedBlock).name.c_str());

			ImGui::End();
		});
	}
}