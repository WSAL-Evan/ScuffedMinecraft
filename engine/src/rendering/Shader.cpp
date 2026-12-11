#include <wv/rendering/Shader.h>

#include <wv/rendering/Renderer.h>
#include <vulkan/vulkan.hpp>
#include <wv/Logger.h>

namespace WillowVox
{
	struct SettingsAndLayout
	{
		MaterialSettings settings;
		VertexLayout layout;

		bool operator==(const SettingsAndLayout& other) const noexcept = default;
	};

	struct SettingsAndLayoutHasher
	{
		std::size_t operator()(const SettingsAndLayout& s) const noexcept
		{
			std::size_t h = std::hash<VertexLayout>{}(s.layout);
			HashCombine(h, s.settings.depthTest);
			HashCombine(h, s.settings.depthWrite);
			HashCombine(h, static_cast<std::size_t>(s.settings.cull));
			HashCombine(h, static_cast<std::size_t>(s.settings.blend));
			return h;
		}
	};

	struct Shader::Impl
	{
		Renderer* renderer;
		vk::Device device;
		std::vector<vk::DescriptorSetLayout> setLayouts;
		vk::PipelineLayout pipelineLayout;
		vk::ShaderModule shaderModule;
		std::vector<ShaderInput> inputs;
		ShaderPushConstants pushConstants;
		MaterialLayout materialLayout;
		mutable std::unordered_map<SettingsAndLayout, vk::Pipeline, SettingsAndLayoutHasher> pipelines;

		static ShaderInputType TypeOf(VertexAttributeType format)
		{
			if (format <= VertexAttributeType::FLOAT32_4)
				return ShaderInputType::Float;
			else if (format <= VertexAttributeType::INT8_4)
				return ShaderInputType::SInt;
			else return ShaderInputType::UInt;
		}

		void CheckLayout(const VertexLayout& layout) const
		{
			for (const auto& input : inputs)
			{
				auto it = std::find_if(layout.attributes.begin(), layout.attributes.end(),
					[&](const VertexAttribute& a) { return a.location == input.location; });

				if (it == layout.attributes.end())
				{
					LOG_ERROR("Mesh has no vertex input at location %d!", input.location);
					throw std::runtime_error("Mesh has no vertex input at location " + std::to_string(input.location));
				}
				if (TypeOf(it->format) != input.type)
				{
					LOG_ERROR("Location %d is the wrong type of number!", input.location);
					throw std::runtime_error("Location " + std::to_string(input.location) + " is the wrong type of number!");
				}
			}
		}

		const vk::Pipeline& GetPipeline(const MaterialSettings& settings, const VertexLayout& layout) const
		{
			SettingsAndLayout s{ .settings = settings, .layout = layout };
			auto it = pipelines.find(s);
			if (it != pipelines.end())
				return it->second;

			CheckLayout(layout);

			// Create new pipeline
			vk::Pipeline pipeline;
			renderer->CreatePipeline(settings, layout, &pipelineLayout, &shaderModule, &pipeline);
			return pipelines.emplace(s, pipeline).first->second;
		}

		~Impl()
		{
			for (auto& [key, pipeline] : pipelines)
			{
				renderer->DestroyPipeline(&pipeline);
			}

			renderer->QueueDeletion([device = device, shaderModule = shaderModule,
				pipelineLayout = pipelineLayout, setLayouts = setLayouts] {
					device.destroyShaderModule(shaderModule);
					device.destroyPipelineLayout(pipelineLayout);
					for (auto& s : setLayouts)
						device.destroyDescriptorSetLayout(s);
			});
		}
	};

	Shader::Shader(Renderer* renderer, void* device, void* setLayouts, void* pipelineLayout, void* shaderModule, const std::vector<ShaderInput>& inputs, const ShaderPushConstants& pushConstants, const MaterialLayout& materialLayout)
	{
		_impl = std::make_unique<Impl>();
		_impl->renderer = renderer;
		_impl->device = *static_cast<vk::Device*>(device);
		_impl->setLayouts = *static_cast<std::vector<vk::DescriptorSetLayout>*>(setLayouts);
		_impl->pipelineLayout = *static_cast<vk::PipelineLayout*>(pipelineLayout);
		_impl->shaderModule = *static_cast<vk::ShaderModule*>(shaderModule);
		_impl->inputs = inputs;
		_impl->pushConstants = pushConstants;
		_impl->materialLayout = materialLayout;
	}

	Shader::Shader(Shader&& other) noexcept = default;
	Shader& Shader::operator=(Shader&& other) noexcept = default;
	Shader::~Shader() = default;

	const void* Shader::GetPipeline(const MaterialSettings& settings, const VertexLayout& layout) const
	{
		return &_impl->GetPipeline(settings, layout);
	}

	void* Shader::GetPipelineLayout() const
	{
		return &_impl->pipelineLayout;
	}

	const ShaderPushConstants& Shader::GetPushConstants() const
	{
		return _impl->pushConstants;
	}

	const MaterialLayout& Shader::GetMaterialLayout() const
	{
		return _impl->materialLayout;
	}

	void* Shader::GetSetLayout(uint32_t set) const
	{
		if (set >= _impl->setLayouts.size()) return nullptr;
		return &_impl->setLayouts[set];
	}
}