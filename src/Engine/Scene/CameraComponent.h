#pragma once
#include <glm/glm.hpp>
#include "Scene/Component.h"

class CameraComponent : public Component {
public:
    static constexpr Type StaticType = Type::Camera;
    explicit CameraComponent(GameObject& owner) : Component(owner, StaticType) {}

    float GetFovY() const { return fovY; }
    void SetFovY(float degrees) { fovY = degrees; }
    float GetNearPlane() const { return nearPlane; }
    void SetNearPlane(float distance) { nearPlane = distance; }
    float GetFarPlane() const { return farPlane; }
    void SetFarPlane(float distance) { farPlane = distance; }
    float GetAspect() const { return aspect; }
    void SetAspect(float ratio) { aspect = ratio; }
    bool IsCullingCamera() const { return cullingCamera; }
    void SetCullingCamera(bool enabled) { cullingCamera = enabled; }

    glm::vec3 GetPosition() const;
    glm::vec3 GetForward() const;
    glm::vec3 GetUp() const;

    glm::mat4 ViewMatrix() const;
    glm::mat4 ProjectionMatrix() const;
    glm::mat4 ViewProjectionMatrix() const { return ProjectionMatrix() * ViewMatrix(); }

private:
    float fovY = 60.0f;
    float nearPlane = 0.1f;
    float farPlane = 1000.0f;
    float aspect = 16.0f / 9.0f;
    bool cullingCamera = false;
};
