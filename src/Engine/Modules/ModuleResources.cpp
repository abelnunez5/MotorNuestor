#include "Modules/ModuleResources.h"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <filesystem>
#include <utility>

#include "Core/FileSystem.h"
#include "Core/Log.h"
#include "Core/Time.h"
#include "Importers/FBXLoader.h"
#include "Importers/ImportOptions.h"
#include "Importers/MeshImporter.h"
#include "Importers/ModelImporter.h"
#include "Importers/TextureImporter.h"
#include "Resources/ResourceMesh.h"
#include "Resources/ResourceModel.h"
#include "Resources/ResourceTexture.h"

namespace {

    std::string ResolveTexturePath(const std::string& texturePath, const std::string& modelPath)
    {
        namespace fs = std::filesystem;
        const fs::path raw(texturePath);
        const fs::path modelDir = fs::path(modelPath).parent_path();
        const fs::path candidates[] = {
            raw,
            modelDir / raw,
            modelDir / raw.filename(),
            modelDir / "Textures" / raw.filename(),
            fs::path("Assets/Resources") / raw.filename(),
            fs::path("Assets/Textures") / raw.filename()
        };
        for (const fs::path& candidate : candidates) {
            std::error_code ec;
            if (fs::exists(candidate, ec))
                return FileSystem::NormalizePath(candidate.string());
        }
        return {};
    }

    double MillisecondsSince(std::chrono::steady_clock::time_point start)
    {
        return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
    }
}

bool ModuleResources::Init()
{
    FBXLoader::Init();
    TextureImporter::Init();

    const auto start = std::chrono::steady_clock::now();
    ScanAssets();
    LOG("Assets checked: %zu resources ready in %.1f ms", resources.size(), MillisecondsSince(start));
    return true;
}

UpdateStatus ModuleResources::Update()
{
    scanTimer += Time::RealDeltaTime();
    if (scanTimer >= 1.0f) {
        scanTimer = 0.0f;
        ScanAssets();
    }
    return UpdateStatus::Continue;
}

void ModuleResources::CleanUp()
{
    for (auto& [uid, resource] : resources)
        resource->UnloadFromMemory();
    resources.clear();
    watchedAssets.clear();
    TextureImporter::CleanUp();
    FBXLoader::CleanUp();
}

void ModuleResources::ScanAssets()
{
    for (auto it = watchedAssets.begin(); it != watchedAssets.end();) {
        if (FileSystem::Exists(it->first)) {
            ++it;
            continue;
        }
        LOG("Asset removed from disk: %s", it->first.c_str());
        const std::string removed = it->first;
        it = watchedAssets.erase(it);
        RemoveAssetResources(removed);
        FileSystem::RemoveFile(MetaPath(removed));
    }

    for (const std::string& file : FileSystem::ListFiles("Assets", true)) {
        const std::string assetsFile = FileSystem::NormalizePath(file);
        if (TypeFromExtension(assetsFile) == Resource::Type::Unknown)
            continue;

        const uint64_t writeTime = FileSystem::GetLastWriteTime(assetsFile);
        const auto it = watchedAssets.find(assetsFile);
        if (it == watchedAssets.end()) {
            LoadOrImport(assetsFile);
        }
        else if (it->second != writeTime) {
            LOG("Asset changed, reimporting: %s", assetsFile.c_str());
            ImportFile(assetsFile);
        }
        watchedAssets[assetsFile] = writeTime;
    }
}

bool ModuleResources::DeleteAsset(const std::string& path)
{
    const std::string assetsFile = FileSystem::NormalizePath(path);
    if (!FileSystem::RemoveFile(assetsFile)) {
        LOG_ERROR("Could not delete asset '%s'", assetsFile.c_str());
        return false;
    }
    FileSystem::RemoveFile(MetaPath(assetsFile));
    watchedAssets.erase(assetsFile);
    RemoveAssetResources(assetsFile);
    LOG("Asset deleted with its Library files: %s", assetsFile.c_str());
    return true;
}

bool ModuleResources::ReimportWithOptions(const std::string& path, const nlohmann::json& options)
{
    const std::string assetsFile = FileSystem::NormalizePath(path);
    MetaData meta;
    if (LoadMeta(assetsFile, meta)) {
        meta.options = options;
        SaveMeta(assetsFile, meta);
    }
    return ImportFile(assetsFile) != kInvalidUUID;
}

void ModuleResources::RemoveAssetResources(const std::string& assetsFile)
{
    for (auto it = resources.begin(); it != resources.end();) {
        if (it->second->GetAssetsFile() != assetsFile) {
            ++it;
            continue;
        }
        FileSystem::RemoveFile(it->second->GetLibraryFile());
        it->second->UnloadFromMemory();
        it = resources.erase(it);
    }
}

