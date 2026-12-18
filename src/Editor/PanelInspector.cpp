#include "PanelInspector.h"

#include <cstdint>
#include <cstdio>

#include <glm/glm.hpp>

#include "Core/Application.h"
#include "Core/FileSystem.h"
#include "Modules/ModuleResources.h"
#include "PanelAssets.h"
#include "Modules/ModuleScene.h"
#include "Scene/CameraComponent.h"
#include "Scene/Component.h"
#include "Scene/GameObject.h"
#include "Scene/MeshComponent.h"
#include "Scene/TextureComponent.h"
#include "Scene/Transform.h"

namespace {

    bool DrawDeleteComponentButton(const char* buttonId)
    {
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.65f, 0.18f, 0.18f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.80f, 0.25f, 0.25f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.55f, 0.12f, 0.12f, 1.0f));
        const bool clicked = ImGui::Button(buttonId);
        ImGui::PopStyleColor(3);
        return clicked;
    }

    constexpr const char* kResourcePayload = "RESOURCE_UID";

    UUID AcceptResourceDrop()
    {
        UUID uid = kInvalidUUID;
        if (ImGui::BeginDragDropTarget()) {
            if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload(kResourcePayload))
                uid = *static_cast<const UUID*>(payload->Data);
            ImGui::EndDragDropTarget();
        }
        return uid;
    }
}

void PanelInspector::DrawContent()
{
    GameObject* selected = app.GetScene().GetSelected();
    if (!selected) {
        const std::string& asset = PanelAssets::GetSelectedAsset();
        if (!asset.empty() && FileSystem::Exists(asset))
            DrawAssetSection(asset);
        else
            ImGui::TextDisabled("No object selected");
        return;
    }

    bool active = selected->IsActive();
    if (ImGui::Checkbox("##Active", &active))
        selected->SetActive(active);

    ImGui::SameLine();
    char nameBuffer[256];
    std::snprintf(nameBuffer, sizeof(nameBuffer), "%s", selected->GetName().c_str());
    ImGui::SetNextItemWidth(-1.0f);
    if (ImGui::InputText("##Name", nameBuffer, sizeof(nameBuffer)))
        selected->SetName(nameBuffer);

    bool isStatic = selected->IsStatic();
    if (ImGui::Checkbox("Static", &isStatic)) {
        selected->SetStatic(isStatic);
        app.GetScene().MarkOctreeDirty();
    }

    ImGui::SameLine();
    ImGui::TextDisabled("UUID: %llu", static_cast<unsigned long long>(selected->GetUUID()));
    ImGui::Separator();

    Component* pendingDelete = nullptr;

    DrawTransformSection(selected->GetTransform());

    if (MeshComponent* meshComponent = selected->GetComponent<MeshComponent>())
        DrawMeshSection(*meshComponent, pendingDelete);

    if (TextureComponent* textureComponent = selected->GetComponent<TextureComponent>())
        DrawTextureSection(*textureComponent, pendingDelete);

    if (CameraComponent* camera = selected->GetComponent<CameraComponent>())
        DrawCameraSection(*camera, pendingDelete);

    if (pendingDelete) {
        selected->RemoveComponent(*pendingDelete);
        app.GetScene().MarkOctreeDirty();
    }

    ImGui::Separator();
    if (ImGui::Button("Add Component", ImVec2(-1.0f, 0.0f)))
        ImGui::OpenPopup("AddComponentPopup");

    if (ImGui::BeginPopup("AddComponentPopup")) {
        const bool hasCamera = selected->GetComponent<CameraComponent>() != nullptr;
        if (ImGui::MenuItem("Camera", nullptr, false, !hasCamera))
            selected->AddComponent<CameraComponent>();
        ImGui::EndPopup();
    }
}

void PanelInspector::DrawTransformSection(Transform& transform)
{
    if (!ImGui::CollapsingHeader("Transform", ImGuiTreeNodeFlags_DefaultOpen))
        return;

    bool changed = false;

    glm::vec3 position = transform.GetPosition();
    if (ImGui::DragFloat3("Position", &position.x, 0.05f)) {
        transform.SetPosition(position);
        changed = true;
    }

    glm::vec3 rotation = transform.GetRotation();
    if (ImGui::DragFloat3("Rotation", &rotation.x, 0.5f)) {
        transform.SetRotation(rotation);
        changed = true;
    }

    glm::vec3 scale = transform.GetScale();
    if (ImGui::DragFloat3("Scale", &scale.x, 0.01f)) {
        transform.SetScale(scale);
        changed = true;
    }

    if (changed)
        app.GetScene().MarkOctreeDirty();
}

