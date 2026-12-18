#pragma once
#include <memory>
#include <utility>
#include "Core/UUID.h"
#include "Resources/Texture.h"
#include "Scene/Component.h"

class ModuleResources;

class TextureComponent : public Component {
public:
    static constexpr Type StaticType = Type::Texture;
    explicit TextureComponent(GameObject& owner) : Component(owner, StaticType) {}
    ~TextureComponent() override { ReleaseResource(); }

    void SetTexture(std::shared_ptr<Texture> newTexture);
    bool SetTextureResource(ModuleResources& resources, UUID uid);
    UUID GetResourceUID() const { return resourceUid; }
    const std::shared_ptr<Texture>& GetTexture() const { return texture; }

    void SetShowChecker(bool enabled) { showChecker = enabled; }
    bool IsShowingChecker() const { return showChecker; }

    // Textura que se dibujaría ahora mismo (checker, la propia o nullptr)
    const Texture* GetActive() const;

    void Bind() const;
    static void Unbind();

private:
    void ReleaseResource();

    std::shared_ptr<Texture> texture;
    ModuleResources* resources = nullptr;
    UUID resourceUid = kInvalidUUID;
    bool showChecker = false;
};

