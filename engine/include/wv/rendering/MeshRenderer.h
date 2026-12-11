#pragma once

#include <wv/rendering/Mesh.h>
#include <wv/rendering/Material.h>
#include <wv/assets/AssetManager.h>
#include <wv/pch.h>
#include <cstring>

namespace WillowVox
{
	struct ObjectValue
	{
		template <typename T>
		static ObjectValue CreateObjectValue(const std::string& name, T value)
		{
			ObjectValue v;
			v.name = name;
			v.data.resize(sizeof(T));
			memcpy(v.data.data(), &value, sizeof(T));
			return v;
		}

		std::string name;
		std::vector<char> data;
	};

	struct MeshRenderer
	{
		AssetHandle<Mesh> mesh;
		AssetHandle<Material> material;
		std::vector<ObjectValue> objectValues;
	};
}