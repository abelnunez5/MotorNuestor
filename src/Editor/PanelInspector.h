#pragma once
#include <string>

#include "Core/UUID.h"
#include "Importers/ImportOptions.h"
#include "Panel.h"

class Application;
class CameraComponent;
class Component;
class MeshComponent;
class TextureComponent;
class Transform;

class PanelInspector : public Panel {
public:
    explicit PanelInspector(Application& app) : Panel("Inspector"), app(app) {}

protected:
    void DrawContent() override;

private:
    void DrawTransformSection(Transform& transform);
    void DrawMeshSection(MeshComponent& meshComponent, Component*& pendingDelete);
    void DrawTextureSection(TextureComponent& component, Component*& pendingDelete);
    void DrawCameraSection(CameraComponent& camera, Component*& pendingDelete);
    void DrawAssetSection(const std::string& assetsFile);

    Application& app;

    std::string inspectedAsset;
    UUID inspectedUid = kInvalidUUID;
    TextureImportOptions textureOptions;
    MeshImportOptions meshOptions;
};