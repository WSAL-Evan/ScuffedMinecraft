#pragma once

#include <wv/rendering/VertexAttribute.h>
#include <wv/rendering/ShaderBinding.h>
#include <wv/rendering/MaterialSettings.h>
#include <wv/pch.h>

namespace WillowVox
{
	class Renderer;

	struct TextureBinding
	{
		std::string name;
		uint32_t binding;
	};

	struct MatValueBindings
	{
		uint32_t binding = 0;
		uint32_t size = 0;
		std::vector<LayoutValue> members;
	};

	struct MaterialLayout
	{
		std::vector<TextureBinding> textures;
		MatValueBindings values;
	};

	class Shader
	{
	public:
		// Should only be called by Renderer
		Shader(Renderer* renderer, void* device, void* setLayouts, void* pipelineLayout, void* shaderModule, const std::vector<ShaderInput>& inputs, const ShaderPushConstants& pushConstants, const MaterialLayout& materialLayout);
		Shader(const Shader& other) = delete;
		Shader& operator=(const Shader& other) = delete;
		Shader(Shader&& other) noexcept;
		Shader& operator=(Shader&& other) noexcept;
		~Shader();

		const void* GetPipeline(const MaterialSettings& settings, const VertexLayout& layout) const;
		void* GetPipelineLayout() const;
		const ShaderPushConstants& GetPushConstants() const;
		const MaterialLayout& GetMaterialLayout() const;
		void* GetSetLayout(uint32_t set) const;

	private:
		struct Impl;
		std::unique_ptr<Impl> _impl;
	};
}