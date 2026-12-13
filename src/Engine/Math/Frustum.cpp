#include "Math/Frustum.h"

Frustum::Frustum(const glm::mat4& viewProjection)
{
    const glm::mat4 m = glm::transpose(viewProjection);

    planes[0] = m[3] + m[0];
    planes[1] = m[3] - m[0];
    planes[2] = m[3] + m[1];
    planes[3] = m[3] - m[1];
    planes[4] = m[3] + m[2];
    planes[5] = m[3] - m[2];

    for (glm::vec4& plane : planes)
        plane /= glm::length(glm::vec3(plane));
}

bool Frustum::Intersects(const AABB& box) const
{
    if (!box.IsValid())
        return false;

    for (const glm::vec4& plane : planes) {
        const glm::vec3 positive(
            plane.x >= 0.0f ? box.max.x : box.min.x,
            plane.y >= 0.0f ? box.max.y : box.min.y,
            plane.z >= 0.0f ? box.max.z : box.min.z);

        if (glm::dot(glm::vec3(plane), positive) + plane.w < 0.0f)
            return false;
    }
    return true;
}
