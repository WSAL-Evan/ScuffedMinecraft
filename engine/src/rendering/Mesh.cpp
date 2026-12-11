#include <wv/rendering/Mesh.h>

#include <wv/rendering/Renderer.h>
#include <vulkan/vulkan.hpp>
#include <vk_mem_alloc.h>

namespace WillowVox
{
	struct Mesh::Impl
	{
		Renderer* renderer;
		VmaAllocator allocator = nullptr;
		VertexLayout vertexLayout;
		vk::Buffer vertexBuffer = nullptr;
		VmaAllocation vertexBufferAlloc = nullptr;
		vk::Buffer indexBuffer = nullptr;
		VmaAllocation indexBufferAlloc = nullptr;

		~Impl()
		{
			if (!vertexBuffer) return;
			renderer->QueueDeletion([allocator = allocator, vertexBuffer = vertexBuffer, vertexBufferAlloc = vertexBufferAlloc,
				indexBuffer = indexBuffer, indexBufferAlloc = indexBufferAlloc] {
					vmaDestroyBuffer(allocator, vertexBuffer, vertexBufferAlloc);
					vmaDestroyBuffer(allocator, indexBuffer, indexBufferAlloc);
			});
		}
	};

	Mesh::Mesh(Renderer* renderer, void* allocator, const VertexLayout& vertexLayout, void* vertexBuffer, void* vertexBufferAlloc, void* indexBuffer, void* indexBufferAlloc, uint32_t indexCount)
	{
		_impl = std::make_unique<Impl>();
		
		_impl->renderer = renderer;
		_indexCount = indexCount;
		if (indexCount == 0)
			return;

		_impl->vertexLayout = vertexLayout;
		_impl->allocator = *static_cast<VmaAllocator*>(allocator);
		_impl->vertexBuffer = *static_cast<vk::Buffer*>(vertexBuffer);
		_impl->vertexBufferAlloc = *static_cast<VmaAllocation*>(vertexBufferAlloc);
		_impl->indexBuffer = *static_cast<vk::Buffer*>(indexBuffer);
		_impl->indexBufferAlloc = *static_cast<VmaAllocation*>(indexBufferAlloc);

	}

	Mesh::Mesh(Mesh&& other) noexcept = default;
	Mesh& Mesh::operator=(Mesh&& other) noexcept = default;
	Mesh::~Mesh() = default;

	const VertexLayout& Mesh::GetLayout() const
	{
		return _impl->vertexLayout;
	}

	void* Mesh::GetVertexBuffer() const
	{
		return &_impl->vertexBuffer;
	}

	void* Mesh::GetIndexBuffer() const
	{
		return &_impl->indexBuffer;
	}

	uint32_t Mesh::GetIndexCount() const
	{
		return _indexCount;
	}
}