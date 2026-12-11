#include <wv/rendering/Material.h>

#include <wv/rendering/Renderer.h>
#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
#include <vulkan/vulkan.hpp>
#include <vk_mem_alloc.h>

namespace WillowVox
{
	struct Material::Impl
	{
		Renderer* renderer;
		const Shader* shader;
		vk::Device device;
		VmaAllocator allocator;
		vk::DescriptorPool descriptorPool;
		vk::Sampler sampler;
		vk::DescriptorSet set;
		vk::Buffer buffer;
		VmaAllocation allocation;
		void* mappedData;
		MaterialSettings settings;
		RenderStage stage;

		~Impl()
		{
			if (set)
			{
				renderer->QueueDeletion([device = device, pool = descriptorPool, set = set] {
						device.freeDescriptorSets(pool, set);
				});
			}
			
			if (buffer)
			{
				renderer->QueueDeletion([allocator = allocator, buffer = buffer, allocation = allocation] {
					vmaDestroyBuffer(allocator, buffer, allocation);
				});
			}
		}
	};

	Material::Material(Renderer* renderer, const Shader* shader, void* device, void* allocator, void* descriptorPool, void* sampler, void* descriptorSet, void* buffer, void* allocation, void* mappedData, const MaterialSettings& settings, RenderStage stage)
	{
		_impl = std::make_unique<Impl>();
		_impl->renderer = renderer;
		_impl->shader = shader;
		_impl->device = *static_cast<vk::Device*>(device);
		_impl->allocator = *static_cast<VmaAllocator*>(allocator);
		_impl->descriptorPool = *static_cast<vk::DescriptorPool*>(descriptorPool);
		_impl->sampler = *static_cast<vk::Sampler*>(sampler);
		_impl->set = *static_cast<vk::DescriptorSet*>(descriptorSet);
		_impl->buffer = *static_cast<vk::Buffer*>(buffer);
		_impl->allocation = *static_cast<VmaAllocation*>(allocation);
		_impl->mappedData = mappedData;
		_impl->settings = settings;
		_impl->stage = stage;
	}

	Material::Material(Material&& other) noexcept = default;
	Material& Material::operator=(Material&& other) noexcept = default;
	Material::~Material() = default;

	void Material::SetValueBytes(const std::string& name, const void* data, uint32_t size)
	{
		auto& layout = _impl->shader->GetMaterialLayout();
		for (auto& member : layout.values.members)
		{
			if (member.name != name) continue;

			memcpy((uint8_t*)_impl->mappedData + member.offset, data, member.size);
			vmaFlushAllocation(_impl->allocator, _impl->allocation, member.offset, member.size);
		}
	}

	void Material::SetTexture(const std::string& name, const Texture& texture)
	{
		auto& layout = _impl->shader->GetMaterialLayout();
		for (auto& tex : layout.textures)
		{
			if (tex.name != name) continue;

			vk::DescriptorImageInfo imageInfo{
				.sampler = _impl->sampler,
				.imageView = *static_cast<vk::ImageView*>(texture.GetImageView()),
				.imageLayout = vk::ImageLayout::eShaderReadOnlyOptimal
			};
			vk::WriteDescriptorSet write{
				.dstSet = _impl->set,
				.dstBinding = tex.binding,
				.descriptorCount = 1,
				.descriptorType = vk::DescriptorType::eCombinedImageSampler,
				.pImageInfo = &imageInfo
			};
			_impl->device.updateDescriptorSets(write, {});
		}
	}

	const Shader* Material::GetShader() const
	{
		return _impl->shader;
	}

	bool Material::HasSet() const
	{
		return _impl->set != nullptr;
	}

	const void* Material::GetSet() const
	{
		return &_impl->set;
	}

	const MaterialSettings& Material::GetSettings() const
	{
		return _impl->settings;
	}

	RenderStage Material::GetStage() const
	{
		return _impl->stage;
	}
}