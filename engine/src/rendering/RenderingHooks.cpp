#include <wv/rendering/RenderingHooks.h>

#include <wv/rendering/Renderer.h>

namespace WillowVox
{
    GatherRenderSourceHook::~GatherRenderSourceHook()
    {
        if (_renderer)
            _renderer->RemoveGatherRenderSourceHook(*this);
    }

    GatherRenderSourceHook::GatherRenderSourceHook(GatherRenderSourceHook&& other) noexcept
        : _id(other._id), _renderer(other._renderer)
    {
        other._renderer = nullptr;
    }
    GatherRenderSourceHook& GatherRenderSourceHook::operator=(GatherRenderSourceHook&& other) noexcept
    {
        if (this != &other)
        {
            if (_renderer)
                _renderer->RemoveGatherRenderSourceHook(*this);

            _id = other._id;
            _renderer = other._renderer;
            other._renderer = nullptr;
        }
        return *this;
    }

    DebugUIHook::~DebugUIHook()
    {
        if (_renderer)
            _renderer->RemoveDebugUIHook(*this);
    }

    DebugUIHook::DebugUIHook(DebugUIHook&& other) noexcept
        : _id(other._id), _renderer(other._renderer)
    {
        other._renderer = nullptr;
    }
    DebugUIHook& DebugUIHook::operator=(DebugUIHook&& other) noexcept
    {
        if (this != &other)
        {
            if (_renderer)
                _renderer->RemoveDebugUIHook(*this);

            _id = other._id;
            _renderer = other._renderer;
            other._renderer = nullptr;
        }
        return *this;
    }
}