#include "Modules/ModuleScene.h"

#include <algorithm>
#include <chrono>
#include <cctype>
#include <filesystem>
#include <limits>
#include <memory>

#include <glm/glm.hpp>

#include "Importers/FBXLoader.h"
#include "Importers/MeshImporter.h"
#include "Importers/ModelImporter.h"
#include "Importers/TextureImporter.h"
#include "Core/Log.h"
#include "Core/Application.h"
#include "Core/Time.h"
#include "Modules/ModuleCamera.h"
#include "Modules/ModuleInput.h"
#include "Modules/ModuleResources.h"
#include "Resources/ResourceModel.h"
#include "Resources/ResourceTexture.h"
#include "Scene/MeshComponent.h"
#include "Scene/TextureComponent.h"
#include "Scene/Transform.h"
#include "Core/FileSystem.h"
#include "Scene/SceneSerializer.h"

namespace {
    bool HasExtension(const std::string& path, const std::string& extension)
    {
        std::string found = std::filesystem::path(path).extension().string();
        std::transform(found.begin(), found.end(), found.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        return found == extension;
    }

    bool IsTextureFile(const std::string& path)
    {
        return HasExtension(path, ".png") || HasExtension(path, ".dds")
            || HasExtension(path, ".tga") || HasExtension(path, ".jpg") || HasExtension(path, ".jpeg");
    }

    void AttachMesh(GameObject& target, FBXLoader::MeshData&& data, const ModelImporter::MeshRef& ref,
        ModuleResources& resources, const std::string& modelPath)
    {
        Mesh mesh(std::move(data.name), std::move(data.vertices), std::move(data.indices));
        if (!data.texturePath.empty())
            mesh.SetTexturePath(std::move(data.texturePath));
        mesh.SetSource(modelPath, ref.sourceIndex);

        TextureComponent& texture = target.AddComponent<TextureComponent>();
        if (const auto* resource = static_cast<const ResourceTexture*>(resources.RequestResource(ref.texture)))
            texture.SetTexture(resource->GetTexture());

        target.AddComponent<MeshComponent>(std::move(mesh));
    }

    GameObject& BuildFromModel(GameObject& parent, const ModelImporter::Node& node, ModuleResources& resources,
        const std::string& modelPath, const std::string& overrideName = {})
    {
        std::string objectName = !overrideName.empty()
            ? overrideName
            : (node.name.empty() ? "Node" : node.name);

        GameObject& gameObject = parent.AddChild(std::move(objectName));
        gameObject.SetStatic(true);
        Transform& transform = gameObject.GetTransform();
        transform.SetPosition(node.position);
        transform.SetRotation(node.rotation);
        transform.SetScale(node.scale);

        for (const ModelImporter::MeshRef& ref : node.meshes) {
            FBXLoader::MeshData data;
            if (!MeshImporter::Load(ModuleResources::LibraryPath(ref.mesh, Resource::Type::Mesh), data))
                continue;

            if (node.meshes.size() == 1) {
                AttachMesh(gameObject, std::move(data), ref, resources, modelPath);
            }
            else {
                GameObject& subObject = gameObject.AddChild(data.name.empty() ? "SubMesh" : data.name);
                subObject.SetStatic(true);
                AttachMesh(subObject, std::move(data), ref, resources, modelPath);
            }
        }

        for (const ModelImporter::Node& child : node.children)
            BuildFromModel(gameObject, child, resources, modelPath);

        return gameObject;
    }

    // Bounds en mundo de un GameObject y todos sus descendientes
    void ExpandBounds(const GameObject& gameObject, AABB& bounds)
    {
        if (const MeshComponent* meshComponent = gameObject.GetComponent<MeshComponent>())
            bounds.Expand(meshComponent->GetWorldBounds());
        for (const auto& child : gameObject.GetChildren())
            ExpandBounds(*child, bounds);
    }

    void PickMesh(GameObject& gameObject, const Ray& ray, GameObject*& closest, float& closestDistance)
    {
        const MeshComponent* meshComponent = gameObject.GetComponent<MeshComponent>();
        float boxDistance = 0.0f;
        if (meshComponent && meshComponent->IsActive()
            && ray.Intersects(meshComponent->GetWorldBounds(), boxDistance) && boxDistance < closestDistance) {
            const glm::mat4 toLocal = glm::inverse(gameObject.GetTransform().WorldMatrix());
            Ray localRay;
            localRay.origin = glm::vec3(toLocal * glm::vec4(ray.origin, 1.0f));
            localRay.direction = glm::vec3(toLocal * glm::vec4(ray.direction, 0.0f));

            const Mesh& mesh = meshComponent->GetMesh();
            const std::vector<Mesh::Vertex>& vertices = mesh.GetVertices();
            const std::vector<unsigned int>& indices = mesh.GetIndices();
            const auto position = [&vertices](unsigned int index) {
                const Mesh::Vertex& vertex = vertices[index];
                return glm::vec3(vertex.position[0], vertex.position[1], vertex.position[2]);
            };

            for (size_t i = 0; i + 2 < indices.size(); i += 3) {
                float distance = 0.0f;
                if (localRay.Intersects(position(indices[i]), position(indices[i + 1]), position(indices[i + 2]), distance)
                    && distance < closestDistance) {
                    closestDistance = distance;
                    closest = &gameObject;
                }
            }
        }
    }

    void PickDynamicRecursive(GameObject& gameObject, const Ray& ray, const std::unordered_set<const GameObject*>& inOctree,
        GameObject*& closest, float& closestDistance)
    {
        if (!gameObject.IsActive())
            return;

        if (inOctree.count(&gameObject) == 0)
            PickMesh(gameObject, ray, closest, closestDistance);

        for (const auto& child : gameObject.GetChildren())
            PickDynamicRecursive(*child, ray, inOctree, closest, closestDistance);
    }

    void CollectStaticMeshes(GameObject& gameObject, std::vector<std::pair<GameObject*, AABB>>& out)
    {
        if (const MeshComponent* meshComponent = gameObject.GetComponent<MeshComponent>(); meshComponent && gameObject.IsStatic())
            out.emplace_back(&gameObject, meshComponent->GetWorldBounds());

        for (const auto& child : gameObject.GetChildren())
            CollectStaticMeshes(*child, out);
    }

    void ApplyTextureRecursive(GameObject& gameObject, const std::shared_ptr<Texture>& texture)
    {
        if (TextureComponent* component = gameObject.GetComponent<TextureComponent>())
            component->SetTexture(texture);
        for (const auto& child : gameObject.GetChildren())
            ApplyTextureRecursive(*child, texture);
    }
}

bool ModuleScene::Init()
{
    FBXLoader::Init();
    TextureImporter::Init();

	const std::string defaultModel = "Assets/Resources/Street/Street environment_V01.fbx";
    if (FileSystem::Exists(defaultModel))
        LoadModel(defaultModel);
    else {
        LOG_WARNING("Default scene '%s' not found, falling back to BakerHouse.fbx", defaultModel.c_str());
        if (!LoadModel("Assets/Resources/BakerHouse.fbx"))
            LOG_WARNING("Default model not found, starting with an empty scene");
    }
    return true;
}

UpdateStatus ModuleScene::Update()
{
    for (const std::string& file : app.GetInput().GetDroppedFiles()) {
        if (HasExtension(file, ".fbx"))
            LoadModel(file);
        else if (IsTextureFile(file))
            ApplyTexture(file);
        else if (HasExtension(file, ".scene"))
            LoadScene(file);
        else
            LOG("Dropped file ignored (only .fbx, .scene and textures): %s", file.c_str());
    }

	// SAVE/LOAD TESTING
    /*
    if (app.GetInput().GetKey(SDL_SCANCODE_F5) == KeyState::Down) {
        SceneSerializer::SaveToFile("Assets/test_scene.json", *root);
    }
    if (app.GetInput().GetKey(SDL_SCANCODE_F6) == KeyState::Down) {
        std::unique_ptr<GameObject> loadedRoot;
        if (SceneSerializer::LoadFromFile("Assets/test_scene.json", loadedRoot)) {
            selected = nullptr;
            root = std::move(loadedRoot);
        }
    }
    */

	if (const float gameDt = Time::DeltaTime(); gameDt > 0.0f)
		root->Update(gameDt);

    return UpdateStatus::Continue;
}

void ModuleScene::CleanUp()
{
    // Hay que liberar los buffers y texturas antes de que ModuleWindow destruya el contexto GL.
    playModeSnapshot.clear();
	hasPlayModeSnapshot = false;
    selected = nullptr;
    root.reset();
    TextureImporter::CleanUp();
    FBXLoader::CleanUp();
}

bool ModuleScene::LoadModel(const std::string& path)
{
    const auto start = std::chrono::steady_clock::now();
    const std::string modelPath = FileSystem::NormalizePath(path);
    ModuleResources& resources = app.GetResources();

    UUID uid = resources.Find(modelPath);
    if (uid == kInvalidUUID)
        uid = resources.ImportFile(modelPath);

    const auto* model = static_cast<const ResourceModel*>(resources.RequestResource(uid));
    if (!model)
        return false;

    const auto loadStart = std::chrono::steady_clock::now();
	const std::string modelName = std::filesystem::u8path(path).stem().u8string();
    GameObject& modelObject = BuildFromModel(*root, model->GetRoot(), resources, modelPath, modelName);
    resources.ReleaseResource(uid);

    const auto ms = [](auto from) { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - from).count(); };
    LOG("Model '%s' loaded from own format in %.1f ms (total %.1f ms)", modelPath.c_str(), ms(loadStart), ms(start));
    octreeDirty = true;
	selected = &modelObject;

