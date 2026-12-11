#include <wv/scenes/SceneManager.h>

namespace WillowVox
{
	SceneManager::SceneManager(Context* parentContext)
		: _parentContext(parentContext) {}

	void SceneManager::SetDefaultScene(const std::string& name)
	{
		_defaultScene = name;
	}

	Scene& SceneManager::LoadDefaultScene()
	{
		return LoadScene(_defaultScene);
	}

	Scene& SceneManager::LoadScene(const std::string& name)
	{
		if (_loadedScene != nullptr)
			_loadedScene.reset();
		_loadedScene = std::make_unique<Scene>(_parentContext);
		_sceneSetups[name]->Setup(*_loadedScene);
		_loadedScene->LockContext();
		return *_loadedScene;
	}

	void SceneManager::InputSys(float deltaTime)
	{
		assert(_loadedScene != nullptr);
		if (_loadedScene != nullptr)
			_loadedScene->InputSys(deltaTime);
	}

	void SceneManager::Update(float deltaTime)
	{
		assert(_loadedScene != nullptr);
		if (_loadedScene != nullptr)
			_loadedScene->Update(deltaTime);
	}
}