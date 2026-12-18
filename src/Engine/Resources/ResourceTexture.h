#pragma once
#include <memory>

#include "Importers/ImportOptions.h"
#include "Resources/Resource.h"
#include "Resources/Texture.h"

class ResourceTexture : public Resource {
public:
    explicit ResourceTexture(UUID uid) : Resource(uid, Type::Texture) {}

    const std::shared_ptr<Texture>& GetTexture() const { return texture; }

    const TextureImportOptions& GetOptions() const { return options; }
    void SetOptions(const TextureImportOptions& newOptions) { options = newOptions; }

protected:
    bool LoadInMemory() override;
    void FreeMemory() override { texture.reset(); }
    bool ReloadInMemory() override;

private:
    std::shared_ptr<Texture> texture;
    TextureImportOptions options;
};
