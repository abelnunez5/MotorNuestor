#include "Scene/CameraComponent.h"

#include <glm/gtc/matrix_transform.hpp>

#include "Scene/GameObject.h"
#include "Scene/Transform.h"

glm::vec3 CameraComponent::GetPosition() const
{
    return glm::vec3(GetOwner().GetTransform().WorldMatrix()[3]);
}

glm::vec3 CameraComponent::GetForward() const
{
    return -glm::normalize(glm::vec3(GetOwner().GetTransform().WorldMatrix()[2]));
}

glm::vec3 CameraComponent::GetUp() const
{
    return glm::normalize(glm::vec3(GetOwner().GetTransform().WorldMatrix()[1]));
}

glm::mat4 CameraComponent::ViewMatrix() const
{
    const glm::vec3 eye = GetPosition();
    return glm::lookAt(eye, eye + GetForward(), GetUp());
}

glm::mat4 CameraComponent::ProjectionMatrix() const
{
    return glm::perspective(glm::radians(fovY), aspect, nearPlane, farPlane);
}
