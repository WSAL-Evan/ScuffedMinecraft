#pragma once

#include <wv/rendering/Window.h>
#include <wv/rendering/Vertex.h>
#include <wv/rendering/Shader.h>
#include <wv/rendering/Texture.h>
#include <wv/rendering/Material.h>
#include <wv/rendering/UniformBuffer.h>
#include <wv/rendering/Mesh.h>
#include <wv/rendering/VertexAttribute.h>
#include <wv/rendering/ShaderBinding.h>
#include <wv/rendering/MaterialSettings.h>
#include <wv/rendering/RenderList.h>
#include <wv/rendering/RenderingHooks.h>
#include <wv/ecs/EntityManager.h>
#include <wv/pch.h>

namespace WillowVox
{
    class Renderer
    {
    public:
        Renderer(Window* window);
        ~Renderer();

        bool BeginRendering();
        void BeginDebugUI();
        void EndRendering();
        void Render(EntityManager& entities, float tickPercent);

        void RenderMesh(const Shader& shader, const Mesh& mesh);
        void RenderMesh(const Material& material, const Mesh& mesh);

        Shader CreateShader(std::span<const uint32_t> spirv);
        Texture CreateTexture(const void* pixels, uint32_t width, uint32_t height, TextureFormat format, ShaderStage stages);
        Material CreateMaterial(const Shader& shader, const MaterialSettings& settings);

        // The vertex type must have a static function called GetVertexAttributes, which returns a vector of vertex attributes
        template <typename V>
        Mesh CreateMesh(std::span<const V> vertices, std::span<const uint32_t> indices)
        {
            VertexLayout layout{ .attributes = V::GetVertexAttributes(), .stride = sizeof(V) };
            return CreateMesh(vertices.data(), vertices.size_bytes(), layout, indices);
        }
        Mesh CreateMesh(const void* vertices, uint32_t verticesSize, const VertexLayout& vertexLayout, std::span<const uint32_t> indices);

        template <typename T>
        UniformBuffer CreateUniformBuffer(ShaderStage stages)
        {
            return CreateUniformBuffer(sizeof(T), stages);
        }
        UniformBuffer CreateUniformBuffer(uint32_t size, ShaderStage stages);

        void BindUniformBuffer(const Shader& shader, const UniformBuffer& buffer, uint32_t set);
        void BindTexture(const Shader& shader, const Texture& texture, uint32_t set);

        void UpdateUniformBuffer(UniformBuffer& buffer, const void* data, uint32_t size);
        void SetPushConstants(const Shader& shader, const void* data, uint32_t size);

        template <typename T>
        void UpdateUniformBuffer(UniformBuffer& buffer, const T& data)
        {
            static_assert(std::is_trivially_copyable_v<T>, "Uniform buffer data must be plain data");
            UpdateUniformBuffer(buffer, &data, sizeof(T));
        }

        template <typename T>
        void SetPushConstants(const Shader& shader, const T& data)
        {
            static_assert(std::is_trivially_copyable_v<T>, "Push constants must be plain data");
            SetPushConstants(shader, &data, sizeof(T));
        }

        GatherRenderSourceHook AddGatherRenderSourceHook(GatherRenderSourceFunc func);
        DebugUIHook AddDebugUIHook(DebugUIFunc func);

        void SetClearColor(const glm::vec4& color);

        void Stop();

        uint32_t GetDrawCount(RenderStage stage) const;
        uint32_t GetDrawCount() const;

    private:
        void QueueDeletion(std::function<void()> func);
        void DestroyPipeline(const void* pipeline);

        void CreatePipeline(const MaterialSettings& settings, const VertexLayout& vertexLayout, const void* pipelineLayout, const void* shaderModule, void* outPipeline);

        void RenderMesh(const Shader& shader, const MaterialSettings& settings, const Mesh& mesh);

        void RemoveGatherRenderSourceHook(GatherRenderSourceHook& hook);
        void RemoveDebugUIHook(DebugUIHook& hook);

        struct Impl;
        std::unique_ptr<Impl> _impl;

        friend class UniformBuffer;
        friend class Mesh;
        friend class Texture;
        friend class Shader;
        friend class Material;

        friend class GatherRenderSourceHook;
        friend class DebugUIHook;
    };
}