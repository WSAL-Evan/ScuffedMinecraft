#pragma once

#include <wv/ecs/EntityManager.h>
#include <wv/pch.h>

namespace WillowVox
{
	struct Rotation
	{
		Rotation() = default;
		Rotation(const glm::quat& quat);
		Rotation(const glm::vec3& eulers);

		glm::quat rotation = glm::identity<glm::quat>();
		glm::quat previousRotation = glm::identity<glm::quat>();

		void Rotate(const glm::vec3& eulerAngles);
		void Rotate(const glm::quat& quaternion);

		void RotateTo(const glm::vec3& eulers);
		void SnapTo(const glm::vec3& eulers);
		void SnapTo(const glm::quat& quat);

		glm::vec3 Euler(float tickPercent) const;
		glm::vec3 Euler() const;
		glm::quat GetRotation(float tickPercent) const;

		glm::vec3 Front(float tickPercent) const;
		glm::vec3 Right(float tickPercent) const;
		glm::vec3 Up(float tickPercent) const;
		glm::vec3 Front() const;
		glm::vec3 Right() const;
		glm::vec3 Up() const;
	};

	void RotationSystem(EntityManager& entities);
}