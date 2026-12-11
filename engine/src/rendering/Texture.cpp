#include <wv/rendering/Texture.h>

#include <wv/rendering/Renderer.h>
#include <vulkan/vulkan.hpp>
#include <vk_mem_alloc.h>


namespace WillowVox
{
	struct Texture::Impl
	{
		Renderer* renderer;
		vk::Device device;
		VmaAllocator allocator;
		vk::DescriptorPool descriptorPool;
		vk::Image image;
		VmaAllocation allocation;
		vk::ImageView view;
		vk::DescriptorSetLayout setLayout;
		vk::DescriptorSet set;

		~Impl()
		{
			renderer->QueueDeletion([device = device, allocator = allocator, pool = descriptorPool,
				image = image, allocation = allocation, view = view, setLayout = setLayout, set = set] {
					device.freeDescriptorSets(pool, set);
					device.destroyDescriptorSetLayout(setLayout);
					device.destroyImageView(view);
					vmaDestroyImage(allocator, image, allocation);
			});
		}
	};


	Texture::Texture(Renderer* renderer, void* device, void* allocator, void* descriptorPool, void* image, void* allocation, void* view, void* setLayout, void* descriptorSet)
	{
		_impl = std::make_unique<Impl>();
		_impl->renderer = renderer;
		_impl->device = *static_cast<vk::Device*>(device);
		_impl->allocator = *static_cast<VmaAllocator*>(allocator);
		_impl->descriptorPool = *static_cast<vk::DescriptorPool*>(descriptorPool);
		_impl->image = *static_cast<vk::Image*>(image);
		_impl->allocation = *static_cast<VmaAllocation*>(allocation);
		_impl->view = *static_cast<vk::ImageView*>(view);
		_impl->setLayout = *static_cast<vk::DescriptorSetLayout*>(setLayout);
		_impl->set = *static_cast<vk::DescriptorSet*>(descriptorSet);
	}

	Texture::Texture(Texture&& other) noexcept = default;
	Texture& Texture::operator=(Texture&& other) noexcept = default;
	Texture::~Texture() = default;

	void* Texture::GetDescriptorSet() const
	{
		return &_impl->set;
	}

	void* Texture::GetImageView() const
	{
		return &_impl->view;
	}
}