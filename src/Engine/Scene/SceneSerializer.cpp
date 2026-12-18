#include "Scene/SceneSerializer.h"

#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>

#include "Core/FileSystem.h"
#include "Core/Log.h"
#include "Core/UUID.h"
#include "Importers/FBXLoader.h"
#include "Importers/TextureImporter.h"
#include "Modules/ModuleResources.h"
#include "Resources/Primitives.h"
#include "Scene/CameraComponent.h"
#include "Scene/GameObject.h"
#include "Scene/MeshComponent.h"
#include "Scene/TextureComponent.h"
#include "Scene/Transform.h"

namespace {

	constexpr const char* kPrimitivePrefix = "primitive:";

	nlohmann::json Vec3ToJson(const glm::vec3& v)
	{
		return nlohmann::json::array({ v.x, v.y, v.z });
	}

	glm::vec3 JsonToVec3(const nlohmann::json& j, const glm::vec3 fallback)
	{
		if (!j.is_array() || j.size() != 3)
			return fallback;
		return glm::vec3(j[0].get<float>(), j[1].get<float>(), j[2].get<float>());
	}

	nlohmann::json QuatToJson(const glm::quat& q)
	{
		return nlohmann::json::array({ q.x, q.y, q.z, q.w });
	}

	glm::quat JsonToQuat(const nlohmann::json& j)
	{
		if (!j.is_array() || j.size() != 4)
			return glm::quat(1.0f, 0.0f, 0.0f, 0.0f);

		const float x = j[0].get<float>();
		const float y = j[1].get<float>();
		const float z = j[2].get<float>();
		const float w = j[3].get<float>();
		const glm::quat q(w, x, y, z);
		return glm::dot(q, q) > 1e-6f ? glm::normalize(q) : glm::quat(1.0f, 0.0f, 0.0f, 0.0f);
	}

	void SerializeNode(const GameObject& node, nlohmann::json& outArray)
	{
		const Transform& transform = node.GetTransform();

		nlohmann::json obj;
		obj["UID"] = node.GetUUID();
		obj["ParentUID"] = node.GetParent() ? node.GetParent()->GetUUID() : kInvalidUUID;
		obj["Name"] = node.GetName();
		obj["Active"] = node.IsActive();
		obj["Static"] = node.IsStatic();
		obj["Translation"] = Vec3ToJson(transform.GetPosition());
		obj["Rotation"] = QuatToJson(transform.GetRotationQuat());
		obj["Scale"] = Vec3ToJson(transform.GetScale());

		nlohmann::json components = nlohmann::json::array();

		if (const MeshComponent* meshComp = node.GetComponent<MeshComponent>())
		{
			const Mesh& mesh = meshComp->GetMesh();
			nlohmann::json comp;
			comp["Type"] = "Mesh";
			comp["Active"] = meshComp->IsActive();
			comp["SourcePath"] = mesh.GetSourcePath();
			comp["SourceIndex"] = mesh.GetSourceIndex();
			comp["MeshUID"] = meshComp->GetResourceUID();
			comp["ShowVertexNormals"] = meshComp->ShowVertexNormals();
			comp["ShowFaceNormals"] = meshComp->ShowFaceNormals();
			comp["NormalsLength"] = meshComp->GetNormalsLength();
			components.push_back(std::move(comp));
		}

		if (const TextureComponent* texComp = node.GetComponent<TextureComponent>()) {
			nlohmann::json comp;
			comp["Type"] = "Texture";
			comp["Active"] = texComp->IsActive();
			comp["Path"] = texComp->GetTexture() ? FileSystem::NormalizePath(texComp->GetTexture()->Path()) : "";
			comp["TextureUID"] = texComp->GetResourceUID();
			comp["ShowChecker"] = texComp->IsShowingChecker();
			components.push_back(std::move(comp));
		}

		if (const CameraComponent* camComp = node.GetComponent<CameraComponent>()) {
			nlohmann::json comp;
			comp["Type"] = "Camera";
			comp["Active"] = camComp->IsActive();
			comp["FovY"] = camComp->GetFovY();
			comp["NearPlane"] = camComp->GetNearPlane();
			comp["FarPlane"] = camComp->GetFarPlane();
			comp["CullingCamera"] = camComp->IsCullingCamera();
			components.push_back(std::move(comp));
		}

		obj["Components"] = std::move(components);
		outArray.push_back(std::move(obj));

		for (const auto& child : node.GetChildren())
			SerializeNode(*child, outArray);
	}

