#include <wv/rendering/MaterialLoader.h>

#include <wv/files/Files.h>
#include <wv/Logger.h>

#define CGLTF_IMPLEMENTATION
#include <cgltf.h>

namespace WillowVox
{
    static void ReadNode(cgltf_node& node, std::vector<Vertex>& vertices, std::vector<uint32_t>& indices)
    {
        cgltf_float worldMatrix[16];
        cgltf_node_transform_world(&node, worldMatrix);
        glm::mat4 world = glm::make_mat4(worldMatrix);
        if (node.mesh)
        {
            for (int i = 0; i < node.mesh->primitives_count; i++)
            {
                cgltf_primitive& primitive = node.mesh->primitives[i];
                if (primitive.type != cgltf_primitive_type_triangles) continue;

                cgltf_accessor* positionAccessor = nullptr;
                cgltf_accessor* texCoordAccessor = nullptr;
                for (int a = 0; a < primitive.attributes_count; a++)
                {
                    cgltf_attribute& attribute = primitive.attributes[a];
                    if (attribute.type == cgltf_attribute_type_position)
                        positionAccessor = attribute.data;
                    else if (attribute.type == cgltf_attribute_type_texcoord && attribute.index == 0)
                        texCoordAccessor = attribute.data;
                }

                if (!positionAccessor || !texCoordAccessor || !primitive.indices)
                {
                    LOG_WARN("Model: Skipped primitive without positions, tex coords, or indices");
                    continue;
                }

                uint32_t firstVertex = vertices.size();

                for (cgltf_size v = 0; v < positionAccessor->count; v++)
                {
                    cgltf_float position[3];
                    cgltf_float texCoord[2];
                    cgltf_accessor_read_float(positionAccessor, v, position, 3);
                    cgltf_accessor_read_float(texCoordAccessor, v, texCoord, 2);

                    glm::vec4 vertexWorldPos = world * glm::vec4(position[0], position[1], position[2], 1.0f);
                    vertices.push_back(Vertex{ .pos = glm::vec3(vertexWorldPos), .texCoord = glm::vec2(texCoord[0], 1.0f - texCoord[1]) });
                }
                
                for (cgltf_size t = 0; t + 2 < primitive.indices->count; t += 3)
                {
                    uint32_t a = cgltf_accessor_read_index(primitive.indices, t);
                    uint32_t b = cgltf_accessor_read_index(primitive.indices, t + 1);
                    uint32_t c = cgltf_accessor_read_index(primitive.indices, t + 2);
                    indices.push_back(firstVertex + a);
                    indices.push_back(firstVertex + c);
                    indices.push_back(firstVertex + b);
                }
            }
        }

        for (int i = 0; i < node.children_count; i++)
            ReadNode(*node.children[i], vertices, indices);
    }

    std::optional<Mesh> LoadModel(const std::string& name, Renderer& renderer, AssetManager& assets)
    {
        auto path = Files::Assets() / "models" / (name + ".gltf");
        cgltf_options options = {};
        cgltf_data* data = nullptr;
        cgltf_result result = cgltf_parse_file(&options, path.string().c_str(), &data);
        if (result != cgltf_result_success)
        {
            LOG_WARN("Model '%s': Error loading model file", name.c_str());
            cgltf_free(data);
            return std::nullopt;
        }

        result = cgltf_load_buffers(&options, data, path.string().c_str());
        if (result != cgltf_result_success)
        {
            LOG_WARN("Model '%s': Error loading model buffers", name.c_str());
            cgltf_free(data);
            return std::nullopt;
        }

        result = cgltf_validate(data);
        if (result != cgltf_result_success)
        {
            LOG_WARN("Model '%s': Error validating model data", name.c_str());
            cgltf_free(data);
            return std::nullopt;
        }

        if (!data->scene)
        {
            LOG_WARN("Model '%s': Model doesn't contain a scene", name.c_str());
            cgltf_free(data);
            return std::nullopt;
        }

        cgltf_scene& scene = *data->scene;

        std::vector<Vertex> vertices;
        std::vector<uint32_t> indices;
        for (int i = 0; i < scene.nodes_count; i++)
            ReadNode(*scene.nodes[i], vertices, indices);

        cgltf_free(data);

        LOG_INFO("Model '%s': %d vertices, %d indices", name.c_str(), vertices.size(), indices.size());
        return renderer.CreateMesh<Vertex>(vertices, indices);
    }
}