#pragma once

namespace WillowVox
{
	class Renderer;

	enum class TextureFormat
	{
		RGBA8
	};

	class Texture
	{
	public:
		// Should only be called by Renderer
		Texture(Renderer* renderer, void* device, void* allocator, void* descriptorPool, void* image, void* allocation, void* view, void* setLayout, void* descriptorSet);
		Texture(const Texture& other) = delete;
		Texture& operator=(const Texture& other) = delete;
		Texture(Texture&& other) noexcept;
		Texture& operator=(Texture&& other) noexcept;
		~Texture();

		void* GetDescriptorSet() const;
		void* GetImageView() const;

	private:
		struct Impl;
		std::unique_ptr<Impl> _impl;
	};
}