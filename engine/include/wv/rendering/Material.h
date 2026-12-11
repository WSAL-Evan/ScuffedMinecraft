#pragma once

#include <wv/rendering/Shader.h>
#include <wv/rendering/Texture.h>
#include <wv/rendering/MaterialSettings.h>
#include <wv/rendering/RenderStage.h>
#include <wv/pch.h>

namespace WillowVox
{
	class Renderer;

	class Material
	{
	public:
		// Should only be called by Renderer
		Material(Renderer* renderer, const Shader* shader, void* device, void* allocator, void* descriptorPool, void* sampler, void* descriptorSet, void* buffer, void* allocation, void* mappedData, const MaterialSettings& settings, RenderStage stage);
		Material(const Material& other) = delete;
		Material& operator=(const Material& other) = delete;
		Material(Material&& other) noexcept;
		Material& operator=(Material&& other) noexcept;
		~Material();

		template <typename T>
		void SetValue(const std::string& name, const T& value)
		{
			SetValueBytes(name, &value, sizeof(T));
		}
		void SetValueBytes(const std::string& name, const void* data, uint32_t size);
		void SetTexture(const std::string& name, const Texture& texture);

		const Shader* GetShader() const;
		bool HasSet() const;
		const void* GetSet() const;
		const MaterialSettings& GetSettings() const;
		RenderStage GetStage() const;

	private:
		struct Impl;
		std::unique_ptr<Impl> _impl;
	};
}