    AABB modelBounds;
    ExpandBounds(modelObject, modelBounds);
    if (modelBounds.IsValid())
        app.GetCamera().FocusOn(modelBounds);
    return true;
}

void ModuleScene::NewScene()
{
    if (!Time::IsStopped())
		Time::Stop();
	playModeSnapshot.clear();
	hasPlayModeSnapshot = false;

	selected = nullptr;
	root = std::make_unique<GameObject>("Root");
	currentScenePath.clear();
	LOG("New empty scene created");
}

bool ModuleScene::SaveScene(const std::string& path)
{
	const std::string targetPath = path.empty() ? currentScenePath : FileSystem::NormalizePath(path);
	if (targetPath.empty()) {
		LOG_WARNING("Cannot save scene: no file path specified");
		return false;
	}

	if (!SceneSerializer::SaveToFile(targetPath, *root))
		return false;

	currentScenePath = targetPath;
	return true;
}

bool ModuleScene::LoadScene(const std::string& path)
{
	const std::string normalizedPath = FileSystem::NormalizePath(path);
	std::unique_ptr<GameObject> loadedRoot;
	if (!SceneSerializer::LoadFromFile(normalizedPath, loadedRoot))
		return false;

    if (!Time::IsStopped())
		Time::Stop();
	playModeSnapshot.clear();
	hasPlayModeSnapshot = false;

	selected = nullptr;
	root = std::move(loadedRoot);
	currentScenePath = normalizedPath;

    AABB bounds;
    if (GetBounds(bounds))
		app.GetCamera().FocusOn(bounds);
    return true;
}

