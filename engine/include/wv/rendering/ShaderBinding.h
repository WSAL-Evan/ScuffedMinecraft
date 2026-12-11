#pragma once

#include <wv/pch.h>

namespace WillowVox
{
	enum class ShaderBindingType : uint8_t
	{
		UniformBuffer,
		Texture
	};

	enum class ShaderStage : uint8_t
	{
		Vertex = 1 << 0,
		Fragment = 1 << 1
	};

	constexpr ShaderStage operator|(ShaderStage l, ShaderStage r)
	{
		return static_cast<ShaderStage>(static_cast<uint8_t>(l) | static_cast<uint8_t>(r));
	}

	constexpr ShaderStage operator&(ShaderStage l, ShaderStage r)
	{
		return static_cast<ShaderStage>(static_cast<uint8_t>(l) & static_cast<uint8_t>(r));
	}

	constexpr bool HasStage(ShaderStage stages, ShaderStage stage)
	{
		return (stages & stage) == stage;
	}

	struct ShaderBinding
	{
		uint32_t set = 0;
		uint32_t index;
		ShaderBindingType type;
		ShaderStage stages;
	};

	struct LayoutValue
	{
		std::string name;
		uint32_t offset;
		uint32_t size;
	};

	struct ShaderPushConstants
	{
		uint32_t size = 0;
		ShaderStage stages{};
		std::vector<LayoutValue> members;
	};

	enum class ShaderInputType : uint8_t
	{
		Float,
		SInt,
		UInt
	};

	struct ShaderInput
	{
		uint32_t location;
		ShaderInputType type;
	};
}