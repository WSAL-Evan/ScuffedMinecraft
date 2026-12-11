#pragma once

#include <wv/rendering/RenderList.h>
#include <wv/pch.h>

namespace WillowVox
{
    class Renderer;

    using GatherRenderSourceFunc = std::function<void(const glm::mat4& view, const glm::mat4& proj, float tickPercent, RenderList& list)>;
    using DebugUIFunc = std::function<void(float tickPercent)>;

    class GatherRenderSourceHook
    {
    public:
        GatherRenderSourceHook() = default;
        GatherRenderSourceHook(int id, Renderer* renderer)
            : _id(id), _renderer(renderer) {}
        ~GatherRenderSourceHook();
        GatherRenderSourceHook(const GatherRenderSourceHook& other) = delete;
        GatherRenderSourceHook& operator=(const GatherRenderSourceHook& other) = delete;
        GatherRenderSourceHook(GatherRenderSourceHook&& other) noexcept;
        GatherRenderSourceHook& operator=(GatherRenderSourceHook&& other) noexcept;

    private:
        int _id;
        Renderer* _renderer = nullptr;

        friend class Renderer;
    };

    class DebugUIHook
    {
    public:
        DebugUIHook() = default;
        DebugUIHook(int id, Renderer* renderer)
            : _id(id), _renderer(renderer) {}
        ~DebugUIHook();
        DebugUIHook(const DebugUIHook& other) = delete;
        DebugUIHook& operator=(const DebugUIHook& other) = delete;
        DebugUIHook(DebugUIHook&& other) noexcept;
        DebugUIHook& operator=(DebugUIHook&& other) noexcept;

    private:
        int _id;
        Renderer* _renderer = nullptr;

        friend class Renderer;
    };
}