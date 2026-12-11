#pragma once

#include <wv/ecs/EntityManager.h>
#include <wv/context/Context.h>
#include <wv/physics/PhysicsSystem.h>
#include <wv/ecs/Position.h>
#include <wv/ecs/Rotation.h>
#include <wv/pch.h>

namespace WillowVox
{
	class Scene;

	struct SceneContext
	{
		template <typename T>
		T& Get()
		{
			return _context.Get<T>();
		}

		template <typename T>
		T* TryGet()
		{
			return _context.TryGet<T>();
		}

		EntityManager& Entities() { return _entities; }

	private:
		SceneContext(Context& context, EntityManager& entities)
			: _context(context), _entities(entities) {}

		Context& _context;
		EntityManager& _entities;

		friend class Scene;
	};

	class ISceneSetup
	{
	public:
		virtual void Setup(Scene& scene) = 0;
	};

	class Scene
	{
	public:
		enum class Phase
		{
			Input,
			Update,
			Physics,
			PostUpdate
		};

		Scene(Context* parentContext)
		{
			_context = std::make_unique<Context>(parentContext);
			_entities = std::make_unique<EntityManager>();
			_physics = std::make_unique<PhysicsSystem>();
		}

		~Scene()
		{
			_physics.reset();
			_entities.reset();
			_context.reset();
		}

		template <typename T>
		T& Add(T* obj)
		{
			return _context->Add<T>(obj);
		}

		template <typename T>
		T& Get()
		{
			return _context->Get<T>();
		}

		template <typename T>
		T* TryGet()
		{
			return _context->TryGet<T>();
		}

		void LockContext()
		{
			_context->Lock();
		}

		void AddSystem(void (*system)(SceneContext&, float), Phase phase)
		{
			_systems[(int)phase].push_back(system);
		}

		void InputSys(float deltaTime)
		{
			SceneContext ctx(*_context, *_entities);
			for (auto s : _systems[(int)Phase::Input])
			{
				s(ctx, deltaTime);
			}
		}

		void Update(float deltaTime)
		{
			PositionSystem(*_entities);
			RotationSystem(*_entities);

			SceneContext ctx(*_context, *_entities);
			for (auto s : _systems[(int)Phase::Update])
			{
				s(ctx, deltaTime);
			}

			for (auto s : _systems[(int)Phase::Physics])
			{
				s(ctx, deltaTime);
			}

			_physics->RunPhysics(*_entities, deltaTime);

			for (auto s : _systems[(int)Phase::PostUpdate])
			{
				s(ctx, deltaTime);
			}
		}

		EntityManager& Entities() { return *_entities; }
		PhysicsSystem& Physics() { return *_physics; }

	private:
		std::unique_ptr<Context> _context;
		std::unique_ptr<EntityManager> _entities;
		std::unique_ptr<PhysicsSystem> _physics;
		std::array<std::vector<void (*)(SceneContext&, float)>, 4> _systems;
	};
}