void PanelInspector::DrawMeshSection(MeshComponent& meshComponent, Component*& pendingDelete)
{
    if (!ImGui::CollapsingHeader("Mesh", ImGuiTreeNodeFlags_DefaultOpen))
        return;

	bool active = meshComponent.IsActive();
    if (ImGui::Checkbox("Active##Mesh", &active))
		meshComponent.SetActive(active);
	ImGui::SameLine();

    if (DrawDeleteComponentButton("Delete Component##Mesh")) {
        pendingDelete = &meshComponent;
        return;
    }

    ModuleResources& resources = app.GetResources();
    const Resource* current = resources.GetResource(meshComponent.GetResourceUID());
    const std::string preview = current ? current->GetName() : meshComponent.GetMesh().GetName();
    UUID chosen = kInvalidUUID;
    if (ImGui::BeginCombo("Mesh##Pick", preview.c_str())) {
        for (const auto& [uid, resource] : resources.GetResources()) {
            if (resource->GetType() != Resource::Type::Mesh)
                continue;
            const std::string label = resource->GetName() + "  (" + FileSystem::GetFileName(resource->GetAssetsFile()) + ")##" + std::to_string(uid);
            if (ImGui::Selectable(label.c_str(), uid == meshComponent.GetResourceUID()))
                chosen = uid;
        }
        ImGui::EndCombo();
    }
    if (const UUID dropped = AcceptResourceDrop(); dropped != kInvalidUUID)
        chosen = dropped;
    if (chosen != kInvalidUUID && meshComponent.SetMeshResource(resources, chosen))
        app.GetScene().MarkOctreeDirty();

    const Mesh& mesh = meshComponent.GetMesh();
    ImGui::Text("Name: %s", mesh.GetName().c_str());
    ImGui::Text("Vertices: %zu", mesh.GetVertices().size());
    ImGui::Text("Triangles: %zu", mesh.GetIndices().size() / 3);

    const AABB& bounds = mesh.GetBounds();
    if (bounds.IsValid()) {
        const glm::vec3 size = bounds.Size();
        ImGui::Text("Bounds: %.2f x %.2f x %.2f", size.x, size.y, size.z);
    }

    ImGui::Separator();

    bool vertexNormals = meshComponent.ShowVertexNormals();
    if (ImGui::Checkbox("Show vertex normals", &vertexNormals))
        meshComponent.SetShowVertexNormals(vertexNormals);

    bool faceNormals = meshComponent.ShowFaceNormals();
    if (ImGui::Checkbox("Show face normals", &faceNormals))
        meshComponent.SetShowFaceNormals(faceNormals);

    if (meshComponent.IsDrawingNormals()) {
        float length = meshComponent.GetNormalsLength();
        if (ImGui::DragFloat("Normals length", &length, 0.005f, 0.001f, 100.0f, "%.3f"))
            meshComponent.SetNormalsLength(length);
    }
}

void PanelInspector::DrawTextureSection(TextureComponent& component, Component*& pendingDelete)
{
    if (!ImGui::CollapsingHeader("Texture", ImGuiTreeNodeFlags_DefaultOpen))
        return;

    bool active = component.IsActive();
    if (ImGui::Checkbox("Active##Texture", &active))
        component.SetActive(active);
    ImGui::SameLine();

    if (DrawDeleteComponentButton("Delete Component##Texture")) {
        pendingDelete = &component;
        return;
    }

    ImGui::BeginDisabled(!active);

    ModuleResources& resources = app.GetResources();
    const Resource* current = resources.GetResource(component.GetResourceUID());
    const std::string preview = current ? current->GetName() : (component.GetTexture() ? component.GetTexture()->Path() : "None");
    UUID chosen = kInvalidUUID;
    if (ImGui::BeginCombo("Texture##Pick", preview.c_str())) {
        if (ImGui::Selectable("None", !component.GetTexture()))
            component.SetTexture(nullptr);
        for (const auto& [uid, resource] : resources.GetResources()) {
            if (resource->GetType() != Resource::Type::Texture)
                continue;
            const std::string label = resource->GetName() + "##" + std::to_string(uid);
            if (ImGui::Selectable(label.c_str(), uid == component.GetResourceUID()))
                chosen = uid;
        }
        ImGui::EndCombo();
    }
    if (const UUID dropped = AcceptResourceDrop(); dropped != kInvalidUUID)
        chosen = dropped;
    if (chosen != kInvalidUUID)
        component.SetTextureResource(resources, chosen);

    if (const std::shared_ptr<Texture>& texture = component.GetTexture()) {
        ImGui::TextWrapped("Path: %s", texture->Path().c_str());
        ImGui::Text("Size: %d x %d", texture->Width(), texture->Height());
        if (ImGui::Button("Clear Texture"))
            component.SetTexture(nullptr);
    }
    else {
        ImGui::TextDisabled("No texture assigned");
    }

    bool checker = component.IsShowingChecker();
    if (ImGui::Checkbox("Show checker texture", &checker))
        component.SetShowChecker(checker);

    if (const Texture* preview = component.GetActive()) {
        // uv invertidas: la textura se guardó con origen abajo-izquierda
        ImGui::Image(static_cast<ImTextureID>(static_cast<std::intptr_t>(preview->Id())),
            ImVec2(128.0f, 128.0f), ImVec2(0.0f, 1.0f), ImVec2(1.0f, 0.0f));
    }

	ImGui::EndDisabled();
}