void ModuleScene::ApplyTexture(const std::string& path)
{
    std::shared_ptr<Texture> texture = TextureImporter::Load(path);
    if (!texture)
        return;

    ApplyTextureRecursive(selected ? *selected : *root, texture);
}

bool ModuleScene::GetBounds(AABB& out) const
{
    out = AABB{};
    ExpandBounds(selected ? *selected : *root, out);
    return out.IsValid();
}

GameObject* ModuleScene::Pick(const Ray& ray)
{
    GameObject* closest = nullptr;
    float closestDistance = std::numeric_limits<float>::max();

    std::vector<GameObject*> candidates;
    GetStaticOctree().CollectIntersections(ray, candidates);
    for (GameObject* candidate : candidates)
        if (candidate->IsActiveInHierarchy())
            PickMesh(*candidate, ray, closest, closestDistance);

    PickDynamicRecursive(*root, ray, octreeObjects, closest, closestDistance);

    pickRay = ray;
    pickDistance = closest ? closestDistance : app.GetCamera().GetFarPlane();
    hasPickRay = true;
    return closest;
}

const Octree& ModuleScene::GetStaticOctree()
{
    if (octreeDirty || octreeRoot != root.get())
        RebuildOctree();
    return octree;
}

void ModuleScene::RebuildOctree()
{
    std::vector<std::pair<GameObject*, AABB>> statics;
    CollectStaticMeshes(*root, statics);

    AABB bounds;
    for (const auto& [object, objectBounds] : statics)
        bounds.Expand(objectBounds);

    octree.Clear(bounds);
    octreeObjects.clear();
    for (const auto& [object, objectBounds] : statics)
        if (octree.Insert(object, objectBounds))
            octreeObjects.insert(object);

    octreeRoot = root.get();
    octreeDirty = false;
}

