#pragma once
#include <glm/glm.hpp>
#include "Math/AABB.h"

namespace DebugDraw {

    void Line(const glm::vec3& from, const glm::vec3& to, const glm::vec3& color);
    void Box(const AABB& box, const glm::vec3& color);
    void Frustum(const glm::mat4& viewProjection, const glm::vec3& color);
}
