#include <entities/PassiveMob.h>

#include <entities/Movement.h>
#include <wv/ecs/EntityView.h>
#include <wv/ecs/Rotation.h>
#include <wv/physics/PhysicsObject.h>

#include <cstdlib>

using namespace WillowVox;

namespace ScuffedMinecraft
{
	void PassiveMobAISystem(SceneContext& context, float deltaTime)
	{
		for (auto [ent, mob, movement, rot, physics] : context.Entities().View<PassiveMob, Movement, Rotation, PhysicsObject>())
		{
			mob.phaseTimeRemaining -= deltaTime;
			switch (mob.phase)
			{
			case PassiveMob::Idle:
				if (mob.phaseTimeRemaining <= 0.0f)
				{
					mob.phase = PassiveMob::Walking;
					mob.phaseTimeRemaining = (std::rand() % 20 + 10) * 0.5f;
					rot.RotateTo(glm::vec3(0, std::rand() % 360, 0));
					movement.moveInput = glm::vec2(0, 1);
				}
				break;
			case PassiveMob::Walking:
				movement.jumpInput = glm::length(physics.lastMovement) < .1f;

				if (mob.phaseTimeRemaining <= 0.0f)
				{
					mob.phase = PassiveMob::Idle;
					mob.phaseTimeRemaining = (std::rand() % 20 + 10) * 0.5f;
					movement.moveInput = glm::vec2(0);
				}
				break;
			}
		}
	}
}