std::string ModuleResources::CopyToAssets(const std::string& file) const
{
    namespace fs = std::filesystem;
    std::error_code ec;
    const fs::path source = fs::absolute(fs::u8path(file), ec);
    const fs::path relative = fs::relative(source, fs::absolute("Assets", ec), ec);
    if (!ec && !relative.empty() && *relative.begin() != "..")
        return FileSystem::NormalizePath("Assets/" + relative.generic_u8string());

    const std::string destination = importFolder + "/" + source.filename().u8string();
    fs::copy_file(source, fs::u8path(destination), fs::copy_options::overwrite_existing, ec);
    if (ec) {
        LOG_ERROR("Could not copy '%s' into '%s': %s", file.c_str(), importFolder.c_str(), ec.message().c_str());
        return {};
    }
    LOG("Copied '%s' into %s", source.filename().u8string().c_str(), importFolder.c_str());
    return FileSystem::NormalizePath(destination);
}

UUID ModuleResources::LoadOrImport(const std::string& path)
{
    const std::string assetsFile = FileSystem::NormalizePath(path);
    if (const UUID uid = Find(assetsFile); uid != kInvalidUUID)
        return uid;

    MetaData meta;
    if (LoadMeta(assetsFile, meta) && meta.type == TypeFromExtension(assetsFile)
        && meta.lastModified == FileSystem::GetLastWriteTime(assetsFile) && RegisterFromMeta(assetsFile, meta))
        return meta.uid;

    return ImportFile(assetsFile);
}

bool ModuleResources::RegisterFromMeta(const std::string& assetsFile, const MetaData& meta)
{
    if (!FileSystem::Exists(LibraryPath(meta.uid, meta.type)))
        return false;
    for (UUID mesh : meta.meshes)
        if (!FileSystem::Exists(LibraryPath(mesh, Resource::Type::Mesh)))
            return false;

    if (meta.type == Resource::Type::Texture) {
        const TextureImportOptions options = meta.options.is_object() ? meta.options.get<TextureImportOptions>() : TextureImportOptions{};
        static_cast<ResourceTexture&>(CreateNewResource(assetsFile, meta.type, meta.uid)).SetOptions(options);
        return true;
    }

    for (size_t i = 0; i < meta.meshes.size(); ++i)
        CreateNewResource(assetsFile, Resource::Type::Mesh, meta.meshes[i])
            .SetName(i < meta.meshNames.size() ? meta.meshNames[i] : "Mesh " + std::to_string(i));
    CreateNewResource(assetsFile, meta.type, meta.uid);
    return true;
}

