#include "Resources/ResourceTexture.h"

#include "Importers/TextureImporter.h"

bool ResourceTexture::LoadInMemory()
{
    texture = TextureImporter::LoadFromLibrary(GetLibraryFile(), options, GetAssetsFile());
    return texture != nullptr;
}
