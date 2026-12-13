#pragma once
#include <array>
#include <memory>
#include <vector>

#include "Math/AABB.h"
#include "Math/Frustum.h"
#include "Math/Ray.h"

class GameObject;

class Octree {
public:
    static constexpr size_t kMaxObjectsPerNode = 8;
    static constexpr int kMaxDepth = 6;

    struct Entry {
        GameObject* object = nullptr;
        AABB bounds;
    };

    explicit Octree(const AABB& bounds = AABB{}) { Clear(bounds); }

    void Clear(const AABB& bounds);
    bool Insert(GameObject* object, const AABB& bounds);
    bool Remove(const GameObject* object);

    const AABB& GetBounds() const { return root->bounds; }
    void CollectNodeBounds(std::vector<AABB>& out) const;

    void CollectIntersections(const Frustum& frustum, std::vector<GameObject*>& out) const;
    void CollectIntersections(const Ray& ray, std::vector<GameObject*>& out) const;

private:
    struct Node {
        AABB bounds;
        int depth = 0;
        std::vector<Entry> entries;
        std::array<std::unique_ptr<Node>, 8> children;

        bool IsLeaf() const { return children[0] == nullptr; }
    };

    static bool Contains(const AABB& outer, const AABB& inner);
    static void Insert(Node& node, const Entry& entry);
    static void Subdivide(Node& node);
    static bool Remove(Node& node, const GameObject* object);
    static void CollectNodeBounds(const Node& node, std::vector<AABB>& out);
    static void CollectIntersections(const Node& node, const Frustum& frustum, std::vector<GameObject*>& out);
    static void CollectIntersections(const Node& node, const Ray& ray, std::vector<GameObject*>& out);

    std::unique_ptr<Node> root;
};
