#pragma once

#include <wv/rendering/Material.h>
#include <wv/rendering/Mesh.h>
#include <wv/rendering/MeshRenderer.h>
#include <wv/ecs/Position.h>
#include <wv/ecs/Rotation.h>
#include <wv/pch.h>

namespace WillowVox
{
	struct RenderListEntry
	{
		const Mesh& mesh;
		const Material& material;
		glm::mat4 model;
		std::vector<uint8_t> values;

		template <typename T>
		void SetValue(const std::string& name, const T& value)
		{
			static_assert(std::is_trivially_copyable_v<T>, "Per-object values must be plain data");
			SetValueBytes(name, &value, sizeof(T));
		}

		void SetValueBytes(const std::string& name, const void* data, uint32_t size)
		{
			for (const auto& member : material.GetShader()->GetPushConstants().members)
			{
				if (member.name != name) continue;
				if (member.offset + size > values.size()) return;
				std::memcpy(values.data() + member.offset, data, size);
				return;
			}
		}
	};

	class Renderer;

	class RenderList
	{
	public:
		RenderListEntry* Add(const MeshRenderer& meshRenderer, const Position& pos, const Rotation& rot)
		{
			if (!meshRenderer.mesh || !meshRenderer.material)
				return nullptr;

			auto& entry = Emplace(*meshRenderer.mesh, *meshRenderer.material, CreateModelMatrix(pos, rot));
			ApplyValues(entry, meshRenderer);
			return &entry;
		}

		RenderListEntry& Add(const Mesh& mesh, const Material& material, const Position& pos, const Rotation& rot)
		{
			return Emplace(mesh, material, CreateModelMatrix(pos, rot));
		}

		RenderListEntry* Add(const AssetHandle<Mesh>& mesh, const AssetHandle<Material>& material, const Position& pos, const Rotation& rot)
		{
			if (!mesh || !material)
				return nullptr;

			return &Emplace(*mesh, *material, CreateModelMatrix(pos, rot));
		}

		RenderListEntry* Add(const MeshRenderer& meshRenderer, const glm::vec3& pos = glm::vec3(0), const glm::quat& rot = glm::identity<glm::quat>())
		{
			if (!meshRenderer.mesh || !meshRenderer.material)
				return nullptr;

			auto& entry = Emplace(*meshRenderer.mesh, *meshRenderer.material, CreateModelMatrix(pos, rot));
			ApplyValues(entry, meshRenderer);
			return &entry;
		}

		RenderListEntry& Add(const Mesh& mesh, const Material& material, const glm::vec3& pos = glm::vec3(0), const glm::quat& rot = glm::identity<glm::quat>())
		{
			return Emplace(mesh, material, CreateModelMatrix(pos, rot));
		}

		RenderListEntry* Add(const AssetHandle<Mesh>& mesh, const AssetHandle<Material>& material, const glm::vec3& pos = glm::vec3(0), const glm::quat& rot = glm::identity<glm::quat>())
		{
			if (!mesh || !material)
				return nullptr;
			return &Emplace(*mesh, *material, CreateModelMatrix(pos, rot));
		}

		const std::vector<RenderListEntry>& GetList(RenderStage stage) const { return _lists[(int)stage]; }

	private:
		void StartFrame(float tickPercent)
		{
			for (auto& list : _lists)
				list.clear();
			_tickPercent = tickPercent;
		}

		RenderListEntry& Emplace(const Mesh& mesh, const Material& material, const glm::mat4& model)
		{
			std::vector<RenderListEntry>& list = _lists[(int)material.GetStage()];

			const auto& push = material.GetShader()->GetPushConstants();
			RenderListEntry& entry = list.emplace_back(mesh, material, model, std::vector<uint8_t>(push.size));
			entry.SetValue("model", model);
			return entry;
		}

		static void ApplyValues(RenderListEntry& entry, const MeshRenderer& meshRenderer)
		{
			for (const auto& v : meshRenderer.objectValues)
				entry.SetValueBytes(v.name, v.data.data(), v.data.size());
		}

		inline glm::mat4 CreateModelMatrix(const glm::vec3& pos, const glm::quat& rot)
		{
			auto model = glm::translate(glm::mat4(1.0f), pos);
			model *= glm::mat4_cast(rot);
			return model;
		}

		inline glm::mat4 CreateModelMatrix(const Position& pos, const Rotation& rot)
		{
			return CreateModelMatrix(pos.GetPos(_tickPercent), rot.GetRotation(_tickPercent));
		}

		float _tickPercent = 0.0f;
		std::array<std::vector<RenderListEntry>, renderStageCount> _lists;

		friend class Renderer;
	};
}