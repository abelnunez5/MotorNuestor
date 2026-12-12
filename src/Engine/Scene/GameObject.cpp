#include "Scene/GameObject.h"

#include <algorithm>
#include <cmath>
#include <iterator>

#include "Core/Log.h"
#include "Scene/Transform.h"

GameObject::GameObject(std::string name, GameObject* parent, UUID id)
    : uuid(id != kInvalidUUID ? id : UUIDGen::Generate()), name(std::move(name)), parent(parent)
{
    transform = &AddComponent<Transform>();
}

bool GameObject::IsActiveInHierarchy() const
{
	for (const GameObject* current = this; current != nullptr; current = current->parent) 
    {
		if (!current->active)
			return false;
	}
	return true;
}

void GameObject::Update(float dt)
{
	if (!active)
		return;

	for (const auto& component : components)
    {
        if (component->IsActive())
            component->Update(dt);
    }

	for (const auto& child : children)
		child->Update(dt);
}

GameObject& GameObject::AddChild(std::string childName, UUID id)
{
    children.push_back(std::make_unique<GameObject>(std::move(childName), this, id));
    return *children.back();
}

bool GameObject::IsDescendantOf(const GameObject& potentialAncestor) const
{
    for (const GameObject* current = parent; current != nullptr; current = current->parent) {
        if (current == &potentialAncestor)
            return true;
    }
    return false;
}

bool GameObject::SetParent(GameObject& newParent, bool keepWorldTransform)
{
    if (!parent || &newParent == this || &newParent == parent || newParent.IsDescendantOf(*this))
        return false;

    const glm::mat4 worldMatrix = transform->WorldMatrix();

    auto& siblings = parent->children;
    const auto it = std::find_if(siblings.begin(), siblings.end(),
        [this](const std::unique_ptr<GameObject>& entry) { return entry.get() == this; });
    if (it == siblings.end())
        return false;

    std::unique_ptr<GameObject> self = std::move(*it);
    siblings.erase(it);

    parent = &newParent;
    newParent.children.push_back(std::move(self));

    if (keepWorldTransform) {
        const glm::mat4 parentWorld = newParent.GetTransform().WorldMatrix();
        if (std::abs(glm::determinant(parentWorld)) > 1e-6f)
            transform->SetFromLocalMatrix(glm::inverse(parentWorld) * worldMatrix);
        else
            LOG_WARNING("Could not preserve world transform reparenting '%s' under singular parent '%s'",
                name.c_str(), newParent.GetName().c_str());
    }

    return true;
}

bool GameObject::RemoveChild(GameObject& child)
{
    const auto it = std::find_if(children.begin(), children.end(),
        [&child](const std::unique_ptr<GameObject>& entry) { return entry.get() == &child; });
    if (it == children.end())
        return false;

    children.erase(it);
    return true;
}

bool GameObject::MoveChildUp(GameObject& child)
{
	const auto it = std::find_if(children.begin(), children.end(),
		[&child](const std::unique_ptr<GameObject>& entry) { return entry.get() == &child; });
	if (it == children.end() || it == children.begin())
		return false;

	std::iter_swap(it, std::prev(it));
	return true;
}

bool GameObject::MoveChildDown(GameObject& child)
{
	const auto it = std::find_if(children.begin(), children.end(),
		[&child](const std::unique_ptr<GameObject>& entry) { return entry.get() == &child; });
	if (it == children.end() || std::next(it) == children.end())
		return false;

	std::iter_swap(it, std::next(it));
	return true;
}

bool GameObject::RemoveComponent(Component& component)
{
    if (component.GetType() == Component::Type::Transform) {
        LOG_WARNING("Cannot remove mandatory Transform component from '%s'", name.c_str());
        return false;
    }

    const auto it = std::find_if(components.begin(), components.end(),
        [&component](const std::unique_ptr<Component>& entry) { return entry.get() == &component; });
    if (it == components.end())
        return false;

    components.erase(it);
    return true;
}