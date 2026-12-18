#include "PanelAssets.h"

#include <algorithm>
#include <filesystem>
#include <vector>

#include "Core/Application.h"
#include "Core/FileSystem.h"
#include "Modules/ModuleResources.h"
#include "Modules/ModuleScene.h"

namespace {
    constexpr const char* kResourcePayload = "RESOURCE_UID";
}

namespace {

    std::vector<std::string> ListFolders(const std::string& folder)
    {
        std::vector<std::string> folders;
        std::error_code ec;
        for (const auto& entry : std::filesystem::directory_iterator(std::filesystem::u8path(folder), ec))
            if (entry.is_directory(ec))
                folders.push_back(entry.path().generic_u8string());
        std::sort(folders.begin(), folders.end());
        return folders;
    }

    const char* TypeName(const std::string& file)
    {
        switch (ModuleResources::TypeFromExtension(file)) {
        case Resource::Type::Model: return "Model";
        case Resource::Type::Texture: return "Texture";
        default: return FileSystem::GetExtension(file) == ".scene" ? "Scene" : "File";
        }
    }
}

void PanelAssets::DrawContent()
{
    if (!FileSystem::IsDirectory(currentFolder))
        currentFolder = "Assets";
    app.GetResources().SetImportFolder(currentFolder);

    ImGui::BeginChild("AssetsFolders", ImVec2(180.0f, 0.0f), ImGuiChildFlags_Borders | ImGuiChildFlags_ResizeX);
    DrawFolderTree("Assets");
    ImGui::EndChild();

    ImGui::SameLine();
    ImGui::BeginChild("AssetsFiles", ImVec2(0.0f, 0.0f), ImGuiChildFlags_Borders);
    DrawFolderContent();
    ImGui::EndChild();
}

void PanelAssets::DrawFolderTree(const std::string& folder)
{
    const std::vector<std::string> children = ListFolders(folder);

    ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_SpanAvailWidth;
    if (children.empty())
        flags |= ImGuiTreeNodeFlags_Leaf;
    if (folder == currentFolder)
        flags |= ImGuiTreeNodeFlags_Selected;
    if (folder == "Assets")
        flags |= ImGuiTreeNodeFlags_DefaultOpen;

    const bool open = ImGui::TreeNodeEx(folder.c_str(), flags, "%s", FileSystem::GetFileName(folder).c_str());
    if (ImGui::IsItemClicked() && !ImGui::IsItemToggledOpen())
        currentFolder = folder;

    if (open) {
        for (const std::string& child : children)
            DrawFolderTree(child);
        ImGui::TreePop();
    }
}

