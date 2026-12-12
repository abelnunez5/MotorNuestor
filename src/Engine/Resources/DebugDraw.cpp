#include <glad/glad.h>
#include "Resources/DebugDraw.h"

void DebugDraw::Line(const glm::vec3& from, const glm::vec3& to, const glm::vec3& color)
{
    glColor3f(color.r, color.g, color.b);
    glBegin(GL_LINES);
    glVertex3f(from.x, from.y, from.z);
    glVertex3f(to.x, to.y, to.z);
    glEnd();
}

void DebugDraw::Box(const AABB& box, const glm::vec3& color)
{
    if (!box.IsValid())
        return;

    glm::vec3 corners[8];
    for (int i = 0; i < 8; ++i)
        corners[i] = glm::vec3((i & 1) ? box.max.x : box.min.x, (i & 2) ? box.max.y : box.min.y, (i & 4) ? box.max.z : box.min.z);

    static constexpr int kEdges[12][2] = {
        { 0, 1 }, { 2, 3 }, { 4, 5 }, { 6, 7 },
        { 0, 2 }, { 1, 3 }, { 4, 6 }, { 5, 7 },
        { 0, 4 }, { 1, 5 }, { 2, 6 }, { 3, 7 }
    };

    glColor3f(color.r, color.g, color.b);
    glBegin(GL_LINES);
    for (const auto& edge : kEdges) {
        glVertex3f(corners[edge[0]].x, corners[edge[0]].y, corners[edge[0]].z);
        glVertex3f(corners[edge[1]].x, corners[edge[1]].y, corners[edge[1]].z);
    }
    glEnd();
}
