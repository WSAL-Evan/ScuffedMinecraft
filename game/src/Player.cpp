#include <Player.h>

#include <world/ChunkManager.h>
#include <world/WorldCoords.h>
#include <physics/VoxelRaycast.h>
#include <entities/Movement.h>
#include <SMCDefines.h>
#include <wv/ecs/EntityView.h>
#include <wv/ecs/Position.h>
#include <wv/ecs/Rotation.h>
#include <wv/physics/PhysicsObject.h>

using namespace WillowVox;

namespace ScuffedMinecraft
{
    static inline void SetFlying(bool flying, Player& player, Movement& movement)
    {
        player.flying = flying;
        if (player.flying)
        {
            movement.moveType = Movement::Fly;
            movement.jumpStrength = player.flightVerticalSpeed;
            movement.movementSpeedMultiplier += player.flyingMultiplier;
        }
        else
        {
            movement.moveType = Movement::Walk;
            movement.jumpStrength = 8.4f;
            movement.movementSpeedMultiplier -= player.flyingMultiplier;
        }
    }

    void PlayerInputSystem(WillowVox::SceneContext& ctx, float deltaTime)
    {
        auto& chunkManager = ctx.Get<ChunkManager>();
        for (auto [ent, player, pos, rot, camera, movement] : ctx.Entities().View<Player, Position, Rotation, Camera, Movement>())
        {
            if (Input::GetKeyDown(Key::ESC))
            {
                player.movementDisabled = !player.movementDisabled;
                if (player.movementDisabled)
                {
                    player.firstFrame = true;
                    Input::SetMouseMode(MouseMode::NORMAL);
                }
                else
                    Input::SetMouseMode(MouseMode::DISABLED);
            }

            movement.moveInput = glm::vec3(0);

            if (player.movementDisabled)
                break;

            // Forward input
            if (Input::GetKey(Key::W))
                movement.moveInput.y += 1;
            if (Input::GetKey(Key::S))
                movement.moveInput.y -= 1;
            // Side input
            if (Input::GetKey(Key::D))
                movement.moveInput.x += 1;
            if (Input::GetKey(Key::A))
                movement.moveInput.x -= 1;

            if (glm::length(movement.moveInput) > 1.0f) movement.moveInput = glm::normalize(movement.moveInput);

            // Jumping
            if (Input::GetKey(Key::SPACE))
                movement.jumpInput = true;

            if (Input::GetKeyDown(Key::SPACE))
            {
                if (player.spaceTimer > 0.0f)
                    SetFlying(!player.flying, player, movement);
                else
                    player.spaceTimer = 0.2f;
            }
            if (player.spaceTimer > 0)
                player.spaceTimer -= deltaTime;

            // Sprinting
            if (Input::GetKey(Key::L_CONTROL))
                player.sprinting = true;

            if (Input::GetKeyDown(Key::W))
            {
                if (player.wTimer > 0.0f)
                    player.sprinting = true;
                else
                    player.wTimer = 0.2f;
            }
            if (player.wTimer > 0)
                player.wTimer -= deltaTime;

            // Descend
            if (Input::GetKey(Key::L_SHIFT))
                movement.descendInput = true;
            else
                movement.descendInput = false;

            // FOV
            if (player.fovSmoothing)
            {
                player.fovSmoothTime -= deltaTime;
                camera.fov = glm::mix(player.newFov, player.oldFov, player.fovSmoothTime / 0.1f);

                if (player.fovSmoothTime <= 0.0f)
                {
                    camera.fov = player.newFov;
                    player.fovSmoothing = false;
                }
            }

            // Mouse movement
            if (player.firstFrame)
                player.firstFrame = false;
            else
            {
                auto mouseMove = Input::GetMouseDelta();
                player.yaw -= mouseMove.x * player.mouseSensitivity;
                player.pitch = std::clamp(player.pitch - mouseMove.y * player.mouseSensitivity, -89.99f, 89.99f);

                rot.SnapTo(glm::radians(glm::vec3(player.pitch, player.yaw, 0)));
            }

            // Breaking and placing blocks
            if (Input::GetMouseButtonDown(0))
            {
                auto result = VoxelRaycast(chunkManager, pos.position, rot.Front(), 10.0f);

                if (result.hit)
                {
                    auto blockPos = WorldToBlock(result.hitX, result.hitY, result.hitZ);
                    chunkManager.SetBlock(blockPos.x, blockPos.y, blockPos.z, AIR);
                }
            }
            else if (Input::GetMouseButtonDown(1))
            {
                auto result = VoxelRaycast(chunkManager, pos.position, rot.Front(), 10.0f);

                if (result.hit)
                {
                    auto block = WorldToBlock(result.hitX, result.hitY, result.hitZ);
                    float distX = result.hitX - (block.x + .5f);
                    float distY = result.hitY - (block.y + .5f);
                    float distZ = result.hitZ - (block.z + .5f);

                    int blockX = block.x;
                    int blockY = block.y;
                    int blockZ = block.z;

                    // Choose face to place on
                    if (std::fabs(distX) > std::fabs(distY) && std::fabs(distX) > std::fabs(distZ))
                        blockX += (distX > 0 ? 1 : -1);
                    else if (std::fabs(distY) > std::fabs(distX) && std::fabs(distY) > std::fabs(distZ))
                        blockY += (distY > 0 ? 1 : -1);
                    else
                        blockZ += (distZ > 0 ? 1 : -1);

                    chunkManager.SetBlock(blockX, blockY, blockZ, player.selectedBlock);
                }
            }
            else if (Input::GetMouseButtonDown(2))
            {
                auto result = VoxelRaycast(chunkManager, pos.position, rot.Front(), 10.0f);

                if (result.hit)
                    player.selectedBlock = chunkManager.GetBlockId(WorldToBlock(result.hitX, result.hitY, result.hitZ));
            }
        }

        chunkManager.Update();
    }

