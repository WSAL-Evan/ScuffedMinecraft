#pragma once

#include <wv/rendering/Renderer.h>
#include <wv/rendering/Window.h>
#include <wv/context/Context.h>
#include <wv/scenes/SceneManager.h>
#include <wv/pch.h>

namespace WillowVox
{
    class RenderSystem;
    class App;

    struct AppConfig {
        const char* name = "WillowVox Application";
        const char* windowTitle = "";
        uint32_t width = 960;
        uint32_t height = 540;
        uint8_t ticksPerSecond = 60;
    };

    class IAppSetup
    {
    public:
        virtual AppConfig UseConfig() = 0; // Required
        virtual void Setup(App& app) {} // Use for adding to the App's context
    };

    // This is the base application class
    // The project must create a subclass of this
    class App
    {
    public:
        App(IAppSetup* setup);
        ~App();
        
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

        template <typename T> // Must derive from ISceneSetup
        void AddScene(const std::string& name)
        {
            _sceneManager->AddScene<T>(name);
        }

        void SetDefaultScene(const std::string& name)
        {
            _sceneManager->SetDefaultScene(name);
        }

        void Run();

    private:
        AppConfig _config;
        std::unique_ptr<SceneManager> _sceneManager;
        std::unique_ptr<Context> _context;

        double _tickLength;

        double _lastFrame = 0.0f;
        int _ticksThisSecond = 0;
        int _tps = 0;
        int _framesThisSecond = 0;
        int _fps = 0;
        double _secondTimer = 0.0f;

        double _lastFrameTime = 0.0f;
    };

    IAppSetup* GetAppSetup();
}