UUID ModuleResources::Find(const std::string& assetsFile) const
{
    const auto lower = [](std::string text) {
        std::transform(text.begin(), text.end(), text.begin(), [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
        return text;
    };
    const std::string normalized = lower(FileSystem::NormalizePath(assetsFile));
    const Resource::Type type = TypeFromExtension(normalized);
    for (const auto& [uid, resource] : resources)
        if (resource->GetType() == type && lower(resource->GetAssetsFile()) == normalized)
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

UUID ModuleResources::ImportFile(const std::string& path)
{
    const std::string assetsFile = FileSystem::NormalizePath(path);
    const Resource::Type type = TypeFromExtension(assetsFile);
    if (type == Resource::Type::Unknown) {
        LOG_WARNING("Unsupported asset type: %s", assetsFile.c_str());
        return kInvalidUUID;
    }

    MetaData meta;
    if (!LoadMeta(assetsFile, meta) || meta.type != type) {
        meta = MetaData{};
        meta.uid = GenerateNewUID();
        meta.type = type;
    }
    meta.lastModified = FileSystem::GetLastWriteTime(assetsFile);

    const bool imported = type == Resource::Type::Texture ? ImportTexture(assetsFile, meta) : ImportModel(assetsFile, meta);
    if (!imported)
        return kInvalidUUID;

    SaveMeta(assetsFile, meta);
    return meta.uid;
}

bool ModuleResources::ImportTexture(const std::string& assetsFile, MetaData& meta)
{
    const TextureImportOptions options = meta.options.is_object() ? meta.options.get<TextureImportOptions>() : TextureImportOptions{};
    meta.options = options;

    if (!TextureImporter::Import(assetsFile, LibraryPath(meta.uid, Resource::Type::Texture), options))
        return false;

    auto& texture = static_cast<ResourceTexture&>(CreateNewResource(assetsFile, Resource::Type::Texture, meta.uid));
    texture.SetOptions(options);
    texture.Reload();
    LOG("Texture imported to Library: %s", assetsFile.c_str());
    return true;
}

bool ModuleResources::ImportModel(const std::string& assetsFile, MetaData& meta)
{
    const MeshImportOptions options = meta.options.is_object() ? meta.options.get<MeshImportOptions>() : MeshImportOptions{};
    meta.options = options;

    const auto start = std::chrono::steady_clock::now();
    FBXLoader::Node fbxRoot;
    if (!FBXLoader::Load(assetsFile, options, fbxRoot))
        return false;
    LOG("FBX '%s' loaded with Assimp in %.1f ms", assetsFile.c_str(), MillisecondsSince(start));

    const std::vector<UUID> previousMeshes = std::move(meta.meshes);
    meta.meshes.clear();
    meta.meshNames.clear();

    const auto convert = [&](const auto& self, const FBXLoader::Node& source) -> ModelImporter::Node {
        ModelImporter::Node node;
        node.name = source.name;
        node.position = source.position;
        node.rotation = source.rotation;
        node.scale = source.scale;

        for (const FBXLoader::MeshData& data : source.meshes) {
            const size_t index = meta.meshes.size();
            const UUID meshUid = index < previousMeshes.size() ? previousMeshes[index] : GenerateNewUID();
            if (!MeshImporter::Save(data, LibraryPath(meshUid, Resource::Type::Mesh)))
                continue;
            Resource& mesh = CreateNewResource(assetsFile, Resource::Type::Mesh, meshUid);
            mesh.SetName(data.name.empty() ? "Mesh" : data.name);
            mesh.Reload();
            meta.meshes.push_back(meshUid);
            meta.meshNames.push_back(mesh.GetName());

            ModelImporter::MeshRef ref;
            ref.mesh = meshUid;
            ref.sourceIndex = data.sourceIndex;
            if (!data.texturePath.empty()) {
                const std::string texturePath = ResolveTexturePath(data.texturePath, assetsFile);
                if (texturePath.empty())
                    LOG_WARNING("Texture '%s' of mesh '%s' not found", data.texturePath.c_str(), data.name.c_str());
                else
                    ref.texture = LoadOrImport(texturePath);
            }
            node.meshes.push_back(ref);
        }

        for (const FBXLoader::Node& child : source.children)
            node.children.push_back(self(self, child));
        return node;
    };

    const ModelImporter::Node root = convert(convert, fbxRoot);
    if (!ModelImporter::Save(root, LibraryPath(meta.uid, Resource::Type::Model)))
        return false;

    CreateNewResource(assetsFile, Resource::Type::Model, meta.uid).Reload();
    LOG("Model '%s' imported to Library (%zu meshes) in %.1f ms", assetsFile.c_str(), meta.meshes.size(), MillisecondsSince(start));
    return true;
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

Resource::Type ModuleResources::TypeFromExtension(const std::string& assetsFile)
{
    const std::string extension = FileSystem::GetExtension(assetsFile);
    if (extension == ".fbx")
        return Resource::Type::Model;
    if (extension == ".png" || extension == ".dds" || extension == ".tga" || extension == ".jpg" || extension == ".jpeg")
        return Resource::Type::Texture;
    return Resource::Type::Unknown;
}

bool ModuleResources::SaveMeta(const std::string& assetsFile, const MetaData& meta)
{
    const nlohmann::json json = {
        { "UID", meta.uid },
        { "Type", static_cast<int>(meta.type) },
        { "LastModified", meta.lastModified },
        { "Options", meta.options },
        { "Meshes", meta.meshes },
        { "MeshNames", meta.meshNames }
    };
    return FileSystem::WriteJson(MetaPath(assetsFile), json);
}

bool ModuleResources::LoadMeta(const std::string& assetsFile, MetaData& outMeta)
{
    nlohmann::json json;
    if (!FileSystem::ReadJson(MetaPath(assetsFile), json) || !json.is_object())
        return false;

    outMeta.uid = json.value("UID", kInvalidUUID);
    outMeta.type = static_cast<Resource::Type>(json.value("Type", static_cast<int>(Resource::Type::Unknown)));
    outMeta.lastModified = json.value("LastModified", uint64_t{ 0 });
    outMeta.options = json.value("Options", nlohmann::json::object());
    outMeta.meshes = json.value("Meshes", std::vector<UUID>{});
    outMeta.meshNames = json.value("MeshNames", std::vector<std::string>{});
    return outMeta.uid != kInvalidUUID;
}

Resource& ModuleResources::CreateNewResource(const std::string& assetsFile, Resource::Type type, UUID uid)
{
    std::unique_ptr<Resource>& slot = resources[uid];
    if (!slot || slot->GetType() != type) {
        switch (type) {
        case Resource::Type::Texture: slot = std::make_unique<ResourceTexture>(uid); break;
        case Resource::Type::Mesh: slot = std::make_unique<ResourceMesh>(uid); break;
        default: slot = std::make_unique<ResourceModel>(uid); break;
        }
    }

    Resource& resource = *slot;
    resource.SetAssetsFile(assetsFile);
    resource.SetLibraryFile(LibraryPath(uid, type));
    if (resource.GetName().empty())
        resource.SetName(FileSystem::GetFileName(assetsFile));
    return resource;
}
