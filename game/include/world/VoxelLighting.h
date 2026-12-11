#pragma once

#include <world/ChunkHolder.h>
#include <world/WorldDefines.h>
#include <world/Block.h>
#include <wv/registries/Registry.h>
#include <unordered_set>

namespace ScuffedMinecraft
{
	class ChunkManager;

	namespace VoxelLighting
	{
		std::vector<ChunkHolder*> AddLightSource(ChunkManager* chunkManager, WillowVox::Registry<Block, BlockId>& registry, ChunkHolder* chunkHolder, int x, int y, int z, int lightLevel);
		std::vector<ChunkHolder*> RemoveLightSource(ChunkManager* chunkManager, WillowVox::Registry<Block, BlockId>& registry, ChunkHolder* chunkHolder, int x, int y, int z);

		std::vector<ChunkHolder*> AddLightBlocker(ChunkManager* chunkManager, WillowVox::Registry<Block, BlockId>& registry, ChunkHolder* chunkHolder, int x, int y, int z);
		std::vector<ChunkHolder*> RemoveLightBlocker(ChunkManager* chunkManager, WillowVox::Registry<Block, BlockId>& registry, ChunkHolder* chunkHolder, int x, int y, int z);

		std::vector<ChunkHolder*> AddSkyLightBlocker(ChunkManager* chunkManager, WillowVox::Registry<Block, BlockId>& registry, ChunkHolder* chunkHolder, int x, int y, int z);
		std::vector<ChunkHolder*> RemoveSkyLightBlocker(ChunkManager* chunkManager, WillowVox::Registry<Block, BlockId>& registry, ChunkHolder* chunkHolder, int x, int y, int z);

		std::vector<ChunkHolder*> CalculateFullLighting(ChunkManager* chunkManager, WillowVox::Registry<Block, BlockId>& registry, ChunkHolder* chunkHolder);
	}
}