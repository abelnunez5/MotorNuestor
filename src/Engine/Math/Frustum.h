#pragma once
#include <array>
#include <glm/glm.hpp>
#include "Math/AABB.h"

class Frustum {
public:
    Frustum() = default;
    explicit Frustum(const glm::mat4& viewProjection);

    bool Intersects(const AABB& box) const;

private:
    std::array<glm::vec4, 6> planes{};
};
