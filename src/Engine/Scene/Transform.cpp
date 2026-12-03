#include "Scene/Transform.h"

#include <cmath>

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>

#include "Scene/GameObject.h"

void Transform::SetFromLocalMatrix(const glm::mat4& local)
{
    constexpr float kEpsilon = 1e-6f;

    position = glm::vec3(local[3]);

    const glm::vec3 col0(local[0]);
    const glm::vec3 col1(local[1]);
    const glm::vec3 col2(local[2]);

    scale.x = glm::length(col0);
    scale.y = glm::length(col1);
    scale.z = glm::length(col2);

    if (glm::determinant(glm::mat3(col0, col1, col2)) < 0.0f)
        scale.x = -scale.x;

    glm::mat3 rotationMatrix(1.0f);
    if (std::abs(scale.x) > kEpsilon) rotationMatrix[0] = col0 / scale.x;
    if (std::abs(scale.y) > kEpsilon) rotationMatrix[1] = col1 / scale.y;
    if (std::abs(scale.z) > kEpsilon) rotationMatrix[2] = col2 / scale.z;

    const glm::quat q = glm::normalize(glm::quat_cast(rotationMatrix));
    rotation = glm::degrees(glm::eulerAngles(q));
}

glm::mat4 Transform::LocalMatrix() const
{
    const glm::mat4 translation = glm::translate(glm::mat4(1.0f), position);
    const glm::mat4 rotationMatrix = glm::mat4_cast(glm::quat(glm::radians(rotation)));
    const glm::mat4 scaling = glm::scale(glm::mat4(1.0f), scale);
    return translation * rotationMatrix * scaling;
}

glm::mat4 Transform::WorldMatrix() const
{
    const GameObject* parent = GetOwner().GetParent();
    return parent ? parent->GetTransform().WorldMatrix() * LocalMatrix() : LocalMatrix();
}