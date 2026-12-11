#include <wv/rendering/Camera.h>

#include <wv/rendering/Window.h>

namespace WillowVox
{
	glm::mat4 Camera::GetViewMatrix(const Position& pos, const Rotation& rot, float tickPercent) const
	{
		glm::vec3 framePos = pos.GetPos(tickPercent);
		return glm::lookAt(framePos, framePos + rot.Front(tickPercent), rot.Up(tickPercent));
	}

	glm::mat4 Camera::GetProjMatrix(const glm::ivec2& windowSize) const
	{
		auto proj = glm::perspective(glm::radians(fov), (float)windowSize.x / (float)windowSize.y, 0.01f, 1000.0f);
		proj[1][1] *= -1;
		return proj;
	}
}