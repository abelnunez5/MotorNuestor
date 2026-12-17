#pragma once
#include <map>
#include <memory>
#include <string>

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

private:
    Resource& AddResource(std::unique_ptr<Resource> resource);

    std::map<UUID, std::unique_ptr<Resource>> resources;
};