    static inline void StartSmoothFov(Player& player, float oldFov, float newFov)
    {
        player.oldFov = oldFov;
        player.newFov = newFov;
        player.fovSmoothing = true;
        player.fovSmoothTime = 0.1f;
    }

    void PlayerSystem(SceneContext& ctx, float deltaTime)
	{
        auto& chunkManager = ctx.Get<ChunkManager>();
		for (auto [ent, player, movement, physics, camera] : ctx.Entities().View<Player, Movement, PhysicsObject, Camera>())
		{
            // Sprint
            if (player.sprinting)
            {
                bool majorCollision = false;
                if (physics.horizontalCollision)
                {
                    glm::vec2 a{ movement.tickDirection.x, movement.tickDirection.z };
                    glm::vec2 m{ physics.lastMovement.x, physics.lastMovement.z };
                    float aa = glm::dot(a, a);
                    float mm = glm::dot(m, m);
                    if (aa < 1.0e-5f || mm < 1.0e-5f)
                        majorCollision = true;
                    else
                        majorCollision = glm::dot(a, m) <= MINOR_COLLISION_COS * std::sqrt(aa * mm);
                }
                if (movement.moveInput.y <= 1e-4f || majorCollision)
                    player.sprinting = false;
            }

            if (player.sprinting && !player.prevSprinting)
            {
                StartSmoothFov(player, camera.fov, camera.fov + 10);
                movement.movementSpeedMultiplier += player.sprintMultiplier;
                movement.jumpKick = player.sprintJumpKick;
            }
            else if (!player.sprinting && player.prevSprinting)
            {
                StartSmoothFov(player, camera.fov, camera.fov - 10);
                movement.movementSpeedMultiplier -= player.sprintMultiplier;
                movement.jumpKick = 0.0f;
            }

            // Fly
            if (player.flying && physics.isOnGround)
                SetFlying(false, player, movement);

            if (player.flying && !player.prevFlying)
            {
                StartSmoothFov(player, camera.fov, camera.fov + 5);
            }
            else if (!player.flying && player.prevFlying)
            {
                StartSmoothFov(player, camera.fov, camera.fov - 5);
            }

            player.prevSprinting = player.sprinting;
            player.prevFlying = player.flying;
		}
	}
}