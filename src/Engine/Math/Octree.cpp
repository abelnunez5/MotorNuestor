#include "Math/Octree.h"

#include <algorithm>
#include <utility>

void Octree::Clear(const AABB& bounds)
{
    root = std::make_unique<Node>();
    root->bounds = bounds;
}

bool Octree::Insert(GameObject* object, const AABB& bounds)
{
    if (!object || !bounds.IsValid() || !Contains(root->bounds, bounds))
        return false;

    Insert(*root, Entry{ object, bounds });
    return true;
}

bool Octree::Remove(const GameObject* object)
{
    return Remove(*root, object);
}

void Octree::CollectNodeBounds(std::vector<AABB>& out) const
{
    CollectNodeBounds(*root, out);
}

void Octree::CollectIntersections(const Frustum& frustum, std::vector<GameObject*>& out) const
{
    CollectIntersections(*root, frustum, out);
}

void Octree::CollectIntersections(const Ray& ray, std::vector<GameObject*>& out) const
{
    CollectIntersections(*root, ray, out);
}

bool Octree::Contains(const AABB& outer, const AABB& inner)
{
    return glm::all(glm::lessThanEqual(outer.min, inner.min)) && glm::all(glm::greaterThanEqual(outer.max, inner.max));
}

void Octree::Insert(Node& node, const Entry& entry)
{
    if (!node.IsLeaf()) {
        for (const auto& child : node.children) {
            if (Contains(child->bounds, entry.bounds)) {
                Insert(*child, entry);
                return;
            }
        }
        node.entries.push_back(entry);
        return;
    }

    node.entries.push_back(entry);
    if (node.entries.size() > kMaxObjectsPerNode && node.depth < kMaxDepth)
        Subdivide(node);
}

void Octree::Subdivide(Node& node)
{
    const glm::vec3 center = node.bounds.Center();
    for (int i = 0; i < 8; ++i) {
        auto child = std::make_unique<Node>();
        child->depth = node.depth + 1;
        child->bounds.min = glm::vec3((i & 1) ? center.x : node.bounds.min.x, (i & 2) ? center.y : node.bounds.min.y, (i & 4) ? center.z : node.bounds.min.z);
        child->bounds.max = glm::vec3((i & 1) ? node.bounds.max.x : center.x, (i & 2) ? node.bounds.max.y : center.y, (i & 4) ? node.bounds.max.z : center.z);
        node.children[i] = std::move(child);
    }

    std::vector<Entry> entries = std::move(node.entries);
    node.entries.clear();
    for (const Entry& entry : entries)
        Insert(node, entry);
}

bool Octree::Remove(Node& node, const GameObject* object)
{
    const auto it = std::find_if(node.entries.begin(), node.entries.end(), [object](const Entry& entry) { return entry.object == object; });
    if (it != node.entries.end()) {
        node.entries.erase(it);
        return true;
    }

    if (!node.IsLeaf())
        for (const auto& child : node.children)
            if (Remove(*child, object))
                return true;
    return false;
}

void Octree::CollectNodeBounds(const Node& node, std::vector<AABB>& out)
{
    out.push_back(node.bounds);
    if (!node.IsLeaf())
        for (const auto& child : node.children)
            CollectNodeBounds(*child, out);
}

void Octree::CollectIntersections(const Node& node, const Frustum& frustum, std::vector<GameObject*>& out)
{
    if (!frustum.Intersects(node.bounds))
        return;

    for (const Entry& entry : node.entries)
        if (frustum.Intersects(entry.bounds))
            out.push_back(entry.object);

    if (!node.IsLeaf())
        for (const auto& child : node.children)
            CollectIntersections(*child, frustum, out);
}

void Octree::CollectIntersections(const Node& node, const Ray& ray, std::vector<GameObject*>& out)
{
    float distance = 0.0f;
    if (!ray.Intersects(node.bounds, distance))
        return;

    for (const Entry& entry : node.entries)
        if (ray.Intersects(entry.bounds, distance))
            out.push_back(entry.object);

    if (!node.IsLeaf())
        for (const auto& child : node.children)
            CollectIntersections(*child, ray, out);
}
