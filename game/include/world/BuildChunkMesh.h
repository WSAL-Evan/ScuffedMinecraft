#pragma once

#include <world/Block.h>
#include <world/BlockDisplay.h>
#include <world/ChunkSnapshot.h>
#include <wv/core.h>
#include <wv/registries/Registry.h>

namespace ScuffedMinecraft
{
	WillowVox::Mesh BuildChunkMesh(WillowVox::Renderer& renderer, const ChunkSnapshot& snapshot, WillowVox::Registry<Block, BlockId>& blockRegistry, WillowVox::Registry<BlockDisplay, BlockId>& blockDisplayRegistry, bool smoothLighting);
}