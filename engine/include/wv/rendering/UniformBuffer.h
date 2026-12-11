#pragma once

#include <wv/pch.h>

namespace WillowVox
{
	class Renderer;

	class UniformBuffer
	{
	public:
		// Should only be called by Renderer
		UniformBuffer(Renderer* renderer, void* device, void* allocator, void* descriptorPool, uint32_t size, void* buffers, void* allocations, const std::vector<void*>& mappedData, void* setLayout, void* sets);
		UniformBuffer(const UniformBuffer& other) = delete;
		UniformBuffer& operator=(const UniformBuffer& other) = delete;
		UniformBuffer(UniformBuffer&& other) noexcept;
		UniformBuffer& operator=(UniformBuffer&& other) noexcept;
		~UniformBuffer();

		uint32_t GetSize() const;
		void* GetAllocation(uint32_t frameIndex) const;
		void* GetMappedData(uint32_t frameIndex) const;
		void* GetDescriptorSet(uint32_t frameIndex) const;

	private:
		struct Impl;
		std::unique_ptr<Impl> _impl;
	};
}