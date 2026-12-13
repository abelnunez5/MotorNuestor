#include "PanelScene.h"

#include <cstdint>

#include "Core/Application.h"
#include "Modules/ModuleCamera.h"
#include "Modules/ModuleRenderer.h"
#include "Modules/ModuleScene.h"

void PanelScene::BeforeBegin()
{
	ImGui::SetNextWindowPos(ImVec2(10.0f, 40.0f), ImGuiCond_FirstUseEver);
	ImGui::SetNextWindowSize(ImVec2(960.0f, 540.0f), ImGuiCond_FirstUseEver);
}

void PanelScene::DrawContent()
{
    const ImVec2 available = ImGui::GetContentRegionAvail();
    const ImVec2 scale = ImGui::GetIO().DisplayFramebufferScale;
 
    const int pixelsX = static_cast<int>(available.x * scale.x);
    const int pixelsY = static_cast<int>(available.y * scale.y);
    if (pixelsX <= 0 || pixelsY <= 0) return;

    ModuleRenderer& renderer = app.GetRenderer();
    renderer.SetViewportSize(pixelsX, pixelsY);

    const ImTextureID texture = (ImTextureID)(intptr_t)renderer.GetSceneTexture();
    ImGui::Image(texture, available, ImVec2(0.0f, 1.0f), ImVec2(1.0f, 0.0f));

    const bool hovered = ImGui::IsItemHovered() && !ImGui::GetIO().WantTextInput;
    app.GetCamera().SetViewportHovered(hovered);

    if (hovered && ImGui::IsMouseClicked(ImGuiMouseButton_Left) && !ImGui::GetIO().KeyAlt) {
        const ImVec2 imageMin = ImGui::GetItemRectMin();
        const ImVec2 mouse = ImGui::GetMousePos();
        const float ndcX = (mouse.x - imageMin.x) / available.x * 2.0f - 1.0f;
        const float ndcY = 1.0f - (mouse.y - imageMin.y) / available.y * 2.0f;

        ModuleScene& scene = app.GetScene();
        scene.Select(scene.Pick(app.GetCamera().ScreenRay(ndcX, ndcY)));
    }
}