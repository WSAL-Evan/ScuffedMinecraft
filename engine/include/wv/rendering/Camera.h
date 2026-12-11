#pragma once

#include <wv/ecs/Position.h>
#include <wv/ecs/Rotation.h>
#include <wv/rendering/UniformBuffer.h>
#include <wv/pch.h>

namespace WillowVox
{
	struct Camera
	{
		float fov = 70.0f;

		glm::mat4 GetViewMatrix(const Position& pos, const Rotation& rot, float tickPercent) const;
		glm::mat4 GetProjMatrix(const glm::ivec2& windowSize) const;
	};
}