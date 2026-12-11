#pragma once

#include <wv/scenes/Scene.h>
#include <wv/context/Context.h>
#include <wv/pch.h>

namespace WillowVox
{
	class SceneManager
	{
	public:
		SceneManager(Context* parentContext = nullptr);

		template <typename T> // Must derive from ISceneSetup
		void AddScene(const std::string& name)
		{
			_sceneSetups.emplace(name, std::unique_ptr<ISceneSetup>(new T()));
		}

		void SetDefaultScene(const std::string& name);

		Scene& LoadDefaultScene();
		Scene& LoadScene(const std::string& name);

		void InputSys(float deltaTime);
		void Update(float deltaTime);
		
		Scene* GetLoadedScene() { return _loadedScene.get(); }

	private:
		std::unordered_map<std::string, std::unique_ptr<ISceneSetup>> _sceneSetups;
		std::unique_ptr<Scene> _loadedScene = nullptr;
		std::string _defaultScene;
		Context* _parentContext;
	};
}