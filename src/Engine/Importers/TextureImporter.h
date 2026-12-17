#pragma once
#include <memory>
#include <string>
#include <vector>
#include "Importers/ImportOptions.h"
#include "Resources/Texture.h"

namespace TextureImporter {
    void Init();
    void CleanUp();   // vaciar la caché ANTES de que se destruya el contexto GL

    // Devuelve la textura cacheada si ya estaba cargada (DDS, PNG, ...)
    std::shared_ptr<Texture> Load(const std::string& path);
    const Texture& GetChecker();

    std::vector<std::shared_ptr<Texture>> GetLoaded();

    bool Import(const std::string& assetsPath, const std::string& libraryPath, const TextureImportOptions& options);
    std::shared_ptr<Texture> LoadFromLibrary(const std::string& libraryPath, const TextureImportOptions& options, const std::string& displayPath);
}

