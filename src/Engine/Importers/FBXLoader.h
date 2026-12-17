#pragma once
#include <string>
#include <vector>

#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp> 

#include "Importers/ImportOptions.h"
#include "Resources/Mesh.h"

namespace FBXLoader {

	struct MeshData {
		std::string name;
		std::vector<Mesh::Vertex> vertices;
		std::vector<unsigned int> indices;
		std::string texturePath;
		int sourceIndex = -1;
	};

    struct Node {
        std::string name;
        glm::vec3 position{ 0.0f };
        glm::quat rotation{ 1.0f, 0.0f, 0.0f, 0.0f };
        glm::vec3 scale{ 1.0f };
        std::vector<MeshData> meshes;
        std::vector<Node> children;
    };

    void Init();
    void CleanUp();
    bool Load(const std::string& path, const MeshImportOptions& options, Node& outRoot);
	bool LoadMeshData(const std::string& path, std::vector<MeshData>& outMeshes);
}