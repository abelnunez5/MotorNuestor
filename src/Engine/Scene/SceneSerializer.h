#pragma once

#include <memory>
#include <string>

#include <nlohmann/json.hpp>

class GameObject;

namespace SceneSerializer {

	nlohmann::json Serialize(const GameObject& root);
	bool Deserialize(const nlohmann::json& data, std::unique_ptr<GameObject>& outRoot);

	bool SaveToFile(const std::string& path, const GameObject& root);
	bool LoadFromFile(const std::string& path, std::unique_ptr<GameObject>& outRoot);
}

