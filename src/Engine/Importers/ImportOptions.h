#pragma once
#include <nlohmann/json.hpp>

struct TextureImportOptions {
    enum class Filter { Nearest, Linear, Mipmaps };
    enum class Wrap { Repeat, MirroredRepeat, ClampToEdge };

    Filter filter = Filter::Mipmaps;
    Wrap wrap = Wrap::Repeat;
    bool flipX = false;
    bool flipY = false;
};

struct MeshImportOptions {
    enum class UpAxis { Y, Z };

    float globalScale = 1.0f;
    UpAxis upAxis = UpAxis::Y;
    bool ignoreCameras = true;
    bool ignoreLights = true;
};

inline void to_json(nlohmann::json& j, const TextureImportOptions& o)
{
    j = { { "Filter", static_cast<int>(o.filter) }, { "Wrap", static_cast<int>(o.wrap) }, { "FlipX", o.flipX }, { "FlipY", o.flipY } };
}

inline void from_json(const nlohmann::json& j, TextureImportOptions& o)
{
    const TextureImportOptions defaults;
    o.filter = static_cast<TextureImportOptions::Filter>(j.value("Filter", static_cast<int>(defaults.filter)));
    o.wrap = static_cast<TextureImportOptions::Wrap>(j.value("Wrap", static_cast<int>(defaults.wrap)));
    o.flipX = j.value("FlipX", defaults.flipX);
    o.flipY = j.value("FlipY", defaults.flipY);
}

inline void to_json(nlohmann::json& j, const MeshImportOptions& o)
{
    j = { { "GlobalScale", o.globalScale }, { "UpAxis", static_cast<int>(o.upAxis) }, { "IgnoreCameras", o.ignoreCameras }, { "IgnoreLights", o.ignoreLights } };
}

inline void from_json(const nlohmann::json& j, MeshImportOptions& o)
{
    const MeshImportOptions defaults;
    o.globalScale = j.value("GlobalScale", defaults.globalScale);
    o.upAxis = static_cast<MeshImportOptions::UpAxis>(j.value("UpAxis", static_cast<int>(defaults.upAxis)));
    o.ignoreCameras = j.value("IgnoreCameras", defaults.ignoreCameras);
    o.ignoreLights = j.value("IgnoreLights", defaults.ignoreLights);
}
