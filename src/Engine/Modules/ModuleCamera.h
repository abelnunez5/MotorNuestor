#pragma once

#include <glm/glm.hpp>

#include "Core/Module.h"
#include "Math/AABB.h"
#include "Math/Ray.h"
#include "Scene/CameraComponent.h"
#include "Scene/GameObject.h"

class ModuleInput;

class ModuleCamera : public Module {
public:
    using Module::Module;

    bool Init() override;
    UpdateStatus Update() override;
    void CleanUp() override;

    glm::mat4 ViewMatrix() const;
    glm::mat4 ProjectionMatrix(float aspect);

    const CameraComponent& GetComponent() const { return component; }
    Ray ScreenRay(float ndcX, float ndcY) const;

    void SetViewportHovered(bool hovered) { viewportHovered = hovered; }

    void FocusOn(const AABB& bounds);

    // Settings
    float GetFovY() const { return component.GetFovY(); }
    void SetFovY(float degrees) { component.SetFovY(degrees); }
    float GetNearPlane() const { return component.GetNearPlane(); }
    void SetNearPlane(float distance) { component.SetNearPlane(distance); }
    float GetFarPlane() const { return component.GetFarPlane(); }
    void SetFarPlane(float distance) { component.SetFarPlane(distance); }
    float GetMoveSpeed() const { return moveSpeed; }
    void SetMoveSpeed(float unitsPerSecond) { moveSpeed = unitsPerSecond; }
    float GetLookSensitivity() const { return lookSensitivity; }
    void SetLookSensitivity(float degreesPerPixel) { lookSensitivity = degreesPerPixel; }

private:
    enum class Drag { None, Fly, Orbit };

    glm::vec3 Forward() const;
    glm::vec2 ConsumeMouseDelta(const ModuleInput& input);

    void BeginDrag(Drag mode);
    void EndDrag();
    void UpdateFly(const ModuleInput& input);
    void UpdateOrbit(const ModuleInput& input);
    void UpdateZoom(float wheel);
    void FocusOnSelection();
    void SyncTransform();

    glm::vec3 position{ 0.0f, 3.0f, 10.0f };
    float yaw = 0.0f;
    float pitch = -15.0f;
    float distance = 10.0f;   // distance from the camera to the orbit pivot
    glm::vec3 pivot{ 0.0f };  // only while orbiting

    GameObject cameraObject{ "Editor Camera" };
    CameraComponent& component = cameraObject.AddComponent<CameraComponent>();

    // Settings
    float moveSpeed = 5.0f;
    float lookSensitivity = 0.15f;

    // Interaction
    Drag drag = Drag::None;
    bool viewportHovered = false;
    int ignoreDeltaFrames = 0;
};