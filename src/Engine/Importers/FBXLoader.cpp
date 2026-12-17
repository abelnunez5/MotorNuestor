#include "Importers/FBXLoader.h"

#include <unordered_set>
#include <utility>

#include <glm/gtc/quaternion.hpp>

#include <assimp/cimport.h>
#include <assimp/scene.h>
#include <assimp/postprocess.h>

#include "Core/Log.h"

namespace {
    aiLogStream logStream;

    void AssimpLogCallback(const char* message, char* /*user*/)
    {
        std::string text = message;
        while (!text.empty() && (text.back() == '\n' || text.back() == '\r'))
            text.pop_back();
        LOG("Assimp: %s", text.c_str());
    }

	FBXLoader::MeshData ExtractMeshData(const aiScene& scene, const aiMesh& src)
	{
		FBXLoader::MeshData data;
		data.name = src.mName.C_Str();

		data.vertices.resize(src.mNumVertices);
		for (unsigned int v = 0; v < src.mNumVertices; ++v) {
			Mesh::Vertex& out = data.vertices[v];
			out.position[0] = src.mVertices[v].x;
			out.position[1] = src.mVertices[v].y;
			out.position[2] = src.mVertices[v].z;
			if (src.HasNormals()) {
				out.normal[0] = src.mNormals[v].x;
				out.normal[1] = src.mNormals[v].y;
				out.normal[2] = src.mNormals[v].z;
			}
			else {
				out.normal[0] = out.normal[1] = out.normal[2] = 0.0f;
			}
			if (src.HasTextureCoords(0)) {
				out.uv[0] = src.mTextureCoords[0][v].x;
				out.uv[1] = src.mTextureCoords[0][v].y;
			}
			else {
				out.uv[0] = out.uv[1] = 0.0f;
			}
		}
		data.indices.reserve(src.mNumFaces * 3);
		for (unsigned int f = 0; f < src.mNumFaces; ++f) {
			const aiFace& face = src.mFaces[f];
			if (face.mNumIndices != 3) {
				LOG_WARNING("Face with %u indices skipped in %s", face.mNumIndices, src.mName.C_Str());
				continue;
			}
			data.indices.insert(data.indices.end(), face.mIndices, face.mIndices + 3);
		}

		if (src.mMaterialIndex < scene.mNumMaterials) {
			aiString texturePath;
			if (scene.mMaterials[src.mMaterialIndex]->GetTexture(aiTextureType_DIFFUSE, 0, &texturePath) == AI_SUCCESS)
				data.texturePath = texturePath.C_Str();
		}

		return data;
	}

    FBXLoader::Node ProcessNode(const aiScene& scene, const aiNode& srcNode, const std::unordered_set<std::string>& skipped)
    {
        FBXLoader::Node outNode;
        outNode.name = srcNode.mName.C_Str();

        aiVector3D scaling;
        aiQuaternion rotation;
        aiVector3D translation;
        srcNode.mTransformation.Decompose(scaling, rotation, translation);

        outNode.position = glm::vec3(translation.x, translation.y, translation.z);
        const glm::quat q(rotation.w, rotation.x, rotation.y, rotation.z);
        outNode.rotation = glm::dot(q, q) > 1e-6f ? glm::normalize(q) : glm::quat(1.0f, 0.0f, 0.0f, 0.0f);
        outNode.scale = glm::vec3(scaling.x, scaling.y, scaling.z);

        outNode.meshes.reserve(srcNode.mNumMeshes);
        for (unsigned int i = 0; i < srcNode.mNumMeshes; ++i) {
            const unsigned int meshIndex = srcNode.mMeshes[i];
            if (meshIndex < scene.mNumMeshes) {
                FBXLoader::MeshData data = ExtractMeshData(scene, *scene.mMeshes[meshIndex]);
                data.sourceIndex = static_cast<int>(meshIndex);
                outNode.meshes.push_back(std::move(data));
            }
        }

        outNode.children.reserve(srcNode.mNumChildren);
        for (unsigned int i = 0; i < srcNode.mNumChildren; ++i)
            if (skipped.count(srcNode.mChildren[i]->mName.C_Str()) == 0)
                outNode.children.push_back(ProcessNode(scene, *srcNode.mChildren[i], skipped));

        return outNode;
    }
}

namespace FBXLoader {

    void Init()
    {
        logStream.callback = AssimpLogCallback;
        logStream.user = nullptr;
        aiAttachLogStream(&logStream);
    }

    void CleanUp() { aiDetachAllLogStreams(); }

    bool Load(const std::string& path, const MeshImportOptions& options, Node& outRoot)
    {
        const aiScene* scene = aiImportFile(path.c_str(), aiProcessPreset_TargetRealtime_MaxQuality);
        if (!scene || !scene->HasMeshes() || !scene->mRootNode)
        {
            LOG_ERROR("Error loading scene %s: %s", path.c_str(), aiGetErrorString());
            if (scene)
                aiReleaseImport(scene);
            return false;
        }

        std::unordered_set<std::string> skipped;
        if (options.ignoreCameras)
            for (unsigned int i = 0; i < scene->mNumCameras; ++i)
                skipped.insert(scene->mCameras[i]->mName.C_Str());
        if (options.ignoreLights)
            for (unsigned int i = 0; i < scene->mNumLights; ++i)
                skipped.insert(scene->mLights[i]->mName.C_Str());

        outRoot = ProcessNode(*scene, *scene->mRootNode, skipped);
        aiReleaseImport(scene);

        outRoot.scale *= options.globalScale;
        if (options.upAxis == MeshImportOptions::UpAxis::Z)
            outRoot.rotation = glm::angleAxis(glm::radians(-90.0f), glm::vec3(1.0f, 0.0f, 0.0f)) * outRoot.rotation;
        return true;
    }

    bool LoadMeshData(const std::string& path, std::vector<MeshData>& outMeshes)
    {
        outMeshes.clear();

        const aiScene* scene = aiImportFile(path.c_str(), aiProcessPreset_TargetRealtime_MaxQuality);
        if (!scene || !scene->HasMeshes()) 
        {
            LOG_ERROR("Error loading mesh data from %s: %s", path.c_str(), aiGetErrorString());
            if (scene)
                aiReleaseImport(scene);
            return false;
        }

        outMeshes.reserve(scene->mNumMeshes);
        for (unsigned int m = 0; m < scene->mNumMeshes; ++m)
            outMeshes.push_back(ExtractMeshData(*scene, *scene->mMeshes[m]));

        aiReleaseImport(scene);
        return true;
    }
}