	using FbxCache = std::unordered_map<std::string, std::vector<FBXLoader::MeshData>>;

	MeshComponent* DeserializeMeshFromSource(GameObject& target, const nlohmann::json& comp, FbxCache& fbxCache)
	{
		const std::string sourcePath = comp.value("SourcePath", std::string{});
		const int sourceIndex = comp.value("SourceIndex", -1);
		if (sourcePath.empty())
			return nullptr;

		const std::string prefix(kPrimitivePrefix);
		MeshComponent* created = nullptr;

		if (sourcePath.rfind(prefix, 0) == 0) {
			// Primitive mesh
			const std::string primitiveName = sourcePath.substr(prefix.size());
			Primitives::Type type;
			if (!Primitives::TryFromName(primitiveName, type)) {
				LOG_WARNING("Unknown primitive '%s' in scene file", primitiveName.c_str());
				return nullptr;
			}
			created = &target.AddComponent<MeshComponent>(Primitives::Create(type));
		}
		else {
			// FBX mesh
			auto cacheIt = fbxCache.find(sourcePath);
			if (cacheIt == fbxCache.end()) {
				std::vector<FBXLoader::MeshData> loaded;
				FBXLoader::LoadMeshData(sourcePath, loaded);
				cacheIt = fbxCache.emplace(sourcePath, std::move(loaded)).first;
			}

			const auto& meshes = cacheIt->second;
			if (sourceIndex < 0 || static_cast<size_t>(sourceIndex) >= meshes.size()) {
				LOG_WARNING("Mesh index %d not found in '%s'", sourceIndex, sourcePath.c_str());
				return nullptr;
			}

			const FBXLoader::MeshData& src = meshes[static_cast<size_t>(sourceIndex)];
			Mesh mesh(src.name, src.vertices, src.indices);
			if (!src.texturePath.empty())
				mesh.SetTexturePath(src.texturePath);
			mesh.SetSource(sourcePath, sourceIndex);

			created = &target.AddComponent<MeshComponent>(std::move(mesh));
		}

		return created;
	}

	bool DeserializeMeshComponent(GameObject& target, const nlohmann::json& comp, FbxCache& fbxCache, ModuleResources* resources)
	{
		MeshComponent* created = nullptr;
		const UUID meshUid = comp.value("MeshUID", kInvalidUUID);
		if (resources && meshUid != kInvalidUUID && resources->GetResource(meshUid))
			created = &target.AddComponent<MeshComponent>(*resources, meshUid);
		else
			created = DeserializeMeshFromSource(target, comp, fbxCache);

		if (!created)
			return false;

		created->SetActive(comp.value("Active", true));
		created->SetShowVertexNormals(comp.value("ShowVertexNormals", false));
		created->SetShowFaceNormals(comp.value("ShowFaceNormals", false));
		if (comp.contains("NormalsLength"))
			created->SetNormalsLength(comp["NormalsLength"].get<float>());	

		return true;
	}

	void DeserializeTextureComponent(GameObject& target, const nlohmann::json& comp, ModuleResources* resources)
	{
		TextureComponent& created = target.AddComponent<TextureComponent>();
		created.SetActive(comp.value("Active", true));
		created.SetShowChecker(comp.value("ShowChecker", false));

		const UUID textureUid = comp.value("TextureUID", kInvalidUUID);
		if (resources && textureUid != kInvalidUUID && created.SetTextureResource(*resources, textureUid))
			return;

		const std::string path = comp.value("Path", std::string{});
		if (!path.empty())
		{
			if (std::shared_ptr<Texture> texture = TextureImporter::Load(path))
				created.SetTexture(std::move(texture));	
		}
	}

	void DeserializeCameraComponent(GameObject& target, const nlohmann::json& comp)
	{
		CameraComponent& created = target.AddComponent<CameraComponent>();
		created.SetActive(comp.value("Active", true));
		created.SetFovY(comp.value("FovY", created.GetFovY()));
		created.SetNearPlane(comp.value("NearPlane", created.GetNearPlane()));
		created.SetFarPlane(comp.value("FarPlane", created.GetFarPlane()));
		created.SetCullingCamera(comp.value("CullingCamera", false));
	}
}

