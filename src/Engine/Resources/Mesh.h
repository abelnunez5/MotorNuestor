#pragma once
#include <string>
#include <vector>
#include "Resources/Texture.h"

#include "Math/AABB.h"

class Mesh {
public:
    struct Vertex {
        float position[3];
        float normal[3];
        float uv[2];
    };

    Mesh(std::string name, std::vector<Vertex> vertices, std::vector<unsigned int> indices);
    ~Mesh();

    Mesh(const Mesh&) = delete;
    Mesh& operator=(const Mesh&) = delete;
    Mesh(Mesh&& other) noexcept;
    Mesh& operator=(Mesh&& other) noexcept;

    void Draw() const;

    const std::string& GetName() const { return name; }
    const std::vector<Vertex>& GetVertices() const { return vertices; }
    const std::vector<unsigned int>& GetIndices() const { return indices; }

	const AABB& GetBounds() const { return bounds; }

    void SetTexturePath(std::string path) { texturePath = std::move(path); }
    const std::string& GetTexturePath() const { return texturePath; }

    void SetSource(std::string path, int index = -1)
    {
		sourcePath = std::move(path);
		sourceIndex = index;
    }
	const std::string& GetSourcePath() const { return sourcePath; }
	int GetSourceIndex() const { return sourceIndex; }

private:
    void Upload();
    void Release();
	void ComputeBounds();

    std::string name;
    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;
    unsigned int vbo = 0;
    unsigned int ebo = 0;
	AABB bounds;
    std::string texturePath;
    std::string sourcePath;
	int sourceIndex = -1;
};