GameObject& ModuleScene::CreatePrimitive(Primitives::Type type)
{
    GameObject& gameObject = root->AddChild(Primitives::Name(type));
    gameObject.AddComponent<TextureComponent>();
    gameObject.AddComponent<MeshComponent>(Primitives::Create(type));
    selected = &gameObject;

    AABB bounds;
    if (GetBounds(bounds))
        app.GetCamera().FocusOn(bounds);
    return gameObject;
}

GameObject& ModuleScene::CreateEmpty(GameObject* parent, std::string name)
{
    GameObject& targetParent = parent ? *parent : *root;
    GameObject& created = targetParent.AddChild(std::move(name));
    selected = &created;
    return created;
}

bool ModuleScene::ReparentGameObject(GameObject& gameObject, GameObject& newParent)
{
    if (&gameObject == root.get())
        return false;
    octreeDirty = true;
    return gameObject.SetParent(newParent, true);
}

bool ModuleScene::DestroyGameObject(GameObject& gameObject)
{
    if (&gameObject == root.get() || !gameObject.GetParent()) {
        LOG_WARNING("Cannot destroy the root GameObject");
        return false;
    }

    if (selected && (selected == &gameObject || selected->IsDescendantOf(gameObject)))
        selected = nullptr;
    octreeDirty = true;

    return gameObject.GetParent()->RemoveChild(gameObject);
}

void ModuleScene::Play()
{
	if (Time::IsStopped())
    {
		playModeSnapshot = SceneSerializer::Serialize(*root);
		hasPlayModeSnapshot = true;
        Time::Play();
        LOG("Simulation started (scene snapshot saved)");
    }
	else if (Time::IsPaused())
	{
        if (hasPlayModeSnapshot)
        {
            std::unique_ptr<GameObject> restoredRoot;
            if (SceneSerializer::Deserialize(playModeSnapshot, restoredRoot))
            {
                selected = nullptr;
                root = std::move(restoredRoot);
            }
            else
            {
                LOG_WARNING("Failed to restore scene snapshot when restarting simulation");
            }
        }
        else
        {
            playModeSnapshot = SceneSerializer::Serialize(*root);
            hasPlayModeSnapshot = true;
        }
        
        Time::Stop();
        Time::Play();
        LOG("Simulation restarted from initial state");
	}
}

void ModuleScene::Pause()
{
    if (Time::IsPlaying())
    {
        Time::Pause();
        LOG("Simulation paused");
    }
    else if (Time::IsPaused())
    {
		Time::Resume();
		LOG("Simulation resumed");
    }
}

void ModuleScene::Stop()
{
    if (Time::IsStopped())
        return;

	Time::Stop();

    
    if (hasPlayModeSnapshot)
    {
		std::unique_ptr<GameObject> restoredRoot;
		if (SceneSerializer::Deserialize(playModeSnapshot, restoredRoot))
		{
            selected = nullptr;
			root = std::move(restoredRoot);
			LOG("Simulation stopped (initial scene state restored)");
		}
        else
        {
            LOG_WARNING("Failed to restore scene snapshot after stopping simulation");
        }
		playModeSnapshot.clear();
		hasPlayModeSnapshot = false;
	}
}

void ModuleScene::Step()
{
	if (Time::IsStopped())
	{
		playModeSnapshot = SceneSerializer::Serialize(*root);
		hasPlayModeSnapshot = true;
		LOG_WARNING("Simulation stepped from stopped state (scene snapshot saved)");
	}
	Time::Step();
}   