void PanelInspector::DrawAssetSection(const std::string& assetsFile)
{
    ModuleResources& resources = app.GetResources();
    if (assetsFile != inspectedAsset) {
        inspectedAsset = assetsFile;
        ModuleResources::MetaData meta;
        ModuleResources::LoadMeta(assetsFile, meta);
        inspectedUid = meta.uid;
        const bool hasOptions = meta.options.is_object();
        textureOptions = hasOptions && meta.type == Resource::Type::Texture ? meta.options.get<TextureImportOptions>() : TextureImportOptions{};
        meshOptions = hasOptions && meta.type == Resource::Type::Model ? meta.options.get<MeshImportOptions>() : MeshImportOptions{};
    }

    ImGui::Text("%s", FileSystem::GetFileName(assetsFile).c_str());
    ImGui::TextDisabled("UID: %llu", static_cast<unsigned long long>(inspectedUid));

    unsigned int references = 0;
    size_t loaded = 0;
    size_t total = 0;
    for (const auto& [uid, resource] : resources.GetResources()) {
        if (resource->GetAssetsFile() != assetsFile)
            continue;
        ++total;
        references += resource->GetReferenceCount();
        loaded += resource->IsLoadedToMemory() ? 1 : 0;
    }
    ImGui::Text("References: %u   In memory: %zu / %zu", references, loaded, total);
    ImGui::Separator();

    nlohmann::json options;
    const Resource::Type type = ModuleResources::TypeFromExtension(assetsFile);
    if (type == Resource::Type::Texture) {
        ImGui::SeparatorText("Texture import options");
        const char* filters[] = { "Nearest", "Linear", "Mipmaps" };
        int filter = static_cast<int>(textureOptions.filter);
        if (ImGui::Combo("Filter", &filter, filters, IM_ARRAYSIZE(filters)))
            textureOptions.filter = static_cast<TextureImportOptions::Filter>(filter);
        const char* wraps[] = { "Repeat", "Mirrored repeat", "Clamp to edge" };
        int wrap = static_cast<int>(textureOptions.wrap);
        if (ImGui::Combo("Wrapping", &wrap, wraps, IM_ARRAYSIZE(wraps)))
            textureOptions.wrap = static_cast<TextureImportOptions::Wrap>(wrap);
        ImGui::Checkbox("Flip X", &textureOptions.flipX);
        ImGui::Checkbox("Flip Y", &textureOptions.flipY);
        options = textureOptions;
    }
    else if (type == Resource::Type::Model) {
        ImGui::SeparatorText("Model import options");
        ImGui::DragFloat("Global scale", &meshOptions.globalScale, 0.01f, 0.001f, 1000.0f, "%.3f");
        const char* axes[] = { "Y up", "Z up" };
        int axis = static_cast<int>(meshOptions.upAxis);
        if (ImGui::Combo("Up axis", &axis, axes, IM_ARRAYSIZE(axes)))
            meshOptions.upAxis = static_cast<MeshImportOptions::UpAxis>(axis);
        ImGui::Checkbox("Ignore cameras", &meshOptions.ignoreCameras);
        ImGui::Checkbox("Ignore lights", &meshOptions.ignoreLights);
        options = meshOptions;
    }
    else {
        ImGui::TextDisabled("This file has no import options");
        return;
    }

    if (ImGui::Button("Apply and reimport", ImVec2(-1.0f, 0.0f))) {
        resources.ReimportWithOptions(assetsFile, options);
        inspectedAsset.clear();
    }
    if (type == Resource::Type::Model)
        ImGui::TextDisabled("Scale and axis apply the next time the model is added to the scene.");
}

void PanelInspector::DrawCameraSection(CameraComponent& camera, Component*& pendingDelete)
{
    if (!ImGui::CollapsingHeader("Camera", ImGuiTreeNodeFlags_DefaultOpen))
        return;

    bool active = camera.IsActive();
    if (ImGui::Checkbox("Active##Camera", &active))
        camera.SetActive(active);
    ImGui::SameLine();

    if (DrawDeleteComponentButton("Delete Component##Camera")) {
        pendingDelete = &camera;
        return;
    }

    float fov = camera.GetFovY();
    if (ImGui::SliderFloat("Field of view", &fov, 10.0f, 150.0f, "%.1f"))
        camera.SetFovY(fov);

    float nearPlane = camera.GetNearPlane();
    float farPlane = camera.GetFarPlane();
    if (ImGui::DragFloat("Near plane", &nearPlane, 0.01f, 0.01f, farPlane - 0.01f, "%.2f"))
        camera.SetNearPlane(nearPlane);
    if (ImGui::DragFloat("Far plane", &farPlane, 1.0f, nearPlane + 0.01f, 10000.0f, "%.1f"))
        camera.SetFarPlane(farPlane);

    ImGui::Text("Aspect ratio: %.2f", camera.GetAspect());

    bool culling = camera.IsCullingCamera();
    if (ImGui::Checkbox("Culling camera", &culling))
        camera.SetCullingCamera(culling);
}
