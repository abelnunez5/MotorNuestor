#include "Resources/ResourceTexture.h"

#include <utility>

#include "Importers/TextureImporter.h"

bool ResourceTexture::LoadInMemory()
{
    texture = TextureImporter::LoadFromLibrary(GetLibraryFile(), options, GetAssetsFile());
    return texture != nullptr;
}

bool ResourceTexture::ReloadInMemory()
{
    std::shared_ptr<Texture> fresh = TextureImporter::LoadFromLibrary(GetLibraryFile(), options, GetAssetsFile());
    if (!fresh)
        return false;

    if (texture)
        *texture = std::move(*fresh);
    else
        texture = std::move(fresh);
    return true;
}
