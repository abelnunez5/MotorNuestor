#include <glad/glad.h>
#include "Scene/TextureComponent.h"
#include "Importers/TextureImporter.h"
#include "Modules/ModuleResources.h"
#include "Resources/ResourceTexture.h"

void TextureComponent::SetTexture(std::shared_ptr<Texture> newTexture)
{
    ReleaseResource();
    texture = std::move(newTexture);
}

bool TextureComponent::SetTextureResource(ModuleResources& newResources, UUID uid)
{
    const auto* resource = static_cast<const ResourceTexture*>(newResources.RequestResource(uid));
    if (!resource || resource->GetType() != Resource::Type::Texture) {
        if (resource)
            newResources.ReleaseResource(uid);
        return false;
    }

    ReleaseResource();
    resources = &newResources;
    resourceUid = uid;
    texture = resource->GetTexture();
    return true;
}

void TextureComponent::ReleaseResource()
{
    if (resources && resourceUid != kInvalidUUID)
        resources->ReleaseResource(resourceUid);
    resources = nullptr;
    resourceUid = kInvalidUUID;
}

const Texture* TextureComponent::GetActive() const
{
    return showChecker ? &TextureImporter::GetChecker() : texture.get();
}

void TextureComponent::Bind() const
{
    if (!IsActive())
        return;

    const Texture* active = GetActive();
    if (!active)
        return;
    glEnable(GL_TEXTURE_2D);
    active->Bind();
}

void TextureComponent::Unbind()
{
    Texture::Unbind();
    glDisable(GL_TEXTURE_2D);
}