nlohmann::json SceneSerializer::Serialize(const GameObject& root)
{
	nlohmann::json sceneJson;
	sceneJson["Version"] = 2;
	sceneJson["GameObjects"] = nlohmann::json::array();
	SerializeNode(root, sceneJson["GameObjects"]);
	return sceneJson;
}

bool SceneSerializer::Deserialize(const nlohmann::json& data, std::unique_ptr<GameObject>& outRoot, ModuleResources* resources)
{
	if (!data.is_object() || !data.contains("GameObjects") || !data["GameObjects"].is_array()) {
		LOG_ERROR("Invalid scene JSON: missing 'GameObjects' array");
		return false;
	}

	const nlohmann::json& objects = data["GameObjects"];
	if (objects.empty())
	{
		LOG_ERROR("Invalid scene JSON: 'GameObjects' array is empty");
		return false;
	}

	std::unique_ptr<GameObject> newRoot;
	std::unordered_map<UUID, GameObject*> byId;
	FbxCache fbxCache;

	for (const nlohmann::json& entry : objects)
	{
		const UUID uid = entry.value("UID", kInvalidUUID);
		const UUID parentUid = entry.value("ParentUID", kInvalidUUID);
		const std::string name = entry.value("Name", std::string("GameObject"));

		GameObject* current = nullptr;
		if (parentUid == kInvalidUUID && !newRoot)
		{
			newRoot = std::make_unique<GameObject>(name, nullptr, uid);
			current = newRoot.get();
		}
		else
		{
			if (!newRoot)
				newRoot = std::make_unique<GameObject>("Root");

			GameObject* parent = newRoot.get();
			if(auto it = byId.find(parentUid); it != byId.end())
				parent = it->second;
			else if (parentUid != kInvalidUUID)
				LOG_WARNING("Parent UUID %llu not found for '%s', attaching to Root",
					static_cast<unsigned long long>(parentUid), name.c_str());

			current = &parent->AddChild(name, uid);
		}

		byId[current->GetUUID()] = current;

		current->SetActive(entry.value("Active", true));
		current->SetStatic(entry.value("Static", false));

		Transform& transform = current->GetTransform();
		if (entry.contains("Translation"))
			transform.SetPosition(JsonToVec3(entry["Translation"], glm::vec3(0.0f)));
		if (entry.contains("Rotation"))
			transform.SetRotation(JsonToQuat(entry["Rotation"]));
		if (entry.contains("Scale"))
			transform.SetScale(JsonToVec3(entry["Scale"], glm::vec3(1.0f)));

		if (entry.contains("Components") && entry["Components"].is_array())
		{
			for (const nlohmann::json& comp : entry["Components"])
			{
				const std::string type = comp.value("Type", std::string{});
				if (type == "Mesh")
					DeserializeMeshComponent(*current, comp, fbxCache, resources);
				else if (type == "Texture")
					DeserializeTextureComponent(*current, comp, resources);
				else if (type == "Camera")
					DeserializeCameraComponent(*current, comp);
			}
		}
	}

	if (!newRoot)
		return false;

	outRoot = std::move(newRoot);
	return true;
}

bool SceneSerializer::SaveToFile(const std::string& path, const GameObject& root)
{
	const nlohmann::json sceneJson = Serialize(root);
	if (!FileSystem::WriteJson(path, sceneJson))
	{
		LOG_ERROR("Failed to save scene to '%s'", path.c_str());
		return false;
	}

	LOG("Scene saved to '%s'", path.c_str());
	return true;
}

bool SceneSerializer::LoadFromFile(const std::string& path, std::unique_ptr<GameObject>& outRoot, ModuleResources* resources)
{
	nlohmann::json sceneJson;
	if (!FileSystem::ReadJson(path, sceneJson))
	{
		LOG_ERROR("Failed to read scene file '%s'", path.c_str());
		return false;
	}

	if (!Deserialize(sceneJson, outRoot, resources))
		return false;

	LOG("Scene loaded from '%s'", path.c_str());
	return true;
}
