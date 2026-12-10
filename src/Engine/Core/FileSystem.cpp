#include "Core/FileSystem.h"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <system_error>

#include "Core/Log.h"

namespace fs = std::filesystem;

namespace {

    fs::path ToPath(const std::string& path)
    {
        return fs::u8path(path);
    }

    std::string FromPath(const fs::path& path)
    {
        return path.generic_u8string();
    }

    void EnsureParentDirectory(const fs::path& filePath)
    {
        const fs::path parent = filePath.parent_path();
        if (!parent.empty()) 
        {
            std::error_code ec;
            fs::create_directories(parent, ec);
        }
    }
}

bool FileSystem::Init()
{
    const char* requiredDirs[] = {
        "Assets",
        "Assets/Resources",
        "Library",
        "Library/Meshes",
        "Library/Textures",
        "Library/Models",
        "Library/Scenes",
        "Settings"
    };

    for (const char* dir : requiredDirs) 
    {
        if (!CreateDirectories(dir)) 
        {
            LOG_ERROR("Failed to create engine directory: %s", dir);
            return false;
        }
    }

    LOG("FileSystem initialized");
    return true;
}

bool FileSystem::Exists(const std::string& path)
{
    std::error_code ec;
    return fs::exists(ToPath(path), ec);
}

bool FileSystem::IsDirectory(const std::string& path)
{
    std::error_code ec;
    return fs::is_directory(ToPath(path), ec);
}

bool FileSystem::CreateDirectories(const std::string& path)
{
    if (path.empty())
        return false;

    std::error_code ec;
    const fs::path target = ToPath(path);
    if (fs::exists(target, ec))
        return fs::is_directory(target, ec);

    return fs::create_directories(target, ec);
}

bool FileSystem::RemoveFile(const std::string& path)
{
    std::error_code ec;
    return fs::remove(ToPath(path), ec);
}

bool FileSystem::RemoveAll(const std::string& path)
{
    std::error_code ec;
    return fs::remove_all(ToPath(path), ec) != static_cast<std::uintmax_t>(-1);
}

bool FileSystem::Rename(const std::string& oldPath, const std::string& newPath)
{
    std::error_code ec;
    const fs::path dst = ToPath(newPath);
    EnsureParentDirectory(dst);
    fs::rename(ToPath(oldPath), dst, ec);
    return !ec;
}

uint64_t FileSystem::GetLastWriteTime(const std::string& path)
{
    std::error_code ec;
    const auto ftime = fs::last_write_time(ToPath(path), ec);
    if (ec)
        return 0;
    return static_cast<uint64_t>(ftime.time_since_epoch().count());
}

std::vector<std::string> FileSystem::ListFiles(const std::string& directory, bool recursive)
{
    std::vector<std::string> result;
    std::error_code ec;
    const fs::path root = ToPath(directory);
    if (!fs::exists(root, ec) || !fs::is_directory(root, ec))
        return result;

    if (recursive) 
    {
        for (const auto& entry : fs::recursive_directory_iterator(root, ec)) 
        {
            if (!ec && entry.is_regular_file(ec))
                result.push_back(FromPath(entry.path()));
        }
    }
    else 
    {
        for (const auto& entry : fs::directory_iterator(root, ec)) 
        {
            if (!ec && entry.is_regular_file(ec))
                result.push_back(FromPath(entry.path()));
        }
    }

    std::sort(result.begin(), result.end());
    return result;
}

std::string FileSystem::NormalizePath(const std::string& path)
{
    return FromPath(ToPath(path).lexically_normal());
}

std::string FileSystem::GetExtension(const std::string& path)
{
    std::string ext = ToPath(path).extension().u8string();
    std::transform(ext.begin(), ext.end(), ext.begin(),
        [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return ext;
}

std::string FileSystem::GetFileName(const std::string& path)
{
    return ToPath(path).filename().u8string();
}

std::string FileSystem::GetStem(const std::string& path)
{
    return ToPath(path).stem().u8string();
}

std::string FileSystem::GetParentPath(const std::string& path)
{
    return FromPath(ToPath(path).parent_path());
}

bool FileSystem::ReadBinary(const std::string& path, std::vector<uint8_t>& outData)
{
    std::ifstream file(ToPath(path), std::ios::binary | std::ios::ate);
    if (!file)
        return false;

    const std::streamsize size = file.tellg();
    if (size < 0)
        return false;

    outData.resize(static_cast<size_t>(size));
    file.seekg(0, std::ios::beg);
    if (size > 0 && !file.read(reinterpret_cast<char*>(outData.data()), size))
        return false;

    return true;
}

bool FileSystem::WriteBinary(const std::string& path, const void* data, size_t size)
{
    const fs::path target = ToPath(path);
    EnsureParentDirectory(target);

    std::ofstream file(target, std::ios::binary | std::ios::trunc);
    if (!file)
        return false;

    if (size > 0 && data != nullptr)
        file.write(reinterpret_cast<const char*>(data), static_cast<std::streamsize>(size));

    return file.good();
}

bool FileSystem::WriteBinary(const std::string& path, const std::vector<uint8_t>& data)
{
    return WriteBinary(path, data.data(), data.size());
}

bool FileSystem::ReadText(const std::string& path, std::string& outText)
{
    std::ifstream file(ToPath(path), std::ios::binary);
    if (!file)
        return false;

    outText.assign((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    return true;
}

bool FileSystem::WriteText(const std::string& path, const std::string& text)
{
    const fs::path target = ToPath(path);
    EnsureParentDirectory(target);

    std::ofstream file(target, std::ios::binary | std::ios::trunc);
    if (!file)
        return false;

    file.write(text.data(), static_cast<std::streamsize>(text.size()));
    return file.good();
}

bool FileSystem::ReadJson(const std::string& path, nlohmann::json& outJson)
{
    std::string text;
    if (!ReadText(path, text))
        return false;

    outJson = nlohmann::json::parse(text, nullptr, false);
    if (outJson.is_discarded()) 
    {
        LOG_ERROR("Failed to parse JSON file: %s", path.c_str());
        return false;
    }
    return true;
}

bool FileSystem::WriteJson(const std::string& path, const nlohmann::json& json, int indent)
{
    return WriteText(path, json.dump(indent));
}