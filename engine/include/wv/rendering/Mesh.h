#pragma once

#include <wv/rendering/VertexAttribute.h>
#include <wv/pch.h>

namespace WillowVox
{
	class Renderer;

	class Mesh
	{
	public:
		// Should only be called by Renderer
		Mesh(Renderer* renderer, void* allocator, const VertexLayout& vertexLayout, void* vertexBuffer, void* vertexBufferAlloc, void* indexBuffer, void* indexBufferAlloc, uint32_t indexCount);
		Mesh(const Mesh& other) = delete;
		Mesh& operator=(const Mesh& other) = delete;
		Mesh(Mesh&& other) noexcept;
		Mesh& operator=(Mesh&& other) noexcept;
		~Mesh();

		const VertexLayout& GetLayout() const;
		void* GetVertexBuffer() const;
		void* GetIndexBuffer() const;
		uint32_t GetIndexCount() const;

	private:
		struct Impl;
		std::unique_ptr<Impl> _impl;

		uint32_t _indexCount;
	};
}