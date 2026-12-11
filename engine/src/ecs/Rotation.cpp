#include <wv/ecs/Rotation.h>

#include <wv/ecs/EntityView.h>

namespace WillowVox
{
	Rotation::Rotation(const glm::quat& quat)
		: rotation(quat), previousRotation(quat) {}

	Rotation::Rotation(const glm::vec3& eulers)
	{
		auto quat = glm::quat(eulers);
		rotation = quat;
		previousRotation = quat;
	}

	void Rotation::Rotate(const glm::vec3& eulerAngles)
	{
		glm::quat rotateQuat = glm::quat(eulerAngles);
		rotation *= rotateQuat;
		rotation = glm::normalize(rotation);
	}

	void Rotation::Rotate(const glm::quat& quaternion)
	{
		rotation *= quaternion;
		rotation = glm::normalize(rotation);
	}

	void Rotation::RotateTo(const glm::vec3& eulers)
	{
		rotation = glm::quat(eulers);
	}

	void Rotation::SnapTo(const glm::vec3& eulers)
	{
		auto newQuat = glm::quat(eulers);
		rotation = newQuat;
		previousRotation = newQuat;
	}

	void Rotation::SnapTo(const glm::quat& quat)
	{
		rotation = quat;
		previousRotation = quat;
	}

	glm::vec3 Rotation::Euler(float tickPercent) const
	{
		return glm::eulerAngles(GetRotation(tickPercent));
	}

	glm::vec3 Rotation::Euler() const
	{
		return glm::eulerAngles(rotation);
	}

	glm::quat Rotation::GetRotation(float tickPercent) const
	{
		return glm::slerp(previousRotation, rotation, tickPercent);
	}

	glm::vec3 Rotation::Front(float tickPercent) const
	{
		return GetRotation(tickPercent) * glm::vec3(0.0f, 0.0f, -1.0f);
	}

	glm::vec3 Rotation::Right(float tickPercent) const
	{
		return GetRotation(tickPercent) * glm::vec3(1.0f, 0.0f, 0.0f);
	}

	glm::vec3 Rotation::Up(float tickPercent) const
	{
		return GetRotation(tickPercent) * glm::vec3(0.0f, 1.0f, 0.0f);
	}

	glm::vec3 Rotation::Front() const
	{
		return rotation * glm::vec3(0.0f, 0.0f, -1.0f);
	}

	glm::vec3 Rotation::Right() const
	{
		return rotation * glm::vec3(1.0f, 0.0f, 0.0f);
	}

	glm::vec3 Rotation::Up() const
	{
		return rotation * glm::vec3(0.0f, 1.0f, 0.0f);
	}

	void RotationSystem(EntityManager& entities)
	{
		for (auto [e, rot] : entities.View<Rotation>())
		{
			rot.previousRotation = rot.rotation;
		}
	}
}