void PanelAssets::DrawFolderContent()
{
    if (currentFolder != "Assets") {
        if (ImGui::SmallButton("Up"))
            currentFolder = FileSystem::GetParentPath(currentFolder);
        ImGui::SameLine();
    }
    ImGui::TextUnformatted(currentFolder.c_str());
    ImGui::TextDisabled("Drop files on the window to import them here. Double click to open.");

    const ImGuiTableFlags flags = ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerV | ImGuiTableFlags_ScrollY | ImGuiTableFlags_Resizable;
    if (!ImGui::BeginTable("AssetsTable", 4, flags))
        return;

    ImGui::TableSetupScrollFreeze(0, 1);
    ImGui::TableSetupColumn("Name");
    ImGui::TableSetupColumn("Type", ImGuiTableColumnFlags_WidthFixed);
    ImGui::TableSetupColumn("Refs", ImGuiTableColumnFlags_WidthFixed);
    ImGui::TableSetupColumn("In memory", ImGuiTableColumnFlags_WidthFixed);
    ImGui::TableHeadersRow();

    const std::string folderToOpen = currentFolder;
    for (const std::string& folder : ListFolders(folderToOpen)) {
        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        const std::string label = "[" + FileSystem::GetFileName(folder) + "]";
        if (ImGui::Selectable(label.c_str(), false, ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowDoubleClick)
            && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
            currentFolder = folder;
        ImGui::TableNextColumn();
        ImGui::TextUnformatted("Folder");
    }

    const auto& resources = app.GetResources().GetResources();
    for (const std::string& file : FileSystem::ListFiles(folderToOpen)) {
        if (FileSystem::GetExtension(file) == ".meta")
            continue;

        unsigned int references = 0;
        size_t total = 0;
        size_t loaded = 0;
        for (const auto& [uid, resource] : resources) {
            if (resource->GetAssetsFile() != file)
                continue;
            ++total;
            references += resource->GetReferenceCount();
            loaded += resource->IsLoadedToMemory() ? 1 : 0;
        }

        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        if (ImGui::Selectable(FileSystem::GetFileName(file).c_str(), selectedFile == file,
            ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowDoubleClick)) {
            selectedFile = file;
            app.GetScene().Select(nullptr);
            if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
                OpenAsset(file);
        }
        const ModuleResources& moduleResources = app.GetResources();
        if (ModuleResources::TypeFromExtension(file) == Resource::Type::Texture && ImGui::BeginDragDropSource()) {
            const UUID uid = moduleResources.Find(file);
            ImGui::SetDragDropPayload(kResourcePayload, &uid, sizeof(uid));
            ImGui::Text("Texture: %s", FileSystem::GetFileName(file).c_str());
            ImGui::EndDragDropSource();
        }
        if (ImGui::BeginPopupContextItem()) {
            selectedFile = file;
            if (ImGui::MenuItem("Open"))
                OpenAsset(file);
            if (ImGui::MenuItem("Delete"))
                fileToDelete = file;
            ImGui::EndPopup();
        }
        ImGui::TableNextColumn();
        ImGui::TextUnformatted(TypeName(file));
        ImGui::TableNextColumn();
        if (total > 0)
            ImGui::Text("%u", references);
        ImGui::TableNextColumn();
        if (total > 0)
            ImGui::Text("%zu / %zu", loaded, total);

        if (selectedFile != file || ModuleResources::TypeFromExtension(file) != Resource::Type::Model)
            continue;

        for (const auto& [uid, resource] : resources) {
            if (resource->GetType() != Resource::Type::Mesh || resource->GetAssetsFile() != file)
                continue;

            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::Indent();
            const std::string label = resource->GetName() + "##" + std::to_string(uid);
            ImGui::Selectable(label.c_str(), false, ImGuiSelectableFlags_SpanAllColumns);
            if (ImGui::BeginDragDropSource()) {
                const UUID meshUid = uid;
                ImGui::SetDragDropPayload(kResourcePayload, &meshUid, sizeof(meshUid));
                ImGui::Text("Mesh: %s", resource->GetName().c_str());
                ImGui::EndDragDropSource();
            }
            ImGui::Unindent();
            ImGui::TableNextColumn();
            ImGui::TextUnformatted("Mesh");
            ImGui::TableNextColumn();
            ImGui::Text("%u", resource->GetReferenceCount());
            ImGui::TableNextColumn();
            ImGui::TextUnformatted(resource->IsLoadedToMemory() ? "Yes" : "No");
        }
    }
    ImGui::EndTable();

    if (!selectedFile.empty() && ImGui::IsWindowFocused(ImGuiFocusedFlags_ChildWindows) && ImGui::IsKeyPressed(ImGuiKey_Delete))
        fileToDelete = selectedFile;
    DrawDeletePopup();
}

void PanelAssets::DrawDeletePopup()
{
    if (!fileToDelete.empty() && !ImGui::IsPopupOpen("Delete asset?"))
        ImGui::OpenPopup("Delete asset?");

    if (!ImGui::BeginPopupModal("Delete asset?", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
        return;

    ImGui::Text("Delete '%s'?", FileSystem::GetFileName(fileToDelete).c_str());
    ImGui::TextDisabled("Its .meta and Library files will be deleted too.");
    if (ImGui::Button("Delete")) {
        if (app.GetResources().DeleteAsset(fileToDelete) && selectedFile == fileToDelete)
            selectedFile.clear();
        fileToDelete.clear();
        ImGui::CloseCurrentPopup();
    }
    ImGui::SameLine();
    if (ImGui::Button("Cancel")) {
        fileToDelete.clear();
        ImGui::CloseCurrentPopup();
    }
    ImGui::EndPopup();
}

void PanelAssets::OpenAsset(const std::string& path)
{
    ModuleScene& scene = app.GetScene();
    switch (ModuleResources::TypeFromExtension(path)) {
    case Resource::Type::Model: scene.LoadModel(path); break;
    case Resource::Type::Texture: scene.ApplyTexture(path); break;
    default:
        if (FileSystem::GetExtension(path) == ".scene")
            scene.LoadScene(path);
        break;
    }
}
