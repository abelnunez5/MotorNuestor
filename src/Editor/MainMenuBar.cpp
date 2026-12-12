#include "MainMenuBar.h"

#include <cstdio>
#include <string>
#include <vector>

#include <SDL3/SDL.h>

#include "Core/Application.h"
#include "Core/EngineInfo.h"
#include "Core/FileSystem.h"
#include "Core/Log.h"
#include "Core/Time.h"

#include "Modules/ModuleScene.h"
#include "Resources/Primitives.h"

namespace {

    void OpenUrl(const std::string& url)
    {
        if (!SDL_OpenURL(url.c_str()))
            LOG_WARNING("Could not open %s: %s", url.c_str(), SDL_GetError());
    }


    enum class PendingDiscardAction { None, NewScene, LoadScene };

    struct SceneDialogState {
        char savePath[256] = "Assets/Scenes/MainScene.scene";
        char loadPath[256] = "Assets/Scenes/MainScene.scene";
        std::vector<std::string> availableScenes;

        PendingDiscardAction pendingAction = PendingDiscardAction::None;
        std::string pendingLoadPath;

        bool openSaveModal = false;
        bool openLoadModal = false;
        bool openConfirmModal = false;
    };

    SceneDialogState& DialogState()
    {
        static SceneDialogState state;
        return state;
    }

    void RefreshSceneList(SceneDialogState& state)
    {
        state.availableScenes.clear();
        for (const std::string& file : FileSystem::ListFiles("Assets", true))
        {
            if (FileSystem::GetExtension(file) == ".scene")
                state.availableScenes.push_back(file);
        }
    }

    bool SceneHasObjects(const ModuleScene& scene)
    {
        return !scene.GetRoot().GetChildren().empty();
    }

