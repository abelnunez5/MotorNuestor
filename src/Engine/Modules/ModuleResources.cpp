#include "Modules/ModuleResources.h"

#include "Core/Log.h"

void ModuleResources::CleanUp()
{
    for (auto& [uid, resource] : resources)
        resource->UnloadFromMemory();
    resources.clear();
}

UUID ModuleResources::Find(const std::string& assetsFile) const
{
    for (const auto& [uid, resource] : resources)
        if (resource->GetAssetsFile() == assetsFile)
            return uid;
    return kInvalidUUID;
}

UUID ModuleResources::GenerateNewUID() const
{
    UUID uid = UUIDGen::Generate();
    while (uid == kInvalidUUID || resources.count(uid) > 0)
        uid = UUIDGen::Generate();
    return uid;
}

Resource* ModuleResources::RequestResource(UUID uid)
{
    const auto it = resources.find(uid);
    if (it == resources.end())
        return nullptr;

    Resource& resource = *it->second;
    if (resource.referenceCount == 0 && !resource.LoadToMemory()) {
        LOG_ERROR("Could not load resource %llu from '%s'", static_cast<unsigned long long>(uid), resource.GetLibraryFile().c_str());
        return nullptr;
    }

    ++resource.referenceCount;
    return &resource;
}

void ModuleResources::ReleaseResource(UUID uid)
{
    const auto it = resources.find(uid);
    if (it == resources.end() || it->second->referenceCount == 0)
        return;

    Resource& resource = *it->second;
    if (--resource.referenceCount == 0)
        resource.UnloadFromMemory();
}

const Resource* ModuleResources::GetResource(UUID uid) const
{
    const auto it = resources.find(uid);
    return it != resources.end() ? it->second.get() : nullptr;
}

std::string ModuleResources::LibraryPath(UUID uid, Resource::Type type)
{
    const std::string id = std::to_string(uid);
    switch (type) {
    case Resource::Type::Texture: return "Library/Textures/" + id + ".tex";
    case Resource::Type::Mesh: return "Library/Meshes/" + id + ".mesh";
    case Resource::Type::Model: return "Library/Models/" + id + ".model";
    default: return {};
    }
}

Resource& ModuleResources::AddResource(std::unique_ptr<Resource> resource)
{
    Resource& reference = *resource;
    resources[resource->GetUID()] = std::move(resource);
    return reference;
}
