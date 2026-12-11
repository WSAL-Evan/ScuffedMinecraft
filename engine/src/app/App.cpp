#include <wv/app/App.h>

#include <wv/input/Input.h>
#include <wv/Logger.h>
#include <wv/rendering/Renderer.h>
#include <wv/rendering/MaterialLoader.h>
#include <wv/rendering/ModelLoader.h>
#include <wv/assets/AssetManager.h>
#include <wv/app/TickCounter.h>
#include <wv/files/Files.h>
#include <imgui.h>

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

#include <cstring>
#include <limits>

namespace WillowVox
{
    App::App(IAppSetup* setup)
    {
        _config = setup->UseConfig();

        LOG_SUCCESS("Using WillowVox Engine v0.1.0");
        LOG_INFO("Starting %s", _config.name);

        _context = std::make_unique<Context>();

        _tickLength = 1.0 / _config.ticksPerSecond;
        _context->Add<TickCounter>(new TickCounter(_tickLength));

        // Initialize rendering variables
        auto& window = _context->Add<Window>(new Window(_config.windowTitle == "" ? _config.name : _config.windowTitle, _config.width, _config.height));
        Input::Init();

        auto& renderer = _context->Add<Renderer>(new Renderer(&window));

        auto& assets = _context->Add<AssetManager>(new AssetManager());

        assets.AddLoader<Shader>([renderer = &renderer](const std::string& name) -> std::optional<Shader> {
            auto path = Files::Assets() / "shaders" / (name + ".spv");
            auto data = Files::Read(path);
            if (!data.has_value())
            {
                LOG_WARN("Could not find shader '%s' at '%s'", name.c_str(), path.string().c_str());
                return std::nullopt;
            }

            const auto& bytes = data.value();
            
            if (bytes.size() < 5 * sizeof(uint32_t) || bytes.size() % sizeof(uint32_t) != 0)
            {
                LOG_WARN("Shader '%s': '%s' is not SPIR-V (%zu bytes)", name.c_str(), path.string().c_str(), bytes.size());
                return std::nullopt;
            }

            std::vector<uint32_t> words(bytes.size() / sizeof(uint32_t));
            std::memcpy(words.data(), bytes.data(), bytes.size());

            if (words[0] != 0x07230203)
            {
                LOG_WARN("Shader '%s': '%s' is not SPIR-V (wrong magic number)", name.c_str(), path.string().c_str());
                return std::nullopt;
            }

            try
            {
                return renderer->CreateShader(words);
            }
            catch (const std::exception& e)
            {
                LOG_WARN("Shader '%s': '%s' could not be created: %s", name.c_str(), path.string().c_str(), e.what());
                return std::nullopt;
            }
        });

        assets.AddLoader<Texture>([renderer = &renderer](const std::string& name) -> std::optional<Texture> {
            auto path = Files::Assets() / "textures" / (name + ".png");
            auto data = Files::Read(path);
            if (!data.has_value())
            {
                LOG_WARN("Could not find texture '%s' at '%s'", name.c_str(), path.string().c_str());
                return std::nullopt;
            }

            const auto& bytes = data.value();

            if (bytes.empty() || bytes.size() > static_cast<size_t>(std::numeric_limits<int>::max()))
            {
                LOG_WARN("Texture '%s': '%s' is empty or too big (%zu bytes)", name.c_str(), path.string().c_str(), bytes.size());
                return std::nullopt;
            }

            stbi_set_flip_vertically_on_load(true);

            int texWidth = 0, texHeight = 0, texChannels = 0;
            std::unique_ptr<stbi_uc, decltype(&stbi_image_free)> pixels(
                stbi_load_from_memory(reinterpret_cast<const stbi_uc*>(bytes.data()), static_cast<int>(bytes.size()),
                    &texWidth, &texHeight, &texChannels, STBI_rgb_alpha),
                &stbi_image_free);

            if (!pixels)
            {
                LOG_WARN("Texture '%s': '%s' is not a PNG (%s)", name.c_str(), path.string().c_str(), stbi_failure_reason());
                return std::nullopt;
            }

            try
            {
                return renderer->CreateTexture(pixels.get(), texWidth, texHeight, TextureFormat::RGBA8, ShaderStage::Fragment);
            }
            catch (const std::exception& e)
            {
                LOG_WARN("Texture '%s': '%s' could not be created: %s", name.c_str(), path.string().c_str(), e.what());
                return std::nullopt;
            }
        });

        assets.AddLoader<Material>([renderer = &renderer, assets = &assets](const std::string& name) {
            return LoadMaterial(name, *renderer, *assets);
        });

        assets.AddLoader<Mesh>([renderer = &renderer, assets = &assets](const std::string& name) {
            return LoadModel(name, *renderer, *assets);
        });

        _sceneManager = std::make_unique<SceneManager>(_context.get());

        setup->Setup(*this);

        _context->Lock();
    }

    void App::Run()
    {
        auto& window = _context->Get<Window>();
        auto& renderer = _context->Get<Renderer>();
        auto& tickCounter = _context->Get<TickCounter>();

        auto debugUIHook = renderer.AddDebugUIHook([this, renderer = &renderer](float tickPercent) {
            ImGui::Begin("WillowVox");

            ImGui::Text("FPS: %d", _fps);
            ImGui::Text("TPS: %d", _tps);

            ImGui::Text("Render Time: %f", _lastFrameTime);
            ImGui::Text("Objects Drawn: %d (%d o, %d c, %d t)", renderer->GetDrawCount(), renderer->GetDrawCount(RenderStage::Opaque), renderer->GetDrawCount(RenderStage::Cutout), renderer->GetDrawCount(RenderStage::Transparent));

            ImGui::End();
            });

        _sceneManager->LoadDefaultScene();

        LOG_SUCCESS("Application successfully started");

        // Main Loop
        while (!window.ShouldClose())
        {
            Input::ResetStates();

            window.PollEvents();

            double currentTime = window.GetTime();
            double deltaTime = currentTime - _lastFrame;
            _lastFrame = currentTime;

            _sceneManager->InputSys(deltaTime);

            int ticksThisFrame = tickCounter.Advance(deltaTime);
            for (int i = 0; i < ticksThisFrame; i++)
            {
                _ticksThisSecond++;
                _sceneManager->Update(_tickLength);
            }

            _secondTimer += deltaTime;
            if (_secondTimer >= 1.0)
            {
                _secondTimer -= 1.0;
                _tps = _ticksThisSecond;
                _fps = _framesThisSecond;
                _ticksThisSecond = 0;
                _framesThisSecond = 0;
            }

            _framesThisSecond++;
            if (_sceneManager->GetLoadedScene())
            {
                auto start = std::chrono::steady_clock::now();
                renderer.Render(_sceneManager->GetLoadedScene()->Entities(), tickCounter.GetTickPercent());
                auto end = std::chrono::steady_clock::now();
                std::chrono::duration<double, std::milli> elapsed = end - start;
                _lastFrameTime = elapsed.count();
            }
        }

        renderer.Stop();
    }

    App::~App()
    {
        _sceneManager.reset();

        _context.reset();

        LOG_INFO("Application successfully shut down");
    }
}