#pragma once
#include <algorithm>
#include <memory>
#include <utility>
#include <vector>

#include "Core/UUID.h"
#include "Modules/ModuleResources.h"
#include "Resources/Mesh.h"
#include "Resources/NormalLines.h"
#include "Resources/ResourceMesh.h"
#include "Scene/Component.h"
#include "Scene/GameObject.h"
#include "Scene/Transform.h"

class MeshComponent : public Component {
public:
    static constexpr Type StaticType = Type::Mesh;
    MeshComponent(GameObject& owner, Mesh mesh) : Component(owner, StaticType), mesh(std::make_shared<Mesh>(std::move(mesh)))
    {
        UpdateNormalsLength();
    }

    MeshComponent(GameObject& owner, ModuleResources& resources, UUID meshUid) : Component(owner, StaticType)
    {
        if (!SetMeshResource(resources, meshUid))
            mesh = std::make_shared<Mesh>("Missing mesh", std::vector<Mesh::Vertex>{}, std::vector<unsigned int>{});
    }

    ~MeshComponent() override { ReleaseResource(); }

    bool SetMeshResource(ModuleResources& newResources, UUID uid)
    {
        const auto* resource = static_cast<const ResourceMesh*>(newResources.RequestResource(uid));
        if (!resource || resource->GetType() != Resource::Type::Mesh || !resource->GetMesh()) {
            if (resource)
                newResources.ReleaseResource(uid);
            return false;
        }

        ReleaseResource();
        resources = &newResources;
        resourceUid = uid;
        mesh = resource->GetMesh();
        UpdateNormalsLength();
        return true;
    }

    UUID GetResourceUID() const { return resourceUid; }

    const Mesh& GetMesh() const { return *mesh; }
    AABB GetWorldBounds() const { return mesh->GetBounds().Transformed(GetOwner().GetTransform().WorldMatrix()); }

    bool ShowVertexNormals() const { return showVertexNormals; }
    void SetShowVertexNormals(bool enabled) { showVertexNormals = enabled; }
    bool ShowFaceNormals() const { return showFaceNormals; }
    void SetShowFaceNormals(bool enabled) { showFaceNormals = enabled; }
    float GetNormalsLength() const { return normalsLength; }
    void SetNormalsLength(float length) { normalsLength = length; }

    bool IsDrawingNormals() const { return showVertexNormals || showFaceNormals; }
    void DrawNormals() const { normalLines.Draw(*mesh, showVertexNormals, showFaceNormals, normalsLength); }

private:
    void UpdateNormalsLength()
    {
        const AABB& bounds = mesh->GetBounds();
        if (bounds.IsValid())
            normalsLength = std::max(bounds.Radius() * 0.05f, 0.001f);  // Line 5% as long as the mesh
    }

    void ReleaseResource()
    {
        if (resources && resourceUid != kInvalidUUID)
            resources->ReleaseResource(resourceUid);
        resources = nullptr;
        resourceUid = kInvalidUUID;
    }

    std::shared_ptr<const Mesh> mesh;
    ModuleResources* resources = nullptr;
    UUID resourceUid = kInvalidUUID;

    bool showVertexNormals = false;
    bool showFaceNormals = false;
    float normalsLength = 0.1f;
    mutable NormalLines normalLines;
};
