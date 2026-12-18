#include "Resources/ResourceMesh.h"

#include <utility>

#include "Importers/MeshImporter.h"

bool ResourceMesh::LoadInMemory()
{
    FBXLoader::MeshData data;
    if (!MeshImporter::Load(GetLibraryFile(), data))
        return false;

    mesh = std::make_shared<Mesh>(std::move(data.name), std::move(data.vertices), std::move(data.indices));
    if (!data.texturePath.empty())
        mesh->SetTexturePath(std::move(data.texturePath));
    mesh->SetSource(GetAssetsFile(), data.sourceIndex);
    return true;
}