    void DrawSceneModals(ModuleScene& scene)
    {
        SceneDialogState& state = DialogState();

        // Save Scene As
        if (state.openSaveModal)
        {
            ImGui::OpenPopup("Save Scene As");
            state.openSaveModal = false;
        }
        if (ImGui::BeginPopupModal("Save Scene As", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
        {
            ImGui::TextUnformatted("Scene file path (inside Assets/):");
            ImGui::SetNextItemWidth(380.0f);
            ImGui::InputText("##SaveScenePath", state.savePath, sizeof(state.savePath));

            if (ImGui::Button("Save", ImVec2(100.0f, 0.0f)))
            {
                std::string path = state.savePath;
                if (!path.empty())
                {
                    if (FileSystem::GetExtension(path).empty())
                        path += ".scene";
                    if (scene.SaveScene(path))
                        ImGui::CloseCurrentPopup();
                }
            }
            ImGui::SameLine();
            if (ImGui::Button("Cancel", ImVec2(100.0f, 0.0f)))
                ImGui::CloseCurrentPopup();

            ImGui::EndPopup();
        }

        // Load Scene
        if (state.openLoadModal)
        {
            RefreshSceneList(state);
            ImGui::OpenPopup("Load Scene");
            state.openLoadModal = false;
        }
        if (ImGui::BeginPopupModal("Load Scene", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
        {
            ImGui::TextUnformatted("Select a scene to load:");
            ImGui::Separator();

            ImGui::BeginChild("AvailableScenesList", ImVec2(400.0f, 160.0f), ImGuiChildFlags_None);
            if (state.availableScenes.empty())
            {
                ImGui::TextDisabled("No .scene files found in Assets/");
            }
            else
            {
                for (const std::string& file : state.availableScenes)
                {
                    const bool isSelected = (file == state.loadPath);
                    if (ImGui::Selectable(file.c_str(), isSelected))
                        std::snprintf(state.loadPath, sizeof(state.loadPath), "%s", file.c_str());
                }
            }
            ImGui::EndChild();

            ImGui::Separator();
            ImGui::SetNextItemWidth(400.0f);
            ImGui::InputText("##LoadScenePath", state.loadPath, sizeof(state.loadPath));

            if (ImGui::Button("Load", ImVec2(100.0f, 0.0f)))
            {
                const std::string path = state.loadPath;
                if (!path.empty())
                {
                    if (SceneHasObjects(scene))
                    {
                        state.pendingAction = PendingDiscardAction::LoadScene;
                        state.pendingLoadPath = path;
                        state.openConfirmModal = true;
                        ImGui::CloseCurrentPopup();
                    }
                    else if (scene.LoadScene(path))
                    {
                        ImGui::CloseCurrentPopup();
                    }
                }
            }
            ImGui::SameLine();
            if (ImGui::Button("Cancel", ImVec2(100.0f, 0.0f)))
                ImGui::CloseCurrentPopup();

            ImGui::EndPopup();
        }

        // Confirm Discard Changes
        if (state.openConfirmModal)
        {
            ImGui::OpenPopup("Discard Current Scene?");
            state.openConfirmModal = false;
        }
        if (ImGui::BeginPopupModal("Discard Current Scene?", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
        {
            ImGui::TextUnformatted("The current scene will be discarded. Any unsaved changes will be lost.");
            ImGui::Separator();

            if (ImGui::Button("Discard & Continue", ImVec2(150.0f, 0.0f)))
            {
                if (state.pendingAction == PendingDiscardAction::NewScene)
                {
                    scene.NewScene();
                }
                else if (state.pendingAction == PendingDiscardAction::LoadScene)
                {
                    scene.LoadScene(state.pendingLoadPath);
                }
                state.pendingAction = PendingDiscardAction::None;
                state.pendingLoadPath.clear();
                ImGui::CloseCurrentPopup();
            }
            ImGui::SameLine();
            if (ImGui::Button("Cancel", ImVec2(100.0f, 0.0f)))
            {
                state.pendingAction = PendingDiscardAction::None;
                state.pendingLoadPath.clear();
                ImGui::CloseCurrentPopup();
            }

            ImGui::EndPopup();
        }
    }
}

void MainMenuBar::Draw(Application& app, const std::vector<std::unique_ptr<Panel>>& panels, Panel& about)
{
	ModuleScene& scene = app.GetScene();
	SceneDialogState& state = DialogState();

    if (ImGui::BeginMainMenuBar()) 
    {
        if (ImGui::BeginMenu("File")) 
        {
            if (ImGui::MenuItem("New Scene")) 
            {
                if (SceneHasObjects(scene)) 
                {
                    state.pendingAction = PendingDiscardAction::NewScene;
                    state.openConfirmModal = true;
                }
                else 
                {
                    scene.NewScene();
                }
            }

            if (ImGui::MenuItem("Load Scene..."))
                state.openLoadModal = true;

            ImGui::Separator();

            const bool canSave = Time::IsStopped();

            if (ImGui::MenuItem("Save Scene", nullptr, false, canSave)) 
            {
                if (!scene.GetCurrentScenePath().empty()) 
                {
                    scene.SaveScene();
                }
                else 
                {
                    std::snprintf(state.savePath, sizeof(state.savePath), "%s", "Assets/Scenes/MainScene.scene");
                    state.openSaveModal = true;
                }
            }

            if (ImGui::MenuItem("Save Scene As...", nullptr, false, canSave)) 
            {
                const std::string& current = scene.GetCurrentScenePath();
                std::snprintf(state.savePath, sizeof(state.savePath), "%s",
                    current.empty() ? "Assets/Scenes/MainScene.scene" : current.c_str());
                state.openSaveModal = true;
            }

            ImGui::Separator();

            if (ImGui::MenuItem("Exit"))
                app.RequestQuit();
            ImGui::EndMenu();
        }

        if (ImGui::BeginMenu("View")) 
        {
            for (const auto& panel : panels)
                ImGui::MenuItem(panel->Name().c_str(), nullptr, &panel->Visible());
            ImGui::EndMenu();
        }

        if (ImGui::BeginMenu("GameObject")) 
        {
            if (ImGui::MenuItem("Create Empty"))
                scene.CreateEmpty();
            if (ImGui::MenuItem("Create Empty Child", nullptr, false, scene.GetSelected() != nullptr))
                scene.CreateEmpty(scene.GetSelected());
            ImGui::Separator();

            if (ImGui::BeginMenu("3D Object")) 
            {
                for (const Primitives::Type type : Primitives::kAll)
                    if (ImGui::MenuItem(Primitives::Name(type)))
                        scene.CreatePrimitive(type);
                ImGui::EndMenu();
            }
            ImGui::EndMenu();
        }

        if (ImGui::BeginMenu("Help")) 
        {
            const std::string repo = EngineInfo::kRepoUrl;

            if (ImGui::MenuItem("Documentation"))
                OpenUrl(repo + "/docs");
            if (ImGui::MenuItem("Report a bug"))
                OpenUrl(repo + "/issues");
            if (ImGui::MenuItem("Download latest"))
                OpenUrl(repo + "/releases");

            ImGui::Separator();
            ImGui::MenuItem("About", nullptr, &about.Visible());
            ImGui::EndMenu();
        }

        ImGui::EndMainMenuBar();
    }

    DrawSceneModals(scene);
}
