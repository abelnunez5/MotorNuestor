#pragma once
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include "Scene/Component.h"

class Transform : public Component {
public:
    static constexpr Type StaticType = Type::Transform;
    explicit Transform(GameObject& owner) : Component(owner, StaticType) {}

    const glm::vec3& GetPosition() const { return position; }
    const glm::vec3& GetRotation() const { return rotationEuler; }   // Euler, en grados
    const glm::quat& GetRotationQuat() const { return rotationQuat; }
    const glm::vec3& GetScale() const { return scale; }

    void SetPosition(const glm::vec3& value) { position = value; }
    void SetRotation(const glm::vec3& eulerDegrees);
    void SetRotation(const glm::quat& quaternion);
    void SetScale(const glm::vec3& value) { scale = value; }

    void SetFromLocalMatrix(const glm::mat4& local);

    glm::mat4 LocalMatrix() const;
    glm::mat4 WorldMatrix() const;   // incluye a los padres

private:
    glm::vec3 position{ 0.0f };
    glm::vec3 rotationEuler{ 0.0f };
    glm::quat rotationQuat{ 1.0f, 0.0f, 0.0f, 0.0f };
    glm::vec3 scale{ 1.0f };
};

