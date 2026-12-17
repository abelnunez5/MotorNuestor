#pragma once
#include "Importers/ModelImporter.h"
#include "Resources/Resource.h"

class ResourceModel : public Resource {
public:
    explicit ResourceModel(UUID uid) : Resource(uid, Type::Model) {}

    const ModelImporter::Node& GetRoot() const { return root; }

protected:
    bool LoadInMemory() override { return ModelImporter::Load(GetLibraryFile(), root); }
    void FreeMemory() override { root = ModelImporter::Node{}; }

private:
    ModelImporter::Node root;
};
