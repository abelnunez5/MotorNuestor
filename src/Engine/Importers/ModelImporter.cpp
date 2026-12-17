#include "Importers/ModelImporter.h"

#include <nlohmann/json.hpp>

#include "Core/FileSystem.h"
#include "Core/Log.h"

namespace {

    nlohmann::json ToJson(const ModelImporter::Node& node)
    {
        nlohmann::json meshes = nlohmann::json::array();
        for (const ModelImporter::MeshRef& ref : node.meshes)
            meshes.push_back({ { "Mesh", ref.mesh }, { "Texture", ref.texture }, { "SourceIndex", ref.sourceIndex } });

        nlohmann::json children = nlohmann::json::array();
        for (const ModelImporter::Node& child : node.children)
            children.push_back(ToJson(child));

        return {
            { "Name", node.name },
            { "Translation", { node.position.x, node.position.y, node.position.z } },
            { "Rotation", { node.rotation.x, node.rotation.y, node.rotation.z, node.rotation.w } },
            { "Scale", { node.scale.x, node.scale.y, node.scale.z } },
            { "Meshes", std::move(meshes) },
            { "Children", std::move(children) }
        };
    }

    bool FromJson(const nlohmann::json& json, ModelImporter::Node& node)
    {
        const nlohmann::json& t = json.at("Translation");
        const nlohmann::json& r = json.at("Rotation");
        const nlohmann::json& s = json.at("Scale");

        node.name = json.value("Name", std::string{});
        node.position = glm::vec3(t.at(0).get<float>(), t.at(1).get<float>(), t.at(2).get<float>());
        node.rotation = glm::quat(r.at(3).get<float>(), r.at(0).get<float>(), r.at(1).get<float>(), r.at(2).get<float>());
        node.scale = glm::vec3(s.at(0).get<float>(), s.at(1).get<float>(), s.at(2).get<float>());

        for (const nlohmann::json& mesh : json.at("Meshes"))
            node.meshes.push_back({ mesh.value("Mesh", kInvalidUUID), mesh.value("Texture", kInvalidUUID), mesh.value("SourceIndex", -1) });

        for (const nlohmann::json& child : json.at("Children")) {
            node.children.emplace_back();
            if (!FromJson(child, node.children.back()))
                return false;
        }
        return true;
    }
}

bool ModelImporter::Save(const Node& root, const std::string& libraryPath)
{
    if (!FileSystem::WriteJson(libraryPath, ToJson(root), -1)) {
        LOG_ERROR("Could not save model to '%s'", libraryPath.c_str());
        return false;
    }
    return true;
}

bool ModelImporter::Load(const std::string& libraryPath, Node& outRoot)
{
    nlohmann::json json;
    if (!FileSystem::ReadJson(libraryPath, json)) {
        LOG_ERROR("Could not read model file '%s'", libraryPath.c_str());
        return false;
    }

    Node root;
    try {
        if (!FromJson(json, root))
            return false;
    }
    catch (const nlohmann::json::exception& error) {
        LOG_ERROR("'%s' is not a valid model file: %s", libraryPath.c_str(), error.what());
        return false;
    }

    outRoot = std::move(root);
    return true;
}
