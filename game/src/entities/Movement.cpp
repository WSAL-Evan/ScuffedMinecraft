#include <entities/Movement.h>

#include <wv/ecs/Position.h>
#include <wv/ecs/Rotation.h>
#include <wv/ecs/EntityView.h>
#include <wv/physics/PhysicsObject.h>

using namespace WillowVox;

namespace ScuffedMinecraft
{
	void MovementSystem(SceneContext& ctx, float deltaTime)
	{
		for (auto [ent, movement, pos, rot, physics] : ctx.Entities().View<Movement, Position, Rotation, PhysicsObject>())
		{
            // Add velocity
            // Calculating front separately is temporary until the camera is a child entity of player
            auto front = rot.Front();
            front.y = 0;
            front = glm::normalize(front);

            movement.tickDirection = movement.moveInput.y * front + movement.moveInput.x * rot.Right();
            float move = movement.movementSpeed * movement.movementSpeedMultiplier;
            if (!physics.isOnGround && movement.moveType != Movement::Fly) move *= 0.2f;

            physics.velocity += movement.tickDirection * move;

            switch (movement.moveType)
            {
            case Movement::Walk:
                // Jump
                if (movement.jumpInput)
                {
                    if (physics.isOnGround && movement.jumpDelayRemaining <= 0)
                    {
                        physics.velocity.y = movement.jumpStrength;
                        physics.velocity += movement.jumpKick * front;
                        movement.jumpDelayRemaining = movement.jumpDelay;
                    }
                    else if (movement.jumpDelayRemaining > 0)
                        movement.jumpDelayRemaining--;
                }
                else
                    movement.jumpDelayRemaining = 0;
                break;
            case Movement::Fly:
                // Vertical flight movement
                if (movement.jumpInput)
                    physics.velocity.y += movement.jumpStrength;
                if (movement.descendInput)
                    physics.velocity.y -= movement.jumpStrength;
                break;
            }

            movement.jumpInput = false;
            movement.descendInput = false;

            movement.tickIsGrounded = physics.isOnGround;
		}
	}

    void MovementPhysicsSystem(WillowVox::SceneContext& ctx, float deltaTime)
    {
        auto& entities = ctx.Entities();
        for (auto [ent, pos, physics, movement] : entities.View<Position, PhysicsObject, Movement>())
        {
            switch (movement.moveType)
            {
            case Movement::Walk:
            {
                physics.velocity.y -= GRAVITY;
                physics.velocity.y *= VERTICAL_DRAG;

                float friction = (movement.tickIsGrounded ? HORIZONTAL_GROUND_FRICTION : 1.0f) * HORIZONTAL_AIR_FRICTION;
                physics.velocity.x *= friction;
                physics.velocity.z *= friction;
            }
                break;
            case Movement::Fly:
            {
                physics.velocity *= HORIZONTAL_GROUND_FRICTION;
                break;
            }
            }
        }
    }
}