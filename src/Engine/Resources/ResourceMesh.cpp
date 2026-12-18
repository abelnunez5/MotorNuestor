#include "Resources/ResourceMesh.h"

#include <utility>

#include "Importers/MeshImporter.h"

namespace {

    std::shared_ptr<Mesh> LoadMesh(const std::string& libraryFile, const std::string& assetsFile)
    {
        FBXLoader::MeshData data;
        if (!MeshImporter::Load(libraryFile, data))
            return nullptr;

        auto mesh = std::make_shared<Mesh>(std::move(data.name), std::move(data.vertices), std::move(data.indices));
        if (!data.texturePath.empty())
            mesh->SetTexturePath(std::move(data.texturePath));
        mesh->SetSource(assetsFile, data.sourceIndex);
        return mesh;
    }
}

bool ResourceMesh::LoadInMemory()
{
    mesh = LoadMesh(GetLibraryFile(), GetAssetsFile());
    return mesh != nullptr;
}

bool ResourceMesh::ReloadInMemory()
{
    std::shared_ptr<Mesh> fresh = LoadMesh(GetLibraryFile(), GetAssetsFile());
    if (!fresh)
        return false;

    if (mesh)
        *mesh = std::move(*fresh);
    else
        mesh = std::move(fresh);
    return true;
}
