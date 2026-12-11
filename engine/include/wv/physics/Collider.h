#pragma once

#include <wv/pch.h>

namespace WillowVox
{
	struct Collider
	{
		glm::vec3 size = glm::vec3(1.0f);
		glm::vec3 offset = glm::vec3(0.0f);
		bool trigger = false;
	};
}