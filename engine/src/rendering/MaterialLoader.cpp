#include <wv/rendering/MaterialLoader.h>

#include <wv/files/Files.h>
#include <wv/files/JSON.h>
#include <wv/Logger.h>

namespace WillowVox
{
    static inline bool ReadBool(const JsonObject& obj, const std::string& matName, const std::string& fieldName, bool& out)
    {
        if (obj.Has(fieldName))
        {
            auto* setting = obj.TryGet<bool>(fieldName);
            if (setting == nullptr)
            {
                LOG_WARN("Material '%s': '%s' should be true or false", matName.c_str(), fieldName.c_str());
                return false;
            }

            out = *setting;
            return true;
        }
        return true;
    }

	std::optional<Material> LoadMaterial(const std::string& name, Renderer& renderer, AssetManager& assets)
	{
        auto path = Files::Assets() / "materials" / (name + ".json");
        auto data = Files::Read(path);
        if (!data.has_value())
        {
            LOG_WARN("Could not find material '%s' at '%s'", name.c_str(), path.string().c_str());
            return std::nullopt;
        }

        auto jsonV = ParseJson(data.value());
        if (!jsonV.has_value())
        {
            LOG_WARN("Material '%s' is not valid json", name.c_str());
            return std::nullopt;
        }

        auto& json = jsonV.value();

        auto* shaderName = json.TryGet<std::string>("shader");
        if (!shaderName)
        {
            LOG_WARN("Material '%s' must contain string value for 'shader'", name.c_str());
            return std::nullopt;
        }

        auto shader = assets.Get<Shader>(*shaderName);
        if (shader.Get() == nullptr)
        {
            LOG_WARN("Could not find shader '%s' for material '%s'", shaderName->c_str(), name.c_str());
            return std::nullopt;
        }

        MaterialSettings settings;
        auto* matSettings = json.TryGet<std::unique_ptr<JsonObject>>("settings");
        if (matSettings)
        {
            auto& ms = *(*matSettings);
            if (!ReadBool(ms, name, "depthTest", settings.depthTest)) return std::nullopt;
            if (!ReadBool(ms, name, "depthWrite", settings.depthWrite)) return std::nullopt;
            if (!ReadBool(ms, name, "cutout", settings.cutout)) return std::nullopt;

            auto* cull = ms.TryGet<std::string>("cull");
            if (cull != nullptr)
            {
                if (*cull == "none")
                    settings.cull = CullMode::None;
                else if (*cull == "back")
                    settings.cull = CullMode::Back;
                else
                {
                    LOG_WARN("Material '%s': Invalid cull type", name.c_str());
                    return std::nullopt;
                }
            }

            auto* blend = ms.TryGet<std::string>("blend");
            if (blend != nullptr)
            {
                if (*blend == "alpha")
                    settings.blend = BlendMode::Alpha;
                else if (*blend == "invert")
                    settings.blend = BlendMode::Invert;
                else if (*blend == "none")
                    settings.blend = BlendMode::None;
                else
                {
                    LOG_WARN("Material '%s': Invalid blend type", name.c_str());
                    return std::nullopt;
                }
            }
        }

        Material mat = renderer.CreateMaterial(*shader, settings);

        auto* textures = json.TryGet<std::unique_ptr<JsonObject>>("textures");
        if (textures)
        {
            auto& t = *(*textures);
            for (auto& [key, value] : t.values)
            {
                auto* val = t.TryGet<std::string>(key);
                if (val)
                {
                    auto tex = assets.Get<Texture>(*val);
                    if (tex.Get() != nullptr)
                        mat.SetTexture(key, *tex);
                    else
                    {
                        LOG_WARN("Material '%s': Texture '%s' not found", name.c_str(), key.c_str());
                        return std::nullopt;
                    }
                }
                else
                {
                    LOG_WARN("Material '%s' contains invalid type for texture '%s'", name.c_str(), key.c_str());
                    return std::nullopt;
                }
            }
        }

        auto* values = json.TryGet<std::unique_ptr<JsonObject>>("values");
        if (values)
        {
            auto& vals = *(*values);
            for (auto& [key, value] : vals.values)
            {
                auto* doubleVal = vals.TryGet<double>(key);
                if (doubleVal)
                {
                    mat.SetValue<float>(key, (float)(*doubleVal));
                    continue;
                }
                auto* arrVal = vals.TryGet<std::unique_ptr<JsonArray>>(key);
                if (arrVal)
                {
                    std::vector<float> floats;
                    bool invalid = false;
                    for (int i = 0; i < (*arrVal)->values.size(); i++)
                    {
                        auto* v = (*arrVal)->TryGet<double>(i);
                        if (v == nullptr)
                        {
                            invalid = true;
                            break;
                        }

                        floats.push_back((float)(*v));
                    }
                    if (invalid) continue;

                    if (floats.size() == 2)
                    {
                        glm::vec2 v(floats[0], floats[1]);
                        mat.SetValue<glm::vec2>(key, v);
                    }
                    else if (floats.size() == 3)
                    {
                        glm::vec3 v(floats[0], floats[1], floats[2]);
                        mat.SetValue<glm::vec3>(key, v);
                    }
                    else if (floats.size() == 4)
                    {
                        glm::vec4 v(floats[0], floats[1], floats[2], floats[3]);
                        mat.SetValue<glm::vec4>(key, v);
                    }
                }
            }
        }

        return std::move(mat);
	}
}