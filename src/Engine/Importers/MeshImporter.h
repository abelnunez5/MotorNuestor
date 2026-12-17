#pragma once
#include <string>

#include "Importers/FBXLoader.h"

namespace MeshImporter {

    bool Save(const FBXLoader::MeshData& mesh, const std::string& libraryPath);
    bool Load(const std::string& libraryPath, FBXLoader::MeshData& outMesh);
}
