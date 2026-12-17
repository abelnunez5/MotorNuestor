#pragma once
#include <string>
#include <vector>

#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>

#include "Core/UUID.h"

namespace ModelImporter {

    struct MeshRef {
        UUID mesh = kInvalidUUID;
        UUID texture = kInvalidUUID;
        int sourceIndex = -1;
    };

    struct Node {
        std::string name;
        glm::vec3 position{ 0.0f };
        glm::quat rotation{ 1.0f, 0.0f, 0.0f, 0.0f };
        glm::vec3 scale{ 1.0f };
        std::vector<MeshRef> meshes;
        std::vector<Node> children;
    };

    bool Save(const Node& root, const std::string& libraryPath);
    bool Load(const std::string& libraryPath, Node& outRoot);
}
