#pragma once
#include <string>
#include <vector>

#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp> 

#include "Resources/Mesh.h"

namespace FBXLoader {

    struct Node {
        std::string name;
        glm::vec3 position{ 0.0f };
        glm::quat rotation{ 1.0f, 0.0f, 0.0f, 0.0f };
        glm::vec3 scale{ 1.0f };
        std::vector<Mesh> meshes;
        std::vector<Node> children;
    };

    void Init();
    void CleanUp();
    bool Load(const std::string& path, Node& outRoot);
}