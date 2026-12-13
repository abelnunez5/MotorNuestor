#pragma once
#include <glm/glm.hpp>
#include "Math/AABB.h"

struct Ray {
    glm::vec3 origin{ 0.0f };
    glm::vec3 direction{ 0.0f, 0.0f, -1.0f };

    glm::vec3 PointAt(float distance) const { return origin + direction * distance; }

    bool Intersects(const AABB& box, float& outDistance) const;
    bool Intersects(const glm::vec3& a, const glm::vec3& b, const glm::vec3& c, float& outDistance) const;
};
