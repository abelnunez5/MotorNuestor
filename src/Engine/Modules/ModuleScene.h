#pragma once
#include <memory>
#include <string>
#include <unordered_set>

#include <nlohmann/json.hpp>

#include "Core/Module.h"
#include "Math/AABB.h"
#include "Math/Octree.h"
#include "Math/Ray.h"
#include "Resources/Primitives.h"
#include "Scene/GameObject.h"

class ModuleScene : public Module {
public:
    using Module::Module;

    bool Init() override;
    UpdateStatus Update() override;
    void CleanUp() override;

    bool LoadModel(const std::string& path);

    void NewScene();
	bool SaveScene(const std::string& path = {});
	bool LoadScene(const std::string& path);
	const std::string& GetCurrentScenePath() const { return currentScenePath; }

	void Play();
	void Pause();
	void Stop();
	void Step();

    GameObject& CreatePrimitive(Primitives::Type type);
    GameObject& CreateEmpty(GameObject* parent = nullptr, std::string name = "GameObject");

    bool ReparentGameObject(GameObject& gameObject, GameObject& newParent);
    bool DestroyGameObject(GameObject& gameObject);

    GameObject& GetRoot() { return *root; }
    const GameObject& GetRoot() const { return *root; }

    GameObject* GetSelected() const { return selected; }   // nullptr = ninguno
    void Select(GameObject* gameObject) { selected = gameObject; }

    // Aplica la textura al seleccionado (y sus hijos), o a toda la escena si no hay selección
    void ApplyTexture(const std::string& path);

    // Bounds en mundo del GameObject seleccionado, o de toda la escena si no hay selección (lo usa la cámara)
    bool GetBounds(AABB& out) const;

    GameObject* Pick(const Ray& ray);
    bool HasPickRay() const { return hasPickRay; }
    const Ray& GetPickRay() const { return pickRay; }
    float GetPickDistance() const { return pickDistance; }

    const Octree& GetStaticOctree();
    bool IsInOctree(const GameObject& gameObject) const { return octreeObjects.count(&gameObject) > 0; }
    void MarkOctreeDirty() { octreeDirty = true; }

private:
    // Se crea aquí y no en Init() para que GetRoot() sea siempre válido
    std::unique_ptr<GameObject> root = std::make_unique<GameObject>("Root");
    GameObject* selected = nullptr;
    std::string currentScenePath;

    Ray pickRay;
    float pickDistance = 0.0f;
    bool hasPickRay = false;

    void RebuildOctree();

    Octree octree;
    std::unordered_set<const GameObject*> octreeObjects;
    const GameObject* octreeRoot = nullptr;
    bool octreeDirty = true;

	nlohmann::json playModeSnapshot;
	bool hasPlayModeSnapshot = false;
};