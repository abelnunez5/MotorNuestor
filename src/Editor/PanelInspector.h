#pragma once
#include "Panel.h"

class Application;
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

    Application& app;
};