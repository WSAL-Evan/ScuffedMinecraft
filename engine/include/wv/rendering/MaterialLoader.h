#pragma once

#include <wv/assets/AssetManager.h>
#include <wv/rendering/Renderer.h>
#include <wv/rendering/Material.h>
#include <wv/pch.h>

namespace WillowVox
{
	std::optional<Material> LoadMaterial(const std::string& name, Renderer& renderer, AssetManager& assets);
}