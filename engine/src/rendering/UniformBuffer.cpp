#include <wv/rendering/UniformBuffer.h>

#include <wv/rendering/Renderer.h>
#include <vulkan/vulkan.hpp>
#include <vk_mem_alloc.h>

namespace WillowVox
{
	struct UniformBuffer::Impl
	{
		Renderer* renderer;
		vk::Device device;
		VmaAllocator allocator;
		vk::DescriptorPool descriptorPool;
		uint32_t size;
		std::vector<vk::Buffer> buffers;
		std::vector<VmaAllocation> allocations;
		std::vector<void*> mappedData;
		vk::DescriptorSetLayout setLayout;
		std::vector<vk::DescriptorSet> sets;

		~Impl()
		{
			for (uint32_t i = 0; i < buffers.size(); i++)
			{
				renderer->QueueDeletion([allocator = allocator, buffer = buffers[i], allocation = allocations[i]] {
					vmaDestroyBuffer(allocator, buffer, allocation);
				});
			}

			renderer->QueueDeletion([device = device, pool = descriptorPool, sets = sets, setLayout = setLayout] {
				device.freeDescriptorSets(pool, sets);
				device.destroyDescriptorSetLayout(setLayout);
			});
		}
	};

	UniformBuffer::UniformBuffer(Renderer* renderer, void* device, void* allocator, void* descriptorPool, uint32_t size, void* buffers, void* allocations, const std::vector<void*>& mappedData, void* setLayout, void* sets)
	{
		_impl = std::make_unique<Impl>();
		_impl->renderer = renderer;
		_impl->device = *static_cast<vk::Device*>(device);
		_impl->allocator = *static_cast<VmaAllocator*>(allocator);
		_impl->descriptorPool = *static_cast<vk::DescriptorPool*>(descriptorPool);
		_impl->size = size;
		_impl->buffers = *static_cast<std::vector<vk::Buffer>*>(buffers);
		_impl->allocations = *static_cast<std::vector<VmaAllocation>*>(allocations);
		_impl->mappedData = mappedData;
		_impl->setLayout = *static_cast<vk::DescriptorSetLayout*>(setLayout);
		_impl->sets = *static_cast<std::vector<vk::DescriptorSet>*>(sets);
	}

	UniformBuffer::UniformBuffer(UniformBuffer&& other) noexcept = default;
	UniformBuffer& UniformBuffer::operator=(UniformBuffer&& other) noexcept = default;
	UniformBuffer::~UniformBuffer() = default;

	uint32_t UniformBuffer::GetSize() const { return _impl->size; }
	void* UniformBuffer::GetAllocation(uint32_t frameIndex) const { return &_impl->allocations[frameIndex]; }
	void* UniformBuffer::GetMappedData(uint32_t frameIndex) const { return _impl->mappedData[frameIndex]; }
	void* UniformBuffer::GetDescriptorSet(uint32_t frameIndex) const { return &_impl->sets[frameIndex]; }
}