#include <entities/EntitySpawning.h>

#include <Player.h>
#include <world/ChunkManager.h>
#include <world/WorldCoords.h>
#include <entities/PassiveMob.h>
#include <entities/Movement.h>
#include <wv/ecs/Position.h>
#include <wv/ecs/Rotation.h>
#include <wv/ecs/EntityView.h>
#include <wv/physics/PhysicsObject.h>
#include <wv/physics/Collider.h>
#include <wv/assets/AssetManager.h>
#include <wv/rendering/MeshRenderer.h>
#include <cstdlib>

using namespace WillowVox;

namespace ScuffedMinecraft
{
	void EntitySpawningSystem(SceneContext& context, float deltaTime)
	{
		auto& chunkManager = context.Get<ChunkManager>();
		auto& entities = context.Entities();
		auto& assets = context.Get<AssetManager>();

		for (auto [ent, player, playerPos] : context.Entities().View<Player, Position>())
		{
			// Count pigs and destroy any out of range of player
			int pigCount = 0;
			for (auto [ent, pos, passiveMob, meshRend] : context.Entities().View<Position, PassiveMob, MeshRenderer>())
			{
				if (glm::distance(playerPos.position, pos.position) > 100.0f)
					entities.DestroyEntity(ent);
				else
				{
					pigCount++;
					int skyLight = chunkManager.GetSkyLightLevel(WorldToBlock(pos.position));
					int blockLight = chunkManager.GetLightLevel(WorldToBlock(pos.position));
					meshRend.objectValues.push_back(ObjectValue::CreateObjectValue<uint32_t>("lightLevel", std::max(skyLight, blockLight)));
				}
			}
			if (pigCount >= 100)
				continue;

			// Pick random spawn position
			glm::ivec3 spawnBlock = WorldToBlock(playerPos.position) + glm::ivec3(std::rand() % 100 - 50, std::rand() % 50 - 25, std::rand() % 100 - 50);
			if (glm::distance(playerPos.position, (glm::vec3)spawnBlock) < 10.0f) continue;

			// Only spawn pig if the spawn block is air and the block below is not
			bool validBlockFound = false;
			int validY = 0;
			for (int y = 0; y >= -10; y--)
			{
				if (chunkManager.GetBlockId(spawnBlock + glm::ivec3(0, y, 0)) != AIR) continue;
				if (chunkManager.GetBlockId(spawnBlock + glm::ivec3(0, y, 0) + glm::ivec3(0, -1, 0)) <= AIR) continue;

				validBlockFound = true;
				validY = y;
				break;
			}
			if (!validBlockFound) continue;

			// Spawn the pig
			EntityID pigEnt = entities.CreateEntity();
			entities.AddComponent<Position>(pigEnt, (glm::vec3)spawnBlock + glm::vec3(0, validY, 0) + glm::vec3(0.5f));
			entities.AddComponent<Rotation>(pigEnt);
			entities.AddComponent<PhysicsObject>(pigEnt);
			entities.AddComponent<Collider>(pigEnt, glm::vec3(0.9f), glm::vec3(0.0f, 0.45f, 0.0f));
			entities.AddComponent<MeshRenderer>(pigEnt, assets.Get<Mesh>("entity/pig"), assets.Get<Material>("entity/pig"));
			entities.AddComponent<Movement>(pigEnt, Movement{ .movementSpeed = 1.0f });
			entities.AddComponent<PassiveMob>(pigEnt);
		}
	}
}