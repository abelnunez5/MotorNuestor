#include "Importers/MeshImporter.h"

#include <cstdint>
#include <cstring>
#include <vector>

#include "Core/FileSystem.h"
#include "Core/Log.h"
#include "Math/AABB.h"

namespace {

    constexpr uint32_t kMagic = 0x484D4E4D;
    constexpr uint32_t kVersion = 2;

    struct Header {
        uint32_t magic = kMagic;
        uint32_t version = kVersion;
        uint32_t vertexCount = 0;
        uint32_t indexCount = 0;
        uint32_t nameSize = 0;
        uint32_t texturePathSize = 0;
        int32_t sourceIndex = -1;
        float boundsMin[3] = {};
        float boundsMax[3] = {};
    };

    void Write(std::vector<uint8_t>& buffer, size_t& cursor, const void* data, size_t size)
    {
        if (size > 0)
            std::memcpy(buffer.data() + cursor, data, size);
        cursor += size;
    }

    bool Read(const std::vector<uint8_t>& buffer, size_t& cursor, void* data, size_t size)
    {
        if (cursor + size > buffer.size())
            return false;
        if (size > 0)
            std::memcpy(data, buffer.data() + cursor, size);
        cursor += size;
        return true;
    }
}

bool MeshImporter::Save(const FBXLoader::MeshData& mesh, const std::string& libraryPath)
{
    AABB bounds;
    for (const Mesh::Vertex& vertex : mesh.vertices)
        bounds.Expand(glm::vec3(vertex.position[0], vertex.position[1], vertex.position[2]));

    Header header;
    header.vertexCount = static_cast<uint32_t>(mesh.vertices.size());
    header.indexCount = static_cast<uint32_t>(mesh.indices.size());
    header.nameSize = static_cast<uint32_t>(mesh.name.size());
    header.texturePathSize = static_cast<uint32_t>(mesh.texturePath.size());
    header.sourceIndex = mesh.sourceIndex;
    for (int axis = 0; axis < 3; ++axis) {
        header.boundsMin[axis] = bounds.IsValid() ? bounds.min[axis] : 0.0f;
        header.boundsMax[axis] = bounds.IsValid() ? bounds.max[axis] : 0.0f;
    }

    const size_t verticesSize = mesh.vertices.size() * sizeof(Mesh::Vertex);
    const size_t indicesSize = mesh.indices.size() * sizeof(unsigned int);
    std::vector<uint8_t> buffer(sizeof(Header) + header.nameSize + header.texturePathSize + verticesSize + indicesSize);

    size_t cursor = 0;
    Write(buffer, cursor, &header, sizeof(Header));
    Write(buffer, cursor, mesh.name.data(), header.nameSize);
    Write(buffer, cursor, mesh.texturePath.data(), header.texturePathSize);
    Write(buffer, cursor, mesh.vertices.data(), verticesSize);
    Write(buffer, cursor, mesh.indices.data(), indicesSize);

    if (!FileSystem::WriteBinary(libraryPath, buffer)) {
        LOG_ERROR("Could not save mesh '%s' to '%s'", mesh.name.c_str(), libraryPath.c_str());
        return false;
    }
    return true;
}

bool MeshImporter::Load(const std::string& libraryPath, FBXLoader::MeshData& outMesh)
{
    std::vector<uint8_t> buffer;
    if (!FileSystem::ReadBinary(libraryPath, buffer)) {
        LOG_ERROR("Could not read mesh file '%s'", libraryPath.c_str());
        return false;
    }

    size_t cursor = 0;
    Header header;
    if (!Read(buffer, cursor, &header, sizeof(Header)) || header.magic != kMagic || header.version != kVersion) {
        LOG_ERROR("'%s' is not a valid mesh file", libraryPath.c_str());
        return false;
    }

    FBXLoader::MeshData mesh;
    mesh.sourceIndex = header.sourceIndex;
    mesh.name.resize(header.nameSize);
    mesh.texturePath.resize(header.texturePathSize);
    mesh.vertices.resize(header.vertexCount);
    mesh.indices.resize(header.indexCount);

    const bool ok = Read(buffer, cursor, mesh.name.data(), header.nameSize)
        && Read(buffer, cursor, mesh.texturePath.data(), header.texturePathSize)
        && Read(buffer, cursor, mesh.vertices.data(), mesh.vertices.size() * sizeof(Mesh::Vertex))
        && Read(buffer, cursor, mesh.indices.data(), mesh.indices.size() * sizeof(unsigned int));
    if (!ok) {
        LOG_ERROR("Mesh file '%s' is truncated", libraryPath.c_str());
        return false;
    }

    outMesh = std::move(mesh);
    return true;
}
