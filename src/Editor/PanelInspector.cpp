#include "PanelInspector.h"

#include <cstdint>
#include <cstdio>

#include <glm/glm.hpp>

#include "Core/Application.h"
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
}

void PanelInspector::DrawContent()
{
    GameObject* selected = app.GetScene().GetSelected();
    if (!selected) {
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
