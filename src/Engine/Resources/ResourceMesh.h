#pragma once
#include <memory>

#include "Resources/Mesh.h"
#include "Resources/Resource.h"

class ResourceMesh : public Resource {
public:
    explicit ResourceMesh(UUID uid) : Resource(uid, Type::Mesh) {}

    const Mesh* GetMesh() const { return mesh.get(); }

protected:
    bool LoadInMemory() override;
    void FreeMemory() override { mesh.reset(); }

private:
    std::unique_ptr<Mesh> mesh;
};
