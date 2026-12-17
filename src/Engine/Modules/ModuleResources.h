#pragma once
#include <map>
#include <memory>
#include <string>

#include <nlohmann/json.hpp>

#include "Core/Module.h"
#include "Core/UUID.h"
#include "Resources/Resource.h"

class ModuleResources : public Module {
public:
    using Module::Module;

    void CleanUp() override;

    UUID Find(const std::string& assetsFile) const;
    UUID GenerateNewUID() const;

    Resource* RequestResource(UUID uid);
    void ReleaseResource(UUID uid);

    const Resource* GetResource(UUID uid) const;
    const std::map<UUID, std::unique_ptr<Resource>>& GetResources() const { return resources; }

    static std::string LibraryPath(UUID uid, Resource::Type type);
    static Resource::Type TypeFromExtension(const std::string& assetsFile);

    struct MetaData {
        UUID uid = kInvalidUUID;
        Resource::Type type = Resource::Type::Unknown;
        uint64_t lastModified = 0;
        nlohmann::json options;
    };

    static std::string MetaPath(const std::string& assetsFile) { return assetsFile + ".meta"; }
    static bool SaveMeta(const std::string& assetsFile, const MetaData& meta);
    static bool LoadMeta(const std::string& assetsFile, MetaData& outMeta);

private:
    Resource& AddResource(std::unique_ptr<Resource> resource);

    std::map<UUID, std::unique_ptr<Resource>> resources;
};
