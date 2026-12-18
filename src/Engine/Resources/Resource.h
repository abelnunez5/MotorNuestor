#pragma once
#include <string>
#include <utility>

#include "Core/UUID.h"

class Resource {
public:
    enum class Type { Texture, Mesh, Model, Unknown };

    Resource(UUID uid, Type type) : uid(uid), type(type) {}
    virtual ~Resource() = default;

    Resource(const Resource&) = delete;
    Resource& operator=(const Resource&) = delete;

    UUID GetUID() const { return uid; }
    Type GetType() const { return type; }

    const std::string& GetName() const { return name; }
    void SetName(std::string newName) { name = std::move(newName); }

    const std::string& GetAssetsFile() const { return assetsFile; }
    const std::string& GetLibraryFile() const { return libraryFile; }
    void SetAssetsFile(std::string path) { assetsFile = std::move(path); }
    void SetLibraryFile(std::string path) { libraryFile = std::move(path); }

    unsigned int GetReferenceCount() const { return referenceCount; }
    bool IsLoadedToMemory() const { return loaded; }

    bool LoadToMemory()
    {
        if (!loaded)
            loaded = LoadInMemory();
        return loaded;
    }

    bool Reload()
    {
        if (loaded)
            loaded = ReloadInMemory();
        return loaded;
    }

    void UnloadFromMemory()
    {
        if (loaded)
            FreeMemory();
        loaded = false;
    }

protected:
    virtual bool LoadInMemory() = 0;
    virtual void FreeMemory() = 0;
    virtual bool ReloadInMemory()
    {
        FreeMemory();
        return LoadInMemory();
    }

private:
    friend class ModuleResources;

    UUID uid = kInvalidUUID;
    Type type = Type::Unknown;
    std::string name;
    std::string assetsFile;
    std::string libraryFile;
    unsigned int referenceCount = 0;
    bool loaded = false;
};
