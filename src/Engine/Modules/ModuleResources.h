#pragma once
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include <nlohmann/json.hpp>

#include "Core/Module.h"
#include "Core/UUID.h"
#include "Resources/Resource.h"

class ModuleResources : public Module {
public:
    using Module::Module;

    bool Init() override;
    UpdateStatus Update() override;
    void CleanUp() override;

    UUID Find(const std::string& assetsFile) const;
    UUID GenerateNewUID() const;
    UUID ImportFile(const std::string& assetsFile);
    UUID LoadOrImport(const std::string& assetsFile);

    void SetImportFolder(std::string folder) { importFolder = std::move(folder); }
    std::string CopyToAssets(const std::string& file) const;
    bool DeleteAsset(const std::string& assetsFile);
    bool ReimportWithOptions(const std::string& assetsFile, const nlohmann::json& options);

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
        std::vector<UUID> meshes;
        std::vector<std::string> meshNames;
    };

    static std::string MetaPath(const std::string& assetsFile) { return assetsFile + ".meta"; }
    static bool SaveMeta(const std::string& assetsFile, const MetaData& meta);
    static bool LoadMeta(const std::string& assetsFile, MetaData& outMeta);

private:
    bool RegisterFromMeta(const std::string& assetsFile, const MetaData& meta);
    void ScanAssets();
    void RemoveAssetResources(const std::string& assetsFile);

    std::map<std::string, uint64_t> watchedAssets;
    float scanTimer = 0.0f;
    std::string importFolder = "Assets";

    Resource& CreateNewResource(const std::string& assetsFile, Resource::Type type, UUID uid);
    bool ImportTexture(const std::string& assetsFile, MetaData& meta);
    bool ImportModel(const std::string& assetsFile, MetaData& meta);

    std::map<UUID, std::unique_ptr<Resource>> resources;
};
