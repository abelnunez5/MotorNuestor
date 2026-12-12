#pragma once

class GameObject;

class Component {
public:
    enum class Type { Transform, Mesh, Texture, Camera };

    virtual ~Component() = default;
    Component(const Component&) = delete;
    Component& operator=(const Component&) = delete;

    Type GetType() const { return type; }
    GameObject& GetOwner() const { return owner; }

	bool IsActive() const { return active; }
	void SetActive(bool enabled) { active = enabled; }

    virtual void Update(float /*dt*/) {};

protected:
    Component(GameObject& owner, Type type) : owner(owner), type(type) {}

private:
    GameObject& owner;
    Type type;
	bool active = true;
};