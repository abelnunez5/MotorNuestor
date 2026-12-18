#pragma once
#include <memory>

#include "Resources/Mesh.h"
#include "Resources/Resource.h"

class ResourceMesh : public Resource {
public:
    explicit ResourceMesh(UUID uid) : Resource(uid, Type::Mesh) {}

    std::shared_ptr<const Mesh> GetMesh() const { return mesh; }

protected:
    bool LoadInMemory() override;
    void FreeMemory() override { mesh.reset(); }
    bool ReloadInMemory() override;

private:
    std::shared_ptr<Mesh> mesh;
};
