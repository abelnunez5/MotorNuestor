#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

namespace FileSystem {

	bool Init();

	// Files/Folders management
	bool Exists(const std::string& path);
	bool IsDirectory(const std::string& path);
	bool CreateDirectories(const std::string& path);
	bool RemoveFile(const std::string& path);
	bool RemoveAll(const std::string& path);
	bool Rename(const std::string& oldPath, const std::string& newPath);
	uint64_t GetLastWriteTime(const std::string& path);
	std::vector<std::string> ListFiles(const std::string& directory, bool recursive = false);

	// Paths
	std::string NormalizePath(const std::string& path);
	std::string GetExtension(const std::string& path);   // en minúsculas, ej: ".fbx"
	std::string GetFileName(const std::string& path);
	std::string GetStem(const std::string& path);
	std::string GetParentPath(const std::string& path);

	// Read and write binary files
	bool ReadBinary(const std::string& path, std::vector<uint8_t>& outData);
	bool WriteBinary(const std::string& path, const void* data, size_t size);
	bool WriteBinary(const std::string& path, const std::vector<uint8_t>& data);

	// Read and write text and JSON files
	bool ReadText(const std::string& path, std::string& outText);
	bool WriteText(const std::string& path, const std::string& text);
	bool ReadJson(const std::string& path, nlohmann::json& outJson);
	bool WriteJson(const std::string& path, const nlohmann::json& json, int indent = 4);

}

