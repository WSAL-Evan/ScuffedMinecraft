#pragma once

#include <wv/assets/AssetManager.h>
#include <wv/rendering/Renderer.h>
#include <wv/rendering/Mesh.h>
#include <wv/pch.h>

namespace WillowVox
{
	std::optional<Mesh> LoadModel(const std::string& name, Renderer& renderer, AssetManager& assets);
}