#include "Math/Ray.h"

#include <algorithm>
#include <cmath>
#include <limits>

bool Ray::Intersects(const AABB& box, float& outDistance) const
{
    if (!box.IsValid())
        return false;

    float tMin = 0.0f;
    float tMax = std::numeric_limits<float>::max();

    for (int axis = 0; axis < 3; ++axis) {
        if (std::abs(direction[axis]) < 1e-8f) {
            if (origin[axis] < box.min[axis] || origin[axis] > box.max[axis])
                return false;
            continue;
        }

        const float inverse = 1.0f / direction[axis];
        float t1 = (box.min[axis] - origin[axis]) * inverse;
        float t2 = (box.max[axis] - origin[axis]) * inverse;
        if (t1 > t2)
            std::swap(t1, t2);

        tMin = std::max(tMin, t1);
        tMax = std::min(tMax, t2);
        if (tMin > tMax)
            return false;
    }

    outDistance = tMin;
    return true;
}

bool Ray::Intersects(const glm::vec3& a, const glm::vec3& b, const glm::vec3& c, float& outDistance) const
{
    constexpr float kEpsilon = 1e-7f;

    const glm::vec3 edge1 = b - a;
    const glm::vec3 edge2 = c - a;
    const glm::vec3 p = glm::cross(direction, edge2);
    const float determinant = glm::dot(edge1, p);
    if (std::abs(determinant) < kEpsilon)
        return false;

    const float inverse = 1.0f / determinant;
    const glm::vec3 s = origin - a;
    const float u = glm::dot(s, p) * inverse;
    if (u < 0.0f || u > 1.0f)
        return false;

    const glm::vec3 q = glm::cross(s, edge1);
    const float v = glm::dot(direction, q) * inverse;
    if (v < 0.0f || u + v > 1.0f)
        return false;

    const float t = glm::dot(edge2, q) * inverse;
    if (t < 0.0f)
        return false;

    outDistance = t;
    return true;
}
