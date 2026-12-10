#pragma once
#include "Panel.h"

class Application;
class GameObject;
class ModuleScene;

class PanelHierarchy : public Panel {
public:
    explicit PanelHierarchy(Application& app) : Panel("Hierarchy"), app(app) {}

protected:
    void DrawContent() override;

private:
    struct PendingActions {
        GameObject* reparentSource = nullptr;
        GameObject* reparentTarget = nullptr;
        GameObject* destroyTarget = nullptr;
        GameObject* createChildParent = nullptr;
		GameObject* moveUpTarget = nullptr;
		GameObject* moveDownTarget = nullptr;
    };

    void DrawNode(ModuleScene& scene, GameObject& gameObject, PendingActions& actions);

    Application& app;
};
