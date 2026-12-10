#include "PanelHierarchy.h"

#include <algorithm>

#include "Core/Application.h"
#include "Modules/ModuleScene.h"
#include "Scene/GameObject.h"

namespace {

    constexpr const char* kHierarchyDragPayload = "HIERARCHY_GAMEOBJECT";

}

void PanelHierarchy::DrawContent()
{
    ModuleScene& scene = app.GetScene();
    PendingActions actions;

    for (const auto& child : scene.GetRoot().GetChildren())
        DrawNode(scene, *child, actions);

    // Durante un drag de un hijo anidado, activamos una zona al final para soltarlo en Root
    if (const ImGuiPayload* activePayload = ImGui::GetDragDropPayload();
        activePayload && activePayload->IsDataType(kHierarchyDragPayload)) {
        GameObject* dragged = *static_cast<GameObject* const*>(activePayload->Data);
        if (dragged && dragged->GetParent() != &scene.GetRoot()) 
        {
            const ImVec2 avail = ImGui::GetContentRegionAvail();
            ImGui::InvisibleButton("##RootDropZone",
            ImVec2(std::max(avail.x, 1.0f), std::max(avail.y, 32.0f)));

            if (ImGui::BeginDragDropTarget()) 
            {
                if (ImGui::AcceptDragDropPayload(kHierarchyDragPayload)) 
                {
                    actions.reparentSource = dragged;
                    actions.reparentTarget = &scene.GetRoot();
                }
                ImGui::EndDragDropTarget();
            }
        }
    }

    if (ImGui::BeginPopupContextWindow("HierarchyEmptyContext", ImGuiPopupFlags_MouseButtonRight | ImGuiPopupFlags_NoOpenOverItems)) 
    {
        if (ImGui::MenuItem("Create Empty"))
            actions.createChildParent = &scene.GetRoot();
        ImGui::EndPopup();
    }

    // Clic izquierdo en espacio vacío = deseleccionar
    if (ImGui::IsWindowHovered() && ImGui::IsMouseClicked(ImGuiMouseButton_Left) && !ImGui::IsAnyItemHovered())
        scene.Select(nullptr);

    // Tecla Supr para borrar el GameObject seleccionado
    if (ImGui::IsWindowFocused() && ImGui::IsKeyPressed(ImGuiKey_Delete) && scene.GetSelected())
        actions.destroyTarget = scene.GetSelected();

    if (actions.reparentSource && actions.reparentTarget)
        scene.ReparentGameObject(*actions.reparentSource, *actions.reparentTarget);
    else if (actions.moveUpTarget && actions.moveUpTarget->GetParent())
        actions.moveUpTarget->GetParent()->MoveChildUp(*actions.moveUpTarget);
    else if (actions.moveDownTarget && actions.moveDownTarget->GetParent())
        actions.moveDownTarget->GetParent()->MoveChildDown(*actions.moveDownTarget);
    else if (actions.destroyTarget)
        scene.DestroyGameObject(*actions.destroyTarget);
    else if (actions.createChildParent)
        scene.CreateEmpty(actions.createChildParent);
}

void PanelHierarchy::DrawNode(ModuleScene& scene, GameObject& gameObject, PendingActions& actions)
{
    ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_OpenOnDoubleClick
        | ImGuiTreeNodeFlags_SpanAvailWidth | ImGuiTreeNodeFlags_DefaultOpen;
    if (gameObject.GetChildren().empty())
        flags |= ImGuiTreeNodeFlags_Leaf;
    if (scene.GetSelected() == &gameObject)
        flags |= ImGuiTreeNodeFlags_Selected;

    const bool inactive = !gameObject.IsActiveInHierarchy();
    if (inactive)
        ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));

    const bool open = ImGui::TreeNodeEx(&gameObject, flags, "%s", gameObject.GetName().c_str());

    if (inactive)
        ImGui::PopStyleColor();

    if (ImGui::IsItemClicked(ImGuiMouseButton_Left) && !ImGui::IsItemToggledOpen())
        scene.Select(&gameObject);

    if (ImGui::BeginDragDropSource()) 
    {
        GameObject* payloadPtr = &gameObject;
        ImGui::SetDragDropPayload(kHierarchyDragPayload, &payloadPtr, sizeof(GameObject*));
        ImGui::TextUnformatted(gameObject.GetName().c_str());
        ImGui::EndDragDropSource();
    }

    // Destino de Drag & Drop (solo si el destino es válido para el nodo arrastrado)
    if (const ImGuiPayload* activePayload = ImGui::GetDragDropPayload();
        activePayload && activePayload->IsDataType(kHierarchyDragPayload)) {
        GameObject* dragged = *static_cast<GameObject* const*>(activePayload->Data);
        if (dragged && dragged != &gameObject && dragged->GetParent() != &gameObject && !gameObject.IsDescendantOf(*dragged)) 
        {
            if (ImGui::BeginDragDropTarget()) 
            {
                if (ImGui::AcceptDragDropPayload(kHierarchyDragPayload)) 
                {
                    actions.reparentSource = dragged;
                    actions.reparentTarget = &gameObject;
                }
                ImGui::EndDragDropTarget();
            }
        }
    }

    if (ImGui::BeginPopupContextItem()) 
    {
        scene.Select(&gameObject);

        if (ImGui::MenuItem("Create Empty Child"))
            actions.createChildParent = &gameObject;

        if (GameObject* parent = gameObject.GetParent()) 
        {
            const auto& siblings = parent->GetChildren();
            const bool canMoveUp = siblings.size() > 1 && siblings.front().get() != &gameObject;
            const bool canMoveDown = siblings.size() > 1 && siblings.back().get() != &gameObject;

            ImGui::Separator();

            if (ImGui::MenuItem("Move Up", nullptr, false, canMoveUp))
                actions.moveUpTarget = &gameObject;
            if (ImGui::MenuItem("Move Down", nullptr, false, canMoveDown))
                actions.moveDownTarget = &gameObject;
        }

        if (gameObject.GetParent() != &scene.GetRoot()) 
        {
            if (ImGui::MenuItem("Move to Root")) 
            {
                actions.reparentSource = &gameObject;
                actions.reparentTarget = &scene.GetRoot();
            }
        }

        ImGui::Separator();

        if (ImGui::MenuItem("Delete"))
            actions.destroyTarget = &gameObject;

        ImGui::EndPopup();
    }

    if (open) {
        for (const auto& child : gameObject.GetChildren())
            DrawNode(scene, *child, actions);
        ImGui::TreePop();
    }
}